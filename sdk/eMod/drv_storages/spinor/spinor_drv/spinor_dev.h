/*
*********************************************************************************************************
*                                                    MELIS
*                                    the Easy Portable/Player Develop Kits
*                                            Spinor Driver Module
*
*                                 (c) Copyright 2006-2010, All winners Co,Ld.
*                                             All Rights Reserved
*
* File    : spinor_dev.h
* By      : james
* Version : 1.0.0
* Date    : 2011-05-24
* Descript:
* Update  : date              author         version   notes
*           2011-05-24        james deng     1.0.0     build the file.
*********************************************************************************************************
*/

#ifndef _SPINOR_DEV_H_
#define _SPINOR_DEV_H_

#include "epdk.h"


/* spinor设备数据结构 */
typedef struct __SPINOR_DEV
{
	__u8            used;
	__u32           offset;
	char            major_name[24];
	char            minor_name[24];
	__hdle          h_reg;
	__dev_blkinfo_t info;
} __spinor_dev_t;

extern __dev_devop_t spinor_dev_op;

#endif /* _SPINOR_DEV_H_ */
