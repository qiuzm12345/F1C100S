/*
*********************************************************************************************************
*										        eBIOS
*						            the Easy Portable/Player Develop Kits
*									           dma sub system
*
*						        (c) Copyright 2006-2008, David China
*											All	Rights Reserved
*
* File    : ajust_clk_for_spi.c
* By      : victor
* Version : V1.00
* Date    : 2010-12-13
* History :
*********************************************************************************************************
*/
#include "drv_spi_i.h"

extern __krnl_event_t     *spi_opera_sem[SPI_MOD_NUM]; // SPI的锁，占用了其他就得等待

static __s32 cb_SPI_ClockChange(__u32 cmd, __s32 bus_num)
{
	switch(cmd)
	{
		case CLK_CMD_SCLKCHG_REQ:
		{
			__u8    err;
			/*wait current op finished*/
			esKRNL_SemPend(spi_opera_sem[bus_num], 0, &err);
			return EPDK_OK;
		}
		case CLK_CMD_SCLKCHG_DONE:
		{
			/*configure frequency*/
			/*do nothing，change frequency every transfer*/
			/*release sem*/
			esKRNL_SemPost(spi_opera_sem[bus_num]);
			return EPDK_OK;
		}
		default:
		{
			break;
		}
	}

	return EPDK_FAIL;
}


static  __s32 cb_SPI0_ClockChange(__u32 cmd, __s32 aux)
{
	return  cb_SPI_ClockChange(cmd, 0);
}

static  __s32 cb_SPI1_ClockChange(__u32 cmd, __s32 aux)
{
	return  cb_SPI_ClockChange(cmd, 1);
}


cb_spi_clk_change spi_clk_change[SPI_MOD_NUM] =
{
	cb_SPI0_ClockChange,
	cb_SPI1_ClockChange
};

