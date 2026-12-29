/* Host boundary only; this is not a replacement PS3 SDK header. */
#ifndef DS45_TEST_CELL_FS_H
#define DS45_TEST_CELL_FS_H
#include <stdint.h>
#define CELL_FS_SUCCEEDED 0
#define CELL_FS_O_RDONLY 0
#define CELL_FS_O_WRONLY 1
#define CELL_FS_O_CREAT 0x200
#define CELL_FS_O_TRUNC 0x400
int cellFsOpen(const char *, int, int *, const void *, uint64_t);
int cellFsRead(int, void *, uint64_t, uint64_t *);
int cellFsWrite(int, const void *, uint64_t, uint64_t *);
int cellFsFsync(int);
int cellFsClose(int);
int cellFsRename(const char *, const char *);
int cellFsUnlink(const char *);
#endif
