/*
*********************************************************************************************************
*                                                    eMOD
*                                   the Easy Portable/Player Operation System
*                                              mod_mmp sub-system
*
*                                    (c) Copyright 2008-2009, Kevin.Z China
*                                              All Rights Reserved
*
* File    : magic.c
* By      : Kevin.Z
* Version : V1.00
*********************************************************************************************************
*/
#include "video_play.h"

__s32 Video_Play_MInit(void);                                               
__s32 Video_Play_MExit(void);                                               
__mp* Video_Play_MOpen(__u32 mid, __u32 mode);                                
__s32 Video_Play_MClose(__mp *mp);                                          
__u32 Video_Play_MRead(void *pdata, __u32 size, __u32 n, __mp *mp);         
__u32 Video_Play_MWrite(const void *pdata, __u32 size, __u32 n, __mp *mp);  
__s32 Video_Play_MIoctrl(__mp *mp, __u32 cmd, __s32 aux, void *pbuffer); 


#pragma arm section rodata="MAGIC"
const __mods_mgsec_t modinfo =
{
    {'e','P','D','K','.','m','o','d'},		//.magic
    0x01000000,                				//.version
    EMOD_TYPE_MOD_VIDEO_PLAY,			 	//.type
    0xF0000,                                //.heapaddr
    0x400,                      			//.heapsize
	{                                       //.mif
	    &Video_Play_MInit,
	    &Video_Play_MExit,
	    &Video_Play_MOpen,
	    &Video_Play_MClose,
	    &Video_Play_MRead,
    	&Video_Play_MWrite,
	    &Video_Play_MIoctrl
	}
};
#pragma arm section
