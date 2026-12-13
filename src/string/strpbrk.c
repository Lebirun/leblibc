#include <string.h>

char *strpbrk(const char *s, const char *b)
{
	if (!*b) return 0;
	if (!b[1]) return strchr(s, *b);
	s += strcspn(s, b);
	return *s ? (char *)s : 0;
}
