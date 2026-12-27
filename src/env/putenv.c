#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int dummy(char *old, char *new) { return 0; }
weak_alias(dummy, __env_rm_add);

int __putenv(char *s, size_t i, char *r)
{
	static char **oldenv;
	char **newenv;
	char *tmp;

	if (__environ && __environ[i]) {
		tmp = __environ[i];
		if (tmp == s) return 0;
		if (__env_rm_add(tmp, r) < 0) {
			free(r);
			return -1;
		}
		__environ[i] = s;
		return 0;
	}
	if (r && __env_rm_add(0, r) < 0) {
		free(r);
		return -1;
	}
	if (__environ == oldenv) {
		newenv = realloc(oldenv, sizeof *newenv * (i+2));
		if (!newenv) goto oom;
	} else {
		newenv = malloc(sizeof *newenv * (i+2));
		if (!newenv) goto oom;
		if (i) memcpy(newenv, __environ, sizeof *newenv * i);
		free(oldenv);
	}
	newenv[i] = s;
	newenv[i+1] = 0;
	__environ = oldenv = newenv;
	return 0;
oom:
	if (r) __env_rm_add(r, 0);
	return -1;
}

int putenv(char *s)
{
	size_t l = __strchrnul(s, '=') - s;
	if (!l || !s[l]) return unsetenv(s);
	return __putenv(s, __env_find(s, l), 0);
}
