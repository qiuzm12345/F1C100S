/*
*********************************************************************************************************
*                                                    MELIS
*                                    the Easy Portable/Player Develop Kits
*                                            Spinor Driver Module
*
*                                 (c) Copyright 2006-2010, All winners Co,Ld.
*                                             All Rights Reserved
*
* File    : magic.c
* By      : james
* Version : 1.0.0
* Date    : 2011-05-24
* Descript:
* Update  : date              author         version   notes
*           2011-05-24        james deng     1.0.0     build the file.
*********************************************************************************************************
*/

#include "spinor_drv.h"

#pragma arm section rodata="MAGIC"
const __mods_mgsec_t modinfo =
{
    {'e','P','D','K','.','m','o','d'},		//.magic
    0x01000000,                				//.version
    EMOD_TYPE_DRV_NOR,                      //.type
    0xF0000,                                //.heapaddr
    0x400,                      			//.heapsize
	{                                       //.mif
        &spinor_drv_init,
        &spinor_drv_exit,
        &spinor_drv_open,
        &spinor_drv_close,
        &spinor_drv_read,
        &spinor_drv_write,
        &spinor_drv_ioctrl
	}
};
#pragma arm section
