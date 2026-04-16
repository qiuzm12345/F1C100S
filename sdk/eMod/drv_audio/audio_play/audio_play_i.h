/*
*********************************************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*                                             audio driver Module
*
*                                    (c) Copyright 2008-2009, kevin China
*                                             All Rights Reserved
*
* File    : audio_play_i.h
* By      : kevin
* Version : V1.0
* Date    : 2009-4-3 20:22
*********************************************************************************************************
*/
#ifndef  _AUDIO_PLAY_I_H_
#define  _AUDIO_PLAY_I_H_

#include "drv_audio_i.h"
#include "aud_mix_com.h"
#include "audio_gain.h"
#include "..\audio_libs\circle_buf.h"

//#define	DBUG_AUDIO_PLAY
#define AUDIO_SOUND_MAX             30          //audio play device volume max value
#define AUDIO_PLAY_USER_MAX         2           //audio play device user count max value
#define AUDIO_PLAY_MSGQ_SIZE        32          //main task message queue depth
#define AUDIO_PLAY_DMA_BUF_SIZE     (1024*8)    //dma cache buffer
#define AUDIO_PLAY_USER_BUF_SIZE    (1024*128)   //user cache buffer
#define AUDIO_RESAMPLE_BUF_SIZE     (1024*16)   //audio resample buffer
#define AUDIO_LRBALANCE_BUF_SIZE 	(1024*32)
#define INVALID_PLAY_USR_ID         (-1)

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

    //ES_FILE             *pExtIIsDev;    //extern IIS device handle
    __krnl_event_t      *pSemProc;      //semaphore for wake up audio play main task
    __krnl_event_t      *msg;           //message from user to audio play main task
    __krnl_event_t      *pSemDram;      //semaphore for protect dram access

    __krnl_event_t      *pSemIfChange;  //semaphore for protect hardware interface change

    __u8                *pResampleBuf;  //buffer cache resample data
    __u8				*plrBuf;			

}__audio_play_dev_t;
typedef struct _AudioCodeClk
{
	__hdle hDMACApbClk;
	__hdle hDMACModClk;
	

}AudioCodeClk_t;

extern __audio_play_dev_t      *pPlayDev;

//extern __s32 AudioPlayDmaIsr(void);
extern void  audio_play_main_task(void *parg);

extern __s32 player_dma_half_isr(void* arg);
extern __s32 player_dma_end_isr(void* arg);


#endif  /*_AUDIO_PLAY_I_H_*/

