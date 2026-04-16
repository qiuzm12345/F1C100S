/*
*********************************************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*                                              TWI driver module
*
*                                     (c) Copyright 2008-2009, Kevin China
*                                             All Rights Reserved
*
* File    : magic.c
* By      : kevin.z
* Version : V1.00
* Date    : 2008-7-25 8:53
*********************************************************************************************************
*/
#include "drv_twi_i.h"

#pragma arm section rodata="MAGIC"
const __mods_mgsec_t modinfo =
{
	{'e','P','D','K','.','m','o','d'},      //.magic
	0x01000001,                             //.version
	EMOD_TYPE_DRV_IIC  ,                    //.type
	0xF0000,                                //.heapaddr
	0x400,                                 //.heapsize
	{                                       //.mif
		&DRV_TWI_MInit,
		&DRV_TWI_MExit,
		&DRV_TWI_MOpen,
		&DRV_TWI_MClose,
		&DRV_TWI_MRead,
		&DRV_TWI_MWrite,
		&DRV_TWI_MIoctrl
	}
};
#pragma arm section
