/* CellFS boundary for paired_store.c. No SDK code is needed by the core. */
#include <cell/cell_fs.h>
#include "paired_store.h"

/* CELL_ENOENT (0x80010006), the CellFS missing-file status. */
#define DS45_FS_NOENT ((int)0x80010006U)
static int result(int r)
{
	return r == CELL_FS_SUCCEEDED ? 0 : r == DS45_FS_NOENT ? 1 : -1;
}
static int pair_open(void *user, const char *path, int write, int *fd)
{
	(void)user;
	return result(cellFsOpen(path, write ? CELL_FS_O_WRONLY | CELL_FS_O_CREAT |
	                        CELL_FS_O_TRUNC : CELL_FS_O_RDONLY, fd, NULL, 0));
}
static int pair_read(void *user, int fd, void *data, size_t size, size_t *done)
{
	uint64_t count = 0;
	int r;
	(void)user;
	r = cellFsRead(fd, data, (uint64_t)size, &count);
	if (count > size)
		return -1;
	*done = (size_t)count;
	return result(r);
}
static int pair_write(void *user, int fd, const void *data, size_t size, size_t *done)
{
	uint64_t count = 0;
	int r;
	(void)user;
	r = cellFsWrite(fd, data, (uint64_t)size, &count);
	if (count > size)
		return -1;
	*done = (size_t)count;
	return result(r);
}
static int pair_sync(void *user, int fd)
{
	(void)user;
	return result(cellFsFsync(fd));
}
static int pair_close(void *user, int fd)
{
	(void)user;
	return result(cellFsClose(fd));
}
static int pair_remove(void *user, const char *path)
{
	(void)user;
	return result(cellFsUnlink(path));
}
static int pair_rename(void *user, const char *from, const char *to)
{
	(void)user;
	return result(cellFsRename(from, to));
}
const struct ds45_pair_io ds45_pair_fs = {
	NULL, pair_open, pair_read, pair_write, pair_sync, pair_close, pair_remove, pair_rename
};
