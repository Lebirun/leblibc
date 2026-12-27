#define _BSD_SOURCE
#include <resolv.h>
#include <netdb.h>
#include <ctype.h>
#include <string.h>
#include "lookup.h"

int res_query(const char *name, int class, int type, unsigned char *dest, int len)
{
	unsigned char q[280];
	int ql;
	int r;

	if (len < 12) {
		h_errno = NO_RECOVERY;
		return -1;
	}
	ql = __res_mkquery(0, name, class, type, 0, 0, 0, q, sizeof q);
	if (ql < 0) {
		h_errno = NO_RECOVERY;
		return -1;
	}
	r = __res_send(q, ql, dest, len);
	if (r<12) {
		h_errno = TRY_AGAIN;
		return -1;
	}
	if ((dest[3] & 15) == 3) {
		h_errno = HOST_NOT_FOUND;
		return -1;
	}
	if ((dest[3] & 15) != 0) {
		h_errno = (dest[3] & 15) == 2 ? TRY_AGAIN : NO_RECOVERY;
		return -1;
	}
	if (!dest[6] && !dest[7]) {
		h_errno = NO_DATA;
		return -1;
	}
	return r;
}

int res_search(const char *name, int class, int type, unsigned char *dest, int len)
{
	struct resolvconf conf;
	char search[256];
	char *domain, *next;
	size_t length, dots, i;
	int result, error, tried_as_is;

	length = strlen(name);
	if (!length || name[length-1] == '.')
		return res_query(name, class, type, dest, len);
	if (__get_resolv_conf(&conf, search, sizeof search) < 0) {
		h_errno = NO_RECOVERY;
		return -1;
	}
	dots = 0;
	for (i = 0; i < length; i++) dots += name[i] == '.';
	tried_as_is = dots >= conf.ndots;
	error = HOST_NOT_FOUND;
	if (tried_as_is) {
		result = res_query(name, class, type, dest, len);
		if (result >= 0 || (h_errno != HOST_NOT_FOUND && h_errno != NO_DATA))
			return result;
		error = h_errno;
	}
	for (next = search; *next;) {
		while (isspace((unsigned char)*next)) next++;
		domain = next;
		while (*next && !isspace((unsigned char)*next)) next++;
		if (next == domain) break;
		if (*next) *next++ = 0;
		if (length + strlen(domain) + 1 > 253) continue;
		result = res_querydomain(name, domain, class, type, dest, len);
		if (result >= 0 || (h_errno != HOST_NOT_FOUND && h_errno != NO_DATA))
			return result;
		if (h_errno == NO_DATA) error = NO_DATA;
	}
	if (!tried_as_is) {
		result = res_query(name, class, type, dest, len);
		if (result >= 0 || h_errno != HOST_NOT_FOUND) return result;
	}
	h_errno = error;
	return -1;
}
