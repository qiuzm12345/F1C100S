/*
*********************************************************************************************************
*                                                    MELIS
*                                    the Easy Portable/Player Develop Kits
*                                               Monitor Module
*
*                                    (c) Copyright 2006-2010, kevin.z China
*                                             All Rights Reserved
*
* File    : tv_monitor.c
* By      : vito
* Version : v1.0
* Date    : 2011-3-26 15:40
* Descript: monitor for tv;
* Update  : date                auther      ver     notes
*           2011-3-26 15:41     kevin.z     1.1     clean file.
*********************************************************************************************************
*/
#include  "disp_monitor_private.h"

static __s32 dac_prests= 0;

//以下定义用于DAC状态检测过滤
static __s32 g_dac_recent_sts[10]={0};
static __s32 g_dac_cur_cnt = 0;
static __s32 g_dac_check_cnt = 10;



/*
*********************************************************************************************************
*                                   TV MONITOR INITIALISE
*
* Description: tv monitor initialise
*
* Arguments  : none
*
* Returns    : none
*
* Note       :
*********************************************************************************************************
*/
void tv_monitor_init(void)
{
    eLIBs_memset(g_dac_recent_sts, 0, sizeof(g_dac_recent_sts));
    g_dac_cur_cnt = 0;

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
void tv_monitor_exit(void)
{
	return;
}


/*
*********************************************************************************************************
*                                   TV MONITOR
*
* Description: tv monitor, check if status of tv connect is changed;
*
* Arguments  : none
*
* Returns    : none
*
* Note       :
*********************************************************************************************************
*/
void tv_monitor(void)
{
	__u32 arg[3];
	__disp_output_type_t tv_output_type;
	__disp_tv_mode_t tv_mode;
	__disp_tv_dac_source dac_src[4];
	__s32 i = 0;
	__s32 dac_cursts = 0;
	ES_FILE * disphd;
    

    //try to open display device
	disphd = eLIBs_fopen("b:\\DISP\\DISPLAY", "r+");
	if(!disphd)
	{
        //open display device failed, do nothing
	    return;
	}

    //get output type of display
	tv_output_type = (__disp_output_type_t )eLIBs_fioctrl(disphd, DISP_CMD_GET_OUTPUT_TYPE, 0, 0);
	if(tv_output_type == DISP_OUTPUT_TYPE_TV)
	{
		tv_mode = (__disp_tv_mode_t)eLIBs_fioctrl(disphd, DISP_CMD_TV_GET_MODE, 0, 0);
		for(i = 0; i < 4; i++)
		{
			arg[0] = i;
			dac_src[i] = (__disp_tv_dac_source)eLIBs_fioctrl(disphd, DISP_CMD_TV_GET_DAC_SOURCE, 0, (void*)arg);
		}
		switch(tv_mode)
		{
			case DISP_TV_MOD_NTSC:
			case DISP_TV_MOD_PAL:
			case DISP_TV_MOD_PAL_M:
			case DISP_TV_MOD_PAL_NC:
			{
				for(i = 0; i < 4; i++)
				{
					if(dac_src[i] == DISP_TV_DAC_SRC_COMPOSITE)
					{
						arg[0] = i;
						dac_cursts = eLIBs_fioctrl(disphd, DISP_CMD_TV_GET_DAC_STATUS, 0 , (void*)arg );
                        
                        if(g_dac_cur_cnt < g_dac_check_cnt)//还没检测完，需检测g_dac_check_cnt次
                        {
                           g_dac_recent_sts[g_dac_cur_cnt++] = dac_cursts;
                           continue;
                        }
                        else
                        {
                            __s32 j;

                            for(j = 0 ; j < g_dac_check_cnt ; j++)
                            {
                                if(g_dac_recent_sts[0] != g_dac_recent_sts[j])
                                {
                                    __msg("g_dac_recent_sts[0] != g_dac_recent_sts[%d]", j);
                                    break;
                                }
                            }
                            if(j < g_dac_check_cnt)//抛弃当前检测结果
                            {
                                eLIBs_memset(g_dac_recent_sts, 0, sizeof(g_dac_recent_sts));
                                g_dac_cur_cnt = 0;
                                continue;
                            }
                            else
                            {
                                dac_cursts = g_dac_recent_sts[0];
                                eLIBs_memset(g_dac_recent_sts, 0, sizeof(g_dac_recent_sts));
                                g_dac_cur_cnt = 0;
                            }
                        }
                        __msg("i= %d, dac_cursts=%d\n", i, dac_cursts);
						if(dac_cursts != dac_prests)
						{
							if(dac_cursts == 1)
							{
								__msg("TV CVBS PLUGIN!!! \n");
								esKSRV_SendMsg(KMSG_USR_SYSTEM_TVDAC_PLUGIN,KMSG_TGT_PROC_LOW);
							}
							else if(dac_cursts == 0)
							{
								__msg("TV CVBS PLUGOUT!!! \n");
								esKSRV_SendMsg(KMSG_USR_SYSTEM_TVDAC_PLUGOUT,KMSG_TGT_PROC_LOW);
							}
							dac_prests = dac_cursts;
						}
					}
				}
			}
			break;

			case DISP_TV_MOD_480I:
			case DISP_TV_MOD_576I:
			case DISP_TV_MOD_480P:
			case DISP_TV_MOD_576P:
			case DISP_TV_MOD_720P_50HZ:
			case DISP_TV_MOD_720P_60HZ:
			case DISP_TV_MOD_1080I_50HZ:
			case DISP_TV_MOD_1080I_60HZ:
			case DISP_TV_MOD_1080P_50HZ:
			case DISP_TV_MOD_1080P_60HZ:
			{
				for(i = 0; i < 4; i++)
				{
					if(dac_src[i] == DISP_TV_DAC_SRC_Y)
					{
						arg[0] = i;
						dac_cursts = eLIBs_fioctrl(disphd, DISP_CMD_TV_GET_DAC_STATUS, 0 , (void*)arg );

						if(dac_cursts != dac_prests)
						{
							if(dac_cursts == 1)
							{
								__inf("TV YPbPr PLUGIN!!! \n");
								esKSRV_SendMsg(KMSG_USR_SYSTEM_TVDAC_PLUGIN,KMSG_TGT_PROC_LOW);
							}
							else if(dac_cursts == 0)
							{
								__inf("TV YPbPr PLUGOUT!!! \n");
								esKSRV_SendMsg(KMSG_USR_SYSTEM_TVDAC_PLUGOUT,KMSG_TGT_PROC_LOW);
							}
							dac_prests = dac_cursts;
						}
					}
				}
			}
			break;

			case DISP_TV_MOD_NTSC_SVIDEO:
			case DISP_TV_MOD_PAL_SVIDEO:
			case DISP_TV_MOD_PAL_M_SVIDEO:
			case DISP_TV_MOD_PAL_NC_SVIDEO:
			{
				for(i = 0; i < 4; i++)
				{
					if(dac_src[i] == DISP_TV_DAC_SRC_LUMA)
					{
						arg[0] = i;
						dac_cursts = eLIBs_fioctrl(disphd, DISP_CMD_TV_GET_DAC_STATUS, 0 , (void*)arg );

						if(dac_cursts != dac_prests)
						{
							if(dac_cursts == 1)
							{
								__inf("TV SVIDEO PLUGIN!!! \n");
								esKSRV_SendMsg(KMSG_USR_SYSTEM_TVDAC_PLUGIN,KMSG_TGT_PROC_LOW);
							}
							else if(dac_cursts == 0)
							{
								__inf("TV SVIDEO PLUGOUT!!! \n");
								esKSRV_SendMsg(KMSG_USR_SYSTEM_TVDAC_PLUGOUT,KMSG_TGT_PROC_LOW);
							}
							dac_prests = dac_cursts;
						}
					}
				}
			}
			break;

			default:
				break;
		}
	}

    //close display device
	eLIBs_fclose(disphd);
}


