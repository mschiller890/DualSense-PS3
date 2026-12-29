/* Small filesystem with non-overwriting rename, failures and power cuts. */
#ifndef PAIR_FIXTURE_H
#define PAIR_FIXTURE_H
#include <assert.h>
#include <setjmp.h>
#include <stdint.h>
#include <string.h>
#include "../src/paired_store.h"

struct pair_test_file { int exists, dirty; size_t length; unsigned char data[128]; };
struct pair_test_fd { int used, file, write; size_t position; };
struct pair_test_fs {
	struct pair_test_file file[4];
	struct pair_test_fd fd[4];
	int calls, fail_at, cut_at, corrupt_temp, zero_write_once;
	size_t read_chunk, write_chunk;
};
static struct pair_test_fs pair_fs;
static jmp_buf pair_power_cut;
static int pair_path(const char *p)
{
	if (!strcmp(p, DS45_STORE_PRIMARY)) return 0;
	if (!strcmp(p, DS45_STORE_BACKUP)) return 1;
	if (!strcmp(p, DS45_STORE_TEMP)) return 2;
	if (!strcmp(p, DS45_STORE_BACKUP_TEMP)) return 3;
	assert(!"Unexpected store path"); return -1;
}
static int pair_checkpoint(struct pair_test_fs *fs)
{
	fs->calls++;
	if (fs->calls == fs->cut_at) longjmp(pair_power_cut, 1);
	return fs->calls == fs->fail_at;
}
static int mock_open(void *u, const char *path, int write, int *out)
{
	struct pair_test_fs *fs = u; int f = pair_path(path), i;
	if (pair_checkpoint(fs)) return -1;
	if (!write && !fs->file[f].exists) return 1;
	for (i = 0; i < 4 && fs->fd[i].used; i++);
	assert(i < 4);
	if (write) { fs->file[f].exists = 1; fs->file[f].length = 0; fs->file[f].dirty = 1; }
	fs->fd[i].used = 1; fs->fd[i].file = f; fs->fd[i].position = 0; fs->fd[i].write = write;
	*out = i; return 0;
}
static int mock_read(void *u, int fd, void *out, size_t size, size_t *done)
{
	struct pair_test_fs *fs = u; struct pair_test_fd *d = &fs->fd[fd];
	struct pair_test_file *f = &fs->file[d->file];
	if (pair_checkpoint(fs)) return -1;
	assert(d->used && !d->write && d->position <= f->length);
	if (size > f->length - d->position) size = f->length - d->position;
	if (fs->read_chunk && size > fs->read_chunk) size = fs->read_chunk;
	memcpy(out, f->data + d->position, size); d->position += size; *done = size; return 0;
}
static int mock_write(void *u, int fd, const void *in, size_t size, size_t *done)
{
	struct pair_test_fs *fs = u; struct pair_test_fd *d = &fs->fd[fd];
	struct pair_test_file *f = &fs->file[d->file];
	if (pair_checkpoint(fs)) return -1;
	assert(d->used && d->write);
	if (fs->zero_write_once) { fs->zero_write_once = 0; *done = 0; return 0; }
	if (fs->write_chunk && size > fs->write_chunk) size = fs->write_chunk;
	assert(d->position + size <= sizeof f->data);
	memcpy(f->data + d->position, in, size); f->dirty = 1; d->position += size;
	if (d->position > f->length) f->length = d->position;
	*done = size; return 0;
}
static int mock_sync(void *u, int fd)
{
	struct pair_test_fs *fs = u; assert(fs->fd[fd].used);
	if (pair_checkpoint(fs)) return -1;
	fs->file[fs->fd[fd].file].dirty = 0; return 0;
}
static int mock_close(void *u, int fd)
{
	struct pair_test_fs *fs = u; struct pair_test_fd *d = &fs->fd[fd];
	int error = pair_checkpoint(fs); assert(d->used);
	if (fs->corrupt_temp && d->write && d->file == 2 && fs->file[2].length >= 8) {
		fs->file[2].data[7] ^= 1; fs->corrupt_temp = 0;
	}
	d->used = 0; return error ? -1 : 0;
}
static int mock_remove(void *u, const char *path)
{
	struct pair_test_fs *fs = u; int f = pair_path(path);
	if (pair_checkpoint(fs)) return -1;
	if (!fs->file[f].exists) return 1;
	fs->file[f].exists = 0; return 0;
}
static int mock_rename(void *u, const char *from, const char *to)
{
	struct pair_test_fs *fs = u; int a = pair_path(from), b = pair_path(to);
	if (pair_checkpoint(fs)) return -1;
	if (!fs->file[a].exists || fs->file[b].exists) return -1;
	assert(!fs->file[a].dirty); /* Never promote an unflushed candidate. */
	fs->file[b] = fs->file[a]; fs->file[a].exists = 0; return 0;
}
static const struct ds45_pair_io pair_test_io = {
	&pair_fs, mock_open, mock_read, mock_write, mock_sync, mock_close, mock_remove, mock_rename
};
static void pair_seed(unsigned file, const uint64_t *a, unsigned count)
{
	unsigned i, j; struct pair_test_file *f = &pair_fs.file[file];
	f->exists = 1; f->dirty = 0; f->length = count * 8;
	for (i = 0; i < count; i++)
		for (j = 0; j < 8; j++) f->data[i*8+j] = (unsigned char)(a[i] >> (56-8*j));
}
static void pair_fixture_reset(void) { memset(&pair_fs, 0, sizeof pair_fs); }
#endif
