#include "paired_store.h"
#include <string.h>

int ds45_pair_address_valid(uint64_t address)
{
	return address && !(address >> 48) && address != UINT64_C(0xffffffffffff);
}

int ds45_pair_list_valid(const uint64_t *known, unsigned count)
{
	unsigned i, j;
	if (!known || !count || count > DS45_STORE_MAX)
		return 0;
	for (i = 0; i < count; i++) {
		if (!ds45_pair_address_valid(known[i]))
			return 0;
		for (j = 0; j < i; j++)
			if (known[j] == known[i])
				return 0;
	}
	return 1;
}

static int same_list(const uint64_t *a, unsigned na, const uint64_t *b, unsigned nb)
{
	return na == nb && !memcmp(a, b, na * sizeof *a);
}

/* Read one byte beyond the limit: a valid prefix of an oversized file is not
 * a valid store. Decode explicitly; the legacy file is big-endian uint64s. */
static int read_one(const struct ds45_pair_io *io, const char *path,
                    uint64_t *known, unsigned *count)
{
	unsigned char raw[DS45_STORE_MAX * 8 + 1];
	size_t have = 0, got;
	unsigned i, j;
	int fd, r = io->open(io->user, path, 0, &fd), failed = 0;
	if (r)
		return r == 1 ? DS45_PAIR_MISSING : DS45_PAIR_READ_FAILED;
	while (have < sizeof raw) {
		got = 0;
		if (io->read(io->user, fd, raw + have, sizeof raw - have, &got) ||
		    got > sizeof raw - have) {
			failed = 1;
			break;
		}
		have += got;
		if (!got)
			break;
	}
	if (io->close(io->user, fd) || failed)
		return DS45_PAIR_READ_FAILED;
	if (!have || have > DS45_STORE_MAX * 8 || have % 8)
		return DS45_PAIR_INVALID;
	*count = (unsigned)(have / 8);
	for (i = 0; i < *count; i++) {
		known[i] = 0;
		for (j = 0; j < 8; j++)
			known[i] = (known[i] << 8) | raw[i * 8 + j];
	}
	return ds45_pair_list_valid(known, *count) ? DS45_PAIR_OK : DS45_PAIR_INVALID;
}

int ds45_pair_load(const struct ds45_pair_io *io, uint64_t *known, unsigned *count)
{
	uint64_t candidate[DS45_STORE_MAX];
	unsigned n = 0;
	int primary, backup;
	memset(known, 0, DS45_STORE_MAX * sizeof *known);
	*count = 0;
	primary = read_one(io, DS45_STORE_PRIMARY, candidate, &n);
	if (primary == DS45_PAIR_OK) {
		memcpy(known, candidate, n * sizeof *known);
		*count = n;
		backup = read_one(io, DS45_STORE_BACKUP, candidate, &n);
		return backup == DS45_PAIR_OK ? DS45_PAIR_OK : DS45_PAIR_UNBACKED;
	}
	/* An unreadable primary may be newer than the backup. Fail closed rather
	 * than automatically rolling that data back and repairing over it. */
	if (primary == DS45_PAIR_READ_FAILED)
		return primary;
	backup = read_one(io, DS45_STORE_BACKUP, candidate, &n);
	if (backup == DS45_PAIR_OK) {
		memcpy(known, candidate, n * sizeof *known);
		*count = n;
		return DS45_PAIR_RECOVERED;
	}
	if (primary == DS45_PAIR_MISSING && backup == DS45_PAIR_MISSING)
		return DS45_PAIR_MISSING;
	return primary == DS45_PAIR_READ_FAILED || backup == DS45_PAIR_READ_FAILED
	       ? DS45_PAIR_READ_FAILED : DS45_PAIR_INVALID;
}

static int write_verified(const struct ds45_pair_io *io, const char *path,
                          const uint64_t *known, unsigned count)
{
	unsigned char raw[DS45_STORE_MAX * 8];
	uint64_t check[DS45_STORE_MAX];
	unsigned i, j, check_count = 0;
	size_t offset = 0, done, bytes = count * 8;
	int fd, result = DS45_PAIR_OK;
	for (i = 0; i < count; i++)
		for (j = 0; j < 8; j++)
			raw[i * 8 + j] = (unsigned char)(known[i] >> (56 - 8 * j));
	if (io->open(io->user, path, 1, &fd))
		return DS45_PAIR_WRITE_FAILED;
	while (offset < bytes) {
		done = 0;
		if (io->write(io->user, fd, raw + offset, bytes - offset, &done) ||
		    !done || done > bytes - offset) {
			result = DS45_PAIR_WRITE_FAILED;
			break;
		}
		offset += done;
	}
	if (result == DS45_PAIR_OK && io->sync(io->user, fd))
		result = DS45_PAIR_SYNC_FAILED;
	if (io->close(io->user, fd) && result == DS45_PAIR_OK)
		result = DS45_PAIR_CLOSE_FAILED;
	if (result == DS45_PAIR_OK &&
	    (read_one(io, path, check, &check_count) != DS45_PAIR_OK ||
	     !same_list(known, count, check, check_count)))
		result = DS45_PAIR_VERIFY_FAILED;
	return result;
}

int ds45_pair_save(const struct ds45_pair_io *io, const uint64_t *known, unsigned count)
{
	uint64_t old[DS45_STORE_MAX], check[DS45_STORE_MAX];
	unsigned old_count = 0, check_count = 0;
	int primary, backup, r;
	if (!ds45_pair_list_valid(known, count))
		return DS45_PAIR_INVALID;
	primary = read_one(io, DS45_STORE_PRIMARY, old, &old_count);
	/* A read error is not proof the existing primary is corrupt. */
	if (primary == DS45_PAIR_READ_FAILED)
		return primary;
	r = write_verified(io, DS45_STORE_TEMP, known, count);
	if (r != DS45_PAIR_OK)
		return r;
	if (primary == DS45_PAIR_OK) {
		/* The primary stays valid while removing the older backup. Neither
		 * rename depends on destination-overwrite support from CellFS. */
		r = io->remove(io->user, DS45_STORE_BACKUP);
		if (r != 0 && r != 1)
			return DS45_PAIR_ROTATE_FAILED;
		if (io->rename(io->user, DS45_STORE_PRIMARY, DS45_STORE_BACKUP))
			return DS45_PAIR_ROTATE_FAILED;
	} else {
		backup = read_one(io, DS45_STORE_BACKUP, old, &old_count);
		if (backup == DS45_PAIR_READ_FAILED)
			return backup;
		if (backup != DS45_PAIR_OK) {
			/* Bootstrap a checked backup too, so the first successful save
			 * is recoverable. A valid existing backup is never truncated. */
			r = write_verified(io, DS45_STORE_BACKUP_TEMP, known, count);
			if (r != DS45_PAIR_OK)
				return r;
			r = io->remove(io->user, DS45_STORE_BACKUP);
			if ((r != 0 && r != 1) ||
			    io->rename(io->user, DS45_STORE_BACKUP_TEMP, DS45_STORE_BACKUP))
				return DS45_PAIR_ROTATE_FAILED;
		}
		if (primary != DS45_PAIR_MISSING && io->remove(io->user, DS45_STORE_PRIMARY))
			return DS45_PAIR_ROTATE_FAILED;
	}
	/* After rotation, loss of the primary name is recoverable via .bak.
	 * Never load .tmp: an interrupted aligned prefix can look like a list. */
	if (io->rename(io->user, DS45_STORE_TEMP, DS45_STORE_PRIMARY))
		return DS45_PAIR_COMMIT_FAILED;
	if (read_one(io, DS45_STORE_PRIMARY, check, &check_count) != DS45_PAIR_OK ||
	    !same_list(known, count, check, check_count))
		return DS45_PAIR_VERIFY_FAILED;
	return DS45_PAIR_OK;
}
