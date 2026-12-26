#include <unistd.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/statvfs.h>

hidden long __pathconf_value(int);

long pathconf(const char *path, int name)
{
	struct stat st;
	struct statvfs fs;
	long value;
	int saved_errno;

	value = __pathconf_value(name);
	if (stat(path, &st) < 0) return -1;
	if (name == _PC_NAME_MAX) {
		saved_errno = errno;
		if (statvfs(path, &fs) == 0 && fs.f_namemax) return fs.f_namemax;
		errno = saved_errno;
	}
	return value;
}
