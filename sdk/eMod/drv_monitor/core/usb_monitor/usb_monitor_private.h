/*
********************************************************************************************************************
*                                              usb_monitor
*
*                              (c) Copyright 2007-2009, javen.China
*										All	Rights Reserved
*
* File Name 	: usb_monitor_private.h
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
#ifndef    __USB_MONIOTR_PRIVATE_H__
#define    __USB_MONIOTR_PRIVATE_H__

#include "epdk.h"

//-----------------------------------------------------------------
//      typedef
//-----------------------------------------------------------------

typedef unsigned int    u32;
typedef unsigned short  u16;
typedef unsigned char   u8;

typedef signed int      s32;
typedef signed short    s16;
typedef signed char     s8;



#define set_bit( value, bit )      		    ( (value) |=  ( 1U << (bit) ) )
#define clear_bit( value, bit )    			( (value) &= ~( 1U << (bit) ) )
#define test_bit( value, bit )     			( (value)  &  ( 1U << (bit) ) )


#define X_TRUE                  1
#define X_FALSE                 0

#define X_OK                    0
#define X_FAIL                 -1


#define readb(reg)	(*(volatile unsigned char *)(reg))
#define readw(reg)	(*(volatile unsigned short *)(reg))
#define readl(reg)	(*(volatile unsigned long *)(reg))

#define writeb(value,reg)	(*(volatile unsigned char *)(reg) = (value))
#define writew(value,reg)	(*(volatile unsigned short *)(reg) = (value))
#define writel(value,reg)	(*(volatile unsigned long *)(reg) = (value))

//-----------------------------------------------------------------
//      debug mode
//-----------------------------------------------------------------

#define  USB_MONITOR_DEBUG_LEVEL    3

#if(USB_MONITOR_DEBUG_LEVEL == 0)
#define  USB_DMSG_1(...)
#define  USB_DMSG_2(...)
#define  USB_DMSG_3(...)
#elif(USB_MONITOR_DEBUG_LEVEL == 1)
#define  USB_DMSG_1		__inf
#define  USB_DMSG_2(...)
#define  USB_DMSG_3(...)
#elif(USB_MONITOR_DEBUG_LEVEL == 2)
#define  USB_DMSG_1		__inf
#define  USB_DMSG_2		__inf
#define  USB_DMSG_3(...)
#elif(USB_MONITOR_DEBUG_LEVEL == 3)
#define  USB_DMSG_1		__msg
#define  USB_DMSG_2		__msg
#define  USB_DMSG_3		__msg
#endif

//----------------------------------------------------------
//
//----------------------------------------------------------
#define  USB_SCAN_STATUS_DRV_NULL                0   /* 默认         */
#define  USB_SCAN_STATUS_DRV_WORKING             1   /* 驱动正在工作 */

#define  USB_SCAN_STATUS_DEVICE_INSMOD           10  /* device被加载     */
#define  USB_SCAN_STATUS_DEVICE_INSMOD_DELAY     11  /* 正在识别device   */
#define  USB_SCAN_STATUS_DEVICE_FORBID           12  /* device被禁用     */

#define  USB_SCAN_STATUS_HOST_INSMOD             20  /* host被加载       */
#define  USB_SCAN_STATUS_HOST_INSMOD_DELAY       21  /* 正在识别host     */
#define  USB_SCAN_STATUS_HOST_FORBID             22  /* host被禁用       */

//------------------------------------------------------------
// 宏定义, device 1s的加载时间, host 10s的加载时间
//------------------------------------------------------------
#define  USB_MONITOR_FIRST_INSMOD_DRV_DELAY    3*5*2
#define    USB_MONITOR_HOST_CONNECT_DELAY        (5 * 10)

//----------------------------------------------------------
//
//----------------------------------------------------------
#define  SET_USB_PARA				"usb_para"
#define  SET_USB0					"usbc0"
#define  SET_USB1					"usbc1"
#define  SET_USB2					"usbc2"

#define  KEY_USB_GLOBAL_ENABLE		"usb_global_enable"
#define  KEY_USBC_NUM				"usbc_num"

#define  KEY_USB_ENABLE				"usb_enable"
#define  KEY_USB_PORT_TYPE			"usb_port_type"
#define  KEY_USB_DETECT_TYPE		"usb_detect_type"
#define  KEY_USB_ID_GPIO			"usb_id_gpio"
#define  KEY_USB_DETVBUS_GPIO		"usb_det_vbus_gpio"
#define  KEY_USB_DRVVBUS_GPIO		"usb_drv_vbus_gpio"
#define  KEY_USB_SCAN_DELAY			"usb_scan_delay"
#define  KEY_USB_SWITCH_DPDM_GPIO			"usb_switch_gpio"



//------------------------------------------------------------
// 数据结构
//------------------------------------------------------------

enum _usb_pio_group_type
{
    GROUP_TYPE_PIO = 0,
	GROUP_TYPE_EXIO,
    GROUP_TYPE_P1
};

enum usb_port_type
{
	USB_PORT_TYPE_DEVICE = 0,
	USB_PORT_TYPE_HOST,
	USB_PORT_TYPE_OTG
};

enum usb_detect_type
{
	USB_DETECT_TYPE_DP_DM  = 0,
	USB_DETECT_TYPE_VBUS_ID,
	USB_DETECT_TYPE_ID_DP_DM,
	USB_DETECT_TYPE_BALD,
	USB_DETECT_TYPE_SWITCH_DPDM,
};

enum usb_controller
{
	USB_CONTROLLER_NONE = 0,
	USB_CONTROLLER_0,
	USB_CONTROLLER_1,
	USB_CONTROLLER_ALL
};

/* pio信息 */
typedef struct tag_borad_pio
{
	__u32 valid;          	/* pio是否可用。 0:无效, !0:有效	*/

	__u32 group_type;		/* pio类型 							*/
	__u32 ex_pin_no;
	user_gpio_set_t gpio_set;
}
board_pio_t;

/* usb port 信息 */
typedef struct tag_borad_usb_port
{
	__u32 valid;          	/* port是否可用。 0:无效, !0:有效		*/

	__u32 port;				/* usb端口号 							*/
							/* 0: port0;   	1: port1;   else: port无效 */
	__u32 port_type;    		/* usb端口类型。						*/
							/* 0: device only; 1: host only; 2: otg */
	__u32 detect_type;    	/* usb检测方式。						*/
							/* 0: vbus/id检测;	1: dp/dm检测 		*/
	__u32 scan_delay;		/* usb host检测延时时间					*/
							/* 1: 延时3s  2:延时6s 3:延时9s 4:延时15s*/

	board_pio_t id;			/* usb id pin信息 						*/
	board_pio_t det_vbus;	/* usb vbus pin信息 					*/
	board_pio_t drv_vbus;	/* usb drv_vbus pin信息 				*/
	board_pio_t switch_dpdm;	/* usb switch dpdm pin信息 				*/
}board_usb_port_t;

typedef struct tag_board_usb_cfg{
	board_usb_port_t port[USBC_MAX_CTL_NUM];	/* usb port 配置信息 	*/
}__board_usb_cfg_t;

/* 板级信息 */
typedef struct tag_usb_board_info{
	u32  chip;
	u32  pid;
	u32  sid;
	u32  bid;

	u32 usb_global_enable;
	u32 usbc_num;

	__board_usb_cfg_t usb_port;
}usb_board_info_t;

/* 系统配置 */
typedef struct tag_usb_mon_port_cfg{
	void *id_pin_hdle;
	void *vbus_pin_hdle;
	void *drv_vbus_pin_hdle;
}usb_mon_port_cfg_t;

/* usb_monitor用到的系统资源 */
typedef struct tag_usb_monitor_sys{
	usb_board_info_t   board_info;   /* 板级信息 */
	usb_mon_port_cfg_t usb_mon_port_cfg[USBC_MAX_CTL_NUM];

	u32  target;        //系统版本，调试版本还是发布版本
}usb_monitor_sys_t;


//------------------------------------------------------------
// 函数定义
//------------------------------------------------------------

u32 get_usb_monitormsg(u8 bit);
u32 __get_usb_monitormsg(u8 bit);
u32 clear_usb_monitormsg(void);


#endif     //__USB_MONIOTR_PRIVATE_H__

