/*
********************************************************************************
*                                    eMOD
*                   the Easy Portable/Player Develop Kits
*                               mod_cedar sub-system
*                          (module name, e.g.mpeg4 decoder plug-in) module
*
*          (c) Copyright 2010-2012, Allwinner Microelectronic Co., Ltd.
*                              All Rights Reserved
*
* File   : lock.h
* Version: V1.0
* By     : Eric_wang
* Date   : 2011-3-6
* Description:
	简单的互斥锁，基于信号量的封装
********************************************************************************
*/
#ifndef _CACTI_LOCK_H_
#define _CACTI_LOCK_H_

#include "epdk.h"
#define KRNL_LOCKVAL        (0) //表示初始化时是否锁住
#define KRNL_UNLOCKVAL      (1)

#define HERB_MODULE_NAME_LEN 64
#define HERB_MAX_OBJ_NUM     4

#define DISABLE_OS_TASK_SWITCH()        esKRNL_SchedLock()
#define ENABLE_OS_TASK_SWITCH()         esKRNL_SchedUnlock()

typedef struct tag_HerbLock	CactiLock;
typedef void       (*CactiLock_Unlock)         (CactiLock *thiz);
typedef void       (*CactiLock_Lock)           (CactiLock *thiz);    //必须lock到
typedef __s32      (*CactiLock_Accept)         (CactiLock *thiz);    //lock不到，就返回FAIL
typedef struct tag_HerbLock
{
	__u8*              name[HERB_MODULE_NAME_LEN];
	__krnl_event_t*    SimpleLock;       //锁,这里就是semaphore，在构造时必须创建
	CactiLock_Unlock    unlock;
	CactiLock_Lock      lock;  //必须lock到
	CactiLock_Accept    accept; //lock不到，就返回FAILURE
}CactiLock;

extern __s32 CactiLock_Init(CactiLock *thiz, char *name);
extern __s32 CactiLock_Exit(CactiLock *thiz);
#endif  /* _CACTI_LOCK_H_ */

