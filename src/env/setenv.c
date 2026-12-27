#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <stdint.h>

int __env_rm_add(char *old, char *new)
{
	static char **env_alloced;
	static size_t env_alloced_n;
	size_t i, empty;
	char **t;

	empty = env_alloced_n;
	for (i=0; i < env_alloced_n; i++) {
		if (old && env_alloced[i] == old) {
			env_alloced[i] = new;
			free(old);
			return 0;
		}
		if (!env_alloced[i] && empty == env_alloced_n) empty = i;
	}
	if (!new) return 0;
	if (empty < env_alloced_n) {
		env_alloced[empty] = new;
		return 0;
	}
	if (env_alloced_n == SIZE_MAX / sizeof *t) {
		errno = ENOMEM;
		return -1;
	}
	t = realloc(env_alloced, sizeof *t * (env_alloced_n+1));
	if (!t) return -1;
	(env_alloced = t)[env_alloced_n++] = new;
	return 0;
}

int setenv(const char *var, const char *value, int overwrite)
{
	char *s;
	size_t l1, l2, i;

	if (!var || !(l1 = __strchrnul(var, '=') - var) || var[l1]) {
		errno = EINVAL;
		return -1;
	}
	i = __env_find(var, l1);
	if (!overwrite && __environ && __environ[i]) return 0;

	l2 = strlen(value);
	s = malloc(l1+l2+2);
	if (!s) return -1;
	memcpy(s, var, l1);
	s[l1] = '=';
	memcpy(s+l1+1, value, l2+1);
	return __putenv(s, i, s);
}
