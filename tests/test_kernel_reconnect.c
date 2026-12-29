/* Execute the real payload C against host memory/calls; no PPC asm or PS3. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../src/kernel/ds5k.h"
#include "../../xbox2ps3/main/ps3_protocol.h"
#include "../../xbox2ps3/main/xbox_hid_parse.h"
#include "../../xbox2ps3/main/controller_mapping.h"
#include "../../xbox2ps3/main/rumble.h"
#define DS5K_BRIDGE_BDADDR 0xC0CDD68D8F4EULL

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
static u8 last_bt_output[80];
static u64 last_bt_size, last_bt_address;
static long timer_result;
static u64 fake_bdaddr = 0x112233445566ULL;
static long original_report_result;
static unsigned original_report_calls;
static u64 original_report_length, original_report_flag;
static const u8 *original_report_buffer;
#define TEST_ORIG_REPORT 0x1234
#define TEST_ORIG_IOCTL 0x5678
static long original_ioctl_result;
static unsigned original_ioctl_calls;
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
    if (opd == TEST_ORIG_REPORT) {
        original_report_calls++;
        original_report_buffer = (const u8 *)(uintptr_t)b;
        original_report_length = c;
        original_report_flag = d;
        return original_report_result;
    }
    if (opd == TEST_ORIG_IOCTL) {
        original_ioctl_calls++;
        return original_ioctl_result;
    }
	if (opd == DS5K_OPD_TIMER) {
		timer_calls++;
		timer_argument = c;
		return timer_result;
	}
	if (opd == DS5K_OPD_BT_RECORD) record_calls++;
	if (opd == DS5K_OPD_HID_INFO) memset((void *)(uintptr_t)b, 0, 64);
	if (opd == DS5K_OPD_HID_SEND) usb_sends++;
	if (opd == DS5K_OPD_L2CAP_SEND) {
        bt_sends++;
        last_bt_size = e; last_bt_address = a;
        assert(e <= sizeof last_bt_output && c == 2);
        memcpy(last_bt_output, (void *)(uintptr_t)d, e);
    }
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
static u64 resolve_bdaddr(s32 id) { (void)id; return fake_bdaddr; }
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

static void test_bridge_ps_button(void)
{
    u8 image[DS5K_BIN_SIZE] __attribute__((aligned(16))) = {0};
    u8 dev[0x380] __attribute__((aligned(16))) = {0};
    u8 report[50] = {1}, original[50];
    struct ds5k_ctx *c = ctx_of((u64)image);
    c->enable = DS5K_EN_EXT;
    c->orig_report = TEST_ORIG_REPORT;
    U16(dev, DEV_VID) = 0x054c;
    U16(dev, DEV_PID) = 0x0268;
    S32(dev, DEV_ID) = 7;
    B8(dev, DEV_TRANSPORT) = 2;
    fake_bdaddr = DS5K_BRIDGE_BDADDR;
    original_report_calls = usb_sends = bt_sends = 0;
    original_report_result = 0;
    /* Guide is generic button 13, not the native DS3 byte-4 PS bit. */
    controller_state_t state = {.lx = 17, .ly = 81, .rx = 182, .ry = 239,
                                .buttons = CTRL_BTN_GUIDE};
    ps3_protocol_build_generic_input_report(&state, report);
    assert(report[3] == 0x10 && report[26] == 0x58 && report[27] == 0x42 && report[28] == 1);
    memcpy(original, report, sizeof report);
    assert(ds5k_report((u64)dev, report, 49, 0, (u64)image) == 0);
    assert(B8(dev, 0x2F4) == 1 && B8(dev, DEV_NEWDATA) == 1);
    assert(original_report_calls == 1 && original_report_buffer == report);
    assert(original_report_length == 49 && original_report_flag == 0);
    assert(memcmp(original, report, sizeof report) == 0);
    assert(!usb_sends && !bt_sends); /* no DualSense output or fake F4 */
    B8(dev, DEV_NEWDATA) = 0;
    ds5k_report((u64)dev, report, 49, 0, (u64)image);
    assert(B8(dev, 0x2F4) == 1 && !B8(dev, DEV_NEWDATA));
    report[3] = 0;
    ds5k_report((u64)dev, report, 49, 0, (u64)image);
    assert(!B8(dev, 0x2F4) && B8(dev, DEV_NEWDATA));
    /* Other buttons (including L3/R3) must not open the PS menu. */
    report[2] = 0xff; report[3] = 0x0f; report[4] = 1;
    ds5k_report((u64)dev, report, 49, 0, (u64)image);
    assert(!B8(dev, 0x2F4));
    report[3] = 0x10;
    B8(dev, DEV_NEWDATA) = 0;
    original_report_result = -5;
    assert(ds5k_report((u64)dev, report, 49, 0, (u64)image) == -5);
    assert(!B8(dev, 0x2F4) && !B8(dev, DEV_NEWDATA));
    original_report_result = 0;
    /* A real DS3 or different ESP32 remains untouched, despite the VID/PID. */
    fake_bdaddr = 0x112233445566ULL;
    ds5k_report((u64)dev, report, 49, 0, (u64)image);
    assert(!B8(dev, 0x2F4));
    fake_bdaddr = DS5K_BRIDGE_BDADDR;
    U16(dev, DEV_PID) = 0x0269;
    ds5k_report((u64)dev, report, 49, 0, (u64)image);
    assert(!B8(dev, 0x2F4));
    U16(dev, DEV_PID) = 0x0268;
    B8(dev, DEV_TRANSPORT) = 1;
    ds5k_report((u64)dev, report, 49, 0, (u64)image);
    assert(!B8(dev, 0x2F4));
    B8(dev, DEV_TRANSPORT) = 2;
    c->enable = 0;
    ds5k_report((u64)dev, report, 49, 0, (u64)image);
    assert(!B8(dev, 0x2F4));
    c->enable = DS5K_EN_EXT;
    ds5k_report((u64)dev, report, 48, 0, (u64)image);
    ds5k_report((u64)dev, report, 50, 0, (u64)image);
    ds5k_report((u64)dev, report, 49, 1, (u64)image);
    /* Native post-F4 frames have no generic tag: Triangle must never be PS. */
    controller_state_t native = {.buttons = CTRL_BTN_Y};
    ps3_protocol_build_input_report(&native, report);
    assert(report[3] & 0x10);
    ds5k_report((u64)dev, report, 49, 0, (u64)image);
    assert(!B8(dev, 0x2F4));
    ps3_protocol_build_generic_input_report(&state, report);
    report[28] = 2; /* unknown protocol version */
    ds5k_report((u64)dev, report, 49, 0, (u64)image);
    assert(!B8(dev, 0x2F4));
    report[28] = 1;
    report[0] = 2;
    ds5k_report((u64)dev, report, 49, 0, (u64)image);
    assert(!B8(dev, 0x2F4) && !B8(dev, DEV_NEWDATA));
    assert(!usb_sends && !bt_sends);
    fake_bdaddr = 0x112233445566ULL;
}

static void test_bridge_battery(void)
{
    u8 image[DS5K_BIN_SIZE] __attribute__((aligned(16))) = {0};
    u8 dev[0x380] __attribute__((aligned(16))) = {0};
    u8 report[49], original[49], battery = 0xA5, info[0x15] = {0};
    struct ds5k_ctx *c = ctx_of((u64)image);
    controller_mapping_config_t cfg;
    xbox_raw_state_t raw;
    controller_state_t mapped;
    c->enable = DS5K_EN_EXT;
    c->orig_report = TEST_ORIG_REPORT;
    c->orig_ioctl = TEST_ORIG_IOCTL;
    U16(dev, DEV_VID) = 0x054C; U16(dev, DEV_PID) = 0x0268;
    S32(dev, DEV_ID) = 7; B8(dev, DEV_TRANSPORT) = 2;
    fake_bdaddr = DS5K_BRIDGE_BDADDR;
    original_report_result = 0; original_ioctl_result = -19;
    /* No report means no invented full-charge answer. */
    assert(ds5k_ioctl((u64)dev, 4, (u64)&battery, 1, 0, (u64)image) == -19);
    assert(battery == 0xA5);
    /* Actual BLE value -> raw mapping -> generic report -> PS3 ioctl. */
    controller_mapping_default_config(&cfg);
    xbox_raw_state_reset(&raw);
    raw.lx = 0x1234; raw.ly = 0x4567; raw.rx = 0x89AB; raw.ry = 0xCDEF;
    raw.buttons = CTRL_BTN_A;
    assert(xbox_apply_battery_percent(&raw, 71));
    controller_map_state(&raw, &cfg, &mapped);
    ps3_protocol_build_generic_input_report(&mapped, report);
    memcpy(original, report, sizeof report);
    ds5k_report((u64)dev, report, 49, 0, (u64)image);
    assert(ds5k_ioctl((u64)dev, 4, (u64)&battery, 1, 0, (u64)image) == 0);
    assert(battery == 4 && !memcmp(original, report, sizeof report));
    assert(report[6] == 0x12 && report[9] == 0xCD);
    const u8 values[] = {0, 1, 2, 3, 4, 5, 0xEE, 0xEF};
    for (unsigned i = 0; i < sizeof values; i++) {
        report[30] = values[i];
        ds5k_report((u64)dev, report, 49, 0, (u64)image);
        battery = 0xA5;
        assert(ds5k_ioctl((u64)dev, 4, (u64)&battery, 1, 0, (u64)image) == 0);
        assert(battery == values[i]);
    }
    /* Malformed battery codes and failed reports cannot replace the cache. */
    report[30] = 0xFF;
    ds5k_report((u64)dev, report, 49, 0, (u64)image);
    report[30] = 1; original_report_result = -5;
    ds5k_report((u64)dev, report, 49, 0, (u64)image);
    original_report_result = 0;
    assert(ds5k_ioctl((u64)dev, 4, (u64)&battery, 1, 0, (u64)image) == 0);
    assert(battery == 0xEF);
    /* VSH's controller menu capability flag uses its existing info result. */
    original_ioctl_result = 0; info[0x13] = 0x40;
    assert(ds5k_ioctl((u64)dev, 2, (u64)info, sizeof info, 0, (u64)image) == 0);
    assert(info[0x13] == 0x48);
    original_ioctl_result = -19; battery = 0xA5;
    assert(ds5k_ioctl((u64)dev, 4, (u64)&battery, 2, 0, (u64)image) == -19);
    assert(ds5k_ioctl((u64)dev, 4, 0, 1, 0, (u64)image) == -19);
    /* Other addresses, wrong transport, disabled extension and new HID ids. */
    fake_bdaddr = 0x112233445566ULL;
    assert(ds5k_ioctl((u64)dev, 4, (u64)&battery, 1, 0, (u64)image) == -19);
    fake_bdaddr = DS5K_BRIDGE_BDADDR;
    c->enable = 0;
    assert(ds5k_ioctl((u64)dev, 4, (u64)&battery, 1, 0, (u64)image) == -19);
    c->enable = DS5K_EN_EXT; B8(dev, DEV_TRANSPORT) = 1;
    assert(ds5k_ioctl((u64)dev, 4, (u64)&battery, 1, 0, (u64)image) == -19);
    B8(dev, DEV_TRANSPORT) = 2; S32(dev, DEV_ID) = 8;
    assert(ds5k_ioctl((u64)dev, 4, (u64)&battery, 1, 0, (u64)image) == -19);
    S32(dev, DEV_ID) = 7;
    /* A stationary controller's battery does not expire without new motion. */
    fake_time += 3001 * TB_PER_MS;
    assert(ds5k_ioctl((u64)dev, 4, (u64)&battery, 1, 0, (u64)image) == 0);
    assert(battery == 0xEF);
    /* Reusing the bridge object for a DualSense must not reuse its battery. */
    U16(dev, DEV_PID) = 0x0CE6;
    assert(!slot_of(c, (u64)dev, 0));
    struct ds5k_slot *s = slot_of(c, (u64)dev, 1);
    assert(!s->ext && !s->battery);
    s->battery = 0x15; s->ext = 1;
    assert(ds5k_ioctl((u64)dev, 4, (u64)&battery, 1, 0, (u64)image) == 0);
    assert(battery == 0xEE); /* original DualSense conversion still applies */
    fake_bdaddr = 0x112233445566ULL;
}

static void test_bridge_rumble(void)
{
    u8 image[DS5K_BIN_SIZE] __attribute__((aligned(16))) = {0};
    u8 dev[0x380] __attribute__((aligned(16))) = {0};
    u8 report[49], original[49], xbox[8];
    struct ds5k_ctx *c = ctx_of((u64)image);
    c->enable = DS5K_EN_EXT | DS5K_EN_RUMBLE;
    c->orig_report = TEST_ORIG_REPORT; c->orig_ioctl = TEST_ORIG_IOCTL;
    U16(dev, DEV_VID) = 0x054C; U16(dev, DEV_PID) = 0x0268;
    S32(dev, DEV_ID) = 7; B8(dev, DEV_TRANSPORT) = 2;
    fake_bdaddr = DS5K_BRIDGE_BDADDR;
    original_report_result = original_ioctl_result = 0;
    B8(dev, DEV_CAP70) = 3;
    ds5k_ioctl((u64)dev, 0, 0, 0, 0, (u64)image);
    assert(B8(dev, DEV_RUMBLE_OK) && !B8(dev, DEV_KOUT_OK));
    assert((B8(dev, DEV_CAP70) & 11) == 11);
    controller_state_t state = {.lx=17, .ly=81, .rx=182, .ry=239};
    ps3_protocol_build_generic_input_report(&state, report);
    memcpy(original, report, sizeof report);
    B8(dev, DEV_RUMBLE) = 1;
    B8(dev, DEV_MOTORS) = 1; B8(dev, DEV_MOTORS + 1) = 200;
    bt_sends = usb_sends = 0;
    ds5k_report((u64)dev, report, 49, 0, (u64)image);
    assert(bt_sends == 1 && !usb_sends && last_bt_size == 50);
    assert(last_bt_address == DS5K_BRIDGE_BDADDR);
    assert(last_bt_output[0] == 0xA2 && last_bt_output[1] == 1);
    assert(last_bt_output[3] == 255 && last_bt_output[4] == 1);
    assert(last_bt_output[5] == 255 && last_bt_output[6] == 200);
    assert(!B8(dev, DEV_RUMBLE) && !memcmp(original, report, sizeof report));
    rumble_state_t rumble = {0};
    assert(rumble_parse(&rumble, last_bt_output[1], last_bt_output + 2, last_bt_size - 2, 100));
    assert(rumble_prepare(&rumble, 100, xbox) && xbox[3] == 78 && xbox[4] == 100);
    rumble_complete(&rumble, true);
    fake_time += 50 * TB_PER_MS;
    B8(dev, DEV_RUMBLE) = 1;
    B8(dev, DEV_MOTORS) = B8(dev, DEV_MOTORS + 1) = 0;
    ds5k_report((u64)dev, report, 49, 0, (u64)image);
    assert(bt_sends == 2 && last_bt_output[4] == 0 && last_bt_output[6] == 0);
    assert(rumble_parse(&rumble, 1, last_bt_output + 2, 48, 200));
    assert(rumble_prepare(&rumble, 200, xbox) && !xbox[3] && !xbox[4]);
    c->enable = DS5K_EN_EXT;
    ds5k_ioctl((u64)dev, 0, 0, 0, 0, (u64)image);
    assert(!B8(dev, DEV_RUMBLE_OK) && !(B8(dev, DEV_CAP70) & 8));
    B8(dev, DEV_RUMBLE) = 1;
    ds5k_report((u64)dev, report, 49, 0, (u64)image);
    assert(bt_sends == 2);
    c->enable |= DS5K_EN_RUMBLE;
    fake_bdaddr = 0x112233445566ULL;
    ds5k_report((u64)dev, report, 49, 0, (u64)image);
    assert(bt_sends == 2 && !usb_sends);
}

int main(void)
{
	pad_manager_pointer = (u64)&empty_pad_manager;
	test_recycled_usb_slot_enters_bt_mode();
	test_missing_pairing_transport();
	test_restore_is_deferred_and_bounded();
    test_bridge_ps_button();
    test_bridge_battery();
    test_bridge_rumble();
	puts("PASS kernel reconnect and bridge PS-button regression tests");
	return 0;
}
