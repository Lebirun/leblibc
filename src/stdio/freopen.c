#include "stdio_impl.h"
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <string.h>
#include <errno.h>

FILE *freopen(const char *restrict filename, const char *restrict mode, FILE *restrict f)
{
	int fl;
	int old_flags;
	int wanted;
	int error;
	FILE *f2;
	struct stat st;

	FLOCK(f);

	if (!*mode || !strchr("rwa", *mode)) {
		errno = EINVAL;
		goto fail;
	}
	fl = __fmodeflags(mode);
	fflush(f);

	if (!filename) {
		old_flags = fcntl(f->fd, F_GETFL);
		if (old_flags < 0) goto fail;
		wanted = fl & O_ACCMODE;
		if ((old_flags & O_ACCMODE) != O_RDWR &&
		    (old_flags & O_ACCMODE) != wanted) {
			errno = EINVAL;
			goto fail;
		}
		if (fl & O_TRUNC) {
			if (fstat(f->fd, &st) < 0) goto fail;
			if (S_ISREG(st.st_mode) &&
			    (ftruncate(f->fd, 0) < 0 || lseek(f->fd, 0, SEEK_SET) < 0))
				goto fail;
		}
		if (fcntl(f->fd, F_SETFL, (old_flags & ~O_APPEND) | (fl & O_APPEND)) < 0)
			goto fail;
		if (fcntl(f->fd, F_SETFD, fl & O_CLOEXEC ? FD_CLOEXEC : 0) < 0)
			goto fail;
		f->flags &= ~(F_NORD | F_NOWR | F_APP | F_EOF | F_ERR);
		if (wanted == O_RDONLY) f->flags |= F_NOWR;
		if (wanted == O_WRONLY) f->flags |= F_NORD;
		if (fl & O_APPEND) f->flags |= F_APP;
	} else {
		f2 = fopen(filename, mode);
		if (!f2) goto fail;
		if (f->fd < 0) {
			f->close(f);
			f->fd = f2->fd;
			f2->fd = -1;
		} else if (f2->fd == f->fd) f2->fd = -1;
		else if (__dup3(f2->fd, f->fd, fl&O_CLOEXEC)<0) goto fail2;

		f->flags = (f->flags & F_PERM) | f2->flags;
		f->lbf = f2->lbf;
		f->read = f2->read;
		f->write = f2->write;
		f->seek = f2->seek;
		f->close = f2->close;

		fclose(f2);
	}

	f->wpos = f->wbase = f->wend = 0;
	f->rpos = f->rend = 0;
	f->mode = 0;
	f->locale = 0;
	FUNLOCK(f);
	return f;

fail2:
	error = errno;
	fclose(f2);
	errno = error;
fail:
	error = errno;
	fclose(f);
	errno = error;
	return NULL;
}
