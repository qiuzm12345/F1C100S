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
* File   : lock.c
* Version: V1.0
* By     : Eric_wang
* Date   : 2011-3-6
* Description:
********************************************************************************
*/
#include "cactilock.h"

void Impl_CactiLock_Unlock(CactiLock *thiz)
{
	if (thiz->SimpleLock != NULL)
	{
		esKRNL_SemPost(thiz->SimpleLock);
	}
}
void Impl_CactiLock_Lock(CactiLock *thiz)    //必须lock到
{
	__u8        err;

	if (thiz->SimpleLock != NULL)
	{
		__s32 tmptime = esKRNL_TimeGet();
		esKRNL_SemPend(thiz->SimpleLock, 6000, &err);
		tmptime = esKRNL_TimeGet() - tmptime;
		if (tmptime >= 1500)
		{
			__log("=========%s pend time:%d!======\n", thiz->name, tmptime);
		}
		if (err != OS_NO_ERR)
		{
			__log("=========%s pend failed:%d!======\n", thiz->name, err);
		}
	}
}
__s32 Impl_CactiLock_Accept(CactiLock *thiz)        //lock不到，就返回FAIL
{
	__s32   ret = esKRNL_SemAccept(thiz->SimpleLock);

	if(!ret)
	{
		return EPDK_FAIL;
	}
	else
	{
		return EPDK_OK;
	}
}
__s32 CactiLock_Init(CactiLock *thiz, char *name)
{
	if (name != NULL)
	{
		eLIBs_strncpy((char *)thiz->name, name, HERB_MODULE_NAME_LEN - 1);
	}
	else
	{
		eLIBs_strncpy((char *)thiz->name, "unknow locker", HERB_MODULE_NAME_LEN - 1);
	}
	thiz->SimpleLock = esKRNL_SemCreate(KRNL_UNLOCKVAL);
	thiz->unlock = Impl_CactiLock_Unlock;
	thiz->lock = Impl_CactiLock_Lock;
	thiz->accept = Impl_CactiLock_Accept;
	return EPDK_OK;
}
__s32 CactiLock_Exit(CactiLock *thiz)
{
	__u8  err;
	if (thiz->SimpleLock != NULL)
	{
		esKRNL_SemDel(thiz->SimpleLock, OS_DEL_ALWAYS, &err);
		thiz->SimpleLock = NULL;
	}
	return EPDK_OK;
}

