#define _BSD_SOURCE
#include <nl_types.h>
#include <string.h>
#include <stdint.h>
#include <endian.h>
#include <errno.h>
#include <langinfo.h>
#include <locale.h>
#include <sys/mman.h>
#include <stdlib.h>
#include "libc.h"

#define V(p) be32toh(*(uint32_t *)(p))

static nl_catd do_catopen(const char *name)
{
	size_t size;
	const unsigned char *map = __map_file(name, &size);
	
	if (!map || size < 20 || V(map) != 0xff88ff89 || V(map+8) != size - 20) {
		if(map) munmap((void *)map, size);
		errno = ENOENT;
		return (nl_catd)-1;
	}
	return (nl_catd)map;
}

static int catopen_reserve(char **buffer, size_t *capacity, size_t need)
{
	char *grown;
	size_t next;

	if (need <= *capacity) return 0;
	next = *capacity;
	while (next < need) {
		if (next > SIZE_MAX/2) {
			next = need;
			break;
		}
		next *= 2;
	}
	grown = realloc(*buffer, next);
	if (!grown) return -1;
	*buffer = grown;
	*capacity = next;
	return 0;
}

nl_catd catopen(const char *name, int oflag)
{
	nl_catd catd;
	char *buf;
	size_t capacity;
	size_t i;
	const char *path, *lang, *p, *z;
	const char *v;
	size_t l;

	if (strchr(name, '/')) return do_catopen(name);
	capacity = 64;
	buf = malloc(capacity);
	if (!buf) return (nl_catd)-1;
	path = libc.secure ? 0 : getenv("NLSPATH");
	if (!path || !*path) path = "/usr/share/locale/%L/LC_MESSAGES/%N:/usr/share/locale/%L/%N";
	lang = oflag == NL_CAT_LOCALE ? nl_langinfo(_NL_LOCALE_NAME(LC_MESSAGES)) : getenv("LANG");
	if (!lang || !*lang) lang = "C";
	for (p = path; p; p = *z ? z + 1 : 0) {
		i = 0;
		z = __strchrnul(p, ':');
		for (; p < z; p++) {
			if (*p != '%') {
				v = p;
				l = 1;
			} else {
				if (++p == z) {
					p--;
					break;
				}
				switch (*p) {
				case 'N': v = name; l = strlen(v); break;
				case 'L': v = lang; l = strlen(v); break;
				case 'l': v = lang; l = strcspn(v, "_.@"); break;
				case 't':
					v = lang + strcspn(lang, "_.@");
					l = *v == '_' ? strcspn(++v, ".@") : 0;
					break;
				case 'c':
					v = lang + strcspn(lang, ".@");
					l = *v == '.' ? strcspn(++v, "@") : 0;
					break;
				case '%': v = "%"; l = 1; break;
				default: v = 0; break;
				}
				if (!v) break;
			}
			if (i > SIZE_MAX - l - 1) {
				errno = ENOMEM;
				goto fail;
			}
			if (catopen_reserve(&buf, &capacity, i+l+1)) goto fail;
			memcpy(buf+i, v, l);
			i += l;
		}
		if (p < z) continue;
		buf[i] = 0;
		catd = do_catopen(i ? buf : name);
		if (catd != (nl_catd)-1) {
			free(buf);
			return catd;
		}
	}
	errno = ENOENT;
fail:
	free(buf);
	return (nl_catd)-1;
}
