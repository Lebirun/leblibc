#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <spawn.h>
#include "stdio_impl.h"
#include "syscall.h"

FILE *popen(const char *cmd, const char *mode)
{
	int p[2], op, e;
	FILE *l;
	pid_t pid;
	FILE *f;
	posix_spawn_file_actions_t fa;

	if ((*mode != 'r' && *mode != 'w') ||
	    (mode[1] && (mode[1] != 'e' || mode[2]))) {
		errno = EINVAL;
		return 0;
	}
	op = *mode == 'w';
	
	if (pipe2(p, O_CLOEXEC)) return NULL;
	f = fdopen(p[op], mode);
	if (!f) {
		__syscall(SYS_close, p[0]);
		__syscall(SYS_close, p[1]);
		return NULL;
	}

	e = posix_spawn_file_actions_init(&fa);
	if (e) goto fail_stream;
	l = *__ofl_lock();
	if (!strchr(mode, 'e') && fcntl(p[op], F_SETFD, 0) < 0) {
		e = errno;
		goto fail_actions;
	}
	for (; l; l = l->next) {
		if (!l->pipe_pid) continue;
		e = posix_spawn_file_actions_addclose(&fa, l->fd);
		if (e) goto fail_actions;
	}
	e = posix_spawn_file_actions_adddup2(&fa, p[1-op], 1-op);
	if (e) goto fail_actions;
	if (p[op] != 1-op) {
		e = posix_spawn_file_actions_addclose(&fa, p[op]);
		if (e) goto fail_actions;
	}
	e = __spawn_shell(&pid, &fa, 0, cmd);
	if (e) goto fail_actions;
	posix_spawn_file_actions_destroy(&fa);
	f->pipe_pid = pid;
	__syscall(SYS_close, p[1-op]);
	__ofl_unlock();
	return f;

fail_actions:
	__ofl_unlock();
	posix_spawn_file_actions_destroy(&fa);
fail_stream:
	fclose(f);
	__syscall(SYS_close, p[1-op]);

	errno = e;
	return 0;
}
