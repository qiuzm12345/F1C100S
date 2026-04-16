#ifndef __LIST_H__
#define __LIST_H__
#include "epdk.h"
#include "lvgl.h"
#include "apps.h"
#define  OBJ_NAME_MAX 32



typedef struct app_ops_s
{
	 __s32 (*create)		(void);//创建应用
	 __s32 (*destroy) 		(void);//删除应用
	 __s32 (*sleep)		    (void);//隐藏界面
	 __s32 (*resume)		(void);//恢复界面
	 __s32 (*msg_prog)		(__gui_msg_t*msg);
}applet_ops_t;

typedef struct app_info_s
{
	 char* name;
	 __u32 icon;
	// ActivityState	 state; 		 // Activity状态
}applet_info_t;


typedef struct app_interface_s
{
	applet_ops_t  ops;
	applet_info_t info;
}app_interface_t;

typedef struct app_list_s
{	
	app_interface_t *app_interface;
	struct app_list_s *next;
}app_list_t;


//#include "setting.h"
//#include "music_i.h"

#endif

