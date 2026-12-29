#include <time.h>
#include <pthread.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <limits.h>
#include <ctype.h>
#include "time_impl.h"

int getdate_err;

static int complete_date(struct tm *value)
{
	struct tm now, expected, actual;
	time_t current, result;
	int no_date, no_time, days;

	current = time(0);
	if (!localtime_r(&current, &now)) return -1;
	no_date = value->tm_year == INT_MIN && value->tm_mon < 0 &&
	          value->tm_mday < 0 && value->tm_wday < 0 && value->tm_yday < 0;
	no_time = value->tm_hour < 0 && value->tm_min < 0 && value->tm_sec < 0;
	expected = *value;
	if (value->tm_year == INT_MIN) {
		value->tm_year = now.tm_year;
		if (value->tm_mon >= 0 && value->tm_mon < now.tm_mon) value->tm_year++;
	}
	if (value->tm_yday >= 0) {
		if (__secs_to_tm(__year_to_secs(value->tm_year, 0) +
		                 value->tm_yday * 86400LL, &actual) ||
		    actual.tm_year != value->tm_year ||
		    (value->tm_mon >= 0 && value->tm_mon != actual.tm_mon) ||
		    (value->tm_mday >= 0 && value->tm_mday != actual.tm_mday))
			return -1;
		value->tm_mon = actual.tm_mon;
		value->tm_mday = actual.tm_mday;
	}
	if (value->tm_mon < 0) {
		value->tm_mon = now.tm_mon;
		if (expected.tm_year == INT_MIN && value->tm_mday > 0 &&
		    value->tm_mday < now.tm_mday && ++value->tm_mon == 12) {
			value->tm_mon = 0;
			value->tm_year++;
		}
	}
	if (value->tm_hour < 0) value->tm_hour = no_time ? now.tm_hour : 0;
	if (value->tm_min < 0) value->tm_min = no_time ? now.tm_min : 0;
	if (value->tm_sec < 0) value->tm_sec = no_time ? now.tm_sec : 0;
	if (value->tm_mday < 0) {
		if (expected.tm_mon >= 0 || expected.tm_year != INT_MIN) {
			value->tm_mday = 1;
			if (value->tm_wday >= 0) {
				if (__secs_to_tm(__tm_to_secs(value), &actual)) return -1;
				value->tm_mday += (value->tm_wday - actual.tm_wday + 7) % 7;
			}
		} else {
			days = value->tm_wday < 0 ? 0 : (value->tm_wday - now.tm_wday + 7) % 7;
			if (__secs_to_tm(__tm_to_secs(&now) + days * 86400LL, &actual)) return -1;
			value->tm_year = actual.tm_year;
			value->tm_mon = actual.tm_mon;
			value->tm_mday = actual.tm_mday;
		}
	}

	if (__secs_to_tm(__tm_to_secs(value), &actual) ||
	    actual.tm_year != value->tm_year || actual.tm_mon != value->tm_mon ||
	    actual.tm_mday != value->tm_mday ||
	    (expected.tm_wday >= 0 && actual.tm_wday != expected.tm_wday))
		return -1;

	errno = 0;
	result = mktime(value);
	if (result == (time_t)-1 && errno) return -1;
	if (no_date && result < current) {
		value->tm_mday++;
		value->tm_isdst = -1;
		errno = 0;
		if (mktime(value) == (time_t)-1 && errno) return -1;
	}
	return 0;
}

struct tm *getdate(const char *s)
{
	static struct tm tmbuf;
	struct tm value, *ret = 0;
	struct stat st;
	const char *datemsk = getenv("DATEMSK");
	FILE *f = 0;
	char *fmt = 0, *end;
	size_t capacity = 0;
	int cs, fd = -1, invalid = 0;

	pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, &cs);
	if (!datemsk || !*datemsk) {
		getdate_err = 1;
		goto out;
	}
	fd = open(datemsk, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
	if (fd < 0) {
		getdate_err = errno == ENOMEM ? 6 : 2;
		goto out;
	}
	if (fstat(fd, &st) < 0) {
		getdate_err = 3;
		goto out;
	}
	if (!S_ISREG(st.st_mode)) {
		getdate_err = 4;
		goto out;
	}
	f = fdopen(fd, "r");
	if (!f) {
		getdate_err = errno == ENOMEM ? 6 : 2;
		goto out;
	}
	fd = -1;
	while (isspace((unsigned char)*s)) s++;
	for (;;) {
		errno = 0;
		if (getline(&fmt, &capacity, f) < 0) break;
		value = (struct tm){
			.tm_year = INT_MIN, .tm_mon = -1, .tm_mday = -1, .tm_wday = -1,
			.tm_yday = -1, .tm_hour = -1, .tm_min = -1, .tm_sec = -1, .tm_isdst = -1,
		};
		end = strptime(s, fmt, &value);
		if (!end) continue;
		while (isspace((unsigned char)*end)) end++;
		if (*end) continue;
		if (complete_date(&value) < 0) {
			invalid = 1;
			continue;
		}
		tmbuf = value;
		ret = &tmbuf;
		goto out;
	}
	if (errno == ENOMEM) getdate_err = 6;
	else if (ferror(f)) getdate_err = 5;
	else getdate_err = invalid ? 8 : 7;
out:
	free(fmt);
	if (f) fclose(f);
	if (fd >= 0) close(fd);
	pthread_setcancelstate(cs, 0);
	return ret;
}
