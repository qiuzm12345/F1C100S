/*
********************************************************************************************************************
*                                              usb device
*
*                              (c) Copyright 2007-2009, javen.China
*										All	Rights Reserved
*
* File Name 	: get_udisk_info.h
*
* Author 		: javen
*
* Version 		: 1.0
*
* Date 			: 2009.07.02
*
* Description 	: 从注册表中获取U盘设备信息
*
* History 		:
*
********************************************************************************************************************
*/
#ifndef  __GET_UDISK_INFO_H__
#define  __GET_UDISK_INFO_H__

#define  UDISK_REG_PATH   "\\USB\\USBD\\UDISK"

//-----------------------------------------------------------------
// 注册表信息
//-----------------------------------------------------------------
/* USB设备配置 */
#define  SET_UDISK_INFO   		"device_info"

#define  KEY_VENDOR       		"vendor"
#define  KEY_PRODUCT      		"product"
#define  KEY_REVISION     		"revision"

/* USB接口配置 */
#define  KEY_USB_VID			"USB_VID"
#define  KEY_USB_PID			"USB_PID"
#define  KEY_USB_MANUFACTURER	"USB_Manufacturer"
#define  KEY_USB_PRODUCT		"USB_Product"
#define  KEY_USB_SERIAL  		"USB_Serial"

/* 其它 */
#define  KEY_MODE				"mode"
#define  KEY_USB_UDISK_SERIAL 	"udisk_serial"

//-----------------------------------------------------------------
//
//-----------------------------------------------------------------
/* mode, 配置模式 */
#define  UDISK_MODE_MOUNT_ALL_DISK    	0  /* 挂载所有盘符 					*/
#define  UDISK_MODE_MOUNT_EXTERN_DISK	1  /* 本地盘不挂载, 只挂载外部盘 	*/
#define  UDISK_MODE_MOUNT_LOCAL_DISK	2  /* 只挂载本地盘 */

/* usb device 公共信息 */
typedef struct tag_reg_udisk_info{
	/* USB接口配置 */
	__u16 VID;							/* 厂商ID 			*/
	__u32 PID;							/* 产品ID 			*/
	__u8  Manufacturer[32];				/* 厂商信息 		*/
	__u8  Product[32];					/* 产品信息 		*/
	__u8  Serial[32];					/* 产品序列号 		*/

	/* USB设备配置 */
	__u8  VendorInformation[32];        /* u盘厂商ID     	*/
	__u8  ProductIdentification[32];	/* u盘厂品ID      	*/
	__u8  ProductRevision[32];          /* u盘产品版本号  	*/

	/* 其它 */
	__u32 mode;							/* 配置模式	 		*/
	__u8  udisk_serial[32];				/* 修正后的序列号   */
}reg_udisk_info_t;

//--------------------------------------------------------------------
s32 get_udisk_info(reg_udisk_info_t  *udisk_info);
s32 get_usbd_info_init(void);
s32 get_usbd_info_exit(void);

#endif   //__GET_UDISK_INFO_H__


