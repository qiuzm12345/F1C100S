#include "../hdmi_hal.h"
#include "../hdmi_select.h"
#include "EP952api.h"
#include "EP952Controller.h"
#include "epdk.h"


#if(HDMI_CHIP_SELECT == HDMI_TYPE_EP952)

__s32 Hdmi_hal_set_display_mode(__u8 hdmi_mode)
{
	EP_HDMI_Set_Video_Timing(hdmi_mode);
    return EPDK_OK;
}

__s32 Hdmi_hal_set_audio_para(hdmi_audio_t * audio_para)
{
	HDMI_AudFmt_t Audfmt;
	HDMI_AudFreq  Audfreq;
	
	if(audio_para->hw_intf == 1)
	{
		Audfmt = AUD_SPDIF;
	}
	else 
	{
		Audfmt = AUD_I2S;
	}
	
	if(audio_para->sample_rate == 3200)
	{
		Audfreq = AUD_SF_32000Hz;
	}
	else if(audio_para->sample_rate == 48000)
	{
		Audfreq = AUD_SF_48000Hz;
	}
	else 
	{
		Audfreq = AUD_SF_44100Hz;
	}
	
	
	EP_HDMI_Set_Audio_Fmt(AUD_I2S, AUD_SF_44100Hz);  
 	//EP_HDMI_Set_Audio_Fmt(Audfmt,Audfreq);  
    return EPDK_OK;
}

__s32 Hdmi_hal_audio_enable(__u8 mode, __u8 channel)
{
	HDMI_Tx_Mute_Disable();
    return EPDK_OK;
}

__s32 Hdmi_hal_mode_support(__u8 mode)
{
 	return EPDK_TRUE;
}

__s32 Hdmi_hal_get_HPD_status(__bool bopen)
{
		return HDMI_Tx_HTPLG();
}

__s32 Hdmi_hal_get_connection_status(void)
{
		return HDMI_Tx_HTPLG();
}

__s32 Hdmi_hal_standby_exit(void)
{
    return 0;
}

__s32 Hdmi_hal_main_task(void)
{

	EP952Controller_Task();
    return 0;
}

__s32 Hdmi_hal_init(void)
{	
	
	EP_HDMI_Set_Video_Timing(19);
	esKRNL_TimeDly(50);
	EP_HDMI_Set_Audio_Fmt(AUD_I2S, AUD_SF_48000Hz); // IIS input , 48KHz 
	EP_HDMI_Init();
    return 0;
}

__s32 Hdmi_hal_exit(void)
{
 
    return 0;
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
void delay_ms(__u32 t)
{
    volatile __u32 time;

    if(t <= 10)
    {
        //esKRNL_TimeDly(1);
        for(time = 0; time < (t*300*1000/40);time++);             //assume cpu runs at 300Mhz,10 clock one cycle
    }
    else
    {
        esKRNL_TimeDly(t /10);
    }
}
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#endif



