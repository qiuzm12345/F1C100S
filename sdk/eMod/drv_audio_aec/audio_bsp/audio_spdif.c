/*
********************************************************************************
*                                                    Melis
*                                    the Easy Portable/Player Develop Kits
*
*                                     (c) Copyright 2008-2009, Kevin China
*                                             				All Rights Reserved
*
* File    : audio_spdif.c
* By      : Sam.Wu
* Version : V1.00
* Date    : 2011/3/7 10:05 
* Description :  
* Update   :  date      author      version     notes    
********************************************************************************
*/
#include "audio_bsp_i.h"
#include "audio_spdif.h"

__s32 SPDIF_MInit(void)
{
    return BSP_SPDIF_Init();
}

__s32 SPDIF_MExit(void)
{
    return BSP_SPDIF_Exit();
}

__s32 SPDIF_MEnable(__u32 uDevType)
{
    return BSP_SPDIF_Enable(uDevType);
}

__s32 SPDIF_MDisable(__u32 uDevType)
{
    return BSP_SPDIF_Disable(uDevType);
}

__s32 SPDIF_MStart(__u32 uDevType, __s32 *cb, __u32 start_mode)
{
    return BSP_SPDIF_Start(uDevType, start_mode);
}

__s32 SPDIF_MStop(__u32 uDevType)
{
    return BSP_SPDIF_Stop(uDevType);
}

__s32 SPDIF_MPause(__u32 uDevType, __s32 nMode)
{
    return BSP_SPDIF_Pause(uDevType, nMode);
}

__s32 SPDIF_MContinue(__u32 uDevType)
{
   return BSP_SPDIF_Pause(uDevType, 1);
}


static __s32 _spdifVolume = 0;

__s32 SPDIF_MSetVolume(__u32 uDevType, __s32 nVolume)
{
    if((nVolume<AUDIO_DEVICE_VOLUME_MIN) || (nVolume>AUDIO_DEVICE_VOLUME_MAX))
    {
        return EPDK_FAIL;
    }

    _spdifVolume = nVolume;

    return EPDK_OK;
}

__s32 SPDIF_MGetVolume(__u32 uDevType)
{
    return _spdifVolume;
}

__s32 SPDIF_MSetSampWidth(__u32 uDevType, __u32 nSampWidth)
{
    return BSP_SPDIF_SetSampWidth(uDevType, nSampWidth);
}

__s32 SPDIF_MGetSampWidth(__u32 uDevType)
{
    return EPDK_FAIL;
}

__s32 SPDIF_MSetSampRate(__u32 uDevType, __s32 nSampRate)
{
    return BSP_SPDIF_SetSampRate(uDevType, nSampRate);
}

__s32 SPDIF_MGetSampRate(__u32 uDevType)
{
    return EPDK_FAIL;
}

__s32 SPDIF_MSetChannel(__u32 uDevType, __u32 nChnCnt)
{
    return BSP_SPDIF_SetChannel(uDevType, nChnCnt);
}

__s32 SPDIF_MGetChannel(__u32 uDevType)
{
    return EPDK_FAIL;
}

__s32 SPDIF_MGetSampleCnt(__u32 uDevType)
{
    return BSP_SPDIF_GetSampleCnt(uDevType);
}

__s32 SPDIF_MSetSampleCnt(__u32 uDevType, __u32 nCnt)
{
    return BSP_SPDIF_SetSampleCnt(uDevType, nCnt);
}

// __s32 SPDIF_MGetDmaCfg(__u32 uDevType)
// {
// 
// }

__s32 SPDIF_MGetFifoAddr(__u32 uDevType)
{
    return BSP_SPDIF_GetFifoAddr(uDevType);
}

__s32 SPDIF_MEnterStandby(void)
{
    __wrn("Spdfi no standby mode.\n");
    return EPDK_FAIL;
}

__s32 SPDIF_MExitStandby(void)
{
    __wrn("Spdfi no standby mode.\n");
    return EPDK_FAIL;
}


__s32 SPDIF_MSetRecSource(bsp_adda_rec_source_e source)
{
    __wrn("Spdif cann't support recorder.\n");

    return EPDK_FAIL;
}
bsp_adda_rec_source_e SPDIF_MGetRecSource(void)
{
	return BSP_ADDA_REC_ERR;
}


__s32 SPDIF_MSetRecSourceGain(__s32 SourceGain)
{
    __wrn("Spdif cann't support recorder.\n");

    return EPDK_FAIL;
}
__s32 SPDIF_MSetRecAdcGain(__s32 AdcGain)
{
	__wrn("Spdif cann't support recorder.\n");

    return EPDK_FAIL;
}
__s32 SPDIF_MSetRecIfPlayBack(bsp_adda_rec_ifplayback_e IfPlayBack)
{
    __wrn("Spdif cann't support recorder.\n");

    return EPDK_FAIL;
}


__s32 SPDIF_MSetRecMode(__u32 uDevType, __u32 RecMode)
{
    __wrn("Spdif cann't support recorder.\n");

    return EPDK_FAIL;
}

__s32 SPDIF_MGetRecMode(__u32 uDevType)
{
    __wrn("Spdif cann't support recorder.\n");

    return EPDK_FAIL;
}

__s32 SPDIF_MSetRecPlayMode(__u32 uDevType, __u32 ifplay)
{
    __wrn("Spdif cann't support recorder.\n");

    return EPDK_FAIL;
}


