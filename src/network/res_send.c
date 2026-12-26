#include <resolv.h>
#include <string.h>
#include <errno.h>

int __res_send(const unsigned char *msg, int msglen, unsigned char *answer, int anslen)
{
	int r;
	unsigned char buf[512];

	if (msglen < 12 || anslen < 0) {
		errno = EINVAL;
		return -1;
	}
	if (anslen < 512) {
		r = __res_send(msg, msglen, buf, sizeof buf);
		if (r >= 0 && anslen) memcpy(answer, buf, r < anslen ? r : anslen);
		return r;
	}
	r = __res_msend(1, &msg, &msglen, &answer, &anslen, anslen);
	return r<0 || !anslen ? -1 : anslen;
}

weak_alias(__res_send, res_send);
