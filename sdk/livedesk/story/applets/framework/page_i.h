#ifndef __PAGE_I_H__
#define __PAGE_I_H__
#include "epdk.h"

#define MALLOC eLIBs_malloc
#define MEMSET eLIBs_memset
#define STRCMP eLIBs_strcmp

typedef enum
{
	PAGE_STATE_STOP,
 	PAGE_STATE_RUN,
 	PAGE_STATE_BACKGROUND,
 	PAGE_STATE_SUSPEND,
}page_state_e;
	
typedef enum
{
	PERMISSION1_ = 0,
	PERMISSION_AUDIO1,
	
}page_permission_e;



	
typedef struct 
{
	 __s32 (*onCreate)		(void);// 创建界面（后台绘制）
	 __s32 (*onBackground) 	(void);// 进入后台，不可见，不停止,被新的应用覆盖
	 __s32 (*onSuspend)		(void);// 暂停，不可见，停止，释放冲突资源
	 __s32 (*onResume)		(void);// 恢复到前台
	 __s32 (*onDestroy)		(void);// 完全删除界面，释放所有资源
	 __s32 (*onEvent)		(void);// 事件处理
}page_ops_t;

typedef struct 
{
	 __u8  id;
	 __u32 icon;
	 __u32 state;
	 __u32 permission;
	 void* user_data;
}page_info_t;

typedef struct 
{
	page_ops_t  ops;
	page_info_t info;
}page_interface_t; 


#endif

