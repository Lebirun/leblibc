#define _GNU_SOURCE
#include <string.h>

char *strsep(char **str, const char *sep)
{
	char *s = *str, *end;
	if (!s) return NULL;
	if (!*sep) {
		*str = NULL;
		return s;
	}
	end = sep[1] ? s + strcspn(s, sep) : __strchrnul(s, *sep);
	if (*end) *end++ = 0;
	else end = 0;
	*str = end;
	return s;
}
