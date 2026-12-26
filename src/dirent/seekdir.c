#include <dirent.h>
#include <unistd.h>
#include "__dirent.h"
#include "lock.h"

void seekdir(DIR *dir, long off)
{
	off_t position;

	LOCK(dir->lock);
	position = lseek(dir->fd, off, SEEK_SET);
	if (position >= 0) {
		dir->tell = position;
		dir->buf_pos = dir->buf_end = 0;
	}
	UNLOCK(dir->lock);
}
