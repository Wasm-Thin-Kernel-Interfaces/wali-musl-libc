#define _GNU_SOURCE
#include <errno.h>
#include <sched.h>
#include "pthread_impl.h"
#include "syscall.h"

/* A child can't share memory or start on another stack, which posix_spawn doesn't rely on. */
int __clone(int (*func)(void *), void *stack, int flags, void *arg, ...)
{
	if ((flags & ~0xff) != (CLONE_VM|CLONE_VFORK)) return -ENOSYS;
	int pid = __syscall_SYS_fork();
	if (!pid) __syscall_SYS_exit_group(func(arg));
	return pid;
}
