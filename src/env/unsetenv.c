#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <stdint.h>
#include <unistd.h>

static int dummy(char *old, char *new) { return 0; }
weak_alias(dummy, __env_rm_add);

int unsetenv(const char *name)
{
	size_t l;
	char **e, **eo;
	char *entry, *kept = NULL;
	uintptr_t address = (uintptr_t)name;

	if (!name || !(l = __strchrnul(name, '=') - name) || name[l]) {
		errno = EINVAL;
		return -1;
	}
	if (!__environ) return 0;
	eo = __environ + __env_find(name, l);
	if (!*eo) return 0;
	for (e = eo; *e; e++) {
		entry = *e;
		if (*entry == *name && !strncmp(name, entry, l) && entry[l] == '=') {
			if (address >= (uintptr_t)entry &&
			    address - (uintptr_t)entry <= strlen(entry))
				kept = entry;
			else
				__env_rm_add(entry, 0);
		} else {
			*eo++ = entry;
		}
	}
	*eo = 0;
	if (kept) __env_rm_add(kept, 0);
	return 0;
}
