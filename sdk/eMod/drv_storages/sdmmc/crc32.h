/*
****************************************************************************************************
*                                               MELIS
*                               the Easy Portable/Player Develop Kits
*                                           SDMMC Driver
*
*                           (c) Copyright 2011-2014, All winners Co,Ld.
*                                       All Rights Reserved
*
* File    : crc32.h
* By      : james.deng
* Version : 1.0.0
* Date    : 2011-11-28
* Descript: the header of calculate crc32.
* Update  : <date>          <author>            <version>           <notes>
*           2011-11-28      james.deng          1.0.0               build the file.
****************************************************************************************************
*/

#ifndef __CRC32_H__
#define __CRC32_H__

#include "epdk.h"

/*
****************************************************************************************************
*                                       calc_crc32
*              
* Description: Calculate crc32.
*              
* Arguments  : buffer       : data buffer.
*              length       : buffer length.
*              
* Return     : __u32        : crc32
*              
* Notes      : 
*              
****************************************************************************************************
*/
__u32 calc_crc32(void *buffer, __u32 length);

#endif // __CRC32_H__
