/*
********************************************************************************************************************
*                                              usbd udisk
*
*                              (c) Copyright 2007-2009, javen.China
*										All	Rights Reserved
*
* File Name 	: usbd_dev.h
*
* Author 		: javen
*
* Version 		: 1.0
*
* Date 			: 2009.06.02
*
* Description 	:
*
* History 		:
*
********************************************************************************************************************
*/
#ifndef    __USBD_DEV_H__
#define    __USBD_DEV_H__

#include  "epdk.h"
#include  "usb_base_types.h"

#define    USBD_UDISK_DEVICE_NAME    "USBD_UDISK"
#define    USBD_UDISK_MAX_OPEN_CNT    8

//------------------------------------------------------------
// 数据结构
//------------------------------------------------------------
//udisk设备
typedef __packed struct tag_udisk_sub_dev{
	u32  used;   //是否被使用
}udisk_sub_dev_t;

/* udisk设备总的数据结构 */
typedef __packed struct tag_udisk_dev{
	udisk_sub_dev_t  udisk_sub_dev[USBD_UDISK_MAX_OPEN_CNT];
	u32  cnt;            //打开的个数

	__hdle reghandle;    //注册的设备句柄
}udisk_dev_t;


__s32 usbd_udisk_init(void);
__s32 usbd_udisk_exit(void);


#endif    //__USBD_DEV_H__


