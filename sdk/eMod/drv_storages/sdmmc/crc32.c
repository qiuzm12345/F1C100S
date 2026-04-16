/*
****************************************************************************************************
*                                               MELIS
*                               the Easy Portable/Player Develop Kits
*                                           SDMMC Driver
*
*                           (c) Copyright 2011-2014, All winners Co,Ld.
*                                       All Rights Reserved
*
* File    : crc32.c
* By      : james.deng
* Version : 1.0.0
* Date    : 2011-11-28
* Descript: the implement of calculate crc32.
* Update  : <date>          <author>            <version>           <notes>
*           2011-11-28      james.deng          1.0.0               build the file.
****************************************************************************************************
*/

#include "crc32.h"

typedef struct tag_CRC32_DATA
{
    __u32 CRC;                          // int的大小是32位
    __u32 CRC_32_Tbl[256];              // 用来保存码表
} CRC32_DATA_t;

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
__u32 calc_crc32(void *buffer, __u32 length)
{
    __u32        i, j;
    CRC32_DATA_t crc32;
    __u32        CRC32 = 0xffffffff;
    
    for (i = 0; i < 256; ++i)
    {
        crc32.CRC = i;
        for (j = 0; j < 8 ; ++j)
        {
            // 这个循环实际上就是用"计算法"来求取CRC的校验码
            // 0xEDB88320就是CRC-32多项表达式的值
            if (crc32.CRC & 1)
            {
                crc32.CRC = (crc32.CRC >> 1) ^ 0xEDB88320;
            }
            else
            {
                crc32.CRC >>= 1;
            }
        }
        
        crc32.CRC_32_Tbl[i] = crc32.CRC;
    }
    
    // 设置初始值
    CRC32 = 0xffffffff;
    for (i = 0; i < length; ++i)
    {
        CRC32 = crc32.CRC_32_Tbl[(CRC32 ^ ((unsigned char *)buffer)[i]) & 0xff] ^ (CRC32 >> 8);
    }
    
    return CRC32 ^ 0xffffffff;
}
