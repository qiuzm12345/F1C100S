/*
*********************************************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*                                             audio driver Module
*
*                                    (c) Copyright 2008-2009, kevin China
*                                             All Rights Reserved
*
* File    : audio_rec_i.h
* By      : kevin
* Version : V1.0
* Date    : 2009-4-3 20:22
*********************************************************************************************************
*/
#ifndef  _AUDIO_REC_I_H_
#define  _AUDIO_REC_I_H_

#include "drv_audio_i.h"
#include "..\audio_libs\circle_buf.h"

#define AUDIO_REC_MSGQ_SIZE         32          //main task message queue depth
#define AUDIO_REC_DMA_BUF_SIZE      (1024*4)    //dma cache buffer
#define AUDIO_REC_USR_BUF_SIZE      (1024*64)//(1024*64)   //user cache buffer
#define AUDIO_REC_VOLUME_DEFAULT    (16)        //volume for record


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
    __audio_dev_dma_para_t      dma;    //audio rec device dma parameter
    __u32                       pcm_cnt;//pcm counter
    __u32                       cutPcmCnt;//back up cleared sample count

    __krnl_event_t      *pSemProc;      //semaphor for wake up audio rec main task
    __krnl_event_t      *msg;           //message from user to audio rec main task
    __krnl_event_t      *pSemIfChange;  //semaphore for protect hardware interface change
    __krnl_event_t      *pSemDram;      //semaphor for proctect dram access

}__audio_rec_dev_t;


extern __audio_rec_dev_t      *audio_rec_dev;

extern __s32 AudioRecDmaIsr(void);
extern void  audio_rec_task(void *parg);


#endif  /*_AUDIO_REC_I_H_*/

