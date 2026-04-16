/*
*********************************************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*                                             audio driver Module
*
*                                    (c) Copyright 2008-2009, kevin China
*                                             All Rights Reserved
*
* File    : audio_play_isr.c
* By      : kevin
* Version : V1.0
* Date    : 2009-4-3 20:23
*********************************************************************************************************
*/
#include "audio_play_i.h"
#include "..\audio_inc\audio_bsp.h"

//#define read5(reg)			(*(volatile unsigned long *)(reg))
/*
*********************************************************************************************************
*                           AUDIO PLAY DMA ISR
*
*Description: audio play dma isr.
*
*Arguments  : none;
*
*Return     : result;
*               EPDK_TRUE,  current interrupt is from audio play dma;
*               EPDK_FALSE, current interrupt is not from audio play dma;
*********************************************************************************************************
*/


__s32 player_dma_half_isr(void* arg)
{
    __audio_dev_dma_para_t      *tmpDma = &pPlayDev->dma;
    OS_SEM_DATA                 tmpSemDat;

    __msg("Audio play dma half interupt!\n");

    //check audio play dma work mode
    //if audio play dma is in un-loop mode, need to do nothing!!!
    if(DMA_WORKMODE_LOOP == tmpDma->uWorkMode )
    {

        //audio play dma is in loop mode, need send semaphore to wakeup audio play task
        pPlayDev->isr_flag |= AUDIO_DEV_DMA_HALF_ISR;
        //release semaphore to wakeup audio play device
        esKRNL_SemQuery(pPlayDev->pSemProc, &tmpSemDat);
        if(tmpSemDat.OSCnt == 0)
        {
            esKRNL_SemPost(pPlayDev->pSemProc);
        }
    }
    else
    {
        //reconifg dma to un-loop mode, to avoid some error
        AUDIO_PHY_SetDma(AUDIO_BSP_DEV_TYPE_PLAY, tmpDma->hDma, 0, DMA_WORKMODE_UNLOOP);
	//	__msg("Audio play dma half interupt!\n");
    }

    return EPDK_OK;
}


__s32 player_dma_end_isr(void* arg)
{
    __audio_dev_dma_para_t      *tmpDma = &pPlayDev->dma;
    OS_SEM_DATA                 tmpSemDat;
	u32 reg;
    __msg("Audio play dma end interupt!\n");
/*	reg	=read5(0xf1c20000+0x0284);
	__wrn("bus clock 0x0284 regiser is 0x%x!\n",reg);
	reg	=read5(0xf1c20000+0x0008);
	__wrn("read PLL audio codc ctrl 0x0008 regiser is 0x%x!\n",reg);*/

    //check audio play dma work mode
    if(tmpDma->uWorkMode == DMA_WORKMODE_UNLOOP)
    {
        //reconifg dma to un-loop mode
        AUDIO_PHY_SetDma(AUDIO_BSP_DEV_TYPE_PLAY, tmpDma->hDma, 0, DMA_WORKMODE_UNLOOP);

        //audio play dma is in un-loop mode, check if need send the last data
        if(tmpDma->next_data && tmpDma->next_data_size)
        {
            //transfer the last audio data
            AUDIO_PHY_SetDma(AUDIO_BSP_DEV_TYPE_PLAY, tmpDma->hDma, 1, DMA_WORKMODE_UNLOOP);
            AUDIO_PHY_StartDma(AUDIO_BSP_DEV_TYPE_PLAY, tmpDma->hDma, tmpDma->next_data, tmpDma->next_data_size);
			__msg("Audio play dma end interupt start dma\n");
        }
        else
        {
            //no audio data need be transfer, dma in idle status
            tmpDma->status = AUDIO_DEV_DMA_IDLE;
			__msg("dma no data need to trance in idle status\n");
        }

        tmpDma->next_data = 0;
        tmpDma->next_data_size = 0;
    }
    else
    {

        //audio play dma is in loop mode, need send semaphore to wakeup audio play task
        pPlayDev->isr_flag |= AUDIO_DEV_DMA_END_ISR;
    }

    //release semaphore to wakeup audio play device
    esKRNL_SemQuery(pPlayDev->pSemProc, &tmpSemDat);
    if(tmpSemDat.OSCnt == 0)
    {
        esKRNL_SemPost(pPlayDev->pSemProc);
    }

    return EPDK_OK;
}
