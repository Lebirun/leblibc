#define _GNU_SOURCE
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>

int vasprintf(char **s, const char *fmt, va_list ap)
{
	va_list ap2;
	char *buffer;
	int l, result;
	va_copy(ap2, ap);
	l = vsnprintf(0, 0, fmt, ap2);
	va_end(ap2);

	if (l < 0 || !(buffer = malloc(l+1U))) return -1;
	result = vsnprintf(buffer, l+1U, fmt, ap);
	if (result < 0) free(buffer);
	else *s = buffer;
	return result;
}
