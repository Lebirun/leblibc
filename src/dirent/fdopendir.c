#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <errno.h>
#include <stdlib.h>
#include <unistd.h>
#include "__dirent.h"

DIR *fdopendir(int fd)
{
	DIR *dir;
	struct stat st;
	off_t position;
	int flags;

	if (fstat(fd, &st) < 0) {
		return 0;
	}
	flags = fcntl(fd, F_GETFL);
	if (flags < 0) return 0;
	if (flags & O_PATH) {
		errno = EBADF;
		return 0;
	}
	if (!S_ISDIR(st.st_mode)) {
		errno = ENOTDIR;
		return 0;
	}
	position = lseek(fd, 0, SEEK_CUR);
	if (position < 0) return 0;
	if (!(dir = calloc(1, sizeof *dir))) {
		return 0;
	}

	if (fcntl(fd, F_SETFD, FD_CLOEXEC) < 0) {
		free(dir);
		return 0;
	}
	dir->tell = position;
	dir->fd = fd;
	return dir;
}
