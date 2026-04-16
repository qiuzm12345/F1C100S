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

#include "lowpass.h"

#define PROCESS_ONE_CHANNEL 1//啸叫算法只处理单声道

#if AUDIO_CAL_ENERGY
__s32 g_energy = 0;
#endif


#if PROCESS_ONE_CHANNEL
#if ECHO_USE_LMS
#error LMS mode cannot use one channel
#endif
#endif

#define Debug_AEC_NewInit(x) /*eLIBs_printf("L%d(%s):Debug_AEC_NewInit,%d\n", __LINE__, __FILE__, x),*/AEC_NewInit(x)

extern __audio_play_dev_t      *pPlayDev;
#if TEST_SAVE_MIC_DATA
extern ES_FILE* g_fp_rec1;
extern ES_FILE* g_fp_rec2;
extern ES_FILE* g_fp_rec_src;

#endif

#if REC_SAMPLE_CNT
__u32 g_sample_cnt = 0;
#endif

static __s32 __audio_rec_low_pass_init(__s32 fs);
static __s32 __audio_rec_low_pass(__u8* pbuf, __s32 size);


static __s32 __audio_rec_prob_reset_fs(void);
static __s32 __audio_rec_proc_dma_isr(__u8* pbuf, __u32 size);

static __s32 __record_echo_dma_data(__u8* pbuf, __s32* sample_num, __s32 channel);

static __s32 __record_cut_data(short* pbuf, __u32 size);

static __s32 __record_gain_data(short* pbuf, __u32 size);

static __s32 __audio_rec_1to2_chn(__u8* pbuf, __u32 size
		, __u8* pout, __u32 out_buf_size, __s32 dst_chn, __s32* sample_num);

static __s32 __audio_rec_2to1_chn(__u8* pbuf, __u32 size
		, __u8* pout, __u32 out_buf_size, __s32 src_chn, __s32* sample_num);

static __s32 __audio_echo_cancel_run(__u8* pbuf,
	__s32 sample_num, __s32 channel);

static __s32 __record_dma_data_proc_gain(__u8* pbuf, __u32 size, __s32 channel);

static __s32 __record_cut_data(short* pbuf, __u32 size)
{
	__u32 i;
	short data;

	size /= 2;

	for(i = 0 ; i < size ; i++)
	{
		data = *pbuf;
		if(data < 128 && data > -128)
		{
			data >>= 4;
			*pbuf = data;
		}

		pbuf++;
	}

	return EPDK_OK;
}

static __s32 __record_gain_data(short* pbuf, __u32 size)
{
	__u32 i;
	short data;

	size /= 2;

	for(i = 0 ; i < size ; i++)
	{
		data = *pbuf;

		data >>= 3;

		*pbuf++ = data;
	}

	return EPDK_OK;
}

//0<= pre_gain <= 3
__s32 com_audio_echo_set_mic_pre_gain(__s32 pre_gain)
{
	pre_gain &= 0x03;

	*(volatile unsigned long*)(0xf1c23c28) &= ~(0x03<<25);
	*(volatile unsigned long*)(0xf1c23c28) |= (pre_gain<<25);

	return EPDK_OK;
}

//0<= gain <= 3
__s32 com_audio_echo_set_mic_gain(__s32 gain)
{
	gain &= 0x07;

	*(volatile unsigned long*)(0xf1c23c28) &= ~(0x07<<20);
	*(volatile unsigned long*)(0xf1c23c28) |= (gain<<20);
	return EPDK_OK;
}

static __s32 __record_dma_data_proc_gain(__u8* pbuf, __u32 size, __s32 channel)
{
	__u32 energy;
	static __s32 cnt = 0;

	energy = CalAudioEnergy(pbuf, size);

	if(energy > 0x2fff)
	{
		if(0 == (cnt %1000))
		{
		   // com_audio_echo_set_mic_pre_gain(0);
		   // com_audio_echo_set_mic_gain(7);
		}
		return EPDK_FAIL;
	}

	if(0 == (cnt %1000))
	{
	   // com_audio_echo_set_mic_pre_gain(1);
	   // com_audio_echo_set_mic_gain(0);
	}

	cnt++;

	return EPDK_OK;
}

static __s32 __record_echo_dma_data(__u8* pbuf, __s32* sample_num, __s32 channel)
{
	__s32 bok;

	bok = EPDK_OK;

#if AUDIO_SUPPORT_ECHO

#if USE_HIPASS
		do
		{
			iir((short*)pbuf, (int)size, audio_rec_dev->fmt.fs, audio_rec_dev->fmt.chn);

		}while(0);
#endif

		do{//gain
			__s32 ret;
			__audio_gain_para_t gain={0};
			#if TEST_SAVE_MIC_DATA
			__s32 write_len;
			__s32 len;
			short* write_buf;
			#endif

			if(NULL == audio_rec_dev)
		   {
			   __wrn("invalid para...\n");
			   bok = EPDK_FAIL;
			   break;
		   }

			gain.InputChan = channel;//audio_rec_dev->fmt.chn;
			gain.InputLen = *sample_num*sizeof(__s16)*channel;//size/gain.InputChan/sizeof(__u16);
			gain.InputPtr = (short*)pbuf;
			gain.OutputChan = gain.InputChan;
			gain.OutputPtr = (short*)pbuf;
			gain.preamp = audio_rec_dev->rec_gain;

			#if TEST_SAVE_MIC_DATA
			//gain.preamp = 18;
			write_len = gain.InputLen*gain.InputChan*sizeof(__s16);
			write_buf = gain.InputPtr;
			len = 0;
			#endif

#if 0
			{
				DebugPrintf("gain.InputChan:%d, gain.InputLen:%d, gain.InputPtr:0x%x, gain.OutputChan:%d, gain.OutputPtr:0x%x,gain.preamp:%d\n",
					gain.InputChan, gain.InputLen, gain.InputPtr, gain.OutputChan, gain.OutputPtr, gain.preamp);
			}
#endif
			__wrn("gain.preamp:%d\n", gain.preamp);
			ret = do_AudioGain(&gain);
			if(0 == ret)
			{
				__wrn("do audio gain fail...\n");
				bok = EPDK_FAIL;
				break;
			}




		}while(0);

		do{//echo
			__s32 ret;

			if(NULL == audio_rec_dev)
			{
			   __wrn("invalid para...\n");
			   bok = EPDK_FAIL;
			   break;
			}

			//eLIBs_memset(&audio_rec_dev->nEchoEffect, 0, sizeof(audio_echo_effect));

			audio_rec_dev->nEchoEffect.samplerate = audio_rec_dev->fmt.fs;
			audio_rec_dev->nEchoEffect.ch = channel;//audio_rec_dev->fmt.chn;
			audio_rec_dev->nEchoEffect.decay[0] = 0xff;
			audio_rec_dev->nEchoEffect.delay[0] = audio_rec_dev->echo_delay_time;
			audio_rec_dev->nEchoEffect.delay[1] = 0xff;
			eLIBs_memset(audio_rec_dev->nEchoEffect.decay, 0, sizeof(audio_rec_dev->nEchoEffect.decay));
			if(0xff == audio_rec_dev->echo_pitch_mode)
			{
				if(0 == audio_rec_dev->echo_pitch_level)
				{
					audio_rec_dev->nEchoEffect.echo_effect_flag = (0x02);
					audio_rec_dev->nEchoEffect.decay[0] = 0;
				}
				else
				{
					audio_rec_dev->nEchoEffect.echo_effect_flag = (0x02|0x04);
					audio_rec_dev->nEchoEffect.decay[0] = 0xff;
					audio_rec_dev->nEchoEffect.decay[1] = 0;
					audio_rec_dev->nEchoEffect.decay[2] = audio_rec_dev->echo_pitch_level;
					audio_rec_dev->nEchoEffect.decay[3] = 0;
					//__wrn("echo_pitch_level=%d\n", audio_rec_dev->echo_pitch_level);
				}
			}
			else if(1 == audio_rec_dev->echo_pitch_mode)
			{
				audio_rec_dev->nEchoEffect.echo_effect_flag = (0x02|0x04);
				audio_rec_dev->nEchoEffect.decay[0] = 1;
			}
			else if(2 == audio_rec_dev->echo_pitch_mode)
			{
				audio_rec_dev->nEchoEffect.echo_effect_flag = (0x02|0x04);
				audio_rec_dev->nEchoEffect.decay[0] = 2;
			}
			else if(3 == audio_rec_dev->echo_pitch_mode)
			{
				audio_rec_dev->nEchoEffect.echo_effect_flag = (0x02|0x04);
				audio_rec_dev->nEchoEffect.decay[0] = 3;
			}
			else
			{
				audio_rec_dev->nEchoEffect.echo_effect_flag = (0x02);
				audio_rec_dev->nEchoEffect.decay[0] = 0;
			}

			//audio_rec_dev->nEchoEffect.echo_effect_flag = (0x02|0x04);
			audio_rec_dev->nEchoEffect.num_delays = audio_rec_dev->echo_delay_num;
			//DebugPrintf("num_delays:%d\n", audio_rec_dev->nEchoEffect.num_delays);
			audio_rec_dev->nEchoEffect.echo_ptr = NULL;
			audio_rec_dev->nEchoEffect.echo_SamplesNum = 0;
			audio_rec_dev->nEchoEffect.ref_ptr = (short*)pbuf;
			audio_rec_dev->nEchoEffect.ref_SamplesNum = *sample_num;//size/audio_rec_dev->fmt.chn/sizeof(__u16);
			audio_rec_dev->nEchoEffect.out_ptr = (short*)pbuf;
			//audio_rec_dev->nEchoEffect.out_SamplesNum = *sample_num;//size/audio_rec_dev->fmt.chn/sizeof(__u16);

			//ret = 1;
			//__wrn("before AudioECHO...\n");
			ret = AudioECHO(&audio_rec_dev->nEchoEffect);
			//__wrn("after AudioECHO...\n");

			if(0 == ret)
			{
				__wrn("do audio echo fail...\n");
				bok = EPDK_FAIL;
				break;
			}

			*sample_num = audio_rec_dev->nEchoEffect.out_SamplesNum;//echo pitch可能会修改buffer长度

		}while(0);

#endif


	return bok;
}

static __s32 __audio_rec_1to2_chn(__u8* pbuf, __u32 size
		, __u8* pout, __u32 out_buf_size, __s32 dst_chn, __s32* sample_num)
{
	short* pdst;
	short* psrc;
	short* porg;

#if 1//加强判断
	if(size&0x01)
	{
		__err("invalid para...\n");
		return EPDK_FAIL;
	}
#endif

	if(out_buf_size < (size<<1))
	{
		DebugPrintf("resample buffer too small...\n");
		return EPDK_FAIL;
	}

	*sample_num = size/sizeof(__u16);

	if(1 == dst_chn)
	{
		if(pout != pbuf)
		{
			eLIBs_memset(pout, 0, out_buf_size);
			eLIBs_memcpy(pout, pbuf, size);
		}
		return EPDK_OK;
	}

	pdst = (short*)(((__u8*)pout)+size*2-2);
	psrc = (short*)(((__u8*)pbuf)+size-2);
	porg = (short*)(((__u8*)pbuf));


	while(psrc >= porg)
	{
		*pdst-- = *psrc;
		*pdst-- = *psrc--;
	}
#if 0
	if(out_buf_size > size*2)
	{
		eLIBs_memset(((__u8*)pout)+size*2, 0, out_buf_size-size*2);
	}
#endif
	return EPDK_OK;
}

static __s32 __audio_rec_2to1_chn(__u8* pbuf, __u32 size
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

static __s32 __audio_do_cancelation(short* input, short* echo, short* output,
	__s32 sample_num, __s32 channel)
{
#if ECHO_USE_LMS
	LMS(input, echo, output, sample_num, channel, 0);
	return EPDK_OK;

#elif ECHO_USE_AEC
	AEC_NewdoAEC(input, echo, output, sample_num, channel);
	return EPDK_OK;

#elif 0
	__s32 bok;

	bok = EPDK_OK;

	do{//echo cancel
		__s32 ret;

		if(NULL == audio_rec_dev)
		{
		   __wrn("invalid para...\n");
		   bok = EPDK_FAIL;
		   break;
		}

		//请注意不要改变nEchoEffect的其它参数
		audio_rec_dev->nEchoEffect.samplerate = audio_rec_dev->fmt.fs;
		audio_rec_dev->nEchoEffect.ch = channel;
		audio_rec_dev->nEchoEffect.echo_effect_flag = (0x01);
		audio_rec_dev->nEchoEffect.echo_ptr = echo;
		audio_rec_dev->nEchoEffect.echo_SamplesNum = sample_num;
		audio_rec_dev->nEchoEffect.ref_ptr = input;
		audio_rec_dev->nEchoEffect.ref_SamplesNum = sample_num;
		audio_rec_dev->nEchoEffect.out_ptr = output;
		audio_rec_dev->nEchoEffect.out_SamplesNum = sample_num;

		//ret = 1;
		ret = AudioECHO(&audio_rec_dev->nEchoEffect);

		if(0 == ret)
		{
			__wrn("do audio echo fail...\n");
			bok = EPDK_FAIL;
			break;
		}
	}while(0);

	return bok;
#elif 0

#if ECHO_USE_SPEEX
		if(g_drvAudio->echo_state)
		{
			speex_echo_cancellation(g_drvAudio->echo_state,
				input, echo, output);
			return EPDK_OK;
		}
		else
		{
			__wrn("invalid para...\n");
			return EPDK_FAIL;
		}
#endif
	return EPDK_OK;
	#endif
}

static __s32 __audio_echo_cancel_run(__u8* pbuf,
	__s32 sample_num, __s32 channel)
{
	__s32 size;
	__s32 ret;

	size = (sample_num)*sizeof(__u16)*channel;
	if(g_drvAudio->audio_ec_echo_buf_size < size)
	{
		__wrn("echo buf size is too small...\n");
		return EPDK_FAIL;
	}

	ret = CircleBufQuerySize(&g_drvAudio->audio_ec_playback_buf, AUDIO_DEV_QUERY_BUF_SIZE_DATA);
	if(ret < size)
	{
		__wrn("playing data buf not enough...\n");
		return EPDK_FAIL;
	}

#if ECHO_USE_LMS
	eLIBs_memcpy(g_drvAudio->audio_ec_echo_buf, g_drvAudio->audio_ec_echo_buf_lms2,
		g_drvAudio->audio_ec_echo_buf_lms2_size);

	ret = CircleBufRead(&g_drvAudio->audio_ec_playback_buf,
			g_drvAudio->audio_ec_echo_buf+g_drvAudio->audio_ec_echo_buf_lms2_size, size);
#else
	ret = CircleBufRead(&g_drvAudio->audio_ec_playback_buf,
			g_drvAudio->audio_ec_echo_buf, size);
#endif

	if(ret < size)
	{
		__wrn("may not run here...\n");
		return EPDK_FAIL;
	}

	if(g_drvAudio->audio_ec_output_buf_size < size)
	{
		__wrn("ec output buf too small...\n");
		return EPDK_FAIL;
	}

#if DO_ECHO_NO_DELAY

	ret = __audio_do_cancelation((short*)pbuf, (short*)g_drvAudio->audio_ec_echo_buf2,
				(short*)g_drvAudio->audio_ec_output_buf,
				sample_num, channel);

	//eLIBs_printf("test4...\n");

	eLIBs_memcpy(g_drvAudio->audio_ec_echo_buf2, g_drvAudio->audio_ec_output_buf, size);

	//eLIBs_printf("test5...\n");

#else
	ret = __audio_do_cancelation((short*)pbuf, (short*)g_drvAudio->audio_ec_echo_buf,
			(short*)g_drvAudio->audio_ec_output_buf,
			sample_num, channel);
#endif

#if ECHO_USE_LMS
	eLIBs_memcpy(g_drvAudio->audio_ec_echo_buf_lms2,
		g_drvAudio->audio_ec_echo_buf+size-g_drvAudio->audio_ec_echo_buf_lms2_size,
		g_drvAudio->audio_ec_echo_buf_lms2_size);
#endif

	if(EPDK_FAIL== ret)
	{
		__wrn("__audio_do_cancelation fail...\n");
		return EPDK_FAIL;
	}

	//EC成功，保存数据
	eLIBs_memcpy(pbuf, g_drvAudio->audio_ec_output_buf, size);

	return EPDK_OK;
}

#define WRN __wrn
#define ERR __err
#define MEM_SET eLIBs_memset
#define MEM_CPY eLIBs_memcpy

extern int AudioResampleEx(__pcm_info_t *Input,__pcm_info_t *Output);
#if AUDIO_REC_FIXED_FS

void CircleBufResampleWrite(__audio_dev_buf_manager_t *buf_par,
	__u8 *buf, __u32 size,
	__audio_dev_para_t* src_fmt,
	__audio_dev_para_t* dst_fmt,
	__s32 writeZero)
{
	__u32 dst_size;
	__pcm_info_t input={0};
	__pcm_info_t output={0};
	__s32 dst_channel;
	__s32 dst_sample;
	void *pOutput;
	int output_sample_num;
	__s32 ret;

	input.Chan = src_fmt->chn;
	input.PcmLen = size/src_fmt->chn/(src_fmt->bps/8);
	input.SampleRate = src_fmt->fs;
	input.preamp = 0;
	input.PCMPtr = (short*)(buf);

	output.Chan = dst_fmt->chn;
	output.SampleRate = dst_fmt->fs;

	output.PcmLen = audio_rec_dev->rec_fixed_resample_buf_size/output.Chan
							/(dst_fmt->bps/8);

	output.preamp = 0;
	pOutput = output.PCMPtr = (short*)(audio_rec_dev->prec_fixed_resample_buf);

#if 1
	if(input.Chan == output.Chan
		&&input.SampleRate == output.SampleRate)
	{
		if(writeZero)
		{
			CircleBufWriteZero(buf_par,
					(__u8*)(buf), size);
		}
		else
		{
			CircleBufWrite(buf_par,
					(__u8*)(buf), size);

///            DebugPrintf("test...\n");

		}

		return ;
	}
#endif

   MEM_SET(output.PCMPtr, 0, output.PcmLen*output.Chan*sizeof(__u16));


   //DebugPrintf("%d %d %d %d %d %d\n", input.SampleRate, input.PcmLen,input.Chan,
   //                     output.SampleRate, output.PcmLen,output.Chan);
   output_sample_num = AudioResampleEx(&input, &output);

  // WRN("output.Chan=%d, output.PcmLen=%d, output.SampleRate=%d\n",
	//output.Chan, output.PcmLen, output.SampleRate);

   if(output_sample_num > output.PcmLen)
   {
	   WRN("output sample num incorrect, output_sample_num=%d\n", output_sample_num);

	  // return ;
	   //..goto end;
   }

  // DebugPrintf("output_sample_num:%d, output.PcmLen:%d\n", output_sample_num, output.PcmLen);

	if(output_sample_num > 0 && output_sample_num <= output.PcmLen)
	{
		if(writeZero)
		{
			CircleBufWriteZero(buf_par,
					(__u8*)(pOutput), output_sample_num*output.Chan*sizeof(__u16));
		}
		else
		{

			CircleBufWrite(buf_par,
				(__u8*)(pOutput), output_sample_num*output.Chan*sizeof(__u16));
			//DebugPrintf("output_sample_num:%d, output.Chan:%d\n", output_sample_num, output.Chan);

		}

	}

}

#endif

#define PIOC_MEM_BASE   (0xf1c20800)

#define PIO_REG_CFG(n, i)               ((volatile unsigned int *)( PIOC_MEM_BASE + ((n)-1)*0x24 + ((i)<<2) + 0x00))
#define PIO_REG_DLEVEL(n, i)            ((volatile unsigned int *)( PIOC_MEM_BASE + ((n)-1)*0x24 + ((i)<<2) + 0x14))
#define PIO_REG_PULL(n, i)              ((volatile unsigned int *)( PIOC_MEM_BASE + ((n)-1)*0x24 + ((i)<<2) + 0x1C))
#define PIO_REG_DATA(n) 	            ((volatile unsigned int *)( PIOC_MEM_BASE + ((n)-1)*0x24 + 0x10))

static __s32 get_gpio_status(__u32 port, __u32 port_num)
{
	volatile  __u32    *tmp_addr;
	__u32               tmp_data;
	__s32               ret;
	__u32               tmp1;
	__u32               tmp2;
	//设置为输入
	tmp1 = (port_num - ((port_num >> 3) << 3)) << 2;
	tmp_addr = PIO_REG_CFG(port, (port_num >> 3));
	tmp_data = *tmp_addr;
	tmp_data &= ~(0x07 << tmp1);
	tmp_data |= (0x00 << tmp1);
	*tmp_addr = tmp_data;
	//设置为上拉
	tmp2 = (port_num - ((port_num >> 4) << 4)) << 1;
	tmp_addr = PIO_REG_PULL(port, (port_num >> 4));
	tmp_data = *tmp_addr;
	tmp_data &= ~(0x03 << tmp2);
	tmp_data |= (0x01 << tmp2);
	*tmp_addr = tmp_data;
	tmp_addr = PIO_REG_DATA(port);
	tmp_data = *tmp_addr;
	__wrn("tmp_data=0x%x\n", tmp_data);
	ret = (tmp_data & (1 << port_num)) >> port_num;
	return ret;
}


static __s32 __audio_rec_proc_dma_isr(__u8* pbuf, __u32 size)
{
	__s32 bok;

	bok = EPDK_OK;

	__wrn("__audio_rec_proc_dma_isr...\n");


	//eLIBs_printf("=====%s %s %d %d	pend playrec sem=====\n", __FILE__, __FUNCTION__, __LINE__, esKRNL_TimeGet());
	ECHO_PLAYREC_SEM_PEND
	//eLIBs_printf("=====%s %s %d %d	get playrec sem=====\n", __FILE__, __FUNCTION__, __LINE__, esKRNL_TimeGet());

	if(NULL == audio_rec_dev)
	{
		bok = EPDK_FAIL;
		__wrn("may not run here, audio_rec_dev ==0.\n");
		ECHO_PLAYREC_SEM_POST;
		return bok;
	}

	#if 0
	   if(g_fp_rec1)
	   {
			__size len;
		   len = eLIBs_fwrite(pbuf, 1, size, g_fp_rec1);
		   if(len != size)
		   {
			   eLIBs_printf("write file 1 fail...\n");
		   }
	   }
   #endif

	#if AUDIO_CAL_ENERGY
		g_energy = CalAudioEnergy(pbuf, size);
		//eLIBs_printf("g_energy:%d\n", g_energy);
	#endif

		if(audio_rec_dev->echo_UserEQ_enable)
		{
			__s32 i;
			__s32 ret;
			PostProcessSt   PostProcPar={0};

			if(1 != audio_rec_dev->fmt.chn)
			{
				eLIBs_printf("WARNING: audio_rec_dev->fmt.chn != 1, maybe para error");
			}
			PostProcPar.channal = audio_rec_dev->fmt.chn;
			PostProcPar.samplerate = audio_rec_dev->fmt.fs;
			PostProcPar.UserEQ[0] = 0xff;
			for(i = 0 ; i < sizeof(audio_rec_dev->echo_UserEQ)/sizeof(audio_rec_dev->echo_UserEQ[0]) ; i++)
			{
				PostProcPar.UserEQ[i + 1] = audio_rec_dev->echo_UserEQ[i];
			}
			eLIBs_memcpy(audio_rec_dev->pbuf_EQ, pbuf, size);
			eLIBs_memset(pbuf, 0, size);

			PostProcPar.InputPcmBuf = (short*)audio_rec_dev->pbuf_EQ;
			PostProcPar.InputPcmLen = size/audio_rec_dev->fmt.chn/sizeof(short);
			PostProcPar.OutputPcmBuf = (short*)pbuf;
			PostProcPar.OutputPcmBufTotLen = audio_rec_dev->eq_buf_size;
			PostProcPar.OutputPcmLen = 0;
			ret = do_auPostProc(&PostProcPar);
			if(!ret)
			{
				__wrn("process EQ fail.\n");
				eLIBs_memcpy(pbuf, audio_rec_dev->pbuf_EQ, size);//EQ失败，数据拷贝回来
			}
			if(PostProcPar.OutputPcmLen != 512 || PostProcPar.InputPcmLen != 0)
			{
				__wrn("EQ out len incorrect.: inlen:%d, outlen:%d\n", PostProcPar.InputPcmLen, PostProcPar.OutputPcmLen);
			}
		}


		#if TEST_SAVE_MIC_DATA
			if(g_fp_rec_src)
			{
				static int flag1 = 0;
				__size len;
				//if(1022 > flag1)
				{
					len = eLIBs_fwrite(pbuf, 1, size, g_fp_rec_src);
					//eLIBs_printf("SAMPLE LEN:%d\n", len);
					//flag1 ++;
				}

				if(len != size)
				{
					eLIBs_printf("write rec_src file fail...\n");
				}
			}
		#endif

	if(audio_rec_dev->audio_rec_enable_low_pass)
	{
		__audio_rec_low_pass(pbuf, size);
	}

	if(g_drvAudio->audio_dv_mode)//如果是DV模式，提前设置采样率，防止后面返回了，没跑到设置的地方。
	{
		__s32 ret;

		#if AUDIO_REC_FIXED_FS///固定采样率
			ret = __audio_rec_set_fixed_fs();//检查并重设采样率
		#else///根据audio play采样率
			ret = __audio_rec_prob_reset_fs();//检查并重设采样率
		#endif

		if(EPDK_FAIL == ret)
		{
			bok = EPDK_FAIL;
			DebugPrintf("set fs fail...\n");
			ECHO_PLAYREC_SEM_POST;
			return bok;
		}
	}

	//如果不允许录音带混响效果，则在此时保存给录音的数据
	if(0 == g_drvAudio->record_enable_echo)
	{
		if(1 != audio_rec_dev->auto_clean_buf)
		{
			#if AUDIO_REC_FIXED_FS
				__audio_dev_para_t src_fmt;
				__audio_dev_para_t dst_fmt;
				src_fmt.bps = audio_rec_dev->fmt.bps;
				src_fmt.fs = audio_rec_dev->fmt.fs;
				src_fmt.chn = audio_rec_dev->fmt.chn;

				dst_fmt.bps = audio_rec_dev->fixed_bps;
				dst_fmt.fs = audio_rec_dev->fixed_fs;
				dst_fmt.chn = audio_rec_dev->fixed_chn;

				//DebugPrintf("%d %d %d, %d %d %d \n",
				//	src_fmt.bps, src_fmt.fs,src_fmt.chn, dst_fmt.bps,dst_fmt.fs,dst_fmt.chn);

				CircleBufResampleWrite(&audio_rec_dev->buf,
					pbuf,
					size,
					&src_fmt,
					&dst_fmt,
					0);
			#else
				{

					//..eLIBs_printf("====%d =%d =%d =%d =%d =%d \n",
					//..src_fmt.bps, src_fmt.fs,src_fmt.chn, dst_fmt.bps,dst_fmt.fs,dst_fmt.chn);

					//..eLIBs_printf("11pbuf==0x%x , size=%d\n",pbuf,size);
					CircleBufWrite(&audio_rec_dev->buf,
						pbuf,
						size);
					//..ECHO_PLAYREC_SEM_POST

					//..return bok;
				}
			#endif
		}
	}

	if(g_drvAudio->audio_dv_mode)
	{
		ECHO_PLAYREC_SEM_POST
		__wrn("dv mode.\n");
		return bok;
	}

	//DebugPrintf("not dv mode...\n");
	//esKRNL_TimeDly(0);

	do
	{
		__s32 ret;

		if(NULL == pPlayDev)
		{
				//DebugPrintf("test...\n");
			#if ECHO_USE_LMS
				g_drvAudio->audio_ec_echo_buf_lms2_flag = 0;
				g_drvAudio->audio_ec_begin_flag = 0;
			#endif

			#if ECHO_USE_AEC
				AEC_NewEnd();
				Debug_AEC_NewInit(audio_rec_dev->fmt.fs);
			#endif


			#if ECHO_USE_SPEEX
				if(g_drvAudio->echo_state)//可能出现界面转换，先删除EC对象
				{
					speex_echo_state_destroy(g_drvAudio->echo_state);
					g_drvAudio->echo_state = NULL;
				}
			#endif

			//因为数据不连续了，重新开始混响
			AudioECHOStop(&audio_rec_dev->nEchoEffect);
			eLIBs_memset(&audio_rec_dev->nEchoEffect, 0, sizeof(audio_echo_effect));
			AudioECHOStart(&audio_rec_dev->nEchoEffect);
			__wrn("invalid para...\n");
			bok = EPDK_FAIL;
			break;
		}

		if(0 == audio_rec_dev->support_echo)//不支持混响
		{
				//DebugPrintf("test...\n");
			#if ECHO_USE_LMS
				g_drvAudio->audio_ec_echo_buf_lms2_flag = 0;
				g_drvAudio->audio_ec_begin_flag = 0;

				LMS_Init();
			#endif

			#if ECHO_USE_AEC
				AEC_NewEnd();
				Debug_AEC_NewInit(audio_rec_dev->fmt.fs);
			#endif

			#if ECHO_USE_SPEEX
				if(g_drvAudio->echo_state)//可能出现界面转换，先删除EC对象
				{
					speex_echo_state_destroy(g_drvAudio->echo_state);
					g_drvAudio->echo_state = NULL;
				}
			#endif

			//因为数据不连续了，重新开始混响
			AudioECHOStop(&audio_rec_dev->nEchoEffect);
			eLIBs_memset(&audio_rec_dev->nEchoEffect, 0, sizeof(audio_echo_effect));
			AudioECHOStart(&audio_rec_dev->nEchoEffect);
			bok = EPDK_FAIL;
			__wrn("not support echo.\n");
			break;
		}

		if(1 == pPlayDev->switch_usr_flag)//audio play 用户切换，禁止录音数据存储
		{
			//DebugPrintf("test...\n");
			#if ECHO_USE_LMS
				g_drvAudio->audio_ec_begin_flag = 0;
				g_drvAudio->audio_ec_echo_buf_lms2_flag = 0;
				LMS_Init();
			#endif

			#if ECHO_USE_AEC
				AEC_NewEnd();
				Debug_AEC_NewInit(audio_rec_dev->fmt.fs);
			#endif

			#if ECHO_USE_SPEEX
				if(g_drvAudio->echo_state)//可能出现界面转换，先删除EC对象
				{
					speex_echo_state_destroy(g_drvAudio->echo_state);
					g_drvAudio->echo_state = NULL;
				}
			#endif

			//因为数据不连续了，重新开始混响
			AudioECHOStop(&audio_rec_dev->nEchoEffect);
			eLIBs_memset(&audio_rec_dev->nEchoEffect, 0, sizeof(audio_echo_effect));
			AudioECHOStart(&audio_rec_dev->nEchoEffect);

			pPlayDev->switch_usr_flag = 0;

			CircleBufFlush(&audio_rec_dev->echo_buf);//清空echo缓存
			CircleBufFlush(&g_drvAudio->audio_ec_playback_buf);
			g_drvAudio->audio_ec_playback_threadhold = -1;//AUDIO_REC_DMA_BUF_SIZE/2*3*2;//默认双声道
			bok = EPDK_FAIL;
			__wrn("switching user.\n");
			break;//丢掉本次数据
		}

		if(1 == audio_rec_dev->echo_switch_delay_num ||//delaynum 切换,重启启用混响
			1 == pPlayDev->switch_usr_flag ||////audio play 用户切换，重新启用混响
			1 == pPlayDev->stop_store_record_data_flag)//临界状态禁止录音数据存储
		{
			if(1 == audio_rec_dev->echo_switch_delay_num)
			{
				audio_rec_dev->echo_switch_delay_num = 0;
			}

			if(1 == pPlayDev->switch_usr_flag)
			{
				pPlayDev->switch_usr_flag = 0;
			}

			//DebugPrintf("test...\n");
			g_drvAudio->audio_ec_begin_flag = 0;

			#if ECHO_USE_LMS
				g_drvAudio->audio_ec_echo_buf_lms2_flag = 0;
				LMS_Init();
			#endif

			#if ECHO_USE_AEC
				AEC_NewEnd();
				Debug_AEC_NewInit(audio_rec_dev->fmt.fs);
			#endif


			#if ECHO_USE_SPEEX
				if(g_drvAudio->echo_state)//可能出现界面转换，先删除EC对象
				{
					speex_echo_state_destroy(g_drvAudio->echo_state);
					g_drvAudio->echo_state = NULL;
				}
			#endif

			//因为数据不连续了，重新开始混响
			AudioECHOStop(&audio_rec_dev->nEchoEffect);
			eLIBs_memset(&audio_rec_dev->nEchoEffect, 0, sizeof(audio_echo_effect));
			AudioECHOStart(&audio_rec_dev->nEchoEffect);

			CircleBufFlush(&audio_rec_dev->echo_buf);//清空echo缓存
			bok = EPDK_FAIL;
			__wrn("stop_store_record_data_flag==1.\n");
			break;//丢掉本次数据
		}

		#if AUDIO_REC_FIXED_FS///固定采样率
			ret = __audio_rec_set_fixed_fs();//检查并重设采样率
		#else///根据audio play采样率
			ret = __audio_rec_prob_reset_fs();//检查并重设采样率
		#endif

		if(EPDK_FAIL == ret)
		{
			//DebugPrintf("test...\n");
			g_drvAudio->audio_ec_begin_flag = 0;
			#if ECHO_USE_LMS
				g_drvAudio->audio_ec_echo_buf_lms2_flag = 0;
				LMS_Init();
			#endif

			#if ECHO_USE_AEC
				AEC_NewEnd();
				Debug_AEC_NewInit(audio_rec_dev->fmt.fs);
			#endif

			#if ECHO_USE_SPEEX
				if(g_drvAudio->echo_state)//可能出现界面转换，先删除EC对象
				{
					speex_echo_state_destroy(g_drvAudio->echo_state);
					g_drvAudio->echo_state = NULL;
				}
			#endif

			//因为数据不连续了，重新开始混响
			AudioECHOStop(&audio_rec_dev->nEchoEffect);
			eLIBs_memset(&audio_rec_dev->nEchoEffect, 0, sizeof(audio_echo_effect));
			AudioECHOStart(&audio_rec_dev->nEchoEffect);

			CircleBufFlush(&audio_rec_dev->echo_buf);//清空echo缓存
			bok = EPDK_FAIL;

			__wrn("reset fs fail.\n");

			break;//丢掉本次数据
		}

		do{//重采样，以及保存本次数据
			//resample, 1->tmpPlayUsr->dst_fmt.chn,

			__s32 channel;
			__s32 sample_num;
			PcmInfo    Input, Output;
			__audio_play_dev_usr_t          *tmpPlayUsr;
			OS_SEM_DATA tmpSemDat;

			if(pPlayDev->activeUsrId < 0)
			{
				//DebugPrintf("test...\n");
				g_drvAudio->audio_ec_begin_flag = 0;
				#if ECHO_USE_LMS
					g_drvAudio->audio_ec_echo_buf_lms2_flag = 0;
					LMS_Init();
				#endif

				#if ECHO_USE_AEC
					AEC_NewEnd();
					Debug_AEC_NewInit(audio_rec_dev->fmt.fs);
				#endif

				__wrn("no active player id...\n");
				bok = EPDK_FAIL;
				break;
			}

			tmpPlayUsr = &pPlayDev->usr[pPlayDev->activeUsrId];
			if(NULL == tmpPlayUsr)
			{
				//DebugPrintf("test...\n");
				g_drvAudio->audio_ec_begin_flag = 0;

				#if ECHO_USE_LMS
					g_drvAudio->audio_ec_echo_buf_lms2_flag = 0;
					LMS_Init();
				#endif

				#if ECHO_USE_AEC
					AEC_NewEnd();
					Debug_AEC_NewInit(audio_rec_dev->fmt.fs);
				#endif

				__wrn("invalid para...\n");
				bok = EPDK_FAIL;
				break;
			}

			#if PROCESS_ONE_CHANNEL
				channel = 1;//tmpPlayUsr->dst_fmt.chn;
			#else
				channel = tmpPlayUsr->dst_fmt.chn;
			#endif

			if(1 != channel && 2 != channel)
			{
				//DebugPrintf("test...\n");
				g_drvAudio->audio_ec_begin_flag = 0;

				#if ECHO_USE_LMS
					g_drvAudio->audio_ec_echo_buf_lms2_flag = 0;
					LMS_Init();
				#endif

				#if ECHO_USE_AEC
					AEC_NewEnd();
					Debug_AEC_NewInit(audio_rec_dev->fmt.fs);
				#endif

				__wrn("playing chn is invalid...\n");
				bok = EPDK_FAIL;
				break;
			}

			#if PROCESS_ONE_CHANNEL
				eLIBs_memcpy(audio_rec_dev->prec_resample_buf, pbuf, size);
				sample_num = size/sizeof(__u16);
			#else
				__audio_rec_1to2_chn(pbuf, size,
					audio_rec_dev->prec_resample_buf,
					audio_rec_dev->rec_resample_buf_size, channel, &sample_num);
			#endif

		   //esKRNL_TimeDly(0);

			#if ECHO_CANCEL_EN
				do//echo cancelation
				{
					int ret;

					g_drvAudio->audio_ec_playback_threadhold = AUDIO_REC_DMA_BUF_SIZE/2*ECHO_CANCEL_DELAY*2;//默认双声道
					if(0 == g_drvAudio->audio_ec_begin_flag
						||0 == g_drvAudio->audio_ec_en_flag)//尚未允许EC
					{
						#if ECHO_USE_LMS
							g_drvAudio->audio_ec_echo_buf_lms2_flag = 0;
							LMS_Init();
						#endif

						#if ECHO_USE_AEC
							AEC_NewEnd();
							Debug_AEC_NewInit(audio_rec_dev->fmt.fs);
						#endif


						#if ECHO_USE_SPEEX
							if(g_drvAudio->echo_state)
							{
								speex_echo_state_destroy(g_drvAudio->echo_state);
								g_drvAudio->echo_state = NULL;
							}
						#endif
						__wrn("ec not readly yet...\n");

						break;
					}

					#if ECHO_USE_SPEEX
						if(NULL == g_drvAudio->echo_state)
						{
							g_drvAudio->audio_ec_frame_size = AUDIO_REC_DMA_BUF_SIZE/2/sizeof(__u16)/*/channel*/;
							g_drvAudio->audio_ec_filter_length = (__s32)(audio_rec_dev->fmt.fs*0.3/340/3);//默认采样率48000，默认距离0.5米
							g_drvAudio->echo_state = speex_echo_state_init(
								g_drvAudio->audio_ec_frame_size,
								g_drvAudio->audio_ec_filter_length);
						}
					#endif

					#if ECHO_USE_LMS
						do
						{//算法需要，预先读取WORDER个sample
							__s32 tmp_size;
							__s32 ret;

							if(0 == g_drvAudio->audio_ec_echo_buf_lms2_flag)
							{
								LMS_Init();

								tmp_size = (WORDER)*sizeof(__u16)*channel;

								ret = CircleBufQuerySize(&g_drvAudio->audio_ec_playback_buf, AUDIO_DEV_QUERY_BUF_SIZE_DATA);
								if(ret < tmp_size)
								{
									__wrn("playing data buf not enough...\n");
									break;
								}

								CircleBufRead(&g_drvAudio->audio_ec_playback_buf, g_drvAudio->audio_ec_echo_buf_lms2, tmp_size);
								g_drvAudio->audio_ec_echo_buf_lms2_flag = 1;

								__wrn("has read worder samples...\n");
							}
						}while(0);
					#endif

					#if 0//test 112350
						{
							static __s32 flag = 0;

							if(1 == flag)
							{
								break;
							}
						}
					#endif

					#if ECHO_USE_LMS
						//auto gain ctrl
						ret = __record_dma_data_proc_gain(audio_rec_dev->prec_resample_buf,
							sample_num*channel*sizeof(__u16), channel);
						if(EPDK_FAIL == ret)
						{
							LMS_Init();//重新复位算法
						}
					#endif

					#if 0
						if(g_fp_rec_src)
						{
							static int flag_src = 0;
							__size len;
							//if(1022 > flag_src)
							{
							   len = eLIBs_fread(audio_rec_dev->prec_resample_buf, 1, sample_num*channel*2, g_fp_rec_src);
							   //eLIBs_printf("SAMPLE LEN:%d\n", len);
							   //flag_src ++;
							}


						   if(len != sample_num*channel*2)
						   {
							   eLIBs_printf("read file src fail...\n");
						   }
						}
					#endif

					#if ECHO_USE_LMS
						if(0 == g_drvAudio->audio_ec_echo_buf_lms2_flag)
						{
							__wrn("lms2 buf not readly yet...\n");
							break;
						}
					#endif
					//__wrn("before __audio_echo_cancel_run, sample_num=%d, channel=%d\n", sample_num, channel);
					#if 1
						ret = __audio_echo_cancel_run(audio_rec_dev->prec_resample_buf, sample_num, channel);
						if(EPDK_FAIL == ret)
						{
							__wrn("__audio_echo_cancel_run fail...\n");
							break;
						}
					#endif
				}while(0);
			#endif


			#if TEST_SAVE_MIC_DATA
				if(g_fp_rec1)
				{
					static int flag1 = 0;
					__size len;
					//if(1022 > flag1)
					{
					   len = eLIBs_fwrite(audio_rec_dev->prec_resample_buf, 1, sample_num*channel*2, g_fp_rec1);
					   //eLIBs_printf("SAMPLE LEN:%d\n", len);
					   //flag1 ++;
					}


				   if(len != sample_num*channel*2)
				   {
					   eLIBs_printf("write rec1 file fail...\n");
				   }
				}
			#endif

				__wrn("before __record_echo_dma_data, sample_num=%d, channel=%d\n", sample_num, channel);
				__record_echo_dma_data(audio_rec_dev->prec_resample_buf,
					&sample_num, channel);
				size = sample_num*sizeof(u16)*channel;//重新计算size值

			#if TEST_SAVE_MIC_DATA
				if(g_fp_rec2)
				{
					static int flag2 = 0;
					__size len;

					//if(1022 > flag2)
					{
					   len = eLIBs_fwrite(audio_rec_dev->prec_resample_buf, 1, sample_num*channel*2, g_fp_rec2);
					   //eLIBs_printf("SAMPLE LEN2:%d\n", len);
					   //flag2 ++;
					}

					if(len != sample_num*channel*2)
					{
						eLIBs_printf("write rec2 file  fail...\n");
					}
				}
			#endif


			//如果允许录音带混响效果，则在此时保存给录音的数据
			if(1 == g_drvAudio->record_enable_echo)
			{
				if(1 != audio_rec_dev->auto_clean_buf)
				{
				   // esKRNL_TimeDly(0);

				   #if AUDIO_REC_FIXED_FS
						{
							__audio_dev_para_t src_fmt;
							__audio_dev_para_t dst_fmt;
							//DebugPrintf("test\n");
							src_fmt.bps = audio_rec_dev->fmt.bps;
							src_fmt.fs = audio_rec_dev->fmt.fs;
							src_fmt.chn = audio_rec_dev->fmt.chn;

							dst_fmt.bps = audio_rec_dev->fixed_bps;
							dst_fmt.fs = audio_rec_dev->fixed_fs;
							dst_fmt.chn = audio_rec_dev->fixed_chn;
							CircleBufResampleWrite(&audio_rec_dev->buf,
								audio_rec_dev->prec_resample_buf,
								sample_num*channel*sizeof(__u16),
								&src_fmt,
								&dst_fmt,
								0);
						}
					#else
						CircleBufWrite(&audio_rec_dev->buf,
							audio_rec_dev->prec_resample_buf,
							sample_num*channel*sizeof(__u16));
					#endif
				}
			}

			//__wrn("after __record_echo_dma_data\n");

			#if PROCESS_ONE_CHANNEL
				//转换成双声道

				channel = tmpPlayUsr->dst_fmt.chn;
				//DebugPrintf("channel:%d\n", channel);
				__audio_rec_1to2_chn(audio_rec_dev->prec_resample_buf,
					size,
					audio_rec_dev->prec_resample_buf,
					audio_rec_dev->rec_resample_buf_size, tmpPlayUsr->dst_fmt.chn, &sample_num);
			#endif

			//esKRNL_TimeDly(0);

			#if 0//test 112350
				eLIBs_memset(audio_rec_dev->prec_resample_buf, 0,
				sample_num*channel*sizeof(__u16));
			#endif
			//__wrn("test...\n");
			{//save data for playing
				#if AUDIO_REC_FIXED_FS
					__audio_dev_para_t src_fmt;
					__audio_dev_para_t dst_fmt;
					src_fmt.bps = audio_rec_dev->fixed_bps;
					src_fmt.fs = audio_rec_dev->fixed_fs;
					src_fmt.chn = tmpPlayUsr->dst_fmt.chn;

					dst_fmt.bps = tmpPlayUsr->dst_fmt.bps;
					dst_fmt.fs = tmpPlayUsr->dst_fmt.fs;
					dst_fmt.chn = tmpPlayUsr->dst_fmt.chn;

					//DebugPrintf("%d %d %d %d %d %d, %d\n",
					//src_fmt.bps, src_fmt.fs,src_fmt.chn, dst_fmt.bps,dst_fmt.fs,dst_fmt.chn, g_drvAudio->echo_enable_output);

					if(0)//(0 == g_drvAudio->echo_enable_output)//如果不允许输出，则不做重采样和写入实际数据
					{
						CircleBufWriteZero(&audio_rec_dev->echo_buf,//写一些0数据，防止没有播放时无声音数据造成卡音
									audio_rec_dev->prec_resample_buf, AUDIO_REC_DMA_BUF_SIZE/2);
					}
					else
					{
						//DebugPrintf("size:%d, echo_enable_output:%d\n", sample_num*channel*sizeof(__u16), g_drvAudio->echo_enable_output);
						CircleBufResampleWrite(&audio_rec_dev->echo_buf,
							audio_rec_dev->prec_resample_buf,
							sample_num*channel*sizeof(__u16),
							&src_fmt,
							&dst_fmt,
							g_drvAudio->echo_enable_output?0:1);
					}
				#else
					if(1 == g_drvAudio->echo_enable_output)
					{
						//__wrn("test...\n");
						//保存数据，for playing
						CircleBufWrite(&audio_rec_dev->echo_buf,
							audio_rec_dev->prec_resample_buf,
							sample_num*channel*sizeof(__u16));
					}
					else//不允许输出，则输出0
					{
						//__wrn("test...\n");
						CircleBufWriteZero(&audio_rec_dev->echo_buf,
							audio_rec_dev->prec_resample_buf,
							sample_num*channel*sizeof(__u16));
					}
				#endif
			}
		}while(0);

		//__wrn("test...\n");
		do{//通知audio play 可以开始获取数据了
			__audio_play_dev_usr_t          *tmpPlayUsr;
			OS_SEM_DATA tmpSemDat;

			__wrn("begin notify audio play data...\n");

			//eLIBs_printf("test0...\n");

			if(pPlayDev->activeUsrId < 0)
			{
				__wrn("no active player id...\n");
				bok = EPDK_FAIL;
				break;
			}
			//__wrn("test...\n");
			tmpPlayUsr = &pPlayDev->usr[pPlayDev->activeUsrId];
			if(NULL == tmpPlayUsr)
			{
				__wrn("invalid para...\n");
				bok = EPDK_FAIL;
				break;
			}

			//__wrn("test...\n");
			DISABLE_OS_TASK_SWITCH();
			pPlayDev->usr_flag |= (1<<tmpPlayUsr->usrId);
			ENABLE_OS_TASK_SWITCH();

			//eLIBs_printf("test1...\n");
			//以下代码段不能放在esKRNL_SchedLock里面，否则无效
			//release semaphore to wakeup audio play device
			esKRNL_SemQuery(pPlayDev->pSemProc, &tmpSemDat);
			if(tmpSemDat.OSCnt == 0)
			{
				esKRNL_SemPost(pPlayDev->pSemProc);
			}
			//DebugPrintf("end notify audio play data...\n");
			//eLIBs_printf("test2...\n");
		}while(0);
	}while(0);

	ECHO_PLAYREC_SEM_POST

	return bok;
}

static __s32 __audio_rec_low_pass_init(__s32 fs)
{
	if(0 == audio_rec_dev->low_pass_init
		||audio_rec_dev->low_pass_fs != fs)
	{
		lowpassinit(fs);
	}

	audio_rec_dev->low_pass_init = 1;
	audio_rec_dev->low_pass_fs = fs;

	return EPDK_OK;
}

static __s32 __audio_rec_low_pass(__u8* pbuf, __s32 size)
{
	__s32 bok;

	bok = EPDK_OK;

	do{

		if(NULL == audio_rec_dev)
		{
			__wrn("invalid para...\n");
			bok = EPDK_FAIL;
			break;
		}

		if(0 == audio_rec_dev->low_pass_init)
		{
			__wrn("low pass not init.\n");
			bok = EPDK_FAIL;
			break;
		}

		lowpass((short*)pbuf, size/sizeof(__u16), 1);

	}while(0);

	return bok;
}



static __s32 __audio_rec_prob_reset_fs(void)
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

#if 1//19录音只有一个声道
		audio_rec_dev->fmt.chn = 1;
#else
		if(audio_rec_dev->fmt.chn != tmpPlayUsr->dst_fmt.chn)
		{
			__wrn("reset chn, tmpPlayUsr->dst_fmt.chn=%d\n", tmpPlayUsr->dst_fmt.chn);
			audio_rec_dev->fmt.chn = tmpPlayUsr->dst_fmt.chn;
			AUDIO_PHY_SetChannel(AUDIO_BSP_DEV_TYPE_REC, audio_rec_dev->fmt.chn);
			bok = EPDK_FAIL;//rec 参数有变化，通知丢弃本次数据
		}
#endif

#if 0
		if(audio_rec_dev->fmt.bps != tmpPlayUsr->dst_fmt.bps)
		{
			DebugPrintf("reset bps, tmpPlayUsr->dst_fmt.bps=%d\n", tmpPlayUsr->dst_fmt.bps);
			audio_rec_dev->fmt.bps = tmpPlayUsr->dst_fmt.bps;
			AUDIO_PHY_SetSampWidth(AUDIO_BSP_DEV_TYPE_REC, audio_rec_dev->fmt.bps);
			bok = EPDK_FAIL;//rec 参数有变化，通知丢弃本次数据
		}

		//eLIBs_printf("reset fs, tmpPlayUsr->dst_fmt.fs=%d\n", tmpPlayUsr->dst_fmt.fs);
		//eLIBs_printf("reset fs, audio_rec_dev->fmt.fs=%d\n", audio_rec_dev->fmt.fs);
#endif

		if(audio_rec_dev->fmt.fs != tmpPlayUsr->dst_fmt.fs
		|| audio_rec_dev->fmt.bps != tmpPlayUsr->dst_fmt.bps)
		{
			//eLIBs_printf("reset fs, tmpPlayUsr->dst_fmt.fs=%d\n", tmpPlayUsr->dst_fmt.fs);
			//eLIBs_printf("reset fs, audio_rec_dev->fmt.fs=%d\n", audio_rec_dev->fmt.fs);

			//audio_rec_dev->fmt.chn = tmpPlayUsr->dst_fmt.chn;//19录音只有一个声道
			audio_rec_dev->fmt.bps = tmpPlayUsr->dst_fmt.bps;
			audio_rec_dev->fmt.fs = tmpPlayUsr->dst_fmt.fs;

			AUDIO_PHY_SetChannel(AUDIO_BSP_DEV_TYPE_REC, audio_rec_dev->fmt.chn);//和采样率一起设置
			AUDIO_PHY_SetSampWidth(AUDIO_BSP_DEV_TYPE_REC, audio_rec_dev->fmt.bps);//和采样率一起设置
			AUDIO_PHY_SetSampRate(AUDIO_BSP_DEV_TYPE_REC, audio_rec_dev->fmt.fs);
			bok = EPDK_FAIL;//rec 参数有变化，通知丢弃本次数据
		}

		__audio_rec_low_pass_init(audio_rec_dev->fmt.fs);

	}while(0);

	return bok;
}

#if AUDIO_REC_FIXED_FS
static __s32 __audio_rec_set_fixed_fs(void)
{
	__s32 bok;

	bok = EPDK_OK;

	do{

		if(NULL == audio_rec_dev)
		{
			bok = EPDK_FAIL;
			break;
		}

#if 1//19录音只有一个声道
		audio_rec_dev->fmt.chn = 1;
#else

#endif

		if(audio_rec_dev->fmt.bps != audio_rec_dev->fixed_bps)
		{
			audio_rec_dev->fmt.bps = audio_rec_dev->fixed_bps;
			DebugPrintf("reset bps: %d\n", audio_rec_dev->fmt.bps);
			AUDIO_PHY_SetSampWidth(AUDIO_BSP_DEV_TYPE_REC, audio_rec_dev->fmt.bps);
			bok = EPDK_FAIL;//rec 参数有变化，通知丢弃本次数据
		}

		if(audio_rec_dev->fmt.fs != audio_rec_dev->fixed_fs)
		{
			//__wrn("reset fs, tmpPlayUsr->dst_fmt.fs=%d\n", tmpPlayUsr->dst_fmt.fs);

			audio_rec_dev->fmt.fs = audio_rec_dev->fixed_fs;
			DebugPrintf("reset fs: d\n", audio_rec_dev->fmt.fs);
			AUDIO_PHY_SetSampRate(AUDIO_BSP_DEV_TYPE_REC, audio_rec_dev->fmt.fs);
			bok = EPDK_FAIL;//rec 参数有变化，通知丢弃本次数据
		}

		__audio_rec_low_pass_init(audio_rec_dev->fmt.fs);

	}while(0);

	return bok;
}
#endif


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
	static __u32                tmpSampleCnt=0;
	static __u32                tmpSecond=0;
	static __u32                half_lost_cnt=0;
	static __u32                end_lost_cnt=0;
	static __u32                total_cnt=0;
	static __u32                i=0;
	static __u32                half_end_isr_cnt=0;
	static __u32                tmp_free_size=0;
	static __u32                tmp_size=0;


	//DebugPrintf("-------------------- audio rec main task run!\n");
	while(1)
	{
		//check if any request to delete audio rec device main task
		if(esKRNL_TDelReq(EXEC_prioself) == OS_TASK_DEL_REQ)
		{
			__msg("delete audio rec device main task!\n");
			//eLIBs_printf("=====%s %s %d %d  rec task self del=====\n", __FILE__, __FUNCTION__, __LINE__, esKRNL_TimeGet());
			goto _audio_rec_task_exit;
		}

		//eLIBs_printf("test10\n");
		//wait user or isr to wakeup main task
		esKRNL_SemPend(audio_rec_dev->pSemProc, 200, &err);
		//eLIBs_printf("test11\n");
		if(err != OS_NO_ERR)
		{
			continue;
		}

		//request dram access semaphore
		esKRNL_SemPend(audio_rec_dev->pSemDram, 0, &err);

_try_to_get_user_msg:
		//check if any message from user
		usr_msg = (__u32)esKRNL_QAccept(audio_rec_dev->msg, &err);
		//eLIBs_printf("usr_msg=%d\n", usr_msg);
		if(err == OS_NO_ERR)
		{
			switch(usr_msg)
			{
				case AUDIO_USR_MSG_START:
				{
					#if REC_SAMPLE_CNT
					g_sample_cnt = 0;
					#endif

					tmpSampleCnt = 0;
					tmpSecond = 0;
					half_lost_cnt= 0 ;
					end_lost_cnt= 0 ;
					total_cnt=0;
					half_end_isr_cnt=0;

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
#if AUDIO_SUPPORT_ECHO//如果支持混响，则不开启或暂停rec设备
					audio_rec_dev->true_status = AUDIO_DEV_STAT_IDLE;
#else
					//check if need switch active user
					if((audio_rec_dev->status == AUDIO_DEV_STAT_RUN) || (audio_rec_dev->status == AUDIO_DEV_STAT_PAUS))
					{
						AUDIO_PHY_StopDma(AUDIO_BSP_DEV_TYPE_REC, tmpDma->hDma);
						AUDIO_PHY_SetDma(AUDIO_BSP_DEV_TYPE_REC, tmpDma->hDma, 0, 0);
						AUDIO_PHY_Stop(AUDIO_BSP_DEV_TYPE_REC);
						audio_rec_dev->pcm_cnt = audio_rec_dev->cutPcmCnt = 0;
						audio_rec_dev->status = AUDIO_DEV_STAT_IDLE;
					}
#endif

#if AUDIO_SUPPORT_ECHO
					CircleBufFlush(tmpBuf);//开启录音后清空buffer

					if(0 == audio_rec_dev->support_echo)//开启录音后清空echobuffer
					{
						CircleBufFlush(&audio_rec_dev->echo_buf);
						//__audio_rec_prob_reset_fs();
					}
#endif


#if 0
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

					break;
				}
				case AUDIO_USR_MSG_FORCE_STOP:
				{
//#if AUDIO_SUPPORT_ECHO//如果支持混响，则不开启或暂停rec设备
					audio_rec_dev->true_status = AUDIO_DEV_STAT_IDLE;
//#else
					//check if need switch active user
					if((audio_rec_dev->status == AUDIO_DEV_STAT_RUN) || (audio_rec_dev->status == AUDIO_DEV_STAT_PAUS))
					{
						AUDIO_PHY_StopDma(AUDIO_BSP_DEV_TYPE_REC, tmpDma->hDma);
						AUDIO_PHY_SetDma(AUDIO_BSP_DEV_TYPE_REC, tmpDma->hDma, 0, 0);
						AUDIO_PHY_Stop(AUDIO_BSP_DEV_TYPE_REC);
						audio_rec_dev->pcm_cnt = audio_rec_dev->cutPcmCnt = 0;
						audio_rec_dev->status = AUDIO_DEV_STAT_IDLE;
					}
//#endif

#if AUDIO_SUPPORT_ECHO
					CircleBufFlush(tmpBuf);//开启录音后清空buffer

					if(0 == audio_rec_dev->support_echo)//开启录音后清空echobuffer
					{
						CircleBufFlush(&audio_rec_dev->echo_buf);
						//__audio_rec_prob_reset_fs();
					}
#endif

					break;
				}

				case AUDIO_USR_MSG_PAUS:
				{
#if AUDIO_SUPPORT_ECHO//如果支持混响，则不开启或暂停rec设备
					audio_rec_dev->true_status = AUDIO_DEV_STAT_PAUS;

#else

					if(audio_rec_dev->status == AUDIO_DEV_STAT_RUN)
					{
						//pause audio rec device
						AUDIO_PHY_Pause(AUDIO_BSP_DEV_TYPE_REC, AUDIO_DEV_STAT_PAUS);
						audio_rec_dev->status = AUDIO_DEV_STAT_PAUS;
					}
#endif

					break;
				}

				case AUDIO_USR_MSG_CONTI:
				{
#if AUDIO_SUPPORT_ECHO//如果支持混响，则不开启或暂停rec设备
					audio_rec_dev->true_status = AUDIO_DEV_STAT_RUN;
#else
					//set the user status to be run
					if(audio_rec_dev->status == AUDIO_DEV_STAT_PAUS)
					{
						//continue audio rec device
						AUDIO_PHY_Pause(AUDIO_BSP_DEV_TYPE_REC, AUDIO_DEV_STAT_RUN);
						audio_rec_dev->status = AUDIO_DEV_STAT_RUN;
					}
#endif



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
			//i++;
			if((tmpIsrFlag & AUDIO_DEV_DMA_HALF_ISR) && (tmpIsrFlag & AUDIO_DEV_DMA_END_ISR))
			{
				//__wrn("audio rec dma half end interrupt all happened, may be some error happend!\n");
				tmpIsrFlag &= ~AUDIO_DEV_DMA_HALF_ISR;
				tmpIsrFlag &= ~AUDIO_DEV_DMA_END_ISR;
				esKRNL_SemPost(audio_rec_dev->pSemDram);
				half_end_isr_cnt++;
				continue;
			}

			if(tmpIsrFlag & AUDIO_DEV_DMA_HALF_ISR)
			{
				//clear half interrupt flag
				tmpIsrFlag &= ~AUDIO_DEV_DMA_HALF_ISR;
				//check if user buffer is full, if so, we need not save current frame
				tmp_free_size = CircleBufQuerySize(tmpBuf, AUDIO_DEV_QUERY_BUF_SIZE_FREE);
				if(tmp_free_size >= tmpDmaHalfSize)
				{
					tmp_size = tmpDmaHalfSize;
				}
				else
				{
					__wrn("audio record buffer overflow!\n");
					tmp_size = tmp_free_size;
					half_lost_cnt++;
				}

				#if REC_SAMPLE_CNT
				g_sample_cnt += tmp_size/sizeof(__u16)/audio_rec_dev->fmt.chn;
				#endif
				tmpSampleCnt += tmp_size/sizeof(__u16)/audio_rec_dev->fmt.chn;
				tmpSecond = tmpSampleCnt/audio_rec_dev->fmt.fs;
				//if(0==(i%100))
				{
				//    DebugPrintf("tmpSampleCnt:%d, tmpSecond:%d\n", tmpSampleCnt, tmpSecond);
				}

				total_cnt++;
				//if(0==(i%100))
				{
				//    DebugPrintf("total:%d, halflost:%d, endlost:%d, half_end_isr_cnt:%d\n", total_cnt, half_lost_cnt, end_lost_cnt, half_end_isr_cnt);
				}

				if(1)//overflow 也要执行
				{

#if AUDIO_SUPPORT_ECHO
					//do
					{
						__s32 ret;

						//__wrn("test_1\n");
						ret = __audio_rec_proc_dma_isr(tmpDmaBuf0, tmpDmaHalfSize);
						//__wrn("test_2\n");
						if(EPDK_FAIL == ret)
						{
							//DebugPrintf("__audio_rec_proc_dma_isr fail.\n");
							esKRNL_SemPost(audio_rec_dev->pSemDram);//丢弃本次正常的录音数据

							//flush cache for dma transfer data
							eLIBs_FlushDCacheRegion(tmpDmaBuf0, tmpDmaHalfSize);
							continue;
						}
					}//while(0);

#endif
#if 0//保存audio数据for recording修改到__audio_rec_proc_dma_isr里面，因为pitch可能会修改数据长度，在哪里保存方便些，不用再次开buffer
					if(1 != audio_rec_dev->auto_clean_buf)
					{
						//write audio data to user cache from dma buffer
						CircleBufWrite(tmpBuf, tmpDmaBuf0, tmpDmaHalfSize);
					}
#endif

					//flush cache for dma transfer data
					eLIBs_FlushDCacheRegion(tmpDmaBuf0, tmpDmaHalfSize);
				}
				else
				{
				 ///   __wrn("audio record buffer overflow!\n");
				}
			}

			if(tmpIsrFlag & AUDIO_DEV_DMA_END_ISR)
			{
				tmpIsrFlag &= ~AUDIO_DEV_DMA_END_ISR;
				tmp_free_size = CircleBufQuerySize(tmpBuf, AUDIO_DEV_QUERY_BUF_SIZE_FREE);
				if(tmp_free_size >= tmpDmaHalfSize)
				{
					tmp_size = tmpDmaHalfSize;
				}
				else
				{
					__wrn("audio record buffer overflow2!\n");
					tmp_size = tmp_free_size;
					end_lost_cnt++;
				}
				#if REC_SAMPLE_CNT
				g_sample_cnt += tmp_size/sizeof(__u16)/audio_rec_dev->fmt.chn;
				#endif

				tmpSampleCnt += tmp_size/sizeof(__u16)/audio_rec_dev->fmt.chn;
				tmpSecond = tmpSampleCnt/audio_rec_dev->fmt.fs;
				if(0==(i%100))
				{
					//DebugPrintf("tmpSampleCnt:%d, tmpSecond:%d\n", tmpSampleCnt, tmpSecond);
				}

				total_cnt++;
				if(0==(i%100))
				{
					//DebugPrintf("total:%d, halflost:%d, endlost:%d, half_end_isr_cnt:%d\n", total_cnt, half_lost_cnt, end_lost_cnt, half_end_isr_cnt);
				}

				if(1)//overflow 也要执行
				{
#if AUDIO_SUPPORT_ECHO
					//do
					{
						__s32 ret;

						//__wrn("test1\n");
						ret = __audio_rec_proc_dma_isr(tmpDmaBuf1, tmpDmaHalfSize);
						//__wrn("test2\n");
						if(EPDK_FAIL == ret)
						{
							//DebugPrintf("__audio_rec_proc_dma_isr fail.\n");
							esKRNL_SemPost(audio_rec_dev->pSemDram);//丢弃本次正常的录音数据

							//flush cache for dma transfer data
							eLIBs_FlushDCacheRegion(tmpDmaBuf1, tmpDmaHalfSize);
							continue;
						}
					}//while(0);

#endif
#if 0//保存audio数据for recording修改到__audio_rec_proc_dma_isr里面，因为pitch可能会修改数据长度，在哪里保存方便些，不用再次开buffer
					if(1 != audio_rec_dev->auto_clean_buf)
					{
						//write audio data to user cache from dma buffer
						CircleBufWrite(tmpBuf, tmpDmaBuf1, tmpDmaHalfSize);
					}
#endif

					//flush cache for dma transfer data
					eLIBs_FlushDCacheRegion(tmpDmaBuf1, tmpDmaHalfSize);
				}
				else
				{
				   /// __wrn("audio record buffer overflow2!\n");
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


