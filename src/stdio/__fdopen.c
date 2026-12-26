#include "stdio_impl.h"
#include <stdlib.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>
#include "libc.h"

FILE *__fdopen(int fd, const char *mode)
{
	FILE *f;
	struct winsize wsz;
	int flags;
	int wanted;
	int result;

	
	if (!*mode || !strchr("rwa", *mode)) {
		errno = EINVAL;
		return 0;
	}

	
	flags = fcntl(fd, F_GETFL);
	if (flags < 0) return 0;
	wanted = __fmodeflags(mode) & O_ACCMODE;
	if ((flags & O_PATH) || ((flags & O_ACCMODE) != O_RDWR &&
	                         (flags & O_ACCMODE) != wanted)) {
		errno = EINVAL;
		return 0;
	}
	if (!(f=malloc(sizeof *f + UNGET + BUFSIZ))) return 0;

	result = 0;
	if (strchr(mode, 'e')) result = fcntl(fd, F_SETFD, FD_CLOEXEC);
	if (!result && *mode == 'a' && !(flags & O_APPEND))
		result = fcntl(fd, F_SETFL, flags | O_APPEND);
	if (result < 0) {
		free(f);
		return 0;
	}

	
	memset(f, 0, sizeof *f);

	
	if (!strchr(mode, '+')) f->flags = (*mode == 'r') ? F_NOWR : F_NORD;

	
	if (*mode == 'a' || (flags & O_APPEND)) f->flags |= F_APP;

	f->fd = fd;
	f->buf = (unsigned char *)f + sizeof *f + UNGET;
	f->buf_size = BUFSIZ;

	
	f->lbf = EOF;
	if (!(f->flags & F_NOWR) && !__syscall(SYS_ioctl, fd, TIOCGWINSZ, &wsz))
		f->lbf = '\n';

	
	f->read = __stdio_read;
	f->write = __stdio_write;
	f->seek = __stdio_seek;
	f->close = __stdio_close;

	if (!libc.threaded) f->lock = -1;

	
	return __ofl_add(f);
}

weak_alias(__fdopen, fdopen);
