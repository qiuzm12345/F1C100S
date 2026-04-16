/*
**********************************************************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*                                              eMOD Sub-System
*
*                                   (c) Copyright 2007-2009, Steven.ZGJ.China
*                                             All Rights Reserved
*
* Moudle  : device management system
* File    : sdmmc_monitor_private.h
*
* By      : Jerry
* Version : v1.0
* Date    : 2008-11-8 16:40:18
**********************************************************************************************************************
*/

#ifndef   _SDMMC_MONITOR_PRIVATE_H_
#define   _SDMMC_MONITOR_PRIVATE_H_

#include "epdk.h"

/*
*****************************
* ¼Ä´æÆ÷¶¨Òå
*****************************
*/
#define    HOTPLUG_USB_BASE    USBC_REGS_BASE
#define    HOTPLUG_CCM_BASE    CCMU_REGS_BASE

//------usb---------------------------------
#define    HOTPLUG_USB_OTG_DEVICE_CON      		(HOTPLUG_USB_BASE + 0x60)

//------CCMU--------------------------------
#define	HOTPLUG_CCMU_REG_o_CORE_IDU			(HOTPLUG_CCM_BASE + 0x00)
#define	HOTPLUG_CCMU_REG_o_AHB_APB			(HOTPLUG_CCM_BASE + 0x04)
#define	HOTPLUG_CCMU_REG_o_MODULE  			(HOTPLUG_CCM_BASE + 0x08)
#define	HOTPLUG_CCMU_REG_o_P        		(HOTPLUG_CCM_BASE + 0x0C)
#define	HOTPLUG_CCMU_REG_o_SDRAM			(HOTPLUG_CCM_BASE + 0x10)
#define	HOTPLUG_CCMU_REG_o_V_LCD        	(HOTPLUG_CCM_BASE + 0x14)
#define	HOTPLUG_CCMU_REG_o_USB_PHY   		(HOTPLUG_CCM_BASE + 0x18)
#define	HOTPLUG_CCMU_REG_o_CGTM         	(HOTPLUG_CCM_BASE + 0x1C)


typedef struct sdmc_monitor_ctrl
{
	__u32  sdmc_connect;
	__s32  sdmmc_debounce_count;
}sdmc_monitor_control;

#endif /* _SDMMC_MONITOR_PRIVATE_H_ */

