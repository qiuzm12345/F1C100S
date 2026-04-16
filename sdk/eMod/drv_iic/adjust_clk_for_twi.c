/*
*********************************************************************************************************
*											        eBIOS
*						            the Easy Portable/Player Develop Kits
*									           dma sub system
*
*						        (c) Copyright 2006-2008, David China
*											All	Rights Reserved
*
* File    : ajust_clk_for_twi.c
* By      : victor
* Version : V1.00
*********************************************************************************************************
*/
#include "drv_twi_i.h"

extern __krnl_event_t     *twi_opera_sem[TWI_MOD_NUM]; // twi的锁，占用了其他就得等待
extern TWI_SETTING_T   twi[TWI_MOD_NUM];//初始化和退出使用

static __s32 cb_TWI_ClockChange(__u32 cmd, __s32 bus_num)
{
	switch(cmd)
	{
		case CLK_CMD_SCLKCHG_REQ:
		{
			__u8    err;
			/*wait current op finished*/
			esKRNL_SemPend(twi_opera_sem[bus_num], 0, &err);
			return EPDK_OK;
		}

		case CLK_CMD_SCLKCHG_DONE:
		{
			/*configure frequency*/
			BSP_TWI_set_clock(bus_num, twi[bus_num].sclk_req);
			/*release sem*/
			esKRNL_SemPost(twi_opera_sem[bus_num]);
			return EPDK_OK;
		}
		default:
		{
			break;
		}
	}

	return EPDK_FAIL;
}


static  __s32 cb_TWI0_ClockChange(__u32 cmd, __s32 aux)
{
	return  cb_TWI_ClockChange(cmd, 0);
}

static  __s32 cb_TWI1_ClockChange(__u32 cmd, __s32 aux)
{
	return  cb_TWI_ClockChange(cmd, 1);
}

static  __s32 cb_TWI2_ClockChange(__u32 cmd, __s32 aux)
{
	return  cb_TWI_ClockChange(cmd, 2);
}


cb_twi_clk_change twi_clk_change[TWI_MOD_NUM] =
{
	cb_TWI0_ClockChange,
	cb_TWI1_ClockChange,
	cb_TWI2_ClockChange

};

