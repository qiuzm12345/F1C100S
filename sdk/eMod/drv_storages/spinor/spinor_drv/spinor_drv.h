/*
*********************************************************************************************************
*                                                    MELIS
*                                    the Easy Portable/Player Develop Kits
*                                            Spinor Driver Module
*
*                                 (c) Copyright 2006-2010, All winners Co,Ld.
*                                             All Rights Reserved
*
* File    : spinor_drv.h
* By      : james
* Version : 1.0.0
* Date    : 2011-05-24
* Descript:
* Update  : date              author         version   notes
*           2011-05-24        james deng     1.0.0     build the file.
*********************************************************************************************************
*/

#ifndef _SPINOR_DRV_H_
#define _SPINOR_DRV_H_

#include "epdk.h"


/* spinor驱动数据结构 */
typedef struct __SPINOR_DRV
{
	__u8  mid;
	__u8  busy;
	__u32 used;
} __spinor_drv_t;

extern __s32 spinor_drv_init(void);
extern __s32 spinor_drv_exit(void);
extern __mp* spinor_drv_open(__u32 mid, __u32 mode);
extern __s32 spinor_drv_close(__mp *mp);
extern __u32 spinor_drv_read(void *pdata, __u32 size, __u32 n, __mp *mp);
extern __u32 spinor_drv_write(const void *pdata, __u32 size, __u32 n, __mp *mp);
extern __s32 spinor_drv_ioctrl(__mp *mp, __u32 cmd, __s32 aux, void *pbuffer);

#endif /* _SPINOR_DRV_H_ */
