#include <unistd.h>
#include <stdlib.h>
#include <signal.h>
#include <sys/wait.h>
#include <spawn.h>
#include <errno.h>
#include "pthread_impl.h"
#include "lock.h"
#include "syscall.h"

extern char **__environ;

static volatile int signal_lock[1];
static unsigned int signal_users;
static struct sigaction oldint, oldquit;

struct system_child {
	pid_t pid;
	sigset_t mask;
};

static void system_restore(void *arg)
{
	struct system_child *child = arg;
	int error = errno;

	if (child->pid > 0) {
		__syscall(SYS_kill, child->pid, SIGKILL);
		while (__sys_wait4(child->pid, 0, 0, 0) == -EINTR);
	}
	LOCK(signal_lock);
	if (!--signal_users) {
		sigaction(SIGINT, &oldint, 0);
		sigaction(SIGQUIT, &oldquit, 0);
	}
	UNLOCK(signal_lock);
	pthread_sigmask(SIG_SETMASK, &child->mask, 0);
	errno = error;
}

int system(const char *cmd)
{
	struct system_child child;
	sigset_t reset;
	struct sigaction sa = { .sa_handler = SIG_IGN };
	int status = -1, ret, cancel_state, cancel_type;
	posix_spawnattr_t attr;

	pthread_testcancel();

	if (!cmd) return access("/bin/sh", X_OK) == 0;

	pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, &cancel_state);
	pthread_setcanceltype(PTHREAD_CANCEL_DEFERRED, &cancel_type);
	child.pid = 0;
	sigemptyset(&reset);
	LOCK(signal_lock);
	if (!signal_users++) {
		sigaction(SIGINT, &sa, &oldint);
		sigaction(SIGQUIT, &sa, &oldquit);
	}
	if (oldint.sa_handler != SIG_IGN) sigaddset(&reset, SIGINT);
	if (oldquit.sa_handler != SIG_IGN) sigaddset(&reset, SIGQUIT);
	UNLOCK(signal_lock);

	sigaddset(&sa.sa_mask, SIGCHLD);
	pthread_sigmask(SIG_BLOCK, &sa.sa_mask, &child.mask);

	posix_spawnattr_init(&attr);
	posix_spawnattr_setsigmask(&attr, &child.mask);
	posix_spawnattr_setsigdefault(&attr, &reset);
	posix_spawnattr_setflags(&attr, POSIX_SPAWN_SETSIGDEF|POSIX_SPAWN_SETSIGMASK);
	ret = posix_spawn(&child.pid, "/bin/sh", 0, &attr,
		(char *[]){"sh", "-c", (char *)cmd, 0}, __environ);
	posix_spawnattr_destroy(&attr);

	pthread_cleanup_push(system_restore, &child);
	if (!ret) {
		pthread_setcancelstate(cancel_state, 0);
		while (waitpid(child.pid, &status, 0) < 0 && errno == EINTR);
		pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, 0);
		child.pid = 0;
	}
	pthread_cleanup_pop(1);
	pthread_setcanceltype(cancel_type, 0);
	pthread_setcancelstate(cancel_state, 0);

	if (ret == ENOENT || ret == ENOTDIR || ret == EACCES || ret == ENOEXEC)
		return 127 << 8;
	if (ret) errno = ret;
	return status;
}
