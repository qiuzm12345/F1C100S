/*
*********************************************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*                                             audio driver Module
*
*                                    (c) Copyright 2008-2009, kevin China
*                                             All Rights Reserved
*
* File    : audio_iis.c
* By      : kevin
* Version : V1.0
* Date    : 2009-4-5 8:13
*********************************************************************************************************
*/
#include  "audio_bsp_i.h"

static ES_FILE  *hHdmiHdl = 0;
static __s32    iis_volume = 0;

extern __audio_physic_layer_t  *g_pAudioPhyDev;



/*
*********************************************************************************************************
*                               IIS MODULE INIT
*
*Description: iis module init.
*
*Arguments  : none;
*
*Return     : result;
*               EPDK_OK,    iis module init successed;
*               EPDK_FAIL,  iis module init failed;
*********************************************************************************************************
*/
__s32 IIS_MInit(void)
{

	__msg("IIS_MInit\n");
#if 0
    hHdmiHdl = eLIBs_fopen("B:\\BUS\\HDMI", "r+");
    if(!hHdmiHdl)
    {
        __wrn("faile to open hdmi device\n");
        return EPDK_FAIL;
    }
#endif

    //init iis hardware
    if(EBASE_TRUE != BSP_IIS_Init())
    {
        __wrn("Init iis hardware failed!\n");
        return EPDK_FAIL;
    }

    return EPDK_OK;
}


/*
*********************************************************************************************************
*                               IIS MODULE EXIT
*
*Description: iis module exit.
*
*Arguments  : none;
*
*Return     : result;
*               EPDK_OK,    iis module exit successed;
*               EPDK_FAIL,  iis module exit failed;
*********************************************************************************************************
*/
__s32 IIS_MExit(void)
{


    //exit iis hw
    BSP_IIS_Exit();

    if(hHdmiHdl)
    {
        //send message to hdmi driver that iis is exit
        //eLIBs_fioctrl(hHdmiHdl, HDMI_CMD_AUDIO_RESET_NOTIFY, 0, 0);
        //close hdmi handle
        eLIBs_fclose(hHdmiHdl);
        hHdmiHdl = 0;
    }

    return EPDK_OK;
}


/*
*********************************************************************************************************
*                               IIS MODULE ENABLE
*
*Description: iis module enable.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*
*Return     : result;
*               EPDK_OK,    iis module enable successed;
*               EPDK_FAIL,  iis module enable failed;
*
*Note       :
*********************************************************************************************************
*/
__s32 IIS_MEnable(__u32 uDevType)
{
    __s32 ret = EPDK_FAIL;

    
    ret = BSP_IIS_Enable(uDevType);

    return (EBSP_TRUE == ret) ? EPDK_OK : EPDK_FAIL;
}


/*
*********************************************************************************************************
*                               IIS MODULE DISABLE
*
*Description: iis module disable.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*
*Return     : result;
*               EPDK_OK,    iis module disable successed;
*               EPDK_FAIL,  iis module disable failed;
*
*Note       :
*********************************************************************************************************
*/
__s32 IIS_MDisable(__u32 uDevType)
{
    __s32 ret = EPDK_FAIL;

    ret = BSP_IIS_Disable(uDevType);

    

    return (EBSP_TRUE == ret) ? EPDK_OK : EPDK_FAIL;
}

/*
*********************************************************************************************************
*                               IIS HARDWARE START
*
*Description: iis hardware start.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*
*Return     : result;
*               EPDK_OK,    iis hardware start successed;
*               EPDK_FAIL,  iis hardware start failed;
*
*Note       :
*********************************************************************************************************
*/
__s32 IIS_MStart(__u32 uDevType, __s32 *cb, __u32 start_mode)
{
    __u32       tmpFsBetween;




    hdmi_audio_t   iis_info = { 0x00,   //.hw_intf0: iis  1:spdif 2:pcm
                                0x01,   //fs_between!!256
                                0x00,   //sample_rate!!44100
                                0x00,   //clk_edge
                                0x01,   //ch0_en
                                0x00,   //ch1_en
                                0x00,   //ch2_en
                                0x00,   //ch3_en
                                0x02,   //word_length
                                0x00,   //shift_ctl
                                0x00,   //dir_ctl
                                0x00,   //ws_pol
                                0x00  };  //just_pol



    iis_info.word_length = g_pAudioPhyDev->play_sampwidth;//=32




#if 0


    if(BSP_IIS_GetPara(AUDIO_BSP_DEV_TYPE_PLAY, GET_IIS_PARA_TYPE_FSBETWEEN,   \
            g_pAudioPhyDev->play_samprate, (void *)&tmpFsBetween) != EBASE_TRUE)
    {
        __wrn("IIS get fs_between parameter failed!\n");
        return EPDK_FAIL;
    }
    iis_info.fs_between = tmpFsBetween;
    iis_info.sample_rate   = g_pAudioPhyDev->play_samprate;//must be 44100
    eLIBs_fioctrl(hHdmiHdl, HDMI_CMD_SET_AUDIO_PARA, 0, (void *)&iis_info);
    eLIBs_fioctrl(hHdmiHdl, HDMI_CMD_AUDIO_ENABLE, 0, (void*)1);

#endif



    return BSP_IIS_Start(uDevType);
}


/*
*********************************************************************************************************
*                               IIS HARDWARE STOP
*
*Description: iis hardware stop.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*
*Return     : result;
*               EPDK_OK,    iis hardware stop successed;
*               EPDK_FAIL,  iis hardware stop failed;
*
*Note       :
*********************************************************************************************************
*/
__s32 IIS_MStop(__u32 uDevType)
{
    return BSP_IIS_Stop(uDevType);
}


/*
*********************************************************************************************************
*                               IIS HARDWARE PAUSE
*
*Description: iis hardware pause.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*             nMode         continue or pause device;
*
*Return     : result;
*               EPDK_OK,    iis hardware pause/continue successed;
*               EPDK_FAIL,  iis hardware pause/continue failed;
*
*Note       :
*********************************************************************************************************
*/
__s32 IIS_MPause(__u32 uDevType, __s32 nMode)
{
    return BSP_IIS_Pause(uDevType, nMode);
}


/*
*********************************************************************************************************
*                               IIS CONTINUE
*
*Description: IIS continue.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*             nMode         continue device;
*
*Return     : result;
*               EPDK_OK,    IIS continue successed;
*               EPDK_FAIL,  IIS continue failed;
*
*Note       :
*********************************************************************************************************
*/
__s32 IIS_MContinue(__u32 uDevType)
{
    return BSP_IIS_Pause(uDevType,1);
}

/*
*********************************************************************************************************
*                               IIS SET VOLUME BY SOFTWARE
*
*Description: iis set volume by software.
*
*Arguments  : uDevType  audio device type;
*             nVolume   audio volume;
*
*Return     : result;
*               EPDK_OK,    iis set volume successed;
*               EPDK_FAIL,  iis set volume failed;
*
*Note       : iis device can't control volume;
*********************************************************************************************************
*/
__s32 IIS_MSetVolume(__u32 uDevType, __s32 nVolume)
{
    if((nVolume<AUDIO_DEVICE_VOLUME_MIN) || (nVolume>AUDIO_DEVICE_VOLUME_MAX))
    {
        return EPDK_FAIL;
    }

    iis_volume = nVolume;
    return EPDK_OK;
}


/*
*********************************************************************************************************
*                               IIS GET VOLUME BY SOFTWARE
*
*Description: iis get volume by software.
*
*Arguments  : uDevType  audio device type;
*
*Return     : result;
*
*Note       : iis device can't control volume;
*********************************************************************************************************
*/
__s32 IIS_MGetVolume(__u32 uDevType)
{
    return iis_volume;
}


/*
*********************************************************************************************************
*                               IIS HARDWARE SET SAMPLE WIDTH
*
*Description: iis hardware set sample width.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*             nSampWidth    audio sample width;
*
*Return     : result;
*               EPDK_OK,    iis hardware set sample width successed;
*               EPDK_FAIL,  iis hardware set sample width failed;
*
*Note       :
*********************************************************************************************************
*/
__s32 IIS_MSetSampWidth(__u32 uDevType, __u32 nSampWidth)
{
    return BSP_IIS_SetSampWidth(uDevType, nSampWidth);
}


/*
*********************************************************************************************************
*                               IIS HARDWARE GET SAMPLE WIDTH
*
*Description: iis hardware Get sample width.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*             nSampWidth    audio sample width;
*
*Return     : result;
*               EPDK_OK,    iis hardware Get sample width successed;
*               EPDK_FAIL,  iis hardware Get sample width failed;
*
*Note       :
*********************************************************************************************************
*/
__s32 IIS_MGetSampWidth(__u32 uDevType)
{
    return EPDK_FAIL;
}

/*
*********************************************************************************************************
*                               IIS HARDWARE SET SAMPLE RATE
*
*Description: iis hardware set sample rate.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*             nSampRate     audio sample rate;
*
*Return     : result;
*               EPDK_OK,    iis hardware set sample rate successed;
*               EPDK_FAIL,  iis hardware set sample rate failed;
*
*Note       :
*********************************************************************************************************
*/
__s32 IIS_MSetSampRate(__u32 uDevType, __s32 nSampRate)
{
    return BSP_IIS_SetSampRate(uDevType, nSampRate);
}


/*
*********************************************************************************************************
*                               IIS HARDWARE GET SAMPLE RATE
*
*Description: iis hardware Get sample rate.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*             nSampRate     audio sample rate;
*
*Return     : result;
*               EPDK_OK,    iis hardware Get sample rate successed;
*               EPDK_FAIL,  iis hardware Get sample rate failed;
*
*Note       :
*********************************************************************************************************
*/
__s32 IIS_MGetSampRate(__u32 uDevType)
{
    return EPDK_FAIL;
}

/*
*********************************************************************************************************
*                               IIS HARDWARE SET CHANNEL
*
*Description: iis hardware set channel.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*             nChnCnt       audio channel count;
*
*Return     : result;
*               EPDK_OK,    iis hardware set channel count successed;
*               EPDK_FAIL,  iis hardware set channel count failed;
*
*Note       :
*********************************************************************************************************
*/
__s32 IIS_MSetChannel(__u32 uDevType, __u32 nChnCnt)
{
    return BSP_IIS_SetChannel(uDevType, nChnCnt);
}


/*
*********************************************************************************************************
*                               IIS HARDWARE GET CHANNEL
*
*Description: iis hardware Get channel.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*             nChnCnt       audio channel count;
*
*Return     : result;
*               EPDK_OK,    iis hardware Get channel count successed;
*               EPDK_FAIL,  iis hardware Get channel count failed;
*
*Note       :
*********************************************************************************************************
*/
__s32 IIS_MGetChannel(__u32 uDevType)
{
    return EPDK_FAIL;
}



/*
*********************************************************************************************************
*                               IIS HARDWARE GET AUDIO SAMPLE COUNT
*
*Description: iis hardware get audio sample count.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*
*Return     : result, audio sample count;
*
*Note       :
*********************************************************************************************************
*/
__s32 IIS_MGetSampleCnt(__u32 uDevType)
{
    return BSP_IIS_GetSampleCnt(uDevType);
}


/*
*********************************************************************************************************
*                               IIS HARDWARE SET AUDIO SAMPLE COUNT
*
*Description: iis hardware set audio sample count.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*             nCnt          audio sample count;
*
*Return     : result;
*               EPDK_OK,    iis hardware set sample count successed;
*               EPDK_FAIL,  iis hardware set sample count failed;
*
*Note       :
*********************************************************************************************************
*/
__s32 IIS_MSetSampleCnt(__u32 uDevType, __u32 nCnt)
{
    return BSP_IIS_SetSampleCnt(uDevType, nCnt);
}


/*
*********************************************************************************************************
*                               IIS HARDWARE GET DMA CONFIG
*
*Description: iis hardware get dma config word.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*
*Return     : result, dma config word;
*
*Note       :
*********************************************************************************************************
// */
// __s32 IIS_MGetDmaCfg(__u32 uDevType)
// {
//     return BSP_IIS_GetDmaCfg(uDevType);
// }


/*
*********************************************************************************************************
*                               IIS HARDWARE GET FIFO ADDRESS
*
*Description: iis hardware get fifo address, for send audio sample.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*
*Return     : result, fifo address;
*
*Note       :
*********************************************************************************************************
*/
__s32 IIS_MGetFifoAddr(__u32 uDevType)
{
    return BSP_IIS_GetFifoAddr(uDevType);
}

/*
*********************************************************************************************************
*                               IIS HARDWARE GET Rec Mode
*
*Description: audio codec get rec mode
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*
*Return     :
*
*Note       :
*********************************************************************************************************
*/
__s32 IIS_MGetRecMode(__u32 uDevType)
{
    return EPDK_FAIL;
}


/*
*********************************************************************************************************
*                               IIS HARDWARE GET Rec Mode
*
*Description: audio codec set rec mode
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*
*Return     :
*
*Note       :
*********************************************************************************************************
*/
__s32 IIS_MSetRecMode(__u32 uDevType, __u32 RecMode)
{
    return EPDK_FAIL;
}

/*
*********************************************************************************************************
*                               IIS HARDWARE SET Rec if play
*
*Description: audio codec set rec mode
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*
*Return     :
*
*Note       :
*********************************************************************************************************
*/
__s32 IIS_MSetRecPlayMode(__u32 uDevType, __u32 ifplay)
{
    return EPDK_FAIL;
}
/*
*********************************************************************************************************
*                               IIS HARDWARE ENTER STANDBY
*
*Description: iis enter standby.
*
*Arguments  : none;
*
*Return     : result;
*
*Note       :
*********************************************************************************************************
*/
__s32 IIS_MEnterStandby(void)
{
    return EPDK_OK;
}


/*
*********************************************************************************************************
*                               IIS HARDWARE EXIT STANDBY
*
*Description: iis exit standby.
*
*Arguments  : none;
*
*Return     : result;
*
*Note       :
*********************************************************************************************************
*/
__s32 IIS_MExitStandby(void)
{
    return EPDK_OK;
}


/*
*********************************************************************************************************
*                               AUDIO CODEC SET RECORD SOURCE
*
* Description: set the source of record device.
*
* Parameters : source value.
*
* Returns    : EPDK_OK if succeeded, others if failed.
*
* Note       : 
*********************************************************************************************************
*/
__s32 IIS_MSetRecSource(bsp_adda_rec_source_e source)
{
	return EPDK_FAIL;
}


/*
*********************************************************************************************************
*                                          ADDA_MGetRecSource
*
* Description: Get the source of adda recorder.
*
* Parameters : bsp_adda_rec_source_e.
*
* Returns    :bsp_adda_rec_source_e.
*
* Note       : 
*********************************************************************************************************
*/
bsp_adda_rec_source_e IIS_MGetRecSource(void)
{
	return BSP_ADDA_REC_ERR;
}



/*
*********************************************************************************************************
*                                          ADDA_MSetRecSourceGain
*
* Description: set the source of record device.
*
* Parameters : source value.
*
* Returns    : EPDK_OK if succeeded, others if failed.
*
* Note       : 
*********************************************************************************************************
*/
__s32 IIS_MSetRecSourceGain(__s32 SourceGain)
{
	return EPDK_FAIL;
}



/*
*********************************************************************************************************
*                                          ADDA_MSetRecAdcGain
*
* Description: set the adc gain of record device.
*
* Parameters : GAIN value.
*
* Returns    : EPDK_OK if succeeded, others if failed.
*
* Note       : 
*********************************************************************************************************
*/
__s32 IIS_MSetRecAdcGain(__s32 AdcGain)
{
	return EPDK_FAIL;
}




/*
*********************************************************************************************************
*                               AUDIO CODEC SET Rec if Play
*
*Description: audio codec set rec if play
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*
*Return     :
*
*Note       :
*********************************************************************************************************
*/
__s32 IIS_MSetRecIfPlayBack(bsp_adda_rec_ifplayback_e IfPlayBack)
{
    return EPDK_FAIL;
}


