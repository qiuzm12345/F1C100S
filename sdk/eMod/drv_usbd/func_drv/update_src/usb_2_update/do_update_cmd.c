/*
**************************************************************************************************
*                                                                                                *
* MMMMMMMM  MMMMMMM    MMMMMMM  MMMMMMMM    MMMMMMMM       MM      MM    MMMMMMMMMMMMM           *
*    MMM      MMM        MMM      MMM          MM      MM        . MM        MMM        MM       *
*    MMM      MMM        MMM      MMM          MM      MM          MM        MMM        MM.      *
*    MMM      MMM        MMM      MMM          MM    . MM          MM        MMM        MMMM     *
*    MMM      MMM        MMM      MMM          MM      MMMM                  MMM        MM       *
*    MMMMMMMMMMMM        MMM      MMM          MM          MMMM              MMMMMMMMMMM         *
*    MMM      MMM        MMM      MMM          MM              MMMM          MMM          .      *
*    MMM      MMM        MMM      MMM          MM                . MM        MMM          MM     *
*    MMM      MMM        MMM      MMM          .     MM            MMMM      MMM          MMMM   *
*    MMM      MMM        MM        MM                MM            MM.       MMM          MM     *
*    MMM      MMM  .     MM        MM.               MMMM          MM        MMM          MM     *
* MMMMMMMM  MMMMMMM  MM.                MMMMM         MM      MMMM        MMMMMMMMMMMMM.         *
*                                                                                                *
**************************************************************************************************
*/

/*
**************************************************************************************************
*									               USB Device Driver
*						               the USB Device Driver on suni
*
*						           (c) Copyright 2006-2007,  holi China
*									               All Rights Reserved
*
* File        :  do_update_cmd.c
* Version     :  V1.0
* By          :  javen
* Data        :  2008-08-25
* description :  operation of usb device controller on suni.
* histoy      :  
*     2008.12.18   解决了dam中断处理函数残留的bug
*     2008.12.18   加入了usbd buffer管理，目的是解决了req_list频繁malloc的问题
***************************************************************************************************
*/

#include    "do_update_cmd.h"

//------数据定义---------------------------


//------全局变量---------------------------
list_usbd_llp_t  usbd_llp_list; //存放所有的updata_req


/*
static void _print_usbd_req(struct usbd_req  * req)
{
	DMSG_INFO("\n");
	DMSG_INFO("==============usbd_req info=================\n");
	DMSG_INFO("transfer_length 	= %x\n",req->transfer_length);
	DMSG_INFO("actual_length    = %x\n",req->actual_length);
	DMSG_INFO("status 			= %x\n",req->status);
	DMSG_INFO("direction 		= %x\n",req->direction);
	DMSG_INFO("============================================\n");
	DMSG_INFO("\n");
}
*/

//------函数定义---------------------------
/*
*******************************************************************************
*                     llp_req_queue
*
* Description:
*    将llp_req压入队列等待处理。
*
* Parameters:
*    llp_req  :  input. updata request
* 
* Return value:
*    0  :  成功
*   !0  :  失败
* note:
*    无
*
*******************************************************************************
*/
s32  llp_req_queue (usbd_req_t  *llp_req)
{
    struct list_head * list = _list_head_malloc_init();
	
	if(llp_req == NULL){
		DMSG_PANIC("ERR: llp_req_queue: input=NULL\n");
		return -1;
	}
	
    if(list == NULL){
		//update_done(NULL, llp_req, USBD_UPDATE_STATE_ELSE);
		
		DMSG_PANIC("ERR: llp_req_queue: list malloc failed\n");
		return -1;
	}

	//_print_usbd_req(llp_req);
	
	//--<1>--update_req预处理
	llp_req->status = USBD_DOMAIN_STATE_UNSETTLED;
	llp_req->actual_length = 0;
	llp_req->wrapper = (void *)list;

	list->data = llp_req;
	
	//--<2>--根据update_req的方向分别压入不同的队列
	if(llp_req->direction == LL_TO_USBD){ //updata->usbd
	    list_head_add_tail(list, &(usbd_llp_list.list_llp_to_usb));
	}else if(llp_req->direction == USBD_TO_LL){ //usbd->updata
	    list_head_add_tail(list, &(usbd_llp_list.list_usb_to_llp));
	}else{  //error
	    DMSG_PANIC("ERR: llp_req_queue: llp_req direction is invalid\n");
		return -1;
	}

    return 0;
}

/*
*******************************************************************************
*                     _llp_req_dequeue
*
* Description:
*    将llp_req从队列中踢出，并且callback。
*
* Parameters:
*    list   	:  input. list_llp_to_usb or list_usb_to_llp
*    llp_req :  input. 需要dequeue的req
* 
* Return value:
*    0  :  成功
*   !0  :  失败
* note:
*    无
*
*******************************************************************************
*/
s32  _llp_req_dequeue (struct list_head  *list, usbd_req_t  *llp_req)
{
    struct list_head * list_now = list->next;
	struct list_head * list_next = NULL;
	u32  is_find = 0;

    //遇到链表头就退出
	while(list_now != list){
        list_next = list_now->next;
		
		//--<1>--找到req就将其从链表中删除
		if(list_now->data == llp_req){
	    	list_head_del(list_now);
			_list_head_free(list_now);
			list_now = NULL;
			
			is_find = 1;
			break;
		}

		list_now = list_next;			
	}
	
	//--<2>--找到req，就callback
	if(is_find){
		llp_req->wrapper = NULL;
		llp_req->actual_length = 0;
		llp_req->status = USBD_DOMAIN_STATE_ELSE;
		llp_req->complete(llp_req, NULL);	
	}

	return 0;
}

/*
*******************************************************************************
*                     llp_req_dequeue
*
* Description:
*    将llp_req从队列中踢出，并且callback。
*
* Parameters:
*    llp_req :  input. 需要dequeue的req
* 
* Return value:
*    0  :  成功
*   !0  :  失败
* note:
*    无
*
*******************************************************************************
*/
s32  llp_req_dequeue (usbd_req_t  *llp_req)
{
	struct list_head  *list = NULL;

	if(llp_req->direction == LL_TO_USBD){ //updata->usbd
        list = &(usbd_llp_list.list_llp_to_usb);
	}else if(llp_req->direction == USBD_TO_LL){ //usbd->updata
        list = &(usbd_llp_list.list_usb_to_llp);
	}else{  //error
	    DMSG_PANIC("ERR: llp_req_dequeue: llp_req direction is invalid\n");
		return -1;
	}

	_llp_req_dequeue(list, llp_req);

	return 0;
}

/*
*******************************************************************************
*                     llp_done
*
* Description:
*    llp_req的回调函数。把llp_req从队列中踢出，并且callback
*
* Parameters:
*    buff    		:    input.  存放读的内容
*    offset  		:    input.  偏移量，保留参数
*    count    	    :    input.  读的数据
*    arg			:    input.  保留参数
* 
* Return value:
*    返回读出的数据大小
* note:
*    数据方向 :  updata->usbd
*
*******************************************************************************
*/
s32  llp_done(struct list_head *list, usbd_req_t  *llp_req, u32 status)
{
    struct list_head * wrapper = (struct list_head *)llp_req->wrapper;

	//--<1>--链表存在，并且链表的第一个结点存放的就是llp_req，就删除结点
    if(list != NULL){		
    	if(wrapper != list->next){
			DMSG_PANIC("ERR: llp_done: llp_req is not belong to list\n");
			return -1;
		}else{
	    	list_head_del(wrapper);
			_list_head_free(wrapper);
			llp_req->wrapper = NULL;
		}
	}

	
    //--<2>--callback
	llp_req->status = status;

//	_print_usbd_req(llp_req);
	
	llp_req->complete(llp_req, NULL);

	return 0;
}

/*
*******************************************************************************
*                     llp_read
*
* Description:
*    从list_llp_to_usb队列中把最近的updata_req中的数据拷贝到buff中。
*
* Parameters:
*    buff    		:    input.  存放读的内容
*    offset  		:    input.  偏移量，保留参数
*    count    	    :    input.  读的数据
*    arg			:    input.  保留参数
* 
* Return value:
*    返回读出的数据大小
* note:
*    数据方向 :  updata->usbd
*
*******************************************************************************
*/
u32  llp_read (u8 *buff, u32 offset, u32 count, u32 *arg)
{
    u32  		data_len			= 0;
	struct list_head  *list 		= NULL;
	usbd_req_t  *llp_req 			= NULL;
	u32  		data_len_from_pc 	= *arg;
	u32         cnt					= 0;

    //--<1>--队列不能为空
#if 1
    while(1){
		if(list_head_empty(&(usbd_llp_list.list_llp_to_usb)) == 0){
			//DMSG_INFO("llp_read: wait for update_req cnt = %d\n", cnt);
			cnt = 0;
			break;			
    	}
		
//		DMSG_INFO("llp_read: cnt = %d\n", cnt);
		
		if(cnt > USBD_WAIT_FOR_UPDATE_TIME){
			DMSG_PANIC("ERR: llp_read: list_llp_to_usb is empty\n");
			return 0;
		}		
		
		esKRNL_TimeDly(1);

		cnt++;
	}
#else
	if(list_head_empty(&(usbd_llp_list.list_llp_to_usb))){
		DMSG_PANIC("ERR: llp_read: list_llp_to_usb is empty\n");
		return 0;			
    }
#endif

    //--<2>--取得传输长度
    list = usbd_llp_list.list_llp_to_usb.next;
	llp_req = (usbd_req_t *)list->data;

	data_len = USB_MIN(count, llp_req->transfer_length - offset);
	llp_req->actual_length += data_len;

    //--<3>--获得数据, updata->usbd
	USB_OS_MEMCPY(buff , (llp_req->buf + offset), data_len);

	//--<4>--所有数据都获得了，就done
	if(llp_req->actual_length == data_len_from_pc){
	    llp_done(&(usbd_llp_list.list_llp_to_usb), 
		            llp_req, 
		            USBD_DOMAIN_STATE_OK);
	}
	
	return data_len;
}

/*
*******************************************************************************
*                     llp_write
*
* Description:
*    从list_usb_to_llp队列中把buff中的数据拷贝到最近的updata_req中。
*
* Parameters:
*    buff    		:    input.  存放要写入的内容
*    offset  		:    input.  偏移量，保留参数
*    count    	    :    input.  读的数据
*    arg			:    input.  保留参数
* 
* Return value:
*    返回读出的数据大小
* note:
*    数据方向 :  usbd->llp
*
*******************************************************************************
*/
u32  llp_write (u8 *buff, u32 offset, u32 count, u32 *arg)
{
    u32  				data_len 			= 0;
	struct list_head  	*list 				= NULL;
	usbd_req_t  		*llp_req 			= NULL;
	u32  				data_len_from_pc 	= *arg;
	u32 				cnt					= 0;

    //--<1>--队列不能为空
#if 1
    while(1){
		if(list_head_empty(&(usbd_llp_list.list_usb_to_llp)) == 0){
			//DMSG_INFO("llp_write: wait for update_req cnt = %d\n", cnt);
			cnt = 0;
			break;			
    	}
		
//		DMSG_INFO("llp_write: cnt = %d\n", cnt);
		
		if(cnt > USBD_WAIT_FOR_UPDATE_TIME){
			DMSG_PANIC("ERR: llp_read: list_usb_to_llp is empty\n");
			return 0;
		}	

		esKRNL_TimeDly(1);  //10s

		cnt++;
	}
#else
	if(list_head_empty(&(usbd_llp_list.list_usb_to_llp))){
		DMSG_PANIC("ERR: llp_read: list_usb_to_llp is empty\n");
		return 0;			
    }
#endif
    //--<2>--取得update的要求传输长度，update和pc的数据长度必须相等
    list = usbd_llp_list.list_usb_to_llp.next;
	llp_req = (usbd_req_t *)list->data;

	data_len = USB_MIN(count, llp_req->transfer_length - offset);
	llp_req->actual_length += data_len;

    //--<3>--获得数据, usbd->update
	USB_OS_MEMCPY((llp_req->buf + offset), buff, data_len);

	//--<4>--所有数据都获得了，就done
	if(llp_req->actual_length == data_len_from_pc){
	    llp_done(&(usbd_llp_list.list_usb_to_llp), 
		            llp_req, 
		            USBD_DOMAIN_STATE_OK);
	}

	return data_len;
}

s32 llp_init(void)
{
	USB_OS_MEMSET(&usbd_llp_list , 0 ,sizeof(struct list_usbd_llp));

	INIT_LIST_HEAD(&(usbd_llp_list.list_llp_to_usb));
	INIT_LIST_HEAD(&(usbd_llp_list.list_usb_to_llp));
	
	return 0;
}

s32 llp_exit(void)
{
    return 0;
}
