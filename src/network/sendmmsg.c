#define _GNU_SOURCE
#include <sys/socket.h>
#include <limits.h>
#include <errno.h>
#include "syscall.h"

int sendmmsg(int fd, struct mmsghdr *msgvec, unsigned int vlen, unsigned int flags)
{
	long result;
	unsigned int i;
	ssize_t sent;

	if (!vlen) return 0;
	if (vlen > INT_MAX) return __syscall_ret(-EINVAL);
	result = __syscall_cp(SYS_sendmmsg, fd, msgvec, vlen, flags);
	if (result != -ENOSYS) return __syscall_ret(result);

	for (i = 0; i < vlen; i++) {
		sent = sendmsg(fd, &msgvec[i].msg_hdr, flags);
		if (sent < 0) return i ? (int)i : -1;
		msgvec[i].msg_len = sent;
	}
	return (int)i;
}
