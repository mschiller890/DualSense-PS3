/* Host-side tests for the legacy Bluetooth passthrough safety guards.
 * Compiles the real src/passthru.c with fake PS3/VSH APIs; no virtual pad
 * is registered and no hardware call is made. */
#include "../src/passthru.c"

ds45_config_t g_cfg;
ds45_pad_t g_pads[DS45_MAX_PADS];
uint64_t p1;

static CellPadInfo2 info;
static CellPadInfo ids;
static int fake_game;
static int insert_calls;
static int insert_on_value;
static int ldd_insert_calls;

uint64_t test_syscall1(uint64_t nr, uint64_t a)
{
	(void)nr;
	(void)a;
	return 0;
}

uint64_t test_syscall3(uint64_t nr, uint64_t a, uint64_t b, uint64_t c)
{
	uint32_t *pids = (uint32_t *)(uintptr_t)c;

	(void)nr;
	(void)a;
	(void)b;
	if (pids) {
		memset(pids, 0, sizeof(uint32_t) * 16);
		pids[0] = 1;
		if (fake_game)
			pids[1] = 2;
	}
	return 0;
}

int32_t cellPadGetInfo2(CellPadInfo2 *p)
{
	*p = info;
	return CELL_PAD_OK;
}

int32_t cellPadGetInfo(CellPadInfo *p)
{
	*p = ids;
	return CELL_PAD_OK;
}

int32_t cellPadSetPortSetting(uint32_t port_no, uint32_t setting)
{
	(void)port_no;
	(void)setting;
	return CELL_PAD_OK;
}

int32_t cellPadLddDataInsert(int32_t handle, const CellPadData *data)
{
	(void)handle;
	(void)data;
	ldd_insert_calls++;
	return CELL_PAD_OK;
}

void ds45_boot_mark(const char *s) { (void)s; }
void ds45_boot_mark_hex(const char *s, uint32_t v) { (void)s; (void)v; }
void ds45_notify(const char *s) { (void)s; }

int ldd_register(ds45_pad_t *pad)
{
	(void)pad;
	return -1;
}

void ldd_unregister(ds45_pad_t *pad)
{
	pad->handle = -1;
	pad->port = -1;
}

int ldd_set_insert_into_game(ds45_pad_t *pad, int on)
{
	(void)pad;
	insert_calls++;
	insert_on_value = on;
	return 0;
}

static void reset_pads(void)
{
	int i;

	memset(&g_cfg, 0, sizeof g_cfg);
	memset(&g_pads, 0, sizeof g_pads);
	for (i = 0; i < DS45_MAX_PADS; i++)
		g_pads[i].handle = -1;
	g_cfg.poll_ms = 10;
	g_cfg.max_pads = 1;
	g_cfg.bt_source_port = -1;
	g_cfg.bt_ps_combo = DS45_PSCOMBO_NONE;
	g_cfg.insert_into_game = 0;
	g_cfg.allow_insert_combo = 0;
	memset(&info, 0, sizeof info);
	memset(&ids, 0, sizeof ids);
	fake_game = 0;
	insert_calls = 0;
	insert_on_value = -1;
	ldd_insert_calls = 0;
}

static void bt_input(uint32_t d1, CellPadData *d)
{
	memset(d, 0, sizeof *d);
	d->len = DS45_PAD_LEN;
	d->button[DS45_BTN_DIGITAL1] = d1;
}

#define CHECK(expr) do { if (!(expr)) return __LINE__; } while (0)

static int test_combos(void)
{
	CellPadData d;
	int i;

	/* Default/NONE: SELECT+START must pass through untouched, no PS bit. */
	reset_pads();
	bt_input(DS45_CTRL_SELECT | DS45_CTRL_START, &d);
	ds45_process_bt_input(0, &d);
	CHECK(d.button[DS45_BTN_DIGITAL1] ==
	      (DS45_CTRL_SELECT | DS45_CTRL_START));
	CHECK(d.button[DS45_BTN_LDD] == 0);
	CHECK(!(d.button[DS45_BTN_DIGITAL1] & DS45_CTRL_PS));

	/* L3+R3 is also disabled under NONE. */
	bt_input(DS45_CTRL_L3 | DS45_CTRL_R3, &d);
	ds45_process_bt_input(0, &d);
	CHECK(d.button[DS45_BTN_DIGITAL1] == (DS45_CTRL_L3 | DS45_CTRL_R3));
	CHECK(d.button[DS45_BTN_LDD] == 0);

	/* Explicit SELECT_START remains available in legacy mode. */
	reset_pads();
	g_cfg.bt_ps_combo = DS45_PSCOMBO_SELECT_START;
	bt_input(DS45_CTRL_SELECT | DS45_CTRL_START, &d);
	ds45_process_bt_input(0, &d);
	CHECK(d.button[DS45_BTN_DIGITAL1] == DS45_CTRL_PS);
	CHECK(d.button[DS45_BTN_LDD] == DS45_CTRL_LDD_PS);

	/* Let the cooldown expire with release frames. */
	for (i = 0; i < 12; i++) {
		bt_input(0, &d);
		ds45_process_bt_input(0, &d);
	}

	/* Explicit L3_R3 handles only L3+R3, not SELECT+START. */
	reset_pads();
	g_cfg.bt_ps_combo = DS45_PSCOMBO_L3_R3;
	bt_input(DS45_CTRL_SELECT | DS45_CTRL_START, &d);
	ds45_process_bt_input(0, &d);
	CHECK(d.button[DS45_BTN_DIGITAL1] ==
	      (DS45_CTRL_SELECT | DS45_CTRL_START));
	CHECK(d.button[DS45_BTN_LDD] == 0);
	bt_input(DS45_CTRL_L3 | DS45_CTRL_R3, &d);
	ds45_process_bt_input(0, &d);
	CHECK(d.button[DS45_BTN_DIGITAL1] == DS45_CTRL_PS);
	CHECK(d.button[DS45_BTN_LDD] == DS45_CTRL_LDD_PS);

	/* A configured custom bit still forwards a physical PS bit in legacy. */
	for (i = 0; i < 12; i++) {
		bt_input(0, &d);
		ds45_process_bt_input(0, &d);
	}
	reset_pads();
	g_cfg.bt_ps_code = 2;
	g_cfg.bt_ps_mask = 0x0040;
	bt_input(0, &d);
	d.button[2] = 0x0040;
	ds45_process_bt_input(0, &d);
	CHECK(d.button[DS45_BTN_DIGITAL1] & DS45_CTRL_PS);
	CHECK(d.button[DS45_BTN_LDD] & DS45_CTRL_LDD_PS);

	return 0;
}

static int test_inject_guard(void)
{
	const uint64_t neutral0 = 0xA101808080800800ULL;
	int i;

	/* Start with the guard enabled so we can also prove the call still works
	 * when explicitly configured. */
	reset_pads();
	g_cfg.insert_into_game = 1;
	g_pads[0].in_use = 1;
	g_pads[0].link = DS45_LINK_BT;
	g_pads[0].handle = 0;
	g_pads[0].port = 0;
	fake_game = 1;
	for (i = 0; i < 30; i++)
		ds45_inject_bt_pad(neutral0, 0);
	CHECK(insert_calls == 1 && insert_on_value == 1);

	/* Leave game mode, then transition back with INSERT_INTO_GAME=0: syscall
	 * 573 must not be enabled implicitly. */
	g_cfg.insert_into_game = 0;
	fake_game = 0;
	for (i = 0; i < 50; i++)
		ds45_inject_bt_pad(neutral0, 0);
	CHECK(insert_calls == 1);
	fake_game = 1;
	for (i = 0; i < 30; i++)
		ds45_inject_bt_pad(neutral0, 0);
	CHECK(insert_calls == 1);

	/* With the guard off, input itself is still injected into the virtual
	 * pad (legacy mode remains usable for testing when opted into). */
	CHECK(ldd_insert_calls > 0);
	return 0;
}

int run_tests(void)
{
	int line;

	line = test_combos();
	if (line)
		return line;
	line = test_inject_guard();
	if (line)
		return line;
	return 0;
}
