/*
*********************************************************************************************************
*                                                    MELIS
*                                    the Easy Portable/Player Develop Kits
*                                            Spinor Driver Module
*
*                                 (c) Copyright 2006-2010, All winners Co,Ld.
*                                             All Rights Reserved
*
* File    : crc32.c
* By      : james
* Version : 1.0.0
* Date    : 2011-05-24
* Descript:
* Update  : date              author         version   notes
*           2011-05-24        james deng     1.0.0     build the file.
*********************************************************************************************************
*/

#include "crc32.h"

typedef struct tag_CRC32_DATA
{
	__u32 CRC;             /* int的大小是32位 */
	__u32 CRC_32_Tbl[256]; /* 用来保存码表 */
} CRC32_DATA_t;

__u32 calc_crc32(void *buffer, __u32 length)
{
	__u32 i, j;
	CRC32_DATA_t crc32;
	__u32 CRC32 = 0xffffffff;  /* 设置初始值 */
	crc32.CRC = 0;

	for ( i = 0; i < 256; ++i) /* 用++i以提高效率 */
	{
		crc32.CRC = i;
		for ( j = 0; j < 8 ; ++j)
		{
			if (crc32.CRC & 1)
				/* 这个循环实际上就是用"计算法"来求取CRC的校验码 */
				crc32.CRC = (crc32.CRC >> 1) ^ 0xEDB88320;
			else
				/* 0xEDB88320就是CRC-32多项表达式的值 */
				crc32.CRC >>= 1;
		}
		crc32.CRC_32_Tbl[i] = crc32.CRC;
	//	eLIBs_printf("crc32.CRC_32_Tbl[%d]=%x\n",i,crc32.CRC_32_Tbl[i]);
	}

	CRC32 = 0xffffffff; /* 设置初始值 */
    for ( i = 0; i < length; ++i)
    {
        CRC32 = crc32.CRC_32_Tbl[(CRC32^((unsigned char*)buffer)[i]) & 0xff] ^ (CRC32 >> 8);
	//	eLIBs_printf("crc[%d]=%x\n",i,CRC32);
    }

	return CRC32^0xffffffff;
}

__u32 check_sum (void *addr,   __u32 length)
{
    __u32 src_sum;
    __u32 tmp_len;
    __u32 *tmp_addr32;
    __u8  *tmp_addr08;

    src_sum = 0;
    tmp_addr32 = (__u32*)addr;
    tmp_len = length >> 4;
    length = length & 0x0f;
    while (tmp_len--)
    {
        src_sum += *tmp_addr32++;
        src_sum += *tmp_addr32++;
        src_sum += *tmp_addr32++;
        src_sum += *tmp_addr32++;
    }
	
    tmp_addr08 = (__u8 *)tmp_addr32;
    while (length--)
    {
        src_sum += *tmp_addr08++;
    }

    return src_sum;
}
