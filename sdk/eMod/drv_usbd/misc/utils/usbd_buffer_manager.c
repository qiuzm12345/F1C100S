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
*******************************************************************************
*                                            Aone project ---- usb peripheral module
*
* File Name : 	usbd_buffer_manager.c
*
* Author : 		javen
*
* Version : 	1.0
*
* Date :    	2008.12.17
*
* Description : usbd buffer manager
*
* History :
*
*
********************************************************************************************************************
*/

#include  "usb_base_types.h"
#include  "usb_config.h"
#include  "udc_platform_os.h"
#include  "usb_list.h"

#include  "usb_ch9.h"
#include  "usb_slave_interface.h"

#include  "usbd_buffer_manager.h"

#ifdef    USBD_BUFFERR_MANAGER

usbd_list_buffer_t  *usbd_list_buffer_addr 	= NULL;
usbd_req_buffer_t  	*usbd_req_buffer_addr 	= NULL;

/*
*********************************************************************
*                     usbd_list_buffer_init
*
* Description:
*    initialize usbd_buffer_manager_t and malloc mem for list_head
* Parameters:
*    void
* Return value:
*    0:   seccuss
*    !0:  fail
* note:
*    void
*********************************************************************
*/
s32  usbd_list_buffer_init(void)
{
	usbd_list_buffer_t  *list_buffer = usbd_list_buffer_addr;
	int i = 0;

	//--<1>--initialize usbd buffer manager
	list_buffer = (usbd_list_buffer_t *)USB_OS_MALLOC(sizeof(usbd_list_buffer_t));
	if(list_buffer == NULL){
		DMSG_PANIC("ERR: usbd_list_buffer_init malloc failed\n");
		return -1;
	}

	USB_OS_MEMSET(list_buffer, 0, sizeof(usbd_list_buffer_t));

	list_buffer->list_buff_nr = USBD_LIST_BUFFER_NUM;

	//--<2>--initialize every usbd buffer
	for(i = 0; i < USBD_LIST_BUFFER_NUM; i++){
		list_buffer->list_array[i].buff = (void *)USB_OS_MALLOC(sizeof(struct list_head));
		if(list_buffer->list_array[i].buff == NULL){
			goto ERR;
		}

		USB_OS_MEMSET(list_buffer->list_array[i].buff, 0, sizeof(struct list_head));

		list_buffer->list_array[i].is_used = 0;
		list_buffer->list_array[i].usbd_buff_size = sizeof(struct list_head);
	}

	usbd_list_buffer_addr = list_buffer;

	return 0;

ERR:
	for(i = 0; i < USBD_LIST_BUFFER_NUM; i++){
		if(list_buffer->list_array[i].buff != NULL){
			USB_OS_FREE(list_buffer->list_array[i].buff);
			list_buffer->list_array[i].buff = NULL;
		}
	}

	USB_OS_FREE(list_buffer);
	usbd_list_buffer_addr = NULL;

	return -1;
}

/*
*********************************************************************
*                     usbd_buffer_manager_malloc
*
* Description:
*    malloc free usbd buffer for req
* Parameters:
*    void
* Return value:
*    0:   seccuss
*    !0:  fail
* note:
*    void
*********************************************************************
*/
void  * usbd_list_buffer_malloc(void)
{
	usbd_list_buffer_t  *list_buffer = usbd_list_buffer_addr;
	int i = 0;

	for(i = 0; i < USBD_LIST_BUFFER_NUM; i++){
		//--<1>--find disuse buffer
		if((list_buffer->list_array[i].is_used == 0)
			&& (list_buffer->list_array[i].buff != NULL)){
			list_buffer->list_array[i].is_used = 1;

			return (s32 *)list_buffer->list_array[i].buff;
		}
	}

	return NULL;
}

/*
*********************************************************************
*                     usbd_list_buffer_free
*
* Description:
*    free usbd list buffer. It is not realy free, but only mark
* the usbd bufferr disuse
* Parameters:
*    buff_addr :  input. the buffer address you want to free
* Return value:
*    0:   seccuss
*    !0:  fail
* note:
*    void
*********************************************************************
*/
 s32  usbd_list_buffer_free(void * list_buff_addr)
{
	usbd_list_buffer_t  *list_buffer = usbd_list_buffer_addr;
	struct list_head    *list_member = (struct list_head *)list_buff_addr;
	int i = 0;

	for(i = 0; i < USBD_LIST_BUFFER_NUM; i++){
		//--<1>-- find buffer
		if(list_buffer->list_array[i].buff == list_buff_addr){
			if(list_buffer->list_array[i].is_used == 1){
				//--<2>-- change buffer state to disuse
				list_buffer->list_array[i].is_used = 0;
				INIT_LIST_HEAD(list_member);
				USB_OS_MEMSET(list_buffer->list_array[i].buff, 0, sizeof(struct list_head));

				return 0;
			}else{
				DMSG_PANIC("ERR: the list buffer had already free\n");
				return -1;
			}
		}
	}

	return -1;
}

/*
*********************************************************************
*                     usbd_list_buffer_exit
*
* Description:
*    realy free usbd buffer
* Parameters:
*    void
* Return value:
*    0:   seccuss
*    !0:  fail
* note:
*    void
*********************************************************************
*/
s32  usbd_list_buffer_exit(void)
{
	usbd_list_buffer_t  *list_buffer = usbd_list_buffer_addr;
	int i = 0;

	for(i = 0; i < USBD_LIST_BUFFER_NUM; i++){
		USB_OS_FREE(list_buffer->list_array[i].buff);
		list_buffer->list_array[i].buff = NULL;
	}

	USB_OS_FREE(list_buffer);
	usbd_list_buffer_addr = NULL;

	return 0;
}

/*
*********************************************************************
*                     usbd_req_buffer_init
*
* Description:
*    initialize usbd_buffer_manager_t and malloc mem for list_head
* Parameters:
*    void
* Return value:
*    0:   seccuss
*    !0:  fail
* note:
*    void
*********************************************************************
*/
s32  usbd_req_buffer_init(void)
{
	usbd_req_buffer_t	*req_buffer 	= usbd_req_buffer_addr;
	int 				i 			= 0;

	//--<1>--初始化usbd_req_buffer_array
	req_buffer = (usbd_req_buffer_t *)USB_OS_MALLOC(sizeof(usbd_req_buffer_t));
	if(req_buffer == NULL){
		DMSG_PANIC("ERR: usbd_req_buffer_init malloc failed\n");
		return -1;
	}

	USB_OS_MEMSET(req_buffer, 0, sizeof(usbd_req_buffer_t));

	req_buffer->req_buff_nr = USBD_REQ_BUFFER_NUM;

	//--<2>--为每一个usbd_req_buffer分配一个地址
	for(i = 0; i < req_buffer->req_buff_nr; i++){
		//--<2-1>--为usbd_req_buffer申请内存
		req_buffer->req_array[i].buff = (void *)USB_OS_MALLOC(sizeof (struct usb_request));
		if(req_buffer->req_array[i].buff == NULL){
			DMSG_PANIC("ERR: usbd_req_buffer_init malloc failed\n");
			goto REQ_ERR;
		}

		//--<2-1>--为usbd_req_buffer进行预处理
		USB_OS_MEMSET(req_buffer->req_array[i].buff, 0, sizeof (struct usb_request));
		req_buffer->req_array[i].is_used		= 0;
		req_buffer->req_array[i].usbd_buff_size	= sizeof (struct usb_request);
	}

	usbd_req_buffer_addr = req_buffer;

	return 0;

REQ_ERR:
	for(i = 0; i < req_buffer->req_buff_nr; i++){
		if(req_buffer->req_array[i].buff != NULL){
			USB_OS_FREE(req_buffer->req_array[i].buff);
			req_buffer->req_array[i].buff = NULL;
		}
	}

	USB_OS_FREE(req_buffer);
	req_buffer 				= NULL;
	usbd_req_buffer_addr 	= NULL;

	return -1;
}

/*
*********************************************************************
*                     usbd_req_buffer_malloc
*
* Description:
*    malloc free usbd buffer for req
* Parameters:
*    void
* Return value:
*    0:   seccuss
*    !0:  fail
* note:
*    void
*********************************************************************
*/
void  *_usbd_req_buffer_malloc(void)
{
	usbd_req_buffer_t  *req_buffer = usbd_req_buffer_addr;
	int i = 0;

	for(i = 0; i < req_buffer->req_buff_nr; i++){
		//--<1>--find disuse buffer
		if((req_buffer->req_array[i].is_used == 0)
			&& (req_buffer->req_array[i].buff != NULL)){
			req_buffer->req_array[i].is_used = 1;

			return (s32 *)req_buffer->req_array[i].buff;
		}
	}

	return NULL;
}

/*
*********************************************************************
*                     usbd_req_buffer_free
*
* Description:
*    free usbd buffer. It is not realy free, but only mark
* the usbd bufferr disuse
* Parameters:
*    buff_addr :  input. the buffer address you want to free
* Return value:
*    0:   seccuss
*    !0:  fail
* note:
*    void
*********************************************************************
*/
s32  _usbd_req_buffer_free(void * req_buff_addr)
{
	usbd_req_buffer_t  	*req_buffer	= usbd_req_buffer_addr;
	int i = 0;

	for(i = 0; i < req_buffer->req_buff_nr; i++){
		//--<1>-- find buffer
		if(req_buffer->req_array[i].buff == req_buff_addr){
			if(req_buffer->req_array[i].is_used == 1){
				//--<2>-- change buffer state to disuse
				req_buffer->req_array[i].is_used = 0;
				USB_OS_MEMSET(req_buffer->req_array[i].buff, 0, sizeof(struct list_head));

				return 0;
			}else{
				DMSG_PANIC("ERR: the req buffer had already free\n");
				return -1;
			}
		}
	}

	return -1;
}

s32  usbd_req_buffer_exit(void)
{
	usbd_req_buffer_t  *req_buffer = usbd_req_buffer_addr;
	int i = 0;

	for(i = 0; i < req_buffer->req_buff_nr; i++){
		USB_OS_FREE(req_buffer->req_array[i].buff);
		req_buffer->req_array[i].buff = NULL;
	}

	USB_OS_FREE(req_buffer);
	req_buffer				= NULL;
	usbd_req_buffer_addr 	= NULL;

	return 0;
}

/*
*********************************************************************
*                     usbd_buffer_manager_init
*
* Description:
*    init usbd buffer
* Parameters:
*    void
* Return value:
*    0:   seccuss
*    !0:  fail
* note:
*    void
*********************************************************************
*/
s32  usbd_buffer_manager_init(void)
{
	s32  ret = 0;

	ret = usbd_list_buffer_init();
	if(ret != 0){
		DMSG_PANIC("ERR: usbd_buffer_manager_init, usbd_list_buffer_init failed\n");
		return -1;
	}

	ret = usbd_req_buffer_init();
	if(ret != 0){
		DMSG_PANIC("ERR: usbd_buffer_manager_init, usbd_req_buffer_init failed\n");
		return -1;
	}

	return 0;
}

/*
*********************************************************************
*                     usbd_buffer_manager_exit
*
* Description:
*    realy free usbd buffer
* Parameters:
*    void
* Return value:
*    0:   seccuss
*    !0:  fail
* note:
*    void
*********************************************************************
*/
s32  usbd_buffer_manager_exit(void)
{
	s32  ret = 0;

	ret = usbd_list_buffer_exit();
	if(ret != 0){
		DMSG_PANIC("ERR: usbd_buffer_manager_init, usbd_list_buffer_exit failed\n");
		return -1;
	}

	ret = usbd_req_buffer_exit();
	if(ret != 0){
		DMSG_PANIC("ERR: usbd_buffer_manager_init, usbd_req_buffer_exit failed\n");
		return -1;
	}

	return  0;
}

#else    //USBD_BUFFERR_MANAGER

s32  usbd_list_buffer_init(void)
{
	return 0;
}

void  * usbd_list_buffer_malloc(void)
{
	return  NULL;
}

s32  usbd_list_buffer_free(void * list_buff_addr)
{
	return  -1;
}

s32  usbd_list_buffer_exit(void)
{
	return  0;
}

s32  usbd_req_buffer_init(void)
{
	return 0;
}

void  *_usbd_req_buffer_malloc(void)
{
	return  NULL;
}

s32  _usbd_req_buffer_free(void * req_buff_addr)
{
	return  -1;
}

s32  usbd_req_buffer_exit(void)
{
	return  0;
}

s32  usbd_buffer_manager_init(void)
{
	return 0;
}

s32  usbd_buffer_manager_exit(void)
{
	return  0;
}

#endif   //USBD_BUFFERR_MANAGER

struct usb_request  *usbd_req_buffer_malloc(void)
{
	struct usb_request * req = NULL;

	//--<1>--malloc from usbd_buffer_manager
	req = (struct usb_request *)_usbd_req_buffer_malloc();
	if(req == NULL){
		//--<2>--malloc from system
		req = (struct usb_request *)USB_OS_MALLOC(sizeof(struct usb_request));
		if(req == NULL){
			DMSG_PANIC("err: usbd_req_buffer_malloc no mem\n");
			return NULL;
		}
	}

	DMSG_INFO("malloc: req(0x%x)\n", req);
	return req;
}

s32  usbd_req_buffer_free(void * req_buff_addr)
{
	if(req_buff_addr == NULL){
		DMSG_PANIC("err: usbd_req_buffer_free try to free NULL\n");
		return 0;
	}
	DMSG_INFO("free: req(0x%x)\n", req_buff_addr);

	//--<1>--delete from usbd_buffer_manager
	if(_usbd_req_buffer_free(req_buff_addr) != 0){
		//--<2>--delete from system
		USB_OS_FREE(req_buff_addr);
	}

	req_buff_addr = NULL;

	return 0;
}
