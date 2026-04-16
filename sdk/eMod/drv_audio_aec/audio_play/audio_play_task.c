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

extern __audio_rec_dev_t      *audio_rec_dev;

extern __drv_audio_t       *g_drvAudio;

extern ES_FILE* g_fp_play_dat;


#define USE_AUDIO_GAIN      (1)


#if AUDIO_PLAY_EX&&AUDIO_SUPPORT_ECHO

#define AUDIO_PLAY_WIDTH_REC(psrc_buf, src_buf_size, src_alloc_size, log_str)\
do{\
	__audio_dev_buf_manager_t* buf_manager;\
	__audio_dev_para_t* fmt;\
	__audio_play_dev_usr_t          *tmpPlayUsr;\
	if(g_drvAudio->audio_dv_mode)\
	{\
		break;\
	}\
\
	__wrn("AUDIO_PLAY_WIDTH_REC...\n");\
	if(NULL == audio_rec_dev)\
	{\
		__wrn("audio rec not opened...\n");\
		break;\
	}\
	if(AUDIO_DEV_STAT_RUN != audio_rec_dev->status)\
	{\
		DebugPrintf("audio rec not running...\n");\
		break;\
	}\
	buf_manager = &audio_rec_dev->echo_buf;\
	if(NULL == pPlayDev)\
	{\
		__wrn("invalid para...\n");\
		break;\
	}\
	if(pPlayDev->activeUsrId < 0)\
	{\
		__wrn("invalid para...\n");\
		break;\
	}\
	tmpPlayUsr = &pPlayDev->usr[pPlayDev->activeUsrId];\
	if(1==AUDIO_REC_FIXED_FS)\
	{\
		fmt = &tmpPlayUsr->dst_fmt;\
	}\
	else\
	{\
		fmt = &audio_rec_dev->fmt;\
	}\
	AUDIO_PLAY_WIDTH_DATA(psrc_buf, src_buf_size, src_alloc_size, log_str, buf_manager, fmt)\
}while(0);

#else
#define AUDIO_PLAY_WIDTH_REC(...)
#endif

#if AUDIO_PLAY_EX&&AUDIO_SUPPORT_AUX_WAV_FILE

#define AUDIO_PLAY_WIDTH_AUX_WAV(psrc_buf, src_buf_size, src_alloc_size, log_str)\
do{\
	__audio_dev_buf_manager_t* buf_manager;\
	__audio_dev_para_t fmt;\
	__audio_dev_para_t *pfmt;\
	__s32 ret;\
	if(g_drvAudio->audio_dv_mode)\
	{\
		break;\
	}\
\
	if(NULL == pPlayDev)\
	{\
		__wrn("audio rec not open...\n");\
		break;\
	}\
	AUX_WAV_SEM_PEND\
	buf_manager = &pPlayDev->aux_wav_buf;\
	ret = GetCurPlayPara(&fmt);\
	if(EPDK_FAIL == ret)\
	{\
		__wrn("GetCurPlayPara fail...\n");\
		AUX_WAV_SEM_POST\
		break;\
	}\
	pfmt = &fmt;\
	AUDIO_PLAY_WIDTH_DATA(psrc_buf, src_buf_size, src_alloc_size, log_str, buf_manager, pfmt)\
	AUX_WAV_SEM_POST\
}while(0);

#else
#define AUDIO_PLAY_WIDTH_AUX_WAV(...)
#endif

#define AUDIO_PLAY_WIDTH_DATA(psrc_buf, src_buf_size, src_alloc_size, log_str, buf_manager, fmt)\
{\
	__s32 ret;\
	__s32 size;\
\
	size = src_buf_size;\
	ECHO_PLAYREC_SEM_PEND\
	ret = __audio_play_width_buf_data(psrc_buf, &size, src_alloc_size, buf_manager, fmt);\
	ECHO_PLAYREC_SEM_POST\
	if(EPDK_OK == ret)\
	{\
		src_buf_size = size;         \
	}\
	else\
	{\
		__wrn("__audio_play_width_data fail...\n");\
	}\
\
}

//__wrn(log_str##"src_buf_size=%d\n", src_buf_size);

#if AUDIO_PLAY_EX&&AUDIO_SUPPORT_ECHO

#define AUDIO_PLAY_EC_PROC(psrc_buf, src_buf_size, src_alloc_size, log_str)\
do\
{\
	__audio_play_ec_proc(psrc_buf, &src_buf_size, src_alloc_size);\
}while(0);

#else
#define AUDIO_PLAY_EC_PROC(...)

#endif

extern __s32 GetCurPlayPara(__audio_dev_para_t *fmt);

static __s32 __audio_play_width_buf_data(__u8* psrc, __s32* psrc_size, __u32 src_alloc_size
	, __audio_dev_buf_manager_t* buf_manager
	, __audio_dev_para_t* fmt);

#if 0
#define dump_to_file(...)
#else
static __s32 dump_to_file(char* pbuf, __s32 size)
{
	#if 1
	if(g_fp_play_dat)
	{
		eLIBs_fwrite(pbuf, 1, size, g_fp_play_dat);
	}
	#endif

	return EPDK_OK;
}
#endif

#define AUDIO_DUMP1 0
#define AUDIO_DUMP2 0

#if AUDIO_DUMP1
static ES_FILE* g_fp_play_dat1 = NULL;
static __s32 dump1(char* pbuf, __s32 size)
{
	if(g_fp_play_dat1)
	{
		eLIBs_fwrite(pbuf, 1, size, g_fp_play_dat1);
	}
}
#else
#define dump1(...)
#endif

#if AUDIO_DUMP2
ES_FILE* g_fp_play_dat2 = NULL;
static __s32 dump2(char* pbuf, __s32 size)
{
	if(g_fp_play_dat2)
	{
		eLIBs_fwrite(pbuf, 1, size, g_fp_play_dat2);
	}
}
#else
#define dump2(...)
#endif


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
static __s32 _ProcAudioChnMode(__s32 nChn, __s32 nSampCnt, void *pSampBuf)
{
	__s32   i;
	__u16   *tmpLeft = (__u16 *)pSampBuf;
	__u16   *tmpRight = (__u16 *)pSampBuf;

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
					if(0 == pPlayDev->audio_channel_mode)
					{
						*tmpRight = *tmpLeft;
					}
					else
					{
						*tmpLeft = *tmpRight;
					}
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
					if(0 == pPlayDev->audio_channel_mode)
					{
						*tmpLeft = *tmpRight;
					}
					else
					{
						*tmpRight = *tmpLeft;
					}
					tmpRight += 2;
					tmpLeft  += 2;
				}
			}
			break;
		}

		case AUDIO_DEV_CHANNEL_STEREO:
		{
			if(nChn == 2)
			{
				for(i=0; i<nSampCnt; i++)
				{
					if(0 == pPlayDev->audio_channel_mode)
					{
					}
					else
					{
						__u16 data;

						data = *tmpLeft;
						*tmpLeft = *tmpRight;
						*tmpRight = data;
					}
					tmpRight += 2;
					tmpLeft  += 2;
				}
			}
			break;
		}
		default:
		{
			//need not process
			break;
		}
	}

	return EPDK_OK;
}

extern void CircleBufResampleWrite(__audio_dev_buf_manager_t *buf_par,
		__u8 *buf, __u32 size,
		__audio_dev_para_t* src_fmt,
		__audio_dev_para_t* dst_fmt,
		__s32 writeZero);



static __s32 __audio_play_2to1_chn(__u8* pbuf, __u32 size
		, __u8* pout, __u32 out_buf_size, __s32 src_chn, __s32* sample_num)
{
	short* pdst;
	short* psrc;
	//short* porg;
	int i;

#if 1//加强判断

	if(out_buf_size&0x01)
	{
		__err("invalid para...\n");
		return EPDK_FAIL;
	}
#endif
	if(size < (out_buf_size<<1))
	{
		__err("invalid para...\n");
		return EPDK_FAIL;
	}


	//*sample_num = out_buf_size/sizeof(__u16);

	if(1 == src_chn)
	{
		if(pout != pbuf)
		{
			eLIBs_memset(pout, 0, out_buf_size);
			eLIBs_memcpy(pout, pbuf, out_buf_size);
		}
		return EPDK_OK;
	}

	pdst = (short*)(pout);
	psrc = (short*)(pbuf);
	//porg = (short*)(pbuf);

	for(i = 0 ; i < *sample_num ; i++)
	{
		*pdst++ = *psrc++;
		psrc++;
	}

	return EPDK_OK;
}

#if 0
static __s32 __audio_play_ec_proc(__u8* psrc, __s32* psrc_size, __u32 src_alloc_size)
{
	__s32 bok;
	__s32 src_size;
	static __u8 buffer[AUDIO_PLAY_DMA_BUF_SIZE / 2] = {0};

	src_size = *psrc_size;
	bok = EPDK_OK;

	if(g_drvAudio->audio_dv_mode)
	{
		return bok;
	}

	if(0 == g_drvAudio->audio_ec_en_flag)
	{
		return bok;
	}

	if(0 == *psrc_size)
	{
		return EPDK_OK;
	}

	#if ECHO_CANCEL_EN

	ECHO_PLAYREC_SEM_PEND;

	eLIBs_memset(buffer, 0, AUDIO_PLAY_DMA_BUF_SIZE / 2);
	eLIBs_memcpy(buffer, psrc, src_size);

	do
	{//store playing data to ec buffer
		//psrc, *psrc_size
		__s32 free_size;
		__s32 data_size;
		__s32 need_size;
		__audio_play_dev_usr_t          *tmpPlayUsr;
		__audio_dev_para_t src_fmt;
		__audio_dev_para_t dst_fmt;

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

		if(NULL == audio_rec_dev)
		{
			bok = EPDK_FAIL;
			break;
		}
#if 1
		{
			__s32 sample_num;

			if((1 != tmpPlayUsr->dst_fmt.chn) && (2 != tmpPlayUsr->dst_fmt.chn))
			{
				eLIBs_printf("============tmpPlayUsr->dst_fmt.chn para error : %d==================\n", tmpPlayUsr->dst_fmt.chn);
			}

			sample_num = src_size/tmpPlayUsr->dst_fmt.chn/sizeof(__u16);


			//__audio_play_2to1_chn(buffer, src_size, buffer, src_size/2, tmpPlayUsr->dst_fmt.chn, &sample_num);

			//src_size = sample_num*sizeof(__u16);
		}
#endif
		#if AUDIO_REC_FIXED_FS

		need_size = (src_size) * audio_rec_dev->fixed_fs*audio_rec_dev->fixed_chn /(tmpPlayUsr->dst_fmt.fs*tmpPlayUsr->dst_fmt.chn);
		free_size = CircleBufQuerySize(&g_drvAudio->audio_ec_playback_buf, AUDIO_DEV_QUERY_BUF_SIZE_FREE);
		if(need_size > free_size)
		{
			__wrn("playback ec buffer over flow...\n");
			CircleBufFakeRead(&g_drvAudio->audio_ec_playback_buf, need_size);
		}

		src_fmt.bps = tmpPlayUsr->dst_fmt.bps;
		src_fmt.fs = tmpPlayUsr->dst_fmt.fs;
		src_fmt.chn = tmpPlayUsr->dst_fmt.chn;

		dst_fmt.bps = audio_rec_dev->fixed_bps;
		dst_fmt.fs = audio_rec_dev->fixed_fs;
		dst_fmt.chn = audio_rec_dev->fixed_chn;
		CircleBufResampleWrite(&g_drvAudio->audio_ec_playback_buf,
				buffer,
				src_size,
				&src_fmt,
				&dst_fmt,
				0);

		#else

		free_size = CircleBufQuerySize(&g_drvAudio->audio_ec_playback_buf, AUDIO_DEV_QUERY_BUF_SIZE_FREE);
		if(src_size <= free_size)
		{
			CircleBufWrite(&g_drvAudio->audio_ec_playback_buf, buffer, src_size);
			break;
		}

		__msg("playback ec buffer over flow...\n");
		CircleBufFakeRead(&g_drvAudio->audio_ec_playback_buf, src_size/*AUDIO_REC_DMA_BUF_SIZE/2*/);

		free_size = CircleBufQuerySize(&g_drvAudio->audio_ec_playback_buf, AUDIO_DEV_QUERY_BUF_SIZE_FREE);
		if(src_size <= free_size)
		{
			CircleBufWrite(&g_drvAudio->audio_ec_playback_buf, buffer, src_size);
			break;
		}
		else
		{
			__wrn("playback ec buf not enough, may not run here...\n");
		}
		#endif

	}while(0);

	do
	{//update audio_ec_begin_flag
		__s32 data_size;

		data_size = CircleBufQuerySize(&g_drvAudio->audio_ec_playback_buf, AUDIO_DEV_QUERY_BUF_SIZE_DATA);
		if((__u32)data_size >= (__u32)(g_drvAudio->audio_ec_playback_threadhold))
		{
			g_drvAudio->audio_ec_begin_flag = 1;
		}
		else if(data_size <= 0)
		{
			g_drvAudio->audio_ec_begin_flag = 0;
		}

	}while(0);

	ECHO_PLAYREC_SEM_POST;

	#endif

	return bok;
}
#else
static __s32 __audio_play_ec_proc(__u8* psrc, __s32* psrc_size, __u32 src_alloc_size)
{
	__s32 bok;

	bok = EPDK_OK;

	if(g_drvAudio->audio_dv_mode)
	{
		return bok;
	}

	if(0 == g_drvAudio->audio_ec_en_flag)
	{
		return bok;
	}

	if(0 == *psrc_size)
	{
		return EPDK_OK;
	}

	#if ECHO_CANCEL_EN

	ECHO_PLAYREC_SEM_PEND;

	do
	{//store playing data to ec buffer
		//psrc, *psrc_size
		__s32 free_size;
		__s32 data_size;
		__s32 need_size;
		__audio_play_dev_usr_t          *tmpPlayUsr;
		__audio_dev_para_t src_fmt;
		__audio_dev_para_t dst_fmt;


		#if AUDIO_REC_FIXED_FS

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

		if(NULL == audio_rec_dev)
		{
			bok = EPDK_FAIL;
			break;
		}

		need_size = (*psrc_size) * audio_rec_dev->fixed_fs*audio_rec_dev->fixed_chn /(tmpPlayUsr->dst_fmt.fs*tmpPlayUsr->dst_fmt.chn);
		free_size = CircleBufQuerySize(&g_drvAudio->audio_ec_playback_buf, AUDIO_DEV_QUERY_BUF_SIZE_FREE);
		if(need_size > free_size)
		{
			__wrn("playback ec buffer over flow...\n");
			CircleBufFakeRead(&g_drvAudio->audio_ec_playback_buf, need_size);
		}

		src_fmt.bps = tmpPlayUsr->dst_fmt.bps;
		src_fmt.fs = tmpPlayUsr->dst_fmt.fs;
		src_fmt.chn = tmpPlayUsr->dst_fmt.chn;

		dst_fmt.bps = audio_rec_dev->fixed_bps;
		dst_fmt.fs = audio_rec_dev->fixed_fs;
		dst_fmt.chn = audio_rec_dev->fixed_chn;
		CircleBufResampleWrite(&g_drvAudio->audio_ec_playback_buf,
				psrc,
				*psrc_size,
				&src_fmt,
				&dst_fmt,
				0);

		#else

		free_size = CircleBufQuerySize(&g_drvAudio->audio_ec_playback_buf, AUDIO_DEV_QUERY_BUF_SIZE_FREE);
		if(*psrc_size <= free_size)
		{
			CircleBufWrite(&g_drvAudio->audio_ec_playback_buf, psrc, *psrc_size);
			break;
		}

		__msg("playback ec buffer over flow...\n");
		CircleBufFakeRead(&g_drvAudio->audio_ec_playback_buf, *psrc_size/*AUDIO_REC_DMA_BUF_SIZE/2*/);

		free_size = CircleBufQuerySize(&g_drvAudio->audio_ec_playback_buf, AUDIO_DEV_QUERY_BUF_SIZE_FREE);
		if(*psrc_size <= free_size)
		{
			CircleBufWrite(&g_drvAudio->audio_ec_playback_buf, psrc, *psrc_size);
			break;
		}
		else
		{
			__wrn("playback ec buf not enough, may not run here...\n");
		}
		#endif

	}while(0);

	do
	{//update audio_ec_begin_flag
		__s32 data_size;

		data_size = CircleBufQuerySize(&g_drvAudio->audio_ec_playback_buf, AUDIO_DEV_QUERY_BUF_SIZE_DATA);
		if((__u32)data_size >= (__u32)(g_drvAudio->audio_ec_playback_threadhold))
		{
			g_drvAudio->audio_ec_begin_flag = 1;
		}
		else if(data_size <= 0)
		{
			g_drvAudio->audio_ec_begin_flag = 0;
		}

	}while(0);

	ECHO_PLAYREC_SEM_POST;

	#endif

	return bok;
}

#endif
static __s32 __audio_play_width_buf_data(__u8* psrc, __s32* psrc_size, __u32 src_alloc_size
	, __audio_dev_buf_manager_t* buf_manager
	, __audio_dev_para_t* fmt)
{
	__s32 bok;
	__u8* prec_buf;
	__u32 rec_buf_size;
	__s32 rec_buf_to_read_size;

#if 0//test 112350
	if(0 != *psrc_size)
	{
		__wrn("test *psrc_size=%d...\n", *psrc_size);
	}
#endif

	bok = EPDK_FAIL;

#if AUDIO_SUPPORT_ECHO
	do{
		__audio_play_dev_usr_t          *tmpPlayUsr;

		__u8 rec_chn;
		__u8 rec_bps;
		__u32 rec_fs;

		__u8 play_chn;
		__u8 play_bps;
		__u32 play_fs;

		__s32 ret;

		bok = EPDK_OK;

		if(NULL == pPlayDev)
		{
			DebugPrintf("invalid para...\n");
			bok = EPDK_FAIL;
			break;
		}

		if(pPlayDev->activeUsrId < 0)
		{
			__wrn("invalid para...\n");
			bok = EPDK_FAIL;
			break;
		}

		if(NULL == psrc || NULL == psrc_size)
		{
			__wrn("invalid para...\n");
			bok = EPDK_FAIL;
			break;
		}

		tmpPlayUsr = &pPlayDev->usr[pPlayDev->activeUsrId];

		rec_chn = fmt->chn;
		rec_bps = fmt->bps;
		rec_fs = fmt->fs;

		play_chn = tmpPlayUsr->dst_fmt.chn;
		play_bps = tmpPlayUsr->dst_fmt.bps;
		play_fs = tmpPlayUsr->dst_fmt.fs;

#if 0//19 用一个声道录音
		if(rec_chn != play_chn)
		{
			__wrn("rec_chn invalid...\n");
			bok = EPDK_FAIL;
			break;
		}
#endif
		if(rec_bps != play_bps)
		{
			__wrn("play_bps invalid...\n");
			bok = EPDK_FAIL;
			break;
		}

		if(rec_fs != play_fs)
		{
			__wrn("rec_fs invalid...\n");
			bok = EPDK_FAIL;
			break;
		}

		if(*psrc_size > src_alloc_size)
		{
			__wrn("play buf bigger than dma full buffer...\n");
			bok = EPDK_FAIL;
			break;
		}

		prec_buf = pPlayDev->audio_rec_mix_buf;
		rec_buf_size = pPlayDev->audio_rec_mix_buf_size;
		if(rec_buf_size > src_alloc_size)
		{
			rec_buf_size = src_alloc_size;
		}

		rec_buf_to_read_size = rec_buf_size;

		eLIBs_memset((__u8*)psrc+(*psrc_size), 0, src_alloc_size-(*psrc_size));

		eLIBs_memset(prec_buf, 0, pPlayDev->audio_rec_mix_buf_size);

		rec_buf_size = CircleBufRead(buf_manager, prec_buf, rec_buf_to_read_size);
		if(rec_buf_size < rec_buf_to_read_size)
		{
			//DebugPrintf("not enough rec data to read...\n");
		}


#if 0//test 112350
		{
			static __s32 flag = 0;
			if(1 == flag)
			{
				eLIBs_memset(prec_buf, 0, rec_buf_to_read_size);
			}
		}
#endif

#if 0//test 112350
			if(0 == rec_buf_size)
			{
				*psrc_size = 0;
			}
			else
			{
				eLIBs_memset(psrc, 0, src_alloc_size);
				eLIBs_memcpy(psrc, prec_buf, rec_buf_size);
				*psrc_size = rec_buf_size;
			}

			bok = EPDK_OK;
			break;
#endif


		if(0 == rec_buf_size)
		{
			__wrn("no rec data to read...\n");
			bok = EPDK_FAIL;
			break;
		}

		{//begin mix audio
			PcmInfo output;
			PcmInfo inputA, inputB;
			__s32 mix_len;

			mix_len = rec_buf_size/play_chn/sizeof(__u16);

			if(mix_len < *psrc_size/play_chn/sizeof(__u16))
			{
				mix_len = *psrc_size/play_chn/sizeof(__u16);
			}

			if(0 == mix_len)
			{
				int a = 0;
			}

			inputA.Chan = play_chn;
			inputA.PcmLen = mix_len;
			inputA.PCMPtr = (short*)psrc;
			inputA.preamp = 0;
			inputA.SampleRate = play_fs;

			inputB.Chan = play_chn;//rec_chn;19只用一个声道录音,但此时rec数据已是双声道
			inputB.PcmLen = mix_len;
			inputB.PCMPtr = (short*)prec_buf;
			inputB.preamp = 0;
			inputB.SampleRate = rec_fs;

			output.Chan = play_chn;
			output.PcmLen = mix_len;
			output.PCMPtr = (short*)psrc;
			output.preamp = 0;
			output.SampleRate = play_fs;


			ret = AudioMixFuc(&inputB, &inputA, &output);

			if(EPDK_FAIL == ret)
			{
				__wrn("mix audio data fail...\n");
				ret = EPDK_FAIL;
				break;
			}

			//eLIBs_memcpy(psrc, output.PCMPtr, src_alloc_size);
			//*psrc_size = src_alloc_size;
			if(*psrc_size < rec_buf_size)
			{
				*psrc_size = rec_buf_size;
			}
		}

	}while(0);


#endif

	return bok;
}


__s32 audio_play_zero_buffers(void)
{
#if 1
	if(pPlayDev)
	{//给一段空0数据的buffer，避免暂停状态播放最后一个sample扑扑音
		OS_SEM_DATA tmpSemDat = {0};

		__wrn("pPlayDev->activeUsrId=%d\n", pPlayDev->activeUsrId);
		if(pPlayDev->activeUsrId >= 0)
		{
			//send message to audio play main task
			esKRNL_QPost(pPlayDev->msg, (void *)(AUDIO_USR_MSG_PAUSE_PROC|((pPlayDev->activeUsrId)<<16)));
			//release semaphore to wakeup audio play device
			esKRNL_SemQuery(pPlayDev->pSemProc, &tmpSemDat);
			if(tmpSemDat.OSCnt == 0)
			{
				esKRNL_SemPost(pPlayDev->pSemProc);
			}
		}

	}
#endif

	return EPDK_OK;
}

static __s32 do_gain(short* pbuf, int len, int channel, int preamp)
{
	__s32 bok;

	bok = EPDK_OK;

	#if AUDIO_PLAY_GAIN_CTRL

	do{//gain
		__s32 ret;
		__audio_gain_para_t gain={0};

		gain.InputChan = channel;
		gain.InputLen = len;
		gain.InputPtr = (short*)pbuf;
		gain.OutputChan = gain.InputChan;
		gain.OutputPtr = (short*)pbuf;
		gain.preamp = preamp;

		//{
		//    DebugPrintf("gain.InputChan:%d, gain.InputLen:%d, gain.InputPtr:0x%x, gain.OutputChan:%d, gain.OutputPtr:0x%x,gain.preamp:%d\n",
		//        gain.InputChan, gain.InputLen, gain.InputPtr, gain.OutputChan, gain.OutputPtr, gain.preamp);
		//
		//}

		ret = do_AudioGain(&gain);
		if(0 == ret)
		{
			__wrn("do audio gain fail...\n");
			bok = EPDK_FAIL;
			break;
		}

	}while(0);

	#endif

	return bok;

}

#if 0
#define TEST_NOICE1(...) DebugPrintf(__VA_ARGS__);esKRNL_TimeDly(200);
#else
#define TEST_NOICE1(...)
#endif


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
//    __audio_gain_para_t         tmpAudGain;

	__inf("-------------------- audio play main task run!\n");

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

					#if AUDIO_DUMP1
						g_fp_play_dat1 = eLIBs_fopen("f:\\dump1.pcm", "wb");
					#endif

					#if AUDIO_DUMP2
						g_fp_play_dat2 = eLIBs_fopen("f:\\dump2.pcm", "wb");
					#endif

					//check if need switch active user
					tmpUsr	= &pPlayDev->usr[(usr_msg >> 16) & 0xffff];

					if(!(pPlayDev->masterUsrId < 0))
					{
						//master user is valid, only master user can be actived
						if(pPlayDev->masterUsrId == tmpUsr->usrId)
						{
							ECHO_PLAYREC_SEM_PEND
							//current user is master, active it
							last_usr = pPlayDev->activeUsrId;
							pPlayDev->activeUsrId = tmpUsr->usrId;
							switch_usr_flag = 1;
							pPlayDev->switch_usr_flag = 1;
							ECHO_PLAYREC_SEM_POST
						}
					}
					else
					{
						ECHO_PLAYREC_SEM_PEND
						//master user is not invalid, just active current user
						last_usr = pPlayDev->activeUsrId;
						pPlayDev->activeUsrId = tmpUsr->usrId;
						switch_usr_flag = 1;
						pPlayDev->switch_usr_flag = 1;
						ECHO_PLAYREC_SEM_POST
					}

					if(switch_usr_flag)
					{
						if(!(last_usr < 0))
						{
							eLIBs_memset(tmpDmaBuf0, 0, AUDIO_PLAY_DMA_BUF_SIZE);//write zero when stop dma

							//last user is valid stop audio play
							//AUDIO_PHY_SetVolume(AUDIO_BSP_DEV_TYPE_PLAY, 0);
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
						#if 0//112350
							AUDIO_PHY_SetChannel(AUDIO_BSP_DEV_TYPE_PLAY, 2);
						#endif
						AUDIO_PHY_SetSampWidth(AUDIO_BSP_DEV_TYPE_PLAY, tmpUsr->dst_fmt.bps);
						switch(tmpUsr->dst_fmt.fs)
						{
							case 8000:
							case 16000:
							case 11025:
							case 22050:
							{
								tmpDmaHalfSize = tmpDma->uBufSize/8;
								break;
							}
							case 32000:
							{
								tmpDmaHalfSize = tmpDma->uBufSize/4;
								break;
							}
							default:
							{
								tmpDmaHalfSize = tmpDma->uBufSize/2;
								break;
							}
						}
						tmpDmaBuf1 = tmpDma->pBuf+tmpDmaHalfSize;

						//AUDIO_PHY_SetSampRate(AUDIO_BSP_DEV_TYPE_PLAY, tmpUsr->dst_fmt.fs);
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

							__wrn("tmpUsr->dst_fmt.fs:%d\n", tmpUsr->dst_fmt.fs);
							__wrn("read PLL audio codc ctrl task5-  0x0008 regiser0is 0x%x!\n",
								(*(volatile unsigned long *)(0xf1c20000+0x0008)));

							AUDIO_PHY_Start(AUDIO_BSP_DEV_TYPE_PLAY, g_drvAudio->audio_ctrl_callback, 0);
							__here__;
							__wrn("ADDA_R_DAC_DIGI_CTL1 = %x\n",(*(volatile __u32 *)(0xf1c23c00)));//ADDA_R_DAC_DIGI_CTL);
							__wrn("ADDA_R_DAC_FIFO_CTL1 = %x\n",(*(volatile __u32 *)(0xf1c23c00+0x04)));//ADDA_R_DAC_FIFO_CTL);
							__wrn("ADDA_R_DAC_ANA_CTL 1 = %x\n",(*(volatile __u32 *)(0xf1c23c00+0x20)));
							__here__;


						}
						//AUDIO_PHY_Start(AUDIO_BSP_DEV_TYPE_PLAY, g_drvAudio->audio_ctrl_callback);
						AUDIO_PHY_SetVolume(AUDIO_BSP_DEV_TYPE_PLAY, g_drvAudio->playvolume);
						//set user flag for process audio data
						pPlayDev->usr_flag |= (1<<pPlayDev->activeUsrId);
						tmpDma->next_data = 0;
						tmpDma->next_data_size = 0;
					}

					#if AUDIO_SUPPORT_ECHO//真正重新start以后，设置录音数据存储标记
						ECHO_PLAYREC_SEM_PEND
						pPlayDev->stop_store_record_data_flag = 0;
						ECHO_PLAYREC_SEM_POST
					#endif

					#if AUDIO_SUPPORT_AUX_WAV_FILE
						AUX_WAV_SEM_PEND

						if(pPlayDev)
						{
							CircleBufFlush(&pPlayDev->aux_wav_buf);
						}
						AUX_WAV_SEM_POST
					#endif

					#if 0
					{//开始时清空buffer
						OS_SEM_DATA tmpSemDat = {0};

						__wrn("pPlayDev->activeUsrId=%d\n", pPlayDev->activeUsrId);
						if(pPlayDev->activeUsrId >= 0)
						{
							//send message to audio play main task
							esKRNL_QPost(pPlayDev->msg, (void *)(AUDIO_USR_MSG_TEST|((pPlayDev->activeUsrId)<<16)));
							//release semaphore to wakeup audio play device
							esKRNL_SemQuery(pPlayDev->pSemProc, &tmpSemDat);
							if(tmpSemDat.OSCnt == 0)
							{
								esKRNL_SemPost(pPlayDev->pSemProc);
							}
						}

					}
					#endif

#if 0
		  {//////////start
#define _ADDA_PHY_BASE  (0Xf1C23C00)
#define _ADDA_MEM_SZ    (1024)

#define _ADDA_R_OFST(n)     (0X00 + (n)*4U)

#define ADDA_o_DAC_DIGI_CTL             _ADDA_R_OFST(0)
#define ADDA_o_DAC_FIFO_CTL             _ADDA_R_OFST(1)
#define ADDA_o_DAC_FIFO_STA             _ADDA_R_OFST(2)
#define ADDA_o_DAC_TX_DATA              _ADDA_R_OFST(3)
#define ADDA_o_DAC_ANA_CTL              _ADDA_R_OFST(4)
#define ADDA_o_ANA_TUNING               _ADDA_R_OFST(5)
#define ADDA_o_DAC_DEBUG                _ADDA_R_OFST(6)
#define ADDA_o_ADC_FIFO_CTL             _ADDA_R_OFST(7)
#define ADDA_o_ADC_FIFO_STA             _ADDA_R_OFST(8)
#define ADDA_o_ADC_RX_DATA              _ADDA_R_OFST(9)
#define ADDA_o_ADC_ANA_CTL              _ADDA_R_OFST(10)
#define ADDA_o_ADC_DEBUG                _ADDA_R_OFST(11)
#define ADDA_o_DAC_TX_CNT               _ADDA_R_OFST(12)
#define ADDA_o_ADC_RX_CNT               _ADDA_R_OFST(13)


			volatile AdcAnaCtl_t* pAdcAnaCtlReg = NULL;
			volatile AdcFifoCtl_t* pAdcFifoCtl  = (volatile AdcFifoCtl_t*)
(ADDA_o_ADC_FIFO_CTL + 0Xf1C23C00);
			volatile DacAnaCtl_t* pDacAnaCtl = (volatile DacAnaCtl_t*)(
ADDA_o_DAC_ANA_CTL + 0Xf1C23C00);



			pDacAnaCtl->paNotMuteBit=0;
			pDacAnaCtl->dacToPaNotMuteBit=0;




		}////////////end

#endif

					break;
				}

				case AUDIO_USR_MSG_STOP:
				{
					__s32       switch_usr_flag = 0;

					#if AUDIO_DUMP1
					if(g_fp_play_dat1)
					{
						eLIBs_fclose(g_fp_play_dat1);
						g_fp_play_dat1 = NULL;
					}
					#endif

					#if AUDIO_DUMP2
					if(g_fp_play_dat2)
					{
						eLIBs_fclose(g_fp_play_dat2);
						g_fp_play_dat2 = NULL;
					}
					#endif

					//check if need switch active user
					tmpUsr = &pPlayDev->usr[(usr_msg >> 16) & 0xffff];

					if(!(pPlayDev->masterUsrId < 0))
					{
						//master user is valid, active another user if current user is master
						if(pPlayDev->masterUsrId == tmpUsr->usrId)
						{
							ECHO_PLAYREC_SEM_PEND
							//disable active user
							pPlayDev->activeUsrId = -1;

							for(i=0; i<AUDIO_PLAY_USER_MAX; i++)
							{
								if(pPlayDev->usr[i].used
								&& ((pPlayDev->usr[i].status == AUDIO_DEV_STAT_RUN)
								  || (pPlayDev->usr[i].status == AUDIO_DEV_STAT_PAUS)))
								{
									__msg("find another user(%d) to active!\n", i);
									pPlayDev->activeUsrId = i;
									break;
								}
							}

							switch_usr_flag = 1;
							pPlayDev->switch_usr_flag = 1;//这句放在pPlayDev->activeUsrId被赋予合法值之后，在录音线程会用pPlayDev->activeUsrId

							ECHO_PLAYREC_SEM_POST
						}
					}
					else
					{
						ECHO_PLAYREC_SEM_PEND
						//master user is invalid, try to look for a user to active
						pPlayDev->activeUsrId = -1;

						for(i=0; i<AUDIO_PLAY_USER_MAX; i++)
						{
							if(pPlayDev->usr[i].used
							&& ((pPlayDev->usr[i].status == AUDIO_DEV_STAT_RUN)
							  || (pPlayDev->usr[i].status == AUDIO_DEV_STAT_PAUS)))
							{
								__msg("find another user(%d) to active!\n", i);
								pPlayDev->activeUsrId = i;
								switch_usr_flag = 1;
								break;
							}
						}

						switch_usr_flag = 1;
						pPlayDev->switch_usr_flag = 1;//这句放在pPlayDev->activeUsrId被赋予合法值之后，在录音线程会用pPlayDev->activeUsrId
						ECHO_PLAYREC_SEM_POST
					}

					if(switch_usr_flag)
					{
						eLIBs_memset(tmpDmaBuf0, 0, AUDIO_PLAY_DMA_BUF_SIZE);//write zero when stop dma

						//stop current play
						//AUDIO_PHY_SetVolume(AUDIO_BSP_DEV_TYPE_PLAY, 0);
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
							AUDIO_PHY_SetSampRate(AUDIO_BSP_DEV_TYPE_PLAY, tmpUsr->dst_fmt.fs);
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


					#if AUDIO_SUPPORT_ECHO//真正重新start以后，设置录音数据存储标记
						ECHO_PLAYREC_SEM_PEND
						pPlayDev->stop_store_record_data_flag = 0;
						ECHO_PLAYREC_SEM_POST
					#endif


					#if AUDIO_SUPPORT_AUX_WAV_FILE
						AUX_WAV_SEM_PEND

						if(pPlayDev)
						{
							CircleBufFlush(&pPlayDev->aux_wav_buf);
						}
						AUX_WAV_SEM_POST
					#endif

					#if 0
					{//开始时清空buffer
						OS_SEM_DATA tmpSemDat = {0};

						if(pPlayDev->activeUsrId >= 0)
						{
							//send message to audio play main task
							esKRNL_QPost(pPlayDev->msg, (void *)(AUDIO_USR_MSG_TEST|((pPlayDev->activeUsrId)<<16)));
							//release semaphore to wakeup audio play device
							esKRNL_SemQuery(pPlayDev->pSemProc, &tmpSemDat);
							if(tmpSemDat.OSCnt == 0)
							{
								esKRNL_SemPost(pPlayDev->pSemProc);
							}
						}
					}
					#endif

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
#if AUDIO_SUPPORT_ECHO//视频播放或暂停时，切换activeid

					BSP_ADDA_FlushFifo(AUDIO_BSP_DEV_TYPE_PLAY);

#if 1
					ECHO_PLAYREC_SEM_PEND
					pPlayDev->activeUsrId = -1;

					for(i=0; i<AUDIO_PLAY_USER_MAX; i++)
					{
						if(pPlayDev->usr[i].used
						&& ((pPlayDev->usr[i].status == AUDIO_DEV_STAT_RUN)
						  || (pPlayDev->usr[i].status == AUDIO_DEV_STAT_PAUS))
						 && ((usr_msg >> 16) & 0xffff) != i)
						{
							__msg("find another user(%d) to active!\n", i);
							pPlayDev->activeUsrId = i;
							break;
						}
					}

					pPlayDev->switch_usr_flag = 1;
					ECHO_PLAYREC_SEM_POST
#endif

					#if AUDIO_SUPPORT_ECHO//真正重新start以后，设置录音数据存储标记
						ECHO_PLAYREC_SEM_PEND
						pPlayDev->stop_store_record_data_flag = 0;
						ECHO_PLAYREC_SEM_POST
					#endif

					#if AUDIO_SUPPORT_AUX_WAV_FILE
						AUX_WAV_SEM_PEND

						if(pPlayDev)
						{
							CircleBufFlush(&pPlayDev->aux_wav_buf);
						}
						AUX_WAV_SEM_POST
					#endif

					if(!(pPlayDev->activeUsrId < 0))//用户切换时，重新设播放参数
					{
						tmpUsr = &pPlayDev->usr[pPlayDev->activeUsrId];

						AUDIO_PHY_SetChannel(AUDIO_BSP_DEV_TYPE_PLAY, tmpUsr->dst_fmt.chn);
						AUDIO_PHY_SetSampWidth(AUDIO_BSP_DEV_TYPE_PLAY, tmpUsr->dst_fmt.bps);
						//AUDIO_PHY_SetSampRate(AUDIO_BSP_DEV_TYPE_PLAY, tmpUsr->dst_fmt.fs);
						//AUDIO_PHY_Start(AUDIO_BSP_DEV_TYPE_PLAY, g_drvAudio->audio_ctrl_callback);
						AUDIO_PHY_SetSampRate(AUDIO_BSP_DEV_TYPE_PLAY, tmpUsr->dst_fmt.fs);

						audio_play_zero_buffers();
					}

#else
					//set the user status to be pause
					pPlayDev->usr[(usr_msg >> 16) & 0xffff].status = AUDIO_DEV_STAT_PAUS;
					//if the user is active user, pause hardware
					if(((usr_msg >> 16) & 0xffff) == pPlayDev->activeUsrId)
					{
						//pause audio play device
						AUDIO_PHY_Pause(AUDIO_BSP_DEV_TYPE_PLAY, AUDIO_DEV_STAT_PAUS);
					}
#endif

					BSP_ADDA_FlushFifo(AUDIO_BSP_DEV_TYPE_PLAY);
					break;
				}

				case AUDIO_USR_MSG_CONTI:
				{
#if AUDIO_SUPPORT_ECHO//视频播放或暂停时，切换activeid
					ECHO_PLAYREC_SEM_PEND
					pPlayDev->activeUsrId = ((usr_msg >> 16) & 0xffff);
					pPlayDev->switch_usr_flag = 1;

					//continue audio play device
					AUDIO_PHY_Pause(AUDIO_BSP_DEV_TYPE_PLAY, AUDIO_DEV_STAT_RUN);

					ECHO_PLAYREC_SEM_POST

					#if AUDIO_SUPPORT_ECHO//真正重新start以后，设置录音数据存储标记
						ECHO_PLAYREC_SEM_PEND
						pPlayDev->stop_store_record_data_flag = 0;
						ECHO_PLAYREC_SEM_POST
					#endif

					#if AUDIO_SUPPORT_AUX_WAV_FILE
						AUX_WAV_SEM_PEND

						if(pPlayDev)
						{
							CircleBufFlush(&pPlayDev->aux_wav_buf);
						}
						AUX_WAV_SEM_POST
					#endif

					if(!(pPlayDev->activeUsrId < 0))//用户切换时，重新设播放参数
					{
						tmpUsr = &pPlayDev->usr[pPlayDev->activeUsrId];

						AUDIO_PHY_SetChannel(AUDIO_BSP_DEV_TYPE_PLAY, tmpUsr->dst_fmt.chn);
						AUDIO_PHY_SetSampWidth(AUDIO_BSP_DEV_TYPE_PLAY, tmpUsr->dst_fmt.bps);
						//AUDIO_PHY_SetSampRate(AUDIO_BSP_DEV_TYPE_PLAY, tmpUsr->dst_fmt.fs);
						//AUDIO_PHY_Start(AUDIO_BSP_DEV_TYPE_PLAY, g_drvAudio->audio_ctrl_callback);
						AUDIO_PHY_SetSampRate(AUDIO_BSP_DEV_TYPE_PLAY, tmpUsr->dst_fmt.fs);
					}


#else
					//set the user status to be run
					pPlayDev->usr[(usr_msg >> 16) & 0xffff].status = AUDIO_DEV_STAT_RUN;
					//if the user is active user, continue the hardware
					if(pPlayDev->activeUsrId == ((usr_msg >> 16) & 0xffff))
					{
						//continue audio play device
						AUDIO_PHY_Pause(AUDIO_BSP_DEV_TYPE_PLAY, AUDIO_DEV_STAT_RUN);
					}

#endif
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
				case AUDIO_USR_MSG_PAUSE_PROC:
				{
					//__wrn("AUDIO_USR_MSG_PAUSE_PROC...\n");
					tmpUsr = &pPlayDev->usr[(usr_msg >> 16) & 0xffff];
					//__wrn("test...\n");
					if(tmpUsr)
					{
						__u8* pbuf;
						__u32 size;

						//__wrn("test...\n");

						size = AUDIO_PLAY_DMA_BUF_SIZE;
						pbuf = esMEMS_Palloc(size/1024, 0);

						if(NULL == pbuf)
						{
							size = 1024;
							pbuf = esMEMS_Palloc(size/1024, 0);
						}

						if(pbuf)
						{
							//__wrn("test...\n");
							eLIBs_memset(pbuf, 0, size);
							CircleBufFlush(&tmpUsr->buf);
							CircleBufWrite(&tmpUsr->buf, pbuf, size);
							esMEMS_Pfree(pbuf, size/1024);
							pbuf = NULL;
						}

						DISABLE_OS_TASK_SWITCH();
						pPlayDev->usr_flag |= (1<<tmpUsr->usrId);
						ENABLE_OS_TASK_SWITCH();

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
					tmpSampDataSize = CircleBufRead(tmpBuf, tmpDmaBuf0, tmpDmaHalfSize);
					#if AUDIO_PLAY_ZERO_WHEN_NO_DATA
					if(tmpSampDataSize < tmpDmaHalfSize)
					{
						__wrn("add to half isr.\n");
						eLIBs_memset(((__u8*)tmpDmaBuf0)+tmpSampDataSize, 0, tmpDmaHalfSize-tmpSampDataSize);
						tmpSampDataSize = tmpDmaHalfSize;
					}
					#endif
					dump1(tmpDmaBuf0, tmpSampDataSize);
					do_gain((short*)tmpDmaBuf0, tmpSampDataSize, tmpUsr->dst_fmt.chn, pPlayDev->audio_play_gain);
					dump2(tmpDmaBuf0, tmpSampDataSize);
					AUDIO_PLAY_WIDTH_REC(tmpDmaBuf0, tmpSampDataSize, tmpDmaHalfSize, "1111");
//                    do_gain((short*)tmpDmaBuf0, tmpSampDataSize, tmpUsr->dst_fmt.chn, 10);
					AUDIO_PLAY_WIDTH_AUX_WAV(tmpDmaBuf0, tmpSampDataSize, tmpDmaHalfSize, "2222");
					AUDIO_PLAY_EC_PROC(tmpDmaBuf0, tmpSampDataSize, tmpDmaHalfSize, "3333");
					dump_to_file(tmpDmaBuf0, tmpSampDataSize);

					tmpCnt0 = tmpSampDataSize/(tmpUsr->dst_fmt.chn * sizeof(__u16));//rest sample count to play
					total_tmpCnt += tmpCnt0;//update total sample count
				}
				if(tmpSampDataSize < tmpDmaHalfSize)
				{
					//DebugPrintf("no,tmpSampDataSize:%d\n", tmpSampDataSize);
					//record next data need be transfer
					ENTER_CRITICAL(cpu_sr);
					tmpDma->next_data = tmpDmaBuf0;
					tmpDma->next_data_size = tmpSampDataSize;
					if(tmpDma->uWorkMode == DMA_WORKMODE_LOOP)
					{
						//change dma work devIF to un-loop
						AUDIO_PHY_SetDma(AUDIO_BSP_DEV_TYPE_PLAY, tmpDma->hDma, 0, DMA_WORKMODE_UNLOOP);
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
					//__wrn("HALF.tmpSampDataSize=%d,tmpDmaHalfSize=%d.\n", tmpSampDataSize, tmpDmaHalfSize);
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
					tmpSampDataSize = CircleBufRead(tmpBuf, tmpDmaBuf1, tmpDmaHalfSize);
					#if AUDIO_PLAY_ZERO_WHEN_NO_DATA
					if(tmpSampDataSize < tmpDmaHalfSize)
					{
						__wrn("add to end isr.\n");
						eLIBs_memset(((__u8*)tmpDmaBuf1)+tmpSampDataSize, 0, tmpDmaHalfSize-tmpSampDataSize);
						tmpSampDataSize = tmpDmaHalfSize;
					}
					#endif

					dump1(tmpDmaBuf1, tmpSampDataSize);
					do_gain((short*)tmpDmaBuf1, tmpSampDataSize, tmpUsr->dst_fmt.chn, pPlayDev->audio_play_gain);
					dump2(tmpDmaBuf1, tmpSampDataSize);
					AUDIO_PLAY_WIDTH_REC(tmpDmaBuf1, tmpSampDataSize, tmpDmaHalfSize, "4444");
//                    do_gain((short*)tmpDmaBuf1, tmpSampDataSize, tmpUsr->dst_fmt.chn, 10);
					AUDIO_PLAY_WIDTH_AUX_WAV(tmpDmaBuf1, tmpSampDataSize, tmpDmaHalfSize, "5555");
					AUDIO_PLAY_EC_PROC(tmpDmaBuf1, tmpSampDataSize, tmpDmaHalfSize, "6666");
					dump_to_file(tmpDmaBuf1, tmpSampDataSize);

					tmpCnt1 = tmpSampDataSize/(tmpUsr->dst_fmt.chn * sizeof(__u16));
				}
				pPlayDev->cur_pcm_cnt = tmpCnt1 + total_tmpCnt;
				//process audio play channel devIF
				total_tmpCnt = 0;

				if(tmpSampDataSize < tmpDmaHalfSize)
				{
					//DebugPrintf("no,tmpSampDataSize:%d\n", tmpSampDataSize);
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
					//__wrn("END.tmpSampDataSize=%d,tmpDmaHalfSize=%d.\n", tmpSampDataSize, tmpDmaHalfSize);
					tmpDma->status = AUDIO_DEV_DMA_IDLE;//set IDLE before stop, if idle, will restart if data enough
					AUDIO_PHY_StopDma(AUDIO_BSP_DEV_TYPE_PLAY, tmpDma->hDma);
				}
			}
		}






	//////////////////////////////////////////
		//audio play main task is wakeup by user//
		//////////////////////////////////////////




		if(pPlayDev->usr_flag)
		{
			DebugPrintf("pPlayDev->usr_flag = 0x%X  activeUsrId = 0x%X  tmpDma->status = 0x%X\n",  pPlayDev->usr_flag, pPlayDev->activeUsrId, tmpDma->status);
			//ignore the un-active user
			for(i=0; i<AUDIO_PLAY_USER_MAX; i++)
			{
				if((pPlayDev->usr_flag & (1<<i)) && (i != pPlayDev->activeUsrId))
				{
#if 0
					//flush user buffer
					CircleBufFlush(&pPlayDev->usr[i].buf);
#endif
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
				DebugPrintf("masterUsrId = 0x%X  \n",   pPlayDev->masterUsrId );

				if(pPlayDev->masterUsrId == pPlayDev->activeUsrId)
				{
					__u32 bufdatasize;




					bufdatasize = CircleBufQuerySize(tmpBuf, AUDIO_DEV_QUERY_BUF_SIZE_DATA);
					// if data is enough to fill total tmpDmabuf, loop dma will be started

					DebugPrintf("bufdatasize = %d  tmpDmaHalfSize  = %d \n",   bufdatasize , tmpDmaHalfSize);
					if(bufdatasize >= tmpDmaHalfSize*2)
					{

						tmpUsr->playDataEnd = 0;
						{






							//read audio data to dam whole buffer
							tmpSampDataSize = CircleBufRead(tmpBuf, tmpDmaBuf0, tmpDmaHalfSize*2);
							#if AUDIO_PLAY_ZERO_WHEN_NO_DATA
							if(tmpSampDataSize < tmpDmaHalfSize*2)
							{
								//DebugPrintf("add to half isr.\n");
								eLIBs_memset(((__u8*)tmpDmaBuf0)+tmpSampDataSize, 0, tmpDmaHalfSize*2-tmpSampDataSize);
								tmpSampDataSize = tmpDmaHalfSize*2;
							}
							#endif

							dump1(tmpDmaBuf0, tmpSampDataSize);
							do_gain((short*)tmpDmaBuf0, tmpSampDataSize, tmpUsr->dst_fmt.chn, pPlayDev->audio_play_gain);
							dump2(tmpDmaBuf0, tmpSampDataSize);
							AUDIO_PLAY_WIDTH_REC(tmpDmaBuf0, tmpSampDataSize, tmpDmaHalfSize*2, "7777");
//                            do_gain((short*)tmpDmaBuf0, tmpSampDataSize, tmpUsr->dst_fmt.chn, 10);
							AUDIO_PLAY_WIDTH_AUX_WAV(tmpDmaBuf0, tmpSampDataSize, tmpDmaHalfSize*2, "8888");
							AUDIO_PLAY_EC_PROC(tmpDmaBuf0, tmpSampDataSize, tmpDmaHalfSize*2, "9999");
							dump_to_file(tmpDmaBuf0, tmpSampDataSize);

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
						tmpDma->status = AUDIO_DEV_DMA_RUN;
						EXIT_CRITICAL(cpu_sr);



			}
					else if((bufdatasize) && (tmpUsr->playDataEnd))
			{



						tmpUsr->playDataEnd = 0;
						{
							//read audio data to dam whole buffer
							tmpSampDataSize = CircleBufRead(tmpBuf, tmpDmaBuf0, bufdatasize);
							#if AUDIO_PLAY_ZERO_WHEN_NO_DATA
							if(tmpSampDataSize < tmpDmaHalfSize)
							{
								//DebugPrintf("add to half isr.\n");
								eLIBs_memset(((__u8*)tmpDmaBuf0)+tmpSampDataSize, 0, tmpDmaHalfSize-tmpSampDataSize);
								tmpSampDataSize = tmpDmaHalfSize;
							}
							#endif

							dump1(tmpDmaBuf0, tmpSampDataSize);
							do_gain((short*)tmpDmaBuf0, tmpSampDataSize, tmpUsr->dst_fmt.chn, pPlayDev->audio_play_gain);
							dump2(tmpDmaBuf0, tmpSampDataSize);
							AUDIO_PLAY_WIDTH_REC(tmpDmaBuf0, tmpSampDataSize, bufdatasize, "01111");
//                            do_gain((short*)tmpDmaBuf0, tmpSampDataSize, tmpUsr->dst_fmt.chn, 10);
							AUDIO_PLAY_WIDTH_AUX_WAV(tmpDmaBuf0, tmpSampDataSize, bufdatasize, "02222");
							AUDIO_PLAY_EC_PROC(tmpDmaBuf0, tmpSampDataSize, bufdatasize, "03333");
							dump_to_file(tmpDmaBuf0, tmpSampDataSize);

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
						__wrn("dma start data not enough\n");
						ENTER_CRITICAL(cpu_sr);
						AUDIO_PHY_StartDma(AUDIO_BSP_DEV_TYPE_PLAY, tmpDma->hDma, tmpDmaBuf0, tmpSampDataSize);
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
						tmpSampDataSize = CircleBufRead(tmpBuf, tmpDmaBuf0, tmpDmaHalfSize*2);
						#if AUDIO_PLAY_ZERO_WHEN_NO_DATA
						if(tmpSampDataSize < tmpDmaHalfSize*2)
						{
							//DebugPrintf("add to half isr.\n");
							eLIBs_memset(((__u8*)tmpDmaBuf0)+tmpSampDataSize, 0, tmpDmaHalfSize*2-tmpSampDataSize);
							tmpSampDataSize = tmpDmaHalfSize*2;
						}
						#endif
						DebugPrintf("====  tmpSampDataSize  = %d \n",    tmpSampDataSize);
						dump1(tmpDmaBuf0, tmpSampDataSize);
						do_gain((short*)tmpDmaBuf0, tmpSampDataSize, tmpUsr->dst_fmt.chn, pPlayDev->audio_play_gain);
						dump2(tmpDmaBuf0, tmpSampDataSize);
						AUDIO_PLAY_WIDTH_REC(tmpDmaBuf0, tmpSampDataSize, tmpDmaHalfSize*2, "04444");
						//do_gain((short*)tmpDmaBuf0, tmpSampDataSize, tmpUsr->dst_fmt.chn, 10);
						AUDIO_PLAY_WIDTH_AUX_WAV(tmpDmaBuf0, tmpSampDataSize, tmpDmaHalfSize*2, "05555");
						AUDIO_PLAY_EC_PROC(tmpDmaBuf0, tmpSampDataSize, tmpDmaHalfSize*2, "06666");
						dump_to_file(tmpDmaBuf0, tmpSampDataSize);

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
						if(tmpSampDataSize == tmpDmaHalfSize*2)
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

		if(0)
		{
			static __u32 printf_count = 0;
			printf_count ++;
			if(!(printf_count % 5))
			{
				eLIBs_printf("task run\n");
			}
		}

		esKRNL_SemPost(pPlayDev->pSemDram);
		continue;
	}

	_audio_play_task_exit:

	__inf("-------------------- audio play main task end!\n");

	esKRNL_TDel(EXEC_prioself);
}


