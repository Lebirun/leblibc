#include <string.h>

char *strtok_r(char *restrict s, const char *restrict sep, char **restrict p)
{
	unsigned char set[32];
	const unsigned char *c;
	char *end;

	if (!s && !(s = *p)) return NULL;
	if (!*sep) {
		*p = NULL;
		return *s ? s : NULL;
	}
	if (!sep[1]) {
		while (*s == *sep) s++;
		end = __strchrnul(s, *sep);
	} else {
		memset(set, 0, sizeof set);
		for (c = (const unsigned char *)sep; *c; c++)
			set[*c >> 3] |= 1U << (*c & 7);
		c = (const unsigned char *)s;
		while (set[*c >> 3] & (1U << (*c & 7))) c++;
		s = (char *)c;
		while (*c && !(set[*c >> 3] & (1U << (*c & 7)))) c++;
		end = (char *)c;
	}
	if (!*s) return *p = NULL;
	if (*end) *end++ = 0;
	else end = NULL;
	*p = end;
	return s;
}

weak_alias(strtok_r, __strtok_r);
