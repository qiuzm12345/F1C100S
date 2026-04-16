/*
*********************************************************************************************************
*											        ePDK
*						            the Easy Portable/Player Develop Kits
*									           module magic segment
*
*						        (c) Copyright 2014-2016, Kingvan.Tong China
*											All	Rights Reserved
*
* File    : magic.h
* By      : Kingvan.Tong
* Version : V1.00
*********************************************************************************************************
*/
#include "mixture.h"

__s32 MIXTURE_MInit(void);
__s32 MIXTURE_MExit(void);
__s32 MIXTURE_MOpen(void);
__s32 MIXTURE_MClose(void);
__s32 MIXTURE_MRead(void);
__s32 MIXTURE_MWrite(void);
__s32 MIXTURE_MIoctrl(void);

#pragma arm section rodata="MAGIC"
const __mods_mgsec_t modinfo =
{
    {'e','P','D','K','.','m','o','d'},		//.magic
    0x01000000,                				//.version
    EMOD_TYPE_MOD_MIXTURE_BASE,         //.type
    0xF0000,                               //.heapaddr
    0x400,                      			//.heapsize
	{                                       //.mif
	    &MIXTURE_MInit,
	    &MIXTURE_MExit,
	    &MIXTURE_MOpen,
	    &MIXTURE_MClose,
	    &MIXTURE_MRead,
    	&MIXTURE_MWrite,
	    &MIXTURE_MIoctrl
	}
};
#pragma arm section /*rodata="MAGIC"*/
