#include <string.h>

#if defined(__GNUC__) && defined(__x86_64__)
typedef size_t __attribute__((__may_alias__, __aligned__(1))) word;
#endif

int memcmp(const void *vl, const void *vr, size_t n)
{
	const unsigned char *l=vl, *r=vr;

	if (l == r) return 0;
#if defined(__GNUC__) && defined(__x86_64__)
	while (n >= sizeof(word) && *(const word *)l == *(const word *)r) {
		l += sizeof(word);
		r += sizeof(word);
		n -= sizeof(word);
	}
#endif
	for (; n && *l == *r; n--, l++, r++);
	return n ? *l-*r : 0;
}
