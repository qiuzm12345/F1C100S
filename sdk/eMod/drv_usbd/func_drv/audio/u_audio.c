/*
*************************************************************************************
*                         			      Melis
*					         USB Audio class function driver
*
*				        (c) Copyright 2006-2011, All winners Co,Ld.
*							       All Rights Reserved
*
* File Name 	: u_audio.c
*
* Author 		: javen
*
* Description 	: audio operations
*
* History 		:
*      <author>    		<time>       	<version >    		<desc>
*       javen     	  2011-10-25           1.0          create this file
*
*************************************************************************************
*/
#include "epdk.h"

#include "usb_base_types.h"
#include "usb_config.h"
#include "usb_list.h"
#include "usb_ch9.h"
#include "udc_platform_os.h"
#include "usb_slave_interface.h"
#include "usbd_misc.h"

#include "u_audio.h"
#include "uac_i.h"

/*
*******************************************************************************
*                     u_audio_get_play_channels
*
* Description:
*    void
*
* Parameters:
*    void
*
* Return value:
*    void
*
* note:
*    void
*
*******************************************************************************
*/
u32 u_audio_get_play_channels(struct u_audio *audio)
{
    DMSG_INFO("channels: %d\n", audio->play.channels);

    return audio->play.channels;
}

/*
*******************************************************************************
*                     u_audio_get_play_rate
*
* Description:
*    void
*
* Parameters:
*    void
*
* Return value:
*    void
*
* note:
*    void
*
*******************************************************************************
*/
u32 u_audio_get_play_rate(struct u_audio *audio)
{
    DMSG_INFO("rate: %d\n", audio->control.rate[U_AUDIO_RATE_RANG - 1]);

	return audio->control.rate[U_AUDIO_RATE_RANG - 1];
}

/*
*******************************************************************************
*                     u_audio_get_volume
*
* Description:
*    void
*
* Parameters:
*    void
*
* Return value:
*    void
*
* note:
*    void
*
*******************************************************************************
*/
s32 u_audio_get_volume(struct u_audio *audio)
{
    s32 ret = 0;

    ret = eLIBs_fioctrl(audio->control.h_audio, AUDIO_DEV_CMD_GET_VOLUME, 0, (void*)AUDIO_BSP_DEV_TYPE_PLAY);
    if(ret < 0){
        DMSG_PANIC("err: get audio volume failed\n");
        ret = 0;
    }

    audio->control.volume_current = ret;

    DMSG_INFO("get_volume: %d\n", ret);

    return ret;
}

/*
*******************************************************************************
*                     u_audio_set_volume
*
* Description:
*    void
*
* Parameters:
*    void
*
* Return value:
*    void
*
* note:
*    void
*
*******************************************************************************
*/
s32 u_audio_set_volume(struct u_audio *audio, u32 volume)
{
    s32 ret = 0;

    ret = eLIBs_fioctrl(audio->control.h_audio, AUDIO_DEV_CMD_SET_VOLUME, volume, 0);
    audio->control.volume_current = ret;

    DMSG_INFO("set_volume:%d, %d\n", volume, ret);

    return 0;
}

/*
*******************************************************************************
*                     u_audio_mute
*
* Description:
*    void
*
* Parameters:
*    void
*
* Return value:
*    void
*
* note:
*    void
*
*******************************************************************************
*/
s32 u_audio_set_mute(struct u_audio *audio, u32 mute)
{
    s32 ret = 0;

    DMSG_INFO("set_mute: %d\n", mute);

    audio->control.mute_current = mute;

    return ret;
}

/*
*******************************************************************************
*                     u_audio_mute
*
* Description:
*    void
*
* Parameters:
*    void
*
* Return value:
*    void
*
* note:
*    void
*
*******************************************************************************
*/
u32 u_audio_query_mute(struct u_audio *audio)
{
    s32 mute = 0;

    audio->control.mute_current = mute;

    DMSG_INFO("query_mute: %d\n", mute);

    return mute;
}

/*
*******************************************************************************
*                     u_audio_get_sampling_frequency
*
* Description:
*    void
*
* Parameters:
*    void
*
* Return value:
*    void
*
* note:
*    void
*
*******************************************************************************
*/
u32 u_audio_get_sampling_frequency(struct u_audio *audio)
{
    __audio_dev_para_t AudioPara;
    s32 ret = 0;

    USB_OS_MEMSET(&AudioPara, 0, sizeof(__audio_dev_para_t));

    ret = eLIBs_fioctrl(audio->play.h_audio, AUDIO_DEV_CMD_GET_PARA, 0, &AudioPara);
    if(ret != EPDK_OK){
        DMSG_PANIC("err: get audio pcm data format failed\n");
        return 0;
    }

    audio->control.sampling_frequency_current = AudioPara.fs;

    DMSG_INFO("get_SampleFreq: %d\n", AudioPara.fs);

    return AudioPara.fs;
}

/*
*******************************************************************************
*                     u_audio_set_sampling_frequency
*
* Description:
*    void
*
* Parameters:
*    void
*
* Return value:
*    void
*
* note:
*    void
*
*******************************************************************************
*/
s32 u_audio_set_sampling_frequency(struct u_audio *audio, u32 SampleFreq)
{
    __audio_dev_para_t AudioPara;
    s32 ret = 0;

    DMSG_INFO("set_SampleFreq: %d\n", SampleFreq);

    USB_OS_MEMSET(&AudioPara, 0, sizeof(__audio_dev_para_t));

    ret = eLIBs_fioctrl(audio->play.h_audio, AUDIO_DEV_CMD_GET_PARA, 0, &AudioPara);
    if(ret != EPDK_OK){
        DMSG_PANIC("err: get audio pcm data format failed\n");
        return 0;
    }

    AudioPara.fs = SampleFreq;

    ret = eLIBs_fioctrl(audio->play.h_audio, AUDIO_DEV_CMD_SET_PARA, 0, &AudioPara);
    if(ret != EPDK_OK){
        DMSG_PANIC("err: set audio pcm data format failed\n");
        return 0;
    }

    audio->control.sampling_frequency_current = SampleFreq;

    return 0;
}

/*
*******************************************************************************
*                     u_audio_start
*
* Description:
*    void
*
* Parameters:
*    void
*
* Return value:
*    void
*
* note:
*    void
*
*******************************************************************************
*/
s32 u_audio_start(struct u_audio *audio)
{
    s32 ret = 0;
    __audio_dev_para_t AudioPara;

    /* set audio pcm data format */
    USB_OS_MEMSET(&AudioPara, 0, sizeof(__audio_dev_para_t));

    AudioPara.chn = audio->play.channels;
    AudioPara.bps = audio->control.width[1];
    AudioPara.fs  = audio->control.rate[5];

    ret = eLIBs_fioctrl(audio->play.h_audio, AUDIO_DEV_CMD_SET_PARA, 0, &AudioPara);
    if(ret != EPDK_OK){
        DMSG_PANIC("err: set audio pcm data format failed\n");
        return -1;
    }

    //解决播放usb audio后无法播放音乐
    ///* register audio play user mode */
    //ret = eLIBs_fioctrl(audio->play.h_audio, AUDIO_DEV_CMD_REG_USERMODE, AUDIO_PLAY_USR_MASTER, 0);
    //if(ret != EPDK_OK){
    //    DMSG_PANIC("err: register audio play user mode failed\n");
    //    return -1;
    //}

    esKRNL_TimeDly(5);

    /* mute */
    ret = u_audio_set_volume(audio, 0);
    if(ret != EPDK_OK){
        DMSG_PANIC("err: set mute failed\n");
        return -1;
    }

    /* start audio play */
    ret = eLIBs_fioctrl(audio->play.h_audio, AUDIO_DEV_CMD_START, 0, 0);
    if(ret != EPDK_OK){
        DMSG_PANIC("err: start audio play failed\n");
        return -1;
    }

    u_audio_query_mute(audio);
    u_audio_get_volume(audio);
    u_audio_get_sampling_frequency(audio);

    return 0;
}

/*
*******************************************************************************
*                     u_audio_stop
*
* Description:
*    void
*
* Parameters:
*    void
*
* Return value:
*    void
*
* note:
*    void
*
*******************************************************************************
*/
s32 u_audio_stop(struct u_audio *audio)
{
    s32 ret = 0;

    /* mute */
    ret = eLIBs_fioctrl(audio->control.h_audio, AUDIO_DEV_CMD_SET_VOLUME, 0, 0);
    if(ret != EPDK_OK){
        DMSG_PANIC("err: set mute failed\n");
        return -1;
    }

    /* stop audio play */
    ret = eLIBs_fioctrl(audio->play.h_audio, AUDIO_DEV_CMD_STOP, 0, 0);
    if(ret != EPDK_OK){
        DMSG_PANIC("err: stop audio play failed\n");
        return -1;
    }

    return 0;
}

/*
*******************************************************************************
*                     u_audio_pause
*
* Description:
*    void
*
* Parameters:
*    void
*
* Return value:
*    void
*
* note:
*    void
*
*******************************************************************************
*/
s32 u_audio_pause(struct u_audio *audio)
{
    s32 ret = 0;

    ret = eLIBs_fioctrl(audio->play.h_audio, AUDIO_DEV_CMD_PAUSE, 0, 0);
    if(ret != EPDK_OK){
        DMSG_PANIC("err: audio pause failed\n");
        return -1;
    }

    return 0;
}

/*
*******************************************************************************
*                     u_audio_continue
*
* Description:
*    void
*
* Parameters:
*    void
*
* Return value:
*    void
*
* note:
*    void
*
*******************************************************************************
*/
s32 u_audio_continue(struct u_audio *audio)
{
    s32 ret = 0;

    ret = eLIBs_fioctrl(audio->play.h_audio, AUDIO_DEV_CMD_CONTINUE, 0, 0);
    if(ret != EPDK_OK){
        DMSG_PANIC("err: audio pause failed\n");
        return -1;
    }

    return 0;
}

/*
*******************************************************************************
*                     u_audio_play
*
* Description:
*    void
*
* Parameters:
*    void
*
* Return value:
*    void
*
* note:
*    void
*
*******************************************************************************
*/
s32 u_audio_play(struct u_audio *audio, void *buffer, u32 buffer_size)
{
    u32 play        = 0;
    u32 left_len    = 0;
    u32 offset_len  = 0;
    u8 *temp_buffer = (u8 *)buffer;

    left_len = buffer_size;
    offset_len = 0;
    while(left_len){
        play = eLIBs_fwrite((temp_buffer + offset_len), 1, left_len, audio->play.h_audio);
        if((play > left_len) || (play == 0 && left_len)){
            DMSG_PANIC("err: write data to audio failed, play(%d), left_len(%d)\n", play, left_len);
            break;
        }

        offset_len += play;
        left_len -= play;
    }

    return 0;
}

/*
*******************************************************************************
*                     u_audio_init
*
* Description:
*    void
*
* Parameters:
*    void
*
* Return value:
*    void
*
* note:
*    void
*
*******************************************************************************
*/
s32 u_audio_init(struct u_audio *audio)
{
    s32 ret = 0;

    audio->play.h_audio = eLIBs_fopen("b:\\AUDIO\\PLAY", "r+");
    if(audio->play.h_audio == NULL){
        DMSG_PANIC("err: open audio play failed\n");
        ret = -1;
        goto err1;
    }

    audio->play.channels = 2;

    audio->control.h_audio = eLIBs_fopen("b:\\AUDIO\\CTRL", "r+");
    if(audio->control.h_audio == NULL){
        DMSG_PANIC("err: open audio control failed\n");
        ret = -1;
        goto err2;
    }

    audio->control.rate[0] = (8  * 1000);
    audio->control.rate[1] = (12 * 1000);
    audio->control.rate[2] = (16 * 1000);
    audio->control.rate[3] = (24 * 1000);
    audio->control.rate[4] = (32 * 1000);
//    audio->control.rate[5] = (48 * 1000);
    audio->control.rate[5] = 44100;

    audio->control.width[0] = 8;
    audio->control.width[1] = 16;
    audio->control.width[2] = 24;

    audio->control.volume_max           = AUDIO_DEVICE_VOLUME_MAX;
    audio->control.volume_min           = AUDIO_DEVICE_VOLUME_MIN;
    audio->control.volume_current       = 0;
    audio->control.volume_resolution    = 1;

    audio->control.sampling_frequency_max = audio->control.rate[5];
    audio->control.sampling_frequency_min = audio->control.rate[0];
    audio->control.sampling_frequency_current = 0;
    audio->control.sampling_frequency_resolution = 8;

    ret = u_audio_start(audio);
    if(ret != 0){
        DMSG_PANIC("err: u_audio_start failed\n");
        ret = -1;
        goto err3;
    }

    return 0;

err3:
    eLIBs_fclose(audio->control.h_audio);

err2:
    eLIBs_fclose(audio->play.h_audio);

err1:

    return ret;
}

/*
*******************************************************************************
*                     u_audio_exit
*
* Description:
*    void
*
* Parameters:
*    void
*
* Return value:
*    void
*
* note:
*    void
*
*******************************************************************************
*/
s32 u_audio_exit(struct u_audio *audio)
{
    u_audio_stop(audio);

    eLIBs_fclose(audio->control.h_audio);
    eLIBs_fclose(audio->play.h_audio);

    audio->control.h_audio = NULL;
    audio->play.h_audio = NULL;

    return 0;
}


