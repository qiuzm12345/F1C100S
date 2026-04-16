/*
********************************************************************************************************************
*                                              usb_monitor
*
*                              (c) Copyright 2007-2009, javen.China
*										All	Rights Reserved
*
* File Name 	: usb_monitor.h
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
#ifndef    __USB_MONITOR_H__
#define    __USB_MONITOR_H__

#include    "usb_msg_center.h"
#include    "usb_hw_scan.h"
#include    "usb_monitor_private.h"



#define		USB_MONITOR_USE_NEW_CFG	0x01	//使用新的配置方式
#define		USB_MONITOR_USE_NEW_PIN	0x01	//使用新的PIN的解析方式

//----------------------------------------------------------
// 宏定义
//----------------------------------------------------------
//
//usbd 0~7
#define    USB_MONITOR_USBD_SUSPEND       0
#define    USB_MONITOR_USBD_RESET         1
#define    USB_MONITOR_USBD_START         2
#define    USB_MONITOR_USBD_REMOVE        3
#define    USB_MONITOR_USB_AUDIO_START    4
#define    USB_MONITOR_USB_AUDIO_REMOVE   5
#define    USB_MONITOR_USB_HID_START      6
#define    USB_MONITOR_USB_HID_REMOVE     7
#define    USB_MONITOR_USB_CDC_START      11
#define    USB_MONITOR_USB_CDC_REMOVE     12


//usbh 8~15
#define    USB_MONITOR_USBH_DISCONNECT    8
#define    USB_MONITOR_USBH_CONNECT       9
#define    USB_MONITOR_USBH_REMOVE        10

//app 16~23
#define    USB_MONITOR_APP_INSMOD_USBH    16
#define    USB_MONITOR_APP_RMMOD_USBH     17
#define    USB_MONITOR_APP_INSMOD_USBD    18
#define    USB_MONITOR_APP_RMMOD_USBD     19
#define    USB_MONITOR_APP_DRV_NULL       20

#define    USB_MONITOR_TV_INSMOD_USBH     21
#define    USB_MONITOR_TV_RMMOD_USBH      22

//else 24~31
#define    USB_MONITOR_GET_USB_DRV_INFO   24

#define    USB_MONITOR_APP_INSMOD_USB_CDC    26
#define    USB_MONITOR_APP_RMMOD_USB_CDC     27

#define    USB_MONITOR_APP_INSMOD_USB_AUDIO    28
#define    USB_MONITOR_APP_RMMOD_USB_AUDIO     29

#define    USB_MONITOR_APP_INSMOD_USB_HID    30
#define    USB_MONITOR_APP_RMMOD_USB_HID     31
#define	  USB_OS_ENTER_CRITICAL(sr)		ENTER_CRITICAL(sr)
#define	  USB_OS_CPU_SR_Restore(sr)		EXIT_CRITICAL(sr)


//------------------------------------------------------------
// 数据结构
//------------------------------------------------------------
/* usb_monitor总的数据结构 */
typedef struct tag_usb_monitor_info{
	usb_monitor_sys_t     usb_monitor_sys;

	usb_hw_scan_info_t    hw_scan_info;
	usb_msg_center_info_t msg_center_info;

	u32 first_insmod_delay;      //保证驱动有时间抢到时钟
}usb_monitor_info_t;



//----------------------------------------------------------
//函数定义
//----------------------------------------------------------
void set_usb_monitormsg(u8 bit);
u32 GetUsbStatus(void);
u32 GetHostInsmod(void);
void set_usbh_msc_dev_reg(u32 msg);
s32 get_usbh_msc_dev_reg(void);
s32 stop_usb_monitor(void);
s32 start_usb_monitor(void);
u32 get_usb_charge_source(void);
u32 UsbMonGetCurrentPort(void);

void set_UsbMon_IsUsbhWork(u32 msg);
u32 get_UsbMon_IsUsbhWork(void);
void set_UsbMon_IsUsbAudioWork(u32 msg);
u32 get_UsbMon_IsUsbAudioWork(void);

u32 UsbMon_IsNeedAppInsmodUsbh(void);

u32 UsbMon_IsAllowAppInsmodUsbAudio(void);


void insmod_host_driver_cmd(__u32 usbc_no);
void rmmod_host_driver_cmd(__u32 usbc_no);
void SetHostWorkStatus(__u32 usbc_no, __u32 msg);
__u32 GetHostWorkStatus(__u32 usbc_no);

void usb_monitor(void);

int usb_monitor_init(void);
int usb_monitor_exit(void);

void add_usbd_support_mode(__s32 Aux);
/*
***********************************************
* 将操作数的某位置1
*
***********************************************
*/
static  void  usb_atomic_set_bit(int bit_nr, u32 * addr)
{
	int sr = 0 ;
	int	mask;

	__wrn("bit_nr=%d\n", bit_nr);
	mask = 1 << (bit_nr & 0x1f);
	USB_OS_ENTER_CRITICAL(sr);
	__wrn("*addr=%x\n", *addr);
	__wrn("mask=%x\n", mask);
	(*addr) |= mask;

	USB_OS_CPU_SR_Restore(sr);
}

/*
***********************************************
* 将操作数的某位清零
*
***********************************************
*/
static  void  usb_atomic_clear_bit(int bit_nr, volatile u32 * addr)
{
	int sr = 0 ;
	int	mask;

	__wrn("bit_nr=%d\n", bit_nr);
	mask = 1 << (bit_nr & 0x1f);
	USB_OS_ENTER_CRITICAL(sr);
	__wrn("*addr=%x\n", *addr);
	__wrn("mask=%x\n", mask);
	*addr &= ~mask;
	USB_OS_CPU_SR_Restore(sr);
}

/*
***********************************************
* 将操作数的某位清零
*
***********************************************
*/
static int  usb_atomic_test_and_clear_bit(int bit_nr, volatile u32 * addr)
{
	int	mask, retval;
	int sr = 0 ;

	__wrn("bit_nr=%d\n", bit_nr);
	mask = 1 << (bit_nr & 0x1f);
	USB_OS_ENTER_CRITICAL(sr);
	retval = ((mask & *addr) != 0);
	__wrn("*addr=%x\n", *addr);
	__wrn("mask=%x\n", mask);
	*addr &= ~mask;
	USB_OS_CPU_SR_Restore(sr);

	return retval;
}

//判断p的第nr个bit是否为1，这里以0为base
static int usb_atomic_test_bit(int bit_nr,  u32 * addr)
{
	__cpu_sr cpu_sr = 0 ;
	u32 * p = addr;
	s32 ret = 0;

	__wrn("bit_nr=%d\n", bit_nr);
	p += ((bit_nr & 0xffffffe0) >> 5);

	USB_OS_ENTER_CRITICAL(cpu_sr);
	__wrn("*p=%x\n", *p);
	ret = ((*p) >> (bit_nr & 31)) & 1;
	USB_OS_CPU_SR_Restore(cpu_sr);

	return ret ;
}

#endif     //__USB_MONITOR_H__


