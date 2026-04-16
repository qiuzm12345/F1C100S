/*
*********************************************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*                                             audio driver Module
*
*                                    (c) Copyright 2008-2009, kevin China
*                                             All Rights Reserved
*
* File    : audio_rec_task.c
* By      : kevin
* Version : V1.0
* Date    : 2009-5-12 22:37
*********************************************************************************************************
*/
#include "audio_rec_i.h"



/*
*********************************************************************************************************
*                           AUDIO RECORD DEVICE MAIN TASK
*
*Description: audio rec device main task.
*
*Arguments  : parg;
*
*Return     :
*********************************************************************************************************
*/
void audio_rec_task(void *parg)
{
    __u8                        err;
    __s32                       cpu_sr;
    __u32                       usr_msg;
    __u32                       tmpIsrFlag;

    __audio_dev_dma_para_t      *tmpDma = &audio_rec_dev->dma;
    __u32                       tmpDmaHalfSize = tmpDma->uBufSize/2;
    __u8                        *tmpDmaBuf0 = tmpDma->pBuf;
    __u8                        *tmpDmaBuf1 = tmpDma->pBuf+tmpDmaHalfSize;

    __audio_dev_buf_manager_t   *tmpBuf = &audio_rec_dev->buf;


    __inf("-------------------- audio rec main task run!\n");
    while(1)
    {
        //check if any request to delete audio rec device main task
        if(esKRNL_TDelReq(EXEC_prioself) == OS_TASK_DEL_REQ)
        {
            __msg("delete audio rec device main task!\n");
            goto _audio_rec_task_exit;
        }

        //wait user or isr to wakeup main task
        esKRNL_SemPend(audio_rec_dev->pSemProc, 200, &err);
        if(err != OS_NO_ERR)
        {
            continue;
        }

        //request dram access semaphore
        esKRNL_SemPend(audio_rec_dev->pSemDram, 0, &err);

_try_to_get_user_msg:
        //check if any message from user
        usr_msg = (__u32)esKRNL_QAccept(audio_rec_dev->msg, &err);
        if(err == OS_NO_ERR)
        {
            switch(usr_msg)
            {
                case AUDIO_USR_MSG_START:
                {
                    if(audio_rec_dev->status == AUDIO_DEV_STAT_IDLE)
                    {
                        AUDIO_PHY_SetChannel(AUDIO_BSP_DEV_TYPE_REC, audio_rec_dev->fmt.chn);
                        AUDIO_PHY_SetSampWidth(AUDIO_BSP_DEV_TYPE_REC, audio_rec_dev->fmt.bps);
                        AUDIO_PHY_SetSampRate(AUDIO_BSP_DEV_TYPE_REC, audio_rec_dev->fmt.fs);
                        AUDIO_PHY_Start(AUDIO_BSP_DEV_TYPE_REC, g_drvAudio->audio_ctrl_callback, 0);
                        AUDIO_PHY_SetRecMode(AUDIO_BSP_DEV_TYPE_REC, audio_rec_dev->mode);
                        AUDIO_PHY_SetVolume(AUDIO_BSP_DEV_TYPE_REC, g_drvAudio->recvolume);
                        //start dma to get sample to user buffer
                        AUDIO_PHY_SetDma(AUDIO_BSP_DEV_TYPE_REC, tmpDma->hDma, 1, DMA_WORKMODE_LOOP);
                        tmpDma->uWorkMode = DMA_WORKMODE_LOOP;
                        AUDIO_PHY_StartDma(AUDIO_BSP_DEV_TYPE_REC, tmpDma->hDma, tmpDma->pBuf, tmpDma->uBufSize);
                        tmpDma->status = AUDIO_DEV_DMA_RUN;
                        audio_rec_dev->pcm_cnt = audio_rec_dev->cutPcmCnt = 0;
                        //ADDA_SetSampleCnt(AUDIO_BSP_DEV_TYPE_REC, 0);
                        AUDIO_PHY_SetSampleCnt(AUDIO_BSP_DEV_TYPE_REC, 0);
                        audio_rec_dev->status = AUDIO_DEV_STAT_RUN;
                    }
                    else
                    {
                        __wrn("can not start rec when rec is not idle\n");
                    }
                    break;
                }

                case AUDIO_USR_MSG_STOP:
                {
                    //check if need switch active user
                    if((audio_rec_dev->status == AUDIO_DEV_STAT_RUN) || (audio_rec_dev->status == AUDIO_DEV_STAT_PAUS))
                    {
                        AUDIO_PHY_StopDma(AUDIO_BSP_DEV_TYPE_REC, tmpDma->hDma);
                        AUDIO_PHY_SetDma(AUDIO_BSP_DEV_TYPE_REC, tmpDma->hDma, 0, 0);
                        AUDIO_PHY_Stop(AUDIO_BSP_DEV_TYPE_REC);
                        audio_rec_dev->pcm_cnt = audio_rec_dev->cutPcmCnt = 0;
                        audio_rec_dev->status = AUDIO_DEV_STAT_IDLE;
                    }

                    break;
                }

                case AUDIO_USR_MSG_PAUS:
                {
                    if(audio_rec_dev->status == AUDIO_DEV_STAT_RUN)
                    {
                        //pause audio rec device
                        AUDIO_PHY_Pause(AUDIO_BSP_DEV_TYPE_REC, AUDIO_DEV_STAT_PAUS);
                        audio_rec_dev->status = AUDIO_DEV_STAT_PAUS;
                    }
                    break;
                }

                case AUDIO_USR_MSG_CONTI:
                {
                    //set the user status to be run
                    if(audio_rec_dev->status == AUDIO_DEV_STAT_PAUS)
                    {
                        //continue audio rec device
                        AUDIO_PHY_Pause(AUDIO_BSP_DEV_TYPE_REC, AUDIO_DEV_STAT_RUN);
                        audio_rec_dev->status = AUDIO_DEV_STAT_RUN;
                    }
                    break;
                }

                default:
                {
                    __wrn("Ignore user message(%x)!\n", usr_msg);
                    break;
                }
            }

            goto _try_to_get_user_msg;
        }

        if(audio_rec_dev->status != AUDIO_DEV_STAT_RUN)
        {
            __wrn("audio record device is not run!\n");
            esKRNL_SemPost(audio_rec_dev->pSemDram);
            continue;
        }

        //get dma isr flag to a temp variable, avoid variable operation conflict
        ENTER_CRITICAL(cpu_sr);
        tmpIsrFlag = audio_rec_dev->isr_flag;
        audio_rec_dev->isr_flag = 0;
        EXIT_CRITICAL(cpu_sr);

        //check if dma isr is comming
        if(tmpIsrFlag)
        {
            if((tmpIsrFlag & AUDIO_DEV_DMA_HALF_ISR) && (tmpIsrFlag & AUDIO_DEV_DMA_END_ISR))
            {
                __wrn("audio rec dma half end interrupt all happened, may be some error happend!\n");
                tmpIsrFlag &= ~AUDIO_DEV_DMA_HALF_ISR;
                tmpIsrFlag &= ~AUDIO_DEV_DMA_END_ISR;
                esKRNL_SemPost(audio_rec_dev->pSemDram);
                continue;
            }

            if(tmpIsrFlag & AUDIO_DEV_DMA_HALF_ISR)
            {
                //clear half interrupt flag
                tmpIsrFlag &= ~AUDIO_DEV_DMA_HALF_ISR;
                //check if user buffer is full, if so, we need not save current frame
                if(CircleBufQuerySize(tmpBuf, AUDIO_DEV_QUERY_BUF_SIZE_FREE) >= tmpDmaHalfSize)
                {
                    //write audio data to user cache from dma buffer
                    CircleBufWrite(tmpBuf, tmpDmaBuf0, tmpDmaHalfSize);
                    //flush cache for dma transfer data
                    eLIBs_FlushDCacheRegion(tmpDmaBuf0, tmpDmaHalfSize);
                }
                else
                {
                    __wrn("audio record buffer overflow!\n");
                }
            }

            if(tmpIsrFlag & AUDIO_DEV_DMA_END_ISR)
            {
                tmpIsrFlag &= ~AUDIO_DEV_DMA_END_ISR;
                if(CircleBufQuerySize(tmpBuf, AUDIO_DEV_QUERY_BUF_SIZE_FREE) >= tmpDmaHalfSize)
                {
                    //write audio data to user cache from dma buffer
                    CircleBufWrite(tmpBuf, tmpDmaBuf1, tmpDmaHalfSize);
                    //flush cache for dma transfer data
                    eLIBs_FlushDCacheRegion(tmpDmaBuf1, tmpDmaHalfSize);
                }
                else
                {
                    __wrn("audio record buffer overflow2!\n");
                }
            }
        }

        //release dram access semaphore
        esKRNL_SemPost(audio_rec_dev->pSemDram);
        continue;
    }

    _audio_rec_task_exit:

    __inf("-------------------- audio rec main task end!\n");

    esKRNL_TDel(EXEC_prioself);
}


