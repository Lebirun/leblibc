#include "stdio_impl.h"
#include <errno.h>
#include <unistd.h>

int pclose(FILE *f)
{
	int status, r, error;
	pid_t pid = f->pipe_pid;
	if (pid <= 0) {
		errno = EINVAL;
		return -1;
	}
	error = fclose(f) < 0 ? errno : 0;
	while ((r=__sys_wait4(pid, &status, 0, 0)) == -EINTR);
	if (r<0) return __syscall_ret(r);
	if (error) return __syscall_ret(-error);
	return status;
}
