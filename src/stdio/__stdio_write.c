#include "stdio_impl.h"
#include <sys/uio.h>
#include <errno.h>

size_t __stdio_write(FILE *f, const unsigned char *buf, size_t len)
{
	struct iovec iovs[2] = {
		{ .iov_base = f->wbase, .iov_len = f->wpos-f->wbase },
		{ .iov_base = (void *)buf, .iov_len = len }
	};
	struct iovec *iov = iovs;
	size_t rem = iov[0].iov_len + iov[1].iov_len;
	int iovcnt = 2;
	ssize_t cnt;

	if (!iov->iov_len) {
		iov++;
		iovcnt--;
	} else if (len == 1 && f->wpos != f->wend) {
		*f->wpos = *buf;
		iov->iov_len++;
		iovcnt = 1;
	}
	while (rem) {
		if (iovcnt == 1 || !len)
			cnt = syscall(SYS_write, f->fd, iov->iov_base, iov->iov_len);
		else
			cnt = syscall(SYS_writev, f->fd, iov, iovcnt);
		if (cnt == rem) break;
		if (cnt <= 0) {
			if (!cnt) errno = EIO;
			f->wpos = f->wbase = f->wend = 0;
			f->flags |= F_ERR;
			return rem < len ? len-rem : 0;
		}
		rem -= cnt;
		if (cnt >= iov[0].iov_len) {
			cnt -= iov[0].iov_len;
			iov++; iovcnt--;
		}
		iov[0].iov_base = (char *)iov[0].iov_base + cnt;
		iov[0].iov_len -= cnt;
	}
	f->wend = f->buf + f->buf_size;
	f->wpos = f->wbase = f->buf;
	return len;
}
