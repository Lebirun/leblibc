#include <time.h>
#include <stdint.h>
#include "pthread_impl.h"

char *__randname(char *template)
{
	static unsigned long sequence;
	int i;
	struct timespec ts = {0};
	unsigned long r;

	__clock_gettime(CLOCK_REALTIME, &ts);
	r = (unsigned long)ts.tv_sec + ts.tv_nsec + __pthread_self()->tid * 65537UL;
	r += __atomic_fetch_add(&sequence, 1, __ATOMIC_RELAXED);
	for (i=0; i<6; i++, r>>=5)
		template[i] = 'A'+(r&15)+(r&16)*2;

	return template;
}
