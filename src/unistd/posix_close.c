#include <unistd.h>
#include <errno.h>

int posix_close(int fd, int flags)
{
	if (flags != POSIX_CLOSE_RESTART) {
		errno = EINVAL;
		return -1;
	}
	return close(fd);
}
