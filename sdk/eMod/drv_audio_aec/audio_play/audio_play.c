/*
*********************************************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*                                             audio driver Module
*
*                                    (c) Copyright 2008-2009, kevin China
*                                             All Rights Reserved
*
* File    : audio_play.c
* By      : kevin
* Version : V1.0
* Date    : 2009-4-2 22:24
*********************************************************************************************************
*/
#include "audio_play_i.h"
#include "audio_inc\audio_bsp.h"

__audio_play_dev_t      *pPlayDev = 0;

extern __audio_rec_dev_t      *audio_rec_dev;


#define _PAGE_SZ        (1024)

////////////////////////
typedef struct __WAVE_HEADER1
{
	__u32       uRiffFcc;       // four character code, "RIFF"
	__u32       uFileLen;       // file total length, don't care it

	__u32       uWaveFcc;       // four character code, "WAVE"

	__u32       uFmtFcc;        // four character code, "fmt "
	__u32       uFmtDataLen;    // Length of the fmt data (=16)
	__u16       uWavEncodeTag;  // WAVE File Encoding Tag
	__u16       uChannels;      // Channels: 1 = mono, 2 = stereo
	__u32       uSampleRate;    // Samples per second: e.g., 44100
	__u32       uBytesPerSec;   // sample rate * block align
	__u16       uBlockAlign;    // channels * bits/sample / 8
	__u16       uBitsPerSample; // 8 or 16

	__u32       uDataFcc;       // four character code "data"
	__u32       uSampDataSize;  // Sample data size(n)

} __wave_header_t1;
#define read4(reg)			(*(volatile unsigned long *)(reg))
#define write4(value,reg)	(*(volatile unsigned long *)(reg) = (value))


static AudioCodeClk_t g_AudioCodecClk={0};



static __s32 ClearAuxWavBuf(__audio_dev_buf_manager_t *buf_manager);

static __s32 AppendAuxWavBuf(__audio_dev_buf_manager_t *buf_manager, __audio_pcm_info_t* pcm_info);

static __s32 MixAuxWavBuf(__audio_dev_buf_manager_t *buf_manager, __audio_pcm_info_t* pcm_info);

static __s32 QueryAuxWavBufSize(__audio_dev_buf_manager_t *buf_manager, __u32 type);

static __s32 PlayAuxWavBuf(__audio_dev_buf_manager_t* buf_manager, __audio_play_aux_wav_mode_t mode, __audio_pcm_info_t* pcm_info);

int AudioResampleEx(__pcm_info_t *Input,__pcm_info_t *Output);

#define WRN DebugPrintf
#define ERR __err
#define MEM_SET eLIBs_memset
#define MEM_CPY eLIBs_memcpy

ES_FILE* g_fp_play_dat = NULL;

#define DUMP_WHEN_WRITE 0

#if DUMP_WHEN_WRITE
static ES_FILE* g_fp_play_dat2 = NULL;
#endif


///////////////////////////
/*********************************************************************
* Method	 :    		cb_DramAccess
* Description: this method will be called by kernel before and after
			   sdram adjust clock rate.
* Parameters :
	@__u32 cmd
	@__s32 aux
* Returns    :   epdk_ok/fail.
* Note       : this is a asynchronous call back method, so there is semaphore
*********************************************************************/
static __s32  cb_DramAccess(__u32 cmd, __s32 aux)
{
	#if AUDIO_PLAY_DMA_USE_SRAM
	return EPDK_OK;
	#else

	__u8    err = 0;
	__krnl_event_t* pSem4DramAccess = pPlayDev->pSemDram;

	switch(cmd)
	{
	case DRAM_ACCESS_DISABLE_REQ:
		{
			__audio_play_dev_usr_t* pActivePlayer = NULL;

			pActivePlayer = pPlayDev->usr + pPlayDev->activeUsrId;

			//request semaphore to access dram!!
			esKRNL_SemPend(pSem4DramAccess, 0, &err);

			if (AUDIO_DEV_STAT_RUN == pActivePlayer->status){
				//pause audio play device to avoid dram request when dram denies access
				AUDIO_PHY_Pause(AUDIO_BSP_DEV_TYPE_PLAY, AUDIO_DEV_STAT_PAUS);
			}
		}
		break;//end case

		case DRAM_ACCESS_DISABLE_CANCEL://dram manager allow to access dram
		{
			OS_SEM_DATA tmpSemDat = {0};
			__audio_play_dev_usr_t* pActivePlayer = NULL;

			pActivePlayer = pPlayDev->usr + pPlayDev->activeUsrId;

			esKRNL_SemQuery(pSem4DramAccess, &tmpSemDat);
			if ((OS_NO_ERR == err) && (!tmpSemDat.OSCnt)){
				esKRNL_SemPost(pSem4DramAccess);
			}
			if(AUDIO_DEV_STAT_RUN == pActivePlayer->status)
			{
				AUDIO_PHY_Pause(AUDIO_BSP_DEV_TYPE_PLAY, AUDIO_DEV_STAT_RUN);
			}
		}
		break;//end case

		default:
			__wrn("exception! undisposed command %d!\n", cmd);
			break;//end switch
	}

	return EPDK_OK;
#endif
}

__inline __s32 _play_dev_request_dma(void)
{
	//request dma resource for audio play
	__audio_dev_dma_para_t* pDmaPara = NULL;
	__hdle hDma = NULL;
	u32 reg;

	g_AudioCodecClk.hDMACApbClk = esCLK_OpenMclk(CSP_CCM_MOD_CLK_AHB_DMAC);

	esCLK_MclkOnOff(g_AudioCodecClk.hDMACApbClk,1);
	esCLK_MclkReset(g_AudioCodecClk.hDMACApbClk,0);



/*	reg= read4(0xf1c20000+0x0060 );
	__wrn("read DMABUS CLOCK GATING is 0x%x\n",reg);
	if(!(reg&(1<<6)))
	{
		reg|=(1<<6);
		write4(reg,0xf1c20000+0x0060);
		reg= read4(0xf1c20000+0x0060 );
		__wrn("set BUS CLOCK GATING is 0x%x\n",reg);

	}
	reg= read4(0xf1c20000+0x02c0 );
	__wrn("read BUS CLOCK reset is 0x%x\n",reg);
	if(!(reg&(1<<6)))
	{
		reg|=(1<<6);
		write4(reg,0xf1c20000+0x02c0);
		reg= read4(0xf1c20000+0x02c0 );
		__wrn("set BUS CLOCK reset is 0x%x\n",reg);
	}
*/

	pDmaPara = &(pPlayDev->dma);
	pDmaPara->hDma = esDMA_Request("audio_play", CSP_DMAC_DMATYPE_NORMAL);
	if(!pPlayDev->dma.hDma){
		__wrn("Request dma for play device failed!\n");
		return EPDK_FAIL;
	}
	hDma = pDmaPara->hDma;
	pDmaPara->status    = AUDIO_DEV_DMA_IDLE;
	pDmaPara->uWorkMode = DMA_WORKMODE_UNLOOP;
	pDmaPara->uBufSize  = AUDIO_PLAY_DMA_BUF_SIZE;

	//request memory for audio play dma to cache audio sample
#if AUDIO_PLAY_DMA_USE_SRAM
	pDmaPara->pBuf = (__u8 *)AUDIO_PLAY_DMA_BUF;
#else
	pDmaPara->pBuf = esMEMS_Palloc(pPlayDev->dma.uBufSize/_PAGE_SZ,  \
		MEMS_PALLOC_MODE_BND_NONE | MEMS_PALLOC_MODE_BNK_NONE);
	if(!pDmaPara->pBuf){
		__wrn("Palloc buffer for audio play dma buffer failed!\n");
		return EPDK_FAIL;
	}
#endif //end if AUDIO_PLAY_DMA_USE_SRAM


	//register audio play dma isr
	esDMA_RegDmaHdler(hDma, CSP_DMA_TRANSFER_HALF_INT, player_dma_half_isr, 0);
	esDMA_RegDmaHdler(hDma, CSP_DMA_TRANSFER_END_INT, player_dma_end_isr, 0);
	esDMA_EnableINT(hDma, CSP_DMA_TRANSFER_END_INT);
	esDMA_EnableINT(hDma, CSP_DMA_TRANSFER_HALF_INT);

	return EPDK_OK;
}

__inline __s32 _play_dev_release_dma(void)
{
	__audio_dev_dma_para_t* pDmaPara = NULL;
	__hdle hDma = NULL;
	u32 reg;



	pDmaPara = &(pPlayDev->dma);
	hDma     = pDmaPara->hDma;
	if (!hDma){
		return EPDK_OK;
	}

 //To release dma resource
	//uninstall dma isr
	esDMA_DisableINT(hDma, CSP_DMA_TRANSFER_HALF_INT);
	esDMA_DisableINT(hDma, CSP_DMA_TRANSFER_END_INT);
	esDMA_UnregDmaHdler(hDma, CSP_DMA_TRANSFER_HALF_INT, player_dma_half_isr);
	esDMA_UnregDmaHdler(hDma, CSP_DMA_TRANSFER_END_INT, player_dma_end_isr);

	//release dma buffer
	if (pDmaPara->pBuf){
#if AUDIO_PLAY_DMA_USE_SRAM
		;
#else //use dram as dma buffer
		esMEMS_Pfree(pDmaPara->pBuf, pDmaPara->uBufSize/_PAGE_SZ);
#endif // if AUDIO_PLAY_DMA_USE_SRAM
		pDmaPara->pBuf      = NULL;
		pDmaPara->uBufSize  = 0;
	}
	//release dma
	if (hDma){
		esDMA_Release(hDma);
		pDmaPara->hDma = hDma = NULL;
	}

/*	reg= read4(0xf1c20000+0x0060 );
	if(reg&(1<<6))
	{
		reg&=~(1<<6);
		write4(reg,0xf1c20000+0x0060);
		reg= read4(0xf1c20000+0x0060 );
		__wrn("close DMAC BUS CLOCK GATING is 0x%x\n",reg);

	}
	reg= read4(0xf1c20000+0x02c0 );

	if(reg&(1<<6))
	{
		reg&=~(1<<6);
		write4(reg,0xf1c20000+0x02c0);
		reg= read4(0xf1c20000+0x02c0 );
		__wrn("set BUS CLOCK GATING is 0x%x\n",reg);
	}*/
	esCLK_MclkOnOff(g_AudioCodecClk.hDMACApbClk,0);//close DMAC CLK
	esCLK_MclkReset(g_AudioCodecClk.hDMACApbClk,1);

	reg= read4(0xf1c20000+0x0060 );
	__wrn("BUS DMACLOCK GATING is 0x%x\n",reg);

	reg= read4(0xf1c20000+0x02c0 );
	__wrn("BUS CLOCK reset is 0x%x\n",reg);
	return EPDK_OK;
}
/*
*********************************************************************************************************
*                           AUDIO PLAY DEVICE INIT
*
*Description: audio play device init.
*
*Arguments  : none;
*
*Return     : result;
*               EPDK_OK,    audio play device init successed;
*               EPDK_FAIL,  audio play device init failed;
*********************************************************************************************************
*/
__s32 AUDIO_PLAY_MInit(void)
{
	__s32       i;

	__wrn("AUDIO_PLAY_MInit...\n");

	if(pPlayDev){
		__wrn("audio play device resource has been requested already!\n");
		return EPDK_OK;
	}

	//request memory for audio play device handle
	pPlayDev = esMEMS_Malloc(0, sizeof(__audio_play_dev_t));
	if(!pPlayDev){
		__wrn("request memory for audio play device handle failed!\n");
		return EPDK_FAIL;
	}
	eLIBs_memset(pPlayDev, 0, sizeof(__audio_play_dev_t));

	pPlayDev->switch_usr_flag = 0;
	pPlayDev->stop_store_record_data_flag = 0;

	//open audio play device physic interface
	if(AUDIO_PHY_Open(AUDIO_BSP_DEV_TYPE_PLAY) != EPDK_OK){
		__wrn("Open audio play device failed!\n");
		return EPDK_FAIL;
	}

	_play_dev_request_dma();

	//Register service to avoid dram access when dram deny access
   // pPlayDev->dma.hDramUsrHdl = esMEM_RegDramAccess(DRAM_DEVICE_DMA, cb_DramAccess);
	pPlayDev->dma.hDramUsrHdl = esMEM_RegDramAccess(DRAM_DEVICE_NDMA, cb_DramAccess);

//Semaphore 1: for wakeup task by isr or user task
	pPlayDev->pSemProc = esKRNL_SemCreate(0);
	if(!pPlayDev->pSemProc){
		__wrn("Create seamaphore for audio play device failed!\n");
		return EPDK_FAIL;
	}

//Semaphore 2:for protect hardware interface change
	pPlayDev->pSemIfChange = esKRNL_SemCreate(0);
	if(!pPlayDev->pSemIfChange){
		__wrn("Create seamaphore for audio play device failed!\n");
		return EPDK_FAIL;
	}

//Semaphore 3:for protect dram access
	pPlayDev->pSemDram = esKRNL_SemCreate(1);
	if(!pPlayDev->pSemDram){
		__wrn("Create semaphore for audio play device failed!\n");
		return EPDK_FAIL;
	}

//message queue: Queue messages from users to main task
	pPlayDev->msg = esKRNL_QCreate(AUDIO_PLAY_MSGQ_SIZE);
	if(!pPlayDev->msg){
		__wrn("Create message queue for audio play device failed!\n");
		return EPDK_FAIL;
	}

	//request resource init some parameter for user to play audio
	for(i=0; i<AUDIO_PLAY_USER_MAX; i++)
	{
		if(CircleBufCreate(&pPlayDev->usr[i].buf, AUDIO_PLAY_USER_BUF_SIZE) != EPDK_OK)
		{
			__wrn("Create circle buffer for audio play device failed!\n");
			return EPDK_FAIL;
		}

		pPlayDev->usr[i].used = 0;
		pPlayDev->usr[i].usrId = i;
	}

//request buffer to cache sample data when re-sample
	pPlayDev->pResampleBuf = esMEMS_Palloc(AUDIO_RESAMPLE_BUF_SIZE/_PAGE_SZ,  \
					MEMS_PALLOC_MODE_BND_NONE | MEMS_PALLOC_MODE_BNK_NONE);
	if(!pPlayDev->pResampleBuf){
		__wrn("Palloc buffer for cache resample audio sample buffer failed!\n");
		return EPDK_FAIL;
	}

#if AUDIO_SUPPORT_ECHO
	pPlayDev->audio_rec_mix_buf_size = AUDIO_PLAY_DMA_BUF_SIZE;

	pPlayDev->audio_rec_mix_buf = esMEMS_Palloc(pPlayDev->audio_rec_mix_buf_size/_PAGE_SZ,  \
					MEMS_PALLOC_MODE_BND_NONE | MEMS_PALLOC_MODE_BNK_NONE);
	if(NULL == pPlayDev->audio_rec_mix_buf)
	{
		__wrn("Palloc buffer for audio rec mix fail...\n");
		return EPDK_OK;
	}

#endif

#if AUDIO_SUPPORT_AUX_WAV_FILE

	{
		__s32            ret;
		__s32            size;

		ret = esCFG_GetKeyValue("audio_para", "aux_wav_buf_size", &size, 1);
		if(EPDK_FAIL == ret
			|| 0 == size)//0代表没有aux buffer
		{
			eLIBs_memset(&pPlayDev->aux_wav_buf, 0, sizeof(__audio_dev_buf_manager_t));
		}
		else
		{
			CircleBufCreate(&pPlayDev->aux_wav_buf, size*1024);
		}

		pPlayDev->aux_wav_sem = esKRNL_SemCreate(1);
		if(!pPlayDev->aux_wav_sem)
		{
			__wrn("Create seamaphore for aux wav play failed!\n");
			return EPDK_FAIL;
		}
	}

#endif

	//create main task for audio play
	pPlayDev->playMainTaskPrio = esKRNL_TCreate( audio_play_main_task,/////////////////////////////////
													 0,
													 0x800,
													 KRNL_priolevel1);
	if(!pPlayDev->playMainTaskPrio){
		__wrn("create task for audio play device failed!\n");
		return EPDK_FAIL;
	}
	__inf("----------------- audio play device task prio:%x\n", pPlayDev->playMainTaskPrio);

	//pPlayDev->status = AUDIO_DEV_STAT_IDLE;
	pPlayDev->usrCnt = 0;
	pPlayDev->masterUsrId = INVALID_PLAY_USR_ID;
	pPlayDev->activeUsrId = INVALID_PLAY_USR_ID;
	g_drvAudio->playvolume = AUDIO_PHY_GetVolume(AUDIO_BSP_DEV_TYPE_PLAY);


	#if AUDIO_PLAY_GAIN_CTRL
	pPlayDev->audio_play_gain = 0;//-12;
	#endif

	return EPDK_OK;
}

/*
*********************************************************************************************************
*                           AUDIO PLAY DEVICE EXIT
*
*Description: audio play device exit.
*
*Arguments  : none;
*
*Return     : result;
*               EPDK_OK,    exit audio play device successed;
*               EPDK_FAIL,  exit audio play device failed;
*********************************************************************************************************
*/
__s32 AUDIO_PLAY_MExit(void)
{
	__s32       i   = 0;
	__u8        err = 0;
	__u8        playTaskPrio = 0;

	if(!pPlayDev){
		return EPDK_OK;
	}

	playTaskPrio = pPlayDev->playMainTaskPrio;
	//if audio play main task has been created, delete it
	if(playTaskPrio)
	{
		i = 0;

		do {//wake up audio play device main task, and wait it exit
			esKRNL_TimeDlyResume(playTaskPrio);
			esKRNL_TimeDly(1);
			++i;
			if(i == 10)
			{
				__wrn("wait audio play device main task exit failed, kill it!!\n");
				//wait audio play main task exit failed, kill it
				esKRNL_TDel(pPlayDev->playMainTaskPrio);
				pPlayDev->playMainTaskPrio = 0;
				break;/////////////////////////////////
			}

		} while (OS_TASK_NOT_EXIST != esKRNL_TDelReq(playTaskPrio));
	}

	//release memory resource
	for(i=0; i<AUDIO_PLAY_USER_MAX; i++)
	{
		CircleBufDestroy(&pPlayDev->usr[i].buf);
	}

	//delete semaphore
	if(pPlayDev->pSemProc){
		esKRNL_SemDel(pPlayDev->pSemProc, OS_DEL_ALWAYS, &err);
		pPlayDev->pSemProc = 0;
	}
	if(pPlayDev->pSemIfChange){
		esKRNL_SemDel(pPlayDev->pSemIfChange, OS_DEL_ALWAYS, &err);
		pPlayDev->pSemIfChange = 0;
	}
	if(pPlayDev->pSemDram){
		esKRNL_SemDel(pPlayDev->pSemDram, OS_DEL_ALWAYS, &err);
		pPlayDev->pSemDram = 0;
	}

	//delete message queue
	if(pPlayDev->msg){
		esKRNL_QDel(pPlayDev->msg, 0, &err);
		pPlayDev->msg = 0;
	}

	if(pPlayDev->pResampleBuf){
		esMEMS_Pfree(pPlayDev->pResampleBuf, AUDIO_RESAMPLE_BUF_SIZE/_PAGE_SZ);
		pPlayDev->pResampleBuf = 0;
	}


#if AUDIO_SUPPORT_ECHO
		if(pPlayDev->audio_rec_mix_buf)
		{
			esMEMS_Pfree(pPlayDev->audio_rec_mix_buf, pPlayDev->audio_rec_mix_buf_size/_PAGE_SZ);
			pPlayDev->audio_rec_mix_buf = NULL;
		}
#endif

#if AUDIO_SUPPORT_AUX_WAV_FILE
		CircleBufDestroy(&pPlayDev->aux_wav_buf);

		if(pPlayDev->aux_wav_sem)
		{
			esKRNL_SemDel(pPlayDev->aux_wav_sem, OS_DEL_ALWAYS, &err);
			pPlayDev->aux_wav_sem = 0;
		}
#endif


	//unregister device from dram driver
	if(pPlayDev->dma.hDramUsrHdl){
		esMEM_UnRegDramAccess(pPlayDev->dma.hDramUsrHdl);
		pPlayDev->dma.hDramUsrHdl = 0;
	}

	_play_dev_release_dma();/////////////////////////////////


	//release handle
	if(pPlayDev)
	{
		esMEMS_Mfree(0, pPlayDev);
		pPlayDev = 0;
	}

	//close audio physic play device
	AUDIO_PHY_Close(AUDIO_BSP_DEV_TYPE_PLAY);
	while(1)
	{
		esKRNL_TimeDly(10);
	};
	return EPDK_OK;
}


/*********************************************************************
* Method	 :    		AUDIO_PLAY_MOpen
* Description: Audio player device file open method.
* Parameters :
	@void * open_arg : passed in esDev_plugin
	@__u32 mode : file open mode, r/r+/w/w+/a/a+
* Returns    :   0 if fail. pointer of player user if successful.
* Note       : Attention!! Returned value is user pointer, not device file pointer!!
*********************************************************************/
__hdle AUDIO_PLAY_MOpen(void * open_arg, __u32 mode)
{
	__s32       i = 0;
	__audio_play_dev_usr_t* pUser = NULL;

	DebugPrintf("User open audio play device!\n");

	if(!pPlayDev){
		__wrn("audio play device has not been created!\n");
		return 0;
	}

	DISABLE_OS_TASK_SWITCH();
	pPlayDev->devFileId = (__u32)open_arg;

	//check if audio play device user is full
	if(pPlayDev->usrCnt >= AUDIO_PLAY_USER_MAX)
	{
		__wrn("Player can only support %d users, all is requested!\n", AUDIO_PLAY_USER_MAX);
		ENABLE_OS_TASK_SWITCH();
		return 0;
	}

	//look for a free device for user
	for(i = 0; i< AUDIO_PLAY_USER_MAX; i++)
	{
		if(!pPlayDev->usr[i].used)
		{
			__msg("find a free audio play device!index:%d\n", i);
			pUser = pPlayDev->usr + i;
			break;
		}
	}
	if(i == AUDIO_PLAY_USER_MAX)
	{
		__wrn("Audio player can only be used by %d users, all be used!\n", AUDIO_PLAY_USER_MAX);
		ENABLE_OS_TASK_SWITCH();
		return 0;
	}
	ENABLE_OS_TASK_SWITCH();/////////////////////////////////

	//assign the free audio play device to user
	pUser->used     = 1;/////////////////////////////////
	pUser->enlarge  = 0;
	pUser->pcm_cnt  = 0;
	pUser->mode     = AUDIO_PLAY_USR_NONE;
	pUser->status   = AUDIO_DEV_STAT_IDLE;

	//clear audio format parameter
	pUser->src_fmt.chn  = pUser->dst_fmt.chn    = 0;
	pUser->src_fmt.bps  = pUser->dst_fmt.bps    = 0;
	pUser->src_fmt.fs   = pUser->dst_fmt.fs     = 0;

	pPlayDev->usrCnt++;

//The return value is pointer of the player user
	return (__hdle)pUser;/////////////////////////////////
}


/*
*********************************************************************************************************
*                           AUDIO PLAY DEVICE MODULE CLOSE
*
*Description: audio play device module close.
*
*Arguments  : mp    the handle of audio play device.
*
*Return     : result.
*               EPDK_OK,    close audio play device successed;
*               EPDK_FAIL,  close audio play device failed;
*********************************************************************************************************
*/
__s32 AUDIO_PLAY_MClose(__hdle hAudio)
{
	__audio_play_dev_usr_t  *pUser = (__audio_play_dev_usr_t *)hAudio;

	DebugPrintf("AUDIO_PLAY_MClose...\n");

	//check whether the handle is valid
	if (!pUser->used
		|| (pUser != pPlayDev->usr + pUser->usrId)
		|| !hAudio){
		__wrn("audio play device handle is invaid when close device!\n");
		return EPDK_FAIL;
	}

	DISABLE_OS_TASK_SWITCH();
	//check if the user has been free
	if(pUser->used)
	{
		//check if the user is master user
		if(pPlayDev->masterUsrId == pUser->usrId){
			pPlayDev->masterUsrId = INVALID_PLAY_USR_ID;
		}

		pUser->enlarge = 0;
		pUser->pcm_cnt = 0;
		pUser->mode = AUDIO_PLAY_USR_NONE;
		pUser->status = AUDIO_DEV_STAT_IDLE;
		pPlayDev->usrCnt--;
		pUser->used = 0;

#ifdef spdif_supported
		if(pUser->rawdata == 1)
		{
			//如果当前用户是在RAWDATA模式下，需要在关闭的时候切换到PCM模式，发送2个sample
			SPDIF_REG_TXCFIG   &= ~(1<<16);
			SPDIF_REG_TXCHSTA0 &= ~(1<<1);
			SPDIF_REG_TXFIFO    = 0;
			SPDIF_REG_TXFIFO    = 0;

			if(g_drvAudio->rawdata_used > 0)
			{
				g_drvAudio->rawdata_used --;
			}
		}
#endif
	}

	ENABLE_OS_TASK_SWITCH();

	return EPDK_OK;
}


/*
*********************************************************************************************************
*                           AUDIO PLAY DEVICE MODULE READ
*
*Description: audio play device module read.
*
*Arguments  : pdata     user buffer address;
*             size      size of the one block;
*             n         block count;
*             hAudio    audio play device handle;
*
*Return     : size of data read actully;
*
*Note       : Audio player can not be read!
*********************************************************************************************************
*/
__u32 AUDIO_PLAY_MRead(void *pdata, __u32 size, __u32 n, __hdle hAudio)
{
	__wrn("No RX in DAC!!\n");
	return 0;
}

static __s32 do_gain(short* pbuf, int len, int channel, int preamp)
{
	__s32 bok;

	bok = EPDK_OK;

	do{//gain
		__s32 ret;
		__audio_gain_para_t gain={0};

		gain.InputChan = channel;
		gain.InputLen = len;
		gain.InputPtr = (short*)pbuf;
		gain.OutputChan = gain.InputChan;
		gain.OutputPtr = (short*)pbuf;
		gain.preamp = preamp;

		{
			//DebugPrintf("gain.InputChan:%d, gain.InputLen:%d, gain.InputPtr:0x%x, gain.OutputChan:%d, gain.OutputPtr:0x%x,gain.preamp:%d\n",
			//    gain.InputChan, gain.InputLen, gain.InputPtr, gain.OutputChan, gain.OutputPtr, gain.preamp);
		}

		ret = do_AudioGain(&gain);
		if(0 == ret)
		{
			__wrn("do audio gain fail...\n");
			bok = EPDK_FAIL;
			break;
		}

	}while(0);

	return bok;

}

/*
*********************************************************************************************************
*                           AUDIO PLAY DEVICE MODULE WRITE
*
*Description: audio play device module write.
*
*Arguments  : pdata     user buffer address;
*             size      undefine;
*             n         audio sample data size;
*             hAudio    audio play device handle;
*
*Return     : size of data write to buffer actully;
*
*Note       :
*********************************************************************************************************
*/
__u32 AUDIO_PLAY_MWrite(const void *pdata,
						__u32 size,
						__u32 n,
						__hdle hAudio)
{
	__audio_play_dev_usr_t  *pUser     = (__audio_play_dev_usr_t *)hAudio;
	__u32                   tmpWrSize   = 0;
	OS_SEM_DATA             tmpSemDat   = {0};
	__u32                   tmp         = 0;




	//check whether the handle is valid
	if (!pUser->used
		|| (pUser != pPlayDev->usr + pUser->usrId)
		|| !hAudio){
			__wrn("audio play device handle is invaid when write device!\n");
			return 0;
	}

	if(!n){
		__wrn("None audio data when write to audio play device!\n");
		return 0;
	}


	//re-sample if: user mode is master and data format not match and not use rawData
	if( ((pPlayDev->masterUsrId == pUser->usrId) &&    //if current user is master
		(pUser->src_fmt.fs != pUser->dst_fmt.fs))&& //and destination format != src's
		(!pUser->rawdata))                //and data is not rawdata
	{
		__pcm_info_t    tmpInput, tmpOutput;

		//check if there is enough room for re-sample
		tmp = CircleBufQuerySize(&pUser->buf, AUDIO_DEV_QUERY_BUF_SIZE_FREE);
		if(tmp < AUDIO_RESAMPLE_BUF_SIZE){
			__wrn("Not enough room for re-sample!\n");
			return 0;
		}




		tmpInput.SampleRate = pUser->src_fmt.fs;
		tmpInput.PCMPtr = (__s16 *)pdata;
		tmpInput.PcmLen = n /(pUser->src_fmt.chn * sizeof(__s16));
		tmpInput.Chan = pUser->src_fmt.chn;
		tmpInput.preamp = 0;

		tmpOutput.SampleRate = pUser->dst_fmt.fs;
		tmpOutput.PCMPtr = (__s16 *)pPlayDev->pResampleBuf;
		tmpOutput.PcmLen = AUDIO_RESAMPLE_BUF_SIZE/(pUser->src_fmt.chn * sizeof(__s16));
		tmpOutput.Chan = pUser->src_fmt.chn;
		tmpOutput.preamp = 0;
		AudioResample(&tmpInput, &tmpOutput);


//	__wrn("read PLL audio codc ctrl AudioResample 0x0008 regiser is 0x%x!\n",
//		(*(volatile unsigned long *)(0xf1c20000+0x0008)));






		if(g_drvAudio->mute_flag)
	{
		eLIBs_memset((__u8 *)tmpOutput.PCMPtr, 0, tmpOutput.PcmLen * pUser->src_fmt.chn * sizeof(__s16));
	}


		tmpWrSize = CircleBufWrite(&pUser->buf, (__u8 *)tmpOutput.PCMPtr,
							tmpOutput.PcmLen * pUser->src_fmt.chn * sizeof(__s16));
		 __wrn(" user write CircleBuf!\n");
		tmpWrSize = n - (tmpInput.PcmLen * pUser->src_fmt.chn * sizeof(__u16));
	}

	else
	{


		//write data to audio data to circle buffer
		tmpWrSize = CircleBufWrite(&pUser->buf, (__u8 *)pdata, n);

		#if DUMP_WHEN_WRITE
		if(g_fp_play_dat2)
		{
			eLIBs_fwrite((__u8 *)pdata, 1, tmpWrSize, g_fp_play_dat2);
		}
		#endif

	}
	//tmpWrSize = tmpWrSize * sizeof(__u8)/sizeof(__s16);/////////////////////////////////


//	__wrn("read PLL audio codc ctrl 1 0x0008 regiser is 0x%x!\n",
//		(*(volatile unsigned long *)(0xf1c20000+0x0008)));

	DISABLE_OS_TASK_SWITCH();
	pPlayDev->usr_flag |= (1<<pUser->usrId);
	ENABLE_OS_TASK_SWITCH();

	//release semaphore to wakeup audio play device
	esKRNL_SemQuery(pPlayDev->pSemProc, &tmpSemDat);
	if(tmpSemDat.OSCnt == 0)
	{
		esKRNL_SemPost(pPlayDev->pSemProc);
	}

	return tmpWrSize;
}

/*********************************************************************
* Method	 :    		_do_with_IO_Ctrl_cmd_REG_USR_MODE
* Description:
* Parameters :
	@__s32 usrMode : KEY/SLAVE/MASTER, at most one MASTER in all users
	@__audio_play_dev_usr_t * tmpUsr
* Returns    :   __s32
* Note       :at most one MASTER in all users, KEY and SLAVE is treated the same now
*********************************************************************/
static __s32
_do_with_IO_Ctrl_cmd_REG_USR_MODE( __s32 usrMode, __audio_play_dev_usr_t* tmpUsr )
{
	switch (usrMode)
	{
	case AUDIO_PLAY_USR_KEY:
	case AUDIO_PLAY_USR_SLAVE:
		{
			DISABLE_OS_TASK_SWITCH();
			//change the mode from master to slave
			tmpUsr->mode = AUDIO_PLAY_USR_SLAVE;
			if(tmpUsr->usrId == pPlayDev->masterUsrId)
			{
				pPlayDev->masterUsrId = -1;
			}
			ENABLE_OS_TASK_SWITCH();
		}
		break;//end case

	case AUDIO_PLAY_USR_MASTER://valid when no master user yet!
		{
			DISABLE_OS_TASK_SWITCH();
			if(tmpUsr->mode == AUDIO_PLAY_USR_MASTER)
			{
				__wrn("Current user is master mode already!\n");
				ENABLE_OS_TASK_SWITCH();
				return EPDK_OK;
			}

			if(INVALID_PLAY_USR_ID != pPlayDev->masterUsrId)//if there is already MASTER mode user
			{
				__wrn("Audio player can support at most one MASTER mode user but registered by some one else already!\n");
				ENABLE_OS_TASK_SWITCH();
				return EPDK_FAIL;
			}

			//change the mode from master to slave
			tmpUsr->mode = AUDIO_PLAY_USR_MASTER;
			pPlayDev->masterUsrId = tmpUsr->usrId;
			ENABLE_OS_TASK_SWITCH();
			break;
		}

	default:
		{
			__wrn("The user mode[%d] you want to register is undefined!\n", usrMode);
			return EPDK_FAIL;
		}
	}

	return EPDK_OK;
}

//set user mode to raw data or not, only SPDIF support rawdata format
static __s32
_do_with_IO_Ctrl_cmd_SET_PLAY_MODE( __s32 playMode, __audio_play_dev_usr_t * tmpUsr )
{
	DISABLE_OS_TASK_SWITCH();
	if (AUDIO_DEV_SPDIF_RAWDATAPLAY == playMode)
	{
		if (AUDIO_DEV_IF_SPDIF == g_drvAudio->devIF){
			if (!tmpUsr->rawdata){
				tmpUsr->rawdata  = 1;
				g_drvAudio->rawdata_used ++;
			}
		}
		else{//current interface is not SPDIF
			__wrn("You want to set play mode to rawdata, but the current interface isn't SPDIF!\n");
			ENABLE_OS_TASK_SWITCH();
			return EPDK_FAIL;
		}
	}
	else // playMode!= rawData
	{
		tmpUsr->rawdata = 0;
		if (g_drvAudio->rawdata_used){
			g_drvAudio->rawdata_used --;
		}
	}
	ENABLE_OS_TASK_SWITCH();

	return EPDK_OK;
}

static __s32
_do_with_IO_Ctrl_cmd_START( __audio_play_dev_usr_t * tmpUsr)
{
	OS_SEM_DATA tmpSemDat = {0};

	#if DUMP_WHEN_WRITE
	g_fp_play_dat2 = eLIBs_fopen("f:\\dump_org.pcm", "wb");
	#endif

#if AUDIO_SUPPORT_ECHO//重新start以后，担心采样率有变化，先清空先前的录音数据，并设置录音数据存储标记
							  //IOctrl应该都是用户UI线程在调用，不会有多线程操作
	ECHO_PLAYREC_SEM_PEND
	if(audio_rec_dev)
	{
		CircleBufFlush(&audio_rec_dev->echo_buf);//清空echo缓存
	}
	pPlayDev->stop_store_record_data_flag = 1;
	ECHO_PLAYREC_SEM_POST
#endif

	DISABLE_OS_TASK_SWITCH();
	tmpUsr->status = AUDIO_DEV_STAT_RUN;
	//send message to audio play main task
	esKRNL_QPost(pPlayDev->msg, (void *)(AUDIO_USR_MSG_START|((tmpUsr->usrId)<<16)));
	//release semaphore to wakeup audio play device
	esKRNL_SemQuery(pPlayDev->pSemProc, &tmpSemDat);
	if(0 == tmpSemDat.OSCnt)
	{
		esKRNL_SemPost(pPlayDev->pSemProc);
	}
	ENABLE_OS_TASK_SWITCH();

	return EPDK_OK;
}

static __s32
_do_with_IO_Ctrl_cmd_STOP( __audio_play_dev_usr_t * tmpUsr )
{
	OS_SEM_DATA             tmpSemDat;

	#if DUMP_WHEN_WRITE
	if(g_fp_play_dat2)
	{
		eLIBs_fclose(g_fp_play_dat2);
		g_fp_play_dat2 = NULL;
	}
	#endif

#if AUDIO_SUPPORT_ECHO//重新start以后，担心采样率有变化，先清空先前的录音数据，并设置录音数据存储标记
							  //IOctrl应该都是用户UI线程在调用，不会有多线程操作
	ECHO_PLAYREC_SEM_PEND
	if(audio_rec_dev)
	{
		CircleBufFlush(&audio_rec_dev->echo_buf);//清空echo缓存
	}

	pPlayDev->stop_store_record_data_flag = 1;
	ECHO_PLAYREC_SEM_POST
#endif


	DISABLE_OS_TASK_SWITCH();
	tmpUsr->status = AUDIO_DEV_STAT_IDLE;
	//send message to audio play main task
	esKRNL_QPost(pPlayDev->msg, (void *)(AUDIO_USR_MSG_STOP|((tmpUsr->usrId)<<16)));
	//release semaphore to wakeup audio play device
	esKRNL_SemQuery(pPlayDev->pSemProc, &tmpSemDat);
	if(tmpSemDat.OSCnt == 0)
	{
		esKRNL_SemPost(pPlayDev->pSemProc);
	}
	ENABLE_OS_TASK_SWITCH();

	return EPDK_OK;
}

static __s32
_do_with_IO_Ctrl_cmd_SET_PARA(const __audio_dev_para_t* pAudioFmt, __audio_play_dev_usr_t * tmpUsr )
{
	__s32                   result = EPDK_OK;

	if(!pAudioFmt)
	{
		__wrn("parameter is invalid when set aduio format!\n");
		return EPDK_FAIL;
	}

	result = EPDK_OK;
	DISABLE_OS_TASK_SWITCH();

	tmpUsr->spdif_true_chn2 = 1;
	//record audio format from user
	tmpUsr->src_fmt.chn = pAudioFmt->chn;
	tmpUsr->src_fmt.bps = pAudioFmt->bps;
	tmpUsr->src_fmt.fs  = pAudioFmt->fs;
	//process audio format for play-back
	tmpUsr->dst_fmt.chn = tmpUsr->src_fmt.chn;
	tmpUsr->dst_fmt.bps = tmpUsr->src_fmt.bps;

	__wrn("src chn = %d\n", pAudioFmt->chn);
	__wrn("src bps = %d\n", pAudioFmt->bps);
	__wrn("src fs  = %d\n", pAudioFmt->fs);






	if(g_drvAudio->devIF == AUDIO_DEV_IF_SPDIF)
	{
		if(tmpUsr->src_fmt.chn == 1)
		{
			tmpUsr->dst_fmt.chn = 2;
			tmpUsr->spdif_true_chn2  = 0;
		}
	}

	if((g_drvAudio->devIF == AUDIO_DEV_IF_IIS) || (g_drvAudio->devIF == AUDIO_DEV_IF_SPDIF))
	{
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
				__wrn("Audio sample rate[%d] can't support!\n", tmpUsr->src_fmt.fs);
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
	else// if interface is CODEC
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

	if(result == EPDK_OK)
	{
		tmpUsr->pcm_cnt = ((__s64)tmpUsr->pcm_cnt * tmpUsr->dst_fmt.fs) / tmpUsr->src_fmt.fs;
	}
	ENABLE_OS_TASK_SWITCH();

	return result;
}

static __s32
_do_with_IO_Ctrl_cmd_GET_PARA(__audio_dev_para_t* tmpAudioFmt, __audio_play_dev_usr_t * tmpUsr )
{
	if(!tmpAudioFmt)
	{
		__wrn("parameter is invalid when set aduio format!\n");
		return EPDK_FAIL;
	}

	DISABLE_OS_TASK_SWITCH();
	tmpAudioFmt->chn = tmpUsr->src_fmt.chn;
	tmpAudioFmt->bps = tmpUsr->src_fmt.bps;
	tmpAudioFmt->fs  = tmpUsr->src_fmt.fs;
	ENABLE_OS_TASK_SWITCH();

	return EPDK_OK;
}

static __s32
_do_with_IO_Ctrl_cmd_PAUSE( __audio_play_dev_usr_t * tmpUsr )
{
#if 0
	__s32 cur_vol = AUDIO_PHY_GetVolume(AUDIO_BSP_DEV_TYPE_PLAY);
#endif

	OS_SEM_DATA tmpSemDat = {0};
#if 0 == AUDIO_SUPPORT_ECHO//如果支持混响，则不开启或暂停play设备

	if(tmpUsr->status != AUDIO_DEV_STAT_RUN)
	{
		__wrn("Audio play device status is(%x), can't change to pause!\n", tmpUsr->status);
		return EPDK_FAIL;
	}
#endif

#if AUDIO_SUPPORT_ECHO//重新start以后，担心采样率有变化，先清空先前的录音数据，并设置录音数据存储标记
								  //IOctrl应该都是用户UI线程在调用，不会有多线程操作
		ECHO_PLAYREC_SEM_PEND
		if(audio_rec_dev)
		{
			CircleBufFlush(&audio_rec_dev->echo_buf);//清空echo缓存
		}

		pPlayDev->stop_store_record_data_flag = 1;
		ECHO_PLAYREC_SEM_POST
#endif

#if 0
	{
		__s32	i;

		if(cur_vol > 0 && cur_vol < 64)
		{
			for(i = cur_vol-1 ; i >= 0 ; i--)
			{
				AUDIO_PHY_SetVolume(AUDIO_BSP_DEV_TYPE_PLAY,  i);
				esKRNL_TimeDly(80/cur_vol);
			}
		}
	}
#endif


	DISABLE_OS_TASK_SWITCH();
#if 0 == AUDIO_SUPPORT_ECHO//如果支持混响，则不开启或暂停play设备
	tmpUsr->status = AUDIO_DEV_STAT_PAUS;
#endif
	//send message to audio play main task
	esKRNL_QPost(pPlayDev->msg, (void *)(AUDIO_USR_MSG_PAUS|((tmpUsr->usrId)<<16)));
	//release semaphore to wakeup audio play device
	esKRNL_SemQuery(pPlayDev->pSemProc, &tmpSemDat);
	if(tmpSemDat.OSCnt == 0)
	{
		esKRNL_SemPost(pPlayDev->pSemProc);
	}
	ENABLE_OS_TASK_SWITCH();

#if 0
	{
		__s32	i;

		if(cur_vol > 0 && cur_vol < 64)
		{
			esKRNL_TimeDly(20);


			for(i = 0 ; i < cur_vol ; i++)
			{
				AUDIO_PHY_SetVolume(AUDIO_BSP_DEV_TYPE_PLAY,  i);
				esKRNL_TimeDly(10/cur_vol);
			}

			AUDIO_PHY_SetVolume(AUDIO_BSP_DEV_TYPE_PLAY,  cur_vol);
		}


	}
#endif



	return EPDK_OK;
}

static __s32
_do_with_IO_Ctrl_cmd_CONTINUE( __audio_play_dev_usr_t * tmpUsr )
{
#if 0
	__s32 cur_vol = AUDIO_PHY_GetVolume(AUDIO_BSP_DEV_TYPE_PLAY);
#endif

	OS_SEM_DATA tmpSemDat = {0};

#if 0 == AUDIO_SUPPORT_ECHO//如果支持混响，则不开启或暂停play设备
	if(tmpUsr->status != AUDIO_DEV_STAT_PAUS)
	{
		__wrn("Audio play device status (%x) is not paus!\n", tmpUsr->status);
		return EPDK_FAIL;
	}
#endif

#if AUDIO_SUPPORT_ECHO//重新start以后，担心采样率有变化，先清空先前的录音数据，并设置录音数据存储标记
								  //IOctrl应该都是用户UI线程在调用，不会有多线程操作
		ECHO_PLAYREC_SEM_PEND
		if(audio_rec_dev)
		{
			CircleBufFlush(&audio_rec_dev->echo_buf);//清空echo缓存
		}

		pPlayDev->stop_store_record_data_flag = 1;
		ECHO_PLAYREC_SEM_POST
#endif


	DISABLE_OS_TASK_SWITCH();
#if 0 == AUDIO_SUPPORT_ECHO//如果支持混响，则不开启或暂停play设备
	tmpUsr->status = AUDIO_DEV_STAT_RUN;
#endif
	//send message to audio play main task
	esKRNL_QPost(pPlayDev->msg, (void *)(AUDIO_USR_MSG_CONTI|((tmpUsr->usrId)<<16)));
	//release semaphore to wakeup audio play device
	esKRNL_SemQuery(pPlayDev->pSemProc, &tmpSemDat);
	if(tmpSemDat.OSCnt == 0)
	{
		esKRNL_SemPost(pPlayDev->pSemProc);
	}
	ENABLE_OS_TASK_SWITCH();

#if 0
	{
		__s32	i;


		if(cur_vol > 0 && cur_vol < 64)
		{
			AUDIO_PHY_SetVolume(AUDIO_BSP_DEV_TYPE_PLAY,  0);
			esKRNL_TimeDly(20);
			for(i = 0 ; i < cur_vol ; i++)
			{
				AUDIO_PHY_SetVolume(AUDIO_BSP_DEV_TYPE_PLAY,  i);
				esKRNL_TimeDly(50/cur_vol);
			}

			AUDIO_PHY_SetVolume(AUDIO_BSP_DEV_TYPE_PLAY,  cur_vol);
		}


	}
#endif

	return EPDK_OK;
}

static __s32
_do_with_IO_Ctrl_cmd_GET_SAMPLE_CNT( __audio_play_dev_usr_t * tmpUsr )
{
	__u32       tmpSampCnt = 0;

	DISABLE_OS_TASK_SWITCH();
	if(tmpUsr->usrId == pPlayDev->activeUsrId)
	{
		if(pPlayDev->cur_pcm_cnt)
		{
			tmpSampCnt = esDMA_QueryRestCount(pPlayDev->dma.hDma);
			tmpSampCnt /= (tmpUsr->dst_fmt.chn * sizeof(__u16));
			if(tmpSampCnt > pPlayDev->stuf_pcm_cnt)
			{
				tmpSampCnt = (pPlayDev->cur_pcm_cnt + pPlayDev->stuf_pcm_cnt) - tmpSampCnt;
			}
			else
			{
				tmpSampCnt = pPlayDev->cur_pcm_cnt;
			}
		}
	}

	tmpSampCnt = tmpUsr->pcm_cnt + tmpSampCnt;
	if(tmpUsr->src_fmt.fs && tmpUsr->dst_fmt.fs)
	{
		tmpSampCnt = ((__s64)tmpSampCnt * tmpUsr->src_fmt.fs) / tmpUsr->dst_fmt.fs;
	}
	ENABLE_OS_TASK_SWITCH();

	return tmpSampCnt;
}

static __s32
_do_with_IO_Ctrl_cmd_SET_SAMPLE_CNT( __audio_play_dev_usr_t * tmpUsr, __s32 aux )
{
	DISABLE_OS_TASK_SWITCH();
	tmpUsr->pcm_cnt = aux;
	if(tmpUsr->src_fmt.fs && tmpUsr->dst_fmt.fs)
	{
		tmpUsr->pcm_cnt = ((__s64)tmpUsr->pcm_cnt * tmpUsr->dst_fmt.fs) / tmpUsr->src_fmt.fs;
	}

	//clear current sample counter
	if(tmpUsr->usrId == pPlayDev->activeUsrId)
	{
		pPlayDev->cur_pcm_cnt = 0;
		pPlayDev->stuf_pcm_cnt = 0;
	}
	ENABLE_OS_TASK_SWITCH();

	return EPDK_OK;
}

static __s32
_do_with_IO_Ctrl_cmd_DATA_FINISH( __hdle hAudio)
{
	OS_SEM_DATA tmpSemDat = {0};
	__audio_play_dev_usr_t  *tmpUsr = (__audio_play_dev_usr_t *)hAudio;

	//check if user is valid
	if((tmpUsr != &pPlayDev->usr[tmpUsr->usrId]) || (!pPlayDev->usr[tmpUsr->usrId].used))
	{
		__wrn("audio play device handle is invaid when write audio data!\n");
		return EPDK_FAIL;
	}

	if(pPlayDev->masterUsrId != tmpUsr->usrId)
	{
		__wrn("audio play device handle is not master!\n");
		return EPDK_FAIL;
	}

	DISABLE_OS_TASK_SWITCH();
	tmpUsr->playDataEnd = 1;
	pPlayDev->usr_flag |= (1<<tmpUsr->usrId);
	ENABLE_OS_TASK_SWITCH();

	//release semaphore to wakeup audio play device
	esKRNL_SemQuery(pPlayDev->pSemProc, &tmpSemDat);
	if(0 == tmpSemDat.OSCnt)
	{
		esKRNL_SemPost(pPlayDev->pSemProc);
	}

	return EPDK_OK;
}

/*
*********************************************************************************************************
*                           AUDIO PLAY DEVICE MODULE IO/CONTROL
*
*Description: audio play device module io/control.
*
*Arguments  : mp        handle of audio play device;
*             cmd       command for audio play device;
*             aux       user define;
*             pbuffer   user define;
*
*Return     : user define;
*********************************************************************************************************
*/
//#define  COMPANY_IS   "qinqi_company" //秦齐
//#define  COMPANY_IS   "yunsheng_company" //云盛
//#define  COMPANY_IS   "cuilinhaishi_company" //翠林海视 门铃+车载
//#define  COMPANY_IS   "hanxinno_company" //汉欣诺
//#define  COMPANY_IS   "congcheng_company" //崇城
#define  COMPANY_IS   "lingzhi_company" //凌志
//#define  COMPANY_IS   "lianjuxing_company" //联巨兴

static void record_company(void)
{
	ES_FILE *pfile=NULL;
	char tmp[256];

	pfile = eLIBs_fopen("f:\\aw_winner_fix.txt","rb");
	if(pfile)
	{
		eLIBs_fclose(pfile);
		pfile = NULL;

		eLIBs_strcpy(tmp,COMPANY_IS);
		pfile = eLIBs_fopen("f:\\aw_winner_company.txt","wb+");
		if(pfile)
		{
			eLIBs_fwrite(tmp,1,sizeof(tmp),pfile);
			eLIBs_fsync(pfile);
			eLIBs_fclose(pfile);
			pfile = NULL;
		}
	}
}

__s32 AUDIO_PLAY_MIoctrl(__hdle  hAudio, __u32 cmd, __s32 aux, void *pbuffer)
{
	__audio_play_dev_usr_t  *tmpUsr = (__audio_play_dev_usr_t *)hAudio;
	__s32                   result = EPDK_OK;
	OS_SEM_DATA             tmpSemDat = {0};

	//if(AUDIO_DEV_CMD_WRITE_DATA != cmd
	//    &&AUDIO_DEV_CMD_QUERY_BUFSIZE != cmd)
	//{
	//    DebugPrintf("AUDIO_PLAY_MIoctrl, cmd=%d, aux=%d\n", cmd, aux);
   // }

	//check if user is valid
	if((tmpUsr != &pPlayDev->usr[tmpUsr->usrId]) ||
		(!pPlayDev->usr[tmpUsr->usrId].used))
	{
		__wrn("audio play device handle is invaid!\n");
		return EPDK_FAIL;
	}

	switch(cmd)
	{
		//register audio play device user mode
	case AUDIO_DEV_CMD_REG_USERMODE://slave or master
	{
		__s32 ret;
		#if AUDIO_SUPPORT_ECHO
		ECHO_PLAYREC_SEM_PEND
		#endif

		ret = _do_with_IO_Ctrl_cmd_REG_USR_MODE(aux, tmpUsr);

		#if AUDIO_SUPPORT_ECHO
		ECHO_PLAYREC_SEM_POST
		#endif

		return ret;
	}

		//new command :SPDIF模式下是否需要RWDATA模式
	case AUDIO_DEV_CMD_SET_PLAYMODE://rawData or not
		__msg("AUDIO_DEV_CMD_SET_PLAYMODE\n");

		return _do_with_IO_Ctrl_cmd_SET_PLAY_MODE(aux, tmpUsr);

	case AUDIO_DEV_CMD_START:
		__msg("AUDIO_DEV_CMD_START\n");

		record_company();//
		return _do_with_IO_Ctrl_cmd_START(tmpUsr);

	case AUDIO_DEV_CMD_STOP:
		__msg("AUDIO_DEV_CMD_STOP\n");
		return _do_with_IO_Ctrl_cmd_STOP(tmpUsr);

	case AUDIO_DEV_CMD_SET_PARA:
	{
		__s32 ret;
		#if AUDIO_SUPPORT_ECHO
		ECHO_PLAYREC_SEM_PEND
		#endif

		ret = _do_with_IO_Ctrl_cmd_SET_PARA((__audio_dev_para_t*)pbuffer, tmpUsr);

#if AUDIO_SUPPORT_AUX_WAV_FILE
		AUX_WAV_SEM_PEND

		if(pPlayDev)
		{
			ClearAuxWavBuf(&pPlayDev->aux_wav_buf);
		}
		AUX_WAV_SEM_POST
#endif

		if(audio_rec_dev)
		{
			CircleBufFlush(&audio_rec_dev->echo_buf);//清空echo缓存
		}

		pPlayDev->stop_store_record_data_flag = 1;

		#if AUDIO_SUPPORT_ECHO
		ECHO_PLAYREC_SEM_POST
		#endif

		return ret;
	}

	case AUDIO_DEV_CMD_GET_PARA:
		__msg("AUDIO_DEV_CMD_GET_PARA\n");
		return _do_with_IO_Ctrl_cmd_GET_PARA((__audio_dev_para_t*)pbuffer, tmpUsr);

	case AUDIO_DEV_CMD_PAUSE:
		__msg("AUDIO_DEV_CMD_PAUSE\n");
		return _do_with_IO_Ctrl_cmd_PAUSE(tmpUsr);

	case AUDIO_DEV_CMD_CONTINUE:
		__msg("AUDIO_DEV_CMD_CONTINUE\n");
		return _do_with_IO_Ctrl_cmd_CONTINUE(tmpUsr);

	case AUDIO_DEV_CMD_GET_SAMPCNT:
		__msg("AUDIO_DEV_CMD_GET_SAMPCNT\n");
		return _do_with_IO_Ctrl_cmd_GET_SAMPLE_CNT(tmpUsr);

	case AUDIO_DEV_CMD_SET_SAMPCNT:
		__msg("AUDIO_DEV_CMD_GET_SAMPCNT\n");
		return _do_with_IO_Ctrl_cmd_SET_SAMPLE_CNT(tmpUsr, aux);

	case AUDIO_DEV_CMD_SET_VOLUME:
		{

			if(AUDIO_PHY_SetVolume(AUDIO_BSP_DEV_TYPE_PLAY, aux) != EPDK_OK)
			{
				return g_drvAudio->playvolume;
			}

			g_drvAudio->playvolume = aux;
			return g_drvAudio->playvolume;
		}

	case AUDIO_DEV_CMD_GET_VOLUME:
		{
			return AUDIO_PHY_GetVolume(AUDIO_BSP_DEV_TYPE_PLAY);
			//return g_drvAudio->playvolume;
		}

	case AUDIO_DEV_CMD_FLUSH_BUF:
		{
			__msg("AUDIO_DEV_CMD_FLUSH_BUF\n");

			DISABLE_OS_TASK_SWITCH();
			//send message to audio play main task
			esKRNL_QPost(pPlayDev->msg, (void *)(AUDIO_USR_MSG_FLUSH_BUF|((tmpUsr->usrId)<<16)));
			//release semaphore to wakeup audio play device
			esKRNL_SemQuery(pPlayDev->pSemProc, &tmpSemDat);
			if(tmpSemDat.OSCnt == 0)
			{
				esKRNL_SemPost(pPlayDev->pSemProc);
			}
			ENABLE_OS_TASK_SWITCH();
			return EPDK_OK;
		}

	case AUDIO_DEV_CMD_QUERY_BUFSIZE:
		{

			__msg("AUDIO_DEV_CMD_QUERY_BUFSIZE\n");

			//if(tmpUsr->status == AUDIO_DEV_STAT_RUN)
			{
				if( (pPlayDev->masterUsrId == tmpUsr->usrId)
					&& (tmpUsr->src_fmt.fs != tmpUsr->dst_fmt.fs) && tmpUsr->dst_fmt.fs
					&& (aux == AUDIO_DEV_QUERY_BUF_SIZE_DATA))
				{
					return ((__s64)tmpUsr->src_fmt.fs * CircleBufQuerySize(&tmpUsr->buf, aux)) / tmpUsr->dst_fmt.fs;
				}
				else
				{
					return CircleBufQuerySize(&tmpUsr->buf, aux);
				}
			}

			return EPDK_FAIL;
		}

	case AUDIO_DEV_CMD_RESIZE_BUF:
		{
			__msg("AUDIO_DEV_CMD_RESIZE_BUF\n");


			if(tmpUsr->status != AUDIO_DEV_STAT_IDLE)
			{
				__wrn("Can't resize buffer when user has started!\n");
				return EPDK_FAIL;
			}
			CircleBufResize(&tmpUsr->buf, aux);
			return EPDK_OK;
		}

	case AUDIO_DEV_CMD_DATA_FINISH:

	__msg("AUDIO_DEV_CMD_DATA_FINISH\n");
		return _do_with_IO_Ctrl_cmd_DATA_FINISH(hAudio);

	case AUDIO_DEV_CMD_WRITE_DATA:

	__msg("AUDIO_DEV_CMD_WRITE_DATA\n");

		//function of this command is same as MWrite,/////////////////////////////////
		//because of the lock (one user fread/fwrite only) of file system,
		//add an ioControl interface to write data, to avoid the limit
		result = AUDIO_PLAY_MWrite(pbuffer, 0, aux, hAudio);
		__msg("AUDIO_PLAY_MWrite\n");
		break;//end case

#if AUDIO_SUPPORT_AUX_WAV_FILE

	case AUDIO_DEV_CMD_PLAY_AUX_WAV_FILE:
		{
			char*    path;
			ES_FILE* fp;
			__wave_header_t1 wav;
			__s32 read_num;
			char* pwav_buf;
			__audio_pcm_info_t pcm_info;
			__s32 ret;

			__s32 compress_size;
			char* compress_buf;
			__s32 uncompress_size;
			char* uncompress_buf;
			char* pwav_data;


			WRN("AUDIO_DEV_CMD_PLAY_AUX_WAV_FILE begin...\n");

			fp = NULL;
			ret = EPDK_OK;
			pwav_buf = NULL;
			uncompress_buf = NULL;
			compress_buf = NULL;

			path = (char*)pbuffer;
			if(NULL == path)
			{
				WRN("wav file name is null...\n");
				ret = EPDK_FAIL;
				goto end_play_wav_file;
			}

			fp = eLIBs_fopen(path, "rb");
			if(NULL == fp)
			{
				WRN("open wav file fail...\n");
				ret = EPDK_FAIL;
				goto end_play_wav_file;
			}

			#if AUDIO_SUPPORT_AUX_COMPRESS_FILE

			compress_size = eLIBs_GetFileSize(path);
			compress_buf = PHY_MALLOC(compress_size, 1024);
			if(NULL == compress_buf)
			{
				WRN("mem not enough...\n");
				ret = EPDK_FAIL;
				goto end_play_wav_file;
			}

			ret = eLIBs_fread(compress_buf, 1, compress_size, fp);
			if(ret != compress_size)
			{
				WRN("read wav file fail...\n");
				ret = EPDK_FAIL;
				goto end_play_wav_file;
			}

			if(EPDK_TRUE == AZ100_IsCompress(compress_buf, compress_size))
			{
				__s32 ret;

				uncompress_size = AZ100_GetUncompressSize(compress_buf, compress_size);

				uncompress_buf = PHY_MALLOC(uncompress_size, 1024);
				if(NULL == uncompress_buf)
				{
					WRN("mem not enough...\n");
					ret = EPDK_FAIL;
					goto end_play_wav_file;
				}

				ret = AZ100_Uncompress(compress_buf, compress_size, uncompress_buf, uncompress_size);
				if(EPDK_FAIL == ret)
				{
					WRN("uncompress fail...\n");
					ret = EPDK_FAIL;
					goto end_play_wav_file;
				}

				if(compress_buf)
				{
					PHY_FREE(compress_buf);
					compress_buf = NULL;
				}
			}
			else
			{
				uncompress_buf = compress_buf;
				uncompress_size = compress_size;

				compress_buf = NULL;
			}

			eLIBs_memcpy(&wav, uncompress_buf, sizeof(wav));


			{
				int i;
				char* pwav = uncompress_buf;
				pwav_data = NULL;
				for(i = 0 ; i < 10240 ; i++)
				{
					if((pwav[i] == 'd') && (pwav[i+1] == 'a') && (pwav[i+2] == 't') && (pwav[i+3] == 'a'))
					{

						eLIBs_memcpy(&(wav.uSampDataSize),&( pwav[i+4]), 4);
						pwav_data = &pwav[i+4+4];
						break;
					}
				}

				if(NULL == pwav_data)
				{
					WRN("------------>find data flag fail...\n");
					ret = EPDK_FAIL;
					goto end_play_wav_file;
				}
			}


			if(EPDK_YES != eLIBs_memcmp("RIFF", &wav.uRiffFcc, 4))
			{
				WRN("invalid riff wav file format...\n");
				ret = EPDK_FAIL;
				goto end_play_wav_file;
			}

			if(16 != wav.uBitsPerSample)
			{
				WRN("bitPerSample invalid:%d\n", wav.uBitsPerSample);
				ret = EPDK_FAIL;
				goto end_play_wav_file;
			}

			pwav_buf = PHY_MALLOC(wav.uSampDataSize+AUDIO_PLAY_DMA_BUF_SIZE/2, 1024);
			if(NULL == pwav_buf)
			{
				WRN("mem not enough...\n");
				ret = EPDK_FAIL;
				goto end_play_wav_file;
			}

			eLIBs_memcpy(pwav_buf, pwav_data, wav.uSampDataSize);

			#else
			read_num = eLIBs_fread(&wav, 1, sizeof(wav), fp);
			if(sizeof(wav) != read_num)
			{
				WRN("read wav file fail...\n");
				ret = EPDK_FAIL;
				goto end_play_wav_file;
			}

			if(EPDK_YES != eLIBs_memcmp("RIFF", &wav.uRiffFcc, 4))
			{
				WRN("invalid riff wav file format...\n");
				ret = EPDK_FAIL;
				goto end_play_wav_file;
			}

			if(16 != wav.uBitsPerSample)
			{
				WRN("bitPerSample invalid:%d\n", wav.uBitsPerSample);
				ret = EPDK_FAIL;
				goto end_play_wav_file;
			}

			pwav_buf = PHY_MALLOC(wav.uSampDataSize+AUDIO_PLAY_DMA_BUF_SIZE/2, 1024);
			if(NULL == pwav_buf)
			{
				WRN("mem not enough...\n");
				ret = EPDK_FAIL;
				goto end_play_wav_file;
			}

			read_num = eLIBs_fread(pwav_buf, 1, wav.uSampDataSize, fp);
			if(wav.uSampDataSize != read_num)
			{
				WRN("read wav file fail...\n");
				ret = EPDK_FAIL;
				goto end_play_wav_file;
			}

			#endif

			//往结尾填充一些0数据，防止播放完毕扑扑声
			eLIBs_memset((char*)pwav_buf+wav.uSampDataSize, 0, AUDIO_PLAY_DMA_BUF_SIZE/2);

			eLIBs_memset(&pcm_info, 0, sizeof(__audio_pcm_info_t));
			pcm_info.Chan = wav.uChannels;
			pcm_info.PcmLen = wav.uSampDataSize/(wav.uBitsPerSample/8)
								/wav.uChannels;
			pcm_info.preamp = 0;
			pcm_info.SampleRate = wav.uSampleRate;
			pcm_info.PCMPtr = (__u16*)pwav_buf;

			ret = AUDIO_PLAY_MIoctrl(hAudio, AUDIO_DEV_CMD_PLAY_AUX_WAV_BUFFER, aux, &pcm_info);

			end_play_wav_file:;
			if(fp)
			{
				eLIBs_fclose(fp);
				fp = NULL;
			}

			if(pwav_buf)
			{
				PHY_FREE(pwav_buf);
				pwav_buf = NULL;
			}

			if(uncompress_buf)
			{
				PHY_FREE(uncompress_buf);
				uncompress_buf = NULL;
			}

			if(compress_buf)
			{
				PHY_FREE(compress_buf);
				compress_buf = NULL;
			}



			WRN("AUDIO_DEV_CMD_PLAY_AUX_WAV_FILE end...\n");

			return ret;
		}

	case AUDIO_DEV_CMD_PLAY_AUX_WAV_BUFFER:
		{
		   __s32 ret;

			AUX_WAV_SEM_PEND;
		   ret = PlayAuxWavBuf(&pPlayDev->aux_wav_buf, (__audio_play_aux_wav_mode_t)aux, (__audio_pcm_info_t*)pbuffer);
			AUX_WAV_SEM_POST;

			{

				__audio_play_dev_usr_t  *pUser     = (__audio_play_dev_usr_t *)hAudio;
				__u32                   tmpWrSize   = 0;
				OS_SEM_DATA             tmpSemDat   = {0};
				__u32                   tmp         = 0;

				 DISABLE_OS_TASK_SWITCH();
				pPlayDev->usr_flag |= (1<<pUser->usrId);
				ENABLE_OS_TASK_SWITCH();

				//release semaphore to wakeup audio play device
				esKRNL_SemQuery(pPlayDev->pSemProc, &tmpSemDat);
				if(tmpSemDat.OSCnt == 0)
				{
					esKRNL_SemPost(pPlayDev->pSemProc);
				}
			}

		   return ret;
		}

	case AUDIO_DEV_CMD_DV_MODE:
		{
			g_drvAudio->audio_dv_mode = aux;
			return EPDK_OK;
		}

	case AUDIO_DEV_CMD_GET_AUX_WAV_BUFFER_SIZE:
		{
			__s32 ret;

			AUX_WAV_SEM_PEND;
			ret = CircleBufQuerySize(&pPlayDev->aux_wav_buf, AUDIO_DEV_QUERY_BUF_SIZE_TOTAL);
			AUX_WAV_SEM_POST;

			return ret;
		}

	case AUDIO_DEV_CMD_SET_AUX_WAV_BUFFER_SIZE:
		{
			__s32 ret;

			AUX_WAV_SEM_PEND;
			CircleBufFlush(&pPlayDev->aux_wav_buf);
			ret = CircleBufResize(&pPlayDev->aux_wav_buf, aux);
			AUX_WAV_SEM_POST;

			return ret;
		}

	case AUDIO_DEV_CMD_GET_AUX_WAV_DATA_SIZE:
		{
			__s32 ret;

			AUX_WAV_SEM_PEND;
			ret = CircleBufQuerySize(&pPlayDev->aux_wav_buf, AUDIO_DEV_QUERY_BUF_SIZE_DATA);
			AUX_WAV_SEM_POST;

			return ret;
		}

	case AUDIO_DEV_CMD_SET_UNRUN_SAMPLE_SEL:
		{
			__s32 ret;

			ret = BSP_ADDA_FifoSampleSel(AUDIO_BSP_DEV_TYPE_PLAY, aux);
			return ret;
		}

	#if AUDIO_PLAY_GAIN_CTRL
	case AUDIO_DEV_CMD_SET_SW_GAIN:
		{
			if(pPlayDev)
			{
				pPlayDev->audio_play_gain = aux;
			}
			return EPDK_OK;
		}
	case AUDIO_DEV_CMD_GET_SW_GAIN:
		{
			if(pPlayDev)
			{
				return pPlayDev->audio_play_gain;
			}
			else
			{
				return 0;
			}
		}
	#endif
	case AUDIO_DEV_CMD_START_DUMP_PLAY_DAT:
		{
			if(NULL == g_fp_play_dat)
			{
				g_fp_play_dat = eLIBs_fopen("f:\\play_dat.pcm", "wb");
				return EPDK_OK;
			}
			else
			{
				return EPDK_FAIL;
			}
		}

	case AUDIO_DEV_CMD_STOP_DUMP_PLAY_DAT:
		{
			if(g_fp_play_dat)
			{
				eLIBs_fclose(g_fp_play_dat);
				g_fp_play_dat = NULL;
				return EPDK_OK;
			}
			else
			{
				return EPDK_FAIL;
			}
		}
	case AUDIO_DEV_CMD_SET_LR_CHANNEL:
		{
			if(pPlayDev)
			{
				pPlayDev->audio_channel_mode = aux;
			}
			return EPDK_OK;
		}

#endif

	default:
		{
			__wrn("Unknown audio play device command(%x)!\n", cmd);
			return EPDK_FAIL;
		}
	}

	return result;
}


/*
*********************************************************************************************************
*                           SEND MESSAGE TO AUDIO PLAY DEVICE
*
*Description: send message to audio play device.
*
*Arguments  : msg   message type;
*
*Return     : result;
*               EPDK_OK, send message successed;
*               EPDK_FAIL, send message failed;
* Notes: This method is called by audio/ctrl_ioctrol, called to send message to play_task.
*********************************************************************************************************
*/
__s32 AUDIO_PLAY_SendMsg(void *msg)
{
	OS_SEM_DATA             tmpSemDat;

	switch((__u32)msg)
	{

	case AUDIO_USR_MSG_SWITCH_IF:
		{
			DISABLE_OS_TASK_SWITCH();
			//send message to audio play main task
			esKRNL_QPost(pPlayDev->msg, msg);
			//release semaphore to wakeup audio play device
			esKRNL_SemQuery(pPlayDev->pSemProc, &tmpSemDat);
			if(tmpSemDat.OSCnt == 0)
			{
				esKRNL_SemPost(pPlayDev->pSemProc);
			}
			pPlayDev->hangup_flag = 1;
			ENABLE_OS_TASK_SWITCH();
			break;
		}

	case AUDIO_USR_MSG_SWITCH_IF_DONE:
		{
			DISABLE_OS_TASK_SWITCH();
			if(pPlayDev->hangup_flag)
			{
				//release semaphore to wakeup audio play device
				esKRNL_SemQuery(pPlayDev->pSemIfChange, &tmpSemDat);
				if(tmpSemDat.OSCnt == 0)
				{
					esKRNL_SemPost(pPlayDev->pSemIfChange);
				}
				pPlayDev->hangup_flag = 0;
			}
			ENABLE_OS_TASK_SWITCH();
			break;
		}

	case AUDIO_USR_MSG_ADJUST_VOLUME:
		{
			break;
		}


	case AUDIO_USR_MSG_RESTORE_FS:
		{
			DISABLE_OS_TASK_SWITCH();
			//send message to audio play main task
			esKRNL_QPost(pPlayDev->msg, msg);
			//release semaphore to wakeup audio play device
			esKRNL_SemQuery(pPlayDev->pSemProc, &tmpSemDat);
			if(tmpSemDat.OSCnt == 0)
			{
				esKRNL_SemPost(pPlayDev->pSemProc);
			}
			ENABLE_OS_TASK_SWITCH();
			break;
		}

	case AUDIO_USR_MSG_SET_CHAN_STEREO:
		{
			pPlayDev->channel_mode = AUDIO_DEV_CHANNEL_STEREO;
			break;
		}
	case AUDIO_USR_MSG_SET_CHAN_LEFT:
		{
			pPlayDev->channel_mode = AUDIO_DEV_CHANNEL_LEFT;
			break;
		}
	case AUDIO_USR_MSG_SET_CHAN_RIGHT:
		{
			pPlayDev->channel_mode = AUDIO_DEV_CHANNEL_RIGHT;
			break;
		}
	case AUDIO_USR_MSG_GET_CHAN_MODE:
		{
			return pPlayDev->channel_mode;
		}

	default:
		{
			__wrn("Unknown message type(%x)\n", msg);
			return EPDK_FAIL;
		}
	}

	return EPDK_OK;
}

#if 1
int AudioResampleEx(__pcm_info_t *Input,__pcm_info_t *Output)
{
	__s32 ret;
	__pcm_info_t tmpInput;
	short* ptmpInput;

	eLIBs_memset(&tmpInput, 0, sizeof(__pcm_info_t));

	if(NULL == Input || NULL == Output)
	{
		__err("invalid para...\n");
		return 0;
	}

	if(Input->Chan == Output->Chan)
	{
		return AudioResample(Input, Output);
	}

	if(1 != Input->Chan
		&& 2 != Input->Chan)
	{
		__wrn("input chn invalid...\n");
		return 0;
	}

	if(1 != Output->Chan
		&& 2 != Output->Chan)
	{
		__wrn("output chn invalid...\n");
		return 0;
	}

	eLIBs_memcpy(&tmpInput, Input, sizeof(__pcm_info_t));

	if(1 == Input->Chan
		&& 2 == Output->Chan)
	{
		short  *psrc, *pdst;
		short* pbuf2;
		int  size2;
		int  i;

		size2 = Input->PcmLen*2*sizeof(__u16);//转为双声道
		pbuf2 = PHY_MALLOC(size2, 1024);
		if(NULL == pbuf2)
		{
			__wrn("mem not enough...\n");
			return 0;
		}

		psrc = Input->PCMPtr;
		pdst = pbuf2;
		for(i = 0 ; i < Input->PcmLen ; i++)
		{
			*pdst++ = *psrc;
			*pdst++ = *psrc++;
		}

		tmpInput.PCMPtr = pbuf2;

		tmpInput.Chan = 2;

	}
	else if(2 == Input->Chan
			&& 1 == Output->Chan)
	{
		short  *psrc, *pdst;
		short* pbuf2;
		int  size2;
		int  i;

		size2 = Input->PcmLen*1*sizeof(__u16);//转为单声道
		pbuf2 = PHY_MALLOC(size2, 1024);
		if(NULL == pbuf2)
		{
			__wrn("mem not enough...\n");
			return 0;
		}

		psrc = Input->PCMPtr;
		pdst = pbuf2;
		for(i = 0 ; i < Input->PcmLen ; i++)
		{
			*pdst = *psrc++;
			*pdst += *psrc++;
			*pdst /= 1;
			pdst++;
		}

		tmpInput.PCMPtr = pbuf2;

		tmpInput.Chan = 1;

	}
	else
	{
		__wrn("may not run here...\n");
		return 0;
	}

	ptmpInput = tmpInput.PCMPtr;//resample会改变input buf值，先备份下

	ret = AudioResample(&tmpInput, Output);

	if(ptmpInput)
	{
		PHY_FREE(ptmpInput);
		ptmpInput = NULL;
	}

	return ret;

}

#else
int AudioResampleEx(__pcm_info_t *Input,__pcm_info_t *Output)
{
	__s32 ret;
	__pcm_info_t tmpInput;
	short* ptmpInput = NULL;
	short* ptmpOutput = NULL;
	short* ptmpBuf;

	eLIBs_memset(&tmpInput, 0, sizeof(__pcm_info_t));

	if(NULL == Input || NULL == Output)
	{
		__err("invalid para...\n");
		return 0;
	}

	if(1 == Input->Chan && Input->Chan == Output->Chan)
	{
		return AudioResample(Input, Output);
	}

	if(1 != Input->Chan
		&& 2 != Input->Chan)
	{
		__wrn("input chn invalid...\n");
		return 0;
	}

	if(1 != Output->Chan
		&& 2 != Output->Chan)
	{
		__wrn("output chn invalid...\n");
		return 0;
	}

	eLIBs_memcpy(&tmpInput, Input, sizeof(__pcm_info_t));

	if(1 == Input->Chan
		&& 2 == Output->Chan)
	{
		short  *psrc, *pdst;
		short* pbuf2;
		int  size2;
		int  i;

		ptmpOutput = Output->PCMPtr;
		ret = AudioResample(Input, Output);

		ptmpBuf = PHY_MALLOC(ret*sizeof(__u16), 1024);
		if(NULL == ptmpBuf)
		{
			__wrn("mem not enough...\n");
			return 0;
		}
		MEM_CPY(ptmpBuf, ptmpOutput, ret*sizeof(__u16));
		for(i = 0 ; i < ret ; i++)
		{
			ptmpOutput[2*i] = ptmpBuf[i];
			ptmpOutput[2*i+1] = ptmpBuf[i];
		}

		if(ptmpBuf)
		{
			PHY_FREE(ptmpBuf);
			ptmpBuf = NULL;
		}

		return ret;

	}
	else if(2 == Input->Chan
			&& 1 == Output->Chan)
	{
		short  *psrc, *pdst;
		short* pbuf2;
		int  size2;
		int  i;

		size2 = Input->PcmLen*1*sizeof(__u16);//转为单声道
		pbuf2 = PHY_MALLOC(size2, 1024);
		if(NULL == pbuf2)
		{
			__wrn("mem not enough...\n");
			return 0;
		}

		psrc = Input->PCMPtr;
		pdst = pbuf2;
		for(i = 0 ; i < Input->PcmLen ; i++)
		{
			*pdst = *psrc++;
			*pdst += *psrc++;
			*pdst /= 1;
			pdst++;
		}

		tmpInput.PCMPtr = pbuf2;

		tmpInput.Chan = 1;

		ptmpInput = tmpInput.PCMPtr;//resample会改变input buf值，先备份下

		ret = AudioResample(&tmpInput, Output);

		if(ptmpInput)
		{
			PHY_FREE(ptmpInput);
			ptmpInput = NULL;
		}

		return ret;

	}
	else if(2 == Input->Chan
			&& 2 == Output->Chan)
	{
		short* ptmpInput1 = NULL;
		short* ptmpInput2 = NULL;
		short* ptmpOutput1 = NULL;
		short* ptmpOutput2 = NULL;
		int i;
		__pcm_info_t tmpInput;
		__pcm_info_t tmpOutput;

		ptmpInput1 = PHY_MALLOC(Input->PcmLen*Input->Chan*sizeof(__u16)/2, 1024);
		if(NULL == ptmpInput1)
		{
			__wrn("mem not enough...\n");
			return 0;
		}

		ptmpInput2 = PHY_MALLOC(Input->PcmLen*Input->Chan*sizeof(__u16)/2, 1024);
		if(NULL == ptmpInput2)
		{
			__wrn("mem not enough...\n");
			return 0;
		}

		ptmpOutput1 = PHY_MALLOC(Input->PcmLen*Input->Chan*sizeof(__u16), 1024);
		if(NULL == ptmpOutput1)
		{
			__wrn("mem not enough...\n");
			return 0;
		}

		ptmpOutput2 = PHY_MALLOC(Input->PcmLen*Input->Chan*sizeof(__u16), 1024);
		if(NULL == ptmpOutput2)
		{
			__wrn("mem not enough...\n");
			return 0;
		}

		for(i = 0 ; i < Input->PcmLen ; i++)
		{
			ptmpInput1[i] = Input->PCMPtr[2*i];
			ptmpInput2[i] = Input->PCMPtr[2*i+1];
		}

		tmpInput.Chan = 1;
		tmpInput.PcmLen = Input->PcmLen;
		tmpInput.PCMPtr = ptmpInput1;
		tmpInput.preamp =0;
		tmpInput.SampleRate = Input->SampleRate;

		tmpOutput.Chan = 1;
		tmpOutput.PcmLen = Input->PcmLen*2;
		tmpOutput.PCMPtr = ptmpOutput1;
		tmpOutput.preamp =0;
		tmpOutput.SampleRate = Output->SampleRate;

		ret = AudioResample(&tmpInput, &tmpOutput);
		//DebugPrintf("ret:%d\n", ret);

		tmpInput.Chan = 1;
		tmpInput.PcmLen = Input->PcmLen;
		tmpInput.PCMPtr = ptmpInput2;
		tmpInput.preamp =0;
		tmpInput.SampleRate = Input->SampleRate;

		tmpOutput.Chan = 1;
		tmpOutput.PcmLen = Input->PcmLen*2;
		tmpOutput.PCMPtr = ptmpOutput2;
		tmpOutput.preamp =0;
		tmpOutput.SampleRate = Output->SampleRate;

		ret = AudioResample(&tmpInput, &tmpOutput);
		//DebugPrintf("ret:%d\n", ret);

		for(i = 0 ; i < ret ; i++)
		{
			Output->PCMPtr[2*i] = ptmpOutput1[i];
			Output->PCMPtr[2*i+1] = ptmpOutput2[i];
		}

		if(ptmpInput1)
		{
			PHY_FREE(ptmpInput1);
			ptmpInput1 = NULL;
		}
		if(ptmpInput2)
		{
			PHY_FREE(ptmpInput2);
			ptmpInput2 = NULL;
		}
		if(ptmpOutput1)
		{
			PHY_FREE(ptmpOutput1);
			ptmpOutput1 = NULL;
		}
		if(ptmpOutput2)
		{
			PHY_FREE(ptmpOutput2);
			ptmpOutput2 = NULL;
		}

		return ret;

	}
	else
	{
		__wrn("may not run here...\n");
		return 0;
	}



	return 0;

}

#endif

__s32 GetCurPlayPara(__audio_dev_para_t *fmt)
{
	__s32 bok;

	bok = EPDK_OK;

	do{

		__audio_play_dev_usr_t          *tmpPlayUsr;

		//__wrn("__audio_rec_reset_fs...\n");

		//reset sample rate
		if(NULL == pPlayDev)
		{
			__wrn("invalid para...\n");
			bok = EPDK_FAIL;
			break;
		}

		if(pPlayDev->activeUsrId < 0)
		{
			__wrn("no active player id...\n");
			bok = EPDK_FAIL;
			break;
		}

		tmpPlayUsr = &pPlayDev->usr[pPlayDev->activeUsrId];
		if(NULL == tmpPlayUsr)
		{
			__wrn("invalid para...\n");
			bok = EPDK_FAIL;
			break;
		}

		eLIBs_memcpy(fmt, &tmpPlayUsr->dst_fmt, sizeof(__audio_dev_para_t));

	}while(0);

	return bok;
}

static __s32 PlayAuxWavBuf(__audio_dev_buf_manager_t* buf_manager, __audio_play_aux_wav_mode_t mode, __audio_pcm_info_t* pcm_info)
{
	__s32 ret;
	__s32 data_size;

	ret = EPDK_OK;

	WRN("PlayAuxWavBuf begin...\n");

	if(NULL == pcm_info)
	{
		WRN("invalid para...\n");
		ret = EPDK_FAIL;
		goto end_play_wav_buf;
	}

	data_size = QueryAuxWavBufSize(buf_manager, AUDIO_DEV_QUERY_BUF_SIZE_DATA);

	if(AUDIO_PLAY_AUX_WAV_MODE_TRUNCATE == mode)
	{
		if(data_size > 0)
		{
			ClearAuxWavBuf(buf_manager);
		}
	}
	else if(AUDIO_PLAY_AUX_WAV_MODE_IGNORE == mode)
	{
		if(data_size > 0)
		{
			WRN("current buf has data, ignore play wav buf...\n");
			ret = EPDK_OK;
			goto end_play_wav_buf;
		}
	}

	data_size = QueryAuxWavBufSize(buf_manager, AUDIO_DEV_QUERY_BUF_SIZE_DATA);
	if(data_size <= 0)
	{
		ret = AppendAuxWavBuf(buf_manager, pcm_info);
	}
	else
	{
		if(AUDIO_PLAY_AUX_WAV_MODE_MIX == mode)
		{
			ret = MixAuxWavBuf(buf_manager, pcm_info);
		}
		else
		{
			ret = AppendAuxWavBuf(buf_manager, pcm_info);
		}
	}

	end_play_wav_buf:;

	WRN("PlayAuxWavBuf end...\n");

	return ret;
}


static __s32 ClearAuxWavBuf(__audio_dev_buf_manager_t* buf_manager)
{
	CircleBufFlush(buf_manager);

	return EPDK_OK;
}

static __s32 AppendAuxWavBuf(__audio_dev_buf_manager_t* buf_manager, __audio_pcm_info_t* pcm_info)
{
	__s32 tmp_ret;
	__s32 ret;
	__s32 data_size;
	int output_sample_num;
	PcmInfo input, output;
	PcmInfo inputA, inputB;
	void* pInput, *pOutput, *pInputA, *pInputB;
	__s32 dst_channel;
	__s32 dst_sample;

	if(NULL == buf_manager)
	{
	   ERR("invalid para...\n");
	   return EPDK_FAIL;
	}

	ret = EPDK_OK;
	MEM_SET(&input, 0, sizeof(PcmInfo));
	MEM_SET(&output, 0, sizeof(PcmInfo));
	MEM_SET(&inputA, 0, sizeof(PcmInfo));
	MEM_SET(&inputB, 0, sizeof(PcmInfo));

	pInput = NULL;
	pOutput = NULL;
	pInputA = NULL;
	pInputB = NULL;

	{
	   __audio_dev_para_t fmt;

	   tmp_ret = GetCurPlayPara(&fmt);
	   if(EPDK_FAIL == tmp_ret)
	   {
		   WRN("GetCurPlayPara fail...\n");
		   ret = EPDK_FAIL;
		   goto end;
	   }

	   dst_channel = fmt.chn;
	   dst_sample = fmt.fs;
	}

	//resample
	if(pcm_info->Chan != dst_channel
	   || pcm_info->SampleRate != dst_sample)
	{
	   input.Chan = pcm_info->Chan;
	   input.PcmLen = pcm_info->PcmLen;
	   input.SampleRate = pcm_info->SampleRate;
	   input.preamp = 0;
	   input.PCMPtr = (short*)(pcm_info->PCMPtr);

	   output.Chan = dst_channel;
	   output.SampleRate = dst_sample;

	   //output.PcmLen = ((__u64)(input.PcmLen)*output.Chan*output.SampleRate+input.Chan*input.SampleRate-1)/(input.Chan*input.SampleRate)+1;
	   output.PcmLen = ((__u64)(input.PcmLen)*output.Chan*output.SampleRate+input.Chan*input.SampleRate-1)/(input.Chan*input.SampleRate)+1;
	   output.PcmLen *= 2;

	   output.preamp = 0;
	   pOutput = output.PCMPtr = PHY_MALLOC(output.PcmLen*output.Chan*sizeof(__u16), 1024);
	   if(NULL == output.PCMPtr)
	   {
		   WRN("mem not enough...\n");
		   ret = EPDK_FAIL;
		   goto end;
	   }

	   MEM_SET(output.PCMPtr, 0, output.PcmLen*output.Chan*sizeof(__u16));

	   WRN("input.Chan=%d, input.PcmLen=%d, input.SampleRate=%d\n",
		input.Chan, input.PcmLen, input.SampleRate);

	   output_sample_num = AudioResampleEx(&input, &output);

	   WRN("output.Chan=%d, output.PcmLen=%d, output.SampleRate=%d\n",
		output.Chan, output.PcmLen, output.SampleRate);

	   if(output_sample_num > output.PcmLen)
	   {
		   WRN("output sample num incorrect, output_sample_num=%d\n", output_sample_num);
		   ret = EPDK_FAIL;
		   goto end;
	   }

	   if(output_sample_num > 0 && output_sample_num <= output.PcmLen)
	   {
		   CircleBufWrite(buf_manager, (__u8*)(pOutput), output_sample_num*output.Chan*sizeof(__u16));
	   }
	   else
		{
		   WRN("output_sample_num=%d\n", output_sample_num);
		}
	}
	else
	{
		CircleBufWrite(buf_manager, (__u8*)(pcm_info->PCMPtr), pcm_info->PcmLen*pcm_info->Chan*sizeof(__u16));
	}

	end:;

	if(pInput)
	{
	  PHY_FREE(pInput);
	  pInput = NULL;
	}

	if(pOutput)
	{
	  PHY_FREE(pOutput);
	  pOutput = NULL;
	}

	if(pInputA)
	{
	  PHY_FREE(pInputA);
	  pInputA = NULL;
	}

	if(pInputB)
	{
	  PHY_FREE(pInputB);
	  pInputB = NULL;
	}

	return ret;
}

static __s32 MixAuxWavBuf(__audio_dev_buf_manager_t *buf_manager, __audio_pcm_info_t* pcm_info)
{
	__s32 tmp_ret;
	__s32 ret;
	__s32 data_size;
	int output_sample_num;
	PcmInfo input, output;
	PcmInfo inputA, inputB;
	PcmInfo resample_pcm;
	void* pInput, *pOutput, *pInputA, *pInputB, *pResample;
	__s32 dst_channel;
	__s32 dst_sample;
	__s32 write_num;
	__s32 read_num;
	__s32 mix_len;

	short* ptmpA, *ptmpB;
	int tmpALen, tmpBLen;

	if(NULL == buf_manager)
	{
	   ERR("invalid para...\n");
	   return EPDK_FAIL;
	}

	ret = EPDK_OK;
	MEM_SET(&input, 0, sizeof(PcmInfo));
	MEM_SET(&output, 0, sizeof(PcmInfo));
	MEM_SET(&inputA, 0, sizeof(PcmInfo));
	MEM_SET(&inputB, 0, sizeof(PcmInfo));
	MEM_SET(&resample_pcm, 0, sizeof(PcmInfo));

	pInput = NULL;
	pOutput = NULL;
	pInputA = NULL;
	pInputB = NULL;
	pResample = NULL;


	{
	   __audio_dev_para_t fmt;

	   tmp_ret = GetCurPlayPara(&fmt);
	   if(EPDK_FAIL == tmp_ret)
	   {
		   WRN("GetCurPlayPara fail...\n");
		   ret = EPDK_FAIL;
		   goto end;
	   }

	   dst_channel = fmt.chn;
	   dst_sample = fmt.fs;
	}


	//resample
	if(pcm_info->Chan != dst_channel
	   || pcm_info->SampleRate != dst_sample)
	{
	   input.Chan = pcm_info->Chan;
	   input.PcmLen = pcm_info->PcmLen;
	   input.SampleRate = pcm_info->SampleRate;
	   input.preamp = 0;
	   input.PCMPtr = (short*)(pcm_info->PCMPtr);

	   output.Chan = dst_channel;
	   output.SampleRate = dst_sample;

	   //output.PcmLen = ((__u64)(input.PcmLen)*output.Chan*output.SampleRate+input.Chan*input.SampleRate-1)/(input.Chan*input.SampleRate)+1;
	   output.PcmLen = ((__u64)(input.PcmLen)*output.Chan*output.SampleRate+input.Chan*input.SampleRate-1)/(input.Chan*input.SampleRate)+1;
	   output.PcmLen *= 2;

	   output.preamp = 0;
	   pOutput = output.PCMPtr = PHY_MALLOC(output.PcmLen*output.Chan*sizeof(__u16), 1024);
	   if(NULL == output.PCMPtr)
	   {
		   WRN("mem not enough...\n");
		   ret = EPDK_FAIL;
		   goto end;
	   }

	   MEM_SET(output.PCMPtr, 0, output.PcmLen*output.Chan*sizeof(__u16));

	   WRN("input.Chan=%d, input.PcmLen=%d, input.SampleRate=%d\n",
		input.Chan, input.PcmLen, input.SampleRate);

	   output_sample_num = AudioResampleEx(&input, &output);

	   WRN("output.Chan=%d, output.PcmLen=%d, output.SampleRate=%d\n",
		output.Chan, output.PcmLen, output.SampleRate);

	   if(output_sample_num > output.PcmLen)
	   {
		   WRN("output sample num incorrect, output_sample_num=%d\n", output_sample_num);
		   ret = EPDK_FAIL;
		   goto end;
	   }

	   //if(output_sample_num > 0 && output_sample_num <= output.PcmLen)
	   {
			resample_pcm.Chan = output.Chan;
			resample_pcm.PcmLen = output_sample_num;
			resample_pcm.preamp = 0;
			resample_pcm.SampleRate = output.SampleRate;

			//output buffer转交给resample_pcm buffer
			resample_pcm.PCMPtr = output.PCMPtr;
			output.PCMPtr = NULL;
	   }
	}
	else
	{
		resample_pcm.Chan = pcm_info->Chan;
		resample_pcm.PcmLen = pcm_info->PcmLen;
		resample_pcm.preamp = 0;
		resample_pcm.SampleRate = pcm_info->SampleRate;

		pResample = resample_pcm.PCMPtr = PHY_MALLOC(resample_pcm.PcmLen*resample_pcm.Chan*sizeof(__u16), 1024);
		if(NULL == resample_pcm.PCMPtr)
		{
		   WRN("mem not enough...\n");
		   ret = EPDK_FAIL;
		   goto end;
		}
		MEM_CPY(resample_pcm.PCMPtr, pcm_info->PCMPtr, resample_pcm.PcmLen*resample_pcm.Chan*sizeof(__u16));
	}

	data_size = CircleBufQuerySize(buf_manager, AUDIO_DEV_QUERY_BUF_SIZE_DATA);

	if(data_size <= 0)
	{
		write_num = CircleBufWrite(buf_manager, (__u8*)(resample_pcm.PCMPtr), resample_pcm.PcmLen*resample_pcm.Chan*sizeof(__u16));
	}
	else
	{
		//mix
		inputA.Chan = dst_channel;
		inputA.SampleRate = dst_sample;
		inputA.preamp = 0;

		mix_len = CircleBufQuerySize(buf_manager, AUDIO_DEV_QUERY_BUF_SIZE_DATA);
		mix_len /= dst_channel*sizeof(__u16);

		if(mix_len > resample_pcm.PcmLen)
		{
			mix_len = resample_pcm.PcmLen;
		}

		inputA.PcmLen = mix_len;
		pInputA = inputA.PCMPtr = PHY_MALLOC(data_size, 1024);
		if(NULL == inputA.PCMPtr)
		{
			WRN("mem not enough...\n");
			ret = EPDK_FAIL;
			goto end;
		}

		MEM_SET(inputA.PCMPtr, 0, data_size);

		read_num = CircleBufRead(buf_manager, (__u8*)(inputA.PCMPtr), data_size);
		if(read_num < data_size)
		{
			WRN("circle buf read fail...\n");
			ret = EPDK_FAIL;
			goto end;
		}

		CircleBufFlush(buf_manager);

		//resample_pcm buffer转交给inputB
		inputB.Chan = dst_channel;
		inputB.PcmLen = mix_len;
		inputB.preamp = 0;
		inputB.SampleRate = dst_sample;
		pInputB = inputB.PCMPtr = resample_pcm.PCMPtr;
		resample_pcm.PCMPtr = NULL;

		output.Chan = inputB.Chan;
		output.PcmLen = mix_len;
		output.preamp = 0;
		output.SampleRate = inputB.SampleRate;
		pOutput = output.PCMPtr = PHY_MALLOC(output.PcmLen*output.Chan*sizeof(__u16), 1024);
		if(NULL == output.PCMPtr)
		{
			WRN("mem not enough...\n");
			ret = EPDK_FAIL;
			goto end;
		}

		MEM_SET(output.PCMPtr, 0, output.PcmLen*output.Chan*sizeof(__u16));

		ptmpA = inputA.PCMPtr;
		ptmpB = inputB.PCMPtr;
		tmpALen = data_size/dst_channel/sizeof(__u16);
		tmpBLen = resample_pcm.PcmLen;
		ret = AudioMixFuc(&inputA, &inputB, &output);

		if(EPDK_FAIL == ret)
		{
			WRN("mix audio data fail...\n");
			ret = EPDK_FAIL;
			goto end;
		}

		//写回到circle buf
		write_num = CircleBufWrite(buf_manager, (__u8*)(pOutput), output.PcmLen*output.Chan*sizeof(__u16));

		//写多余未mix的部分
		if(tmpALen > mix_len)
		{
			write_num = CircleBufWrite(buf_manager, (__u8*)(ptmpA)+mix_len*output.Chan*sizeof(__u16), (tmpALen-mix_len)*output.Chan*sizeof(__u16));
		}
		else if(tmpBLen > mix_len)
		{
			write_num = CircleBufWrite(buf_manager, (__u8*)(ptmpB)+mix_len*output.Chan*sizeof(__u16), (tmpBLen-mix_len)*output.Chan*sizeof(__u16));
		}
		else
		{
			__wrn("may not run here...\n");
		}
	}

	if(write_num != output.PcmLen*output.Chan*sizeof(__u16))
	{
		WRN("write_num != data_size...\n");
	}

	end:;

	if(pInput)
	{
	  PHY_FREE(pInput);
	  pInput = NULL;
	}

	if(pOutput)
	{
	  PHY_FREE(pOutput);
	  pOutput = NULL;
	}

	if(pInputA)
	{
	  PHY_FREE(pInputA);
	  pInputA = NULL;
	}

	if(pInputB)
	{
	  PHY_FREE(pInputB);
	  pInputB = NULL;
	}

	if(pResample)
	{
		PHY_FREE(pResample);
		pResample = NULL;
	}

	return ret;
}

static __s32 QueryAuxWavBufSize(__audio_dev_buf_manager_t *buf_manager, __u32 type)
{
	return CircleBufQuerySize(buf_manager, type);
}


