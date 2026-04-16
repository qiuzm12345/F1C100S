/*
*********************************************************************************************************
*                                                    MELIS
*                                    the Easy Portable/Player Develop Kits
*                                                 WEBCAM Driver
*
*                                    (c) Copyright 2012-2016, Kingvan.Tong China
*                                             All Rights Reserved
*
* File    : drv_webcam.h
* By      : Kingvan
* Version : v1.0
* Date    : 2012-9-27
* Descript:
* Update  : date                auther         ver     notes
*           2012-9-27 11:09:13  Kingvan.Tong   2.0     build the file.
*********************************************************************************************************
*/

#include "drv_webcam_i.h"

#pragma arm section rodata="MAGIC"

const __mods_mgsec_t modinfo =
{
    {'e','P','D','K','.','m','o','d'},		//.magic
    0x01000000,                				//.version
    EMOD_TYPE_DRV_WEBCAM,                   //.type
    0xF0000,                                //.heapaddr
    0x400,                      			//.heapsize
	{                                       //.mif
	    &DRV_WEBCAM_MInit,
	    &DRV_WEBCAM_MExit,
	    &DRV_WEBCAM_MOpen,
	    &DRV_WEBCAM_MClose,
	    &DRV_WEBCAM_MRead,
    	&DRV_WEBCAM_MWrite,
	    &DRV_WEBCAM_MIoctrl
	}
};
#pragma arm section
