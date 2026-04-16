/*
*********************************************************************************************************
*                                                    MELIS
*                                    the Easy Portable/Player Develop Kits
*                                            Spinor Driver Module
*
*                                 (c) Copyright 2006-2010, All winners Co,Ld.
*                                             All Rights Reserved
*
* File    : crc32.h
* By      : james
* Version : 1.0.0
* Date    : 2011-05-24
* Descript:
* Update  : date              author         version   notes
*           2011-05-24        james deng     1.0.0     build the file.
*********************************************************************************************************
*/

#ifndef _CRC32_H_
#define _CRC32_H_

#include "epdk.h"


extern  __u32 calc_crc32(void *buffer, __u32 length);
extern  __u32 check_sum (void *addr,   __u32 length);

#endif /* _CRC32_H_ */
