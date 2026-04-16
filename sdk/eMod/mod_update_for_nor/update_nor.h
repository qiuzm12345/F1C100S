/*
*********************************************************************************************************
*                                                    MELIS
*                                    the Easy Portable/Player Develop Kits
*                                                 eBoot Module
*
*                                 (c) Copyright 2006-2010, All winners Co,Ld.
*                                             All Rights Reserved
*
* File    : update_nor.h
* By      : james
* Version : 1.0.0
* Date    : 2011-08-23
* Descript: 
* Update  : date              author         version   notes
*           2011-08-23        james deng     1.0.0     build the file.
*********************************************************************************************************
*/

#ifndef _UPDATE_NOR_
#define _UPDATE_NOR_

#include "typedef.h"

#define     UPDATE_BURN_STEP   (16) //add by hot.lee

typedef struct __fw_update_info
{
	char *data;
	__u32 len;          // unit by 512
	__u32 burn_prog;
	__u32 verify_value;//校验值
	__s32 burn_ok;//是否校验OK的标志
} __update_info_t;

extern  __s32 UPDATE_MInit  (void);
extern  __s32 UPDATE_MExit  (void);
extern  __mp* UPDATE_MOpen  (__u32 mid, __u32 mode);
extern  __s32 UPDATE_MClose (__mp *mp);
extern  __u32 UPDATE_MRead  (void *pdata, __u32 size, __u32 n, __mp *mp);
extern  __u32 UPDATE_MWrite (const void *pdata, __u32 size, __u32 n, __mp *mp);
extern  __s32 UPDATE_MIoctrl(__mp *mp, __u32 cmd, __s32 aux, void *pbuffer);

#endif /* _UPDATE_NOR_ */
