/*
********************************************************************************************************************
*                                              usb_monitor
*
*                              (c) Copyright 2007-2009, javen.China
*										All	Rights Reserved
*
* File Name 	: usb_msg_center_private.h
*
* Author 		: javen
*
* Version 		: 1.0
*
* Date 			: 2009.05.27
*
* Description 	:
*
* History 		:
*
********************************************************************************************************************
*/
#ifndef    __USB_MSG_CENTER_PRIVATE_H__
#define    __USB_MSG_CENTER_PRIVATE_H__

#include    "usb_monitor_private.h"

//------------------------------------------------------------
// 宏定义
//------------------------------------------------------------
#define    USB_MONITOR_USBD_SUSPEND_DELAY    2

#define    USB_MSG_CENTER_HW_INSMOD_USBH        0
#define    USB_MSG_CENTER_HW_RMMOD_USBH         1
#define    USB_MSG_CENTER_HW_INSMOD_USBD        2
#define    USB_MSG_CENTER_HW_RMMOD_USBD         3
#define    USB_MSG_CENTER_HW_INSMOD_USB_AUDIO   4
#define    USB_MSG_CENTER_HW_RMMOD_USB_AUDIO    5
#define    USB_MSG_CENTER_HW_INSMOD_USB_HID     6
#define    USB_MSG_CENTER_HW_RMMOD_USB_HID      7
#define    USB_MSG_CENTER_HW_INSMOD_USB_CDC     8
#define    USB_MSG_CENTER_HW_RMMOD_USB_CDC     9


//------------------------------------------------------------
// 数据结构
//------------------------------------------------------------

/* 消息 */
typedef __packed struct tag_usb_monitor_msg{
	u8  app_drv_null;       //不加载如何驱动
	u8  app_insmod_usbh;
	u8  app_rmmod_usbh;
	u8  app_insmod_usbd;
	u8  app_rmmod_usbd;
	u8  app_insmod_usb_audio;
	u8  app_rmmod_usb_audio;
    u8  app_insmod_usb_hid;
    u8  app_rmmod_usb_hid;

    u8  app_insmod_usb_cdc;
    u8  app_rmmod_usb_cdc;

	u8  tv_insmod_usbh;
	u8  tv_rmmod_usbh;

	u8  hw_insmod_usbh;
	u8  hw_rmmod_usbh;
	u8  hw_insmod_usbd;
	u8  hw_rmmod_usbd;
	u8  hw_insmod_usb_audio;
	u8  hw_rmmod_usb_audio;

    u8  hw_insmod_usb_cdc;
    u8  hw_rmmod_usb_cdc;

    u8  hw_insmod_usb_hid;
    u8  hw_rmmod_usb_hid;
	u8  usbd_suspend;
	u8  usbd_reset;

	u8  usbh_disconnect;
	u8  usbh_connect;
}usb_monitor_msg_t;

/* USB驱动状态 */
typedef enum USB_DRV_ESTATE{
	USB_DRV_IDLE = 0,
	USB_DEVICE_DRV = 1,
	USB_HOST_DRV = 2,
    USB_AUDIO_DRV = 3,
	USB_HID_DRV = 4,
	USB_CDC_DRV = 5
}usb_drv_state_t;

#endif     //__USB_MSG_CENTER_PRIVATE_H__


