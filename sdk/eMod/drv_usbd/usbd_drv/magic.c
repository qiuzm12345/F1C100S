/*
*********************************************************************************************************
*											        ePDK
*						            the Easy Portable/Player Develop Kits
*
*
*						        (c) Copyright 2006-2007, Steven.ZGJ China
*											All	Rights Reserved
*
* File    : pfhead.h
* By      : Steven.ZGJ
* Version : V1.00
*********************************************************************************************************
*/
#include "ePDK.h"
#pragma arm section rodata="MAGIC"
const __mods_mgsec_t modinfo =
{
	{'e','P','D','K','.','m','o','d'},		//.magic
	0x01000000,                			    //.version
	EMOD_TYPE_DRV_USBD_BASE,                //.type
	0xF0000,                                //.heapaddr
	0x400,                      		    //.heapsize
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
