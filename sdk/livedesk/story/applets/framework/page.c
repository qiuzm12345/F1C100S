#include "page_i.h"
#include "page_manager.h"
#include "manager_config.h"

#define return_val_if_fail(p, val) if(!(p)) {__msg(" "#p" failed \n"); return (val);}

//获取page状态
//para1: 输入page_id 
//para2：返回操作集
//return id匹配EPDK_OK 否则 EPDK_FAIL
static __s32 _page_get_loadstate(void*para1,void*para2,void*para3)
{
	page_interface_t*page = (page_interface_t*)para1;
	__u8 page_id = *(__u8*)para2;
	page_interface_t **page_found = (page_interface_t**)(para3);
	
	if(page->info.id == page_id)
	{
		*page_found = page;
		return EPDK_OK;
	}
	return EPDK_FAIL;
}

static __s32 _page_get_permission_mutex(void*para1,void*para2,void*para3)
{
	page_interface_t*page = (page_interface_t*)para1;
	__u8 page_id = *(__u8*)para2;
	page_interface_t **page_found = (page_interface_t**)(para3);
	
	if(page->info.permission == page_id)
	{
		*page_found = page;
		return EPDK_OK;
	}
	return EPDK_FAIL;
}

static __s32 _page_get_exist(void*para1,void*para2,void*para3)
{
	page_interface_t*page = (page_interface_t*)para1;
	__u8 page_id = *(__u8*)para2;
	page_interface_t **page_found = (page_interface_t**)(para3);
	
	if(page->info.id == page_id)
	{
		*page_found = page;
		return EPDK_OK;
	}
	return EPDK_FAIL;

}



#if 1
//初始化page管理器
__s32 Page_Init(void)
{
	return ManagerCreate();
}
//销毁page管理器
__s32 Page_Exit(void)
{
	return ManagerDestroy();
}
//注册一个page
__s32 Page_Reg(page_interface_t*page)
{
	return ManagerRegPage(page->info.id,(void*)page);
}

//在所有应用之上创建新的界面
//互斥应用将会被休眠
__s32 Page_Create(__u8 page_id)
{
	page_interface_t *new_page;
	page_interface_t *mutex_page;
	page_interface_t *top_page;
	int ret;
	return_val_if_fail(page_id<PAGE_MAX,EPDK_FAIL);

	top_page = ManagerRunningGetTop();
	if(top_page && top_page->info.id == page_id)
	{
		__log("do not create again\n");
		return EPDK_OK;
	}
	if(top_page&&top_page->info.id != PAGE_HOME)//需要确认新应用创建情况need fix
	{
		top_page->ops.onBackground();
	}
	
	new_page = (page_interface_t *)ManagerGetPage(page_id);//从链表里获取interface
	return_val_if_fail(new_page != NULL,EPDK_FAIL);
	__log("Page_Create id = %d old status = %d\n",new_page->info.id,new_page->info.state);



	switch(new_page->info.state)//检查page状态
	{
		case PAGE_STATE_STOP:
			{
				if(new_page->info.permission != PERMISSION1_)//检查权限
				{
					ManagerRunningForeachDo(_page_get_permission_mutex,(void*)&new_page->info.permission,(void*)&mutex_page);//搜索running
					if(mutex_page)
					{
						mutex_page->ops.onSuspend();
						mutex_page->info.state = PAGE_STATE_SUSPEND;
						ManagerRunningDel(mutex_page->info.id);
						ManagerSuspendPush(mutex_page->info.id);
					}

					ManagerBackgroundForeachDo(_page_get_permission_mutex,(void*)&new_page->info.permission,(void*)&mutex_page);//搜索back
					if(mutex_page)
					{
						mutex_page->ops.onSuspend();
						mutex_page->info.state = PAGE_STATE_SUSPEND;
						ManagerBackgroundDel(mutex_page->info.id);
						ManagerSuspendPush(mutex_page->info.id);
					}
					new_page->ops.onCreate();
					new_page->info.state = PAGE_STATE_RUN;
					ManagerRunningPush(mutex_page->info.id);
				}
				else
				{
					new_page->ops.onCreate();
					new_page->info.state = PAGE_STATE_RUN;
					ManagerRunningPush(new_page->info.id);
					ManagerRunningPrintf();
				}
			}
			break;
		case PAGE_STATE_RUN://running
			{
				page_interface_t *top = ManagerRunningGetTop();
				if(top->info.id != page_id)
				{
					new_page->ops.onResume();
					ManagerRunningSetTop(page_id);
					ManagerRunningPrintf();
				}
				return EPDK_OK;
			}
		case PAGE_STATE_BACKGROUND://background
			{
				if(new_page->info.permission != PERMISSION1_)
				{
					ManagerRunningForeachDo(_page_get_permission_mutex,(void*)&new_page->info.permission,(void*)&mutex_page);
					if(mutex_page)
					{
						mutex_page->ops.onSuspend();
						mutex_page->info.state = PAGE_STATE_SUSPEND;
						ManagerRunningDel(mutex_page->info.id);
						ManagerSuspendPush(mutex_page->info.id);
					}
					new_page->ops.onResume();
					ManagerRunningPush(mutex_page->info.id);
				}
				else
				{
					new_page->ops.onResume();
					new_page->info.state = PAGE_STATE_RUN;
					ManagerBackgroundDel(new_page->info.id);
					ManagerRunningPush(new_page->info.id);
					ManagerRunningPrintf();
				}
			}
			break;
		case PAGE_STATE_SUSPEND://suspend
			{
				if(new_page->info.permission != PERMISSION1_)
				{
					ManagerRunningForeachDo(_page_get_permission_mutex,(void*)&new_page->info.permission,(void*)&mutex_page);
					if(mutex_page)
					{
						mutex_page->ops.onSuspend();
						mutex_page->info.state = PAGE_STATE_SUSPEND;
						ManagerRunningDel(mutex_page->info.id);
						ManagerSuspendPush(mutex_page->info.id);
					}

					ManagerBackgroundForeachDo(_page_get_permission_mutex,(void*)&new_page->info.permission,(void*)&mutex_page);
					if(mutex_page)
					{
						mutex_page->ops.onSuspend();
						mutex_page->info.state = PAGE_STATE_SUSPEND;
						ManagerBackgroundDel(mutex_page->info.id);
						ManagerSuspendPush(mutex_page->info.id);
					}
					new_page->ops.onResume();
					new_page->info.state = PAGE_STATE_RUN;
					ManagerRunningPush(mutex_page->info.id);
				}
				else
				{
					new_page->ops.onResume();
					new_page->info.state = PAGE_STATE_RUN;
					ManagerRunningPush(new_page->info.id);
					ManagerRunningPrintf();
				}
			}
			break;
		default:
			break;
	}
	return EPDK_OK;


}

//直接删除界面，删除对应链表结点
__s32 Page_Destroy(__u8 page_id)
{
	page_interface_t *del_page;
	page_interface_t *mutex_page;
	return_val_if_fail(page_id<PAGE_MAX,EPDK_FAIL);

	del_page = (page_interface_t *)ManagerGetPage(page_id);
	
	return_val_if_fail(del_page != NULL,EPDK_FAIL);

	switch(del_page->info.state)
	{
		case PAGE_STATE_STOP://stop
			{
				__wrn("page %d Page has been destroyed already\n");
			}
			break;
		case PAGE_STATE_RUN://run
			{
				del_page->ops.onDestroy();
				del_page->info.state = PAGE_STATE_STOP;
				ManagerRunningDel(page_id);
			}
			break;
		case PAGE_STATE_BACKGROUND://background
			{
				del_page->ops.onDestroy();
				del_page->info.state = PAGE_STATE_STOP;
				ManagerBackgroundDel(page_id);
			}
			break;
		case PAGE_STATE_SUSPEND:
			{
				del_page->ops.onDestroy();
				del_page->info.state = PAGE_STATE_STOP;
				ManagerSuspendDel(page_id);
			}
			break;
		default:break;
	}
	return EPDK_OK;
}

__s32 Page_SetState(__u8 page_id,__u32 page_state)
{
//	switch(page_state)
//	{
//		case PAGE_STATE_RUN:
//		case PAGE_STATE_STOP:
//		case PAGE_STATE_BACKGROUND:
//		case PAGE_STATE_SUSPEND:
//	}
	return EPDK_OK;
}
__s32 Page_ToBackground(__u8 page_id)
{
	page_interface_t *run_page;
	
	ManagerRunningForeachDo(_page_get_exist,(void*)&page_id,(void*)&run_page);
	if(run_page != NULL)
	{
		run_page->ops.onBackground();
		ManagerRunningDel(page_id);
		ManagerBackgroundPush(page_id);
	}
	else
	{
		__wrn("page %d  not found!\n");
	}
	return EPDK_OK;
}
__s32 Page_ToSuspend(__u8 page_id)
{
	page_interface_t *run_page=NULL;
	
	ManagerRunningForeachDo(_page_get_exist,(void*)&page_id,(void*)&run_page);
	if(run_page != NULL)
	{
		run_page->ops.onSuspend();
		ManagerRunningDel(page_id);
		ManagerSuspendPush(page_id);
	}
	else
	{
		ManagerBackgroundForeachDo(_page_get_exist,(void*)&page_id,(void*)&run_page);
		if(run_page != NULL)
		{
			run_page->ops.onSuspend();
			ManagerRunningDel(page_id);
			ManagerSuspendPush(page_id);
		}
		else
		{
			__wrn("page not found!\n");
			return EPDK_FAIL;
		}
	}
	
	return EPDK_OK;
}



//返回主界面
__s32 Page_GoHome()
{
	page_interface_t *temp_page = (page_interface_t *)ManagerRunningGetTop();
	if(temp_page != NULL)
	{
		while(temp_page)
		{
			if(temp_page->info.id != PAGE_HOME)
			{
				temp_page->ops.onBackground();
				temp_page->info.state = PAGE_STATE_BACKGROUND;
				ManagerBackgroundPush(temp_page->info.id);
				ManagerRunningPop();
				
				ManagerRunningPrintf();
			}
			else
			{
				//ManagerRunningPush(temp_page->info.id);
				if(temp_page->info.state != PAGE_STATE_RUN)
				{
					
					temp_page->ops.onResume();
					
					temp_page->info.state = PAGE_STATE_RUN;
				}
				else{
				__log("already at home!\n");
				return EPDK_OK;
					}
			}
			temp_page = (page_interface_t *)ManagerRunningGetTop();
		}
	}
	else
	{
		__err("Page_GoHome there is no home ");
		return EPDK_FAIL;
	}
	return EPDK_OK;

}
//返回上一个界面
__s32 Page_GoBack()
{
	page_interface_t *cur_page = (page_interface_t *)ManagerRunningGetTop();
	if(cur_page->info.id == PAGE_HOME)
	{
		__wrn("back to home already!\n");
		return EPDK_FAIL;
	}
	else
	{
		return EPDK_OK;
	}
	
}	

#endif































#if 0



//在所有应用上创建新应用
//其他应用进入background
//如果存在互斥应用，命令其休眠
__s32 Page_Create(__u8 page_id)
{
	page_interface_t*new_page;
	page_interface_t*temp_page;
	page_interface_t*load = NULL,*mutex = NULL;
	__u8 temp_id;
	__log("run to Page_Create id = %d\n",page_id);
	//检查是否是正在运行的应用
	temp_page = ManagerGetFront();
	if(temp_page)
	{
		__log("front in\n");
		if(temp_page->info.id == page_id)
		{
			__wrn("do not create again\n");
			return EPDK_OK;
		}
	}

	//检查新应用是否在running/sleep链表中，恢复到前台
	ManagerForeachBackgroundDo(_page_get_loadstate,&page_id,&load);
	//if(!load)
	//{
	//	ManagerForeachSuspendDo(_page_get_loadstate,&page_id,&load);
	//}
	if(!load)
	{
		//获取新应用操作集
		__log("before ManagerGetPage id = %d\n",page_id);
		new_page = ManagerGetPage(page_id);
		{
			if(!new_page)
			{
				return EPDK_FAIL;
			}
		} 
		//检查新应用是否和别的应用冲突，如果冲突，命令别的应用暂停
		if(0)//new_page->info.permission != PERMISSON1_)//有权限
		{
			/* 杀掉互斥应用程序 */
			ManagerForeachBackgroundDo(_page_get_permission_mutex,&new_page->info.permission,&temp_page);
			if( temp_page != NULL)
			{	
				temp_page->ops.onSuspend();
				//temp_page->info.state = PAGE_STATUS_SUSPEND;
			}
		}
		
		{
			__log("run to onCreate\n");
			new_page->ops.onCreate();
			if(temp_page)
			{
				temp_page->ops.onBackground();
				ManagerBackgroundAdd(temp_page->info.id);
			}
			//new_page->info.state = PAGE_STATUS_FRONT;
			ManagerPush(page_id);
		} 
	}
	else//之前已经加载过该应用，直接唤醒
	{
		load->ops.onResume();
		//load->info.state = PAGE_STATUS_FRONT;
		Page_BackgroundToTop(page_id);
		//ManagerPush(page_id);
	}
}
//删除一个应用
__s32 Page_Destroy(__u8 page_id)
{
	page_interface_t*temp_page;
	//IS_PAGE
	temp_page  = ManagerGetPage(page_id);//获取操作集

	switch(temp_page->info.state)
	{
		case 0://stop
			__wrn("page %d destroyed already!\n");
			break;
		case 1://running
			ManagerPush(LIST_FOR_RUN,)
			break;
		case 2://background
			break;
		case 3://suspend
			break;
		default:
			break;
	}
		temp_page->ops.onDestroy();

}
//删除当前应用并切换到新应用
//如果存在互斥应用，命令其休眠
__s32 Page_Switch(__u8 page_id)
{
	Page_Destroy();
	Page_Create(page_id);
}
//使当前应用进入后台
__s32 Page_TopToBackground()
{
	page_interface_t*temp_page;
	temp_page = ManagerGetFront();
	if(temp_page)
	{
		temp_page->ops.onBackground();
		
		return EPDK_OK;
	}
	
	return EPDK_FAIL;

}
//主动唤醒一个应用
__s32 Page_BackgroundToTop(__u8 page_id)
{
	
}
//返回桌面
__s32 Page_GoHome()
{
	
}
//返回上一个页面
__s32 Page_GoBack()
{
	Page_Destroy();
}

//销毁桌面
__s32 Page_DestroyHome()
{
	
}



#endif













#if 0
static __s32 is_page(page_interface_t*page,void*para1,void*para2)
{
	char* name = (char*)para1;
	if(STRCMP(page->info.name,name) == 0)
	{
		//*(page_interface_t*)para2 = page;
		return EPDK_OK;
	}
	else
	{
		para2 = NULL;
		return EPDK_FAIL;
	}
}

static __s32 _page_get_loadstate(page_interface_t*page,void*para1,void*para2)
{
	if(STRCMP(page->info.name,(char*)para1) == 0)
	{
		//*(page_interface_t*)para2 = page;
		return EPDK_OK;
	}
	else
	{
		//*para2 = NULL;
		return EPDK_FAIL;
	}
}
static __s32 _page_get_state(page_interface_t*page,void*para1,void*para2)
{
	if(page->info.state == (__u32)para1)
	{
		//*para2 = EPDK_OK;
		return EPDK_OK;
	}
	else
	{
		//*para2 = EPDK_FAIL;
		return EPDK_FAIL;
	}
}
static __s32 _page_get_permission_mutex(page_interface_t*page,void*para1,void*para2)
{
	if(page->info.permission == para1)
	{
		//*para2 = page;
		return EPDK_OK;
	}
	else
	{
		//*para2 = NULL;
		return EPDK_FAIL;
	}
}


//添加一个界面到页面管理器
__s32 Page_Reg(page_interface_t*page)
{
	_ManagerSetPage(page);
}
//在所有应用之上创建新的应用
//互斥应用将会暂停（不可见，释放冲突资源）

__s32 Page_Create(char *name)
{
	page_interface_t*new_page;
	page_interface_t*temp_page;
	page_interface_t*load,*mutex;

	//检查是否是正在运行的应用
	temp_page = _ManagerGetFront();
	if(STRCMP(temp_page->info.name,name) == 0)
	{
		__wrn("do not create again\n");
		return EPDK_OK;
	}

	//检查新应用是否在running/sleep链表中，恢复到前台
	_ManagerForeachDo(_page_get_loadstate,name,&load);

	if(!load)
	{
		//获取新应用操作集
		_ManagerGetPage(is_page,name,&new_page);
		{
			if(!new_page)
			{
				return EPDK_FAIL;
			}
		}
		//检查新应用是否和别的应用冲突，如果冲突，命令别的应用暂停
		if(1)//new_page->info->permission != PERMISSON_)//有权限
		{
			/* 杀掉互斥应用程序 */
			_ManagerForeachDo(_page_get_permission_mutex,&new_page->info.permission,&temp_page);
			if( temp_page != NULL)
			{	
				temp_page->ops.onSuspend();
				//temp_page->info.state = PAGE_STATUS_SUSPEND;
			}
		}
		
		{
			new_page->ops.onCreate();
			//new_page->info.state = PAGE_STATUS_FRONT;
			_ManagerPush(new_page);
		} 
	}
	else//之前已经加载过该应用，直接唤醒
	{
		load->ops.onResume();
		//load->info.state = PAGE_STATUS_FRONT;
		_ManagerDel(load);
		_ManagerPush(load);
	}
}
//删除一个应用
__s32 Page_Destroy(char*name)
{
	page_interface_t*page;

	page = _ManagerGetPage(name);
	page->ops.onDestroy();
	_ManagerDel(page);

}
//删除所有正在运行的应用
__s32 Page_DestroyAll()
{
	
}
//获取页面状态
__s32 Page_GetStatus(char*name)
{
}

//删除当前界面并切换到新的界面
__s32 Page_Switch(char*name)
{
	
}
//使正在运行的应用进入后台
__s32 Page_FrontToBackground()
{
	
}
//唤醒后台应用
__s32 Page_BackgroundToFront(char*name)
{
}
//使正在运行的应用进入休眠
__s32 Page_FrontToSuspend()
{
	
}
//唤醒休眠应用
__s32 Page_SuspendToFront(char*name)
{
}






#endif







































#if 0
__s32 page_init(void)
{
	Page_ManagerCreate();
}
//注册界面到管理器
void page_reg(page_interface_t*page)
{
	Page_ManagerSetPages(page);
}

//创建一个界面，在所有应用之上,互斥应用将会休眠
//应用状态：
void page_create(char*name)
{
	page_interface_t* front = NULL;
	page_interface_t* background = NULL;
	front = Page_ManagerGetFront();//前台应用
	
	//IS_PAGES();
	if(front != NULL)//存在前台应用
	{
		if(STRCMP(front->info->name,name) == 0)//重复创建，直接返回
		{
			__wrn("app create already");
			return EPDK_OK;
		}
		else
		{
			//检查互斥应用
			if(0)
			{
				front->ops->onBackground();//将当前应用放到后台
				front = Page_ManagerGetPages(name);
				front->ops->onCreate();
				Page_ManagerSetFront(front);
			}
			else
			{
				front->ops->onBackground();
				Page_ManagerPush(front);//将当前应用放到后台
				
				front = Page_ManagerGetPages(name);
				front->ops->onCreate();
				Page_ManagerSetFront(front);
				Page_ManagerPush(front);//将新创建应用放到栈
			}
		}
	}
	else
	{
		front = Page_ManagerGetPages(name);
		front->ops->onCreate();
	}
	//检查background应用，如果有互斥应用，命令其释放相关资源
	
	
}
//销毁当前界面，弹出
void page_destroy(void)
{
	page_interface_t* front = NULL;
	front = Page_ManagerGetFront();//前台应用
	if(front)
	{
		front->ops->onDestroy();	
	}
}
//销毁所有界面
void page_destroy_all(void)
{
	page_interface_t* front = NULL;
	
	page_interface_t* background = NULL;
	front = Page_ManagerGetFront();//前台应用
	if(front)
	{
		front->ops->onDestroy();	
	}
	
	do
	{
		background = Page_ManagerPop();
		if(background)
		{
			background->ops->onDestroy();
		}
	}
	while(background)

}
//为主界面添加子界面
void page_sub_add(page_interface_t*page)
{
}
//切换界面，删除当前界面,互斥应用将会休眠
void page_switch(char*name)
{
	page_destroy();
	page_create(name);
}
void page_background()
{
	page_interface_t* front = NULL;
	front = Page_ManagerGetFront();//前台应用
	if(front)
	{
		front->ops->onBackground();	
	}
}
void page_resume()
{

}
//返回上一个界面
void page_goback(void)
{
	page_interface_t* front = NULL;
	front = Page_ManagerGetFront();//前台应用
	if(front)
	{
		front->ops->onBackground();	
	}
}
//直接返回home
void page_gohome()
{
}
void page_msgproc()
{
}
//设置home，如果不设置，认为第一个注册应用为home
void page_sethome()
{
}


#endif

