#include <stdlib.h>
#include <langinfo.h>
#include <time.h>
#include <ctype.h>
#include <stddef.h>
#include <string.h>
#include <strings.h>

#include <errno.h>
#include <limits.h>
#include "time_impl.h"

struct parse_state {
	int want_century, century, relyear;
	int ampm, hour12, have_year, have_weekday;
	int week, week_mode, iso_year, have_iso_year;
};

static const char *parse_time(const char *s, const char *f, struct tm *tm,
                              struct parse_state *state)
{
	int i, w, neg, adj, min, range, *dest, saved_errno;
	unsigned long width;
	long long value;
	time_t seconds;
	char tmp[20], *new_f;
	const char *ex, *p;
	size_t len;
	char conv;

	while (*f) {
		if (*f != '%') {
			if (isspace((unsigned char)*f)) for (; isspace((unsigned char)*s); s++);
			else if (*s != *f) return 0;
			else s++;
			f++;
			continue;
		}
		f++;
		if (*f == '+') f++;
		w = -1;
		if (isdigit((unsigned char)*f)) {
			width = strtoul(f, &new_f, 10);
			if (!width || width > INT_MAX) return 0;
			w = width;
			f = new_f;
		}
		if (*f == 'E' || *f == 'O') f++;
		conv = *f++;
		adj = 0;
		switch (conv) {
		case 'a': case 'A':
			dest = &tm->tm_wday;
			min = ABDAY_1;
			range = 7;
			goto symbolic_range;
		case 'b': case 'B': case 'h':
			dest = &tm->tm_mon;
			min = ABMON_1;
			range = 12;
			goto symbolic_range;
		case 'c':
			s = parse_time(s, nl_langinfo(D_T_FMT), tm, state);
			if (!s) return 0;
			break;
		case 'C':
			dest = &state->century;
			if (w<0) w=2;
			state->want_century |= 2;
			goto numeric_digits;
		case 'e':
			while (isspace((unsigned char)*s)) s++;
			goto day;
		case 'd':
		day:
			dest = &tm->tm_mday;
			min = 1;
			range = 31;
			goto numeric_range;
		case 'D':
			s = parse_time(s, "%m/%d/%y", tm, state);
			if (!s) return 0;
			break;
		case 'F':
			i = 0;
			if (*s == '-' || *s == '+') tmp[i++] = *s++;
			while (*s=='0' && isdigit(s[1])) s++;
			for (; *s && i<(size_t)w && i+1<sizeof tmp; i++)
				tmp[i] = *s++;
			tmp[i] = 0;
			p = parse_time(tmp, "%12Y-%m-%d", tm, state);
			if (!p) return 0;
			s -= tmp+i-p;
			break;
		case 'H':
			state->hour12 = 0;
			dest = &tm->tm_hour;
			min = 0;
			range = 24;
			goto numeric_range;
		case 'I':
			state->hour12 = 1;
			dest = &tm->tm_hour;
			min = 1;
			range = 12;
			goto numeric_range;
		case 'j':
			dest = &tm->tm_yday;
			min = 1;
			range = 366;
			adj = 1;
			goto numeric_range;
		case 'm':
			dest = &tm->tm_mon;
			min = 1;
			range = 12;
			adj = 1;
			goto numeric_range;
		case 'M':
			dest = &tm->tm_min;
			min = 0;
			range = 60;
			goto numeric_range;
		case 'n': case 't':
			for (; *s && isspace(*s); s++);
			break;
		case 'p':
			ex = nl_langinfo(AM_STR);
			len = strlen(ex);
			if (len && !strncasecmp(s, ex, len)) {
				state->ampm = 0;
				s += len;
				break;
			}
			ex = nl_langinfo(PM_STR);
			len = strlen(ex);
			if (len && !strncasecmp(s, ex, len)) {
				state->ampm = 1;
				s += len;
				break;
			}
			return 0;
		case 'r':
			s = parse_time(s, nl_langinfo(T_FMT_AMPM), tm, state);
			if (!s) return 0;
			break;
		case 'R':
			s = parse_time(s, "%H:%M", tm, state);
			if (!s) return 0;
			break;
		case 's':
			p = s + (*s == '+' || *s == '-');
			if (!isdigit((unsigned char)*p)) return 0;
			saved_errno = errno;
			errno = 0;
			value = strtoll(s, &new_f, 10);
			if (errno == ERANGE) return 0;
			errno = saved_errno;
			seconds = value;
			if ((long long)seconds != value || !localtime_r(&seconds, tm)) return 0;
			s = new_f;
			state->want_century = 0;
			state->ampm = -1;
			state->have_year = state->have_weekday = 1;
			break;
		case 'S':
			dest = &tm->tm_sec;
			min = 0;
			range = 61;
			goto numeric_range;
		case 'T':
			s = parse_time(s, "%H:%M:%S", tm, state);
			if (!s) return 0;
			break;
		case 'U':
		case 'W':
			state->week_mode = conv;
			dest = &state->week;
			min = 0;
			range = 54;
			goto numeric_range;
		case 'V':
			state->week_mode = conv;
			dest = &state->week;
			min = 1;
			range = 53;
			goto numeric_range;
		case 'g':
			state->have_iso_year = 1;
			dest = &state->iso_year;
			if (w < 0) w = 2;
			goto numeric_digits;
		case 'G':
			state->have_iso_year = 1;
			dest = &state->iso_year;
			if (w<0) w=4;
			goto numeric_digits;
		case 'u':
			dest = &tm->tm_wday;
			min = 1;
			range = 7;
			goto numeric_range;
		case 'w':
			dest = &tm->tm_wday;
			min = 0;
			range = 7;
			goto numeric_range;
		case 'x':
			s = parse_time(s, nl_langinfo(D_FMT), tm, state);
			if (!s) return 0;
			break;
		case 'X':
			s = parse_time(s, nl_langinfo(T_FMT), tm, state);
			if (!s) return 0;
			break;
		case 'y':
			dest = &state->relyear;
			if (w < 0) w = 2;
			state->want_century |= 1;
			goto numeric_digits;
		case 'Y':
			dest = &tm->tm_year;
			if (w<0) w=4;
			adj = 1900;
			state->want_century = 0;
			goto numeric_digits;
		case 'z':
			if (*s == '+') neg = 0;
			else if (*s == '-') neg = 1;
			else return 0;
			for (i = 1; i <= 4; i++)
				if (!isdigit((unsigned char)s[i])) return 0;
			if (s[3] > '5') return 0;
			tm->__tm_gmtoff = (s[1]-'0')*36000+(s[2]-'0')*3600
				+ (s[3]-'0')*600 + (s[4]-'0')*60;
			if (neg) tm->__tm_gmtoff = -tm->__tm_gmtoff;
			s += 5;
			break;
		case 'Z':
			tzset();
			len = strlen(tzname[0]);
			if (len && !strncmp(s, tzname[0], len)) {
				tm->tm_isdst = 0;
				s += len;
			} else if ((len = strlen(tzname[1])) && !strncmp(s, tzname[1], len)) {
				tm->tm_isdst = 1;
				s += len;
			} else {
				p = s;
				while ((unsigned)((*s | 32) - 'a') <= 'z' - 'a') s++;
				if (s == p) return 0;
			}
			break;
		case '%':
			if (*s++ != '%') return 0;
			break;
		default:
			return 0;
		numeric_range:
			if (!isdigit((unsigned char)*s)) return 0;
			if (w < 0) w = min+range > 100 ? 3 : min+range > 10 ? 2 : 1;
			value = 0;
			for (i = 0; i < w && isdigit((unsigned char)*s); i++) {
				value = value * 10 + *s++ - '0';
				if (value >= min + range) return 0;
			}
			if (value < min) return 0;
			*dest = conv == 'u' ? value % 7 : value - adj;
			goto update;
		numeric_digits:
			neg = *s == '-';
			if (*s == '+' || neg) s++;
			if (!isdigit((unsigned char)*s)) return 0;
			value = 0;
			for (i = 0; i < w && isdigit((unsigned char)*s); i++) {
				value = value * 10 + *s++ - '0';
				if (value > (long long)INT_MAX + 1901) return 0;
			}
			value = (neg ? -value : value) - adj;
			if (value < INT_MIN || value > INT_MAX) return 0;
			*dest = value;
			if (conv == 'g' && *dest >= 0 && *dest <= 99)
				*dest += *dest <= 68 ? 2000 : 1900;
			goto update;
		symbolic_range:
			for (i=2*range-1; i>=0; i--) {
				ex = nl_langinfo(min+i);
				len = strlen(ex);
				if (strncasecmp(s, ex, len)) continue;
				s += len;
				*dest = i % range;
				break;
			}
			if (i<0) return 0;
			goto update;
		update:
			if (dest == &tm->tm_wday) state->have_weekday = 1;
			if (conv == 'Y' || conv == 'y' || conv == 'C') state->have_year = 1;
		}
	}
	return s;
}

char *strptime(const char *restrict s, const char *restrict f, struct tm *restrict tm)
{
	struct parse_state state = { .ampm = -1 };
	struct tm date;
	long long year, first;
	int day, weekday;

	s = parse_time(s, f, tm, &state);
	if (!s) return 0;
	if (state.want_century) {
		year = state.relyear;
		if (state.want_century & 2) year += (long long)state.century * 100 - 1900;
		else if (year <= 68) year += 100;
		if (year < INT_MIN || year > INT_MAX) return 0;
		tm->tm_year = year;
	}
	if (state.ampm >= 0 && (state.hour12 || (unsigned)tm->tm_hour < 12))
		tm->tm_hour = tm->tm_hour % 12 + state.ampm * 12;

	if (state.week_mode && state.have_weekday && (state.have_year || state.have_iso_year)) {
		year = state.week_mode == 'V' && state.have_iso_year ?
		       (long long)state.iso_year - 1900 : tm->tm_year;
		first = __year_to_secs(year, 0);
		if (__secs_to_tm(first, &date)) return 0;
		weekday = tm->tm_wday;
		if (state.week_mode == 'V') {
			day = 3 - (date.tm_wday + 2) % 7 + (state.week - 1) * 7
			      + (weekday + 6) % 7;
			if (__secs_to_tm(first + (day + 3 - (weekday + 6) % 7) * 86400LL, &date) ||
			    date.tm_year != year) return 0;
		} else {
			if (state.week_mode == 'W') {
				weekday = (weekday + 6) % 7;
				date.tm_wday = (date.tm_wday + 6) % 7;
			}
			day = (7 - date.tm_wday) % 7 + (state.week - 1) * 7 + weekday;
		}
		if (__secs_to_tm(first + day * 86400LL, &date)) return 0;
		tm->tm_year = date.tm_year;
		tm->tm_mon = date.tm_mon;
		tm->tm_mday = date.tm_mday;
		tm->tm_yday = date.tm_yday;
		tm->tm_wday = date.tm_wday;
	}
	return (char *)s;
}
