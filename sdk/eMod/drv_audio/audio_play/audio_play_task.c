/*
*********************************************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*                                             audio driver Module
*
*                                    (c) Copyright 2008-2009, kevin China
*                                             All Rights Reserved
*
* File    : audio_play_task.c
* By      : kevin
* Version : V1.0
* Date    : 2009-4-3 20:24
*********************************************************************************************************
*/
#include "audio_play_i.h"

//#define USE_AUDIO_GAIN      (1)
//#define AUDIODATABIN	(1)
/*
*********************************************************************************************************
*                           PROCESS AUDIO PLAY CHANNEL MODE
*
*Description: process audio play channel devIF.
*
*Arguments  : nChn      audio sample channel count;
*             nSampCnt  audio sample count;
*             pSampBuf  audio sample buffer;
*
*Return     : EPDK_OK/EPDK_FAIL;
*********************************************************************************************************
*/
#ifdef DBUG_AUDIO_PLAY
#define CircleBufDebugSize(user_buf)  (eLIBs_printf("L%d(%s):", __LINE__, __FILE__),                 \
    						     CircleBufDebugSize1(user_buf)									        )
#else
#define CircleBufDebugSize(user_buf)  
#endif
#define 	DMA_SIZE	2
static __s32 _ProcAudioChnMode(__s32 nChn, __s32 nSampCnt, void *pSampBuf)
{
    __s32   i;
    __u16   *tmpLeft = (__u16 *)pSampBuf;
    __u16   *tmpRight = (__u16 *)pSampBuf;
	__s16 	*tmpbuff= (__s16 *)pSampBuf;

	

    tmpRight++;

    //process audio play channel devIF
    switch(pPlayDev->channel_mode)
    {
        case AUDIO_DEV_CHANNEL_LEFT:
        {
            if(nChn == 2)
            {
                for(i=0; i<nSampCnt; i++)
                {
                    *tmpRight = *tmpLeft;
                    tmpRight += 2;
                    tmpLeft  += 2;
                }
            }
            break;
        }

        case AUDIO_DEV_CHANNEL_RIGHT:
        {
            if(nChn == 2)
            {
                for(i=0; i<nSampCnt; i++)
                {
                    *tmpLeft = *tmpRight;
                    tmpRight += 2;
                    tmpLeft  += 2;
                }
            }
            break;
        }

        case AUDIO_DEV_CHANNEL_STEREO:
        default:
        {
            //need not process
            break;
        }
    }

    return EPDK_OK;
}


/*
*********************************************************************************************************
*                           REQUEST AUDIO PLAY RESOURCE
*
*Description: audio play device main task.
*
*Arguments  : parg;
*
*Return     :
*********************************************************************************************************
*/
void audio_play_main_task(void *parg)
{
    __u8                        err;
    __s32                       cpu_sr;
    __u32                       usr_msg;
    __u32                       tmpIsrFlag;

    __u32                       tmpCnt0 = 0, tmpCnt1 = 0;
    __u32                       total_tmpCnt = 0;
    __s32                       i, tmpSampDataSize;

    __audio_dev_dma_para_t      *tmpDma = &pPlayDev->dma;
    __u32                       tmpDmaHalfSize = tmpDma->uBufSize/2;
    __u8                        *tmpDmaBuf0 = tmpDma->pBuf;
    __u8                        *tmpDmaBuf1 = tmpDma->pBuf+tmpDmaHalfSize;

    __audio_play_dev_usr_t      *tmpUsr = 0;
    __audio_dev_buf_manager_t   *tmpBuf = 0;


    while(1)
    {
        //check if any request to delete audio play device main task
        if(esKRNL_TDelReq(EXEC_prioself) == OS_TASK_DEL_REQ)
        {
            __wrn("delete audio play device main task!\n");
            goto _audio_play_task_exit;
        }


        //wait user or isr to wakeup main task
        esKRNL_SemPend(pPlayDev->pSemProc, 200, &err);
        if(err != OS_NO_ERR)
        {
            continue;
        }
	

        //request dram access semaphore
        esKRNL_SemPend(pPlayDev->pSemDram, 0, &err);

_try_to_get_user_msg:
        //check if any message from user
        usr_msg = (__u32)esKRNL_QAccept(pPlayDev->msg, &err);
	
        if(err == OS_NO_ERR)
        {
            switch(usr_msg & 0xffff)
            {
                case AUDIO_USR_MSG_START:
                {
                    __s32       switch_usr_flag = 0, last_usr;
    
                    //check if need switch active user
                    tmpUsr = &pPlayDev->usr[(usr_msg >> 16) & 0xffff];

                    if(!(pPlayDev->masterUsrId < 0))
                    {
                        //master user is valid, only master user can be actived
                        if(pPlayDev->masterUsrId == tmpUsr->usrId)
                        {
                            //current user is master, active it
                            last_usr = pPlayDev->activeUsrId;
                            pPlayDev->activeUsrId = tmpUsr->usrId;
                            switch_usr_flag = 1;
                        }
                    }
                    else
                    {
                        //master user is not invalid, just active current user
                        last_usr = pPlayDev->activeUsrId;
                        pPlayDev->activeUsrId = tmpUsr->usrId;
                        switch_usr_flag = 1;
                    }
							

                    if(switch_usr_flag)
                    {
		    			
                        if(!(last_usr < 0))
                        {
                            //last user is valid stop audio play
                            AUDIO_PHY_SetVolume(AUDIO_BSP_DEV_TYPE_PLAY, 0);
                            AUDIO_PHY_StopDma(AUDIO_BSP_DEV_TYPE_PLAY, tmpDma->hDma);
                            //change dma work devIF to un-loop

			    
                            AUDIO_PHY_SetDma(AUDIO_BSP_DEV_TYPE_PLAY, tmpDma->hDma, 0, DMA_WORKMODE_UNLOOP);
                            AUDIO_PHY_Stop(AUDIO_BSP_DEV_TYPE_PLAY);
                            //flush user buffer
                            CircleBufFlush(&pPlayDev->usr[last_usr].buf);
                            //clear isr flag
                            pPlayDev->isr_flag = 0;
                            ENTER_CRITICAL(cpu_sr);
                            tmpDma->status = AUDIO_DEV_DMA_IDLE;
                            tmpDma->uWorkMode = DMA_WORKMODE_UNLOOP;
                            EXIT_CRITICAL(cpu_sr);
							
                        }


                        //config audio play with new user's format
                        tmpUsr = &pPlayDev->usr[pPlayDev->activeUsrId];
                        pPlayDev->cur_pcm_cnt = 0;
                        pPlayDev->stuf_pcm_cnt = 0;
                        tmpCnt0 = tmpCnt1 = 0;
                        total_tmpCnt = 0;
                        AUDIO_PHY_SetChannel(AUDIO_BSP_DEV_TYPE_PLAY, tmpUsr->dst_fmt.chn);
                        AUDIO_PHY_SetSampWidth(AUDIO_BSP_DEV_TYPE_PLAY, tmpUsr->dst_fmt.bps);
			
                        if((g_drvAudio->devIF == AUDIO_DEV_IF_SPDIF) && (tmpUsr->rawdata == 1))
                        {
                            AUDIO_PHY_SetSampRate(AUDIO_BSP_DEV_TYPE_PLAY, tmpUsr->src_fmt.fs);
							AUDIO_PHY_Start(AUDIO_BSP_DEV_TYPE_PLAY, g_drvAudio->audio_ctrl_callback, 1);
                        }
                        else
                        {
                        	__wrn("read PLL audio codc ctrl task5+  0x0008 regiser0is 0x%x!\n",
								(*(volatile unsigned long *)(0xf1c20000+0x0008)));
                            AUDIO_PHY_SetSampRate(AUDIO_BSP_DEV_TYPE_PLAY, tmpUsr->dst_fmt.fs);
							__wrn("read PLL audio codc ctrl task5-  0x0008 regiser0is 0x%x!\n",
							(*(volatile unsigned long *)(0xf1c20000+0x0008)));
							
                            AUDIO_PHY_Start(AUDIO_BSP_DEV_TYPE_PLAY, g_drvAudio->audio_ctrl_callback, 0);

							//DebugPrintf("ADDA_R_DAC_DIGI_CTL1 = %x\n",(*(volatile __u32 *)(0xf1c23c00)));//ADDA_R_DAC_DIGI_CTL);
    			    		//DebugPrintf("ADDA_R_DAC_FIFO_CTL1 = %x\n",(*(volatile __u32 *)(0xf1c23c00+0x04)));//ADDA_R_DAC_FIFO_CTL);
   				  			//DebugPrintf("ADDA_R_DAC_ANA_CTL 1 = %x\n",(*(volatile __u32 *)(0xf1c23c00+0x20)));
							
                        }


                        AUDIO_PHY_SetVolume(AUDIO_BSP_DEV_TYPE_PLAY, g_drvAudio->playvolume);
                        //set user flag for process audio data
                        pPlayDev->usr_flag |= (1<<pPlayDev->activeUsrId);



		    }
                    break;
                }

                case AUDIO_USR_MSG_STOP:
                {
                    __s32       switch_usr_flag = 0;

                    //check if need switch active user
                    tmpUsr = &pPlayDev->usr[(usr_msg >> 16) & 0xffff];

                    if(!(pPlayDev->masterUsrId < 0))
                    {
                        //master user is valid, active another user if current user is master
                        if(pPlayDev->masterUsrId == tmpUsr->usrId)
                        {
                            //disable active user
                            pPlayDev->activeUsrId = -1;
                            switch_usr_flag = 1;
                            for(i=0; i<AUDIO_PLAY_USER_MAX; i++)
                            {
                                if(pPlayDev->usr[i].used
                                && ((pPlayDev->usr[i].status == AUDIO_DEV_STAT_RUN) || (pPlayDev->usr[i].status == AUDIO_DEV_STAT_PAUS)))
                                {
                                    __msg("find another user(%d) to active!\n", i);
                                    pPlayDev->activeUsrId = i;
                                    break;
                                }
                            }
                        }
                    }
                    else
                    {
                        //master user is invalid, try to look for a user to active
                        pPlayDev->activeUsrId = -1;
                        switch_usr_flag = 1;
                        for(i=0; i<AUDIO_PLAY_USER_MAX; i++)
                        {
                            if(pPlayDev->usr[i].used
                            && ((pPlayDev->usr[i].status == AUDIO_DEV_STAT_RUN)|| (pPlayDev->usr[i].status == AUDIO_DEV_STAT_PAUS)))
                            {
                                __msg("find another user(%d) to active!\n", i);
                                pPlayDev->activeUsrId = i;
                                switch_usr_flag = 1;
                                break;
                            }
                        }
                    }

                    if(switch_usr_flag)
                    {
                        //stop current play
                        AUDIO_PHY_SetVolume(AUDIO_BSP_DEV_TYPE_PLAY, 0);
                        AUDIO_PHY_StopDma(AUDIO_BSP_DEV_TYPE_PLAY, tmpDma->hDma);
                        //change dma work devIF to un-loop
                        AUDIO_PHY_SetDma(AUDIO_BSP_DEV_TYPE_PLAY, tmpDma->hDma, 0, DMA_WORKMODE_UNLOOP);
                        AUDIO_PHY_Stop(AUDIO_BSP_DEV_TYPE_PLAY);
                        //flush user buffer
                        CircleBufFlush(&tmpUsr->buf);
                        //clear isr flag
                        pPlayDev->isr_flag = 0;
                        ENTER_CRITICAL(cpu_sr);
                        tmpDma->status = AUDIO_DEV_DMA_IDLE;
                        tmpDma->uWorkMode = DMA_WORKMODE_UNLOOP;
                        EXIT_CRITICAL(cpu_sr);

                        if(!(pPlayDev->activeUsrId < 0))
                        {
                            tmpUsr = &pPlayDev->usr[pPlayDev->activeUsrId];
                            pPlayDev->cur_pcm_cnt = 0;
                            pPlayDev->stuf_pcm_cnt = 0;
                            tmpCnt0 = tmpCnt1 = 0;
                            total_tmpCnt = 0;
                            //config audio play with new user's format
                            AUDIO_PHY_SetChannel(AUDIO_BSP_DEV_TYPE_PLAY, tmpUsr->dst_fmt.chn);
                            AUDIO_PHY_SetSampWidth(AUDIO_BSP_DEV_TYPE_PLAY, tmpUsr->dst_fmt.bps);
                            //AUDIO_PHY_SetSampRate(AUDIO_BSP_DEV_TYPE_PLAY, tmpUsr->dst_fmt.fs);
                            //AUDIO_PHY_Start(AUDIO_BSP_DEV_TYPE_PLAY, g_drvAudio->audio_ctrl_callback);
                            if((g_drvAudio->devIF == AUDIO_DEV_IF_SPDIF) && (tmpUsr->rawdata == 1))
                            {
                            	AUDIO_PHY_SetSampRate(AUDIO_BSP_DEV_TYPE_PLAY, tmpUsr->src_fmt.fs);
                                AUDIO_PHY_Start(AUDIO_BSP_DEV_TYPE_PLAY, g_drvAudio->audio_ctrl_callback, 1);
                            }
                            else
                            {
                            	AUDIO_PHY_SetSampRate(AUDIO_BSP_DEV_TYPE_PLAY, tmpUsr->dst_fmt.fs);
                                AUDIO_PHY_Start(AUDIO_BSP_DEV_TYPE_PLAY, g_drvAudio->audio_ctrl_callback, 0);
                            }
                            AUDIO_PHY_SetVolume(AUDIO_BSP_DEV_TYPE_PLAY, g_drvAudio->playvolume);
                        }
                    }

                    break;
                }

                case AUDIO_USR_MSG_FLUSH_BUF:
                {
                    tmpUsr = &pPlayDev->usr[(usr_msg >> 16) & 0xffff];
                    CircleBufFlush(&tmpUsr->buf);
                    break;
                }

                case AUDIO_USR_MSG_PAUS:
                {
                    //set the user status to be pause
                    pPlayDev->usr[(usr_msg >> 16) & 0xffff].status = AUDIO_DEV_STAT_PAUS;
                    //if the user is active user, pause hardware
                    if(((usr_msg >> 16) & 0xffff) == pPlayDev->activeUsrId)
                    {
                        //pause audio play device
                        AUDIO_PHY_Pause(AUDIO_BSP_DEV_TYPE_PLAY, AUDIO_DEV_STAT_PAUS);
                    }
                    break;
                }

                case AUDIO_USR_MSG_CONTI:
                {
                    //set the user status to be run
                    pPlayDev->usr[(usr_msg >> 16) & 0xffff].status = AUDIO_DEV_STAT_RUN;
                    //if the user is active user, continue the hardware
                    if(pPlayDev->activeUsrId == ((usr_msg >> 16) & 0xffff))
                    {
                        //continue audio play device
                        AUDIO_PHY_Pause(AUDIO_BSP_DEV_TYPE_PLAY, AUDIO_DEV_STAT_RUN);

                        AUDIO_PHY_SetVolume(AUDIO_BSP_DEV_TYPE_PLAY, g_drvAudio->playvolume);                        
                    }
                    break;
                }

                case AUDIO_USR_MSG_SWITCH_IF:
                {
                    if(!(pPlayDev->activeUsrId < 0))
                    {
                        //stop active user for change hardware interface
                        AUDIO_PHY_StopDma(AUDIO_BSP_DEV_TYPE_PLAY, tmpDma->hDma);
                        //change dma work devIF to un-loop
                        AUDIO_PHY_SetDma(AUDIO_BSP_DEV_TYPE_PLAY, tmpDma->hDma, 0, DMA_WORKMODE_UNLOOP);
                        AUDIO_PHY_Stop(AUDIO_BSP_DEV_TYPE_PLAY);
                        ENTER_CRITICAL(cpu_sr);
                        tmpDma->status = AUDIO_DEV_DMA_IDLE;
                        tmpDma->uWorkMode = DMA_WORKMODE_UNLOOP;
                        EXIT_CRITICAL(cpu_sr);

                        //process user pcm counter
                        if(pPlayDev->cur_pcm_cnt)
                        {
                            tmpUsr->pcm_cnt += pPlayDev->cur_pcm_cnt;
                        }
                        pPlayDev->cur_pcm_cnt = 0;
                        pPlayDev->stuf_pcm_cnt = 0;
                    }

                    //wait hardware interface
                    esKRNL_SemPend(pPlayDev->pSemIfChange, 500, &err);
                    if(err != OS_NO_ERR)
                    {
                        __wrn("Change interface time out!!!\n");
                    }

                    if(!(pPlayDev->activeUsrId < 0))
                    {
                        tmpUsr = &pPlayDev->usr[pPlayDev->activeUsrId];
                        tmpUsr->dst_fmt.chn = tmpUsr->src_fmt.chn;
                        tmpUsr->spdif_true_chn2  = 1;
                        if((g_drvAudio->devIF == AUDIO_DEV_IF_IIS) || (g_drvAudio->devIF == AUDIO_DEV_IF_SPDIF))
                        {
                            if(g_drvAudio->devIF == AUDIO_DEV_IF_SPDIF)
                            {
                                if(tmpUsr->src_fmt.chn == 1)
                                {
                                    tmpUsr->dst_fmt.chn = 2;
                                    tmpUsr->spdif_true_chn2  = 0;
                                }
                            }
                            switch(tmpUsr->src_fmt.fs)
                            {
                                case 8000:
                                case 16000:
                                case 32000:
                                    tmpUsr->dst_fmt.fs  = 48000;
                                    break;
                                case 11025:
                                case 22050:
                                    tmpUsr->dst_fmt.fs  = 44100;
                                    break;
                                case 12000:
                                case 24000:
                                    tmpUsr->dst_fmt.fs  = 48000;
                                    break;
                                case 44100:
                                case 48000:
                                case 64000:
                                case 88200:
                                case 96000:
                                //case 176400:
                                //case 192000:
                                //case 768000:
                                    tmpUsr->dst_fmt.fs = tmpUsr->src_fmt.fs;
                                    break;
                                default:
                                {
                                    __wrn("Audio sample rate can't support!\n");
                                    if(!(48000 % tmpUsr->src_fmt.fs) || !(tmpUsr->src_fmt.fs % 48000))
                                    {
                                        //resample to 48000 hz
                                        tmpUsr->dst_fmt.fs  = 48000;
                                    }
                                    else
                                    {
                                        //resample to 44100 hz
                                        tmpUsr->dst_fmt.fs  = 44100;
                                    }
                                    break;
                                }
                            }
                        }
                        else
                        {
                            switch(tmpUsr->src_fmt.fs)
                            {
                                case 88200:
                                case 176400:
                                    tmpUsr->dst_fmt.fs  = 44100;
                                    break;
                                case 96000:
                                case 192000:
                                case 768000:
                                    tmpUsr->dst_fmt.fs  = 48000;
                                    break;
                                case 8000:
                                case 16000:
                                case 32000:
                                case 11025:
                                case 22050:
                                case 44100:
                                case 12000:
                                case 24000:
                                case 48000:
                                    tmpUsr->dst_fmt.fs = tmpUsr->src_fmt.fs;
                                    break;
                                default:
                                {
                                    __wrn("Audio sample rate can't support!\n");
                                    if(!(24000 % tmpUsr->src_fmt.fs) || !(tmpUsr->src_fmt.fs % 24000))
                                    {
                                        //resample to 24000 hz
                                        tmpUsr->dst_fmt.fs  = 24000;
                                    }
                                    else if(!(32000 % tmpUsr->src_fmt.fs) || !(tmpUsr->src_fmt.fs % 32000))
                                    {
                                        //resample to 32000 hz
                                        tmpUsr->dst_fmt.fs  = 32000;
                                    }
                                    else if(!(22050 % tmpUsr->src_fmt.fs) || !(tmpUsr->src_fmt.fs % 22050))
                                    {
                                        //resample to 22050 hz
                                        tmpUsr->dst_fmt.fs  = 22050;
                                    }
                                    else
                                    {
                                        //resample to 32000 hz
                                        tmpUsr->dst_fmt.fs  = 32000;
                                    }
                                    break;
                                }
                            }
                        }
                        AUDIO_PHY_SetChannel(AUDIO_BSP_DEV_TYPE_PLAY, tmpUsr->dst_fmt.chn);
                        AUDIO_PHY_SetSampWidth(AUDIO_BSP_DEV_TYPE_PLAY, tmpUsr->dst_fmt.bps);
                        AUDIO_PHY_SetSampRate(AUDIO_BSP_DEV_TYPE_PLAY, tmpUsr->dst_fmt.fs);
                        AUDIO_PHY_Start(AUDIO_BSP_DEV_TYPE_PLAY, g_drvAudio->audio_ctrl_callback, 0);
                        AUDIO_PHY_SetVolume(AUDIO_BSP_DEV_TYPE_PLAY, g_drvAudio->playvolume);
                    }

                    //clear isr flag
                    pPlayDev->isr_flag = 0;
                    //set up user flag for reconfig audio
                    pPlayDev->usr_flag = (1<<pPlayDev->activeUsrId);
                    break;
                }

                case AUDIO_USR_MSG_RESTORE_FS:
                {
                    //restore sample rate, because maybe some other device has adjust audio pll
                    if(!(pPlayDev->activeUsrId < 0))
                    {
                        __wrn("Restore audio sample rate!\n");
                        tmpUsr = &pPlayDev->usr[pPlayDev->activeUsrId];
                        AUDIO_PHY_SetSampRate(AUDIO_BSP_DEV_TYPE_PLAY, tmpUsr->dst_fmt.fs);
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


	

        if((pPlayDev->activeUsrId < 0)
        || (pPlayDev->usr[pPlayDev->activeUsrId].status != AUDIO_DEV_STAT_RUN))
        {
            __msg("No active user or activue user is paused!\n");
            esKRNL_SemPost(pPlayDev->pSemDram);
            continue;
        }

        tmpUsr = &pPlayDev->usr[pPlayDev->activeUsrId];
        tmpBuf = &tmpUsr->buf;

        //get dma isr flag to a temp variable, avoid variable operation conflict
        ENTER_CRITICAL(cpu_sr);
        tmpIsrFlag = pPlayDev->isr_flag;
        pPlayDev->isr_flag = 0;
        EXIT_CRITICAL(cpu_sr);
	
        ///////////////////////////////
        //check if dma isr is comming//
        ///////////////////////////////
        
        if(tmpIsrFlag)
        {
            if( (tmpIsrFlag & AUDIO_DEV_DMA_HALF_ISR) && (tmpIsrFlag & AUDIO_DEV_DMA_END_ISR))
            {
				__wrn("audio half and end interrupt come at the same .....\n");
                ENTER_CRITICAL(cpu_sr);
                if(tmpDma->uWorkMode == DMA_WORKMODE_LOOP)
                {
                    //dma data buffer is full, dma loop
                    AUDIO_PHY_SetDma(AUDIO_BSP_DEV_TYPE_PLAY, tmpDma->hDma, 0, DMA_WORKMODE_UNLOOP);
                    tmpDma->uWorkMode = DMA_WORKMODE_UNLOOP;
                }
                //stop dma and reconfig again
                AUDIO_PHY_StopDma(AUDIO_BSP_DEV_TYPE_PLAY, tmpDma->hDma);
                tmpDma->status = AUDIO_DEV_DMA_IDLE;

                //process sample count
                if(pPlayDev->cur_pcm_cnt)
                {
                    tmpUsr->pcm_cnt += pPlayDev->cur_pcm_cnt;
                    pPlayDev->cur_pcm_cnt = 0;
                    pPlayDev->stuf_pcm_cnt = 0;
                }

                //clear isr flag, and set up user flag, try to resume dma again
                pPlayDev->usr_flag |= (1<<pPlayDev->activeUsrId);
                EXIT_CRITICAL(cpu_sr);
            }

            if(tmpIsrFlag & AUDIO_DEV_DMA_HALF_ISR)
            {
	  
                //clear half interrupt flag
                tmpIsrFlag &= ~AUDIO_DEV_DMA_HALF_ISR;
                {
                    //read audio data from user cache to dma buffer
                    if(0 == g_drvAudio->mute_flag)
                    {
                        tmpSampDataSize = CircleBufRead(tmpBuf, tmpDmaBuf0, tmpDmaHalfSize);
				//		__inf("CircleBufRead1\n");
                    }
                    else
                    {
                        tmpSampDataSize = CircleBufReadZero(tmpBuf, tmpDmaBuf0, tmpDmaHalfSize);
					//	__inf("CircleBufRead2\n",tmpSampDataSize);
                    }

                    tmpCnt0 = tmpSampDataSize/(tmpUsr->dst_fmt.chn * sizeof(__u16));//rest sample count to play
                    total_tmpCnt += tmpCnt0;//update total sample count 
                }

                if(tmpSampDataSize < tmpDmaHalfSize)
                {
                    DebugPrintf("1.there is not enough data buffer size = %d time=%d\n",tmpSampDataSize,esKRNL_TimeGet());
                    //record next data need be transfer
                    ENTER_CRITICAL(cpu_sr);
                    tmpDma->next_data = tmpDmaBuf0;
                    tmpDma->next_data_size = tmpSampDataSize;
                    if(tmpDma->uWorkMode == DMA_WORKMODE_LOOP)
                    {
                        //change dma work devIF to un-loop
                        AUDIO_PHY_SetDma(AUDIO_BSP_DEV_TYPE_PLAY, tmpDma->hDma, 1, DMA_WORKMODE_UNLOOP);
                        tmpDma->status = AUDIO_DEV_DMA_IDLE;
                        tmpDma->uWorkMode = DMA_WORKMODE_UNLOOP;
                    }
                    EXIT_CRITICAL(cpu_sr);
                }
                //process audio play channel devIF
                _ProcAudioChnMode(tmpUsr->dst_fmt.chn, tmpCnt0, tmpDmaBuf0);

                //flush cache for dma transfer data
                eLIBs_CleanFlushDCacheRegion(tmpDmaBuf0, tmpSampDataSize);

                if((tmpSampDataSize<<1) < tmpDmaHalfSize)//user data size is too small, then stop it
                {
                    __inf("HALF.tmpSampDataSize=%d,tmpDmaHalfSize=%d.\n", tmpSampDataSize, tmpDmaHalfSize);
                    tmpDma->status = AUDIO_DEV_DMA_IDLE;//set IDLE before stop, if idle, will restart if data enough
                    AUDIO_PHY_StopDma(AUDIO_BSP_DEV_TYPE_PLAY, tmpDma->hDma);
                }

	     }

            if(tmpIsrFlag & AUDIO_DEV_DMA_END_ISR)
            {

                tmpIsrFlag &= ~AUDIO_DEV_DMA_END_ISR;

                //process user sample count
                ENTER_CRITICAL(cpu_sr);
                if(pPlayDev->cur_pcm_cnt)
                {
                    tmpUsr->pcm_cnt += pPlayDev->cur_pcm_cnt;
                }
                pPlayDev->cur_pcm_cnt = 0;
                pPlayDev->stuf_pcm_cnt = 0;
                EXIT_CRITICAL(cpu_sr);

                {
                    //read audio data from user cache to dma buffer
                    if(0 == g_drvAudio->mute_flag)
                    {
                        tmpSampDataSize = CircleBufRead(tmpBuf, tmpDmaBuf1, tmpDmaHalfSize);
                    }
                    else
                    {
                        tmpSampDataSize = CircleBufReadZero(tmpBuf, tmpDmaBuf1, tmpDmaHalfSize);
                    }
                    tmpCnt1 = tmpSampDataSize/(tmpUsr->dst_fmt.chn * sizeof(__u16));
                }
                pPlayDev->cur_pcm_cnt = tmpCnt1 + total_tmpCnt;
                //process audio play channel devIF
                total_tmpCnt = 0;

                if(tmpSampDataSize < tmpDmaHalfSize)
                {
                    DebugPrintf("2.there is not enough data buffer size = %d time=%d\n",tmpSampDataSize,esKRNL_TimeGet());
                    //set the last buffer to zero
                    eLIBs_memset(tmpDmaBuf1+tmpSampDataSize, 0, tmpDmaHalfSize-tmpSampDataSize);
                    pPlayDev->stuf_pcm_cnt = (tmpDmaHalfSize-tmpSampDataSize)/(tmpUsr->dst_fmt.chn * sizeof(__u16));
                }

                _ProcAudioChnMode(tmpUsr->dst_fmt.chn, tmpCnt1, tmpDmaBuf1);
                //flush cache for dma transfer data
                eLIBs_CleanFlushDCacheRegion(tmpDmaBuf1, tmpDmaHalfSize);

                if(tmpSampDataSize < tmpDmaHalfSize)
                {
                    //cancel dma loop work devIF
                    ENTER_CRITICAL(cpu_sr);
                    if(tmpDma->uWorkMode == DMA_WORKMODE_LOOP)
                    {
                        //change dma work devIF to un-loop
                        AUDIO_PHY_SetDma(AUDIO_BSP_DEV_TYPE_PLAY, tmpDma->hDma, 0, DMA_WORKMODE_UNLOOP);
                        tmpDma->uWorkMode = DMA_WORKMODE_UNLOOP;
                     }
                    EXIT_CRITICAL(cpu_sr);
                }

                if((tmpSampDataSize<<1) < tmpDmaHalfSize)
                {
                    __inf("END.tmpSampDataSize=%d,tmpDmaHalfSize=%d.\n", tmpSampDataSize, tmpDmaHalfSize);
                    tmpDma->status = AUDIO_DEV_DMA_IDLE;//set IDLE before stop, if idle, will restart if data enough
                    AUDIO_PHY_StopDma(AUDIO_BSP_DEV_TYPE_PLAY, tmpDma->hDma);
                }
            }
        }


  		//////////////////////////////////////////
        //audio play main task is wakeup by user//
        /////////////////////////////////////////
        if(pPlayDev->usr_flag)
        {
            //ignore the un-active user
            for(i=0; i<AUDIO_PLAY_USER_MAX; i++)
            {
                if((pPlayDev->usr_flag & (1<<i)) && (i != pPlayDev->activeUsrId))
                {
                    //mask un-active usr off
                    pPlayDev->usr_flag &= ~(1<<i);
                }
            }

            //if flag for active user is set up
            if(!(pPlayDev->usr_flag & (1<<pPlayDev->activeUsrId)))
            {
                //no user need be responsed
                esKRNL_SemPost(pPlayDev->pSemDram);
                continue;
            }




            //user has send some data, check if need start audio play dma
            if(tmpDma->status == AUDIO_DEV_DMA_IDLE)
            {
                //process last pcm sample count
                ENTER_CRITICAL(cpu_sr);
                if(pPlayDev->cur_pcm_cnt)
                {
                    tmpUsr->pcm_cnt += pPlayDev->cur_pcm_cnt;
                }
                pPlayDev->cur_pcm_cnt = 0;
                pPlayDev->stuf_pcm_cnt = 0;
                total_tmpCnt = 0;
                EXIT_CRITICAL(cpu_sr);

                if(pPlayDev->masterUsrId == pPlayDev->activeUsrId)
                {
                    __u32 bufdatasize;

                    bufdatasize = CircleBufQuerySize(tmpBuf, AUDIO_DEV_QUERY_BUF_SIZE_DATA);
                    // if data is enough to fill total tmpDmabuf, loop dma will be started
		    
		    		if(bufdatasize >= tmpDmaHalfSize*DMA_SIZE)
		           	{
		             	tmpUsr->playDataEnd = 0;
		                {
		                    //read audio data to dam whole buffer
		                    if(0 == g_drvAudio->mute_flag)
		                    {
		                        tmpSampDataSize = CircleBufRead(tmpBuf, tmpDmaBuf0, tmpDmaHalfSize*2);
		                    }
		                    else
		                    {
		                        tmpSampDataSize = CircleBufReadZero(tmpBuf, tmpDmaBuf0, tmpDmaHalfSize*2);
		                    }
		                    pPlayDev->cur_pcm_cnt = tmpSampDataSize/(tmpUsr->dst_fmt.chn * sizeof(__u16));
		                }

		                //process audio play channel devIF
		                {
		                    _ProcAudioChnMode(tmpUsr->dst_fmt.chn, pPlayDev->cur_pcm_cnt, tmpDmaBuf0);
		                }

		                //flush cache for dma transfer data
		                eLIBs_CleanFlushDCacheRegion(tmpDmaBuf0, tmpSampDataSize);


					//dma data buffer is full, dma loop
		                AUDIO_PHY_SetDma(AUDIO_BSP_DEV_TYPE_PLAY, tmpDma->hDma, 1, DMA_WORKMODE_LOOP);
		                tmpDma->uWorkMode = DMA_WORKMODE_LOOP;

		                //modify by kevin, 2010-8-30 12:23
		                //if the data size is small, the iterrupt may be comming
		                //before set the variable of "tmpDma->status"
		                ENTER_CRITICAL(cpu_sr);
						
		                AUDIO_PHY_StartDma(AUDIO_BSP_DEV_TYPE_PLAY, tmpDma->hDma, tmpDmaBuf0, tmpSampDataSize);
#ifdef DBUG_AUDIO_PLAY
		                CircleBufDebugSize(tmpBuf);
						DebugPrintf("bufdatasize:tmpDmaHalfSize[%d/%d]\n",bufdatasize,tmpDmaHalfSize);			
#endif
						tmpDma->status = AUDIO_DEV_DMA_RUN;
		                EXIT_CRITICAL(cpu_sr);

				    }
            		else if((bufdatasize) && (tmpUsr->playDataEnd))
				    {
		                        tmpUsr->playDataEnd = 0;
		                        {
		                            //read audio data to dam whole buffer

		                            if(0 == g_drvAudio->mute_flag)
		                            {
		                                tmpSampDataSize = CircleBufRead(tmpBuf, tmpDmaBuf0, bufdatasize);
		                            }
		                            else
		                            {
		                                tmpSampDataSize = CircleBufReadZero(tmpBuf, tmpDmaBuf0, bufdatasize);
		                            }
		                            pPlayDev->cur_pcm_cnt = tmpSampDataSize/(tmpUsr->dst_fmt.chn * sizeof(__u16));
		                        }

					
					//eLIBs_memset(tmpDmaBuf0+tmpSampDataSize,0,tmpDmaHalfSize*2-tmpSampDataSize);
					
		                        //process audio play channel devIF
		                        {
		                            _ProcAudioChnMode(tmpUsr->dst_fmt.chn, pPlayDev->cur_pcm_cnt, tmpDmaBuf0);
		                        }

		                        //flush cache for dma transfer data
		                        eLIBs_CleanFlushDCacheRegion(tmpDmaBuf0, tmpSampDataSize);

		                        //dma data buffer is not full, do not need dma loop
		                        AUDIO_PHY_SetDma(AUDIO_BSP_DEV_TYPE_PLAY, tmpDma->hDma, 1, DMA_WORKMODE_UNLOOP);
		                        tmpDma->uWorkMode = DMA_WORKMODE_UNLOOP;

		                        //modify by kevin, 2010-8-30 12:23
		                        //if the data size is small, the iterrupt may be comming
		                        //before set the variable of "tmpDma->status"

		                        ENTER_CRITICAL(cpu_sr);
		                        AUDIO_PHY_StartDma(AUDIO_BSP_DEV_TYPE_PLAY, tmpDma->hDma, tmpDmaBuf0, tmpSampDataSize);
		                        CircleBufDebugSize(tmpBuf);
								tmpDma->status = AUDIO_DEV_DMA_RUN;
		                        EXIT_CRITICAL(cpu_sr);
		                    }	
                    else
                    {
                        //get no data, clear user flag
                        pPlayDev->usr_flag = 0;
                    }
                }
                else
                {
                    {
                        //read audio data to dam whole buffer
                        if(0 == g_drvAudio->mute_flag)
                        {
                            tmpSampDataSize = CircleBufRead(tmpBuf, tmpDmaBuf0, tmpDmaHalfSize*2);
                        }
                        else
                        {
                            tmpSampDataSize = CircleBufReadZero(tmpBuf, tmpDmaBuf0, tmpDmaHalfSize*2);
                        }
                        pPlayDev->cur_pcm_cnt = tmpSampDataSize/(tmpUsr->dst_fmt.chn * sizeof(__u16));
                    }
                    //process audio play channel devIF
                    {
                        _ProcAudioChnMode(tmpUsr->dst_fmt.chn, pPlayDev->cur_pcm_cnt, tmpDmaBuf0);
                    }

                    if(tmpSampDataSize)
                    {
                        //flush cache for dma transfer data
                        eLIBs_CleanFlushDCacheRegion(tmpDmaBuf0, tmpSampDataSize);
                        //check if dma buffer is full
                        if(tmpSampDataSize >= tmpDmaHalfSize*DMA_SIZE)
                        {
                            //dma data buffer is full, dma loop
                            AUDIO_PHY_SetDma(AUDIO_BSP_DEV_TYPE_PLAY, tmpDma->hDma, 1, DMA_WORKMODE_LOOP);
                            tmpDma->uWorkMode = DMA_WORKMODE_LOOP;
                        }
                        else
                        {
                            //dma data buffer is not full, dma unloop
                            AUDIO_PHY_SetDma(AUDIO_BSP_DEV_TYPE_PLAY, tmpDma->hDma, 1, DMA_WORKMODE_UNLOOP);
                            tmpDma->uWorkMode = DMA_WORKMODE_UNLOOP;
                        }
                        //before set the variable of "tmpDma->status"
                        ENTER_CRITICAL(cpu_sr);
                        AUDIO_PHY_StartDma(AUDIO_BSP_DEV_TYPE_PLAY, tmpDma->hDma, tmpDmaBuf0, tmpSampDataSize);
                        CircleBufDebugSize(tmpBuf);
						tmpDma->status = AUDIO_DEV_DMA_RUN;
                        EXIT_CRITICAL(cpu_sr);
                    }
                    else
                    {
                        //get no data, clear user flag
                        pPlayDev->usr_flag = 0;
                    }
                }

            }
           else
            {
                //dma is running, if dma is under loop devIF, clear user flag, it will drive
                //by dma isr
                if(tmpDma->uWorkMode == DMA_WORKMODE_LOOP)
                {
                    pPlayDev->usr_flag = 0;
                }
            }
        }
        esKRNL_SemPost(pPlayDev->pSemDram);
        continue;
    }

    _audio_play_task_exit:

    __inf("-------------------- audio play main task end!\n");

    esKRNL_TDel(EXEC_prioself);
}


