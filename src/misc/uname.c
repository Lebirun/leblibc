#define _GNU_SOURCE
#include <sys/utsname.h>
#include "syscall.h"

int uname(struct utsname *uts)
{
	int result;

	result = syscall(SYS_uname, uts);
#if defined(LEBIRUN_SYSCALL_FLAG) && defined(SYS_getdomainname)
	if (result == 0)
		result = syscall(SYS_getdomainname, uts->domainname, sizeof(uts->domainname));
#endif
	return result;
}
