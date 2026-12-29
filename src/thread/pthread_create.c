#define _GNU_SOURCE
#include "pthread_impl.h"
#include "stdio_impl.h"
#include "libc.h"
#include "lock.h"
#include <sys/mman.h>
#include <string.h>
#include <stddef.h>

static void dummy_0()
{
}
weak_alias(dummy_0, __acquire_ptc);
weak_alias(dummy_0, __release_ptc);
weak_alias(dummy_0, __pthread_tsd_run_dtors);
weak_alias(dummy_0, __do_orphaned_stdio_locks);
weak_alias(dummy_0, __dl_thread_cleanup);
weak_alias(dummy_0, __membarrier_init);

static int tl_lock_count;
static int tl_lock_waiters;

void __tl_lock(void)
{
	int tid = __pthread_self()->tid;
	int val = __thread_list_lock;
	if (val == tid) {
		tl_lock_count++;
		return;
	}
	while ((val = a_cas(&__thread_list_lock, 0, tid)))
		__wait(&__thread_list_lock, &tl_lock_waiters, val, 0);
}

void __tl_unlock(void)
{
	if (tl_lock_count) {
		tl_lock_count--;
		return;
	}
	a_store(&__thread_list_lock, 0);
	if (tl_lock_waiters) __wake(&__thread_list_lock, 1, 0);
}

void __tl_sync(pthread_t td)
{
	a_barrier();
	int val = __thread_list_lock;
	if (!val) return;
	__wait(&__thread_list_lock, &tl_lock_waiters, val, 0);
	if (tl_lock_waiters) __wake(&__thread_list_lock, 1, 0);
}

_Noreturn void __pthread_exit(void *result)
{
	pthread_t self = __pthread_self();
	sigset_t set;

	self->canceldisable = 1;
	self->cancelasync = 0;
	self->result = result;

	while (self->cancelbuf) {
		void (*f)(void *) = self->cancelbuf->__f;
		void *x = self->cancelbuf->__x;
		self->cancelbuf = self->cancelbuf->__next;
		f(x);
	}

	__pthread_tsd_run_dtors();

	__block_app_sigs(&set);

	
	int state = a_cas(&self->detach_state, DT_JOINABLE, DT_EXITING);

	if (state==DT_DETACHED && self->map_base) {
		
		__vm_wait();
	}

	
	LOCK(self->killlock);

	
	__tl_lock();

	
	if (self->next == self) {
		__tl_unlock();
		UNLOCK(self->killlock);
		self->detach_state = state;
		__restore_sigs(&set);
		exit(0);
	}

	

	
	self->tid = 0;
	UNLOCK(self->killlock);

	
	__vm_lock();
	volatile void *volatile *rp;
	while ((rp=self->robust_list.head) && rp != &self->robust_list.head) {
		pthread_mutex_t *m = (void *)((char *)rp
			- offsetof(pthread_mutex_t, _m_next));
		int waiters = m->_m_waiters;
		int priv = (m->_m_type & 128) ^ 128;
		self->robust_list.pending = rp;
		self->robust_list.head = *rp;
		int cont = a_swap(&m->_m_lock, 0x40000000);
		self->robust_list.pending = 0;
		if (cont < 0 || waiters)
			__wake(&m->_m_lock, 1, priv);
	}
	__vm_unlock();

	__do_orphaned_stdio_locks();
	__dl_thread_cleanup();

	
	if (!--libc.threads_minus_1) libc.need_locks = -1;
	self->next->prev = self->prev;
	self->prev->next = self->next;
	self->prev = self->next = self;

	if (state==DT_DETACHED && self->map_base) {
		
		__block_all_sigs(&set);

		
		if (self->robust_list.off)
			__syscall(SYS_set_robust_list, 0, 3*sizeof(long));

		
		__unmapself(self->map_base, self->map_size);
	}

	
	a_store(&self->detach_state, DT_EXITED);
	__wake(&self->detach_state, 1, 1);

	for (;;) __syscall(SYS_exit, 0);
}

void __do_cleanup_push(struct __ptcb *cb)
{
	struct pthread *self = __pthread_self();
	cb->__next = self->cancelbuf;
	self->cancelbuf = cb;
}

void __do_cleanup_pop(struct __ptcb *cb)
{
	__pthread_self()->cancelbuf = cb->__next;
}

struct start_args {
	void *(*start_func)(void *);
	void *start_arg;
	volatile int control;
	unsigned long sig_mask[_NSIG/8/sizeof(long)];
};

static int start(void *p)
{
	struct start_args *args = p;
	int state = args->control;
	if (state) {
		if (a_cas(&args->control, 1, 2)==1)
			__wait(&args->control, 0, 2, 1);
		if (args->control) {
			__syscall(SYS_set_tid_address, &args->control);
			for (;;) __syscall(SYS_exit, 0);
		}
	}
	__syscall(SYS_rt_sigprocmask, SIG_SETMASK, &args->sig_mask, 0, _NSIG/8);
	__pthread_exit(args->start_func(args->start_arg));
	return 0;
}

static int start_c11(void *p)
{
	struct start_args *args = p;
	int (*start)(void*) = (int(*)(void*)) args->start_func;
	__pthread_exit((void *)(uintptr_t)start(args->start_arg));
	return 0;
}

static volatile size_t dummy = 0;
weak_alias(dummy, __pthread_tsd_size);
static void *dummy_tsd[1] = { 0 };
weak_alias(dummy_tsd, __pthread_tsd_main);

static FILE *volatile dummy_file = 0;
weak_alias(dummy_file, __stdin_used);
weak_alias(dummy_file, __stdout_used);
weak_alias(dummy_file, __stderr_used);

static void init_file_lock(FILE *f)
{
	if (f && f->lock<0) f->lock = 0;
}

static int round_page_size(size_t value, size_t *result)
{
	size_t page_size;
	size_t remainder;
	size_t addition;

	page_size = PAGE_SIZE;
	if (!page_size) return -1;
	remainder = value % page_size;
	if (!remainder) {
		*result = value;
		return 0;
	}
	addition = page_size - remainder;
	if (value > SIZE_MAX-addition) return -1;
	*result = value + addition;
	return 0;
}

int __pthread_create(pthread_t *restrict res, const pthread_attr_t *restrict attrp, void *(*entry)(void *), void *restrict arg)
{
	int ret;
	int c11;
	int mapped;
	int inline_tsd;
	size_t size;
	size_t guard;
	size_t need;
	size_t rounded;
	size_t tsd_size;
	size_t map_address;
	size_t stack_address;
	size_t stack_limit_address;
	struct pthread *self;
	struct pthread *new;
	unsigned char *map;
	unsigned char *stack;
	unsigned char *tsd;
	unsigned char *stack_limit;
	unsigned flags;
	pthread_attr_t attr;
	sigset_t set;
	FILE *file;
	struct start_args *args;

	c11 = attrp == __ATTRP_C11_THREAD;
	mapped = 0;
	inline_tsd = 0;
	size = 0;
	guard = 0;
	need = 0;
	rounded = 0;
	tsd_size = 0;
	map_address = 0;
	stack_address = 0;
	stack_limit_address = 0;
	map = 0;
	stack = 0;
	tsd = 0;
	stack_limit = 0;
	flags = CLONE_VM | CLONE_FS | CLONE_FILES | CLONE_SIGHAND
		| CLONE_THREAD | CLONE_SYSVSEM | CLONE_SETTLS
		| CLONE_PARENT_SETTID | CLONE_CHILD_CLEARTID | CLONE_DETACHED;
	attr = (pthread_attr_t){ 0 };

	if (!libc.can_do_threads) return ENOSYS;
	self = __pthread_self();
	if (!libc.threaded) {
		for (file=*__ofl_lock(); file; file=file->next)
			init_file_lock(file);
		__ofl_unlock();
		init_file_lock(__stdin_used);
		init_file_lock(__stdout_used);
		init_file_lock(__stderr_used);
		__syscall(SYS_rt_sigprocmask, SIG_UNBLOCK, SIGPT_SET, 0, _NSIG/8);
		self->tsd = (void **)__pthread_tsd_main;
		__membarrier_init();
		libc.threaded = 1;
	}
	if (attrp && !c11) attr = *attrp;

	__acquire_ptc();
	if (!attrp || c11) {
		attr._a_stacksize = __default_stacksize;
		attr._a_guardsize = __default_guardsize;
		if (!c11) attr._a_detach = __default_detach;
	}
	tsd_size = __pthread_tsd_size;
	if (libc.tls_size > SIZE_MAX-tsd_size) goto fail;
	need = libc.tls_size + tsd_size;

	if (attr._a_stackaddr) {
		size = attr._a_stacksize;
		if (attr._a_stackaddr < size) goto fail;
		stack_address = attr._a_stackaddr & ~(size_t)15;
		stack_limit_address = attr._a_stackaddr - size;
		if (stack_address < stack_limit_address) goto fail;
		stack = (void *)stack_address;
		stack_limit = (void *)stack_limit_address;
		if (need < size/8 && need < 2048 &&
		    stack_address-stack_limit_address >= need) {
			rounded = stack_address - need;
			rounded -= rounded % sizeof(uintptr_t);
			if (rounded >= stack_limit_address &&
			    rounded-stack_limit_address >= sizeof(struct start_args))
				inline_tsd = 1;
		}
		if (inline_tsd) {
			tsd = (void *)(stack_address-tsd_size);
			stack_address -= need;
			stack = (void *)stack_address;
			memset(stack, 0, need);
		} else {
			if (round_page_size(need, &size)) goto fail;
		}
		guard = 0;
	} else {
		if (round_page_size(attr._a_guardsize, &guard)) goto fail;
		if (attr._a_stacksize > SIZE_MAX-need) goto fail;
		need += attr._a_stacksize;
		if (round_page_size(need, &rounded)) goto fail;
		if (guard > SIZE_MAX-rounded) goto fail;
		size = guard + rounded;
	}

	if (!tsd) {
		if (guard) {
			map = __mmap(0, size, PROT_NONE, MAP_PRIVATE|MAP_ANON, -1, 0);
			if (map == MAP_FAILED) goto fail;
			mapped = 1;
		} else {
			map = __mmap(0, size, PROT_READ|PROT_WRITE, MAP_PRIVATE|MAP_ANON, -1, 0);
			if (map == MAP_FAILED) goto fail;
			mapped = 1;
		}
		map_address = (size_t)map;
		if (map_address > SIZE_MAX-size) goto fail;
		if (guard && __mprotect((void *)(map_address+guard), size-guard,
		    PROT_READ|PROT_WRITE) && errno != ENOSYS) goto fail;
		tsd = (void *)(map_address+size-tsd_size);
		if (!stack) {
			stack = (void *)((size_t)tsd-libc.tls_size);
			stack_limit = (void *)(map_address+guard);
		}
	}

	stack_address = (size_t)stack;
	stack_limit_address = (size_t)stack_limit;
	if (stack_address < stack_limit_address) goto fail;
	rounded = stack_address-stack_address%sizeof(uintptr_t);
	if (rounded < stack_limit_address ||
	    rounded-stack_limit_address < sizeof(struct start_args)) goto fail;

	new = __copy_tls((void *)((size_t)tsd-libc.tls_size));
	new->map_base = map;
	new->map_size = size;
	new->stack = stack;
	new->stack_size = stack_address-stack_limit_address;
	new->guard_size = guard;
	new->self = new;
	new->tsd = (void *)tsd;
	new->locale = &libc.global_locale;
	if (attr._a_detach) {
		new->detach_state = DT_DETACHED;
	} else {
		new->detach_state = DT_JOINABLE;
	}
	new->robust_list.head = &new->robust_list.head;
	new->canary = self->canary;
	new->sysinfo = self->sysinfo;

	stack_address = rounded - sizeof(struct start_args);
	stack = (void *)stack_address;
	args = (void *)stack;
	args->start_func = entry;
	args->start_arg = arg;
	args->control = attr._a_sched ? 1 : 0;

	
	__block_app_sigs(&set);

	
	memcpy(&args->sig_mask, &set, sizeof args->sig_mask);
	args->sig_mask[(SIGCANCEL-1)/8/sizeof(long)] &=
		~(1UL<<((SIGCANCEL-1)%(8*sizeof(long))));

	__tl_lock();
	if (!libc.threads_minus_1++) libc.need_locks = 1;
	ret = __clone((c11 ? start_c11 : start), stack, flags, args, &new->tid, TP_ADJ(new), &__thread_list_lock);

	
	if (ret < 0) {
		ret = -EAGAIN;
	} else if (attr._a_sched) {
		ret = __syscall(SYS_sched_setscheduler,
			new->tid, attr._a_policy, &attr._a_prio);
		if (a_swap(&args->control, ret ? 3 : 0)==2)
			__wake(&args->control, 1, 1);
		if (ret)
			__wait(&args->control, 0, 3, 0);
	}

	if (ret >= 0) {
		new->next = self->next;
		new->prev = self;
		new->next->prev = new;
		new->prev->next = new;
	} else {
		if (!--libc.threads_minus_1) libc.need_locks = 0;
	}
	__tl_unlock();
	__restore_sigs(&set);
	__release_ptc();

	if (ret < 0) {
		if (mapped) __munmap(map, size);
		return -ret;
	}

	*res = new;
	return 0;
fail:
	if (mapped) __munmap(map, size);
	__release_ptc();
	return EAGAIN;
}

weak_alias(__pthread_exit, pthread_exit);
weak_alias(__pthread_create, pthread_create);
