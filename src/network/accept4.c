#define _GNU_SOURCE
#include <sys/socket.h>
#include <errno.h>
#include <fcntl.h>
#include "syscall.h"

int accept4(int fd, struct sockaddr *restrict addr, socklen_t *restrict len, int flg)
{
	int ret;
	long result;

	if (!flg) return accept(fd, addr, len);
	ret = socketcall_cp(accept4, fd, addr, len, flg, 0, 0);
	if (ret>=0 || (errno != ENOSYS && errno != EINVAL)) return ret;
	if (flg & ~(SOCK_CLOEXEC|SOCK_NONBLOCK)) {
		errno = EINVAL;
		return -1;
	}
	ret = accept(fd, addr, len);
	if (ret<0) return ret;
	result = 0;
	if (flg & SOCK_CLOEXEC)
		result = __syscall(SYS_fcntl, ret, F_SETFD, FD_CLOEXEC);
	if (!result && (flg & SOCK_NONBLOCK)) {
		result = __syscall(SYS_fcntl, ret, F_GETFL);
		if (result >= 0)
			result = __syscall(SYS_fcntl, ret, F_SETFL, result | O_NONBLOCK);
	}
	if (result < 0) {
		__syscall(SYS_close, ret);
		return __syscall_ret(result);
	}
	return ret;
}
