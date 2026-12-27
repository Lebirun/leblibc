#define _GNU_SOURCE
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include "syscall.h"

int fexecve(int fd, char *const argv[], char *const envp[])
{
	char buf[15 + 3*sizeof(int)];
	int r;

	r = __syscall(SYS_execveat, fd, "", argv, envp, AT_EMPTY_PATH);
	if (r != -ENOSYS) return __syscall_ret(r);
	r = __syscall(SYS_fcntl, fd, F_GETFD);
	if (r < 0) return __syscall_ret(r);
	__procfdname(buf, fd);
	return execve(buf, argv, envp);
}
