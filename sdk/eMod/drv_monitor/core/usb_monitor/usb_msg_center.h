/*
********************************************************************************************************************
*                                              usb_monitor
*
*                              (c) Copyright 2007-2009, javen.China
*										All	Rights Reserved
*
* File Name 	: usb_msg_center.h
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
#ifndef    __USB_MSG_CENTER_H__
#define    __USB_MSG_CENTER_H__

#include    "usb_msg_center_private.h"
#include    "usb_monitor_private.h"

//------------------------------------------------------------
// 数据结构
//------------------------------------------------------------
/* msg_center总的数据结构 */
typedef __packed struct tag_usb_msg_center_info{
	usb_monitor_msg_t  usb_monitor_msg;

	usb_drv_state_t  usb_drv;

	u8  usb_hotplug_host_msg;    //向hotplug发送了加载host驱动消息标志
	u8  usb_hotplug_device_msg;  //向hotplug发送了加载device驱动消息标志
	u8  usb_audio_hotplug_device_msg;  //向hotplug发送了加载device驱动消息标志
    u8  usb_hid_hotplug_device_msg;  //向hotplug发送了加载device驱动消息标志
    u8  usb_cdc_hotplug_device_msg;  //向hotplug发送了加载device驱动消息标志

	u8  is_drv_insmod;           //驱动是否被加载
	u8  start_wakeup_detect;       //在开时钟后的第一个周期内,如果没有驱动被加载,
								 //就可以开始dmdp探测了

	u8  usbd_suspend_delay;      //suspend后等待reset消息
	u8  is_drv_first_insmod;     //是否第一次加载驱动
	u8  is_clock_open;           //是否开时钟

	u8  tv_mode;                 //是否是TV模式
	u8  is_skip;                 //是否跳跃，不进入消息处理
								 //主要是过滤无效消息
	u32  usbd_support_mode;      //usb支持的模式
}usb_msg_center_info_t;


//------------------------------------------------------------
// 函数定义
//------------------------------------------------------------
void set_usb_msg_center_msg(u8 bit);
u32 get_usb_msg_center_msg(u8 bit);
u32 clear_usb_msg_center_msg(void);

usb_drv_state_t get_usb_drv_status(void);
u32 UsbMon_IsDrvWork(void);

void usb_msg_center(usb_msg_center_info_t  *msg_center_info);

s32 usb_msg_center_init(usb_msg_center_info_t  *msg_center_info, usb_monitor_sys_t *usb_monitor_sys);
s32 usb_msg_center_exit(usb_msg_center_info_t  *msg_center_info, usb_monitor_sys_t *usb_monitor_sys);

void insmod_host_driver(__u32 usbc_no, __u32 app_mode);
void rmmod_host_driver(__u32 usbc_no, __u32 app_mode);


#endif     //__USB_MSG_CENTER_H__


