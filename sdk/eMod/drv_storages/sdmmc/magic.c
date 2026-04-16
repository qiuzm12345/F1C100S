/*
****************************************************************************************************
*                                               MELIS
*                               the Easy Portable/Player Develop Kits
*                                           SDMMC Driver
*
*                           (c) Copyright 2011-2014, All winners Co,Ld.
*                                       All Rights Reserved
*
* File    : magic.c
* By      : james.deng
* Version : 1.0.0
* Date    : 2011-11-30
* Descript: 
* Update  : <date>          <author>            <version>           <notes>
*           2011-11-30      james.deng          1.0.0               build the file.
****************************************************************************************************
*/

#include "sd_i.h"

#pragma arm section rodata="MAGIC"
const __mods_mgsec_t modinfo =
{
    {'e', 'P', 'D', 'K', '.', 'm', 'o', 'd'},               //.magic
    0x01000000,                                             //.version
    EMOD_TYPE_DRV_SDMMC,                                    //.type
    0xF0000,                                                //.heapaddr
    0x400,                                                  //.heapsize
    {
        &sdmmc_drv_init,
        &sdmmc_drv_exit,
        &sdmmc_drv_open,
        &sdmmc_drv_close,
        &sdmmc_drv_read,
        &sdmmc_drv_write,
        &sdmmc_drv_ioctrl
    }
};
#pragma arm section
