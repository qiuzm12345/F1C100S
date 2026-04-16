/*
*********************************************************************************************************
*                                                    MELIS
*                                    the Easy Portable/Player Develop Kits
*                                               Monitor Module
*
*                                    (c) Copyright 2006-2010, kevin.z China
*                                             All Rights Reserved
*
* File    : tvd_monitor.c
* By      : vito
* Version : v1.0
* Date    : 2011-3-26 15:40
* Descript: monitor for tv;
* Update  : date                auther      ver     notes
*           2011-3-26 15:41     kevin.z     1.1     clean file.
*********************************************************************************************************
*/
#include  "disp_monitor_private.h"

static __s32 adc_prests[TVD_INPUT_CHANNEL_MAX]= 0;
static __s32 system_prests[TVD_INPUT_CHANNEL_MAX]= 0;

/*
*********************************************************************************************************
*                                   TVD MONITOR INITIALISE
*
* Description: tvd monitor initialise
*
* Arguments  : none
*
* Returns    : none
*
* Note       :
*********************************************************************************************************
*/
void tvd_monitor_init(void)
{

    return ;
}


/*
*********************************************************************************************************
*                                   TV MONITOR EXIT
*
* Description: tv monitor exit;
*
* Arguments  : none
*
* Returns    : none
*
* Note       :
*********************************************************************************************************
*/
void tvd_monitor_exit(void)
{
	return;
}


/*
*********************************************************************************************************
*                                   TV MONITOR
*
* Description: tv monitor, check if status of tv connect is changed;
*
*
* Note       :
*********************************************************************************************************
*/
void tvd_monitor(void)
{
	__s32 i = 0;
	__s32 adc_cursts[TVD_INPUT_CHANNEL_MAX] = 0;
	__s32 tvd_system[TVD_INPUT_CHANNEL_MAX] = 0;
	ES_FILE * tvdhd;
	__u32	ret  ;
    

    //try to open tvd device
	tvdhd = eLIBs_fopen("b:\\DISP\\TVD", "r+");
	if(!tvdhd)
	{
        //open tvd device failed, do nothing
	    return;
	}

	for(i=0;i<TVD_INPUT_CHANNEL_MAX;i++);
	{
		eLIBs_fioctrl(tvdhd, DRV_TVD_CMD_SET_INPUT_CHANNEL, TVD_INPUT_CHANNEL_0+i, 0);
		esKRNL_TimeDly(1);
		ret = eLIBs_fioctrl(tvdhd, DRV_TVD_CMD_GET_ADC_STATUS, 0, 0);
		if( ret != EPDK_FAIL )
		{
			adc_cursts[i] = ret&0x01 ;
			if(adc_cursts[i] != adc_prests[i])
			{
				if(adc_cursts[i] == 1)
				{
					__msg("TVD PLUGIN!!! \n");
					esKSRV_SendMsg(KMSG_USR_SYSTEM_TVD0_PLUGIN+i,KMSG_TGT_PROC_LOW);
				}
				else if(adc_cursts[i] == 0)
				{
					__msg("TVD PLUGOUT!!! \n");
					esKSRV_SendMsg(KMSG_USR_SYSTEM_TVD0_PLUGOUT+i,KMSG_TGT_PROC_LOW);
				}
				adc_prests[i] = adc_cursts[i];
			}

			tvd_system[i] = (ret>>4)&0x01;
			if(tvd_system[i] != system_prests[i])
			{
				if(tvd_system[i] == 1)
				{
					__msg("TVD SYSTEM CHANGE TO PAL !!! \n");
					esKSRV_SendMsg(KMSG_USR_SYSTEM_TVD0_SYSTEM_CHANGE+i,KMSG_TGT_PROC_LOW);
				}
				else if(tvd_system[i] == 0)
				{
					__msg("TVD SYSTEM CHANGE TO NTSC !!! \n");
					esKSRV_SendMsg(KMSG_USR_SYSTEM_TVD0_SYSTEM_CHANGE+i,KMSG_TGT_PROC_LOW);
				}
				system_prests[i] = tvd_system[i];
			}

		}
	}
    //close display device
	eLIBs_fclose(tvdhd);
}


