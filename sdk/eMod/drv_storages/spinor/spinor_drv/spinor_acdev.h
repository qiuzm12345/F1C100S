/*
*********************************************************************************************************
*                                                    MELIS
*                                    the Easy Portable/Player Develop Kits
*                                            Spinor Driver Module
*
*                                 (c) Copyright 2006-2010, All winners Co,Ld.
*                                             All Rights Reserved
*
* File    : spinor_acdev.h
* By      : james
* Version : 1.0.0
* Date    : 2011-05-24
* Descript:
* Update  : date              author         version   notes
*           2011-05-24        james deng     1.0.0     build the file.
*********************************************************************************************************
*/

#ifndef _SPINOR_ACDEV_H_
#define _SPINOR_ACDEV_H_

#include "epdk.h"


typedef struct __SPINOR_ACDEV
{
	__u8 used;
} __spinor_acdev_t;

extern __dev_devop_t spinor_acdev_op;

#endif /* _SPINOR_ACDEV_H_ */
