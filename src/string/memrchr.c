#include <string.h>
#include <limits.h>

#if defined(__GNUC__) && defined(__x86_64__)
typedef size_t __attribute__((__may_alias__, __aligned__(1))) word;
#define ONES ((size_t)-1 / UCHAR_MAX)
#define HIGHS (ONES * (UCHAR_MAX / 2 + 1))
#endif

void *__memrchr(const void *m, int c, size_t n)
{
	const unsigned char *s = m;
#if defined(__GNUC__) && defined(__x86_64__)
	size_t mask, x;
#endif

	c = (unsigned char)c;
#if defined(__GNUC__) && defined(__x86_64__)
	mask = ONES * c;
	while (n >= sizeof(word)) {
		x = *(const word *)(s + n - sizeof(word)) ^ mask;
		if ((x - ONES) & ~x & HIGHS) break;
		n -= sizeof(word);
	}
#endif
	while (n--) if (s[n]==c) return (void *)(s+n);
	return 0;
}

weak_alias(__memrchr, memrchr);
