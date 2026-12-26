#include <sys/shm.h>
#include <endian.h>
#include "syscall.h"
#include "ipc.h"

#if __BYTE_ORDER != __BIG_ENDIAN
#undef SYSCALL_IPC_BROKEN_MODE
#endif

#if defined(__x86_64__) && defined(LEBIRUN_SYSCALL_FLAG)
struct kernel_shmid_ds {
	struct ipc_perm perm;
	size_t size;
	time_t atime, dtime, ctime;
	pid_t cpid, lpid;
	unsigned long nattch;
	unsigned long reserved[2];
};
#endif

int shmctl(int id, int cmd, struct shmid_ds *buf)
{
#if IPC_TIME64
	struct shmid_ds out, *orig;
#endif
#ifdef SYSCALL_IPC_BROKEN_MODE
	struct shmid_ds tmp;
#endif
#if defined(__x86_64__) && defined(LEBIRUN_SYSCALL_FLAG)
	struct kernel_shmid_ds native;
	int operation;
#endif
	int r;

#if defined(__x86_64__) && defined(LEBIRUN_SYSCALL_FLAG)
	operation = IPC_CMD(cmd);
	if (buf && (operation == IPC_CMD(IPC_STAT) || operation == IPC_CMD(SHM_STAT) ||
	            operation == IPC_CMD(SHM_STAT_ANY))) {
		r = __syscall(SYS_shmctl, id, operation, &native);
		if (r >= 0) {
			*buf = (struct shmid_ds){0};
			buf->shm_perm = native.perm;
			buf->shm_segsz = native.size;
			buf->shm_atime = native.atime;
			buf->shm_dtime = native.dtime;
			buf->shm_ctime = native.ctime;
			buf->__shm_atime_lo = (unsigned long)native.atime;
			buf->__shm_dtime_lo = (unsigned long)native.dtime;
			buf->__shm_ctime_lo = (unsigned long)native.ctime;
			buf->shm_cpid = native.cpid;
			buf->shm_lpid = native.lpid;
			buf->shm_nattch = native.nattch;
		}
		return __syscall_ret(r);
	}
#endif
#if IPC_TIME64
	if (cmd&IPC_TIME64) {
		out = (struct shmid_ds){0};
		orig = buf;
		buf = &out;
	}
#endif
#ifdef SYSCALL_IPC_BROKEN_MODE
	if (cmd == IPC_SET) {
		tmp = *buf;
		tmp.shm_perm.mode *= 0x10000U;
		buf = &tmp;
	}
#endif
#ifndef SYS_ipc
	r = __syscall(SYS_shmctl, id, IPC_CMD(cmd), buf);
#else
	r = __syscall(SYS_ipc, IPCOP_shmctl, id, IPC_CMD(cmd), 0, buf, 0);
#endif
#ifdef SYSCALL_IPC_BROKEN_MODE
	if (r >= 0) switch (cmd | IPC_TIME64) {
	case IPC_STAT:
	case SHM_STAT:
	case SHM_STAT_ANY:
		buf->shm_perm.mode >>= 16;
	}
#endif
#if IPC_TIME64
	if (r >= 0 && (cmd&IPC_TIME64)) {
		buf = orig;
		*buf = out;
		IPC_HILO(buf, shm_atime);
		IPC_HILO(buf, shm_dtime);
		IPC_HILO(buf, shm_ctime);
	}
#endif
	return __syscall_ret(r);
}
