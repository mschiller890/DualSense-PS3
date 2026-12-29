#include <stdio.h>
#include "paired_store_fixture.h"

static const uint64_t old_list[] = { UINT64_C(0x102030405060) };
static const uint64_t new_list[] = { UINT64_C(0x102030405060), UINT64_C(0x223344556677) };
static int matches(const uint64_t *a, unsigned n, const uint64_t *b, unsigned m)
{
	return n == m && !memcmp(a,b,n*sizeof *a);
}
static void assert_recoverable(int allow_missing)
{
	uint64_t known[8]; unsigned n, i; int r;
	pair_fs.fail_at = pair_fs.cut_at = 0;
	/* A fresh process does not retain handles interrupted by a power cut. */
	memset(pair_fs.fd, 0, sizeof pair_fs.fd);
	for (i=0;i<4;i++)
		if (pair_fs.file[i].dirty) pair_fs.file[i].exists=0;
	r = ds45_pair_load(&pair_test_io, known, &n);
	if (allow_missing && r == DS45_PAIR_MISSING) return;
	assert(r == DS45_PAIR_OK || r == DS45_PAIR_RECOVERED || r == DS45_PAIR_UNBACKED);
	assert(matches(known,n,old_list,1) || matches(known,n,new_list,2));
}
static void validation(void)
{
	uint64_t known[8], bad[2]; unsigned n; int r;
	pair_fixture_reset(); memset(known,0xff,sizeof known);
	assert(ds45_pair_load(&pair_test_io,known,&n) == DS45_PAIR_MISSING);
	assert(!n && !known[0] && !known[7]);
	pair_seed(2,new_list,2); /* An aligned incomplete temp is NEVER a fallback. */
	assert(ds45_pair_load(&pair_test_io,known,&n) == DS45_PAIR_MISSING);
	pair_seed(1,old_list,1);
	for (r = 0; r < 5; r++) {
		pair_seed(0,new_list,2);
		if (r == 0) pair_fs.file[0].length = 0;
		if (r == 1) pair_fs.file[0].length = 9;
		if (r == 2) pair_fs.file[0].length = 65;
		if (r == 3) pair_fs.file[0].data[0] = 1;
		if (r == 4) pair_seed(0,(uint64_t[]){old_list[0],old_list[0]},2);
		assert(ds45_pair_load(&pair_test_io,known,&n) == DS45_PAIR_RECOVERED);
		assert(matches(known,n,old_list,1));
	}
	/* A temporary read error is not proof the primary is corrupt. */
	pair_seed(0,new_list,2); pair_fs.fail_at=pair_fs.calls+1;
	assert(ds45_pair_load(&pair_test_io,known,&n) == DS45_PAIR_READ_FAILED);
	assert(!n && !known[0]); pair_fs.fail_at=0;
	bad[0] = 0; bad[1] = UINT64_C(0xffffffffffff);
	assert(!ds45_pair_list_valid(bad,1)); assert(!ds45_pair_list_valid(bad+1,1));
	assert(!ds45_pair_list_valid(new_list,0)); assert(!ds45_pair_list_valid(new_list,9));
	assert(ds45_pair_save(&pair_test_io,bad,1) == DS45_PAIR_INVALID);
	assert(ds45_pair_save(&pair_test_io,new_list,0) == DS45_PAIR_INVALID);
}
static void full_capacity(void)
{
	uint64_t full[8], known[8]; unsigned i,n;
	pair_fixture_reset();
	for (i=0;i<8;i++) full[i]=UINT64_C(0x102030405060)+i;
	assert(ds45_pair_save(&pair_test_io,full,8) == DS45_PAIR_OK);
	assert(pair_fs.file[0].length == 64 && pair_fs.file[1].length == 64);
	assert(ds45_pair_load(&pair_test_io,known,&n) == DS45_PAIR_OK && matches(full,8,known,n));
}
static void successful_and_recovery(void)
{
	uint64_t known[8]; unsigned n;
	pair_fixture_reset(); pair_seed(0,old_list,1);
	assert(ds45_pair_load(&pair_test_io,known,&n) == DS45_PAIR_UNBACKED && n == 1);
	pair_fs.read_chunk = 3; pair_fs.write_chunk = 3;
	assert(ds45_pair_save(&pair_test_io,new_list,2) == DS45_PAIR_OK);
	assert(pair_fs.file[0].length == 16 && pair_fs.file[1].length == 8);
	assert(!pair_fs.file[0].data[0] && !pair_fs.file[0].data[1]);
	assert(pair_fs.file[0].data[2] == 0x10);
	assert(ds45_pair_load(&pair_test_io,known,&n) == DS45_PAIR_OK && matches(known,n,new_list,2));
	pair_fs.file[0].length = 3;
	assert(ds45_pair_load(&pair_test_io,known,&n) == DS45_PAIR_RECOVERED && matches(known,n,old_list,1));
	assert(ds45_pair_save(&pair_test_io,known,n) == DS45_PAIR_OK);
	assert(ds45_pair_load(&pair_test_io,known,&n) == DS45_PAIR_OK && matches(known,n,old_list,1));
	pair_fixture_reset();
	assert(ds45_pair_save(&pair_test_io,new_list,2) == DS45_PAIR_OK);
	assert(pair_fs.file[0].exists && pair_fs.file[1].exists);
	pair_fs.file[0].exists = 0;
	assert(ds45_pair_load(&pair_test_io,known,&n) == DS45_PAIR_RECOVERED && matches(known,n,new_list,2));
}
static void seed_case(int kind)
{
	pair_fixture_reset(); pair_fs.read_chunk = 3; pair_fs.write_chunk = 3;
	if (kind == 0) { pair_seed(0,old_list,1); pair_seed(1,old_list,1); }
	if (kind == 1) { pair_seed(0,old_list,1); pair_fs.file[0].length = 3; pair_seed(1,old_list,1); }
}
static void cut_case(int kind, int cut)
{
	seed_case(kind); pair_fs.cut_at = cut;
	if (setjmp(pair_power_cut) == 0)
		(void)ds45_pair_save(&pair_test_io,new_list,2);
	assert_recoverable(kind == 2);
}
static void operation_failures_and_power_cuts(void)
{
	int kind, total, at, r; uint64_t known[8]; unsigned n;
	unsigned cases = 0;
	for (kind = 0; kind < 3; kind++) {
		seed_case(kind);
		assert(ds45_pair_save(&pair_test_io,new_list,2) == DS45_PAIR_OK);
		total = pair_fs.calls;
		for (at = 1; at <= total; at++) {
			seed_case(kind); pair_fs.fail_at = at;
			r = ds45_pair_save(&pair_test_io,new_list,2);
			pair_fs.fail_at = 0;
			if (kind != 2 || pair_fs.file[1].exists || pair_fs.file[0].exists) {
				/* Missing-file bootstrap may still have no committed list. */
				int loaded = ds45_pair_load(&pair_test_io,known,&n);
				if (!(kind == 2 && loaded == DS45_PAIR_MISSING)) {
					assert(loaded == DS45_PAIR_OK || loaded == DS45_PAIR_RECOVERED || loaded == DS45_PAIR_UNBACKED);
					assert(matches(known,n,old_list,1) || matches(known,n,new_list,2));
				}
			}
			if (r == DS45_PAIR_OK) {
				assert(ds45_pair_load(&pair_test_io,known,&n) == DS45_PAIR_OK);
				assert(matches(known,n,new_list,2));
			}
			/* Retry after the injected error must succeed with a good backup. */
			assert(ds45_pair_save(&pair_test_io,new_list,2) == DS45_PAIR_OK);
			assert_recoverable(0);
			cut_case(kind,at); cases += 2;
		}
	}
	printf("PASS paired store: %u operation-failure/power-cut cases\n", cases);
}
static void verified_bytes_not_just_valid_addresses(void)
{
	pair_fixture_reset(); pair_seed(0,old_list,1); pair_fs.zero_write_once = 1;
	assert(ds45_pair_save(&pair_test_io,new_list,2) == DS45_PAIR_WRITE_FAILED);
	assert_recoverable(0);
	pair_fixture_reset(); pair_seed(0,old_list,1); pair_fs.corrupt_temp = 1;
	assert(ds45_pair_save(&pair_test_io,new_list,2) == DS45_PAIR_VERIFY_FAILED);
	assert_recoverable(0);
}
int main(void)
{
	validation(); full_capacity(); successful_and_recovery();
	operation_failures_and_power_cuts(); verified_bytes_not_just_valid_addresses();
	return 0;
}
