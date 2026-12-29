#define _GNU_SOURCE
#include "pthread_impl.h"
#include <string.h>

int pthread_setattr_default_np(const pthread_attr_t *attrp)
{
	pthread_attr_t tmp;
	pthread_attr_t zero;
	size_t stack;
	size_t guard;

	tmp = *attrp;
	zero = (pthread_attr_t){ 0 };
	tmp._a_stacksize = 0;
	tmp._a_guardsize = 0;
	tmp._a_detach = 0;
	if (attrp->_a_detach != PTHREAD_CREATE_JOINABLE &&
	    attrp->_a_detach != PTHREAD_CREATE_DETACHED)
		return EINVAL;
	if (memcmp(&tmp, &zero, sizeof tmp))
		return EINVAL;

	stack = attrp->_a_stacksize;
	guard = attrp->_a_guardsize;

	__inhibit_ptc();
	if (stack) __default_stacksize = stack;
	__default_guardsize = guard;
	__default_detach = attrp->_a_detach;
	__release_ptc();

	return 0;
}

int pthread_getattr_default_np(pthread_attr_t *attrp)
{
	__acquire_ptc();
	*attrp = (pthread_attr_t){0};
	attrp->_a_stacksize = __default_stacksize;
	attrp->_a_guardsize = __default_guardsize;
	attrp->_a_detach = __default_detach;
	__release_ptc();
	return 0;
}
