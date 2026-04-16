/*
********************************************************************************
*                                                    Melis
*                                    the Easy Portable/Player Develop Kits
*
*                                     (c) Copyright 2008-2009, Kevin China
*                                             				All Rights Reserved
*
* File    : drv_audio_i.h
* By      : Sam.Wu
* Version : V1.00
* Date    : 2010/12/12 14:23
* Description :  common dependent declarations for the project drv_audio
* Update   :  date      author      version     notes
********************************************************************************
*/
#ifndef _DRV_AUDIO_I_H_
#define _DRV_AUDIO_I_H_

#include "epdk.h"

#undef 	strchr
#define strchr      eLIBs_strchr
#undef 	strlen
#define strlen      eLIBs_strlen
#undef 	strncmp
#define strncmp     eLIBs_strncmp
#undef 	strnicmp
#define strnicmp    eLIBs_strnicmp
#undef 	strcmp
#define strcmp      eLIBs_strcmp
#undef 	atoi
#define atoi        eLIBs_atoi
#undef 	strtol
#define strtol      eLIBs_strtol
#undef 	memset
#define memset      eLIBs_memset
#undef 	memcpy
#define memcpy      eLIBs_memcpy
#undef 	strncpy
#define strncpy     eLIBs_strncpy
#undef 	strcpy
#define strcpy      eLIBs_strcpy
#undef 	strcat
#define strcat      eLIBs_strcat
#undef 	strncat
#define strncat     eLIBs_strncat
#undef 	printk
#define printk      eLIBs_printf


typedef __s32  (*audio_callback)(void *buff);


#define  CODEC_IIS_BOTH_OUTPUT    1

#define  CODEC_IIS_TEST           1
#define  RECORD_PCM_READ          0


#define AUDIO_SUPPORT_ECHO 1//关闭则不编译混响部分代码
#define AUDIO_SUPPORT_AUX_WAV_FILE  1//关闭则不编译掌声播放代码
#define AUDIO_SUPPORT_AUX_COMPRESS_FILE 1//关闭则不支持压缩的内置掌声数据

#define ECHO_CANCEL_EN 1//关闭则不编译回音消除部分代码
#define ECHO_CANCEL_DELAY 1 //echo延时，3//回音消除buffer延时次数控制

#define DO_ECHO_NO_DELAY 0//禁止回音消除延时buffer控制

#define TEST_SAVE_MIC_DATA 0//打开则保存mic采样文件到TF卡，rec_1.pcm(gain之前) rec_2.pcm(gain之后)



#define AUDIO_PLAY_GAIN_CTRL 1//可以控制DA输出软件增益

#define AUDIO_PLAY_EX 1//是否实际处理EC\REC\AUXWAV等

#define AUDIO_CAL_ENERGY 1



#define AUDIO_PLAY_ZERO_WHEN_NO_DATA 1//HALF END中断没数据的时候播放0

//以下这些宏是相互排斥的
#define ECHO_USE_SPEEX 0//是否启用SPPEX标准回音消除算法
#define ECHO_USE_LMS 0//是否启用LMS降噪算法
#define ECHO_USE_AEC 1//是否启用简易AEC回音消除算法

#define USE_HIPASS 0//是否进行高通滤波(暂不可用，算法问题)

//#define AUDIO_REC_SAMPLE_RATE_FIXED_FLAG 0//no use

#include "audio_bsp.h"

#include "..\audio_libs\circle_buf.h"
#include "..\audio_libs\echo_effect.h"
#include "..\audio_libs\auGaincom.h"
#include "..\audio_libs\aumixcom.h"
#include "..\audio_libs\audio_energy.h"
#include "..\audio_libs\PostProcessCom.h"

#if ECHO_USE_LMS
#include "./audio_record/lms.h"
#endif

#if ECHO_USE_SPEEX
#include "./audio_record/ec/speex/speex_echo.h"
#endif

#if ECHO_USE_AEC
#include "./audio_record/aec.h"
#endif

#if AUDIO_SUPPORT_ECHO
#define RECORD_FROM_THE_END
//#undef  RECORD_FROM_THE_END
#endif

#define AUDIO_REC_MSGQ_SIZE             32          //main task message queue depth
#define AUDIO_REC_DMA_BUF_SIZE          (1024*2)    //dma cache buffer,该值选的不合理，可能会有大约2秒钟的噪音，播放一个按键音可以将其"掩盖"???
#define AUDIO_REC_DMA_BUF_RESAMPLE_SIZE (1024*2)    //dma cache buffer, 必须和AUDIO_REC_DMA_BUF_SIZE 相等
#define AUDIO_REC_USR_BUF_SIZE          (1024*64)//(1024*64)   //user cache buffer
#define AUDIO_REC_VOLUME_DEFAULT        (16)        //volume for record
#define AUDIO_REC_ECHO_BUF_SIZE         (1024*64)    //echo buffer size

#define AUDIO_REC_FIXED_FS				0///是否把录音采样率固定(解决后台音乐模式录音采样率不固定问题)

#define REC_SAMPLE_CNT 1//是否采用实际获得buffer反推sample数



#define AUDIO_PLAY_USER_MAX         2           //audio play device user count max value


#define DEFAULT_PLAY_VOLUME     (15)
#define DEFAULT_REC_VOLUME      (15)

#define AUDIO_MAX_CALLBACK_COUNT (16)


#define DISABLE_OS_TASK_SWITCH()        esKRNL_SchedLock()
#define ENABLE_OS_TASK_SWITCH()         esKRNL_SchedUnlock()

#define AUDIO_DEV_DMA_HALF_INT      (1<<0)      //audio play dma half interrupt
#define AUDIO_DEV_DMA_END_INT       (1<<1)      //audio play dma end interrupt

#define AUDIO_DEV_DMA_HALF_ISR      (1<<0)      //audio play dma half isr flag
#define AUDIO_DEV_DMA_END_ISR       (1<<1)      //audio play dma end isr flag




typedef enum __AUDIO_USR_MSG_TYPE
{
	AUDIO_USR_MSG_NONE = 0,     //none message

	AUDIO_USR_MSG_START,        //user start audio device
	AUDIO_USR_MSG_STOP,         //user stop audio device
	AUDIO_USR_MSG_PAUS,         //user pause audio device
	AUDIO_USR_MSG_CONTI,        //user continue device

	AUDIO_USR_MSG_FLUSH_BUF,    //user flush audio data in buffer
	AUDIO_USR_MSG_SWITCH_IF,        //switch audio hardware interface
	AUDIO_USR_MSG_SWITCH_IF_DONE,   //switch audio hardware interface done
	AUDIO_USR_MSG_ADJUST_VOLUME,    //adjust audio device volume
	AUDIO_USR_MSG_RESTORE_FS,       //restore sample rate

	AUDIO_USR_MSG_SET_CHAN_STEREO,  //set audio channel mode to stereo
	AUDIO_USR_MSG_SET_CHAN_LEFT,    //set audio channel mode to left
	AUDIO_USR_MSG_SET_CHAN_RIGHT,   //set audio channel mode to right
	AUDIO_USR_MSG_GET_CHAN_MODE,    //get current audio channel mode
	AUDIO_USR_MSG_PLAY_AUX_WAV_FILE,//set aux wav file for play,
	AUDIO_USR_MSG_PAUSE_PROC,             //for test
	AUDIO_USR_MSG_FORCE_STOP,

	AUDIO_USR_MSG_

} __audio_usr_msg_type_t;


typedef enum __AUDIO_DEV_DMA_STAT
{
	AUDIO_DEV_DMA_IDLE = 0,
	AUDIO_DEV_DMA_RUN,

	AUDIO_DEV_DMA_

} __audio_dev_dma_stat_t;

typedef enum __AUDIO_DEV_DMA_WORKMODE
{
	DMA_WORKMODE_NONE = 0,
	DMA_WORKMODE_UNLOOP,
	DMA_WORKMODE_LOOP,

	DMA_WORKMODE_

} __audio_dev_dma_workmode_t;

typedef enum __AUDIO_DEV_STAT
{
	AUDIO_DEV_STAT_IDLE = 0,
	AUDIO_DEV_STAT_RUN,
	AUDIO_DEV_STAT_PAUS,

	AUDIO_DEV_STAT_

} __audio_dev_stat_t;


typedef struct __AUDIO_DEV_DMA_PARA
{
	__u32           hDma;           //dma handle, request from dma driver
	__hdle          hDramUsrHdl;    //dram user handle, for access dram
	//__u32           uDmaIntNo;      //dma interrupt number
	__u8            status;         //dma status
	__u8            uWorkMode;      //dma work mode, loop or unloop
	__u8*           pBuf;          //dma cache
	__u32           uBufSize;       //dma cache size

	__u8            *next_data;     //next transfer buffer
	__u32           next_data_size; //next transfer data size

} __audio_dev_dma_para_t;



typedef struct __AUDIO_DRV
{
	__u32       mod_id;//first field must be a mod id to be a Melis module
	__u32       used;
	__u32       boardver;
	__u32       devIF;//CODEC/IIS/SPDIF
	__s32       rawdata_used;     //audio spidf模式下，RAWDATA是否有被使用过

	__u32       playvolume;
	__u32       recvolume;

	__u8        device_flag;
	__u8        hw_init_flag;

	__hdle      ctrl_dev_hdl;
	__hdle      play_dev_hdl;
	__hdle      play0_dev_hdl;
	__hdle      rec_dev_hdl;
	__hdle      fm_dev_hdl;

	audio_callback  audio_ctrl_callback[AUDIO_MAX_CALLBACK_COUNT];

	__dev_devop_t   ctrl_dev_entry;   //HDMI device operation entry
	__dev_devop_t   play_dev_entry;   //audio play device operation entry--Player
	__dev_devop_t   rec_dev_entry;    //audio recored device operation entry--Recorder
	__dev_devop_t   fm_dev_entry;     //FM device operation entry

	__u8        recUsrMode;

	__krnl_event_t      *pSemPlayRec;//包含echo功能的一些参数，play task、rec task

	//////////////for echo cancelation
	//    __u8*               pref_buf;//消除回音buffer
	//    __u32               ref_buf_size;
	__audio_dev_buf_manager_t   audio_ec_playback_buf;//存放已经或正在播放的数据(已经从循环buffer读取出来的)

	//0<=audio_ec_playback_offset<audio_ec_playback_threadhold < audio_ec_playback_alloc_size
	//典型:0<=1<3<5

	__s32               audio_ec_playback_alloc_size;//该值是AUDIO_REC_DMA_BUF_SIZE的整数倍
	__s32               audio_ec_playback_threadhold;//该值是AUDIO_REC_DMA_BUF_SIZE的整数倍或0倍
	__s32               audio_ec_playback_offset;//该值是AUDIO_REC_DMA_BUF_SIZE/2的整数倍或0
	__s32				audio_ec_begin_flag;//当ec playback的数据大于audio_ec_playback_threadhold倍时，开始做echo cancelation
	__u8*               audio_ec_echo_buf;
	__s32               audio_ec_echo_buf_size;//该值是AUDIO_REC_DMA_BUF_SIZE

#if DO_ECHO_NO_DELAY
	__u8*               audio_ec_echo_buf2;
	__s32               audio_ec_echo_buf_size2;//该值是AUDIO_REC_DMA_BUF_SIZE
#endif

#if ECHO_USE_LMS
	__u8*               audio_ec_echo_buf_lms2;
	__s32               audio_ec_echo_buf_lms2_size;//该值是WORDER*sizeof(__u16)*2
	__s32				audio_ec_echo_buf_lms2_flag;//代表该buffer数据是否有效
#endif
	//__u8*               audio_ec_input_buf;
	//__s32               audio_ec_input_buf_size;
	__u8*               audio_ec_output_buf;
	__s32               audio_ec_output_buf_size;//该值是AUDIO_REC_DMA_BUF_SIZE

	__s32				audio_ec_en_flag;
	__s32       mute_flag;//0: not mute, 1:mute default 0, avoid output any data when mute

#if ECHO_USE_SPEEX
	__s32               audio_ec_frame_size;//ec sample size//AUDIO_REC_DMA_BUF_SIZE/sizeof(__u16)/chn
	__s32               audio_ec_filter_length;//ec tail length//d/340*fs/3  0.5/340*48000/3=21
	SpeexEchoState*     echo_state;//speex echo obj ptr
#endif

	__s32               echo_enable_output;//是否允许混响输出
	__s32               record_enable_echo;//是否允许录音时带混响效果
	__s32               audio_dv_mode;

#if (CODEC_IIS_BOTH_OUTPUT==1)
	__u16               rec_out_flag; //aux=0:录音只录，不输出  aux=1:录音录的时也输出
	__u8               rec_out_mod; //aux=0:只输出DAC  1:只输出i2s  2:dac+i2s
	__u8               rec_mod;//0:默认回写到MIC的 pre_buf 供ginkgo录音  1:不需要回写到MIC的pre_Buf
#endif

}__drv_audio_t;

#define MAX_ECHOS 16

typedef struct __AUDIO_REC_DEV
{

	__u32               mod_id;

	__u8                main_task_prio; //audio rec device main task priority
	__u8                status;         //audio rec device current status

	__u8                mode;           //type of record source, fm/mic/line-in
	__u8                volume;         //audio rec device current volume
	__u8                para_sta;       //记录audio rec的时候是否已经有参数

	__s8                isr_flag;       //isr wakeup audio rec device flag

	__audio_dev_para_t          fmt;    //audio rec device audio format
	__audio_dev_buf_manager_t   buf;    //audio rec device data cache
#ifdef RECORD_FROM_THE_END
	__audio_dev_buf_manager_t   pre_buf;    //audio rec device data cache
#endif
	__audio_dev_dma_para_t      dma;    //audio rec device dma parameter
	__u32                       pcm_cnt;//pcm counter
	__u32                       cutPcmCnt;//back up cleared sample count

	__krnl_event_t      *pSemProc;      //semaphor for wake up audio rec main task
	__krnl_event_t      *msg;           //message from user to audio rec main task
	__krnl_event_t      *pSemIfChange;  //semaphore for protect hardware interface change
	__krnl_event_t      *pSemDram;      //semaphor for proctect dram access

	__s32               support_echo;
	__audio_dev_buf_manager_t   echo_buf;
	__u32				echo_buf_size;
	audio_echo_effect           nEchoEffect;
	__s32                   true_status;//当前的真实状态
	__s32               auto_clean_buf;
	__s32               rec_gain;//(-20, 20)

	__u8*               prec_resample_buf;//录音重采样buffer大小
	__u32               rec_resample_buf_size;
	__u32               echo_delay_num;
	__u32               echo_delay_time;
	__s32               echo_switch_delay_num;
	int					echo_delay[MAX_ECHOS], echo_decay[MAX_ECHOS];//延时时间和混响值

   //////eq
	short       		echo_UserEQ[10];
   __s32       			echo_UserEQ_enable;
   char*				pbuf_EQ;//AUDIO_REC_DMA_BUF_SIZE/2
   __s32	    		eq_buf_size;//AUDIO_REC_DMA_BUF_SIZE/2
   //
	__s32               echo_pitch_mode;
	__s32               echo_pitch_level;

	__audio_dev_buf_manager_t   aux_buf;//存放掌声
	__u32				aux_buf_size;
#if AUDIO_REC_FIXED_FS
	__s32				fixed_fs;
	__s32 				fixed_bps;
	__s32 				fixed_chn;
	__u8*               prec_fixed_resample_buf;//录音重采样buffer大小
	__u32               rec_fixed_resample_buf_size;
#endif

	__s32               audio_rec_enable_low_pass;//是否打开低通滤波
	__s32 low_pass_init;
	__s32 low_pass_fs;//记录当前fs

}__audio_rec_dev_t;


typedef struct __AUDIO_PLAY_DEV_USR
{
	__s8                        usrId;  //[0, AUDIO_PLAY_USER_MAX), -1 is invalid
	__s8                        used;   //used or not
	__u8                        mode;   //master or slave
	__u8                        status; //idle/running/pause
	__u8                        playDataEnd;//is all data is written to the buffer
	__u32                       spdif_true_chn2;//查看，当前的SPDIF是否确实是双声道， 0：假，单声道转化而来  1：真，确实是双声道
	__u32                       rawdata;//当前的SPDIF输出是否是RWDATA的标志,RWDATA播放模式，即播放数据是不解码直接输出
	__s32                       enlarge;//parameter for enlarge user audio volume
	__audio_dev_para_t          src_fmt;//audio format from user
	__audio_dev_para_t          dst_fmt;//audio format for play back
	__audio_dev_buf_manager_t   buf;    //audio play device data cache
	__u32                       pcm_cnt;//pcm counter

} __audio_play_dev_usr_t;


typedef struct __AUDIO_PLAY_DEV
{
	__u32               devFileId;

	__u8                playMainTaskPrio; //audio play device main task priority
	//__u8                status;         //audio play device current status
	__u8                usrCnt;        //audio play device user count,[0, AUDIO_PLAY_USER_MAX]
	__s8                masterUsrId;   //[0, AUDIO_PLAY_USER_MAX), -1 is invalid
	__s8                activeUsrId;   //[0, AUDIO_PLAY_USER_MAX), -1 is invalid

	__s8                usr_flag;       //user wakeup audio play device flag
	__s8                isr_flag;       //isr wakeup audio play device flag

	__u32               cur_pcm_cnt;    //size of pcm counter that current is sending
	__u32               stuf_pcm_cnt;   //stuffing pcm counter
	__s32               hangup_flag;    //audio play device hangup flag;
	__s32               channel_mode;   //audio play device channel mode, left/right/stereo

	__audio_play_dev_usr_t      usr[AUDIO_PLAY_USER_MAX];
										//audio play device users
	__audio_dev_dma_para_t      dma;    //audio play device dma parameter
#if(CODEC_IIS_BOTH_OUTPUT==1)
#if(CODEC_IIS_TEST==1)

	__audio_dev_dma_para_t		dma1;	//audio play device(iis) dma parameter
#endif
#endif
	//ES_FILE             *pExtIIsDev;    //extern IIS device handle
	__krnl_event_t      *pSemProc;      //semaphore for wake up audio play main task
	__krnl_event_t      *msg;           //message from user to audio play main task
	__krnl_event_t      *pSemDram;      //semaphore for protect dram access

	__krnl_event_t      *pSemIfChange;  //semaphore for protect hardware interface change

	__u8                *pResampleBuf;  //buffer cache resample data

	__s32               switch_usr_flag;//仅仅给rec task查询和设置使用
	__s32               stop_store_record_data_flag;//是否暂停保存录音数据，用于audio play在临界状态下，暂停保存录音数据的标志
	__u8*               audio_rec_mix_buf;
	__s32               audio_rec_mix_buf_size;

	/////////////////////////
#if AUDIO_SUPPORT_AUX_WAV_FILE
	__audio_dev_buf_manager_t aux_wav_buf;//addition play wav buf
	__krnl_event_t      *aux_wav_sem;
#endif
/////////////////////////

//#if AUDIO_PLAY_GAIN_CTRL
	__s32               audio_play_gain;
//#endif

	__s32               audio_channel_mode;//

#ifdef RECORD_FROM_THE_END
	__s32               record_back_flag;//录音在播放时才录，增加MIC与本地解码混录的要求
#endif

}__audio_play_dev_t;




extern __drv_audio_t*   g_drvAudio ;

#if 1
#define ECHO_PLAYREC_SEM_PEND\
	{\
		__u8  err;\
		if(g_drvAudio->pSemPlayRec)\
		{\
			esKRNL_SemPend(g_drvAudio->pSemPlayRec, 0, &err);\
		}\
	}

#define ECHO_PLAYREC_SEM_POST\
		{\
			if(g_drvAudio->pSemPlayRec)\
			{\
				esKRNL_SemPost(g_drvAudio->pSemPlayRec);\
			}\
		}
#else

#define ECHO_PLAYREC_SEM_PEND
#define ECHO_PLAYREC_SEM_POST


#endif


#if 1
#define AUX_WAV_SEM_PEND\
	{\
		__u8  err;\
		if(pPlayDev->aux_wav_sem)\
		{\
			esKRNL_SemPend(pPlayDev->aux_wav_sem, 0, &err);\
		}\
	}

#define AUX_WAV_SEM_POST\
		{\
			if(pPlayDev->aux_wav_sem)\
			{\
				esKRNL_SemPost(pPlayDev->aux_wav_sem);\
			}\
		}
#else

#define ECHO_PLAYREC_SEM_PEND
#define ECHO_PLAYREC_SEM_POST


#endif

#if AUDIO_SUPPORT_ECHO
extern __audio_play_dev_t      *pPlayDev;
#endif

#endif //#ifndef _DRV_AUDIO_I_H_


