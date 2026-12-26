#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>

extern char **__environ;

static int exec_script(const char *path, char *const argv[], char *const envp[])
{
	size_t i, argc, tail;
	char **args;
	int error;

	for (argc = 0; argv && argv[argc]; argc++);
	tail = argc ? argc - 1 : 0;
	if (tail > SIZE_MAX / sizeof(*args) - 3) {
		errno = E2BIG;
		return -1;
	}
	args = malloc((tail + 3) * sizeof(*args));
	if (!args) return -1;
	args[0] = "/bin/sh";
	args[1] = (char *)path;
	for (i = 0; i < tail; i++) args[i+2] = argv[i+1];
	args[tail+2] = NULL;
	execve(args[0], args, envp);
	error = errno;
	free(args);
	errno = error;
	return -1;
}

static int exec_path(const char *file, char *const argv[], char *const envp[],
                     int shell)
{
	const char *p, *z, *path;
	size_t k, segment_len, total, capacity = 0;
	char *b = 0, *candidate;
	int seen_eacces = 0;
	int error;

	errno = ENOENT;
	if (!*file) return -1;

	z = __strchrnul(file, '/');
	if (*z) {
		execve(file, argv, envp);
		return shell && errno == ENOEXEC ? exec_script(file, argv, envp) : -1;
	}

	k = z-file;
	path = getenv("PATH");

	if (!path) path = "/usr/local/bin:/bin:/usr/bin";

	for(p=path; ; p=z) {
		z = __strchrnul(p, ':');
		segment_len = z-p;
		if (!segment_len) {
			candidate = (char *)file;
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
		}
		execve(candidate, argv, envp);
		if (shell && errno == ENOEXEC) {
			exec_script(candidate, argv, envp);
			error = errno;
			free(b);
			errno = error;
			return -1;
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

int __execvpe(const char *file, char *const argv[], char *const envp[])
{
	return exec_path(file, argv, envp, 0);
}

int execvp(const char *file, char *const argv[])
{
	return exec_path(file, argv, __environ, 1);
}

int execvpe(const char *file, char *const argv[], char *const envp[])
{
	return exec_path(file, argv, envp, 1);
}
