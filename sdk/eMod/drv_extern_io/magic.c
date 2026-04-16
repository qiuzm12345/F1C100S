/*
*********************************************************************************************************
*											        ePDK
*						            the Easy Portable/Player Develop Kits
*									           hello world sample
*
*						        (c) Copyright 2006-2007, Steven.ZGJ China
*											All	Rights Reserved
*
* File    : pfhead.h
* By      : Steven.ZGJ
* Version : V1.00
*********************************************************************************************************
*/
#include "drv_extern_io_i.h"

#pragma arm section rodata="MAGIC"
const __mods_mgsec_t modinfo =
{
	{'e','P','D','K','.','m','o','d'},			//.magic
	0x01000000,						//.version
	EMOD_TYPE_DRV_EXTIO,			//.type
	0xF0000,							//.heapaddr
	0x400,							//.heapsize
	{								//.mif
		&drv_extern_io_mInit,
		&drv_extern_io_mExit,
		&drv_extern_io_mOpen,
		&drv_extern_io_mClose,
		&drv_extern_io_mRead,
		&drv_extern_io_mWrite,
		&drv_extern_io_mIoctrl
	}
};
#pragma arm section
