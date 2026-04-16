#include "page.h"
#include "manager_config.h"
#include "page_manager.h"
#define MALLOC eLIBs_malloc
#define MEMSET eLIBs_memset
#define STRCMP eLIBs_strcmp
#define FREE   eLIBs_free

#if 1
//typedef __s32 (*manager_cb)(void*pages,void *para1, void *para2); 		/* 遍历回调 */
#define return_val_if_fail(p, val) if(!(p)) {__msg(" "#p" failed \n"); return (val);}
#define PAGE_NUM PAGE_MAX


typedef struct page_node_s
{	
	void* data; 
	struct page_node_s *next;
}page_node_t,page_list_t;

typedef struct 
{
	void*  pages[PAGE_NUM];//所有应用的操作集4*6 24 
	//page_list_t free[PAGE_MAX];//空闲节点，静态链表4*6*2 48
	
	page_list_t *running;//前台应用的链表4*1 4
	page_list_t *background;//后台应用链表4*1 4
	page_list_t *suspend;//休眠应用链表4*1 4
}page_manager_t;

page_manager_t* g_manager = NULL;
#endif

#if 0
typedef __s32 (*manager_cb)(void *ctx1, void *ctx2); 		/* 遍历回调 */
#define return_val_if_fail(p, val) if(!(p)) {__msg(" "#p" failed \n"); return (val);}

#if 1

typedef enum 
{	
	LIST_FOR_STOP,
	LIST_FOR_RUN,
	LIST_FOR_BACKGROUND,
	LIST_FOR_SUSPEND,
}list_type,;


#define PAGE_MAX_NUM
typedef struct page_node_s
{	
	page_interface_t *data; 
	struct page_node_s *next;
}page_node_t,page_list_t;

typedef struct 
{
	page_interface_t* pages[PAGE_MAX];//所有应用的操作集4*6 24 
	page_list_t free[PAGE_MAX];//空闲节点，静态链表4*6*2 48
	
	page_list_t *running;//前台应用的链表4*1 4
	page_list_t *background;//后台应用链表4*1 4
	page_list_t *suspend;//休眠应用链表4*1 4
}page_manager_t;
#endif

page_manager_t* g_manager = NULL;

#endif




#if 1
//创建page管理器
__s32 ManagerCreate(void)
{
	if(g_manager == NULL)
	{
		g_manager = (page_manager_t*)MALLOC(sizeof(page_manager_t));
		if(g_manager == NULL)
		{
			__wrn("page manager malloc err!\n");
			return EPDK_FAIL;
		}
		else
		{
			MEMSET(g_manager,0,sizeof(page_manager_t));
			return EPDK_OK;
		}
	}
	else
	{
		__wrn("page manager init already!\n");
		return EPDK_OK;
	}
}
//销毁管理器
__s32 ManagerDestroy(void)
{
	if(g_manager)
	{
		FREE(g_manager);
		g_manager = NULL;
	}
	else
	{
	}
	return EPDK_OK;
}
//向管理器注册一个页面
__s32 ManagerRegPage( __u8 page_id,void*page)
{
	return_val_if_fail(g_manager!=NULL,EPDK_FAIL);
	g_manager->pages[page_id] = page;
	return EPDK_OK;
	
}
//从管理器获取一个页面
void* ManagerGetPage(__u8 page_id)
{
	return_val_if_fail(g_manager!=NULL,EPDK_FAIL);
	return g_manager->pages[page_id];
}

//获取running栈顶page操作集
void* ManagerRunningGetTop(void)
{
	page_list_t * running = g_manager->running;
	if(running != NULL)
	{
		return running->data;
	}
	else
	{
		return NULL;
	}
}
//向running压栈
__s32 ManagerRunningPush(__u8 page_id)
{
	page_list_t * running = g_manager->running;
	page_node_t* node = (page_node_t*)MALLOC(sizeof(page_node_t));
	if(node == NULL)
	{
		return EPDK_FAIL;
	}
	else
	{
		MEMSET(node,0,sizeof(page_node_t));
	}
	node->data = g_manager->pages[page_id];//直接保存操作集
	node->next = running;//更换头结点
	g_manager->running = node;
	return EPDK_OK;
}
//从running出栈
__s32 ManagerRunningPop(void)
{
	page_list_t * running = g_manager->running;
	if(running != NULL && running->next != NULL)
	{
		g_manager->running = running->next;//释放头结点
		FREE(running);	
	}
	else if(running != NULL && running->next == NULL)
	{
		g_manager->running = NULL;
		FREE(running);
	}
	return EPDK_OK;
}
//删除running某一元素
__s32 ManagerRunningDel(__u8 page_id)
{
	page_list_t * running = g_manager->running;
	page_list_t * prev = g_manager->running;
	while(running)
	{
		if(running->data == g_manager->pages[page_id])
		{
			prev->next = running->next;
			FREE(running);
			return EPDK_OK;
		}
		prev = running;
		running = running->next;
	}

	return EPDK_FAIL;
}

//遍历running所有元素并执行指定函数
__s32 ManagerRunningForeachDo(manager_cb function,void*para1,void*para2)
{
	page_list_t * running = g_manager->running;
	while(running)
	{
		if((*function)(running->data,para1,para2) == EPDK_OK)
		{
			return EPDK_OK;
		}
		running = running->next;
	}
	return EPDK_FAIL;
}
//打印running
__s32 ManagerRunningPrintf(void)
{
	int cnt = 0;
	page_list_t * running = g_manager->running;
	page_interface_t*page = NULL;
	while(running)
	{
		page = running->data;
		__log("running %d = %d\n",cnt,page->info.id);
		running = running->next;
		cnt++;
	}
}
__s32 ManagerRunningSetTop(__u8 page_id)
{
	ManagerRunningDel(page_id);	
	ManagerRunningPush(page_id);
}




//获取Background栈顶page操作集
void* ManagerBackgroundGetTop(void)
{
	page_list_t * background = g_manager->background;
	return background->data;
}
//向Background压栈
__s32 ManagerBackgroundPush(__u8 page_id)
{
	page_list_t * background = g_manager->background;
	page_node_t* node = (page_node_t*)MALLOC(sizeof(page_node_t));
	if(node == NULL)
	{
		return EPDK_FAIL;
	}
	else
	{
		MEMSET(node,0,sizeof(page_node_t));
	}
	node->data = g_manager->pages[page_id];//直接保存操作集
	node->next = background;//更换头结点
	g_manager->background = node;
	return EPDK_OK;
}
//从Background出栈
__s32 ManagerBackgroundPop(void)
{
	page_list_t * background = g_manager->background;
	if(background != NULL && background->next != NULL)
	{
		g_manager->background = background->next;//释放头结点
		FREE(background);	
	}
	else if(background != NULL && background->next == NULL)
	{
		g_manager->background = NULL;
		FREE(background);
	}
	return EPDK_OK;
}
//删除Background某一元素
__s32 ManagerBackgroundDel(__u8 page_id)
{
	page_list_t * background = g_manager->background;
	page_list_t * prev = g_manager->background;
	while(background)
	{
		if(background->data == g_manager->pages[page_id])
		{
			prev->next = background->next;
			FREE(background);
			return EPDK_OK;
		}
		prev = background;
		background = background->next;
	}

	return EPDK_FAIL;
}

//遍历Background所有元素并执行指定函数
__s32 ManagerBackgroundForeachDo(manager_cb function,void*para1,void*para2)
{
	page_list_t * background = g_manager->background;
	while(background)
	{
		if((*function)(background->data,para1,para2) == EPDK_OK)
		{
			return EPDK_OK;
		}
		background = background->next;
	}
	return EPDK_FAIL;
}

//打印background
__s32 ManagerBackgroundPrintf(void)
{
	int cnt = 0;
	page_list_t * background = g_manager->background;
	page_interface_t*page = NULL;
	while(background)
	{
		page = background->data;
		__log("running %d = %d\n",cnt,page->info.id);
		background = background->next;
		cnt++;
	}
}


//获取Suspend栈顶page操作集
void* ManagerSuspendGetTop(void)
{
	page_list_t * suspend = g_manager->suspend;
	return suspend->data;
}
//向Suspend压栈
__s32 ManagerSuspendPush(__u8 page_id)
{
	page_list_t * suspend = g_manager->suspend;
	page_node_t* node = (page_node_t*)MALLOC(sizeof(page_node_t));
	if(node == NULL)
	{
		return EPDK_FAIL;
	}
	else
	{
		MEMSET(node,0,sizeof(page_node_t));
	}
	node->data = g_manager->pages[page_id];//直接保存操作集
	node->next = suspend;//更换头结点
	g_manager->suspend = node;
	return EPDK_OK;
}
//从Suspend出栈
__s32 ManagerSuspendPop(void)
{
	page_list_t * suspend = g_manager->suspend;
	if(suspend != NULL && suspend->next != NULL)
	{
		g_manager->suspend = suspend->next;//释放头结点
		FREE(suspend);	
	}
	else if(suspend != NULL && suspend->next == NULL)
	{
		g_manager->suspend = NULL;
		FREE(suspend);
	}
	return EPDK_OK;
}
//删除Suspend某一元素
__s32 ManagerSuspendDel(__u8 page_id)
{
	page_list_t * suspend = g_manager->suspend;
	page_list_t * prev = g_manager->suspend;
	while(suspend)
	{
		if(suspend->data == g_manager->pages[page_id])
		{
			prev->next = suspend->next;
			FREE(suspend);
			return EPDK_OK;
		}
		prev = suspend;
		suspend = suspend->next;
	}

	return EPDK_FAIL;
}

//遍历Suspend所有元素并执行指定函数
__s32 ManagerSuspendForeachDo(manager_cb function,void*para1,void*para2)
{
	page_list_t * suspend = g_manager->suspend;
	while(suspend)
	{
		if((*function)(suspend->data,para1,para2) == EPDK_OK)
		{
			return EPDK_OK;
		}
		suspend = suspend->next;
	}
	return EPDK_FAIL;
}


#endif












#if 0
static __s32 _find_free_node()
{

}



__s32 ManagerCreate()
{
	if(g_manager == NULL)
	{
		g_manager = (page_manager_t*)MALLOC(sizeof(page_manager_t));
		if(g_manager == NULL)
		{
			__wrn("page manager malloc err!\n");
			return EPDK_FAIL;
		}
		else
		{
			MEMSET(g_manager,0,sizeof(page_manager_t));
		}
	}
	else
	{
		__wrn("page manager init already!\n");
	}
}
__s32 ManagerDestroy()
{
}

__s32 ManagerRegPage(page_interface_t*page)
{
	g_manager->pages[page->info.id] = page;
}
page_interface_t* ManagerGetPage(__u8 page_id)
{
	return g_manager->pages[page_id];
}


__s32 ManagerPush(__u8 list_type,__u8 page_id)
{
	//page_node_t * node = NULL;
	
	page_list_t * list = g_manager->running;
	switch(list_type)
	{
		case
	}
	
	//_find_free_node(&node);
	
	page_node_t* node = (page_node_t*)MALLOC(sizeof(page_node_t));
	if(node == NULL)
	{
		return EPDK_FAIL;
	}
	else
	{
		MEMSET(node,0,sizeof(page_node_t));
	}
	node->data = g_manager->pages[page_id];//直接保存操作集
	node->next = running;//更换头结点
	g_manager->running = node;
}

__s32 ManagerPop()
{
	page_list_t * running = g_manager->running;
	if(running != NULL && running->next != NULL)
	{
		g_manager->running = running->next;//释放头结点
		FREE(running);	
	}
	else if(running != NULL && running->next == NULL)
	{
		g_manager->running = NULL;
		FREE(running);
	}
}

page_interface_t* ManagerGetFront()
{
	page_list_t * running = g_manager->running;
	if(running)
	{
		return running->data;
	}
	else
	{
		return NULL;
	}
}

///////////////////////////////////////////////////////////////////
__s32 ManagerBackgroundAdd(__u8 page_id)
{
	
}

__s32 ManagerBackgroundDel(__u8 page_id)
{
	
}


__s32 ManagerBackgroundToTop()
{
	
}



__s32 ManagerBackgroundDel(__u8 page_id)
{
	page_list_t * background = g_manager->background;
}



__s32 ManagerForeachBackgroundDo(manager_cb* function,void*para1,void*para2)
{
	page_list_t * background = g_manager->background;
	while(background)
	{
		if((*function)(para1,para2) == EPDK_OK)
		{
			return EPDK_OK;
		}
		background = background->next;
	}
	return EPDK_FAIL;
}

__s32 ManagerForeachRunningDo(manager_cb* function,void*para1,void*para2)
{
	page_list_t * running = g_manager->running;
	while(running)
	{
		if((*function)(para1,para2) == EPDK_OK)
		{
			return EPDK_OK;
		}
		running = running->next;
	}
	return EPDK_FAIL;
}
#endif








































































#if 0
static page_manager_t* g_manager = NULL;

//创建管理器
__s32 _ManagerCreate(void)
{
	if(g_manager == NULL)
	{
		g_manager = (page_manager_t*)MALLOC(sizeof(page_manager_t));
		if(g_manager == NULL)
		{
			__wrn("page manager malloc err!\n");
			return EPDK_FAIL;
		}
		else
		{
			MEMSET(g_manager,0,sizeof(page_manager_t));
		}
	}
	else
	{
		__wrn("page manager init already!\n");
	}
}
//销毁管理器
__s32 _ManagerDestroy(void)
{
	if(g_manager != NULL)
	{
		FREE(g_manager);
	}
	else
	{
		__wrn("do not free again!\n");
	}
}

//添加一个页面到管理器
__s32 _ManagerSetPage(page_interface_t*page)
{
	page_list_t* pages = g_manager->pages;
	page_node_t* node = (page_node_t*)MALLOC(sizeof(page_node_t));
	if(node == NULL)
	{
		return EPDK_FAIL;
	}
	else
	{
		MEMSET(node,0,sizeof(page_node_t));
	}
	
	node->data = page; //save data
	node->next = pages;//insert the node to head
	g_manager->pages = node;//change head to new node

	return EPDK_OK;
}
//获取一个页面
page_interface_t* _ManagerGetPage(char*name)
{	
	page_list_t * pages = g_manager->pages;
	while(pages)
	{
		if(STRCMP(pages->data->info->name,name) == 0)
		{
			return pages->data;
		}
		pages = pages->next;
	}
	__wrn("can not get the page\n");
	return NULL;
}

__s32 _ManagerPush(page_interface_t*page)
{
	page_list_t * running = g_manager->running;
	
	page_node_t* node = (page_node_t*)MALLOC(sizeof(page_node_t));
	if(node == NULL)
	{
		return EPDK_FAIL;
	}
	else
	{
		MEMSET(node,0,sizeof(page_node_t));
	}

	node->data = page;
	node->next = running;
	g_manager->running = node;
}
__s32 _ManagerPop()
{
	page_list_t * running = g_manager->running;
	if(running != NULL && running->next != NULL)
	{
		g_manager->running->next;
		FREE(running);	
	}
	else if(running != NULL && running->next == NULL)
	{
		g_manager->running = NULL;
		FREE(running);
	}
}
__s32 _ManagerDel(char*name)
{
	page_list_t * running = g_manager->running;
	if(running != NULL && running->next != NULL)
	{
		g_manager->running->next;
		FREE(running);	
	}
	else if(running != NULL && running->next == NULL)
	{
		g_manager->running = NULL;
		FREE(running);
	}
}
__s32 _ManagerForeachPagesDo(void* function,void*para1,void*para2)
{
	page_list_t * pages = g_manager->pages;

	while(pages)
	{
		if((*function)(pages->data,para1,para2) == EPDK_OK)
		{
			return EPDK_OK;
		}
		pages = pages->next;
	}
}

__s32 _ManagerForeachBackgroundDo(void* function,void*para1,void*para2)
{
	page_list_t * running = g_manager->running;

	while(running)
	{
		if((*function)(running->data,para1,para2) == EPDK_OK)
		{
			return EPDK_OK;
		}
		running = running->next;
	}
}


__s32 _ManagerForeachSuspendDo(void* function,void*para1,void*para2)
{
	page_list_t * suspend = g_manager->suspend;

	while(suspend)
	{
		if((*function)(suspend->data,para1,para2) == EPDK_OK)
		{
			return EPDK_OK;
		}
		suspend = suspend->next;
	}
}

__s32 _ManagerCheck()
{
	
}
#endif














#if 0




typedef struct test_node_s
{	
	u32 *interface;
	u8* aa;
	struct test_node_s *next;
}test_node,test_link;

test_link *app_link = NULL;
test_link *app_link1 = NULL;
void *test_p = NULL;
void test_push_item(u32 *interface)
{
	if(app_link==NULL)
	{
		app_link = (test_node*)MALLOC(sizeof(test_node));

		MEMSET(app_link,0,sizeof(test_node));
		__log("esMEMS_VA2PA(app_link) = %p\n",esMEMS_VA2PA(app_link));
		__log("app_link = %p app_link->next = %p \n",app_link,app_link->next);
		app_link->interface = interface;
		app_link->next = NULL;
	}
	else
	{
		test_link*p = app_link;
		test_node*node = (test_node*)MALLOC(sizeof(test_node));
		MEMSET(node,0,sizeof(test_node));
		node->interface = interface;
		node->next = p;
		app_link = node;
	}
}
void test_pop_item(void)
{
	test_link*p = app_link;
	app_link = p->next;
	FREE(p);
}




void printf_link(void)
{
	test_link*p = app_link;
	while(p)
	{
		eLIBs_printf("%-3d  ",*p->interface);
		p = p->next;
	}
}


void test_del_item(u32 *num)
{
	test_link*cur = app_link;
	test_link*prev = app_link;
	while(cur)
	{
		if(cur->interface == num)//找到这个元素
		{
			prev->next = cur->next;
			FREE(cur);
			return EPDK_OK;
		}
		prev = cur;
		cur=cur->next;
	}
	return EPDK_FAIL;
}


void test_move_item_to_top(u32 *num)
{
	test_link*cur = app_link;
	test_link*prev = app_link;
	while(cur)
	{
		if(cur->interface == num )
		{
			prev->next = cur->next;//后一个元素移动
			cur->next = app_link;  //移动当前元素到头部
			app_link = cur;        //移动头部指针
			return EPDK_OK;
		}
		prev = cur;
		cur=cur->next;
	}

}

__s32 test_is_item(u32 *num)
{
	test_link*p = app_link;
	while(p)
	{
		if(p->interface == num)
		{
			return EPDK_OK;
		}
		p=p->next;
	}
	return EPDK_FAIL;
}










#endif



















#if 0
static page_manager_t *g_page_manager = NULL;

__s32 Page_ManagerCreate(void)
{
	if(g_page_manager == NULL)
	{
		g_page_manager = (page_manager_t *)MALLOC(sizeof(page_manager_t));
		if( g_page_manager == NULL )
		{
			__err("g_page_manager malloc error \n");
			return EPDK_FAIL;
		}
		MEMSET( g_page_manager, 0, sizeof(page_manager_t));
		__wrn("page manager init ok!\n");
		return EPDK_OK;
	}
	else
	{
		__wrn("page manager init already!\n");
	}
}
__s32 Page_ManagerDestroy(void)
{
	page_list_t*pages = g_page_manager->pages;


	if(pages->next != NULL)//有子节点
	{
		page_node_t*cur;
		while(pages->next)
		{
			cur=pages;
			pages=pages->next;
			FREE(cur);
		}
		FREE(pages);
	}
	FREE(g_page_manager);

}
__s32 Page_ManagerSetPages(page_interface_t*page_plugin)
{
	page_node_t*pages = g_page_manager->pages;
	if(pages == NULL && page_plugin != NULL)
	{
		pages = (page_node_t *)MALLOC(sizeof(page_node_t));
		if(pages != NULL)
		{
			pages->interface = page_plugin;
			pages->next = NULL;
			return EPDK_OK;
		}
		else
		{
			__err("malloc err\n");
			return EPDK_FAIL
		}
	}
	else if(pages != NULL && page_plugin != NULL)
	{
		
		page_node_t *node = (page_node_t *)MALLOC(sizeof(page_node_t));

		if(node != NULL)
		{
			while(pages)
			{
				if(pages->next == NULL)
				{
					pages->next = node;
					node->interface = page_plugin;
					node->next = NULL;
					return EPDK_OK;
				}
				pages=pages->next;
			}
		}
	}
	return EPDK_FAIL;
}
page_interface_t*Page_ManagerGetPages(char*name)
{
	page_node_t*pages = g_page_manager->pages;
	//IS_PAGES(name);
	while(pages)
	{
		if(STRCMP(pages->interface->info->name,name) == 0)
		{
			return pages->interface;
		}
		pages = pages->next;
	}
	return EPDK_FAIL;
}

__s32 Page_ManagerPush(page_interface_t*page)
{
	page_node_t* running = g_page_manager->running;
	page_node_t *node = (page_node_t *)MALLOC(sizeof(page_node_t));
	
	node->interface = page;
	node->next = running;
	running = node;
}
__s32 Page_ManagerPop(void)
{
	page_node_t** running = g_page_manager->running;
	
	if(running->next!=NULL)
	{
		*running = running->next;
		
	}
	else
	{
		if(running->interface != NULL)
		{
			running->interface = NULL;	
			FREE(running)
			running = NULL;
		}
		else
		{
			__wrn("no item to pop\n");
		}
	}
}

page_interface_t* Page_ManagerGetFront(void)
{

}
__s32 Page_ManagerSetFront(page_interface_t*page)
{

}
__s32 Page_Manager_foreach()
{
	
}








#endif

