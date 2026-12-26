#include "stdio_impl.h"
#include <string.h>
#include <errno.h>
#include <stdint.h>

size_t __fwritex(const unsigned char *restrict s, size_t l, FILE *restrict f)
{
	const unsigned char *newline;
	size_t i = 0, n;

	if (!f->wend && __towrite(f)) return 0;

	if (l > f->wend - f->wpos) return f->write(f, s, l);

	if (f->lbf >= 0 && l) {
		if (s[l-1] == '\n') return f->write(f, s, l);
		newline = l > 1 ? __memrchr(s, '\n', l-1) : NULL;
		if (newline) {
			i = newline - s + 1;
			n = f->write(f, s, i);
			if (n < i) return n;
			s += i;
			l -= i;
		}
	}

	memcpy(f->wpos, s, l);
	f->wpos += l;
	return l+i;
}

size_t fwrite(const void *restrict src, size_t size, size_t nmemb, FILE *restrict f)
{
	size_t k, l;

	FLOCK(f);
	if (!size || !nmemb) {
		FUNLOCK(f);
		return 0;
	}
	if (nmemb > SIZE_MAX / size) {
		f->flags |= F_ERR;
		FUNLOCK(f);
		errno = EOVERFLOW;
		return 0;
	}
	l = size * nmemb;
	k = __fwritex(src, l, f);
	FUNLOCK(f);
	return k==l ? nmemb : k/size;
}

weak_alias(fwrite, fwrite_unlocked);
