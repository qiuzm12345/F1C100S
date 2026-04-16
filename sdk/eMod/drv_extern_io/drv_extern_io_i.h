/*
*********************************************************************************************************
*											        ePDK
*						            the Easy Portable/Player Develop Kits
*									          ir keyboard driver
*
*						        (c) Copyright 2006-2007, Steven.ZGJ China
*											All	Rights Reserved
*
* File    : drv_irkey_i.h
* By      : jerry
* Version : V1.00
*********************************************************************************************************
*/
#ifndef	_DRV_KEY_I_H_
#define	_DRV_KEY_I_H_

#include "epdk.h"



typedef struct drv_extern_io
{
    __u8		mid;
    __u8		used;
    __hdle		regHdle;
}__drv_extern_io;

extern __s32 drv_extern_io_mInit(void);
extern __s32 drv_extern_io_mExit(void);
extern __mp* drv_extern_io_mOpen(__u32 mid, __u32 mode);
extern __s32 drv_extern_io_mClose(__mp *mp);
extern __u32 drv_extern_io_mRead(void *pdata, __u32 size, __u32 n, __mp *mp);
extern __u32 drv_extern_io_mWrite(const void *pdata, __u32 size, __u32 n, __mp *mp);
extern __s32 drv_extern_io_mIoctrl(__mp *mp, __u32 cmd, __s32 aux, void *pbuffer);



#endif	/* _DRV_IRKEY0_I_H_ */
