#include <sys/eventfd.h>
#include <unistd.h>
#include <errno.h>
#include "syscall.h"

int eventfd(unsigned int count, int flags)
{
	int r = __syscall(SYS_eventfd2, count, flags);
#ifdef SYS_eventfd
	if (r==-ENOSYS && !flags) r = __syscall(SYS_eventfd, count);
#endif
	return __syscall_ret(r);
}

int eventfd_read(int fd, eventfd_t *value)
{
	ssize_t result;

	result = read(fd, value, sizeof(*value));
	if (result == sizeof(*value)) return 0;
	if (result >= 0) errno = EIO;
	return -1;
}

int eventfd_write(int fd, eventfd_t value)
{
	ssize_t result;

	result = write(fd, &value, sizeof(value));
	if (result == sizeof(value)) return 0;
	if (result >= 0) errno = EIO;
	return -1;
}
