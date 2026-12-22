/*
 * native.c - PS button for the system's own HID gamepad driver.
 *
 * In NATIVE mode the controller is left to the kernel: LV2 already drives
 * DualSense / DS4 over Bluetooth as a generic HID gamepad ("HidGamepadMgr"),
 * on port 1, with every button but PS. The kernel maps HID usages to pad bits
 * through a per-VID/PID table; destination code 0x62 is the PS button. Sony's
 * table has no entry for these PIDs, so they fall back to the default table,
 * which lacks 0x62, and the press is dropped.
 *
 * What the 0x62 entry would do is set one byte in the device object
 * (dev + 0x2F4). The system read path (FUN_DEEB0, LV2 4.93 CEX) turns that
 * byte into the PS bit and the press / release events the XMB reacts to.
 * This module sets the byte from the device's own decoded state, where the
 * PS button is HID button 13 = bit 12. No virtual pad, no second port.
 *
 * Everything is gated on signatures of 4.84 CEX (device vtable, default map
 * record): on any other kernel nothing is written.
 */

#include <stdint.h>
#include <sys/syscall.h>
#include <stddef.h>
#include <string.h>
#include <cell/cell_fs.h>

#include "ds45pad.h"
#include "kernel/ds5k.h"

#define K(x)                 (0x8000000000000000ULL + (x))
#define HGM_MGR_PP           K(0x34BB60)  /* TOC entry: &manager pointer   */
#define HGM_DEV_ARRAY        0x60         /* manager: device pointer array */
#define HGM_MAX_DEV          16
#define HGM_DEV_VTABLE       K(0x356EA8)  /* HID gamepad device class      */
#define HGM_DEFAULT_MAP      K(0x3573A8)  /* VID/PID ffffffff -> default   */
#define DEV_IDS              0x28         /* VID at +0x2A, PID at +0x2C    */
#define DEV_STATE            0xB0         /* -> 0x54-byte decoded state    */
#define DEV_MAP              0x2E8        /* -> mapping record             */
#define DEV_FLAGS            0x2F0        /* +0x2F4: PS pressed            */
#define STATE_PS_BIT         0x00001000U  /* HID button 13                 */
#define FLAGS_PS             0x00000000FF000000ULL /* byte +0x2F4 in DEV_FLAGS */

static inline uint64_t lv2_peek(uint64_t addr)
{
	system_call_1(6, addr);
	return_to_user_prog(uint64_t);
}

static inline void lv2_poke(uint64_t addr, uint64_t val)
{
	system_call_2(7, addr, val);
}

#define SC8_RUN_PAYLOAD_DYNAMIC 0x6CE1

static int64_t run_payload(void *buf, uint64_t size, uint64_t *residence)
{
	system_call_4(8, SC8_RUN_PAYLOAD_DYNAMIC, (uint64_t)(uintptr_t)buf, size,
	              (uint64_t)(uintptr_t)residence);
	return_to_user_prog(int64_t);
}

static int is_kptr(uint64_t p)
{
	return p >= K(0x10000) && p < K(0x800000) && (p & 7) == 0;
}

static int is_sony_pad(uint64_t ids)
{
	uint16_t vid = (uint16_t)(ids >> 32);
	uint16_t pid = (uint16_t)(ids >> 16);

	if (vid != 0x054C)
		return 0;
	return pid == 0x0CE6 || pid == 0x0DF2 ||  /* DualSense, DualSense Edge */
	       pid == 0x05C4 || pid == 0x09CC;    /* DualShock 4 v1, v2        */
}

static void paired_save(void);

void native_poll(void)
{
	static uint64_t s_dev[HGM_MAX_DEV];
	static uint8_t  s_ps[HGM_MAX_DEV];
	uint64_t mgr, arr;
	int i;

	/* Check every tick: a USB pairing is rare, and the file must be written
	 * before the user can pull the cable / reboot. paired_save() only does
	 * I/O when n_paired changes. */
	paired_save();
	mgr = lv2_peek(HGM_MGR_PP);
	if (!is_kptr(mgr))
		return;
	mgr = lv2_peek(mgr);
	if (!is_kptr(mgr))
		return;
	arr = lv2_peek(mgr + HGM_DEV_ARRAY);
	if (!is_kptr(arr))
		return;

	for (i = 0; i < HGM_MAX_DEV; i++) {
		uint64_t dev = lv2_peek(arr + 8 * i);
		uint64_t state, flags;
		uint8_t ps;

		if (dev != s_dev[i]) {          /* slot changed: forget old state */
			s_dev[i] = dev;
			s_ps[i] = 0;
		}
		if (!is_kptr(dev) ||
		    lv2_peek(dev) != HGM_DEV_VTABLE ||
		    lv2_peek(dev + DEV_MAP) != HGM_DEFAULT_MAP ||
		    !is_sony_pad(lv2_peek(dev + DEV_IDS)))
			continue;

		state = lv2_peek(dev + DEV_STATE);
		if (!is_kptr(state))
			continue;
		ps = ((uint32_t)(lv2_peek(state) >> 32) & STATE_PS_BIT) ? 1 : 0;
		if (ps == s_ps[i])
			continue;

		/* 64-bit read-modify-write of +0x2F0..+0x2F7; only +0x2F4 changes.
		 * The kernel also writes +0x2F5 (last seen +0x2F4) under its own
		 * lock; losing that race at worst repeats one edge event. */
		flags = lv2_peek(dev + DEV_FLAGS);
		flags = (flags & ~FLAGS_PS) | (ps ? 0x0000000001000000ULL : 0);
		lv2_poke(dev + DEV_FLAGS, flags);
		s_ps[i] = ps;
	}
}

/* Load the ds5k kernel payload (src/kernel): extended DualSense reports,
 * motion, rumble, player LEDs. Once per boot, and only when the HID gamepad
 * vtable still holds the verified 4.93 CEX originals - so a second plugin start, or
 * another kernel, loads nothing. */
static uint64_t s_known[DS5P_KNOWN];   /* DS45_PAIRED_FILE */
static int      s_nknown;
static uint64_t s_pctx;                /* ds5p context in LV2, 0 = none */

void native_load_kernel(void)
{
	static uint8_t img[DS5K_BIN_SIZE] __attribute__((aligned(16)));
	uint64_t residence = 0;
	int64_t r;
	int n;

	if (lv2_peek(DS5K_VTABLE + DS5K_VT_REPORT) != DS5K_OPD_REPORT ||
	    lv2_peek(DS5K_VTABLE + DS5K_VT_READ) != DS5K_OPD_READ ||
	    lv2_peek(DS5K_VTABLE + DS5K_VT_IOCTL) != DS5K_OPD_IOCTL ||
	    lv2_peek(DS5K_OPD_REPORT + 8) != DS5K_TOC) {
		ds45_boot_mark("ds5k_skip_signature");
		return;
	}
	n = ds45_read_file(DS45_KERNEL_FILE, (char *)img, sizeof img);
	if (n != (int)sizeof img) {
		ds45_boot_mark("ds5k_no_file");
		return;
	}
	ds45_boot_mark("ds5k_load");
	r = run_payload(img, sizeof img, &residence);
	ds45_boot_mark_hex("ds5k_ret", (uint32_t)r);
	ds45_boot_mark_hex("ds5k_res_lo", (uint32_t)residence);
	if (lv2_peek(DS5K_VTABLE + DS5K_VT_REPORT) == residence + DS5K_CTX_OFF +
	    offsetof(struct ds5k_ctx, opd_report))
		ds45_boot_mark("ds5k_hooked");
	else
		ds45_boot_mark("ds5k_not_hooked");

	/* second payload: USB pairing and cable takeover (needs ds5k first) */
	n = ds45_read_file(DS45_PAIR_FILE, (char *)img, sizeof img);
	if (n != (int)sizeof img) {
		ds45_boot_mark("ds5p_no_file");
		return;
	}
	/* the pads paired by cable before: the kernel keeps only their link key
	 * across a reboot, ds5p puts their BT record back */
	n = ds45_read_file(DS45_PAIRED_FILE, (char *)s_known, sizeof s_known);
	s_nknown = n > 0 ? n / 8 : 0;
	memcpy(img + DS5P_CTX_OFF + offsetof(struct ds5p_ctx, known), s_known, sizeof s_known);
	r = run_payload(img, sizeof img, &residence);
	ds45_boot_mark_hex("ds5p_ret", (uint32_t)r);
	ds45_boot_mark_hex("ds5p_res_lo", (uint32_t)residence);
	ds45_boot_mark_hex("ds5p_known", (uint32_t)s_nknown);
	if (is_kptr(residence) && lv2_peek(residence + DS5P_CTX_OFF) == DS5P_MAGIC)
		s_pctx = residence + DS5P_CTX_OFF;
}

/* Pads ds5p paired by cable this boot go into DS45_PAIRED_FILE (newest last,
 * the oldest drops out when it is full). */
static void paired_save(void)
{
	static uint32_t s_seen;
	static int s_write_failed;
	uint64_t mac, next[DS5P_KNOWN];
	uint32_t n, seen;
	int i, k, next_n, fd;
	uint64_t bytes, written;

	if (!s_pctx)
		return;
	n = (uint32_t)(lv2_peek(s_pctx + offsetof(struct ds5p_ctx, n_paired)) >> 32);
	if (n > DS5P_KNOWN)
		n = DS5P_KNOWN;
	if (n <= s_seen)
		return;

	/* Build the new list locally and commit s_seen only after the file has
	 * been written. If cellFsOpen/Write fails (for example /dev_hdd0 not ready
	 * yet), the next tick retries instead of silently forgetting the pad. */
	memcpy(next, s_known, sizeof next);
	next_n = s_nknown;
	seen = s_seen;
	for (; seen < n; seen++) {
		mac = lv2_peek(s_pctx + offsetof(struct ds5p_ctx, paired) + 8 * seen);
		if (!mac)
			continue;
		for (i = 0; i < next_n && next[i] != mac; i++)
			;
		if (i < next_n) {                     /* known: make it the newest */
			for (k = i; k + 1 < next_n; k++)
				next[k] = next[k + 1];
			next[next_n - 1] = mac;
			continue;
		}
		if (next_n == DS5P_KNOWN) {
			for (k = 0; k + 1 < DS5P_KNOWN; k++)
				next[k] = next[k + 1];
			next_n--;
		}
		next[next_n++] = mac;
	}

	bytes = (uint64_t)next_n * 8;
	if (cellFsOpen(DS45_PAIRED_FILE, CELL_FS_O_WRONLY | CELL_FS_O_CREAT |
	               CELL_FS_O_TRUNC, &fd, NULL, 0) != CELL_FS_SUCCEEDED) {
		if (!s_write_failed) {
			s_write_failed = 1;
			ds45_boot_mark("ds5p_save_OPEN_FAILED");
		}
		return;
	}
	if (cellFsWrite(fd, next, bytes, &written) != CELL_FS_SUCCEEDED ||
	    written != bytes) {
		cellFsClose(fd);
		if (!s_write_failed) {
			s_write_failed = 1;
			ds45_boot_mark("ds5p_save_WRITE_FAILED");
		}
		return;
	}
	cellFsClose(fd);
	memcpy(s_known, next, sizeof next);
	s_nknown = next_n;
	s_seen = seen;
	s_write_failed = 0;
	ds45_boot_mark_hex("ds5p_saved", (uint32_t)s_nknown);
}
