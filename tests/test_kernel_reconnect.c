/* Execute the real payload C against host memory/calls; no PPC asm or PS3. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../src/kernel/ds5k.h"

/* Substitute kcommon's machine access boundary, not the payload algorithms. */
#define KCOMMON_H
#define TB_PER_MS 79800ULL
#define SEND_GAP_MS 10
#define INIT_GAP_MS 1000
#define OUT_LEN 78
#define DEV_UNREG 0x54
#define DEV_ID 0x18
#define DEV_TRANSPORT 0x20
#define DEV_VID 0x2A
#define DEV_PID 0x2C
#define DEV_CAP68 0x6B
#define DEV_CAP70 0x70
#define DEV_NEWDATA 0xD1
#define DEV_RUMBLE 0x310
#define DEV_RUMBLE_OK 0x311
#define DEV_KOUT_OK 0x312
#define DEV_MOTORS 0x357

static u64 pm_table_pointer, ready_pointer, db_pointer, mutex_pointer;
static u64 empty_pad_manager, pad_manager_pointer;
static u64 transports[16];
static unsigned timer_calls, record_calls, usb_sends, bt_sends;
static long timer_result;
static u64 fake_time = TB_PER_MS * 2000, timer_argument;

static void *host_memory(u64 address)
{
	if (address == DS5K_PM_TABLE_P) return &pm_table_pointer;
	if (address == DS5K_BT_READY_P) return &ready_pointer;
	if (address == DS5K_BTDB_P) return &db_pointer;
	if (address == DS5K_BTDB_MUTEX_PP) return &mutex_pointer;
	if (address == DS5K_PADMGR_PP) return &pad_manager_pointer;
	assert(address >= 4096 && address < DS5K_K(0));
	return (void *)(uintptr_t)address;
}
#define B8(p,o) (*(volatile u8 *)host_memory((u64)(p)+(o)))
#define U16(p,o) (*(volatile u16 *)host_memory((u64)(p)+(o)))
#define S32(p,o) (*(volatile s32 *)host_memory((u64)(p)+(o)))
#define U64(p,o) (*(volatile u64 *)host_memory((u64)(p)+(o)))

static long host_call(u64 opd, u64 a, u64 b, u64 c, u64 d, u64 e)
{
	(void)a; (void)b; (void)d; (void)e;
	if (opd == DS5K_OPD_TIMER) {
		timer_calls++;
		timer_argument = c;
		return timer_result;
	}
	if (opd == DS5K_OPD_BT_RECORD) record_calls++;
	if (opd == DS5K_OPD_HID_INFO) memset((void *)(uintptr_t)b, 0, 64);
	if (opd == DS5K_OPD_HID_SEND) usb_sends++;
	if (opd == DS5K_OPD_L2CAP_SEND) bt_sends++;
	return 0;
}
#define CALL3(o,a,b,c) host_call((u64)(o),(u64)(a),(u64)(b),(u64)(c),0,0)
#define CALL4(o,a,b,c,d) host_call((u64)(o),(u64)(a),(u64)(b),(u64)(c),(u64)(d),0)
#define CALL5(o,a,b,c,d,e) host_call((u64)(o),(u64)(a),(u64)(b),(u64)(c),(u64)(d),(u64)(e))
static u64 timebase(void) { return fake_time; }
static void sync(void) {}
static void patch32(u64 address, u32 word) { (void)address; (void)word; }
static void set_opd(u64 *opd, u64 address) { opd[0] = address; }
static u64 hid_transport(s32 id) { return id >= 0 && id < 16 ? transports[id] : 0; }
static u64 resolve_bdaddr(s32 id) { (void)id; return 0x112233445566ULL; }
static int hgm_index(u64 dev) { (void)dev; return -1; }

#include "../src/kernel/ds5k.c"
#include "../src/kernel/ds5p.c"

static void test_recycled_usb_slot_enters_bt_mode(void)
{
	u8 image[DS5K_BIN_SIZE] __attribute__((aligned(16))) = {0};
	u8 dev[0x380] __attribute__((aligned(16))) = {0};
	u8 report[64] = {1};
	struct ds5k_ctx *c = ctx_of((u64)image);
	struct ds5k_slot *s = &c->slot[0];
	c->enable = DS5K_EN_EXT;
	c->rx_ok = 1;
	U16(dev, DEV_VID) = 0x054c;
	U16(dev, DEV_PID) = 0x0ce6;
	S32(dev, DEV_ID) = 7;
	B8(dev, DEV_TRANSPORT) = 2;
	s->dev = (u64)dev;
	s->id = 7;
	s->usb = 1;
	s->off = 2;
	s->small = 255;
	s->bdaddr = 0xffffffffffffULL;
	usb_sends = bt_sends = 0;
	/* Same address AND id, new BT transport: the old USB state must go. */
	assert(slot_of(c, (u64)dev, 0) == 0);
	ds5k_report((u64)dev, report, 10, 0, (u64)image);
	assert(!s->usb && !s->off && !s->small);
	assert(s->bdaddr == 0x112233445566ULL);
	assert(bt_sends == 1 && usb_sends == 0);
	/* Long/padded report 1 on BT must not reclassify it as a USB device. */
	ds5k_report((u64)dev, report, sizeof report, 0, (u64)image);
	assert(!s->usb && usb_sends == 0);
	/* Reverse handover still sends the ordinary USB output report. */
	B8(dev, DEV_TRANSPORT) = 1;
	ds5k_report((u64)dev, report, sizeof report, 0, (u64)image);
	assert(s->usb && usb_sends == 1);
	assert(slot_of(c, (u64)dev, 0) == s);
	S32(dev, DEV_ID) = 8;
	assert(slot_of(c, (u64)dev, 0) == 0);
}

static void test_missing_pairing_transport(void)
{
	u8 game[0xd0] __attribute__((aligned(8))) = {0};
	u8 pair[0xd0] __attribute__((aligned(8))) = {0};
	u8 object[0x50] __attribute__((aligned(8))) = {0};
	u64 table[16] = {0};
	transports[1] = (u64)game;
	transports[2] = 0; /* entry exists, transport already gone */
	pm_table_pointer = (u64)table;
	table[1] = (u64)object;
	U16(object, 0x12) = 0x0ce6;
	S32(object, 0xc) = 2;
	U64(game, 0xc0) = 0x1234;
	assert(usb_bdaddr(1) == 0);
	transports[2] = (u64)pair;
	U64(pair, 0xc0) = 0x5678;
	assert(usb_bdaddr(1) == 0); /* a different physical device */
	U64(pair, 0xc0) = 0x1234;
	for (int i = 0; i < 6; i++) B8(object, 0x48 + i) = (u8)(i + 1);
	assert(usb_bdaddr(1) == 0x010203040506ULL);
	U64(game, 0xc0) = U64(pair, 0xc0) = 0;
	assert(usb_bdaddr(1) == 0); /* null buses must not match each other */
	assert(usb_bdaddr(15) == 0);
}

static void test_restore_is_deferred_and_bounded(void)
{
	u8 image[DS5K_BIN_SIZE] __attribute__((aligned(16))) = {0};
	u8 ready = 1, db[0x80] = {0};
	u64 mutex = 123;
	struct ds5p_ctx *c = pctx_of((u64)image);
	ready_pointer = (u64)&ready;
	db_pointer = (u64)db;
	mutex_pointer = (u64)&mutex;
	c->pair_ok = 1;
	c->known[0] = 0x112233445566ULL;
	timer_calls = record_calls = 0;
	timer_result = 0;
	ds5p_defer(-1, (u64)image);
	assert(timer_calls == 1 && record_calls == 0 && !c->known_done);
	assert(timer_argument == (u64)-1 && c->ready_tries == 1);
	ds5p_defer(-1, (u64)image); /* timer callback */
	assert(record_calls == 1 && c->known_done && c->n_fix == 1);
	ds5p_defer(-1, (u64)image);
	assert(record_calls == 1); /* repeated callback is harmless */
	memset(c, 0, sizeof *c);
	c->pair_ok = 1;
	c->known[0] = 1;
	ready = 0;
	timer_calls = record_calls = 0;
	for (int i = 0; i < READY_TRIES + 2; i++) ds5p_defer(-1, (u64)image);
	assert(timer_calls == READY_TRIES && !record_calls && !c->known_done);
	c->ready_tries = 0;
	timer_calls = 0;
	timer_result = -1;
	ds5p_defer(-1, (u64)image);
	assert(timer_calls == 1 && c->ready_tries == 0 && !c->known_done);
}

int main(void)
{
	pad_manager_pointer = (u64)&empty_pad_manager;
	test_recycled_usb_slot_enters_bt_mode();
	test_missing_pairing_transport();
	test_restore_is_deferred_and_bounded();
	puts("PASS kernel reconnect regression tests");
	return 0;
}
