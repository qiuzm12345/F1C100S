/*
********************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*
*                                     (c) Copyright 2008-2009, Kevin China
*                                             				All Rights Reserved
*
* File    : audio_bsp.c
* By      : Sam.Wu
* Version : V1.00
* Date    : 2010/12/12 15:56 
* Description :  
* Update   :  date      author      version     notes    
********************************************************************************
*/
#include "audio_bsp_i.h"
#include "audio_adda.h"
#include "audio_iis.h"
#include "audio_spdif.h"

__audio_physic_layer_t  *g_pAudioPhyDev = 0;

static CSP_dma_config_t _playerDmaPara = 
{
#if AUDIO_PLAY_DMA_USE_SRAM
    /*_codecPlayerDmaPara.src_drq_type      =*/ CSP_DMAC_CFG_SRC_TYPE_N_SRAM,
#else 
   /* _codecPlayerDmaPara.src_drq_type      = */CSP_DMAC_CFG_SRC_TYPE_N_SDRAM,
#endif //if AUDIO_PLAY_DMA_USE_SRAM
   /* _codecPlayerDmaPara.src_addr_type     =*/ CSP_DMAC_CFG_SRC_ADDR_TYPE_LINEAR_MODE,
    /*_codecPlayerDmaPara.src_burst_length  =*/ CSP_DMAC_CFG_SRC_4_BURST,
    /*_codecPlayerDmaPara.src_data_width    = */CSP_DMAC_CFG_SRC_DATA_WIDTH_16BIT,/////////////////////////////////

    /*_codecPlayerDmaPara.dst_drq_type      = */CSP_DMAC_CFG_DEST_TYPE_AUDIO_DA,/////////////////////////////////
    /*_codecPlayerDmaPara.dst_addr_type     = */CSP_DMAC_CFG_DEST_ADDR_TYPE_IO_MODE,
    /*_codecPlayerDmaPara.dst_burst_length  = */CSP_DMAC_CFG_DEST_4_BURST,
    /*_codecPlayerDmaPara.dst_data_width    = */CSP_DMAC_CFG_DEST_DATA_WIDTH_16BIT,/////////////////////////////////

    /*_codecPlayerDmaPara.wait_state        = */CSP_DMAC_CFG_WAIT_4_DMA_CLOCK,
    /*_codecPlayerDmaPara.continuous_mode   = */CSP_DMAC_CFG_CONTINUOUS_ENABLE,
    /*_codecPlayerDmaPara.cmt_blk_cnt       = */0,//


};

static CSP_dma_config_t _recorderDmaPara = 
{
    /* _codecPlayerDmaPara.src_drq_type      = */CSP_DMAC_CFG_SRC_TYPE_AUDIO_AD,
    /* _codecPlayerDmaPara.src_addr_type     =*/ CSP_DMAC_CFG_SRC_ADDR_TYPE_IO_MODE,
    /*_codecPlayerDmaPara.src_burst_length  =*/ CSP_DMAC_CFG_SRC_4_BURST,
    /*_codecPlayerDmaPara.src_data_width    = */CSP_DMAC_CFG_SRC_DATA_WIDTH_16BIT,////must be 16 ?/////////////////////////////
#if AUDIO_REC_DMA_USE_SRAM 
    /*_codecPlayerDmaPara.dst_drq_type      = */CSP_DMAC_CFG_DEST_TYPE_N_SRAM,/////////////////////////////////
#else
    /*_codecPlayerDmaPara.dst_drq_type      = */CSP_DMAC_CFG_DEST_TYPE_N_SDRAM,/////////////////////////////////
#endif//if AUDIO_REC_DMA_USE_SRAM 
    /*_codecPlayerDmaPara.dst_addr_type     = */CSP_DMAC_CFG_DEST_ADDR_TYPE_LINEAR_MODE,
    /*_codecPlayerDmaPara.dst_burst_length  = */CSP_DMAC_CFG_DEST_4_BURST,
    /*_codecPlayerDmaPara.dst_data_width    = */CSP_DMAC_CFG_DEST_DATA_WIDTH_16BIT,/////////////////////////////////

    /*_codecPlayerDmaPara.wait_state        = */CSP_DMAC_CFG_WAIT_4_DMA_CLOCK,
    /*_codecPlayerDmaPara.continuous_mode   = */CSP_DMAC_CFG_CONTINUOUS_ENABLE,
    /*_codecPlayerDmaPara.cmt_blk_cnt       = */0,//
};



/*
*********************************************************************************************************
*                               AUDIO DEVICE LOCK
*
*Description: audio device lock, protect for device operation.
*
*Arguments  : none;
*
*Return     : result;
*               EPDK_OK,    lock device successed;
*               EPDK_FAIL,  lock device failed;
*********************************************************************************************************
*/
static __s32 _AudioDevLock(void)
{
    __u8        err;
    esKRNL_SemPend(g_pAudioPhyDev->dev_lock, 0, &err);
    if(err != OS_NO_ERR)
    {
        __wrn("lock audio device failed!\n");
        return EPDK_FAIL;
    }

    return EPDK_OK;
}


/*
*********************************************************************************************************
*                               AUDIO DEVICE UN-LOCK
*
*Description: audio device un-lock, protect for device operaiton.
*
*Arguments  : none;
*
*Return     : result;
*               EPDK_OK,    un-lock device successed;
*               EPDK_FAIL,  un-lock device failed;
*********************************************************************************************************
*/
static __s32 _AudioDevUnlock(void)
{
    esKRNL_SemPost(g_pAudioPhyDev->dev_lock);
    return EPDK_OK;
}


/*
*********************************************************************************************************
*                               AUDIO PHYSIC LAYER INIT
*
*Description: audio physic layer init.
*
*Arguments  : none;
*
*Return     : result;
*               EPDK_OK,    audio physic layer init successed;
*               EPDK_FAIL,  audio physic layer init failed;
*********************************************************************************************************
*/
__s32 AUDIO_PHY_Init(void)
{



    if(g_pAudioPhyDev)
    {
        __wrn("Audio physic device has been init already!\n");
        return EPDK_FAIL;
    }


    //request memory for
    g_pAudioPhyDev = esMEMS_Malloc(0, sizeof(__audio_physic_layer_t));
    if(!g_pAudioPhyDev)
    {
        __wrn("Request memory for audio physic device failed!\n");
        return EPDK_FAIL;
    }

    eLIBs_memset(g_pAudioPhyDev, 0, sizeof(__audio_physic_layer_t));


    g_pAudioPhyDev->dev_lock = esKRNL_SemCreate(1);

    if(!g_pAudioPhyDev->dev_lock)
    {
        __wrn("create semaphore for audio device failed!\n");
        esMEMS_Mfree(0, g_pAudioPhyDev);
        g_pAudioPhyDev = 0;
        return EPDK_FAIL;
    }
    


    if(ADDA_MInit() != EPDK_OK)
    {
        __u8    err;

        esKRNL_SemDel(g_pAudioPhyDev->dev_lock, OS_DEL_ALWAYS, &err);
        esMEMS_Mfree(0, g_pAudioPhyDev);
        g_pAudioPhyDev = 0;
        return EPDK_FAIL;
    }

	
	

    g_pAudioPhyDev->PHY_Init            = ADDA_MInit;
    g_pAudioPhyDev->PHY_Exit            = ADDA_MExit;
    g_pAudioPhyDev->PHY_Enable          = ADDA_MEnable;
    g_pAudioPhyDev->PHY_Disable         = ADDA_MDisable;
    g_pAudioPhyDev->PHY_Start           = ADDA_MStart;
    g_pAudioPhyDev->PHY_Stop            = ADDA_MStop;
    g_pAudioPhyDev->PHY_Pause           = ADDA_MPause;
    g_pAudioPhyDev->PHY_SetChannel      = ADDA_MSetChannel;
    g_pAudioPhyDev->PHY_SetSampWidth    = ADDA_MSetSampWidth;
    g_pAudioPhyDev->PHY_SetSampRate     = ADDA_MSetSampRate;
    g_pAudioPhyDev->PHY_SetVolume       = ADDA_MSetVolume;
    g_pAudioPhyDev->PHY_GetVolume       = ADDA_MGetVolume;
    g_pAudioPhyDev->PHY_SetSampleCnt    = ADDA_MSetSampleCnt;
    g_pAudioPhyDev->PHY_GetSampleCnt    = ADDA_MGetSampleCnt;
    g_pAudioPhyDev->PHY_GetFifoAddr     = ADDA_MGetFifoAddr;
    g_pAudioPhyDev->PHY_EnterStandby    = ADDA_MEnterStandby;
    g_pAudioPhyDev->PHY_ExitStandby     = ADDA_MExitStandby;
    g_pAudioPhyDev->PHY_GetRecMode      = ADDA_MGetRecMode;
    g_pAudioPhyDev->PHY_SetRecMode      = ADDA_MSetRecMode;
    g_pAudioPhyDev->PHY_SetRecPlayMode  = ADDA_MSetRecPlayMode;
    g_pAudioPhyDev->cur_if_flag = AUDIO_DEV_IF_CODEC;

	
    
    return EPDK_OK;
}


/*
*********************************************************************************************************
*                               AUDIO PHYSIC LAYER EXIT
*
*Description: audio physic layer exit.
*
*Arguments  : none;
*
*Return     : result;
*               EPDK_OK,    audio physic layer exit successed;
*               EPDK_FAIL,  audio physic layer exit failed;
*********************************************************************************************************
*/
__s32 AUDIO_PHY_Exit(void)
{
    if(!g_pAudioPhyDev)
    {
        __wrn("Audio physic device has not init!\n");
        return EPDK_FAIL;
    }

    //check if need close audio interface
    if(g_pAudioPhyDev->cur_if_flag != AUDIO_DEV_IF_NONE)
    {
        g_pAudioPhyDev->PHY_Exit();
        g_pAudioPhyDev->cur_if_flag = AUDIO_DEV_IF_NONE;
    }

    if(g_pAudioPhyDev->dev_lock)
    {
        __u8    err;
        esKRNL_SemDel(g_pAudioPhyDev->dev_lock, OS_DEL_ALWAYS, &err);
        g_pAudioPhyDev->dev_lock = 0;
    }

    esMEMS_Mfree(0, g_pAudioPhyDev);
    g_pAudioPhyDev = 0;

    return EPDK_OK;
}


/*
*********************************************************************************************************
*                               AUDIO PHYSIC LAYER OPEN DEVICE
*
*Description: audio physic layer open device.
*
*Arguments  : uDevType  audio device type;
*
*Return     : result;
*               EPDK_OK,    audio physic layer open device successed;
*               EPDK_FAIL,  audio physic layer open device failed;
*********************************************************************************************************
*/
__s32 AUDIO_PHY_Open(__u32 uDevType)
{
    __s32   result = EPDK_OK;

    //check if audio physic device is valid
    if(!g_pAudioPhyDev)
    {
        __wrn("Audio physic device has not init!\n");
        return EPDK_FAIL;
    }

    if(_AudioDevLock() != EPDK_OK)
    {
        return EPDK_FAIL;
    }

    //open audio physic devic
    switch(uDevType)
    {
    case AUDIO_BSP_DEV_TYPE_PLAY:
    case AUDIO_BSP_DEV_TYPE_REC:
    case AUDIO_BSP_DEV_TYPE_FM:
        {
            //check if audio device has been opened by someone
            if(g_pAudioPhyDev->audio_dev_flag & uDevType)
            {
                __wrn("Audio physic device has been opened already!\n");
                result = EPDK_FAIL;
                break;
            }

            if(g_pAudioPhyDev->PHY_Enable(uDevType) != EPDK_OK)
            {
                __wrn("Enable audio device failed!\n");
                result = EPDK_FAIL;
                break;
            }
            g_pAudioPhyDev->audio_dev_flag |= uDevType;
            break;
        }

    default:
        {
            __wrn("Unknown audio physic device type!\n");
            result = EPDK_FAIL;
            break;
        }
    }
    _AudioDevUnlock();

    return result;
}


/*
*********************************************************************************************************
*                               AUDIO PHYSIC LAYER CLOSE DEVICE
*
*Description: audio physic layer close device.
*
*Arguments  : uDevType  audio device type;
*
*Return     : result;
*               EPDK_OK,    audio physic layer close device successed;
*               EPDK_FAIL,  audio physic layer close device failed;
*********************************************************************************************************
*/
__s32 AUDIO_PHY_Close(__u32 uDevType)
{
    __s32   result = EPDK_OK;

    //check if audio physic device is valid
    if(!g_pAudioPhyDev)
    {
        __wrn("Audio physic device has not init!\n");
        return EPDK_FAIL;
    }

    if(_AudioDevLock() != EPDK_OK)
    {
        return EPDK_FAIL;
    }

    //close audio physic device
    switch(uDevType)
    {
    case AUDIO_BSP_DEV_TYPE_PLAY:
    case AUDIO_BSP_DEV_TYPE_REC:
    case AUDIO_BSP_DEV_TYPE_FM:
        {
            if(!(g_pAudioPhyDev->audio_dev_flag & uDevType))
            {
                __wrn("Audio physic device has not open!\n");
                result = EPDK_FAIL;
                break;
            }

            if(g_pAudioPhyDev->dev_run_flag & uDevType)
            {
                __wrn("Audio physic device has not stop when close!\n");
                //stop audio fm device
                g_pAudioPhyDev->PHY_Stop(uDevType);
                g_pAudioPhyDev->dev_run_flag &= ~uDevType;
            }

            g_pAudioPhyDev->PHY_Disable(uDevType);
            g_pAudioPhyDev->audio_dev_flag &= ~uDevType;
            break;
        }

    default:
        {
            __wrn("Unknown audio physic device type!\n");
            result = EPDK_FAIL;
            break;
        }
    }
    _AudioDevUnlock();

    return result;
}


/*
*********************************************************************************************************
*                               AUDIO PHYSIC LAYER START
*
*Description: audio physic layer start.
*
*Arguments  : uDevType  audio device type;
*
*Return     : result;
*               EPDK_OK,    audio physic layer start successed;
*               EPDK_FAIL,  audio physic layer start failed;
*********************************************************************************************************
*/
__s32 AUDIO_PHY_Start(__u32 uDevType, audio_callback  *cb, __u32 start_mode)
{
    __s32   result = EPDK_OK;

    //check if audio physic device is valid
    if(!g_pAudioPhyDev)
    {
        __wrn("Audio physic device has not init!\n");
        return EPDK_FAIL;
    }

    if(_AudioDevLock() != EPDK_OK)
    {
        return EPDK_FAIL;
    }

    //start audio physic device
    switch(uDevType)
    {
    case AUDIO_BSP_DEV_TYPE_PLAY:
    case AUDIO_BSP_DEV_TYPE_REC:
    case AUDIO_BSP_DEV_TYPE_FM:
        {
            if(!(g_pAudioPhyDev->audio_dev_flag & uDevType))
            {
                __wrn("Audio physic device has not open!\n");
                result = EPDK_FAIL;
                break;
            }

            if(!(g_pAudioPhyDev->dev_run_flag & uDevType))
            {
                //start audio device
                if(g_pAudioPhyDev->PHY_Start(uDevType, (__s32 *)g_drvAudio->audio_ctrl_callback, start_mode))
                {
                    __wrn("Start audio physic device failed!\n");
                    result = EPDK_FAIL;
                    break;
                }
            }

            g_pAudioPhyDev->dev_run_flag |= uDevType;
            break;
        }

    default:
        {
            __wrn("Unknown audio physic device type!\n");
            result = EPDK_FAIL;
            break;
        }
    }
    _AudioDevUnlock();

    return result;
}


/*
*********************************************************************************************************
*                               AUDIO PHYSIC LAYER STOP
*
*Description: audio physic layer stop audio device.
*
*Arguments  : uDevType  audio device type;
*
*Return     : result;
*               EPDK_OK,    audio physic layer stop successed;
*               EPDK_FAIL,  audio physic layer stop failed;
*********************************************************************************************************
*/
__s32 AUDIO_PHY_Stop(__u32 uDevType)
{
    __s32   result = EPDK_OK;

    //check if audio physic device is valid
    if(!g_pAudioPhyDev)
    {
        __wrn("Audio physic device has not init!\n");
        return EPDK_FAIL;
    }

    if(_AudioDevLock() != EPDK_OK)
    {
        return EPDK_FAIL;
    }

    //start audio physic device
    switch(uDevType)
    {
    case AUDIO_BSP_DEV_TYPE_PLAY:
    case AUDIO_BSP_DEV_TYPE_REC:
    case AUDIO_BSP_DEV_TYPE_FM:
        {
            if(!(g_pAudioPhyDev->audio_dev_flag & uDevType))
            {
                __wrn("Audio physic device has not open!\n");
                result = EPDK_FAIL;
                break;
            }

            if(g_pAudioPhyDev->dev_run_flag & uDevType)
            {
                //stop audio fm physic device
                g_pAudioPhyDev->PHY_Stop(uDevType);
                g_pAudioPhyDev->dev_run_flag &= ~uDevType;
            }

            break;
        }

    default:
        {
            __wrn("Unknown audio physic device type!\n");
            result = EPDK_FAIL;
            break;
        }
    }
    _AudioDevUnlock();

    return result;
}


/*
*********************************************************************************************************
*                               AUDIO PHYSIC LAYER PAUSE
*
*Description: audio physic layer pause.
*
*Arguments  : uDevType  audio device type;
*             nMode     pause or run;
*                       AUDIO_DEV_STAT_PAUS, pause;
*                       AUDIO_DEV_STAT_RUN,  run;
*
*Return     : result;
*               EPDK_OK,    audio physic layer pause successed;
*               EPDK_FAIL,  audio physic layer pause failed;
*********************************************************************************************************
*/
__s32 AUDIO_PHY_Pause(__u32 uDevType, __s32 nMode)
{
    __s32   result = EPDK_OK;

    //check if audio physic device is valid
    if(!g_pAudioPhyDev)
    {
        __wrn("Audio physic device has not init!\n");
        return EPDK_FAIL;
    }

    if(_AudioDevLock() != EPDK_OK)
    {
        return EPDK_FAIL;
    }

    //start audio physic device
    switch(uDevType)
    {
    case AUDIO_BSP_DEV_TYPE_PLAY:
    case AUDIO_BSP_DEV_TYPE_REC:
        {
            //check if audio device has been open
            if(!(g_pAudioPhyDev->audio_dev_flag & uDevType))
            {
                __wrn("Audio physic device has not open!\n");
                result = EPDK_FAIL;
                break;
            }

            if(g_pAudioPhyDev->dev_run_flag & uDevType)
            {
                if(nMode == AUDIO_DEV_STAT_PAUS)
                {
                    g_pAudioPhyDev->PHY_Pause(uDevType, AUDIO_BSP_DEV_PAUSE);
                }
                else
                {
                    g_pAudioPhyDev->PHY_Pause(uDevType, AUDIO_BSP_DEV_CONINUE);
                }
            }

            break;
        }

    default:
        {
            __wrn("Unknown audio physic device type!\n");
            result = EPDK_FAIL;
            break;
        }
    }
    _AudioDevUnlock();

    return result;
}


/*
*********************************************************************************************************
*                               AUDIO PHYSIC ENTER STANDBY
*
*Description: audio physic enter standby mode.
*
*Arguments  : none;
*
*Return     : result;
*********************************************************************************************************
*/
__s32 AUDIO_PHY_EnterStandby(void)
{
    __s32   result = EPDK_OK;

    //check if audio physic device is valid
    if(!g_pAudioPhyDev)
    {
        __wrn("Audio physic device has not init!\n");
        return EPDK_FAIL;
    }

    if(_AudioDevLock() != EPDK_OK)
    {
        return EPDK_FAIL;
    }
    result = g_pAudioPhyDev->PHY_EnterStandby();
    _AudioDevUnlock();

    return result;
}


/*
*********************************************************************************************************
*                               AUDIO PHYSIC EXIT STANDBY
*
*Description: audio physic exit standby mode.
*
*Arguments  : none;
*
*Return     : result;
*********************************************************************************************************
*/
__s32 AUDIO_PHY_ExitStandby(void)
{
    __s32   result = EPDK_OK;

    //check if audio physic device is valid
    if(!g_pAudioPhyDev)
    {
        __wrn("Audio physic device has not init!\n");
        return EPDK_FAIL;
    }

    if(_AudioDevLock() != EPDK_OK)
    {
        return EPDK_FAIL;
    }
    result = g_pAudioPhyDev->PHY_ExitStandby();
    _AudioDevUnlock();

    return result;
}


/*
*********************************************************************************************************
*                               AUDIO PHYSIC LAYER SET CHANNEL
*
*Description: audio physic layer set channel.
*
*Arguments  : uDevType  audio device type;
*             nChnCnt   audio channle count;
*
*Return     : result;
*               EPDK_OK,    audio physic layer set audio channel count successed;
*               EPDK_FAIL,  audio physic layer set audio channel count failed;
*********************************************************************************************************
*/
__s32 AUDIO_PHY_SetChannel(__u32 uDevType, __u32 nChnCnt)
{
    __s32   result = EPDK_OK;

    //check if audio physic device is valid
    if(!g_pAudioPhyDev)
    {
        __wrn("Audio physic device has not init!\n");
        return EPDK_FAIL;
    }

    if(_AudioDevLock() != EPDK_OK)
    {
        return EPDK_FAIL;
    }

    //check if audio device has been open
    if(!(g_pAudioPhyDev->audio_dev_flag & uDevType))
    {
        __wrn("Audio physic device has not open!\n");
        _AudioDevUnlock();
        return EPDK_FAIL;
    }
    //start audio physic device
    switch(uDevType)
    {
    case AUDIO_BSP_DEV_TYPE_PLAY:
        {




	    if(g_pAudioPhyDev->PHY_SetChannel(uDevType, nChnCnt) != EPDK_OK)
            {
                __wrn("Set audio channel count failed!\n");
                result = EPDK_FAIL;
                break;
            }

	    
            g_pAudioPhyDev->play_chncnt = nChnCnt;/////////////////////////////////
            break;
        }

    case AUDIO_BSP_DEV_TYPE_REC:
        {
            if(g_pAudioPhyDev->PHY_SetChannel(uDevType, nChnCnt) != EPDK_OK)
            {
                __wrn("Set audio channel count failed!\n");
                result = EPDK_FAIL;
                break;
            }
            g_pAudioPhyDev->rec_chncnt = nChnCnt;
            break;
        }

    default:
        {
            __wrn("Unknown audio physic device type!\n");
            result = EPDK_FAIL;
            break;
        }
    }
    _AudioDevUnlock();

    return result;
}

/*
*********************************************************************************************************
*                               AUDIO PHYSIC LAYER SET SAMPLE WIDTH
*
*Description: audio physic layer set sample width.
*
*Arguments  : uDevType      audio device type;
*             nSampWidth    audio sample width;
*
*Return     : result;
*               EPDK_OK,    audio physic layer set sample width successed;
*               EPDK_FAIL,  audio physic layer set sample width failed;
*********************************************************************************************************
*/
__s32 AUDIO_PHY_SetSampWidth(__u32 uDevType, __u32 nSampWidth)
{
    __s32   result = EPDK_OK;

    //check if audio physic device is valid
    if(!g_pAudioPhyDev)
    {
        __wrn("Audio physic device has not init!\n");
        return EPDK_FAIL;
    }

    if(_AudioDevLock() != EPDK_OK)
    {
        return EPDK_FAIL;
    }


    //check if audio device has been open
    if(!(g_pAudioPhyDev->audio_dev_flag & uDevType))
    {
        __wrn("Audio physic device has not open!\n");
        _AudioDevUnlock();
        return EPDK_FAIL;
    }
    //start audio physic device
    switch(uDevType)
    {
    case AUDIO_BSP_DEV_TYPE_PLAY:
        {

		
            if(g_pAudioPhyDev->PHY_SetSampWidth(uDevType, nSampWidth) != EPDK_OK)
            {
                __wrn("Set audio sample width failed!\n");
                result = EPDK_FAIL;
                break;
            }
            g_pAudioPhyDev->play_sampwidth = nSampWidth;


	    
            break;
        }

    case AUDIO_BSP_DEV_TYPE_REC:
        {
            if(g_pAudioPhyDev->PHY_SetSampWidth(uDevType, nSampWidth) != EPDK_OK)
            {
                __wrn("Set audio sample width failed!\n");
                result = EPDK_FAIL;
                break;
            }
            g_pAudioPhyDev->rec_sampwidth = nSampWidth;
            break;
        }

    default:
        {
            __wrn("Unknown audio physic device type!\n");
            result = EPDK_FAIL;
            break;
        }
    }
    _AudioDevUnlock();

    return result;
}


/*
*********************************************************************************************************
*                               AUDIO PHYSIC LAYER SET SAMPLE RATE
*
*Description: audio physic layer set sample rate.
*
*Arguments  : uDevType      audio device type;
*             nSampRate     audio sample rate;
*
*Return     : result;
*               EPDK_OK,    audio physic layer set audio sample rate successed;
*               EPDK_FAIL,  audio physic layer set audio sample rate failed;
*********************************************************************************************************
*/
__s32 AUDIO_PHY_SetSampRate(__u32 uDevType, __s32 nSampRate)
{
    __s32   result = EPDK_OK;

    //check if audio physic device is valid
    if(!g_pAudioPhyDev)
    {
        __wrn("Audio physic device has not init!\n");
        return EPDK_FAIL;
    }

    if(_AudioDevLock() != EPDK_OK)
    {
        return EPDK_FAIL;
    }

    //check if audio device has been open
    if(!(g_pAudioPhyDev->audio_dev_flag & uDevType))
    {
        __wrn("Audio physic device has not open!\n");
        _AudioDevUnlock();
        return EPDK_FAIL;
    }
    //start audio physic device
    switch(uDevType)
    {
    case AUDIO_BSP_DEV_TYPE_PLAY:
        {
            if(g_pAudioPhyDev->PHY_SetSampRate(uDevType, nSampRate) != EPDK_OK)
            {
                __wrn("Set audio sample rate failed!\n");
                result = EPDK_FAIL;
                break;
            }
            g_pAudioPhyDev->play_samprate = nSampRate;
            break;
        }

    case AUDIO_BSP_DEV_TYPE_REC:
        {
            if(g_pAudioPhyDev->PHY_SetSampRate(uDevType, nSampRate) != EPDK_OK)
            {
                __wrn("Set audio sample rate failed!\n");
                result = EPDK_FAIL;
                break;
            }
            g_pAudioPhyDev->rec_samprate = nSampRate;
            break;
        }

    default:
        {
            __wrn("Unknown audio physic device type!\n");
            result = EPDK_FAIL;
            break;
        }
    }
    _AudioDevUnlock();

    return result;
}


/*
*********************************************************************************************************
*                               AUDIO PHYSIC LAYER SET VOLUME
*
*Description: audio physic layer set volume.
*
*Arguments  : uDevType  audio device type;
*             nVolume   audio volume;
*
*Return     : result;
*               EPDK_OK,    audio physic layer set volume successed;
*               EPDK_FAIL,  audio physic layer set volume failed;
*********************************************************************************************************
*/
__s32 AUDIO_PHY_SetVolume(__u32 uDevType, __s32 nVolume)
{
    __s32   result = EPDK_OK;

    //check if audio physic device is valid
    if(!g_pAudioPhyDev)
    {
        __wrn("Audio physic device has not init!\n");
        return EPDK_FAIL;
    }

    if(_AudioDevLock() != EPDK_OK)
    {
        return EPDK_FAIL;
    }

    //check if audio device has been open
    if(!(g_pAudioPhyDev->audio_dev_flag & uDevType))
    {
        __wrn("Audio physic device has not open!\n");
        _AudioDevUnlock();
        return EPDK_FAIL;
    }
    switch(uDevType)
    {
    case AUDIO_BSP_DEV_TYPE_PLAY:
        {
            if(g_pAudioPhyDev->PHY_SetVolume(uDevType, nVolume) != EPDK_OK)
            {
                __wrn("Set audio volume failed!\n");
                result = EPDK_FAIL;
                break;
            }
            g_pAudioPhyDev->play_volume = nVolume;
            break;
        }

    case AUDIO_BSP_DEV_TYPE_REC:
        {
            if(g_pAudioPhyDev->PHY_SetVolume(uDevType, nVolume) != EPDK_OK)
            {
                __wrn("Set audio volume failed!\n");
                result = EPDK_FAIL;
                break;
            }
            g_pAudioPhyDev->rec_volume = nVolume;
            break;
        }

    case 0xff:
        {
            //set protect volume
            g_pAudioPhyDev->PHY_SetVolume(uDevType, nVolume);
            break;
        }

    default:
        {
            __wrn("Unknown audio physic device type!\n");
            result = EPDK_FAIL;
            break;
        }
    }
    _AudioDevUnlock();

    return result;
}


/*
*********************************************************************************************************
*                               AUDIO PHYSIC LAYER GET VOLUME
*
*Description: audio physic layer get volume.
*
*Arguments  : uDevType  audio device type;
*
*Return     : result;
*********************************************************************************************************
*/
__s32 AUDIO_PHY_GetVolume(__u32 uDevType)
{
    __s32       tmpVolume = 0;

    //check if audio physic device is valid
    if(!g_pAudioPhyDev)
    {
        __wrn("Audio physic device has not init!\n");
        return 0;
    }

    if(_AudioDevLock() != EPDK_OK)
    {
        return 0;
    }

    //check if audio device has been open
    if(!(g_pAudioPhyDev->audio_dev_flag & uDevType))
    {
        __wrn("Audio physic device has not open!\n");
        _AudioDevUnlock();
        return 0;
    }
    switch(uDevType)
    {
    case AUDIO_BSP_DEV_TYPE_PLAY:
        {
            tmpVolume = g_pAudioPhyDev->PHY_GetVolume(uDevType);
            g_pAudioPhyDev->play_volume = tmpVolume;
            break;
        }

    case AUDIO_BSP_DEV_TYPE_REC:
        {
            tmpVolume = g_pAudioPhyDev->PHY_GetVolume(uDevType);
            g_pAudioPhyDev->rec_volume = tmpVolume;
            break;
        }

    case 0xff:
        {
            //get protect volume
            tmpVolume = g_pAudioPhyDev->PHY_GetVolume(uDevType);
            break;
        }

    default:
        {
            __wrn("Unknown audio physic device type!\n");
            break;
        }
    }
    _AudioDevUnlock();

    return tmpVolume;
}


/*
*********************************************************************************************************
*                               AUDIO PHYSIC LAYER SET SAMPLE COUNT
*
*Description: audio physic layer set sample count.
*
*Arguments  : uDevType  audio device type;
*             nCnt      audio sample count;
*
*Return     : result;
*               EPDK_OK,    audio physic layer set sample count successed;
*               EPDK_FAIL,  audio physic layer set sample count failed;
*********************************************************************************************************
*/
__s32 AUDIO_PHY_SetSampleCnt(__u32 uDevType, __u32 nCnt)
{
    __s32   result = EPDK_OK;

    //check if audio physic device is valid
    if(!g_pAudioPhyDev)
    {
        __wrn("Audio physic device has not init!\n");
        return EPDK_FAIL;
    }

    //if(_AudioDevLock() != EPDK_OK)
    //{
    //    return EPDK_FAIL;
   // }

    //check if audio device has been open
    if(!(g_pAudioPhyDev->audio_dev_flag & uDevType))
    {
        __wrn("Audio physic device has not open!\n");
    //    _AudioDevUnlock();
        return EPDK_FAIL;
    }
    switch(uDevType)
    {
    case AUDIO_BSP_DEV_TYPE_PLAY:
    case AUDIO_BSP_DEV_TYPE_REC:
        {
            if(g_pAudioPhyDev->PHY_SetSampleCnt(uDevType, nCnt) != EPDK_OK)
            {
                __wrn("Set audio sample count failed!\n");
                result = EPDK_FAIL;
                break;
            }

            break;
        }

    default:
        {
            __wrn("Unknown audio physic device type!\n");
            result = EPDK_FAIL;
            break;
        }
    }
  //  _AudioDevUnlock();

    return result;
}


/*
*********************************************************************************************************
*                               AUDIO PHYSIC LAYER GET SAMPLE COUNT
*
*Description: audio physic layer get sample count.
*
*Arguments  : uDevType  audio device type;
*
*Return     : result;
*********************************************************************************************************
*/
__u32 AUDIO_PHY_GetSampleCnt(__u32 uDevType)
{
    __s32       tmpSampleCnt = 0;

    //check if audio physic device is valid
    if(!g_pAudioPhyDev)
    {
        __wrn("Audio physic device has not init!\n");
        return 0;
    }

    //if(_AudioDevLock() != EPDK_OK)
    //{
    //    return 0;
    //}

    //check if audio device has been open
    if(!(g_pAudioPhyDev->audio_dev_flag & uDevType))
    {
        __wrn("Audio physic device has not open!\n");
    //    _AudioDevUnlock();
        return 0;
    }
    switch(uDevType)
    {
    case AUDIO_BSP_DEV_TYPE_PLAY:
    case AUDIO_BSP_DEV_TYPE_REC:
        {
            tmpSampleCnt = g_pAudioPhyDev->PHY_GetSampleCnt(uDevType);
            break;
        }

    default:
        {
            __wrn("Unknown audio physic device type!\n");
            break;
        }
    }
   // _AudioDevUnlock();

    return tmpSampleCnt;
}

/*
*********************************************************************************************************
*                               AUDIO PHYSIC LAYER SET Rec Mode
*
*Description: audio physic layer set sample count.
*
*Arguments  : uDevType  audio device type;
*
*Return     : result;
*********************************************************************************************************
*/
__s32 AUDIO_PHY_SetRecMode(__u32 uDevType, __u32 RecMode)
{
    __s32       ret = 0;

    //check if audio physic device is valid
    if(!g_pAudioPhyDev)
    {
        __wrn("Audio physic device has not init!\n");
        return 0;
    }

    if(_AudioDevLock() != EPDK_OK)
    {
        return 0;
    }

    //check if audio device has been open
    if(!(g_pAudioPhyDev->audio_dev_flag & uDevType))
    {
        __wrn("Audio physic device has not open!\n");
        _AudioDevUnlock();
        return 0;
    }
    switch(uDevType)
    {
    case AUDIO_BSP_DEV_TYPE_REC:
        {
            __u32 bspRecMode = AUDIO_REC_MODE_NONE;
            switch (RecMode)
            {
            case AUDIO_REC_USR_FMIN:
                bspRecMode = ADUIO_REC_MODE_FM;
                break;
            case AUDIO_REC_USR_MIC:
                bspRecMode = AUDIO_REC_MODE_MIC;
                break;
            case AUDIO_REC_USR_MIXER:
                bspRecMode = AUDIO_REC_MODE_MIXER;
                break;
            default:
                __wrn("Unsuppoted recMode(%d).\n", RecMode);
            }
            ret = g_pAudioPhyDev->PHY_SetRecMode(AUDIO_BSP_DEV_TYPE_REC, bspRecMode);
            g_drvAudio->recUsrMode = bspRecMode;
            break;
        }
    case AUDIO_BSP_DEV_TYPE_PLAY:
    default:
        {
            __wrn("Unknown audio physic device type!\n");
            break;
        }
    }
    _AudioDevUnlock();

    return ret;
}

/*
*********************************************************************************************************
*                               AUDIO PHYSIC LAYER GET Rec Mode
*
*Description: audio physic layer get sample count.
*
*Arguments  : uDevType  audio device type;
*
*Return     : result;
*********************************************************************************************************
*/
__s32 AUDIO_PHY_GetRecMode(__u32 uDevType)
{
    __s32       recmode = 0;

    //check if audio physic device is valid
    if(!g_pAudioPhyDev)
    {
        __wrn("Audio physic device has not init!\n");
        return 0;
    }

    if(_AudioDevLock() != EPDK_OK)
    {
        return 0;
    }

    //check if audio device has been open
    if(!(g_pAudioPhyDev->audio_dev_flag & uDevType))
    {
        __wrn("Audio physic device has not open!\n");
        _AudioDevUnlock();
        return 0;
    }
    switch(uDevType)
    {
    case AUDIO_BSP_DEV_TYPE_REC:
        {
            if(g_pAudioPhyDev->PHY_GetRecMode(uDevType) == 0)
            {
                recmode = AUDIO_REC_USR_LINEIN;
            }
            else
            {
                recmode = AUDIO_REC_USR_MIC;
            }
            break;
        }
    case AUDIO_BSP_DEV_TYPE_PLAY:
    default:
        {
            __wrn("Unknown audio physic device type!\n");
            break;
        }
    }
    _AudioDevUnlock();

    return recmode;
}
/*
*********************************************************************************************************
*                               AUDIO PHYSIC LAYER SET Rec Play Mode
*
*Description: audio physic layer get sample count.
*
*Arguments  : uDevType  audio device type;
*
*Return     : result;
*********************************************************************************************************
*/
__s32 AUDIO_PHY_SetRecPlayMode(__u32 uDevType, __u32 ifplay)
{
    __s32       recmode = 0;

    //check if audio physic device is valid
    if(!g_pAudioPhyDev)
    {
        __wrn("Audio physic device has not init!\n");
        return 0;
    }

    if(_AudioDevLock() != EPDK_OK)
    {
        return 0;
    }

    //check if audio device has been open
    if(!(g_pAudioPhyDev->audio_dev_flag & uDevType))
    {
        __wrn("Audio physic device has not open!\n");
        _AudioDevUnlock();
        return 0;
    }
    switch(uDevType)
    {
    case AUDIO_BSP_DEV_TYPE_REC:
        {
            __u32 tmp = 0;

            if(ifplay == AUDIO_DEV_REC_NOPLAY)
            {
                tmp = 0;
            }
            else if(ifplay == AUDIO_DEV_REC_WITHPLAY)
            {
                tmp = 1;
            }

            g_pAudioPhyDev->PHY_SetRecPlayMode(AUDIO_BSP_DEV_TYPE_REC, tmp);
            break;
        }
    case AUDIO_BSP_DEV_TYPE_PLAY:
    default:
        {
            __wrn("Unknown audio physic device type!\n");
            break;
        }
    }
    _AudioDevUnlock();

    return recmode;
}

static __s32 _phy_set_dma_for_player(__hdle hDmaHdl, const __u32 uMode)
{
	unsigned dmaDstDrqType      = 0xff;

	switch (g_pAudioPhyDev->cur_if_flag)
	{

		case AUDIO_DEV_IF_NONE:	
		dmaDstDrqType = 0xff;
		return EPDK_FAIL;

		case AUDIO_DEV_IF_CODEC:
			
		dmaDstDrqType = 0x0c;
		break;

		case AUDIO_DEV_IF_IIS:
		dmaDstDrqType = 0x0e;
		break;

		case AUDIO_DEV_IF_SPDIF:
		dmaDstDrqType = 0x01;
		break;


		default:
		__wrn("Exception! undefined interface [%d]!\n", g_pAudioPhyDev->cur_if_flag);
		return EPDK_FAIL;
	}
	_playerDmaPara.dst_drq_type   = dmaDstDrqType;

	_playerDmaPara.continuous_mode = 
	(DMA_WORKMODE_LOOP == uMode)? CSP_DMAC_CFG_CONTINUOUS_ENABLE : CSP_DMAC_CFG_CONTINUOUS_DISABLE;

	return esDMA_Setting(hDmaHdl, (void*)&_playerDmaPara);
}

static __s32 _phy_set_dma_for_recorder(__hdle hDmaHdl, const __u32 uMode)
{
    unsigned dmaSrcDrqType      = 0xff;

    switch (g_pAudioPhyDev->cur_if_flag)
    {
    case AUDIO_DEV_IF_NONE:
        __wrn("Exception! not interface yet !!\n");
        return EPDK_FAIL;

    case AUDIO_DEV_IF_CODEC:
        dmaSrcDrqType = CSP_DMAC_CFG_SRC_TYPE_AUDIO_AD;
        break;//end case

    case AUDIO_DEV_IF_IIS:
    case AUDIO_DEV_IF_SPDIF:
    default:
        __wrn("Exception! interface[%d] is not defined or not supported for RECORDer!\n", g_pAudioPhyDev->cur_if_flag);
        return EPDK_FAIL;
    }
    _recorderDmaPara.src_drq_type    = dmaSrcDrqType;

    _recorderDmaPara.continuous_mode = 
        (DMA_WORKMODE_LOOP == uMode)? CSP_DMAC_CFG_CONTINUOUS_ENABLE : CSP_DMAC_CFG_CONTINUOUS_DISABLE;

    return esDMA_Setting(hDmaHdl, (void*)&_recorderDmaPara);
}

/*
*********************************************************************************************************
*                               AUDIO PHYSIC LAYER CONFIG DMA
*
*Description: audio physic layer config dma.
*
*Arguments  : uDevType  audio device type;
*             hDmaHdl   dma handle;
*             bCfg      set dma config flag;
*             uMode     set dma work mode;
*
*Return     : result;
*               EPDK_OK,    audio physic layer config dma successed;
*               EPDK_FAIL,  audio physic layer config dma failed;
*********************************************************************************************************
*/
__s32 AUDIO_PHY_SetDma(__u32 uDevType, __u32 hDmaHdl, __s32 bCfg, __u32 uMode)
{



    //check if audio physic device is valid
    if(!g_pAudioPhyDev)
    {
        __wrn("Audio physic device has not init!\n");
        return EPDK_FAIL;
    }


    //check if audio device has been open
    if(!(g_pAudioPhyDev->audio_dev_flag & uDevType))
    {
        __wrn("Audio physic device has not open!\n");
        return EPDK_FAIL;
    }

    if (!bCfg)
    {
        return EPDK_OK;
    }

  
    switch(uDevType)
    {
	case AUDIO_BSP_DEV_TYPE_PLAY:
		return _phy_set_dma_for_player(hDmaHdl, uMode);

	case AUDIO_BSP_DEV_TYPE_REC:
		return _phy_set_dma_for_recorder(hDmaHdl, uMode);

	default:
        {
            __wrn("Unknown audio physic device type!\n");
            return EPDK_FAIL;
        }
    }
}


/*
*********************************************************************************************************
*                               AUDIO PHYSIC LAYER START DMA
*
*Description: audio physic layer start dma.
*
*Arguments  : uDevType  audio device type;
*             hDmaHdl   dma handle;
*             pBuf      buffer address;
*             uSize     audio data size;
*
*Return     : result;
*               EPDK_OK,    audio physic layer start dma successed;
*               EPDK_FAIL,  audio physic layer start dma failed;
*********************************************************************************************************
*/
__s32 AUDIO_PHY_StartDma(__u32 uDevType, __u32 hDmaHdl, __u8 *pBuf, __u32 uSize)
{
    //check if audio physic device is valid
    if(!g_pAudioPhyDev)
    {
        __wrn("Audio physic device has not init!\n");
        return EPDK_FAIL;
    }

    if(!hDmaHdl || !pBuf || !uSize)
    {
        __wrn("Parameter is invalid when start dma!\n");
        return EPDK_FAIL;
    }

    if(!(g_pAudioPhyDev->dev_run_flag & uDevType))
    {
        __wrn("Audio device has not start!\n");
        return EPDK_FAIL;
    }
    switch(uDevType)
    {
    case AUDIO_BSP_DEV_TYPE_PLAY:
        {
            __u32       dmaSrcAddr, damDestAddr ,ret;

            dmaSrcAddr = (__u32)esMEMS_VA2PA((void *)pBuf);

            damDestAddr = g_pAudioPhyDev->PHY_GetFifoAddr(uDevType);//codec dac tx fifo/iis tx fifo
           
            damDestAddr = (__u32)esMEMS_VA2PA((void *)damDestAddr);

            ret = esDMA_Start(hDmaHdl, dmaSrcAddr, damDestAddr, uSize);

	      	__wrn("AUDIO_BSP_DEV_TYPE_PLAY esDMA_Start!\n");
        }
        break;//end case

    case AUDIO_BSP_DEV_TYPE_REC:
        {
            __u32      dmaSrcAddr, dmaDestAddr;

            dmaSrcAddr = g_pAudioPhyDev->PHY_GetFifoAddr(uDevType);
            dmaSrcAddr = (__u32)esMEMS_VA2PA((void *)dmaSrcAddr);

            dmaDestAddr = (__u32)esMEMS_VA2PA((void *)pBuf);

            esDMA_Start(hDmaHdl, dmaSrcAddr, dmaDestAddr, uSize);
        }
        break;//end case

    default:
        {
            __wrn("Unknown audio physic device!\n");
            return EPDK_FAIL;
        }
    }

    return EPDK_OK;
}


/*
*********************************************************************************************************
*                               AUDIO PHYSIC LAYER STOP DMA
*
*Description: audio physic layer stop dma.
*
*Arguments  : uDevType  audio device type;
*
*Return     : result;
*               EPDK_OK,    audio physic layer stop dma successed;
*               EPDK_FAIL,  audio physic layer stop dma failed;
*********************************************************************************************************
*/
__s32 AUDIO_PHY_StopDma(__u32 uDevType, __u32 hDmaHdl)
{
    __s32   result = EPDK_OK;

    //check if audio physic device is valid
    if(!g_pAudioPhyDev)
    {
        __wrn("Audio physic device has not init!\n");
        return EPDK_FAIL;
    }

    if(!hDmaHdl)
    {
        __wrn("Parameter is invalid when stop dma!\n");
        return EPDK_FAIL;
    }

    switch(uDevType)
    {
    case AUDIO_BSP_DEV_TYPE_PLAY:
    case AUDIO_BSP_DEV_TYPE_REC:
        {
            if(!(g_pAudioPhyDev->dev_run_flag & uDevType))
            {
                __wrn("Audio device has not start!\n");
                result = EPDK_FAIL;
                break;
            }
            esDMA_Stop(hDmaHdl);
            break;
        }

    default:
        {
            __wrn("Unknown audio physic device!\n");
            result = EPDK_FAIL;
            break;
        }
    }

    return result;
}


__s32 AUDIO_PHY_set_sw_volume_max_value(const __u32 swVolMax)
{

    return ADDA_set_sw_volume_max_value(swVolMax);
}

__u32 AUDIO_PHY_get_sw_volume_max_value(void)
{
    return ADDA_get_sw_volume_max_value();
}

__s32 AUDIO_PHY_set_play_hw_Pa_volume_max_value(const __u32 hwPaVolMax)
{
    return ADDA_set_play_hw_Pa_volume_max_value(hwPaVolMax);
}

__u32 AUDIO_PHY_get_play_hw_Pa_volume_max_value(void)
{
    return ADDA_get_play_hw_Pa_volume_max_value();
}

__s32  AUDIO_PHY_set_user_volume_map(__u32* map_arry)
{
	return ADDA_set_user_volume_map(map_arry);
}




/*
*********************************************************************************************************
*                               AUDIO PHYSIC LAYER SWITCH INTERFACE
*
*Description: audio physic layer switch device interface.
*
*Arguments  : uIfMod    audio interface mode;
*
*
*Return     : result;
*               EPDK_OK,    switch audio physic device interface successed;
*               EPDK_FAIL,  switch audio physic device interface failed;
*********************************************************************************************************
*/
__s32 AUDIO_PHY_SwitchInterface(__u32 uIfMod)
{
    //check if audio device is valid
    if(!g_pAudioPhyDev)
    {
        __wrn("Audio phsyic device has not been init!\n");
        return EPDK_FAIL;
    }

    if(g_pAudioPhyDev->cur_if_flag == uIfMod)
    {
        __wrn("Audio physic device interface is already %d, not need to change!\n", uIfMod);
        return EPDK_OK;
    }

    //check if any audio device is running
    if(g_pAudioPhyDev->dev_run_flag)
    {
        __wrn("Some audio devie is running, can't switch!\n");
        return EPDK_FAIL;
    }

    //disable audio device
    if(g_pAudioPhyDev->audio_dev_flag & AUDIO_BSP_DEV_TYPE_PLAY)
    {
        //disable audio play device
        g_pAudioPhyDev->PHY_Disable(AUDIO_BSP_DEV_TYPE_PLAY);
    }
    if(g_pAudioPhyDev->audio_dev_flag & AUDIO_BSP_DEV_TYPE_REC)
    {
        //disable audio play device
        g_pAudioPhyDev->PHY_Disable(AUDIO_BSP_DEV_TYPE_REC);
    }
    if(g_pAudioPhyDev->audio_dev_flag & AUDIO_BSP_DEV_TYPE_FM)
    {
        //disable audio play device
        g_pAudioPhyDev->PHY_Disable(AUDIO_BSP_DEV_TYPE_FM);
    }
    //close current hardware interface
    g_pAudioPhyDev->PHY_Exit();

    switch(uIfMod)
    {
    case AUDIO_DEV_IF_CODEC:
        {
            if(ADDA_MInit() != EPDK_OK)
            {
                __wrn("Init audio codec hardware failed!\n");
                g_pAudioPhyDev->PHY_Init();
                //enable audio play device
                g_pAudioPhyDev->PHY_Enable(AUDIO_BSP_DEV_TYPE_PLAY);
                //reconfig audio parameter for audio play device
                AUDIO_PHY_SetChannel(AUDIO_BSP_DEV_TYPE_PLAY, g_pAudioPhyDev->play_chncnt);
                AUDIO_PHY_SetSampWidth(AUDIO_BSP_DEV_TYPE_PLAY, g_pAudioPhyDev->play_sampwidth);
                AUDIO_PHY_SetSampRate(AUDIO_BSP_DEV_TYPE_PLAY, g_pAudioPhyDev->play_samprate);
                AUDIO_PHY_SetVolume(AUDIO_BSP_DEV_TYPE_PLAY, g_pAudioPhyDev->play_volume);

                return EPDK_FAIL;
            }

            //switch audio device interface to audio codec
            g_pAudioPhyDev->PHY_Init            = ADDA_MInit;
            g_pAudioPhyDev->PHY_Exit            = ADDA_MExit;
            g_pAudioPhyDev->PHY_Enable          = ADDA_MEnable;
            g_pAudioPhyDev->PHY_Disable         = ADDA_MDisable;
            g_pAudioPhyDev->PHY_Start           = ADDA_MStart;
            g_pAudioPhyDev->PHY_Stop            = ADDA_MStop;
            g_pAudioPhyDev->PHY_Pause           = ADDA_MPause;
            g_pAudioPhyDev->PHY_Continue        = ADDA_MContinue;
            g_pAudioPhyDev->PHY_SetChannel      = ADDA_MSetChannel;
            g_pAudioPhyDev->PHY_GetChannel      = ADDA_MGetChannel;
            g_pAudioPhyDev->PHY_SetSampWidth    = ADDA_MSetSampWidth;
            g_pAudioPhyDev->PHY_GetSampWidth    = ADDA_MGetSampWidth;
            g_pAudioPhyDev->PHY_SetSampRate     = ADDA_MSetSampRate;
            g_pAudioPhyDev->PHY_GetSampRate     = ADDA_MGetSampRate;
            g_pAudioPhyDev->PHY_SetVolume       = ADDA_MSetVolume;
            g_pAudioPhyDev->PHY_GetVolume       = ADDA_MGetVolume;
            g_pAudioPhyDev->PHY_SetSampleCnt    = ADDA_MSetSampleCnt;
            g_pAudioPhyDev->PHY_GetSampleCnt    = ADDA_MGetSampleCnt;
            g_pAudioPhyDev->PHY_EnterStandby    = ADDA_MEnterStandby;
            g_pAudioPhyDev->PHY_ExitStandby     = ADDA_MExitStandby;
            g_pAudioPhyDev->PHY_SetRecSource	= ADDA_MSetRecSource;
 	    g_pAudioPhyDev->PHY_GetRecSource	= ADDA_MGetRecSource;
	    g_pAudioPhyDev->PHY_SetRecSourceGain= ADDA_MSetRecSourceGain;
	    g_pAudioPhyDev->PHY_SetRecAdcGain   = ADDA_MSetRecAdcGain;
	    g_pAudioPhyDev->PHY_SetRecIfPlayBack= ADDA_MSetRecIfPlayBack;
	    g_pAudioPhyDev->PHY_GetFifoAddr     = ADDA_MGetFifoAddr;
            g_pAudioPhyDev->cur_if_flag = AUDIO_DEV_IF_CODEC;

            if(g_pAudioPhyDev->audio_dev_flag & AUDIO_BSP_DEV_TYPE_PLAY)
            {
                //enable audio play device
                g_pAudioPhyDev->PHY_Enable(AUDIO_BSP_DEV_TYPE_PLAY);
                //reconfig audio parameter for audio play device
                AUDIO_PHY_SetChannel(AUDIO_BSP_DEV_TYPE_PLAY, g_pAudioPhyDev->play_chncnt);
                AUDIO_PHY_SetSampWidth(AUDIO_BSP_DEV_TYPE_PLAY, g_pAudioPhyDev->play_sampwidth);
                AUDIO_PHY_SetSampRate(AUDIO_BSP_DEV_TYPE_PLAY, g_pAudioPhyDev->play_samprate);
                AUDIO_PHY_SetVolume(AUDIO_BSP_DEV_TYPE_PLAY, g_pAudioPhyDev->play_volume);
            }

            if(g_pAudioPhyDev->audio_dev_flag & AUDIO_BSP_DEV_TYPE_REC)
            {
                //reconfig audio parameter for audio record device
                __wrn("audio device is not support!\n");
            }
            if(g_pAudioPhyDev->audio_dev_flag & AUDIO_BSP_DEV_TYPE_FM)
            {
                //reconfig audio parameter for audio record device
                __wrn("audio device is not support!\n");
            }

            break;
        }

    case AUDIO_DEV_IF_IIS:
        {
            if(IIS_MInit() != EPDK_OK)
            {
                __wrn("Init iis hardware failed!\n");
                g_pAudioPhyDev->PHY_Init();
                //enable audio play device
                g_pAudioPhyDev->PHY_Enable(AUDIO_BSP_DEV_TYPE_PLAY);
                //reconfig audio parameter for audio play device
                AUDIO_PHY_SetChannel(AUDIO_BSP_DEV_TYPE_PLAY, g_pAudioPhyDev->play_chncnt);
                AUDIO_PHY_SetSampWidth(AUDIO_BSP_DEV_TYPE_PLAY, g_pAudioPhyDev->play_sampwidth);
                AUDIO_PHY_SetSampRate(AUDIO_BSP_DEV_TYPE_PLAY, g_pAudioPhyDev->play_samprate);
                AUDIO_PHY_SetVolume(AUDIO_BSP_DEV_TYPE_PLAY, g_pAudioPhyDev->play_volume);

                return EPDK_FAIL;
            }

            //switch audio device interface to iis
            g_pAudioPhyDev->PHY_Init            = IIS_MInit;
            g_pAudioPhyDev->PHY_Exit            = IIS_MExit;
            g_pAudioPhyDev->PHY_Enable          = IIS_MEnable;
            g_pAudioPhyDev->PHY_Disable         = IIS_MDisable;
            g_pAudioPhyDev->PHY_Start           = IIS_MStart;
            g_pAudioPhyDev->PHY_Stop            = IIS_MStop;
            g_pAudioPhyDev->PHY_Pause           = IIS_MPause;
            g_pAudioPhyDev->PHY_Continue        = IIS_MContinue;
            g_pAudioPhyDev->PHY_SetChannel      = IIS_MSetChannel;
            g_pAudioPhyDev->PHY_GetChannel      = IIS_MGetChannel;
            g_pAudioPhyDev->PHY_SetSampWidth    = IIS_MSetSampWidth;
            g_pAudioPhyDev->PHY_GetSampWidth    = IIS_MGetSampWidth;
            g_pAudioPhyDev->PHY_SetSampRate     = IIS_MSetSampRate;
            g_pAudioPhyDev->PHY_GetSampRate     = IIS_MGetSampRate;
            g_pAudioPhyDev->PHY_SetVolume       = IIS_MSetVolume;
            g_pAudioPhyDev->PHY_GetVolume       = IIS_MGetVolume;
            g_pAudioPhyDev->PHY_SetSampleCnt    = IIS_MSetSampleCnt;
            g_pAudioPhyDev->PHY_GetSampleCnt    = IIS_MGetSampleCnt;
            g_pAudioPhyDev->PHY_EnterStandby    = IIS_MEnterStandby;
            g_pAudioPhyDev->PHY_ExitStandby     = IIS_MExitStandby;
            g_pAudioPhyDev->PHY_SetRecSource	= IIS_MSetRecSource;
     	    g_pAudioPhyDev->PHY_GetRecSource	= IIS_MGetRecSource;
   	    g_pAudioPhyDev->PHY_SetRecSourceGain= IIS_MSetRecSourceGain;
   	    g_pAudioPhyDev->PHY_SetRecAdcGain   = IIS_MSetRecAdcGain;
   	    g_pAudioPhyDev->PHY_SetRecIfPlayBack= IIS_MSetRecIfPlayBack;
   	    g_pAudioPhyDev->PHY_GetFifoAddr     = IIS_MGetFifoAddr;
            g_pAudioPhyDev->cur_if_flag = AUDIO_DEV_IF_IIS;



            if(g_pAudioPhyDev->audio_dev_flag & AUDIO_BSP_DEV_TYPE_PLAY)
            {


                //enable audio play device
                g_pAudioPhyDev->PHY_Enable(AUDIO_BSP_DEV_TYPE_PLAY);
                //reconfig audio parameter for audio play device


                AUDIO_PHY_SetChannel(AUDIO_BSP_DEV_TYPE_PLAY, g_pAudioPhyDev->play_chncnt);
                AUDIO_PHY_SetSampWidth(AUDIO_BSP_DEV_TYPE_PLAY, g_pAudioPhyDev->play_sampwidth);
                AUDIO_PHY_SetSampRate(AUDIO_BSP_DEV_TYPE_PLAY, g_pAudioPhyDev->play_samprate);
                AUDIO_PHY_SetVolume(AUDIO_BSP_DEV_TYPE_PLAY, g_pAudioPhyDev->play_volume);
            }
            if(g_pAudioPhyDev->audio_dev_flag & AUDIO_BSP_DEV_TYPE_REC)
            {
                //reconfig audio parameter for audio record device
                __wrn("audio device is not support!\n");
            }
            if(g_pAudioPhyDev->audio_dev_flag & AUDIO_BSP_DEV_TYPE_FM)
            {
                //reconfig audio parameter for audio record device
                __wrn("audio device is not support!\n");
            }


            __msg("Change interface to IIS!\n");
	    
            break;
        }
    case AUDIO_DEV_IF_SPDIF:
        {
                __msg("AUDIO_DEV_IF_SPDIF!\n");
                __msg("AUDIO_DEV_IF_SPDIF!\n");

		
            if(SPDIF_MInit() != EPDK_OK)
            {
                __wrn("Init spdif hardware failed!\n");
                g_pAudioPhyDev->PHY_Init();
                //enable audio play device
                g_pAudioPhyDev->PHY_Enable(AUDIO_BSP_DEV_TYPE_PLAY);
                //reconfig audio parameter for audio play device
                AUDIO_PHY_SetChannel(AUDIO_BSP_DEV_TYPE_PLAY, g_pAudioPhyDev->play_chncnt);
                AUDIO_PHY_SetSampWidth(AUDIO_BSP_DEV_TYPE_PLAY, g_pAudioPhyDev->play_sampwidth);
                AUDIO_PHY_SetSampRate(AUDIO_BSP_DEV_TYPE_PLAY, g_pAudioPhyDev->play_samprate);
                AUDIO_PHY_SetVolume(AUDIO_BSP_DEV_TYPE_PLAY, g_pAudioPhyDev->play_volume);

                return EPDK_FAIL;
            }

      	       __msg("After AUDIO_DEV_IF_SPDIF!\n");
      	       __msg("After AUDIO_DEV_IF_SPDIF!\n");
	    

            //switch audio device interface to spdif
            g_pAudioPhyDev->PHY_Init            = SPDIF_MInit;
            g_pAudioPhyDev->PHY_Exit            = SPDIF_MExit;
            g_pAudioPhyDev->PHY_Enable          = SPDIF_MEnable;
            g_pAudioPhyDev->PHY_Disable         = SPDIF_MDisable;
            g_pAudioPhyDev->PHY_Start           = SPDIF_MStart;
            g_pAudioPhyDev->PHY_Stop            = SPDIF_MStop;
            g_pAudioPhyDev->PHY_Pause           = SPDIF_MPause;
            g_pAudioPhyDev->PHY_Continue        = SPDIF_MContinue;
            g_pAudioPhyDev->PHY_SetChannel      = SPDIF_MSetChannel;
            g_pAudioPhyDev->PHY_GetChannel      = SPDIF_MGetChannel;
            g_pAudioPhyDev->PHY_SetSampWidth    = SPDIF_MSetSampWidth;
            g_pAudioPhyDev->PHY_GetSampWidth    = SPDIF_MGetSampWidth;
            g_pAudioPhyDev->PHY_SetSampRate     = SPDIF_MSetSampRate;
            g_pAudioPhyDev->PHY_GetSampRate     = SPDIF_MGetSampRate;
            g_pAudioPhyDev->PHY_SetVolume       = SPDIF_MSetVolume;
            g_pAudioPhyDev->PHY_GetVolume       = SPDIF_MGetVolume;
            g_pAudioPhyDev->PHY_SetSampleCnt    = SPDIF_MSetSampleCnt;
            g_pAudioPhyDev->PHY_GetSampleCnt    = SPDIF_MGetSampleCnt;
            g_pAudioPhyDev->PHY_EnterStandby    = SPDIF_MEnterStandby;
            g_pAudioPhyDev->PHY_ExitStandby     = SPDIF_MExitStandby;
            g_pAudioPhyDev->PHY_SetRecSource	= SPDIF_MSetRecSource;
   	    g_pAudioPhyDev->PHY_GetRecSource	= SPDIF_MGetRecSource;
   	    g_pAudioPhyDev->PHY_SetRecSourceGain= SPDIF_MSetRecSourceGain;
   	    g_pAudioPhyDev->PHY_SetRecAdcGain   = SPDIF_MSetRecAdcGain;
   	    g_pAudioPhyDev->PHY_SetRecIfPlayBack= SPDIF_MSetRecIfPlayBack;
   	    g_pAudioPhyDev->PHY_GetFifoAddr     = SPDIF_MGetFifoAddr;
            g_pAudioPhyDev->cur_if_flag = AUDIO_DEV_IF_SPDIF;

            if(g_pAudioPhyDev->audio_dev_flag & AUDIO_BSP_DEV_TYPE_PLAY)
            {

      	       __msg("come to enable!\n");
      	       __msg("come to enable!\n");
	    
                //enable audio play device
                g_pAudioPhyDev->PHY_Enable(AUDIO_BSP_DEV_TYPE_PLAY);
                //reconfig audio parameter for audio play device
                AUDIO_PHY_SetChannel(AUDIO_BSP_DEV_TYPE_PLAY, g_pAudioPhyDev->play_chncnt);
                AUDIO_PHY_SetSampWidth(AUDIO_BSP_DEV_TYPE_PLAY, g_pAudioPhyDev->play_sampwidth);
                AUDIO_PHY_SetSampRate(AUDIO_BSP_DEV_TYPE_PLAY, g_pAudioPhyDev->play_samprate);
                AUDIO_PHY_SetVolume(AUDIO_BSP_DEV_TYPE_PLAY, g_pAudioPhyDev->play_volume);
            }
            if(g_pAudioPhyDev->audio_dev_flag & AUDIO_BSP_DEV_TYPE_REC)
            {
                //reconfig audio parameter for audio record device
                __wrn("audio device is not support!\n");
            }
            if(g_pAudioPhyDev->audio_dev_flag & AUDIO_BSP_DEV_TYPE_FM)
            {
                //reconfig audio parameter for audio record device
                __wrn("audio device is not support!\n");
            }
            break;
        }
    default:
        {
            __wrn("Unknown audio device interface type!\n");
            return EPDK_FAIL;
        }
    }

    return EPDK_OK;
}



