/*
********************************************************************************************************************
*                                              usb_monitor
*
*                              (c) Copyright 2007-2009, javen.China
*										All	Rights Reserved
*
* File Name 	: usb_hw_scan_private.h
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
#ifndef    __USB_HW_SCAN_PRIVATE_H__
#define    __USB_HW_SCAN_PRIVATE_H__

#include    "usb_monitor_private.h"

//------------------------------------------------------------
// 寄存器定义
//------------------------------------------------------------
#define    USB_MONITOR_USB_BASE     USBC_REGS_BASE
#define    USB_MONITOR_SRAM_BASE    SRAM_REGS_BASE

//------usb---------------------------------------------------------
#define    USB_MONITOR_OTG_DEVICE_CON      	(USB_MONITOR_USB_BASE + 0x60)
#define    USB_MONITOR_VENDOR0      		(USB_MONITOR_USB_BASE + 0x68)


//----usb-sram------------------------------------------------------
#define    USB_MONITOR_WAKE_UP          	(USB_MONITOR_SRAM_BASE + 0x70)

#define    USB_MONITOR_DP_15K_PULL_UP     	(1 << 18)
#define    USB_MONITOR_DP_DM_PULL_UP		(1 << 16)
#define    USB_MONITOR_FORCE_IDDIG	     	(1 << 14)
#define    USB_MONITOR_FORCE_VBUS_VALID     (1 << 12)
#define    USB_MONITOR_VBUS_VALID_SOURCE    (1 << 10)
#define    USB_MONITOR_AVALID_SELECT    	(1 << 9)

//----gpio----------------------------------------------------------
#define	   USB_MONITOR_176_ID_PIN_VALUE		(1 << 10)
#define	   USB_MONITOR_176_ID_PIN_BIT		10

#define	   USB_MONITOR_176_VBUS_PIN_VALUE	(1 << 9)
#define	   USB_MONITOR_176_VBUS_PIN_BIT		9


//----p1-------------------------------------------------------------
#define    USB_MONITOR_TVD176_P1_VBUS_BIT       2

//--------------------------------------------------------------
//
//--------------------------------------------------------------


//------------------------------------------------------------
// 数据结构
//------------------------------------------------------------
/* USB工作模式（ID） */
typedef enum USB_ID_STATE{
	USB_HOST_MODE = 0,
	USB_DEVICE_MODE =1
} usb_id_estate_t;

/* VBUS状态 */
typedef enum VBUS_STATE{
	USB_VBUS_INVALID = 0,
	USB_VBUS_VALID  = 1
} vbus_estate_t;

/* hw_scan使用到的系统资源 */
typedef struct tag_usb_hw_scan_sys{
	__hdle  clock_ahb;         //usb时钟管理
	__hdle  clock_phy;

	__hdle  usb_id_pin_hdle;   //pin脚  ID
	__hdle  usb_vbus_pin_hdle;
	__hdle  drv_vbus_pin_hdle;
	__hdle  switch_dpdm_pin_hdle;

	usb_id_estate_t old_id_state;
	vbus_estate_t   old_detvbus_state;
	vbus_estate_t   last_detvbus_state;
}usb_hw_scan_sys_t;

/* hw_scan使用到的usb硬件资源 */
typedef struct tag_usb_hw_scan_hw{
	u8  is_session_open;    //是否打开了session
}usb_hw_scan_hw_t;

#endif     //__USB_HW_SCAN_PRIVATE_H__

