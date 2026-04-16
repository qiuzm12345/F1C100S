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
#include "cacti_private.h"

__s32 CACTI_MInit(void);
__s32 CACTI_MExit(void);
__mp* CACTI_MOpen(__u32 mid, __u32 mode);
__s32 CACTI_MClose(__mp *mp);
__u32 CACTI_MRead(void *pdata, __u32 size, __u32 n, __mp *mp);
__u32 CACTI_MWrite(const void *pdata, __u32 size, __u32 n, __mp *mp);
__s32 CACTI_MIoctrl(__mp *mp, __u32 cmd, __s32 aux, void *pbuffer);

#pragma arm section rodata="MAGIC"
const __mods_mgsec_t modinfo =
{
    {'e','P','D','K','.','m','o','d'},		//.magic
    0x01000000,                				//.version
    EMOD_TYPE_DRV_CACTI_BASE,               //.type
    0xF0000,                               //.heapaddr
    0x400,                      			//.heapsize
	{                                       //.mif
	    &CACTI_MInit,
	    &CACTI_MExit,
	    &CACTI_MOpen,
	    &CACTI_MClose,
	    &CACTI_MRead,
    	&CACTI_MWrite,
	    &CACTI_MIoctrl
	}
};
#pragma arm section /*rodata="MAGIC"*/
