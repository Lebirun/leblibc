#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include "syscall.h"

char *getcwd(char *buf, size_t size)
{
	char *result;
	size_t length;
	int allocated = !buf;
	int grow = !buf && !size;
	long ret;

	if (!size) {
		if (!allocated) {
			errno = EINVAL;
			return NULL;
		}
		size = 128;
	}

	for (;;) {
		if (allocated) {
			buf = malloc(size);
			if (!buf) return NULL;
		}
		ret = syscall(SYS_getcwd, buf, size);
		if (ret >= 0) break;
		if (!allocated) return NULL;
		free(buf);
		if (!grow || errno != ERANGE || size > SIZE_MAX/2) return NULL;
		size *= 2;
	}

	if (ret == 0 || buf[0] != '/') {
		if (allocated) free(buf);
		errno = ENOENT;
		return NULL;
	}
	if (!allocated) return buf;
	length = strlen(buf) + 1;
	if (length == size) return buf;
	result = realloc(buf, length);
	return result ? result : buf;
}
