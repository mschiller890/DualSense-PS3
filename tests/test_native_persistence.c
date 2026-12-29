/* Exercise the actual native loader/save code plus its CellFS adapter. */
#include <stdio.h>
#include <cell/cell_fs.h>
#include "paired_store_fixture.h"
#include "../src/native.c"

uint64_t ds45_test_syscall_result;
static unsigned payload_calls, recovered_marks, saved_marks, invalid_marks;
static int kernel_loaded;
static uint32_t kernel_pair_count;
static uint64_t kernel_pair_addresses[DS5P_KNOWN];
static const uint64_t initial_address = UINT64_C(0x102030405060);
#define KERNEL_RESIDENCE K(0x5c4000)
#define PAIR_RESIDENCE K(0x5c0000)

uint64_t ds45_test_sc1(uint64_t syscall, uint64_t address)
{
	assert(syscall == 6);
	if (address == DS5K_VTABLE + DS5K_VT_REPORT)
		return kernel_loaded ? KERNEL_RESIDENCE + DS5K_CTX_OFF + offsetof(struct ds5k_ctx,opd_report) : DS5K_OPD_REPORT;
	if (address == DS5K_VTABLE + DS5K_VT_READ) return DS5K_OPD_READ;
	if (address == DS5K_VTABLE + DS5K_VT_IOCTL) return DS5K_OPD_IOCTL;
	if (address == DS5K_OPD_REPORT + 8) return DS5K_TOC;
	if (address == PAIR_RESIDENCE + DS5P_CTX_OFF) return DS5P_MAGIC;
	if (address == PAIR_RESIDENCE + DS5P_CTX_OFF + offsetof(struct ds5p_ctx,n_paired))
		return (uint64_t)kernel_pair_count << 32;
	if (address >= PAIR_RESIDENCE + DS5P_CTX_OFF + offsetof(struct ds5p_ctx,paired) &&
	    address < PAIR_RESIDENCE + DS5P_CTX_OFF + offsetof(struct ds5p_ctx,paired) + sizeof kernel_pair_addresses)
		return kernel_pair_addresses[(address - (PAIR_RESIDENCE + DS5P_CTX_OFF + offsetof(struct ds5p_ctx,paired))) / 8];
	if (address == HGM_MGR_PP) return 0;
	assert(!"Unexpected kernel read"); return 0;
}
uint64_t ds45_test_sc2(uint64_t a, uint64_t b, uint64_t c)
{
	(void)a; (void)b; (void)c; assert(!"Persistence must not write kernel memory"); return 0;
}
uint64_t ds45_test_sc4(uint64_t syscall, uint64_t op, uint64_t image, uint64_t size, uint64_t result)
{
	assert(syscall == 8 && op == SC8_RUN_PAYLOAD_DYNAMIC && size == DS5K_BIN_SIZE);
	if (!payload_calls++) {
		*(uint64_t *)(uintptr_t)result = KERNEL_RESIDENCE; kernel_loaded = 1;
	} else {
		uint64_t known[DS5P_KNOWN]; unsigned i;
		memcpy(known,(char *)(uintptr_t)image + DS5P_CTX_OFF + offsetof(struct ds5p_ctx,known),sizeof known);
		assert(known[0] == initial_address);
		for (i=1;i<DS5P_KNOWN;i++) assert(known[i] == 0);
		*(uint64_t *)(uintptr_t)result = PAIR_RESIDENCE;
	}
	return 1;
}
int ds45_read_file(const char *path, char *out, int cap)
{
	assert(!strcmp(path,DS45_KERNEL_FILE) || !strcmp(path,DS45_PAIR_FILE));
	memset(out,0,(size_t)cap); return cap;
}
void ds45_boot_mark(const char *message)
{
	if (!strcmp(message,"ds5p_store_RECOVERED")) recovered_marks++;
	if (!strcmp(message,"ds5p_store_INVALID_ADDRESS") || !strcmp(message,"ds5p_store_INVALID_COUNT")) invalid_marks++;
}
void ds45_boot_mark_hex(const char *message, uint32_t value)
{
	(void)value;
	if (!strcmp(message,"ds5p_saved")) saved_marks++;
}
static int cell_result(int r) { return r == 0 ? 0 : r == 1 ? (int)0x80010006U : (int)0x8001002bU; }
int cellFsOpen(const char *path, int flags, int *fd, const void *arg, uint64_t size)
{
	(void)arg; (void)size;
	if (flags & CELL_FS_O_WRONLY) assert((flags & (CELL_FS_O_CREAT|CELL_FS_O_TRUNC)) == (CELL_FS_O_CREAT|CELL_FS_O_TRUNC));
	return cell_result(mock_open(&pair_fs,path,!!(flags & CELL_FS_O_WRONLY),fd));
}
int cellFsRead(int fd, void *data, uint64_t size, uint64_t *count)
{
	size_t done=0; int r=mock_read(&pair_fs,fd,data,(size_t)size,&done); *count=done; return cell_result(r);
}
int cellFsWrite(int fd, const void *data, uint64_t size, uint64_t *count)
{
	size_t done=0; int r=mock_write(&pair_fs,fd,data,(size_t)size,&done); *count=done; return cell_result(r);
}
int cellFsFsync(int fd) { return cell_result(mock_sync(&pair_fs,fd)); }
int cellFsClose(int fd) { return cell_result(mock_close(&pair_fs,fd)); }
int cellFsRename(const char *a, const char *b) { return cell_result(mock_rename(&pair_fs,a,b)); }
int cellFsUnlink(const char *a) { return cell_result(mock_remove(&pair_fs,a)); }

int main(void)
{
	int calls; uint64_t known[8]; unsigned n, ticks, i;
	uint64_t full[8];
	(void)pair_test_io;
	pair_fixture_reset(); pair_seed(0,&initial_address,1); pair_fs.file[0].length=3;
	pair_seed(1,&initial_address,1);
	native_load_kernel();
	assert(recovered_marks == 1 && s_nknown == 1 && s_store_needs_repair && s_pctx);
	native_poll(); /* Repair a recovered primary even without a new USB pairing. */
	assert(!s_store_needs_repair && saved_marks == 1);
	assert(ds45_pair_load(&ds45_pair_fs,known,&n) == DS45_PAIR_OK && n == 1);
	kernel_pair_count=1; kernel_pair_addresses[0]=UINT64_C(0x223344556677);
	pair_fs.zero_write_once=1;
	native_poll(); assert(s_nknown == 1 && saved_marks == 1);
	assert(ds45_pair_load(&ds45_pair_fs,known,&n) == DS45_PAIR_OK && n == 1);
	calls=pair_fs.calls; native_poll(); assert(pair_fs.calls == calls); /* Backoff. */
	for (ticks=0;ticks<101 && s_nknown!=2;ticks++) native_poll();
	assert(s_nknown == 2 && saved_marks == 2);
	assert(ds45_pair_load(&ds45_pair_fs,known,&n) == DS45_PAIR_OK && n == 2);
	calls=pair_fs.calls; native_poll(); assert(calls == pair_fs.calls);
	kernel_pair_count=2; kernel_pair_addresses[1]=0;
	native_poll(); assert(s_nknown == 2 && invalid_marks == 1 && calls == pair_fs.calls);
	kernel_pair_addresses[1]=UINT64_C(0x334455667788);
	for (ticks=0;ticks<101 && s_nknown!=3;ticks++) native_poll();
	assert(s_nknown == 3 && saved_marks == 3);
	calls=pair_fs.calls; kernel_pair_count=DS5P_KNOWN+1;
	native_poll(); assert(s_nknown == 3 && invalid_marks == 2 && calls == pair_fs.calls);
	for (i=0;i<8;i++) full[i]=UINT64_C(0x556677889900)+i;
	memcpy(s_known,full,sizeof full); s_nknown=8;
	pair_seed(0,full,8); pair_seed(1,full,8);
	kernel_pair_count=3; kernel_pair_addresses[2]=UINT64_C(0x667788990011);
	for (ticks=0;ticks<101;ticks++) native_poll();
	assert(s_nknown == 8 && saved_marks == 4 && s_known[0] == full[1]);
	assert(s_known[7] == kernel_pair_addresses[2]);
	kernel_pair_count=4; kernel_pair_addresses[3]=full[3];
	native_poll();
	assert(s_nknown == 8 && saved_marks == 5 && s_known[7] == full[3]);
	assert(ds45_pair_load(&ds45_pair_fs,known,&n) == DS45_PAIR_OK && n == 8);
	assert(known[0] == full[1] && known[7] == full[3]);
	/* A newer valid disk baseline must survive a stale in-memory list. */
	s_known[0]=initial_address; memset(s_known+1,0,7*sizeof *s_known); s_nknown=1;
	kernel_pair_count=5; kernel_pair_addresses[4]=UINT64_C(0x778899001122);
	native_poll();
	assert(s_nknown == 8 && saved_marks == 6);
	assert(ds45_pair_load(&ds45_pair_fs,known,&n) == DS45_PAIR_OK && n == 8);
	assert(known[7] == kernel_pair_addresses[4]);
	assert(known[0] != initial_address);
	/* An unreadable primary blocks saving until a later retry can read it. */
	kernel_pair_count=6; kernel_pair_addresses[5]=UINT64_C(0x889900112233);
	pair_fs.fail_at=pair_fs.calls+1; native_poll(); pair_fs.fail_at=0;
	assert(saved_marks == 6);
	for (ticks=0;ticks<101 && saved_marks!=7;ticks++) native_poll();
	assert(saved_marks == 7 && s_known[7] == kernel_pair_addresses[5]);
	puts("PASS native persistence: backup restore, repair, failed-save retry and invalid kernel data");
	return 0;
}
