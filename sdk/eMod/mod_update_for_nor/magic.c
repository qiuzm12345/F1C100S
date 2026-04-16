/*
*********************************************************************************************************
*                                                    MELIS
*                                    the Easy Portable/Player Develop Kits
*                                                 eBoot Module
*
*                                 (c) Copyright 2006-2010, All winners Co,Ld.
*                                             All Rights Reserved
*
* File    : magic.c
* By      : james
* Version : 1.0.0
* Date    : 2011-08-23
* Descript: 
* Update  : date              author         version   notes
*           2011-08-23        james deng     1.0.0     build the file.
*********************************************************************************************************
*/

#include "update_nor.h"

#pragma arm section rodata="MAGIC"
const __mods_mgsec_t modinfo =
{
    {'e','P','D','K','.','m','o','d'},		//.magic
    0x01000000,                				//.version
    EMOD_TYPE_USER,                         //.type
    0xF0000,                                //.heapaddr
    0x400,                      		    //.heapsize
	{                                       //.mif
	    &UPDATE_MInit,
	    &UPDATE_MExit,
	    &UPDATE_MOpen,
	    &UPDATE_MClose,
	    &UPDATE_MRead,
    	&UPDATE_MWrite,
	    &UPDATE_MIoctrl
	}
};
#pragma arm section
