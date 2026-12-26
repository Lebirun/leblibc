#include <dirent.h>
#include <errno.h>
#include <string.h>
#include <stddef.h>
#include "__dirent.h"
#include "lock.h"

int readdir_r(DIR *restrict dir, struct dirent *restrict buf, struct dirent **restrict result)
{
	struct dirent *de;
	int errno_save = errno;
	int ret;
	size_t length;
	
	LOCK(dir->lock);
	errno = 0;
	de = __readdir_unlocked(dir);
	ret = errno;
	*result = NULL;
	if (de) {
		length = strlen(de->d_name) + 1;
		if (length > sizeof(buf->d_name)) ret = ENAMETOOLONG;
		else {
			memcpy(buf, de, offsetof(struct dirent, d_name) + length);
			*result = buf;
		}
	}
	UNLOCK(dir->lock);
	errno = errno_save;
	return ret;
}
