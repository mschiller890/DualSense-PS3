/* Host-side tests for the configuration defaults and safety guards.
 * Compiles the real src/config.c with stubbed boot-trace and file I/O. */
#include "../src/config.c"

#define MAX_MARKERS 128

struct marker {
	char tag[48];
	uint32_t value;
	int hex;
};

static struct marker markers[MAX_MARKERS];
static int nmarkers;

static char config_text[4096];
static int config_len = -1; /* < 0: file missing */

static void reset_markers(void)
{
	nmarkers = 0;
	memset(markers, 0, sizeof markers);
}

static void record_marker(const char *tag, uint32_t value, int hex)
{
	int i = 0;

	if (nmarkers >= MAX_MARKERS)
		return;
	while (tag[i] && i < (int)sizeof(markers[0].tag) - 1) {
		markers[nmarkers].tag[i] = tag[i];
		i++;
	}
	markers[nmarkers].tag[i] = 0;
	markers[nmarkers].value = value;
	markers[nmarkers].hex = hex;
	nmarkers++;
}

void ds45_boot_mark(const char *stage)
{
	record_marker(stage, 0, 0);
}

void ds45_boot_mark_hex(const char *stage, uint32_t value)
{
	record_marker(stage, value, 1);
}

ds45_map_t ds45_parse_map(const char *name)
{
	(void)name;
	return DS45_MAP_NONE;
}

int ds45_read_file(const char *path, char *out, int cap)
{
	int n;

	(void)path;
	if (config_len < 0)
		return -1;
	n = config_len;
	if (n > cap)
		n = cap;
	memcpy(out, config_text, (size_t)n);
	return n;
}

static void set_config(const char *text)
{
	size_t n = strlen(text);

	if (n >= sizeof(config_text))
		n = sizeof(config_text) - 1;
	memcpy(config_text, text, n);
	config_text[n] = 0;
	config_len = (int)n;
}

static void missing_config(void)
{
	config_len = -1;
}

static int has_mark(const char *tag)
{
	int i;

	for (i = 0; i < nmarkers; i++)
		if (!markers[i].hex && strcmp(markers[i].tag, tag) == 0)
			return 1;
	return 0;
}

static int has_hex(const char *tag, uint32_t value)
{
	int i;

	for (i = 0; i < nmarkers; i++)
		if (markers[i].hex && markers[i].value == value &&
		    strcmp(markers[i].tag, tag) == 0)
			return 1;
	return 0;
}

static void reset(void)
{
	reset_markers();
	ds45_config_defaults(&g_cfg);
}

#define CHECK(expr) do { if (!(expr)) return __LINE__; } while (0)

int run_tests(void)
{
	/* Defaults are native, single-pad, with every legacy safety guard off
	 * and no synthesized-Button combination. */
	reset();
	CHECK(g_cfg.enable == 1);
	CHECK(g_cfg.mode == DS45_MODE_NATIVE);
	CHECK(g_cfg.insert_into_game == 0);
	CHECK(g_cfg.allow_insert_combo == 0);
	CHECK(g_cfg.bt_ps_combo == DS45_PSCOMBO_NONE);
	CHECK(g_cfg.max_pads == 1);
	CHECK(g_cfg.native_ext == 1);
	CHECK(g_cfg.bt_source_port == -1);
	CHECK(g_cfg.bt_ps_code == -1);
	CHECK(g_cfg.bt_ps_mask == 0);

	/* Missing file: defaults remain NATIVE and the boot trace says why. */
	reset();
	missing_config();
	CHECK(ds45_config_load(&g_cfg, "missing") == -1);
	CHECK(g_cfg.mode == DS45_MODE_NATIVE);
	CHECK(has_mark("config_NOT_FOUND_using_defaults"));
	CHECK(has_mark("config_MODE_missing_using_NATIVE"));
	CHECK(has_hex("cfg_mode", DS45_MODE_NATIVE));
	CHECK(has_hex("cfg_insert_into_game", 0));
	CHECK(has_hex("cfg_allow_insert_combo", 0));
	CHECK(has_hex("cfg_bt_ps_combo", DS45_PSCOMBO_NONE));

	/* Partial file with no MODE line also falls back to NATIVE. */
	reset();
	set_config("ENABLE = 1\nINSERT_INTO_GAME = 1\nALLOW_INSERT_COMBO = 1\n"
	           "BT_PS_COMBO = SELECT_START\n");
	CHECK(ds45_config_load(&g_cfg, "partial") == 0);
	CHECK(g_cfg.mode == DS45_MODE_NATIVE);
	CHECK(g_cfg.insert_into_game == 1);
	CHECK(g_cfg.allow_insert_combo == 1);
	CHECK(g_cfg.bt_ps_combo == DS45_PSCOMBO_SELECT_START);
	CHECK(has_mark("config_MODE_missing_using_NATIVE"));
	CHECK(!has_mark("config_MODE_invalid_using_NATIVE"));
	CHECK(has_hex("cfg_insert_into_game", 1));
	CHECK(has_hex("cfg_allow_insert_combo", 1));

	/* Unknown MODE must not silently become legacy AUTO. */
	reset();
	set_config("MODE = AUTO\nMODE = BOGUS\nINSERT_INTO_GAME = 1\n");
	CHECK(ds45_config_load(&g_cfg, "invalid") == 0);
	CHECK(g_cfg.mode == DS45_MODE_NATIVE);
	CHECK(has_mark("config_MODE_invalid_using_NATIVE"));
	CHECK(!has_mark("config_MODE_missing_using_NATIVE"));
	CHECK(has_hex("cfg_mode", DS45_MODE_NATIVE));
	CHECK(has_hex("cfg_insert_into_game", 1));

	/* Explicit legacy MODE stays opt-in, but safety guards remain off unless
	 * the file explicitly enables them. */
	reset();
	set_config("MODE = auto\n");
	CHECK(ds45_config_load(&g_cfg, "legacy") == 0);
	CHECK(g_cfg.mode == DS45_MODE_AUTO);
	CHECK(g_cfg.insert_into_game == 0);
	CHECK(g_cfg.allow_insert_combo == 0);
	CHECK(!has_mark("config_MODE_missing_using_NATIVE"));
	CHECK(!has_mark("config_MODE_invalid_using_NATIVE"));
	CHECK(has_hex("cfg_mode", DS45_MODE_AUTO));
	CHECK(has_hex("cfg_insert_into_game", 0));

	/* Explicit boolean guards are normalized. */
	reset();
	set_config("MODE = USB\nINSERT_INTO_GAME = 2\nALLOW_INSERT_COMBO = -1\n"
	           "BT_PS_COMBO = L3_R3\n");
	CHECK(ds45_config_load(&g_cfg, "normalize") == 0);
	CHECK(g_cfg.mode == DS45_MODE_USB);
	CHECK(g_cfg.insert_into_game == 1);
	CHECK(g_cfg.allow_insert_combo == 1);
	CHECK(g_cfg.bt_ps_combo == DS45_PSCOMBO_L3_R3);
	CHECK(has_hex("cfg_insert_into_game", 1));
	CHECK(has_hex("cfg_allow_insert_combo", 1));
	CHECK(has_hex("cfg_bt_ps_combo", DS45_PSCOMBO_L3_R3));

	/* A commented-out MODE is a missing MODE. */
	reset();
	set_config("# MODE = AUTO\nENABLE = 1\n");
	CHECK(ds45_config_load(&g_cfg, "commented") == 0);
	CHECK(g_cfg.mode == DS45_MODE_NATIVE);
	CHECK(has_mark("config_MODE_missing_using_NATIVE"));

	/* Unknown combo spelling disables it rather than picking a substitute. */
	reset();
	set_config("BT_PS_COMBO = UNKNOWN\n");
	CHECK(ds45_config_load(&g_cfg, "combo") == 0);
	CHECK(g_cfg.bt_ps_combo == DS45_PSCOMBO_NONE);
	CHECK(has_hex("cfg_bt_ps_combo", DS45_PSCOMBO_NONE));

	/* ENABLE=0 still permits the explicit inert mode. */
	reset();
	set_config("ENABLE = 0\nMODE = BT\n");
	CHECK(ds45_config_load(&g_cfg, "disabled") == 0);
	CHECK(g_cfg.enable == 0);
	CHECK(g_cfg.mode == DS45_MODE_BT);

	return 0;
}
