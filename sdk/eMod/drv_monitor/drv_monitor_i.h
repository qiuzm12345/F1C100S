/*
*********************************************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*                                            device monitor module
*
*                                     (c) Copyright 2010-2011, kevin.z.m China
*                                             All Rights Reserved
*
* File    : drv_monitor_i.h
* By      : kevin.z
* Version : V1.00
* Date    : 2010-3-9 20:12
*********************************************************************************************************
*/
#ifndef	_DRV_MONITOR_I_H_
#define	_DRV_MONITOR_I_H_

#include "epdk.h"

typedef struct __DRV_MONITOR
{
	__s32       mid;
	__s32       used;
	__hdle      devhdl;

} __drv_monitor_t;


__s32 monitor_init(void);
__s32 monitor_exit(void);

#endif	/* _DRV_MONITOR_I_H_ */


