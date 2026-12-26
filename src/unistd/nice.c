#include <unistd.h>
#include <errno.h>
#include <sys/resource.h>
#include <limits.h>
#include "syscall.h"

int nice(int inc)
{
	int prio = inc;
	int saved_errno = errno;
	int current;

	if (inc > -2*NZERO && inc < 2*NZERO) {
		errno = 0;
		current = getpriority(PRIO_PROCESS, 0);
		if (current == -1 && errno) return -1;
		prio += current;
	}
	errno = saved_errno;
	if (prio > NZERO-1) prio = NZERO-1;
	if (prio < -NZERO) prio = -NZERO;
	if (setpriority(PRIO_PROCESS, 0, prio)) {
		if (errno == EACCES)
			errno = EPERM;
		return -1;
	} else {
		return prio;
	}
}
