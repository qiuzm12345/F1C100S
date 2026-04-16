/*
*********************************************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*                                             audio driver Module
*
*                                    (c) Copyright 2008-2009, kevin China
*                                             All Rights Reserved
*
* File    : audio_adda.c
* By      : kevin
* Version : V1.0
* Date    : 2009-4-4 21:09
*********************************************************************************************************
*/
#include "audio_bsp_i.h"
#include "audio_adda.h"

static __u32       boardversion = 0;

#define _SW_DEFAULT_MAX_VOL     AUDIO_DEVICE_VOLUME_MAX
#define _HW_PA_MAX_VOL          (59U)
static __u32 _swMaxVolume    = _SW_DEFAULT_MAX_VOL;
static __u32 _hwPaMaxVolume  = _HW_PA_MAX_VOL;   

static __bool  _use_user_map = EPDK_FALSE; 		//标识是否用用户音量模式映射
static __s32  _user_volume_map_arry[AUDIO_DEVICE_VOLUME_MAX+1] = {0};

#if 0
/*
*********************************************************************************************************
*                       TANSLATE SOFTWARE VOLUME TO AUDIO CODEC HARDWARE VOLUME
*
*Description: translate software volume to audio codec hardware volume.
*
*Arguments  : nVol      software volume value;
*
*Return     : result, hardware volume;
*
*Note       : soft-ware volume to hard-ware volum index table:
*             soft: 0 1 2 3  4  5  6  7  8  9  10
*             hard: 0 4 8 12 15 18 21 24 27 30 32
*
*             soft: 11 12 13 14 15 16 17 18 19 20
*             hard: 35 38 41 44 47 49 50 51 52 53
*
*             soft: 21 22 23 24 25 26 27 28 29 30
*             hard: 54 55 56 57 58 59 60 61 62 63
*********************************************************************************************************
*/
static __s32 SwVol2HwVol(__u32 nVol)
{
    __s32       tmpHwVol;

    if(nVol < 4)
    {
        tmpHwVol = nVol * 4;
    }
    else if(nVol < 10)
    {
        tmpHwVol = (nVol - 4) * 3 + 15;
    }
    else if(nVol < 16)
    {
        tmpHwVol = (nVol - 10) * 3 + 32;
    }
    else
    {
        tmpHwVol = (nVol - 16) + 49;
    }

    return tmpHwVol;
}


/*
*********************************************************************************************************
*                       TANSLATE AUDIO CODEC HARDWARE VOLUME TO SOFTWARE VOLUME
*
*Description: translate audio codec hardware volume to software volume.
*
*Arguments  : nVol      hardware volume value;
*
*Return     : result, software volume;
*
*Note       : soft-ware volume to hard-ware volum index table:
*             soft: 0 1 2 3  4  5  6  7  8  9  10
*             hard: 0 4 8 12 15 18 21 24 27 30 32
*
*             soft: 11 12 13 14 15 16 17 18 19 20
*             hard: 35 38 41 44 47 49 50 51 52 53
*
*             soft: 21 22 23 24 25 26 27 28 29 30
*             hard: 54 55 56 57 58 59 60 61 62 63
*********************************************************************************************************
*/
static __s32 HwVol2SwVol(__u32 nVol)
{
    __s32       tmpSwVol;

    if(nVol <= 11)
    {
        tmpSwVol = nVol>>2;
    }
    else if(nVol <= 31)
    {
        tmpSwVol = nVol/3 - 1;
    }
    else if(nVol <= 48)
    {
        tmpSwVol = (nVol - 32)/3 + 10;
    }
    else
    {
        tmpSwVol = nVol - 33;
    }

    return tmpSwVol;
}
#else

/************************************************************************/
/* To map small range volume to big range volume, I suppose that :
 * 1)When Playing, maximum value of software volume is smaller than hardware gain, i.e, 30 and 63.
 * 2)When recording, maximum value of software volume is bigger than hardware range, i.e, 30 and 19.
  play_SwVol2HwVol() use _hwVolDivSwVol() to translate smaller rank volume to bigger rank volume, i.e, 30-->63 when play, and 19-->30 when recording
  play_SwVol2HwVol() use _hwVolDivSwVol() to translate bigger rank volume to smaller rank volume, i.e, 63-->30 when play, and 30-->19 when recording
 */
/************************************************************************/


/*********************************************************************
* Method	 :    		_hwVolDivSwVol
* Description: mapping shorter rank vol to longer rank volume.
* Parameters : 
	@const __u32 swMax 
	@const __u32 hwMax 
	@__u32 * pHwVolDivSwVol 
	@__u32 * pSwVolIncStep 
	@__u32 * pSwVolIncBase 
* Returns    :   __s32
* Algorithm Description  : nHwVol/nSwVol = hwMax/swMax
   For hwMax/swMax is not an integer, suppose quotient is k' and remainder is rem'
   suppose swMax/rem' quotient is @*pSwVolIncStep, remainder is @*pSwIncBase.
   if nSwVol <= @*pSwIncBase nHwVol = k' * nSwVol
   else nHwVol = k' * nSwVol + (nSwVol - @*pSwIncBase)/@*pSwIncBase
*********************************************************************/
static __s32 _hwVolDivSwVol(const __u32 swMax, const __u32 hwMax, 
                            __s32* pHwVolDivSwVol, __s32* pSwVolIncStep, __s32* pSwVolIncBase)
{
    __u32 i = 0;
    __u32 remainder = 0;

    if(swMax > hwMax){
        __wrn("Exception in fun:%s. must swVolMax <= hwVolMax\n", __FUNCTION__);
        return EPDK_FAIL;
    }

    for (i = 1; i * swMax <= hwMax; i++){}

    *pHwVolDivSwVol  = i - 1;
    remainder = hwMax - *pHwVolDivSwVol * swMax;

    if(remainder)
    {
        for(i = 1; i * remainder <= swMax; ++i)continue;
    }
    *pSwVolIncStep = i - 1;
    *pSwVolIncBase = swMax - *pSwVolIncStep * remainder;

//     __wrn("swMax=%d.hwMax=%d.hwDivSw=%d,swIncStep=%d.swIncBase=%d.\n", 
//             swMax, hwMax, *pHwVolDivSwVol, *pSwVolIncStep, *pSwVolIncBase);

    return EPDK_OK;
}

static __s32 _play_SwVol2HwVol_UserMap(__s32 nSwVolume)
{
	if(nSwVolume<AUDIO_DEVICE_VOLUME_MIN)
	{
		nSwVolume = AUDIO_DEVICE_VOLUME_MIN;
	}
	else if(nSwVolume >AUDIO_DEVICE_VOLUME_MAX)
	{
		nSwVolume = AUDIO_DEVICE_VOLUME_MAX;
	}	

    return _user_volume_map_arry[nSwVolume];
}



static __s32 play_SwVol2HwVol(__s32 nSwVolume, const __u32 hwMaxGain, const __u32 swMaxVol)
{
    __s32 ret = EPDK_FAIL;
    __s32 hwDivSw = 1;
    __s32 swVolIncStep = swMaxVol;
    __s32 swVolIncBase = 0;
    __s32 tmpInc = 0;

    if(hwMaxGain < swMaxVol){
        __wrn("Exception in fun:%s. must swVolMax <= hwVolMax\n", __FUNCTION__);
        return EPDK_FAIL;
    }
    nSwVolume = nSwVolume > swMaxVol ? swMaxVol : nSwVolume;
    ret = _hwVolDivSwVol(swMaxVol, hwMaxGain, &hwDivSw, &swVolIncStep, &swVolIncBase);
    if(EPDK_OK != ret){
        return EPDK_FAIL;
    }

    ret = nSwVolume * hwDivSw;

    //ret += (nSwVolume > swVolIncBase) ? ( (nSwVolume - swVolIncBase)/swVolIncStep) : 0 ; 
    for(tmpInc = 1; (tmpInc * swVolIncStep) <= (nSwVolume - swVolIncBase); ++tmpInc)continue;
    ret += tmpInc - 1;
    //__wrn("nSwVol=%d,tmpInc=%d.hwVol=%d.\n", nSwVolume, tmpInc-1, ret);

    return ret;
}

static __s32 play_HwVol2SwVol(const __s32 nHwVolume, const __u32 swMaxVol, const __u32 hwMaxGain)
{
    __s32 ret = EPDK_FAIL;
    __s32 hwDivSw = 1;
    __s32 swVolIncStep = swMaxVol;
    __s32 swVolIncBase = 0;
    __s32 tmpSwVol = 0;
    __s32 tmpHwVol = 0;
    __s32 tmpInc = 0;

    if(swMaxVol > hwMaxGain){
        __wrn("Exception in fun:%s. must swVolMax <= hwVolMax\n", __FUNCTION__);
        return EPDK_FAIL;
    }
    ret = _hwVolDivSwVol(swMaxVol, hwMaxGain, &hwDivSw, &swVolIncStep, &swVolIncBase);
    if(EPDK_OK != ret){
        return EPDK_FAIL;
    }

    tmpHwVol = swVolIncBase * hwDivSw;
    if(nHwVolume <= tmpHwVol)
    {
        //tmpSwVol = nHwVolume/hwDivSw;
        for(tmpSwVol = 0; nHwVolume > tmpSwVol * hwDivSw; ++tmpSwVol);
        if(nHwVolume != tmpSwVol * hwDivSw){
            __wrn("Exception to change hwVol2SwVol.\n");
            return EPDK_FAIL;
        }
        return tmpSwVol;
    }

    //nHwVolume = tmpSwVol * hwDivSw + (tmpSwVol - swVolIncBase)/swVolIncStep;
    for(tmpSwVol = swVolIncBase + 1; tmpSwVol <= swMaxVol; ++ tmpSwVol)
    {
        //tmpHwVol = tmpSwVol * hwDivSw + (tmpSwVol - swVolIncBase)/swVolIncStep;
        for(tmpInc = 1; (tmpSwVol - swVolIncBase) >= tmpInc * swVolIncStep; ++tmpInc);
        --tmpInc;//Get (tmpSwVol - swVolIncBase)/swVolIncStep

        tmpHwVol = tmpSwVol * hwDivSw + tmpInc;

        if(nHwVolume > tmpHwVol)
        {
            continue;
        }
        if(nHwVolume + tmpInc * swVolIncStep < tmpHwVol){
            __wrn("Exception to change longer rank vol to shorter rank volume, hwVol = %d, tmpHwvol = %d.\n",
                nHwVolume, tmpHwVol);
            return EPDK_FAIL;
        }
        return tmpSwVol;
    }

    return tmpSwVol;
}

static __s32 _play_HwVol2SwVol_UserMap(const __s32 nHwVolume)
{
	__s32 i = 0;
	for(i = 0;i<AUDIO_DEVICE_VOLUME_MAX+1 ; i++)
	{
		if(_user_volume_map_arry[i] == nHwVolume )
		{
			break;
		}	
	}
	if(AUDIO_DEVICE_VOLUME_MAX+1 == i)
	{
		__wrn("nHwVolume is out of _user_volume_map_arry!\n");
		i = i - 1;
	}	
    return i;
}





static __s32 SwVol2HwVol(__u32 nSwVolume, __u32 uDevType, __u8 usrMode)
{
    //__wrn("Enter %s.\n", __FUNCTION__);
    if(AUDIO_BSP_DEV_TYPE_PLAY == uDevType)
    {
        //__wrn("Enter play_set sw2Hw.\n");
		if(_use_user_map == EPDK_TRUE)
		{
			return _play_SwVol2HwVol_UserMap(nSwVolume);
		}	
		else
		{			
       		 return play_SwVol2HwVol(nSwVolume, _hwPaMaxVolume, _swMaxVolume);
		} 
    }
    if(AUDIO_BSP_DEV_TYPE_REC == uDevType)
    {
        __u32 Rec_Max_Gain = BSP_ADDA_adc_max_gain((AudioRecMode_e)usrMode);

        //__wrn("Enter rec_set hw2Sw.\n");
        return play_HwVol2SwVol(nSwVolume, Rec_Max_Gain, _swMaxVolume);
    }

    return EPDK_FAIL;
}

static __s32 HwVol2SwVol(const __u32 nHwVolume, __u32 uDevType, __u8 usrMode)
{
    //__wrn("Enter %s.\n", __FUNCTION__);
    if(AUDIO_BSP_DEV_TYPE_PLAY == uDevType)
    {
		if(_use_user_map == EPDK_TRUE)
		{
			return _play_HwVol2SwVol_UserMap(nHwVolume);
		}
		else
		{	
			return play_HwVol2SwVol(nHwVolume, _swMaxVolume, _hwPaMaxVolume);
		}	
    }
    if(AUDIO_BSP_DEV_TYPE_REC == uDevType)
    {
        __u32 Rec_max_Gain = BSP_ADDA_adc_max_gain((AudioRecMode_e)usrMode);

        //__wrn("Enter rec_set hw2Sw.\n");
        return play_SwVol2HwVol(nHwVolume, _swMaxVolume, Rec_max_Gain);
    }

    return EPDK_FAIL;
}

#endif


/*
*********************************************************************************************************
*                               AUDIO CODEC INIT
*
*Description: audio codec init.
*
*Arguments  : none;
*
*Return     : result;
*               EPDK_OK,    audio codec init successed;
*               EPDK_FAIL,  audio codec init failed;
*********************************************************************************************************
*/
__s32 ADDA_MInit(void)
{
    __s32 hp_driver_need;

    


    if(esCFG_GetKeyValue("audio_para", "hp_driver_need", &hp_driver_need, 1))
    {
        __wrn("get timer and rtc cfg parameters failed\n");
        //return EPDK_FAIL;
        hp_driver_need = 1;
    }

    if(hp_driver_need)/* need HP driver */
    {
        boardversion = 1;
    }
    else/* do not need HP driver */
    {
        boardversion = 0;
    }


	
	{
		__u32 i = 0;
		_use_user_map = EPDK_FALSE;

		for(i = 0; i < AUDIO_DEVICE_VOLUME_MAX+1; i++)
		{

			_user_volume_map_arry[i] = 0;
		}	
	}	



    //init adda hw
    if(EBASE_TRUE != BSP_ADDA_Init())
    {
        __wrn("Init adda hardware failed!\n");
        return EPDK_FAIL;
    }



    return EPDK_OK;
}


/*
*********************************************************************************************************
*                               AUDIO CODEC EXIT
*
*Description: audio codec exit.
*
*Arguments  : none;
*
*Return     : result;
*               EPDK_OK,    audio codec exit successed;
*               EPDK_FAIL,  audio codec exit failed;
*********************************************************************************************************
*/
__s32 ADDA_MExit(void)
{
    //exit adda hw
    BSP_ADDA_Exit();

    return EPDK_OK;
}


/*
*********************************************************************************************************
*                               AUDIO CODEC ENABLE
*
*Description: audio codec enable.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*
*Return     : result;
*               EPDK_OK,    audio codec enable successed;
*               EPDK_FAIL,  audio codec enable failed;
*
*Note       :
*********************************************************************************************************
*/
__s32 ADDA_MEnable(__u32 uDevType)
{
    return BSP_ADDA_Enable(uDevType, boardversion);
}


/*
*********************************************************************************************************
*                               AUDIO CODEC DISABLE
*
*Description: audio codec disable.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*
*Return     : result;
*               EPDK_OK,    audio codec disable successed;
*               EPDK_FAIL,  audio codec disable failed;
*
*Note       :
*********************************************************************************************************
*/
__s32 ADDA_MDisable(__u32 uDevType)
{
    return BSP_ADDA_Disable(uDevType);
}


/*
*********************************************************************************************************
*                               AUDIO CODEC START
*
*Description: audio codec start.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*
*Return     : result;
*               EPDK_OK,    audio codec start successed;
*               EPDK_FAIL,  audio codec start failed;
*
*Note       :
*********************************************************************************************************
*/
__s32 ADDA_MStart(__u32 uDevType, __s32 *cb, __u32 start_mode)
{
	return BSP_ADDA_Start(uDevType);
}


/*
*********************************************************************************************************
*                               AUDIO CODEC STOP
*
*Description: audio codec stop.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*
*Return     : result;
*               EPDK_OK,    audio codec stop successed;
*               EPDK_FAIL,  audio codec stop failed;
*
*Note       :
*********************************************************************************************************
*/
__s32 ADDA_MStop(__u32 uDevType)
{
	return BSP_ADDA_Stop(uDevType);
}


/*
*********************************************************************************************************
*                               AUDIO CODEC PAUSE
*
*Description: audio codec pause.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*             nMode         continue or pause device;
*
*Return     : result;
*               EPDK_OK,    audio codec pause/continue successed;
*               EPDK_FAIL,  audio codec pause/continue failed;
*
*Note       :
*********************************************************************************************************
*/
__s32 ADDA_MPause(__u32 uDevType, __s32 nMode)
{
    return BSP_ADDA_Pause(uDevType, nMode);
}


/*
*********************************************************************************************************
*                               AUDIO CODEC CONTINUE
*
*Description: audio codec continue.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*             nMode         continue device;
*
*Return     : result;
*               EPDK_OK,    audio codec continue successed;
*               EPDK_FAIL,  audio codec continue failed;
*
*Note       :
*********************************************************************************************************
*/
__s32 ADDA_MContinue(__u32 uDevType)
{
    return BSP_ADDA_Continue(uDevType);
}


/*
*********************************************************************************************************
*                               AUDIO CODEC SET VOLUME BY SOFTWARE
*
*Description: audio codec set volume by software.
*
*Arguments  : uDevType  audio device type;
*             nVolume   audio volume;
*
*Return     : result;
*               EPDK_OK,    audio physic layer set volume successed;
*               EPDK_FAIL,  audio physic layer set volume failed;
*
*Note       : there is an index table between software and hardware, so, we need
*             change the software volume value to hardware volume, then set to hardware.
*********************************************************************************************************
*/
__s32 ADDA_MSetVolume(__u32 uDevType, __s32 nVolume)
{
    __u32       tmpHwVol;

    if(uDevType == 0xff)
    {
        if((nVolume < 0) || (nVolume > 16))
        {
            //volume is invalid
            return EPDK_FAIL;
        }

        return BSP_ADDA_SetDigitalVolume(nVolume * 4);
    }

    //change software volume to hardware volume
    tmpHwVol = SwVol2HwVol(nVolume, uDevType, g_drvAudio->recUsrMode);
    //__wrn("%s.usrMode=%d.\n", __FUNCTION__, g_drvAudio->recUsrMode);
    //set volume to hardware
    return BSP_ADDA_SetVolume(uDevType, tmpHwVol);
}


/*
*********************************************************************************************************
*                               AUDIO CODEC GET VOLUME BY SOFTWARE
*
*Description: audio codec get volume by software.
*
*Arguments  : uDevType  audio device type;
*
*Return     : result;
*
*Note       : there is an index table between software and hardware, so, we need
*             get volume from hardware, then change to software volume.
*********************************************************************************************************
*/
__s32 ADDA_MGetVolume(__u32 uDevType)
{
    __u32       tmpVolume;

    if(uDevType == 0xff)
    {
        tmpVolume = BSP_ADDA_GetDigitalVolume();
        return tmpVolume>>2;
    }

    //get volume from hardware
    tmpVolume = BSP_ADDA_GetVolume(uDevType);
    //change the volume to software value
    return HwVol2SwVol(tmpVolume, uDevType, g_drvAudio->recUsrMode);
}


/*
*********************************************************************************************************
*                               AUDIO CODEC SET SAMPLE WIDTH
*
*Description: audio codec set sample width.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*             nSampWidth    audio sample width;
*
*Return     : result;
*               EPDK_OK,    audio codec set sample width successed;
*               EPDK_FAIL,  audio codec set sample width failed;
*
*Note       :
*********************************************************************************************************
*/
__s32 ADDA_MSetSampWidth(__u32 uDevType, __u32 nSampWidth)
{
    return BSP_ADDA_SetSampWidth(uDevType, nSampWidth);
}


/*
*********************************************************************************************************
*                               AUDIO CODEC GET SAMPLE WIDTH
*
*Description: audio codec get sample width.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*             nSampWidth    audio sample width;
*
*Return     : sample width;
*
*Note       :
*********************************************************************************************************
*/
__s32 ADDA_MGetSampWidth(__u32 uDevType)
{
    return BSP_ADDA_GetSampleWidth(uDevType);
}


/*
*********************************************************************************************************
*                               AUDIO CODEC SET SAMPLE RATE
*
*Description: audio codec set sample rate.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*             nSampRate     audio sample rate;
*
*Return     : result;
*               EPDK_OK,    audio codec set sample rate successed;
*               EPDK_FAIL,  audio codec set sample rate failed;
*
*Note       :
*********************************************************************************************************
*/
__s32 ADDA_MSetSampRate(__u32 uDevType, __s32 nSampRate)
{
    return BSP_ADDA_SetSampRate(uDevType, nSampRate);
}

/*
*********************************************************************************************************
*                               AUDIO CODEC GET SAMPLE RATE
*
*Description: audio codec get sample rate.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*             nSampRate     audio sample rate;
*
*Return     : sample Rate
*
*Note       :
*********************************************************************************************************
*/
__s32 ADDA_MGetSampRate(__u32 uDevType)
{
    return BSP_ADDA_GetSampRate(uDevType);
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
__s32 ADDA_MSetRecSource(bsp_adda_rec_source_e source)
{
	return BSP_ADDA_SetRecSource(source);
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
bsp_adda_rec_source_e ADDA_MGetRecSource(void)
{
	return BSP_ADDA_GetRecSource();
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
__s32 ADDA_MSetRecSourceGain(__s32 SourceGain)
{
	return BSP_ADDA_SetRecSourceGain(SourceGain);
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
__s32 ADDA_MSetRecAdcGain(__s32 AdcGain)
{
	return BSP_ADDA_SetRecAdcGain(AdcGain);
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
__s32 ADDA_MSetRecIfPlayBack(bsp_adda_rec_ifplayback_e IfPlayBack)
{
    return BSP_ADDA_SetRecIfPlayBack(IfPlayBack);
}


/*
*********************************************************************************************************
*                               AUDIO CODEC SET CHANNEL
*
*Description: audio codec set channel.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*             nChnCnt       audio channel count;
*
*Return     : result;
*               EPDK_OK,    audio codec set channel count successed;
*               EPDK_FAIL,  audio codec set channel count failed;
*
*Note       :
*********************************************************************************************************
*/
__s32 ADDA_MSetChannel(__u32 uDevType, __u32 nChnCnt)
{
    return BSP_ADDA_SetChannel(uDevType, nChnCnt);
}


/*
*********************************************************************************************************
*                               AUDIO CODEC GET CHANNEL
*
*Description: audio codec get channel.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*             nChnCnt       audio channel count;
*
*Return     : channel
*
*Note       :
*********************************************************************************************************
*/
__s32 ADDA_MGetChannel(__u32 uDevType)
{
    return BSP_ADDA_GetChannel(uDevType);
}

/*
*********************************************************************************************************
*                               AUDIO CODEC GET AUDIO SAMPLE COUNT
*
*Description: audio codec get audio sample count.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*
*Return     : result, audio sample count;
*
*Note       :
*********************************************************************************************************
*/
__s32 ADDA_MGetSampleCnt(__u32 uDevType)
{
    return BSP_ADDA_GetSampleCnt(uDevType);
}


/*
*********************************************************************************************************
*                               AUDIO CODEC SET AUDIO SAMPLE COUNT
*
*Description: audio codec set audio sample count.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*             nCnt          audio sample count;
*
*Return     : result;
*               EPDK_OK,    audio codec set sample count successed;
*               EPDK_FAIL,  audio codec set sample count failed;
*
*Note       :
*********************************************************************************************************
*/
__s32 ADDA_MSetSampleCnt(__u32 uDevType, __u32 nCnt)
{
    return BSP_ADDA_SetSampleCnt(uDevType, nCnt);
}


/*
*********************************************************************************************************
*                               AUDIO CODEC GET DMA CONFIG
*
*Description: audio codec get dma config word.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*
*Return     : result, dma config word;
*
*Note       :
*********************************************************************************************************
*/
__s32 ADDA_MGetDmaCfg(__u32 uDevType)
{
    return BSP_ADDA_GetDmaCfg(uDevType);
}


/*
*********************************************************************************************************
*                               AUDIO CODEC GET FIFO ADDRESS
*
*Description: audio codec get fifo address, for send audio sample.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*
*Return     : result, fifo address;
*
*Note       :
*********************************************************************************************************
*/
__s32 ADDA_MGetFifoAddr(__u32 uDevType)
{
    return BSP_ADDA_GetFifoAddr(uDevType);
}

/*
*********************************************************************************************************
*                               AUDIO CODEC GET Rec Mode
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
__s32 ADDA_MGetRecMode(__u32 uDevType)
{
    return BSP_ADDA_GetRecMode(uDevType);
}


/*
*********************************************************************************************************
*                               AUDIO CODEC SET Rec Mode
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
__s32 ADDA_MSetRecMode(__u32 uDevType, __u32 RecMode)
{
    return BSP_ADDA_SetRecMode(uDevType, RecMode);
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
__s32 ADDA_MSetRecPlayMode(__u32 uDevType, __u32 ifplay)
{
    return BSP_ADDA_SetRecPlayMode(uDevType, ifplay);
}
/*
*********************************************************************************************************
*                               AUDIO CODEC ENTER STANDBY
*
*Description: audio codec enter standby.
*
*Arguments  : none;
*
*Return     : result;
*
*Note       :
*********************************************************************************************************
*/
__s32 ADDA_MEnterStandby(void)
{
    return BSP_ADDA_EnterStandby();
}


/*
*********************************************************************************************************
*                               AUDIO CODEC EXIT STANDBY
*
*Description: audio codec exit standby.
*
*Arguments  : none;
*
*Return     : result;
*
*Note       :
*********************************************************************************************************
*/
__s32 ADDA_MExitStandby(void)
{
    return BSP_ADDA_ExitStandby();
}


__s32 ADDA_set_sw_volume_max_value(const __u32 swVolMax)
{
    if(swVolMax > _hwPaMaxVolume){
        __wrn("software volume maximum value must less than hwPaVol[%d].\n", _hwPaMaxVolume);
        return EPDK_FAIL;
    }
    _swMaxVolume = swVolMax;

    return EPDK_OK;
}
__u32 ADDA_get_sw_volume_max_value(void)
{
    return _swMaxVolume;
}


__s32 ADDA_set_play_hw_Pa_volume_max_value(const __u32 hwPaVolMax)
{
    const __u32 DAC_PA_MAX_GAIN = BSP_ADDA_dac_max_gain();

    if(hwPaVolMax > DAC_PA_MAX_GAIN){
        __wrn("Fail to set pa maximum!! hardware supported PA volume is not larger than %d.\n", DAC_PA_MAX_GAIN);
        return EPDK_FAIL;
    }
    _hwPaMaxVolume = hwPaVolMax;

    return EPDK_OK;
}
__u32 ADDA_get_play_hw_Pa_volume_max_value(void)
{
    return _hwPaMaxVolume;
}

__s32 ADDA_set_user_volume_map(__u32 *map_arry)
{
	__s32 i = 0;
	_use_user_map = EPDK_TRUE;
	for(i = 0; i<AUDIO_DEVICE_VOLUME_MAX + 1; i++)
	{
		_user_volume_map_arry[i] = map_arry[i];
	}
	return EPDK_TRUE;
}	


