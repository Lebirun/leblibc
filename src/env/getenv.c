#include <stdlib.h>
#include <string.h>
#include <unistd.h>

size_t __env_find(const char *name, size_t l)
{
	size_t i;
	char *entry;

	if (!__environ) return 0;
	for (i = 0; (entry = __environ[i]); i++)
		if (*entry == *name && !strncmp(name, entry, l) && entry[l] == '=')
			break;
	return i;
}

char *getenv(const char *name)
{
	size_t l = __strchrnul(name, '=') - name;
	size_t i;

	if (!l || name[l] || !__environ) return 0;
	i = __env_find(name, l);
	return __environ[i] ? __environ[i]+l+1 : 0;
}
