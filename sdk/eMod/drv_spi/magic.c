/*
*********************************************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*                                              SPI driver module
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
#include "drv_spi_i.h"

#pragma arm section rodata="MAGIC"
const __mods_mgsec_t modinfo =
{
	{'e','P','D','K','.','m','o','d'},      //.magic
	0x01000001,                             //.version
	EMOD_TYPE_DRV_SPI  ,                    //.type
	0xF0000,                                //.heapaddr
	0x400,                                 //.heapsize
	{                                       //.mif
		&DRV_SPI_MInit,
		&DRV_SPI_MExit,
		&DRV_SPI_MOpen,
		&DRV_SPI_MClose,
		&DRV_SPI_MRead,
		&DRV_SPI_MWrite,
		&DRV_SPI_MIoctrl
	}
};
#pragma arm section
