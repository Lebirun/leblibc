#include "stdio_impl.h"

int setvbuf(FILE *restrict f, char *restrict buf, int type, size_t size)
{
	if (type != _IONBF && type != _IOLBF && type != _IOFBF)
		return -1;
	f->lbf = EOF;

	if (type == _IONBF) {
		f->buf_size = 0;
	} else {
		if (buf && size >= UNGET) {
			f->buf = (void *)(buf + UNGET);
			f->buf_size = size - UNGET;
		}
		if (type == _IOLBF && f->buf_size)
			f->lbf = '\n';
	}

	f->flags |= F_SVB;

	return 0;
}
