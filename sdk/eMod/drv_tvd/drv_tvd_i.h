/*
*********************************************************************************************************
*                                                    MELIS
*                                    the Easy Portable/Player Develop Kits
*                                                 TVD Driver
*
*                                    (c) Copyright 2012-2016, Kingvan.Tong China
*                                             All Rights Reserved
*
* File    : drv_tvd.h
* By      : Kingvan
* Version : v1.0
* Date    : 2012-9-27
* Descript:
* Update  : date                auther         ver     notes
*           2012-9-27 11:09:13  Kingvan.Tong   2.0     build the file.
*********************************************************************************************************
*/
#ifndef  __DRV_TVD_I_H__
#define  __DRV_TVD_I_H__


#include "epdk.h"
#include "tvd_inc.h"

typedef struct tag_TVD_DRV
{
	__u32           mid;
	__u32           used;               //表示向drv注册了多少个设备节点
	__hdle          hReg_TvdDevHdl;     //hReg;   //tvd_dev_hdl
	__dev_devop_t   tvd_dev_entry;
}__tvd_drv_t;


extern __s32   DRV_TVD_MInit(void);
extern __s32   DRV_TVD_MExit(void);
extern __mp*   DRV_TVD_MOpen(__u32 mid, __u32 mode);
extern __s32   DRV_TVD_MClose(__mp *mp);
extern __u32   DRV_TVD_MRead(void *pdata, __u32 size, __u32 n, __mp *mp);
extern __u32   DRV_TVD_MWrite(const void *pdata, __u32 size, __u32 n, __mp *mp);
extern __s32   DRV_TVD_MIoctrl(__mp *mp, __u32 cmd, __s32 aux, void *pbuffer);

#endif /*__DRV_TVD_I_H__*/


