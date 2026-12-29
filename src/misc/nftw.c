#include <ftw.h>
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <errno.h>
#include <unistd.h>
#include <string.h>
#include <limits.h>
#include <pthread.h>
#include <stdlib.h>
#include <stdint.h>

struct history {
	const struct history *parent;
	dev_t dev;
	ino_t ino;
	int level;
};

struct walk {
	int (*visit)(const char *, const struct stat *, int, struct FTW *);
	int flags;
	int cwd;
};

static int visit_path(const struct walk *walk, char *path, const struct stat *st,
                      int type, struct FTW *where)
{
	int result, error;
	char *base;

	if (walk->cwd < 0) return walk->visit(path, st, type, where);
	base = path + where->base;
	if (base == path) {
		result = chdir(".");
	} else if (base == path + 1) {
		result = chdir("/");
	} else {
		base[-1] = 0;
		result = chdir(path);
		base[-1] = '/';
	}
	if (result < 0) return -1;
	result = walk->visit(path, st, type, where);
	error = errno;
	if (fchdir(walk->cwd) < 0) return -1;
	errno = error;
	return result;
}

static int do_nftw(const struct walk *walk, char *path, int budget,
                   const struct history *parent, size_t base)
{
	struct stat st = {0};
	struct history here;
	const struct history *ancestor;
	struct FTW where;
	DIR *dir = 0;
	struct dirent *entry;
	char *child;
	size_t length, prefix, name_length;
	off_t position;
	int type, result, error, depth;

	length = strlen(path);
	prefix = length;
	while (prefix && path[prefix - 1] == '/') prefix--;
	depth = walk->flags & FTW_DEPTH;
	result = walk->flags & FTW_PHYS ? lstat(path, &st) : stat(path, &st);
	if (result < 0) {
		if (!(walk->flags & FTW_PHYS) && errno == ENOENT && !lstat(path, &st))
			type = FTW_SLN;
		else if (errno == EACCES)
			type = FTW_NS;
		else
			return -1;
	} else if (S_ISDIR(st.st_mode)) {
		type = depth ? FTW_DP : FTW_D;
	} else {
		type = S_ISLNK(st.st_mode) ? FTW_SL : FTW_F;
	}

	if (parent && walk->flags & FTW_MOUNT && type != FTW_NS &&
	    st.st_dev != parent->dev) return 0;
	where.base = base;
	where.level = parent ? parent->level + 1 : 0;
	here = (struct history){parent, st.st_dev, st.st_ino, where.level};

	if (type == FTW_D || type == FTW_DP) {
		for (ancestor = parent; ancestor; ancestor = ancestor->parent)
			if (ancestor->dev == st.st_dev && ancestor->ino == st.st_ino) return 0;
		dir = opendir(path);
		if (!dir) {
			if (errno != EACCES) return -1;
			type = FTW_DNR;
		}
	}

	result = 0;
	if (!depth || type != FTW_DP) {
		result = visit_path(walk, path, &st, type, &where);
		if (result) goto done;
	}

	while (dir) {
		errno = 0;
		entry = readdir(dir);
		if (!entry) {
			if (errno) result = -1;
			break;
		}
		if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, "..")) continue;
		name_length = strlen(entry->d_name);
		if (prefix > SIZE_MAX - name_length - 2) {
			errno = ENOMEM;
			result = -1;
			goto done;
		}
		child = malloc(prefix + name_length + 2);
		if (!child) {
			result = -1;
			goto done;
		}
		memcpy(child, path, prefix);
		child[prefix] = '/';
		memcpy(child + prefix + 1, entry->d_name, name_length + 1);

		position = 0;
		if (budget == 1) {
			position = telldir(dir);
			result = closedir(dir);
			dir = 0;
		}
		if (!result)
			result = do_nftw(walk, child, budget > 1 ? budget - 1 : 1,
			                 &here, prefix + 1);
		free(child);
		if (result) goto done;
		if (!dir) {
			dir = opendir(path);
			if (!dir || lseek(dirfd(dir), position, SEEK_SET) < 0) {
				result = -1;
				goto done;
			}
		}
	}

done:
	error = errno;
	if (dir && closedir(dir) < 0 && !result) return -1;
	errno = error;
	if (!result && type == FTW_DP)
		result = visit_path(walk, path, &st, type, &where);
	return result;
}

int nftw(const char *path, int (*fn)(const char *, const struct stat *, int, struct FTW *),
         int budget, int flags)
{
	struct walk walk = {fn, flags, -1};
	int result, cs, error;
	char *copy;
	size_t base;

	if (budget <= 0) {
		errno = EINVAL;
		return -1;
	}
	copy = strdup(path);
	if (!copy) return -1;
	base = strlen(copy);
	while (base && copy[base - 1] == '/') base--;
	while (base && copy[base - 1] != '/') base--;

	pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, &cs);
	if (flags & FTW_CHDIR) walk.cwd = open(".", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	if (flags & FTW_CHDIR && walk.cwd < 0) result = -1;
	else result = do_nftw(&walk, copy, budget, 0, base);
	error = errno;
	if (walk.cwd >= 0) close(walk.cwd);
	free(copy);
	pthread_setcancelstate(cs, 0);
	errno = error;
	return result;
}
