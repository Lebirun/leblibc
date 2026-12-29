#include <semaphore.h>
#include <sys/mman.h>
#include <unistd.h>
#include <stdlib.h>
#include <errno.h>

int sem_unlink(const char *name)
{
	char *path;
	int result, error;

	path = __shm_mapname(name, 1);
	if (!path) return -1;
	result = unlink(path);
	error = errno;
	__libc_free(path);
	errno = error;
	return result;
}
