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
* File Name : 	usbd_buffer_manager.h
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
#ifndef    _USBD_BUFFER_MANAGER_H_
#define    _USBD_BUFFER_MANAGER_H_

#define    USBD_REQ_BUFFER_NUM     32
#define    USBD_LIST_BUFFER_NUM    32

typedef  struct usbd_buffer{
	void * buff;			//
	u32  usbd_buff_size;	//buffer大小
	u32  is_used;			//是否占用
}usbd_buffer_t;

typedef  struct usbd_list_buffer{
	u32  list_buff_nr;							 //buffer的个数
	usbd_buffer_t list_array[USBD_LIST_BUFFER_NUM];   //buffer数组
}usbd_list_buffer_t;

typedef  struct usbd_req_buffer{
	u32  req_buff_nr;							 //buffer的个数
	usbd_buffer_t req_array[USBD_REQ_BUFFER_NUM];   //buffer数组
}usbd_req_buffer_t;


//----------------------------------------
s32  usbd_list_buffer_init(void);
void  * usbd_list_buffer_malloc(void);
s32  usbd_list_buffer_free(void * list_buff_addr);
s32  usbd_list_buffer_exit(void);

s32  usbd_req_buffer_init(void);
s32  usbd_req_buffer_exit(void);

struct usb_request  *usbd_req_buffer_malloc(void);
s32  usbd_req_buffer_free(void * req_buff_addr);

s32  usbd_buffer_manager_init(void);
s32  usbd_buffer_manager_exit(void);



#endif     //_USBD_BUFFER_MANAGER_H_
