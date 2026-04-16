/*
*********************************************************************************************************
*											        eMOD
*						            the Easy Portable/Player Develop Kits
*									         mod_cacti sub-system 
*
*						        	(c) Copyright 2010-2011, Kingvan.Tong, China
*											 All Rights Reserved
*
* File    : mod_cacti.h
* By      : Kingvan.Tong
* Version : V1.00
* time    : 2014-07-09
*********************************************************************************************************
*/

#ifndef __MOD_CACTI_H__
#define __MOD_CACTI_H__

#include "cacti_private.h"

typedef struct MOD_CACTI
{
    __u32           mid;
    __u8            used;
}mod_cacti_t;

extern mod_cacti_t   cacti;

extern __s32 CACTI_MInit(void);
extern __s32 CACTI_MExit(void);
extern __mp* CACTI_MOpen(__u32 mid, __u32 mode);
extern __s32 CACTI_MClose(__mp *mp);
extern __u32 CACTI_MRead(void *pdata, __u32 size, __u32 n, __mp *mp);
extern __u32 CACTI_MWrite(const void *pdata, __u32 size, __u32 n, __mp *mp);
extern __s32 CACTI_MIoctrl(__mp *mp, __u32 cmd, __s32 aux, void *pbuffer);

#endif  /* __MOD_CACTI_H__ */


