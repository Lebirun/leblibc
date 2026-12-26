#include <unistd.h>
#include <sys/utsname.h>
#include <string.h>
#include <errno.h>

int gethostname(char *name, size_t len)
{
	struct utsname uts;
	size_t needed;

	if (uname(&uts) < 0) return -1;
	needed = strlen(uts.nodename) + 1;
	if (len) memcpy(name, uts.nodename, len < needed ? len : needed);
	if (len < needed) {
		errno = ENAMETOOLONG;
		return -1;
	}
	return 0;
}
