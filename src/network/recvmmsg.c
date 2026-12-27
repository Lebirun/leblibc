#define _GNU_SOURCE
#include <sys/socket.h>
#include <limits.h>
#include <errno.h>
#include <stdint.h>
#include <time.h>
#include <poll.h>
#include <fcntl.h>
#include "syscall.h"

static int recv_batch(int fd, struct mmsghdr *messages, unsigned int count,
                      unsigned int flags, struct timespec *timeout)
{
	struct timespec deadline, left, now;
	struct pollfd pfd = { .fd = fd, .events = POLLIN };
	unsigned int received, receive_flags;
	ssize_t result;
	int timed;
	int status;

	timed = timeout && !(flags & MSG_DONTWAIT);
	if (timed) {
		status = fcntl(fd, F_GETFL);
		if (status < 0) return -1;
		timed = !(status & O_NONBLOCK);
	}
	if (timed) {
		if (clock_gettime(CLOCK_MONOTONIC, &now) < 0) return -1;
		if (__builtin_add_overflow(now.tv_sec, timeout->tv_sec, &deadline.tv_sec))
			return __syscall_ret(-EOVERFLOW);
		deadline.tv_nsec = now.tv_nsec + timeout->tv_nsec;
		if (deadline.tv_nsec >= 1000000000L) {
			if (__builtin_add_overflow(deadline.tv_sec, 1, &deadline.tv_sec))
				return __syscall_ret(-EOVERFLOW);
			deadline.tv_nsec -= 1000000000L;
		}
	}
	left = (struct timespec){0};
	result = 0;
	for (received = 0; received < count; received++) {
		receive_flags = flags & ~MSG_WAITFORONE;
		if (received && (flags & MSG_WAITFORONE)) receive_flags |= MSG_DONTWAIT;
		for (;;) {
			result = recvmsg(fd, &messages[received].msg_hdr,
			                 receive_flags | (timed ? MSG_DONTWAIT : 0));
			if (!timed || result >= 0 || errno != EAGAIN ||
			    (receive_flags & MSG_DONTWAIT)) break;
			if (clock_gettime(CLOCK_MONOTONIC, &now) < 0) break;
			left.tv_sec = deadline.tv_sec - now.tv_sec;
			left.tv_nsec = deadline.tv_nsec - now.tv_nsec;
			if (left.tv_nsec < 0) {
				left.tv_nsec += 1000000000L;
				left.tv_sec--;
			}
			if (left.tv_sec < 0 || (!left.tv_sec && !left.tv_nsec)) {
				*timeout = (struct timespec){0};
				return (int)received;
			}
			result = ppoll(&pfd, 1, &left, NULL);
			if (!result) {
				*timeout = (struct timespec){0};
				return (int)received;
			}
			if (result < 0) break;
		}
		if (result < 0) break;
		messages[received].msg_len = result;
	}
	if (received && timed && clock_gettime(CLOCK_MONOTONIC, &now) == 0) {
		left.tv_sec = deadline.tv_sec - now.tv_sec;
		left.tv_nsec = deadline.tv_nsec - now.tv_nsec;
		if (left.tv_nsec < 0) {
			left.tv_nsec += 1000000000L;
			left.tv_sec--;
		}
		*timeout = left.tv_sec < 0 ? (struct timespec){0} : left;
	}
	return received ? (int)received : (int)result;
}

int recvmmsg(int fd, struct mmsghdr *messages, unsigned int count,
             unsigned int flags, struct timespec *timeout)
{
	long result;
#ifdef SYS_recvmmsg_time64
	int64_t time64[2];
#endif
#if LONG_MAX > INT_MAX
	unsigned int i;
#endif

	if (!count) return 0;
	if (!messages) return __syscall_ret(-EFAULT);
	if (count > INT_MAX || (timeout && (timeout->tv_sec < 0 ||
	    timeout->tv_nsec < 0 || timeout->tv_nsec >= 1000000000L)))
		return __syscall_ret(-EINVAL);
#if LONG_MAX > INT_MAX
	for (i = 0; i < count; i++)
		messages[i].msg_hdr.__pad1 = messages[i].msg_hdr.__pad2 = 0;
#endif
#ifdef SYS_recvmmsg_time64
	if (timeout) {
		time64[0] = timeout->tv_sec;
		time64[1] = timeout->tv_nsec;
	}
	result = __syscall_cp(SYS_recvmmsg_time64, fd, messages, count, flags,
	                      timeout ? time64 : NULL);
	if (result >= 0 && timeout) {
		timeout->tv_sec = time64[0];
		timeout->tv_nsec = time64[1];
	}
#else
	result = __syscall_cp(SYS_recvmmsg, fd, messages, count, flags, timeout);
#endif
	if (result != -ENOSYS) return __syscall_ret(result);
	return recv_batch(fd, messages, count, flags, timeout);
}
