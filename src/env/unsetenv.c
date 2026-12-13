#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>

static void dummy(char *old, char *new) {}
weak_alias(dummy, __env_rm_add);

int unsetenv(const char *name)
{
	size_t l = __strchrnul(name, '=') - name;
	char **e, **eo;

	if (!l || name[l]) {
		errno = EINVAL;
		return -1;
	}
	if (!__environ) return 0;
	eo = __environ + __env_find(name, l);
	if (!*eo) return 0;
	__env_rm_add(*eo, 0);
	for (e = eo+1; *e; e++)
		if (**e == *name && !strncmp(name, *e, l) && (*e)[l] == '=')
			__env_rm_add(*e, 0);
		else
			*eo++ = *e;
	*eo = 0;
	return 0;
}
