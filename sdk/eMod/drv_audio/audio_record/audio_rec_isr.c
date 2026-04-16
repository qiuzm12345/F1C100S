/*
*********************************************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*                                             audio driver Module
*
*                                    (c) Copyright 2008-2009, kevin China
*                                             All Rights Reserved
*
* File    : audio_rec_isr.c
* By      : kevin
* Version : v1.0
* Date    : 2009-5-12 20:11
*********************************************************************************************************
*/
#include "audio_rec_i.h"

#if 0
/*
*********************************************************************************************************
*                           AUDIO REC DMA ISR
*
*Description: audio rec dma isr.
*
*Arguments  : none;
*
*Return     : result;
*               EPDK_TRUE,  current interrupt is from audio rec dma;
*               EPDK_FALSE, current interrupt is not from audio rec dma;
*********************************************************************************************************
*/
__s32 AudioRecDmaIsr(void)
{
    __u32                       tmpIntQuery;
    __audio_dev_dma_para_t      *tmpDma = &audio_rec_dev->dma;

    //check if current interrupt from audio rec dma
    tmpIntQuery = esDMA_QueryINT(tmpDma->hDmaHdl);
    if(!(tmpIntQuery & (AUDIO_DEV_DMA_HALF_INT | AUDIO_DEV_DMA_END_INT)))
    {
        return EPDK_FALSE;
    }

    //check if current interrupt from audio rec dma half interrupt
    if(tmpIntQuery & AUDIO_DEV_DMA_HALF_INT)
    {
        //audio rec dma is in loop mode, need send semaphore to wakeup audio rec task
        audio_rec_dev->isr_flag |= AUDIO_DEV_DMA_HALF_ISR;
        //release semaphore to wakeup audio rec device
        esKRNL_SemPost(audio_rec_dev->pSemProc);
    }

    //check if current interrupt from audio rec dma end interrupt
    if(tmpIntQuery & AUDIO_DEV_DMA_END_INT)
    {
        //audio rec dma is in loop mode, need send semaphore to wakeup audio rec task
        audio_rec_dev->isr_flag |= AUDIO_DEV_DMA_END_ISR;
        //release semaphore to wakeup audio rec device
        esKRNL_SemPost(audio_rec_dev->pSemProc);
    }

    return EPDK_TRUE;
}
#endif

__s32 recorder_dma_half_isr(void* arg)
{
	__wrn("recorder_dma_half_isr\n");
    //audio rec dma is in loop mode, need send semaphore to wakeup audio rec task
    audio_rec_dev->isr_flag |= AUDIO_DEV_DMA_HALF_ISR;

    //release semaphore to wakeup audio rec device
    esKRNL_SemPost(audio_rec_dev->pSemProc);

    return EPDK_OK;
}

__s32 recorder_dma_end_isr(void* arg)
{
	__wrn("recorder_dma_end_isr\n");
    //audio rec dma is in loop mode, need send semaphore to wakeup audio rec task
    audio_rec_dev->isr_flag |= AUDIO_DEV_DMA_END_ISR;

    //release semaphore to wakeup audio rec device
    esKRNL_SemPost(audio_rec_dev->pSemProc);

    return EPDK_OK;
}



