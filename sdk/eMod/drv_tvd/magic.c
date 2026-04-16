/*
*********************************************************************************************************
*                                                    MELIS
*                                    the Easy Portable/Player Develop Kits
*                                                 TVD Driver
*
*                                    (c) Copyright 2012-2016, Kingvan.Tong China
*                                             All Rights Reserved
*
* File    : drv_tvd.h
* By      : Kingvan
* Version : v1.0
* Date    : 2012-9-27
* Descript:
* Update  : date                auther         ver     notes
*           2012-9-27 11:09:13  Kingvan.Tong   2.0     build the file.
*********************************************************************************************************
*/

#include "drv_tvd_i.h"

#pragma arm section rodata="MAGIC"

const __mods_mgsec_t modinfo =
{
	{'e','P','D','K','.','m','o','d'},		//.magic
	0x01000000,                				//.version
	EMOD_TYPE_DRV_TVD,                      //.type
	0xF0000,                                //.heapaddr
	0x400,                      			//.heapsize
	{                                       //.mif
		&DRV_TVD_MInit,
		&DRV_TVD_MExit,
		&DRV_TVD_MOpen,
		&DRV_TVD_MClose,
		&DRV_TVD_MRead,
		&DRV_TVD_MWrite,
		&DRV_TVD_MIoctrl
	}
};
#pragma arm section
