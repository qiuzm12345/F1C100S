/*
*********************************************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*                                             audio driver Module
*
*                                    (c) Copyright 2008-2009, kevin China
*                                             All Rights Reserved
*
* File    : audio_rec.c
* By      : kevin
* Version : V1.0
* Date    : 2009-5-11 15:36
*********************************************************************************************************
*/
#include "audio_rec_i.h"

extern __s32 AUDIO_PLAY_SendMsg(void *msg);
#if TEST_SAVE_MIC_DATA
ES_FILE* g_fp_rec1 = NULL;
ES_FILE* g_fp_rec2 = NULL;
ES_FILE* g_fp_rec_src = NULL;

#endif

extern ES_FILE* g_fp_play_dat2;


__audio_rec_dev_t      *audio_rec_dev = 0;

#if REC_SAMPLE_CNT
extern __u32 g_sample_cnt;
#endif

#if AUDIO_CAL_ENERGY
extern __s32 g_energy;
#endif

/*
*********************************************************************************************************
*                           CALL-BACK FUNCTION FOR CONTROL DRAM ACCESS
*
*Description: call-back function for control dram acess.
*
*Arguments  : none;
*
*Return     : result;
*               EPDK_OK/EPDK_FAIL;
*********************************************************************************************************
*/
static __s32  cb_DramAccess(__u32 cmd, __s32 aux)
{
	#if AUDIO_REC_DMA_USE_SRAM
	;
	#else
	__u8    err;

	switch(cmd)
	{
		case DRAM_ACCESS_DISABLE_REQ:
		{
			//wait audio record main task release
			esKRNL_SemPend(audio_rec_dev->pSemDram, 0, &err);
			//pause audio play device
			if(AUDIO_DEV_STAT_RUN == audio_rec_dev->status)
			{
				//pause audio play device to avoid dram request
				AUDIO_PHY_Pause(AUDIO_BSP_DEV_TYPE_REC, AUDIO_DEV_STAT_PAUS);
			}

			break;
		}

		case DRAM_ACCESS_DISABLE_CANCEL:
		{
			//check if need restore audio record device
			if(AUDIO_DEV_STAT_RUN == audio_rec_dev->status)
			{
				AUDIO_PHY_Pause(AUDIO_BSP_DEV_TYPE_REC, AUDIO_DEV_STAT_RUN);
			}
			esKRNL_SemPost(audio_rec_dev->pSemDram);

			break;
		}

		default:
		{
			break;
		}
	}
	#endif

	return EPDK_OK;
}

extern __s32 recorder_dma_half_isr(void* arg);
extern __s32 recorder_dma_end_isr(void* arg);

/*
*********************************************************************************************************
*                           REQUEST RESOURCE FOR AUDIO RECORD DEVICE
*
*Description: request resource for audio record device.
*
*Arguments  : none;
*
*Return     : result;
*               EPDK_OK,    request resource for audio record device successed;
*               EPDK_FAIL,  request resource for audio recrod device failed;
*********************************************************************************************************
*/
static __s32 ReqResForRecDev(void)
{
	//request dma resource for audio recorder
	__audio_dev_dma_para_t* pDmaPara = NULL;
	__hdle hDma = NULL;

	eLIBs_printf("ReqResForRecDev XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX\n");
#if TEST_SAVE_MIC_DATA
	if(NULL == g_fp_rec1)
	{
		g_fp_rec1 = eLIBs_fopen("f:\\rec_1.pcm", "wb");
		if(NULL == g_fp_rec1)
		{
			__wrn("create pcm test file1 fail...\n");
		}
	}

	if(NULL == g_fp_rec2)
	{
		g_fp_rec2 = eLIBs_fopen("f:\\rec_2.pcm", "wb");
		if(NULL == g_fp_rec2)
		{
			__wrn("create pcm test file2 fail...\n");
		}
	}

	 if(NULL == g_fp_rec_src)
	{
		g_fp_rec_src = eLIBs_fopen("f:\\rec_src.pcm", "rb");
		if(NULL == g_fp_rec_src)
		{
			eLIBs_printf("create pcm test g_fp_rec_src fail...\n");
		}
		else
		{
			eLIBs_printf("create pcm test g_fp_rec_src ok...\n");
		}
	}

	 if(NULL == g_fp_play_dat2)
	{
		g_fp_play_dat2 = eLIBs_fopen("f:\\dump2.pcm", "wb");
		if(NULL == g_fp_play_dat2)
		{
			eLIBs_printf("create pcm test dump2 fail...\n");
		}
		else
		{
			eLIBs_printf("create pcm test dump2 ok...\n");
		}
	}

	 if(NULL == g_fp_play_dat)
	{
		g_fp_play_dat = eLIBs_fopen("f:\\play_dat.pcm", "wb");
		if(NULL == g_fp_play_dat)
		{
			eLIBs_printf("create pcm test play_dat fail...\n");
		}
		else
		{
			eLIBs_printf("create pcm test play_dat ok...\n");
		}
	}




#endif

	//request memory for audio rec device handle
	audio_rec_dev = esMEMS_Malloc(0, sizeof(__audio_rec_dev_t));
	if(!audio_rec_dev)
	{
		__wrn("request memory for audio rec device handle failed!\n");
		return EPDK_FAIL;
	}
	eLIBs_memset(audio_rec_dev, 0, sizeof(__audio_rec_dev_t));

#if AUDIO_SUPPORT_ECHO
	audio_rec_dev->support_echo = 0;

	//default value
	audio_rec_dev->fmt.chn = 1;
	audio_rec_dev->fmt.bps = 16;
	audio_rec_dev->fmt.fs  = 48000;

	audio_rec_dev->echo_delay_num = 0;
	audio_rec_dev->echo_delay_time = 0;

	audio_rec_dev->echo_pitch_mode = 0xff;//默认用户模式
	audio_rec_dev->echo_pitch_level = 0;//不变调


	///////混响默认参数
	audio_rec_dev->echo_delay[0] =  30;
	audio_rec_dev->echo_delay[1] =  60;
	audio_rec_dev->echo_delay[2] =  180;
	audio_rec_dev->echo_delay[3] =  210;
	audio_rec_dev->echo_delay[4] =  330;
	audio_rec_dev->echo_delay[5] =  360;
	audio_rec_dev->echo_delay[6] =  510;
	audio_rec_dev->echo_delay[7] =  540;
	audio_rec_dev->echo_delay[8] =  690;
	audio_rec_dev->echo_delay[9] =  720;
	audio_rec_dev->echo_delay[10] =  870;
	audio_rec_dev->echo_delay[11] =  900;
	audio_rec_dev->echo_delay[12] =  1050;
	audio_rec_dev->echo_delay[13] =  1080;
	audio_rec_dev->echo_delay[14] =  1230;
	audio_rec_dev->echo_delay[15] =  1260;


	audio_rec_dev->echo_decay[0] =   50;
	audio_rec_dev->echo_decay[1] =   10;
	audio_rec_dev->echo_decay[2] =   40;
	audio_rec_dev->echo_decay[3] =   10;
	audio_rec_dev->echo_decay[4] =   30;
	audio_rec_dev->echo_decay[5] =   10;
	audio_rec_dev->echo_decay[6] =   20;
	audio_rec_dev->echo_decay[7] =   10;
	audio_rec_dev->echo_decay[8] =   10;
	audio_rec_dev->echo_decay[9] =   8;
	audio_rec_dev->echo_decay[10] = 6;
	audio_rec_dev->echo_decay[11] = 5;
	audio_rec_dev->echo_decay[12] = 4;
	audio_rec_dev->echo_decay[13] = 3;
	audio_rec_dev->echo_decay[14] = 2;
	audio_rec_dev->echo_decay[15] = 1;
	////////

	audio_rec_dev->echo_UserEQ_enable = 0;
	audio_rec_dev->echo_UserEQ[0] = 0;
	audio_rec_dev->echo_UserEQ[1] = 0;
	audio_rec_dev->echo_UserEQ[2] = 0;
	audio_rec_dev->echo_UserEQ[3] = 0;
	audio_rec_dev->echo_UserEQ[4] = 0;
	audio_rec_dev->echo_UserEQ[5] = 4;
	audio_rec_dev->echo_UserEQ[6] = 5;
	audio_rec_dev->echo_UserEQ[7] = 0;
	audio_rec_dev->echo_UserEQ[8] = 0;
	audio_rec_dev->echo_UserEQ[9] = 0;

	audio_rec_dev->eq_buf_size = AUDIO_REC_DMA_BUF_SIZE/2*2;
	audio_rec_dev->pbuf_EQ = esMEMS_Palloc(audio_rec_dev->eq_buf_size/1024,  \
		MEMS_PALLOC_MODE_BND_NONE | MEMS_PALLOC_MODE_BNK_NONE);
	if(!audio_rec_dev->pbuf_EQ)
	{
		eLIBs_printf("audio_rec_dev->pbuf_EQ is NULL.\n");
		return EPDK_FAIL;
	}
#endif

	//open audio rec device physic interface
	if(AUDIO_PHY_Open(AUDIO_BSP_DEV_TYPE_REC) != EPDK_OK)
	{
		__wrn("Open audio rec device failed!\n");
		return EPDK_FAIL;
	}

	//request dma resource for audio rec
	pDmaPara = &(audio_rec_dev->dma);
	pDmaPara->hDma = esDMA_Request("audio_recorder", CSP_DMAC_DMATYPE_NORMAL);
	hDma    = pDmaPara->hDma;
	if (!hDma){
		__wrn("Request dma for rec device failed!\n");
		return EPDK_FAIL;
	}

	pDmaPara->status    = AUDIO_DEV_DMA_IDLE;
	pDmaPara->uWorkMode = AUDIO_DEV_DMA_IDLE;
	pDmaPara->uBufSize  = AUDIO_REC_DMA_BUF_SIZE;

	//request memory for audio rec dma to cache audio sample
#if AUDIO_REC_DMA_USE_SRAM
	audio_rec_dev->dma.pBuf = (__u8 *)AUDIO_REC_DMA_BUF;
#else
	audio_rec_dev->dma.pBuf = esMEMS_Palloc(audio_rec_dev->dma.uBufSize/1024,  \
		MEMS_PALLOC_MODE_BND_NONE | MEMS_PALLOC_MODE_BNK_NONE);
	if(!audio_rec_dev->dma.pBuf)
	{
		__wrn("Palloc buffer for audio rec dma buffer failed!\n");
		return EPDK_FAIL;
	}
#endif

	audio_rec_dev->low_pass_fs = 0;
	audio_rec_dev->low_pass_init = 0;



#if AUDIO_REC_FIXED_FS
	audio_rec_dev->fixed_fs = 48000;//22050;
	audio_rec_dev->fixed_bps = 16;
	audio_rec_dev->fixed_chn = 1;
	audio_rec_dev->rec_fixed_resample_buf_size = AUDIO_REC_DMA_BUF_SIZE*48/8;//resample 算法需要，加大buffer多一倍
	audio_rec_dev->prec_fixed_resample_buf = esMEMS_Palloc(audio_rec_dev->rec_fixed_resample_buf_size/1024,  \
		MEMS_PALLOC_MODE_BND_NONE | MEMS_PALLOC_MODE_BNK_NONE);
	if(NULL == audio_rec_dev->prec_fixed_resample_buf)
	{
		__wrn("palloc for fixed resample buffer fail...\n");
		return EPDK_FAIL;
	}
#endif


#if AUDIO_SUPPORT_ECHO

/*
#if ECHO_CANCEL_EN
	audio_rec_dev->ref_buf_size = AUDIO_REC_DMA_BUF_SIZE/2;
	audio_rec_dev->pref_buf = esMEMS_Palloc(audio_rec_dev->ref_buf_size/1024,  \
		MEMS_PALLOC_MODE_BND_NONE | MEMS_PALLOC_MODE_BNK_NONE);
	if(NULL == audio_rec_dev->pref_buf)
	{
		__wrn("palloc buffer for echo ref buffer fail...\n");
		return EPDK_FAIL;
	}

	eLIBs_memset(audio_rec_dev->pref_buf, 0, audio_rec_dev->ref_buf_size);
#endif
*/

	audio_rec_dev->echo_buf_size = AUDIO_REC_ECHO_BUF_SIZE;

	if(CircleBufCreate(&audio_rec_dev->echo_buf, audio_rec_dev->echo_buf_size) != EPDK_OK)
	{
		__wrn("Create circle buffer for audio rec device failed!\n");
		return EPDK_FAIL;
	}

	audio_rec_dev->rec_resample_buf_size = AUDIO_REC_DMA_BUF_RESAMPLE_SIZE*2;//pitch 算法需要，加大buffer多一倍
	audio_rec_dev->prec_resample_buf = esMEMS_Palloc(audio_rec_dev->rec_resample_buf_size/1024,  \
		MEMS_PALLOC_MODE_BND_NONE | MEMS_PALLOC_MODE_BNK_NONE);
	if(NULL == audio_rec_dev->prec_resample_buf)
	{
		__wrn("palloc for dma resample buffer fail...\n");
		return EPDK_FAIL;
	}

	eLIBs_memset(&audio_rec_dev->nEchoEffect, 0, sizeof(audio_echo_effect));
	AudioECHOStart(&audio_rec_dev->nEchoEffect);

	audio_rec_dev->rec_gain = 20;

	#if 0//test 112350
		audio_rec_dev->rec_gain = 3;
	#endif

#endif

	//register audio play dma isr
	esDMA_RegDmaHdler(hDma, CSP_DMA_TRANSFER_HALF_INT, recorder_dma_half_isr, 0);
	esDMA_RegDmaHdler(hDma, CSP_DMA_TRANSFER_END_INT, recorder_dma_end_isr, 0);
	esDMA_EnableINT(hDma, CSP_DMA_TRANSFER_END_INT);
	esDMA_EnableINT(hDma, CSP_DMA_TRANSFER_HALF_INT);

	//register dram access for dma
	audio_rec_dev->dma.hDramUsrHdl = esMEM_RegDramAccess(DRAM_DEVICE_NDMA, cb_DramAccess);

	//create sampore for wakeup task by isr or user task
	audio_rec_dev->pSemProc = esKRNL_SemCreate(0);
	if(!audio_rec_dev->pSemProc)
	{
		__wrn("Create seamaphore for audio rec device failed!\n");
		return EPDK_FAIL;
	}

	//create sampore for protect hardware interface change
	audio_rec_dev->pSemIfChange = esKRNL_SemCreate(0);
	if(!audio_rec_dev->pSemIfChange)
	{
		__wrn("Create seamaphore for audio rec device failed!\n");
		return EPDK_FAIL;
	}

	//create semphore for proctec dram access
	audio_rec_dev->pSemDram = esKRNL_SemCreate(1);
	if(!audio_rec_dev->pSemDram)
	{
		__wrn("Create semaphore for audio record device failed!\n");
		return EPDK_FAIL;
	}

	//create message queue for send message to main task
	audio_rec_dev->msg = esKRNL_QCreate(AUDIO_REC_MSGQ_SIZE);
	if(!audio_rec_dev->msg)
	{
		__wrn("Create message queue for audio rec device failed!\n");
		return EPDK_FAIL;
	}

	//request resource init some parameter for user to rec audio
	if(CircleBufCreate(&audio_rec_dev->buf, AUDIO_REC_USR_BUF_SIZE) != EPDK_OK)
	{
		__wrn("Create circle buffer for audio rec device failed!\n");
		return EPDK_FAIL;
	}

	//create main task for audio rec
	audio_rec_dev->main_task_prio = esKRNL_TCreate( audio_rec_task,
													 0,
													 0x800,
													 KRNL_priolevel1);

	if(!audio_rec_dev->main_task_prio)
	{
		__wrn("create task for audio rec device failed!\n");
		return EPDK_FAIL;
	}
	__inf("----------------- audio rec device task prio:%x\n", audio_rec_dev->main_task_prio);

	return EPDK_OK;
}


/*
*********************************************************************************************************
*                           REQUEST RESOURCE FOR AUDIO RECORD DEVICE
*
*Description: release audio record device resource.
*
*Arguments  : none;
*
*Return     : result;
*               EPDK_OK,    release audio record device resource successed;
*               EPDK_FAIL,  release audio recrod device resource failed;
*********************************************************************************************************
*/
static __s32 RelRecDevRes(void)
{
	__s32       i;
	__u8        err;
	__audio_dev_dma_para_t* pDmaPara = NULL;
	__hdle hDma = NULL;


	eLIBs_printf("RelRecDevRes XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX\n");
	ECHO_PLAYREC_SEM_PEND
	if(!audio_rec_dev)
	{
		ECHO_PLAYREC_SEM_POST
		return EPDK_OK;
	}
	ECHO_PLAYREC_SEM_POST

	//if audio rec main task has been created, delete it
	if(audio_rec_dev->main_task_prio)
	{
		i = 0;
		//wake up audio rec device main task, and wait it exit
		esKRNL_TimeDlyResume(audio_rec_dev->main_task_prio);
		while(esKRNL_TDelReq(audio_rec_dev->main_task_prio) != OS_TASK_NOT_EXIST)
		{
			i++;
			if(i == 1000)
			{
				__wrn("wait audio rec device main task exit failed, kill it!!\n");
				//wait audio rec main task exit failed, kill it
				esKRNL_TDel(audio_rec_dev->main_task_prio);
				audio_rec_dev->main_task_prio = 0;
				break;
			}
			esKRNL_TimeDlyResume(audio_rec_dev->main_task_prio);
			esKRNL_TimeDly(1);
		}
	}

	ECHO_PLAYREC_SEM_PEND

	//release memory resource
	CircleBufDestroy(&audio_rec_dev->buf);

	//delete semaphore
	if(audio_rec_dev->pSemProc)
	{
		esKRNL_SemDel(audio_rec_dev->pSemProc, OS_DEL_ALWAYS, &err);
		audio_rec_dev->pSemProc = 0;
	}
	if(audio_rec_dev->pSemIfChange)
	{
		esKRNL_SemDel(audio_rec_dev->pSemIfChange, OS_DEL_ALWAYS, &err);
		audio_rec_dev->pSemIfChange = 0;
	}
	if(audio_rec_dev->pSemDram)
	{
		esKRNL_SemDel(audio_rec_dev->pSemDram, OS_DEL_ALWAYS, &err);
		audio_rec_dev->pSemDram = 0;
	}

	//delete message queue
	if(audio_rec_dev->msg)
	{
		esKRNL_QDel(audio_rec_dev->msg, 0, &err);
		audio_rec_dev->msg = 0;
	}

	//unregister device from dram driver
	if(audio_rec_dev->dma.hDramUsrHdl)
	{
		esMEM_UnRegDramAccess(audio_rec_dev->dma.hDramUsrHdl);
		audio_rec_dev->dma.hDramUsrHdl = 0;
	}

	//release dma resource
	pDmaPara    = &(audio_rec_dev->dma);
	hDma        = pDmaPara->hDma;
	if (hDma)
	{
		esDMA_DisableINT(hDma, CSP_DMA_TRANSFER_HALF_INT);
		esDMA_DisableINT(hDma, CSP_DMA_TRANSFER_END_INT);
		esDMA_UnregDmaHdler(hDma, CSP_DMA_TRANSFER_HALF_INT, recorder_dma_half_isr);
		esDMA_UnregDmaHdler(hDma, CSP_DMA_TRANSFER_END_INT, recorder_dma_end_isr);

		//release dma buffer
		if(audio_rec_dev->dma.pBuf)
		{
#if AUDIO_REC_DMA_USE_SRAM
			;
#else
			esMEMS_Pfree(audio_rec_dev->dma.pBuf, audio_rec_dev->dma.uBufSize/1024);
#endif
			audio_rec_dev->dma.pBuf = 0;
			audio_rec_dev->dma.uBufSize = 0;
		}

		esDMA_Release(hDma);
		pDmaPara->hDma = hDma = NULL;
	}

#if AUDIO_SUPPORT_ECHO
	CircleBufDestroy(&audio_rec_dev->echo_buf);
	AudioECHOStop(&audio_rec_dev->nEchoEffect);

/*
#if ECHO_CANCEL_EN
	if(audio_rec_dev->pref_buf)
	{
		esMEMS_Pfree(audio_rec_dev->pref_buf, audio_rec_dev->ref_buf_size/1024);
		audio_rec_dev->pref_buf = NULL;
	}
#endif
*/

	if(audio_rec_dev->prec_resample_buf)
	{
		esMEMS_Pfree(audio_rec_dev->prec_resample_buf, audio_rec_dev->rec_resample_buf_size/1024);
		audio_rec_dev->prec_resample_buf = NULL;
	}

   if(audio_rec_dev->pbuf_EQ)
	{
		esMEMS_Pfree(audio_rec_dev->pbuf_EQ, audio_rec_dev->eq_buf_size/1024);
		audio_rec_dev->pbuf_EQ = NULL;
	}


#endif

	//close audio physic rec device
	AUDIO_PHY_Close(AUDIO_BSP_DEV_TYPE_REC);


#if AUDIO_REC_FIXED_FS

		if(audio_rec_dev->prec_fixed_resample_buf)
		{
			esMEMS_Pfree(audio_rec_dev->prec_fixed_resample_buf, audio_rec_dev->rec_fixed_resample_buf_size/1024);
			audio_rec_dev->prec_fixed_resample_buf = NULL;
		}
#endif


	/* free audio_rec_dev controller handle memory*/
	if(audio_rec_dev)
	{
		esMEMS_Mfree(0,audio_rec_dev);
		audio_rec_dev = NULL ;
	}

#if TEST_SAVE_MIC_DATA
		if(g_fp_rec1)
		{
			eLIBs_printf("g_fp_rec1 close.\n");
			eLIBs_fclose(g_fp_rec1);
			g_fp_rec1 = NULL;
		}

		if(g_fp_rec2)
		{
			eLIBs_printf("g_fp_rec2 close.\n");
			eLIBs_fclose(g_fp_rec2);
			g_fp_rec2 = NULL;
		}
#endif

	ECHO_PLAYREC_SEM_POST


	return EPDK_OK;
}


/*
*********************************************************************************************************
*                           AUDIO REC DEVICE INIT
*
*Description: audio rec device init.
*
*Arguments  : none;
*
*Return     : result;
*               EPDK_OK,    audio rec device init successed;
*               EPDK_FAIL,  audio rec device init failed;
*********************************************************************************************************
*/
__s32 AUDIO_REC_MInit(void)
{
	return EPDK_OK;
}


/*
*********************************************************************************************************
*                           AUDIO REC DEVICE EXIT
*
*Description: audio rec device exit.
*
*Arguments  : none;
*
*Return     : result;
*               EPDK_OK,    exit audio rec device successed;
*               EPDK_FAIL,  exit audio rec device failed;
*********************************************************************************************************
*/
__s32 AUDIO_REC_MExit(void)
{
	return EPDK_OK;
}


/*
*********************************************************************************************************
*                           AUDIO REC DEVICE MODULE OPEN
*
*Description: audio rec device module open.
*
*Arguments  : open_arg  audio device type;
*             mode      not care.
*
*Return     : hanle of audio rec device;
*               0,  open audio rec device failed;
*              !0,  open audio rec device successed.
*********************************************************************************************************
*/
__hdle AUDIO_REC_MOpen(void * open_arg, __u32 mode)
{
	ECHO_PLAYREC_SEM_PEND

	if(audio_rec_dev)
	{
		ECHO_PLAYREC_SEM_POST
		__wrn("audio rec device has been requested by some one already!\n");
		return 0;
	}

	DebugPrintf("**************begin AUDIO_REC_MOpen \n");

	//request resource for audio record device
	if(ReqResForRecDev() != EPDK_OK)
	{
		__wrn("Request resource for audio record device failed!\n");
		//release some resource that has been requested
		RelRecDevRes();

		ECHO_PLAYREC_SEM_POST
		return 0;
	}

	//init audio record device status to idle
	audio_rec_dev->status = AUDIO_DEV_STAT_IDLE;
	//set record volume to default value
	audio_rec_dev->volume = g_drvAudio->recvolume;
	audio_rec_dev->volume = AUDIO_PHY_SetVolume(AUDIO_BSP_DEV_TYPE_REC, audio_rec_dev->volume);

	ECHO_PLAYREC_SEM_POST
	return (__hdle)audio_rec_dev;
}


/*
*********************************************************************************************************
*                           AUDIO REC DEVICE MODULE CLOSE
*
*Description: audio rec device module close.
*
*Arguments  : mp    the handle of audio rec device.
*
*Return     : result.
*               EPDK_OK,    close audio rec device successed;
*               EPDK_FAIL,  close audio rec device failed;
*********************************************************************************************************
*/
__s32 AUDIO_REC_MClose(__hdle hAudio)
{
	ECHO_PLAYREC_SEM_PEND

	if(hAudio != (__hdle)audio_rec_dev)
	{
		__wrn("Audio device handle is invalid when close audio record device!\n");

		ECHO_PLAYREC_SEM_POST
		return EPDK_FAIL;
	}
	ECHO_PLAYREC_SEM_POST

	DebugPrintf("begin AUDIO_REC_MClose \n");

	//release audio decode device resource
	RelRecDevRes();


	ECHO_PLAYREC_SEM_PEND
	audio_rec_dev = 0;

	audio_play_zero_buffers();

	ECHO_PLAYREC_SEM_POST
	return EPDK_OK;
}


/*
*********************************************************************************************************
*                           AUDIO REC DEVICE MODULE READ
*
*Description: audio rec device module read.
*
*Arguments  : pdata     usr buffer address;
*             size      don't care for audio device;
*             n         block count;
*             hAudio    audio rec device handle;
*
*Return     : size of data read actully;
*********************************************************************************************************
*/
__u32 AUDIO_REC_MRead(void *pdata, __u32 offset, __u32 n, __hdle hAudio)
{
	__u32                   tmpRdSize = 0;

	//check if usr is valid
	if(hAudio != (__hdle)audio_rec_dev)
	{
		__wrn("Audio device handle is invalid when read audio sample data!\n");
		return 0;
	}

	if(!n)
	{
		__wrn("None audio sample data need be read!\n");
		return 0;
	}

	//write data to audio data to circle buffer
	tmpRdSize = CircleBufRead(&audio_rec_dev->buf, (__u8 *)pdata, n);
	DebugPrintf("AUDIO_REC_MRead,tmpRdSize:%d\n", tmpRdSize);
	return tmpRdSize;
}


/*
*********************************************************************************************************
*                           AUDIO REC DEVICE MODULE WRITE
*
*Description: audio rec device module write.
*
*Arguments  : pdata     usr buffer address;
*             offset    don't care for audio device;
*             n         audio sample data size;
*             hAudio    audio rec device handle;
*
*Return     : size of data write to buffer actully;
*
*Note       :
*********************************************************************************************************
*/
__u32 AUDIO_REC_MWrite(const void *pdata, __u32 offset, __u32 n, __hdle hAudio)
{
	return 0;
}


/*
*********************************************************************************************************
*                           AUDIO REC DEVICE MODULE IO/CONTROL
*
*Description: audio rec device module io/control.
*
*Arguments  : mp        handle of audio rec device;
*             cmd       command for audio rec device;
*             aux       usr define;
*             pbuffer   usr define;
*
*Return     : usr define;
*********************************************************************************************************
*/
__s32 AUDIO_REC_MIoctrl(__hdle  hAudio, __u32 cmd, __s32 aux, void *pbuffer)
{

	if(AUDIO_DEV_CMD_READ_DATA != cmd)
	{
		//eLIBs_printf("AUDIO_REC_MIoctrl--, cmd=%d, aux=%d\n", cmd, aux);
	}

	//check if usr is valid
	if(hAudio != (__hdle)audio_rec_dev)
	{
		__wrn("Audio device handle is invalid when send command!\n");
		return 0;
	}

	switch(cmd)
	{
		//register audio rec device usr mode: fm/mic/line in
		case AUDIO_DEV_CMD_REG_USERMODE:
		{
			switch (aux)
			{
				case AUDIO_REC_USR_LINEIN:
				{
					DISABLE_OS_TASK_SWITCH();
					//change the mode from master to slave
					audio_rec_dev->mode = AUDIO_REC_USR_LINEIN;
					ENABLE_OS_TASK_SWITCH();
					break;
				}
				case AUDIO_REC_USR_FMIN:
				case AUDIO_REC_USR_MIC:
				case AUDIO_REC_USR_MIXER:
				{
					DISABLE_OS_TASK_SWITCH();
					//change the mode from master to slave
					audio_rec_dev->mode = aux;
					ENABLE_OS_TASK_SWITCH();
					break;
				}

				default:
				{
					__wrn("usr mode is invalid when register usr mode!\n");
					return EPDK_FAIL;
				}
			}

			__msg("Record User register user mode = %d\n", audio_rec_dev->mode);

			return EPDK_OK;
		}

		case AUDIO_DEV_CMD_SET_PLAYMODE:
		{
			if((aux == AUDIO_DEV_REC_WITHPLAY) || (aux == AUDIO_DEV_REC_NOPLAY))
			{
				AUDIO_PHY_SetRecPlayMode(AUDIO_BSP_DEV_TYPE_REC, aux);
			}
			else
			{
				__wrn("rec mode only support playout and reconly, others is not support\n");
				return EPDK_FAIL;
			}

			return EPDK_OK;
		}

		case AUDIO_DEV_CMD_START:
			{

				__inf("cmd_start: AUDIO_DEV_CMD_START\n");


				DISABLE_OS_TASK_SWITCH();
				//send message to audio rec main task
				esKRNL_QPost(audio_rec_dev->msg, (void *)(AUDIO_USR_MSG_START));
				//release semaphore to wakeup audio rec device
				esKRNL_SemPost(audio_rec_dev->pSemProc);
				ENABLE_OS_TASK_SWITCH();

				return EPDK_OK;
			}

		case AUDIO_DEV_CMD_STOP:
			{
		   //     ES_FILE     *ppower;

				__inf("cmd_start: AUDIO_DEV_CMD_STOP\n");
				eLIBs_printf("cmd_start: AUDIO_DEV_CMD_STOP\n");

				#if TEST_SAVE_MIC_DATA
					if(g_fp_rec1)
					{
						ES_FILE* fp1=g_fp_rec1;
						g_fp_rec1 = NULL;

						eLIBs_printf("g_fp_rec1 close.\n");
						eLIBs_fclose(fp1);

					}

					if(g_fp_rec2)
					{
						ES_FILE* fp2=g_fp_rec2;
						g_fp_rec2 = NULL;

						eLIBs_printf("g_fp_rec2 close.\n");
						eLIBs_fclose(fp2);
						g_fp_rec2 = NULL;
					}

					if(g_fp_rec_src)
					{
						ES_FILE* fp_src=g_fp_rec_src;
						g_fp_rec_src = NULL;

						eLIBs_printf("g_fp_rec_src close.\n");
						eLIBs_fclose(fp_src);
						g_fp_rec_src = NULL;
					}


					if(g_fp_play_dat2)
					{
						ES_FILE* fp_dat2=g_fp_play_dat2;
						g_fp_play_dat2 = NULL;

						eLIBs_printf("g_fp_play_dat2 close.\n");
						eLIBs_fclose(fp_dat2);
						g_fp_play_dat2 = NULL;
					}

					if(g_fp_play_dat)
					{
						ES_FILE* fp_dat2=g_fp_play_dat;
						g_fp_play_dat = NULL;

						eLIBs_printf("g_fp_play_dat2 close.\n");
						eLIBs_fclose(fp_dat2);
						g_fp_play_dat = NULL;
					}
				#endif


				DISABLE_OS_TASK_SWITCH();
				//send message to audio rec main task
				esKRNL_QPost(audio_rec_dev->msg, (void *)(AUDIO_USR_MSG_STOP));
				//release semaphore to wakeup audio rec device
				esKRNL_SemPost(audio_rec_dev->pSemProc);
				ENABLE_OS_TASK_SWITCH();

				//send message to audio play device for adjust sample rate
				if(g_drvAudio->device_flag & AUDIO_BSP_DEV_TYPE_PLAY)
				{
					AUDIO_PLAY_SendMsg((void *)AUDIO_USR_MSG_RESTORE_FS);
				}
//#endif

				return EPDK_OK;
			}

		case AUDIO_DEV_CMD_FORCE_STOP:
			{

//#if 0 == AUDIO_SUPPORT_ECHO//如果支持混响，则不开启或暂停rec设备

				__inf("CLOSE VMIC\n");

				DISABLE_OS_TASK_SWITCH();
				//send message to audio rec main task
				esKRNL_QPost(audio_rec_dev->msg, (void *)(AUDIO_USR_MSG_FORCE_STOP));
				//release semaphore to wakeup audio rec device
				esKRNL_SemPost(audio_rec_dev->pSemProc);
				ENABLE_OS_TASK_SWITCH();

				//send message to audio play device for adjust sample rate
				if(g_drvAudio->device_flag & AUDIO_BSP_DEV_TYPE_PLAY)
				{
					AUDIO_PLAY_SendMsg((void *)AUDIO_USR_MSG_RESTORE_FS);
				}
//#endif

				return EPDK_OK;
			}

		case AUDIO_DEV_CMD_SET_PARA:
		{
			__audio_dev_para_t  *tmpAudioFmt = (__audio_dev_para_t *)pbuffer;

			if(!tmpAudioFmt)
			{
				__wrn("parameter is invalid when set aduio format!\n");
				return EPDK_FAIL;
			}

			audio_rec_dev->para_sta= 1;

			DebugPrintf("AUDIO_DEV_CMD_SET_PARA:fs:%d, chn%d, bps:%d\n",
				tmpAudioFmt->fs, tmpAudioFmt->chn, tmpAudioFmt->bps);

#if 0 == AUDIO_SUPPORT_ECHO//如果支持混响，则录音采样率不依据外部而定

			DISABLE_OS_TASK_SWITCH();
			audio_rec_dev->fmt.chn = 1;//tmpAudioFmt->chn;
			audio_rec_dev->fmt.bps = tmpAudioFmt->bps;
			audio_rec_dev->fmt.fs  = tmpAudioFmt->fs;

			ENABLE_OS_TASK_SWITCH();
#endif

			return EPDK_OK;
		}

		case AUDIO_DEV_CMD_FOURCE_SET_PARA:
		{
			__audio_dev_para_t  *tmpAudioFmt = (__audio_dev_para_t *)pbuffer;

			if(!tmpAudioFmt)
			{
				__wrn("parameter is invalid when set aduio format!\n");
				return EPDK_FAIL;
			}

			audio_rec_dev->para_sta= 1;

			DISABLE_OS_TASK_SWITCH();
			audio_rec_dev->fmt.chn = 1;//tmpAudioFmt->chn;
			audio_rec_dev->fmt.bps = tmpAudioFmt->bps;
			audio_rec_dev->fmt.fs  = tmpAudioFmt->fs;

			ENABLE_OS_TASK_SWITCH();

			return EPDK_OK;
		}
		case AUDIO_DEV_CMD_GET_PARA:
		{
			__audio_dev_para_t  *tmpAudioFmt = (__audio_dev_para_t *)pbuffer;

			if(!tmpAudioFmt)
			{
				__wrn("parameter is invalid when set aduio format!\n");
				return EPDK_FAIL;
			}

			DISABLE_OS_TASK_SWITCH();
			tmpAudioFmt->chn = audio_rec_dev->fmt.chn;
			tmpAudioFmt->bps = audio_rec_dev->fmt.bps;
			tmpAudioFmt->fs  = audio_rec_dev->fmt.fs;
			ENABLE_OS_TASK_SWITCH();

			return EPDK_OK;
		}

		case AUDIO_DEV_CMD_PAUSE:
		{
			if(audio_rec_dev->status != AUDIO_DEV_STAT_RUN)
			{
				__wrn("Audio rec device status is(%x), can't change to pause!\n", audio_rec_dev->status);
				return EPDK_FAIL;
			}

			DISABLE_OS_TASK_SWITCH();
			//send message to audio rec main task
			esKRNL_QPost(audio_rec_dev->msg, (void *)(AUDIO_USR_MSG_PAUS));
			//release semaphore to wakeup audio rec device
			esKRNL_SemPost(audio_rec_dev->pSemProc);
			ENABLE_OS_TASK_SWITCH();

			return EPDK_OK;
		}

		case AUDIO_DEV_CMD_CONTINUE:
		{
			if(audio_rec_dev->status != AUDIO_DEV_STAT_PAUS)
			{
				__wrn("Audio rec device status (%x) is not paus!\n", audio_rec_dev->status);
				return EPDK_FAIL;
			}

			DISABLE_OS_TASK_SWITCH();
			//send message to audio rec main task
			esKRNL_QPost(audio_rec_dev->msg, (void *)(AUDIO_USR_MSG_CONTI));
			//release semaphore to wakeup audio rec device
			esKRNL_SemPost(audio_rec_dev->pSemProc);
			ENABLE_OS_TASK_SWITCH();

			return EPDK_OK;
		}

		case AUDIO_DEV_CMD_SET_VOLUME:
		{
			if(EPDK_OK != AUDIO_PHY_SetVolume(AUDIO_BSP_DEV_TYPE_REC, aux)){
				__wrn("Fail to set reord volume to %d.\n", aux);
				return audio_rec_dev->volume;
			}
			g_drvAudio->recvolume = audio_rec_dev->volume = AUDIO_PHY_GetVolume(AUDIO_BSP_DEV_TYPE_REC);
			return audio_rec_dev->volume;
		}

		case AUDIO_DEV_CMD_GET_VOLUME:
		{
			audio_rec_dev->volume = AUDIO_PHY_GetVolume(AUDIO_BSP_DEV_TYPE_REC);
			return audio_rec_dev->volume;
		}

		case AUDIO_DEV_CMD_FLUSH_BUF:
		{
			CircleBufFlush(&audio_rec_dev->buf);
			return EPDK_OK;
		}

		case AUDIO_DEV_CMD_QUERY_BUFSIZE:
		{
			return CircleBufQuerySize(&audio_rec_dev->buf, aux);
		}

		case AUDIO_DEV_CMD_READ_DATA:
		{
			//function of this command is same as MRead,
			//because of the lock (one user fread/fwrite only) of file system,
			//add an ioctrl interface to read data, to avoid the limit
			__u32                   tmpRdSize = 0;

			//eLIBs_printf("test, not run here..\n");

#if AUDIO_SUPPORT_ECHO//如果支持混响，且audio rec不处于运行状态，则直接返回
			if(AUDIO_DEV_STAT_RUN != audio_rec_dev->status)
			{
				return 0;
			}
#endif

			//check if usr is valid
			if(hAudio != (__hdle)audio_rec_dev)
			{
				__wrn("Audio device handle is invalid when read audio sample data!\n");
				return 0;
			}

			if(!aux)
			{
				__wrn("None audio sample data need be read!\n");
				return 0;
			}

			//write data to audio data to circle buffer
			tmpRdSize = CircleBufRead(&audio_rec_dev->buf, (__u8 *)pbuffer, aux);
			DebugPrintf("AUDIO_REC_MRead,tmpRdSize:%d\n", tmpRdSize);
			return tmpRdSize;
		}
		case AUDIO_DEV_CMD_GET_SAMPCNT:
		{
			#if REC_SAMPLE_CNT
			return g_sample_cnt;
			#else
			__u32 tmpSampCnt = 0;//current sample count

			if(!audio_rec_dev->para_sta){//check if usr is valid
				__wrn("Audio device handle is invalid when get audio sample counts!\n");
				return 0;
			}

			//audio_rec_dev->pcm_cnt += ADDA_GetSampleCnt(AUDIO_BSP_DEV_TYPE_REC)>>1;
			//tmpSampCnt = AUDIO_PHY_GetSampleCnt(AUDIO_BSP_DEV_TYPE_REC)>>1;
			tmpSampCnt = AUDIO_PHY_GetSampleCnt(AUDIO_BSP_DEV_TYPE_REC);
			__wrn("tmpSampCnt=%d\n", tmpSampCnt);

			DISABLE_OS_TASK_SWITCH();
			audio_rec_dev->pcm_cnt = audio_rec_dev->cutPcmCnt + tmpSampCnt;
			ENABLE_OS_TASK_SWITCH();

			if(tmpSampCnt>>28){//update curSampCnt only when sample count in register large
				AUDIO_PHY_SetSampleCnt(AUDIO_BSP_DEV_TYPE_REC, 0);
				/* 因为RX COUNTER Reigster 会溢出，所以需要使用	cutPcmCnt 来备份一下复位
				RX COUNTER Reigster 时的采样点数，以等待用户读取，用户读取时会计算
				读取的数目大小，以决定是否需要调用AUDIO_DEV_CMD_SET_SAMPCNT 命令来
				reset 采样数的，*/

				DISABLE_OS_TASK_SWITCH();
				audio_rec_dev->cutPcmCnt += tmpSampCnt + 1;
				ENABLE_OS_TASK_SWITCH();
			}

			__wrn("audio_rec_dev->pcm_cnt=%d\n", audio_rec_dev->pcm_cnt);
			return audio_rec_dev->pcm_cnt;
			#endif
		}
		case AUDIO_DEV_CMD_SET_SAMPCNT:
		{
			#if REC_SAMPLE_CNT
			g_sample_cnt = aux;
			return EPDK_OK;
			#else
			//允许用户自由设定录音时候的samp数目
			//check if usr is valid
			if(!audio_rec_dev->para_sta)
			{
				__wrn("Audio device handle is invalid when set audio sample counts!\n");
				return 0;
			}
			AUDIO_PHY_SetSampleCnt(AUDIO_BSP_DEV_TYPE_REC, 0);
			audio_rec_dev->pcm_cnt = 0;
			audio_rec_dev->cutPcmCnt = aux;
			//ADDA_SetSampleCnt(AUDIO_BSP_DEV_TYPE_REC, aux);

			return EPDK_OK;
			#endif

		}
		case AUDIO_DEV_CMD_ENABLE_ECHO:
		{
#if AUDIO_SUPPORT_ECHO
			audio_rec_dev->support_echo = aux;

			if(0 == audio_rec_dev->support_echo)
			{
				CircleBufFlush(&audio_rec_dev->echo_buf);
			}
#endif

			return EPDK_OK;
		}
		case AUDIO_DEV_CMD_SET_ECHO_BUF_MODE:
		{

#if AUDIO_SUPPORT_ECHO
			audio_rec_dev->auto_clean_buf = aux;

			if(1 == audio_rec_dev->auto_clean_buf)
			{
				CircleBufFlush(&audio_rec_dev->buf);
			}
#endif
			return EPDK_OK;
		}
		case AUDIO_DEV_CMD_SET_ECHO_REC_GAIN:
		{
			if(aux < -32)
			{
				aux = -32;
			}

			if(aux > 32)
			{
				aux = 32;
			}

			audio_rec_dev->rec_gain = aux;
			__wrn("audio_rec_dev->rec_gain=%d\n", audio_rec_dev->rec_gain);

			return EPDK_OK;
		}
		case AUDIO_DEV_CMD_GET_ECHO_REC_GAIN:
		{
			return audio_rec_dev->rec_gain;
		}
		case AUDIO_DEV_CMD_SET_ECHO_DELAY_NUM:
		{

			if(aux < 1)
			{
				aux = 1;
			}

			if(aux > 16)
			{
				aux = 16;
			}

			if(pbuffer)
			{
				__s32* addr = (__s32*)pbuffer;
				if(addr[0])
				{
					eLIBs_memcpy(audio_rec_dev->echo_delay, (void*)addr[0], sizeof(int)*MAX_ECHOS);
				}

				if(addr[1])
				{
					eLIBs_memcpy(audio_rec_dev->echo_decay, (void*)addr[1], sizeof(int)*MAX_ECHOS);
				}
			}

			audio_rec_dev->echo_delay_num = aux;
			__wrn("audio_rec_dev->echo_delay_num=%d\n", audio_rec_dev->echo_delay_num);

			audio_rec_dev->echo_switch_delay_num = 1;//重新开启echo

			return EPDK_OK;
		}
		case AUDIO_DEV_CMD_ECHO_SET_EQ:
		{
			audio_rec_dev->echo_UserEQ_enable = aux;
			if(1 == aux)
			{
				eLIBs_printf("userEQ open.\n");
				if(pbuffer)
				{
					int i;
					int* addr = (int*)pbuffer;
					for(i = 0 ; i < sizeof(audio_rec_dev->echo_UserEQ)/sizeof(audio_rec_dev->echo_UserEQ[0]) ; i++)
					{
						eLIBs_printf("userEQ[%d]:%d\n", i, addr[i]);
						audio_rec_dev->echo_UserEQ[i] = addr[i];
					}
				}
				else
				{
					audio_rec_dev->echo_UserEQ_enable = 0;
					eLIBs_printf("invalid para,  no EQ data, pbuffer is NULL\n");
					return EPDK_FAIL;
				}
			}
			else
			{
				eLIBs_printf("userEQ close.\n");
			}
			return EPDK_OK;
		}
		case AUDIO_DEV_CMD_SET_ECHO_DELAY_TIME:
		{
			if(aux < 10)
			{
				aux = 10;
			}

			if(aux > 3000)
			{
				aux = 3000;
			}
			audio_rec_dev->echo_delay_time = aux;
			return EPDK_OK;
		}
		case AUDIO_DEV_CMD_ECHO_SET_PITCH_MODE:
		{
			__wrn("AUDIO_DEV_CMD_ECHO_SET_PITCH_MODE...\n");
			audio_rec_dev->echo_pitch_mode = aux;
			audio_rec_dev->echo_pitch_level = (__s32)pbuffer;
			__wrn("audio_rec_dev->echo_pitch_mode=%d\n", audio_rec_dev->echo_pitch_mode);
			__wrn("audio_rec_dev->echo_pitch_level=%d\n", audio_rec_dev->echo_pitch_level);
			return EPDK_OK;
		}
		case AUDIO_DEV_CMD_ENABLE_ECHO_CANCEL:
		{
			__wrn("AUDIO_DEV_CMD_ENABLE_ECHO_CANCEL, aux=%d\n", aux);
			g_drvAudio->audio_ec_en_flag = aux;
			return EPDK_OK;
		}
		case AUDIO_DEV_CMD_ENABLE_ECHO_OUTPUT:
		{
			__wrn("AUDIO_DEV_CMD_ENABLE_ECHO_OUTPUT...\n");
			g_drvAudio->echo_enable_output = aux;
			__wrn("g_drvAudio->echo_enable_output =%d\n", g_drvAudio->echo_enable_output );
			return EPDK_OK;
		}
		case AUDIO_DEV_CMD_ENABLE_RECORD_ECHO:
		{
			__wrn("AUDIO_DEV_CMD_ENABLE_RECORD_ECHOaux=%d...\n", aux);
			g_drvAudio->record_enable_echo = aux;
			return EPDK_OK;
		}
		case AUDIO_DEV_CMD_SET_SPSC_REC_USR_MODE:
		{
			if(1 == aux)
			{

			}
			return EPDK_OK;
		}
		case AUDIO_DEV_CMD_ECHO_SET_FIXED_FS:
		{
			#if AUDIO_REC_FIXED_FS
			ECHO_PLAYREC_SEM_PEND
			if(audio_rec_dev)
			{
				audio_rec_dev->fixed_fs = aux;
				ECHO_PLAYREC_SEM_POST
				return EPDK_OK;
			}
			ECHO_PLAYREC_SEM_POST
			#else
			return EPDK_FAIL;
			#endif

			return EPDK_FAIL;
		}
		case AUDIO_DEV_CMD_ENABLE_REC_LOW_PASS:
		{
			if(audio_rec_dev)
			{
				audio_rec_dev->audio_rec_enable_low_pass = aux;
			}
			return EPDK_OK;
		}
		case AUDIO_DEV_CMD_GET_REC_AVE_VAL:
		{
			#if AUDIO_CAL_ENERGY
				DebugPrintf("g_energy:%d\n", g_energy);
				return g_energy;
			#else
				return 0;
			#endif

		}

		case AUDIO_DEV_CMD_RESIZE_BUF:
		default:
		{
			__wrn("Unknown audio rec device command(%x)!\n", cmd);
			return EPDK_FAIL;
		}
	}

	return EPDK_OK;
}


/*
*********************************************************************************************************
*                           SEND MESSAGE TO AUDIO REC DEVICE
*
*Description: send message to audio rec device.
*
*Arguments  : msg   message type;
*
*Return     : result;
*               EPDK_OK, send message successed;
*               EPDK_FAIL, send message failed;
*********************************************************************************************************
*/
__s32 AUDIO_REC_SendMsg(void *msg)
{
	DISABLE_OS_TASK_SWITCH();
	switch((__u32)msg)
	{
		case AUDIO_USR_MSG_SWITCH_IF:
		case AUDIO_USR_MSG_SWITCH_IF_DONE:
		case AUDIO_USR_MSG_ADJUST_VOLUME:
		default:
		{
			__wrn("need not process any message from other user!\n");
			break;
		}
	}
	ENABLE_OS_TASK_SWITCH();

	return EPDK_OK;
}

