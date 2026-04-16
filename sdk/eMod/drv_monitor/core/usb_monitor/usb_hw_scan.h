/*
********************************************************************************************************************
*                                              usb_monitor
*
*                              (c) Copyright 2007-2009, javen.China
*										All	Rights Reserved
*
* File Name 	: usb_hw_scan.h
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
#ifndef    __USB_HW_SCAN_H__
#define    __USB_HW_SCAN_H__

#include    "usb_hw_scan_private.h"
#include    "usb_monitor_private.h"

/* hw_scan总的数据结构 */
typedef struct tag_usb_hw_scan_info{
	usb_hw_scan_sys_t  hw_scan_sys;
	usb_hw_scan_hw_t   hw_scan_hw;

	u8  forbid_host_mode;   //禁用host
	u8  forbid_device_mode; //禁用device

	u32 usbd_insmod_delay;     //过滤硬件扫描的过程中的一些中间状态
}usb_hw_scan_info_t;

//------------------------------------------------------------
// 函数定义
//------------------------------------------------------------
/*
u32 dpdm_change_detect(void);
u32 id_change_detect(void);
u32 vbus_change_detect(void);
*/
u32 usb_wakeup_detect(void);

s32  open_usb_clock(void);
s32  close_usb_clock_mode(void);
s32  realy_close_usb_clock(void);

s32 hw_check_host(void);
s32 hw_check_device(void);

void usb_wakeup_change_detect_enable(void);
void usb_wakeup_change_detect_disable(void);
void clear_usb_wakeup_detect_flag(void);

void set_forbid_host_mode(void);
void clear_forbid_host_mode(void);
void set_forbid_device_mode_ex(void);
void clear_forbid_device_mode_ex(void);

#define set_forbid_device_mode /*eLIBs_printf("set_forbid_device_modeL%d(%s):\n", __LINE__, __FILE__);*/set_forbid_device_mode_ex


#define clear_forbid_device_mode /*eLIBs_printf("clear_forbid_device_mode%d(%s):\n", __LINE__, __FILE__);*/clear_forbid_device_mode_ex


void usb_hw_scan_notify_standby(void);
void usb_hw_scan_end_host_scan(void);

u32 hw_scan_is_allow_app_insmod_usb_audio(void);
s32 hw_scan_switch_dpdm(u32 is_on);

void usb_hw_scan(usb_hw_scan_info_t *hw_scan_info);

s32 usb_hw_scan_init(usb_hw_scan_info_t *hw_scan_info, usb_monitor_sys_t *usb_monitor_sys);
s32 usb_hw_scan_exit(usb_hw_scan_info_t *hw_scan_info, usb_monitor_sys_t *usb_monitor_sys);
s32 host_detect_init(usb_hw_scan_info_t *hw_scan_info);
s32 host_detect_exit(usb_hw_scan_info_t *hw_scan_info);


#endif     //__USB_HW_SCAN_H__

