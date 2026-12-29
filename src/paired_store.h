/* Recoverable persistence of address metadata, never Bluetooth keys. */
#ifndef DS45_PAIRED_STORE_H
#define DS45_PAIRED_STORE_H
#include <stddef.h>
#include <stdint.h>

#define DS45_STORE_MAX 8
#define DS45_STORE_PRIMARY "/dev_hdd0/plugins/ds45pad/ds5_paired.bin"
#define DS45_STORE_BACKUP  DS45_STORE_PRIMARY ".bak"
#define DS45_STORE_TEMP    DS45_STORE_PRIMARY ".tmp"
#define DS45_STORE_BACKUP_TEMP DS45_STORE_PRIMARY ".bak.tmp"

/* Callback status: 0 success, 1 not found, -1 other error. Rename must be
 * atomic for a single name change; replacing an existing target is NOT needed.
 * One writer only. All paths are fixed and belong to this store. */
struct ds45_pair_io {
	void *user;
	int (*open)(void *, const char *, int write, int *fd);
	int (*read)(void *, int, void *, size_t, size_t *);
	int (*write)(void *, int, const void *, size_t, size_t *);
	int (*sync)(void *, int);
	int (*close)(void *, int);
	int (*remove)(void *, const char *);
	int (*rename)(void *, const char *, const char *);
};
enum ds45_pair_result {
	DS45_PAIR_OK = 0,
	DS45_PAIR_RECOVERED = 1,
	DS45_PAIR_MISSING = 2,
	DS45_PAIR_UNBACKED = 3,  /* Valid primary; establish a backup on the poll thread. */
	DS45_PAIR_INVALID = -1,
	DS45_PAIR_READ_FAILED = -2,
	DS45_PAIR_WRITE_FAILED = -3,
	DS45_PAIR_SYNC_FAILED = -4,
	DS45_PAIR_CLOSE_FAILED = -5,
	DS45_PAIR_VERIFY_FAILED = -6,
	DS45_PAIR_ROTATE_FAILED = -7,
	DS45_PAIR_COMMIT_FAILED = -8
};
int ds45_pair_address_valid(uint64_t address);
int ds45_pair_list_valid(const uint64_t *known, unsigned count);
/* Outputs are cleared on failure; a partial/oversized file is never accepted. */
int ds45_pair_load(const struct ds45_pair_io *, uint64_t *known, unsigned *count);
int ds45_pair_save(const struct ds45_pair_io *, const uint64_t *, unsigned count);
/* CellFS adapter, linked only into the VSH plugin. */
extern const struct ds45_pair_io ds45_pair_fs;
#endif
