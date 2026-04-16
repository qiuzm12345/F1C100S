/*
*********************************************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*                                            device monitor module
*
*                                     (c) Copyright 2010-2011, kevin.z.m China
*                                             All Rights Reserved
*
* File    : magic.c
* By      : kevin.z
* Version : V1.00
* Date    : 2010-3-9 20:12
*********************************************************************************************************
*/
#include  "drv_monitor_i.h"

#pragma arm section rodata="MAGIC"
const __mods_mgsec_t modinfo =
{
    {'e','P','D','K','.','m','o','d'},      //.magic
    0x01000000,                             //.version
    EMOD_TYPE_DRV_MONITOR,                  //.type
    0xF0000,                                //.heapaddr
    0x400,                                  //.heapsize
    {                                       //.mif
        &MInit,
        &MExit,
        &MOpen,
        &MClose,
        &MRead,
        &MWrite,
        &MIoctrl
    }
};
#pragma arm section
