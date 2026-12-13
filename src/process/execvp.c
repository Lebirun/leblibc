#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>

extern char **__environ;

int __execvpe(const char *file, char *const argv[], char *const envp[])
{
	const char *p, *z, *path;
	size_t k, segment_len, total, capacity = 0;
	char *b = 0, *candidate;
	int seen_eacces = 0;

	errno = ENOENT;
	if (!*file) return -1;

	z = __strchrnul(file, '/');
	if (*z) return execve(file, argv, envp);

	k = z-file;
	path = getenv("PATH");

	if (!path) path = "/usr/local/bin:/bin:/usr/bin";

	for(p=path; ; p=z) {
		z = __strchrnul(p, ':');
		segment_len = z-p;
		if (!segment_len) {
			execve(file, argv, envp);
		} else {
			if (k > SIZE_MAX-2 || segment_len > SIZE_MAX-k-2) {
				free(b);
				errno = ENOMEM;
				return -1;
			}
			total = segment_len+k+2;
			if (total > capacity) {
				free(b);
				b = malloc(total);
				if (!b) return -1;
				capacity = total;
				b[segment_len] = '/';
				memcpy(b+segment_len+1, file, k+1);
			}
			candidate = b+(capacity-total);
			memcpy(candidate, p, segment_len);
			execve(candidate, argv, envp);
		}
		switch (errno) {
		case EACCES:
			seen_eacces = 1;
		case ENOENT:
		case ENOTDIR:
			break;
		default:
			free(b);
			return -1;
		}
		if (!*z++) break;
	}
	free(b);
	if (seen_eacces) errno = EACCES;
	return -1;
}

int execvp(const char *file, char *const argv[])
{
	return __execvpe(file, argv, __environ);
}

weak_alias(__execvpe, execvpe);
