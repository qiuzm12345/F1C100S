#ifndef __PTHREAD_MUTEX_H__
#define __PTHREAD_MUTEX_H__
#include "epdk.h"

#define  pthread_mutex_t	__krnl_event_t*

static __inline void pthread_mutex_lock(pthread_mutex_t lock)
{
	__u8		err;
	
	esKRNL_SemPend(lock,0,&err);
}

static __inline void pthread_mutex_unlock(pthread_mutex_t lock)
{
	esKRNL_SemPost(lock);
}

static __inline int pthread_mutex_accept(pthread_mutex_t lock)
{
	return (int)esKRNL_SemAccept(lock);
}

static __inline void pthread_mutex_init(pthread_mutex_t *lock,void *ptr)
{
	__u32  cnt		= (__u32)ptr;
	__u16  user_cnt = (cnt & 0xffff);
	
	*lock = esKRNL_SemCreate((__u16)user_cnt);

	return ;
}

static __inline void pthread_mutex_destroy(pthread_mutex_t lock)
{
	__u8  err;

	esKRNL_SemDel(lock,OS_DEL_ALWAYS,&err);
}


#endif
