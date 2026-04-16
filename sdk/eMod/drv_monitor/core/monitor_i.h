/*
*********************************************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*                                            device monitor module
*
*                                     (c) Copyright 2010-2011, kevin.z.m China
*                                             All Rights Reserved
*
* File    : monitor_i.h
* By      : kevin.z
* Version : V1.00
* Date    : 2010-3-9 20:12
*********************************************************************************************************
*/
#ifndef _MONITOR_I_H_
#define _MONITOR_I_H_

#include "drv_monitor_i.h"
#include "usb_monitor.h"
#include "sdmmc_monitor.h"
#include "disp_monitor.h"

//define monitor timer period to 100*10ms = 1s
#define DEVMONITOR_TIME_PERIOD      20

typedef struct __DEV_MONITOR
{
    __s32           usrcnt;     //user counter
    __u8            tid;        //task id
    __u8            standby;    //standby flag
    __krnl_event_t  *lock;      //monitor lock for synch

} __dev_monitor_t;


#endif //#ifndef _MONITOR_I_H_

