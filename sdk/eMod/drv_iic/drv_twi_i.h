/*
**********************************************************************************************************************
*											        Melis
*						           the Easy Portable/Player Operation System
*									           twi sub-system
*
*						         (c) Copyright 2010-2012, Steven.ZGJ.China
*											All	Rights Reserved
*
* File    : drv_twi_i.h
* By      : victor
* Version : v2.00
* Data    : 2010-11-16
* Note    :
**********************************************************************************************************************
*/
#ifndef _DRV_TWI_I_H_
#define _DRV_TWI_I_H_

#include  "dev_twi_i.h"


#define TWI_MOD_NUM   (3)

#define TWI0_IRQ_NO     (7)
#define TWI1_IRQ_NO     (8)
#define TWI2_IRQ_NO     (9)


typedef struct __DRV_TWI
{
	__u32   mod;
	__u32   used;
	__hdle  hReg[TWI_MOD_NUM];

}__drv_twi_t;


typedef __s32 (*cb_twi_clk_change)(__u32, __s32);


extern  __s32  DRV_TWI_MInit(void);
extern  __s32  DRV_TWI_MExit(void);
extern  __mp  *DRV_TWI_MOpen(__u32 mid, __u32 mod);
extern  __s32  DRV_TWI_MClose(__mp *mp);
extern  __u32  DRV_TWI_MRead(void *pdata, __u32 size, __u32 n, __mp *mp);
extern  __u32  DRV_TWI_MWrite(const void *pdata, __u32 size, __u32 n, __mp *mp);
extern  __s32  DRV_TWI_MIoctrl(__mp *mp, __u32 cmd, __s32 aux, void *pbuffer);


#endif /* _DRV_TWI_I_H_	*/
