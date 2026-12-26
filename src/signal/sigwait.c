#include <signal.h>
#include <errno.h>

int sigwait(const sigset_t *restrict mask, int *restrict sig)
{
	siginfo_t si;
	int saved_errno = errno;
	int result;

	do result = sigtimedwait(mask, &si, 0);
	while (result < 0 && errno == EINTR);
	if (result < 0) {
		result = errno;
		errno = saved_errno;
		return result;
	}
	errno = saved_errno;
	*sig = si.si_signo;
	return 0;
}
