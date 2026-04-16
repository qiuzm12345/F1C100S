/*
**********************************************************************************************************************
*											        Melis
*						           the Easy Portable/Player Operation System
*									           twi sub-system
*
*						         (c) Copyright 2010-2012, Steven.ZGJ.China
*											All	Rights Reserved
*
* File    : drv_spi_i.h
* By      : victor
* Version : v2.00
* Data    : 2010-12-13
* Note    :
**********************************************************************************************************************
*/
#ifndef _DRV_SPI_I_H_
#define _DRV_SPI_I_H_

#include  "dev_spi_i.h"

#define SPI_MOD_NUM   (2)

#define SPI0_IRQ_NUM           (10)//spi-0模块中断号
#define SPI1_IRQ_NUM           (11)//spi-1模块中断号


/* twi dev 的hdle */
typedef struct __dev_spi
{
	__u32 used;
	__s32 bus_num;

	__u32 cs_bitmap; /* 0x00,NONE; 0x01,cs0;0x02,cs1;0x3,cs0&cs1*/
}__spi_dev_t;


typedef struct __DRV_SPI
{
	__u32   mod;
	__u32   used;
	__u32	busy_cnt ;
	__hdle  hReg[SPI_MOD_NUM];

	__spi_dev_t spi_bus[SPI_MOD_NUM]; //spi总线设备句柄

}__drv_spi_t;


typedef __s32 (*cb_spi_clk_change)(__u32, __s32);


extern  __s32  DRV_SPI_MInit(void);
extern  __s32  DRV_SPI_MExit(void);
extern  __mp  *DRV_SPI_MOpen(__u32 mid, __u32 mod);
extern  __s32  DRV_SPI_MClose(__mp *mp);
extern  __u32  DRV_SPI_MRead(void *pdata, __u32 size, __u32 n, __mp *mp);
extern  __u32  DRV_SPI_MWrite(const void *pdata, __u32 size, __u32 n, __mp *mp);
extern  __s32  DRV_SPI_MIoctrl(__mp *mp, __u32 cmd, __s32 aux, void *pbuffer);


#endif /* _DRV_SPI_I_H_	*/
