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
#include  "tvd_dev_i.h"


extern void tvd_mclk_on_off(__bool para);

__tvd_mode_all_t tvd_mode_all;//所有使用模式
__tvd_mode_t tvd_mode;//当前使用模式

__s32  tvd_clk_on(void)
{
	tvd_mclk_on_off(1);
	return EPDK_OK;
}

__s32  tvd_clk_off(void)
{
	tvd_mclk_on_off(0);
	return EPDK_OK;
}

__s32  tvd_dev_init(__u32 interface, __u32 system , __u32 format,__u32 x_off,__u32 y_off )
{

	if( interface == TVD_SOURCE_CVBS )
	{
		tvd_mode.color_format		= PIXEL_YUV420;
		tvd_mode.component_seq	= YUV_SEQ_UVUV;
		if( TVD_MB_YUV420==format )
		{
			tvd_mode.store_mode	= YUV_MOD_UV_MB_COMBINED;
		}
		else
		{
			tvd_mode.store_mode	= YUV_MOD_UV_NON_MB_COMBINED;
		}
		
		tvd_mode.frame_rate = 30000;//帧率，单位Hz
		tvd_mode.frame_period = 33333;//帧长（=1/帧率，单位us）
		tvd_mode.color_space = BT601;//色彩空间
		if( TVD_MB_YUV420==format )
		{
			if(system == TVD_SOURCE_NTSC)
			{
				tvd_mode.size.width		= 704;
				tvd_mode.size.height	= 448;
			}
			if(system == TVD_SOURCE_PAL)
			{
				tvd_mode.size.width		= 704;
				tvd_mode.size.height	= 576;
			}
		}
		else
		{
			
			if(system == TVD_SOURCE_NTSC)
			{
				tvd_mode.size.width		= ((720 - (x_off<<1))>>4)<<4;
				tvd_mode.size.height	= ((480 - (y_off<<1))>>4)<<4;
			}
			if(system == TVD_SOURCE_PAL)
			{
				tvd_mode.size.width		= ((720 - (x_off<<1))>>4)<<4;
				tvd_mode.size.height	= ((576 - (y_off<<1))>>4)<<4;
			}
		}		


	}

	__log("tvd_mode.size.width:%d height:%d\n",tvd_mode.size.width,tvd_mode.size.height);
	tvd_mode_all.number = 1;
	tvd_mode_all.tvd_mode[0] = tvd_mode;

	//tvd_clk_off();
	//esKRNL_TimeDly(1);
	//tvd_clk_on();
	
	return EPDK_OK;
}

__s32  tvd_dev_exit(void)
{
	//tvd_clk_off();
	return EPDK_OK;
}

__s32 tvd_dev_set_mode(__u32 mode)
{
	return EPDK_OK;
}


