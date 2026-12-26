#include <stdio.h>
#include <fcntl.h>
#include <stdlib.h>
#include <errno.h>
#include "stdio_impl.h"

FILE *tmpfile(void)
{
	char s[] = "/tmp/tmpfile_XXXXXX";
	int fd;
	int result;
	FILE *f;
	for (;;) {
		__randname(s+13);
		fd = __sys_open(s, O_RDWR|O_CREAT|O_EXCL, 0600);
		if (fd >= 0) {
#ifdef SYS_unlink
			result = __syscall(SYS_unlink, s);
#else
			result = __syscall(SYS_unlinkat, AT_FDCWD, s, 0);
#endif
			if (result < 0) {
				__syscall(SYS_close, fd);
				errno = -result;
				return 0;
			}
			f = __fdopen(fd, "w+");
			if (!f) __syscall(SYS_close, fd);
			return f;
		}
		if (fd != -EEXIST) {
			errno = -fd;
			return 0;
		}
	}
}
