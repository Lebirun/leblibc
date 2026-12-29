#include "stdio_impl.h"
#include <limits.h>
#include <errno.h>
#include <sys/stat.h>

off_t __ftello_unlocked(FILE *f)
{
	off_t adjustment = 0;
	off_t pos, current;
	struct stat st;

	if ((f->flags & F_APP) && f->wpos != f->wbase) {
		if (f->seek == __stdio_seek && fstat(f->fd, &st) == 0 &&
		    S_ISREG(st.st_mode)) {
			pos = st.st_size;
		} else {
			current = f->seek(f, 0, SEEK_CUR);
			if (current < 0) return current;
			pos = f->seek(f, 0, SEEK_END);
			if (pos >= 0 && f->seek(f, current, SEEK_SET) < 0) return -1;
		}
	} else {
		pos = f->seek(f, 0, SEEK_CUR);
	}
	if (pos < 0) return pos;

	
	if (f->rend)
		adjustment = f->rpos - f->rend;
	else if (f->wbase)
		adjustment = f->wpos - f->wbase;
	if (__builtin_add_overflow(pos, adjustment, &pos)) {
		errno = EOVERFLOW;
		return -1;
	}
	return pos;
}

off_t __ftello(FILE *f)
{
	off_t pos;
	FLOCK(f);
	pos = __ftello_unlocked(f);
	FUNLOCK(f);
	return pos;
}

long ftell(FILE *f)
{
	off_t pos = __ftello(f);
	if (pos > LONG_MAX) {
		errno = EOVERFLOW;
		return -1;
	}
	return pos;
}

weak_alias(__ftello, ftello);
