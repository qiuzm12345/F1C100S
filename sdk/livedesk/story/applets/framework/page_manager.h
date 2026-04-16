#ifndef __PAGE_MANAGER_H__
#define __PAGE_MANAGER_H__

#include "apps.h"

typedef __s32 (*manager_cb)(void*pages,void *para1, void *para2); 		/* ±éÀú»Øµ÷ */

__s32 ManagerCreate(void);
__s32 ManagerDestroy(void);
__s32 ManagerRegPage( __u8 page_id,void*page);
void* ManagerGetPage(__u8 page_id);

__s32 ManagerRunningPush(__u8 page_id);
__s32 ManagerRunningPop(void);
__s32 ManagerRunningDel(__u8 page_id);
__s32 ManagerRunningForeachDo(manager_cb function,void*para1,void*para2);
__s32 ManagerRunningSetTop(__u8 page_id);
void* ManagerRunningGetTop(void);
__s32 ManagerRunningPrintf(void);

__s32 ManagerBackgroundPush(__u8 page_id);
__s32 ManagerBackgroundPop(void);
__s32 ManagerBackgroundDel(__u8 page_id);
__s32 ManagerBackgroundForeachDo(manager_cb function,void*para1,void*para2);
void* ManagerBackgroundGetTop(void);
__s32 ManagerBackgroundPrintf(void);

__s32 ManagerSuspendPush(__u8 page_id);
__s32 ManagerSuspendPop(void);
__s32 ManagerSuspendDel(__u8 page_id);
__s32 ManagerSuspendForeachDo(manager_cb function,void*para1,void*para2);
void* ManagerSuspendGetTop(void);
__s32 ManagerSuspendPrintf(void);






















#endif
