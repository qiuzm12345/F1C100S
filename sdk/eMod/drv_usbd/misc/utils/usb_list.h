/*
*******************************************************************************
*                                            Aone project ---- usb peripheral module
*
* File Name :
*
* Author : GLHuang(HoLiGun)
*
* Version : 1.0
*
* Date : 2008.03.xx
*
* Description :
*
* History :
********************************************************************************************************************
*/


#ifndef	   _USB_LIST_H_
#define	   _USB_LIST_H_

#include  "usbd_buffer_manager.h"
#include  "udc_platform_os.h"

struct list_head{
	struct list_head * next;
	struct list_head * prev;
	void * data;
};

#define __LIST_HEAD_INIT(name) { &(name), &(name) ,NULL}

//创建并初始化
#define LIST_HEAD(name) \
	struct list_head name = __LIST_HEAD_INIT(name)

//只初始化
#define INIT_LIST_HEAD(ptr) do { \
	(ptr)->next = (ptr); (ptr)->prev = (ptr); \
	(ptr)->data = NULL;\
} while (0)

/*---------------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------------*/
USB_INLINE void list_add(struct list_head *node, struct list_head *head);
USB_INLINE void list_add_tail(struct list_head *node, struct list_head *head);
USB_INLINE void list_del(struct list_head *entry);
USB_INLINE void list_del_init(struct list_head *entry);
USB_INLINE int list_empty(const struct list_head *head);
USB_INLINE struct list_head * _list_head_malloc_init(void);
USB_INLINE void _list_head_free(struct list_head * list);


//=========================================================

//用这个的前提：prev,next必须是存在的，否则崩溃。
USB_INLINE void __list_add(struct list_head *node,
				  struct list_head *prev,
				  struct list_head *next)
{
	next->prev = node;
	node->next = next;
	node->prev = prev;
	prev->next = node;
}

//将node添加到head的后面
USB_INLINE void list_add(struct list_head *node, struct list_head *head)
{
	__list_add(node, head, head->next);
}

//将node添加到head的最后面，既其前面
USB_INLINE void list_add_tail(struct list_head *node, struct list_head *head)
{
	__list_add(node, head->prev, head);
}

//=========================================================

//内部函数，删除prev,next之间的
USB_INLINE void __list_del(struct list_head * prev, struct list_head * next)
{
	next->prev = prev;
	prev->next = next;
}

//从list中删除entry
USB_INLINE void list_del(struct list_head *entry)
{
	__list_del(entry->prev, entry->next);

	entry->next = entry;
	entry->prev = entry;
}

//比list_del多清除了指向data的
USB_INLINE void list_del_init(struct list_head *entry)
{
	__list_del(entry->prev, entry->next);
	INIT_LIST_HEAD(entry);
}

//=========================================================

//判断是否为空
USB_INLINE int list_empty(const struct list_head *head)
{
	return head->next == head;
}

/*
*******************************************************************************
*                     _list_head_malloc_init
*
* Description:
*    为list_head 结构分配内存，并且初始化一个节点。
*
* Parameters:
*    void
*
* Return value:
*    返回初始化的list的地址。
*
* note:
*    无
*******************************************************************************
*/
USB_INLINE  struct list_head * _list_head_malloc_init(void)
{
	struct list_head * list = NULL;

	//--<1>--malloc from usbd_buffer_manager
	list = (struct list_head *)usbd_list_buffer_malloc();
	if(list == NULL){
		//--<2>--malloc from system
		list = (struct list_head *)USB_OS_MALLOC(sizeof(struct list_head));
		if(list == NULL){
			DMSG_PANIC("PANIC : _list_head_malloc_init() : no mem\n");
			return NULL;
		}
	}

	INIT_LIST_HEAD(list);

	return list;
}

/*
*******************************************************************************
*                     _list_head_free
*
* Description:
*    删除节点。释放为list_head 结构分配的内存
*
* Parameters:
*    list :  节点的地址
*
* Return value:
*    无
*
* note:
*    无
*******************************************************************************
*/
USB_INLINE void _list_head_free(struct list_head * list)
{
	if(list == NULL){
		DMSG_PANIC("PANIC : _list_head_free() : try to free NULL\n");
		return ;
	}

	//--<1>--delete from usbd_buffer_manager
	if(usbd_list_buffer_free(list) != 0){
		//--<2>--delete from system
		USB_OS_FREE(list);
	}

	list = NULL;
}

/*
********************************************************************
* 存在list_head的时候的链表处理, list_head中不放实体，只作开始标志 *
********************************************************************
*/
//存在list_head的时候，判断list是否为空
USB_INLINE int list_head_empty(const struct list_head *head)
{
	return list_empty(head);
}

//存在list_head的时候，向链表尾部添加结点
USB_INLINE u32 list_head_add_tail(struct list_head *node, struct list_head *list)
{
	list_add_tail(node, list);

	return 0;
}

//存在list_head的时候，从链表中删除结点
USB_INLINE u32 list_head_del(struct list_head *list)
{
	list_del_init(list);

	return 0;
}

//存在list_head的时候，从链表中取出第一个结点
USB_INLINE struct list_head *list_head_get_first_node(struct list_head *list)
{
	return list->next;
}


#endif    //_USB_LIST_H_

