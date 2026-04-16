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
* File        :  do_update_cmd.h
* Version     :  V1.0
* By          :  javen
* Data        :  2008-08-25
* description :  operation of usb device controller on suni.
* histoy      :  
*     2008.12.18   解决了dam中断处理函数残留的bug
*     2008.12.18   加入了usbd buffer管理，目的是解决了req_list频繁malloc的问题
***************************************************************************************************
*/

#ifndef    _DO_UPDATE_CMD_H_
#define    _DO_UPDATE_CMD_H_

#include "usb_base_types.h"
#include "udc_platform_os.h"
#include "usb_list.h"

#include "llp_ll_proto.h"

//-------update_cmd-------------------------------------
//为了配合update，挑选两条scsi命令集中没有用到的命令
#define    SC_UPDATE		            0xf1

#define    USBD_UPDATE_MAGIC        0x9808494c

#define    USBD_UPDATE_WRITE        0x11   //host->usbd
#define    USBD_UPDATE_READ         0x22   //uesbd->host

//16个字节
typedef __packed struct update_command{
    u8   main_cmd;      //主操作码
	u8   sub_cmd;       //子操作码
	u8   version;       //版本信息
	u8   reserved_1;     //保留
	u32  magic;         //USBD_UPDATE_MAGIC
	u32  data_len;      //数据长度
	u8   reserved[4];   //保留
}update_command_t;


//domain_req管理
typedef struct list_usbd_llp{
	 struct list_head  list_llp_to_usb;
	 struct list_head  list_usb_to_llp;
}list_usbd_llp_t;

//---------------------------------------------
#define    USBD_WAIT_FOR_UPDATE_TIME    20


//--------------------------------------------
s32  llp_req_queue (struct usbd_req  * req);
s32  llp_req_dequeue (struct usbd_req  * req);
s32  llp_done(struct list_head *list, struct usbd_req  *llp_req, u32 status);
u32  llp_read (u8 *buff, u32 offset, u32 count, u32 *arg);
u32  llp_write (u8 *buff, u32 offset, u32 count, u32 *arg);
s32 llp_init(void);
s32 llp_exit(void);

#endif    //_DO_UPDATE_CMD_H_
