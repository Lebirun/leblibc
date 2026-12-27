#include <dirent.h>
#include <errno.h>
#include <stdlib.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "__dirent.h"
#include "syscall.h"
#include "lock.h"

struct dirent *__readdir_unlocked(DIR *dir)
{
	struct dirent *de;
	char *resized;
	int len;
	size_t capacity;
	size_t remaining;
	size_t header;
	
	if (dir->buf_pos >= dir->buf_end) {
		if (!dir->buf) {
			dir->buf_capacity = 512;
			dir->buf = malloc(dir->buf_capacity);
			if (!dir->buf) return 0;
		}
		for (;;) {
			len = __syscall(SYS_getdents64, dir->fd, dir->buf,
			                dir->buf_capacity);
			if (len != -EINVAL) break;
			if (dir->buf_capacity == USHRT_MAX) {
				errno = EINVAL;
				return 0;
			}
			capacity = dir->buf_capacity * 2;
			if (capacity > USHRT_MAX) capacity = USHRT_MAX;
			resized = realloc(dir->buf, capacity);
			if (!resized) return 0;
			dir->buf = resized;
			dir->buf_capacity = capacity;
		}
		if (len <= 0) {
			if (len < 0) errno = -len;
			return 0;
		}
		dir->buf_end = len;
		dir->buf_pos = 0;
	}
	remaining = dir->buf_end - dir->buf_pos;
	header = offsetof(struct dirent, d_name);
	de = (void *)(dir->buf + dir->buf_pos);
	if (remaining <= header || de->d_reclen <= header ||
	    de->d_reclen > remaining ||
	    !memchr(de->d_name, 0, de->d_reclen - header)) {
		dir->buf_pos = dir->buf_end;
		errno = EIO;
		return 0;
	}
	dir->buf_pos += de->d_reclen;
	dir->tell = de->d_off;
	return de;
}

struct dirent *readdir(DIR *dir)
{
	struct dirent *entry;

	LOCK(dir->lock);
	entry = __readdir_unlocked(dir);
	UNLOCK(dir->lock);
	return entry;
}
