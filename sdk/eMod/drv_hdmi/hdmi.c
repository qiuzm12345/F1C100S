#include "drv_hdmi_i.h"
//#include "anx7150\ANX7150_Sys7150.h"
#include "it66121\hdmitx_drv.h"

typedef struct
{
	__bool bopen;
	__disp_tv_mode_t mode;
}hdmi_info_t;
static hdmi_info_t ghdmi;

static __krnl_event_t *run_sem = NULL;
static __u8 HDMI_task;

__s32 Hdmi_set_display_mode(__disp_tv_mode_t mode)
{
	__u8 hdmi_mode;

__msg("---------Hdmi_set_display_mode----------\n");
	
	switch(mode)
	{
	case DISP_TV_MOD_480I:
		hdmi_mode = IT66121_V720x480i_60Hz_4x3;
		break;
		
	case DISP_TV_MOD_576I:
		hdmi_mode = IT66121_V720x576i_50Hz_4x3;
		break;
		
	case DISP_TV_MOD_480P:
		hdmi_mode = IT66121_V720x480p_60Hz_4x3;
		break;
		
	case DISP_TV_MOD_576P:
		hdmi_mode = IT66121_V720x576p_50Hz_4x3;
		break;  
		
	case DISP_TV_MOD_720P_50HZ:
		hdmi_mode = IT66121_V1280x720p_50Hz;
		break;
		
	case DISP_TV_MOD_720P_60HZ:
		hdmi_mode = IT66121_V1280x720p_60Hz;
		break;
		
	case DISP_TV_MOD_1080I_50HZ:
		hdmi_mode = IT66121_V1920x1080i_50Hz;
		break;
		
	case DISP_TV_MOD_1080I_60HZ:
		hdmi_mode = IT66121_V1920x1080i_60Hz;
		break;         
		
	case DISP_TV_MOD_1080P_24HZ:
		hdmi_mode = IT66121_V1920x1080p_24Hz;
		break;    
		
	case DISP_TV_MOD_1080P_50HZ:
		hdmi_mode = IT66121_V1920x1080p_50Hz;
		break;
		
	case DISP_TV_MOD_1080P_60HZ:
		hdmi_mode = IT66121_V1920x1080p_60Hz;
		break;  
		
	default:
		hdmi_mode = IT66121_V1280x720p_50Hz;
		break;
	}

	ghdmi.mode = mode;
	return Hdmi_hal_set_display_mode(hdmi_mode);
}

__s32 Hdmi_mode_support(__u8 mode)
{
	return Hdmi_hal_mode_support(mode);
}

__s32 Hdmi_get_HPD_status(void)
{
	return Hdmi_hal_get_HPD_status(ghdmi.bopen);
}

__s32 Hdmi_open(void)
{

	__msg("---------Hdmi_open----------ghdmi.bopen = %d\n", ghdmi.bopen);

	if(ghdmi.bopen == 0)
	{
		ghdmi.bopen = 1;	// should set this value before post semphore	
		esKRNL_SemPost(run_sem);
	}

	return 0;
}

__s32 Hdmi_close(void)
{
	//Set_IIS_CH_En(0);	
	Hdmi_hal_standby_exit(); 
	ghdmi.bopen = 0;

	return 0;
}

__s32 Hdmi_audio_enable(__u8 mode, __u8 channel)
{
	return Hdmi_hal_audio_enable(mode, channel);
}

__s32 Hdmi_set_audio_para(hdmi_audio_t * audio_para)
{
	return Hdmi_hal_set_audio_para(audio_para);
}

void Hdmi_run_thread(void *parg)
{
	while (1)
	{
		if(esKRNL_TDelReq(EXEC_prioself) == OS_TASK_DEL_REQ)
		{
			esKRNL_TDel(EXEC_prioself);
			return ;
		}

__msg("-----------Hdmi_run_thread------ghdmi.bopen = %d\n", ghdmi.bopen);
		if(ghdmi.bopen == 0)
		{
			__u8   err;
			esKRNL_SemPend(run_sem,0,&err);
		}

		Hdmi_hal_main_task();

		if(Hdmi_hal_get_connection_status() == 1)	//in connection state, delay for a long time		
		{
			delay_ms(200);
		}
		else
		{
			delay_ms(30);   
		}
	}
}

__s32 Hdmi_init(void)
{	
	memset(&ghdmi, 0, sizeof(hdmi_info_t));

	run_sem = esKRNL_SemCreate(0);

__msg("----statr create HDMI thread-----\n");	
	HDMI_task = esKRNL_TCreate(Hdmi_run_thread, (void*)0, 0x10000, KRNL_priolevel1);

	Hdmi_hal_init();
	
	return 0;
}

__s32 Hdmi_exit(void)
{
	__u8 err;

	Hdmi_hal_exit();

	while(1)
	{
		if(esKRNL_TDelReq(HDMI_task) == OS_TASK_NOT_EXIST)
		{
			break;
		}
		esKRNL_TimeDly(3);
	}

	esKRNL_SemDel(run_sem,OS_DEL_ALWAYS,&err);
	HDMI_task = 0;
	
	return 0;
}


