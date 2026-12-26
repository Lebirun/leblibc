#include "stdio_impl.h"
#include <string.h>
#include <stdlib.h>
#include <inttypes.h>
#include <errno.h>
#include <limits.h>

ssize_t getdelim(char **restrict s, size_t *restrict n, int delim, FILE *restrict f)
{
	char *tmp;
	unsigned char *z;
	size_t k, m, needed;
	size_t i=0;
	int c;

	FLOCK(f);

	if (!n || !s) {
		f->mode |= f->mode-1;
		f->flags |= F_ERR;
		FUNLOCK(f);
		errno = EINVAL;
		return -1;
	}

	if (!*s) *n=0;
	delim = (unsigned char)delim;

	for (;;) {
		if (f->rpos != f->rend) {
			z = memchr(f->rpos, delim, f->rend - f->rpos);
			k = z ? z - f->rpos + 1 : f->rend - f->rpos;
		} else {
			z = 0;
			k = 0;
		}
		if (k > SSIZE_MAX - i || (!k && i == SSIZE_MAX)) {
			errno = EOVERFLOW;
			goto fail;
		}
		needed = i + (k ? k : 1) + 1;
		if (needed > *n) {
			m = needed;
			if (!z && m < SIZE_MAX / 4) m += m / 2;
			tmp = realloc(*s, m);
			if (!tmp && m != needed) {
				m = needed;
				tmp = realloc(*s, m);
			}
			if (!tmp) goto fail;
			*s = tmp;
			*n = m;
		}
		if (k) {
			memcpy(*s+i, f->rpos, k);
			f->rpos += k;
			i += k;
		}
		if (z) break;
		if (k) continue;
		if ((c = getc_unlocked(f)) == EOF) {
			if (!i || !feof(f)) {
				FUNLOCK(f);
				return -1;
			}
			break;
		}

		(*s)[i++] = c;
		if (c == delim) break;
	}
	(*s)[i] = 0;

	FUNLOCK(f);

	return i;

fail:
	if (i < *n) (*s)[i] = 0;
	f->flags |= F_ERR;
	FUNLOCK(f);
	return -1;
}

weak_alias(getdelim, __getdelim);
