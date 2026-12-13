#include "stdio_impl.h"
#include <string.h>

int puts(const char *s)
{
	size_t len = strlen(s);
	int r;
	FLOCK(stdout);
	r = -(__fwritex((const unsigned char *)s, len, stdout) != len ||
	      putc_unlocked('\n', stdout) < 0);
	FUNLOCK(stdout);
	return r;
}
