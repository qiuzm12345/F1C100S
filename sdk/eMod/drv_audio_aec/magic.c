/*
*********************************************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*                                              dac driver module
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
#include "drv_audio_i.h"

#pragma arm section rodata="MAGIC"
const __mods_mgsec_t modinfo =
{
    {'e','P','D','K','.','m','o','d'},      //.magic
    0x01000000,                             //.version
    EMOD_TYPE_DRV_AUDIO,                    //.type
    0xF0000,                                //.heapaddr
    0x400,                                  //.heapsize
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


void * malloc(int size)
{
    if(0 == size)
    {
        __wrn("malloc, size=%d\n", size);
    }
    
	return eLIBs_malloc(size);

}

void free(void *ptr)
{
	 eLIBs_free(ptr);
}

