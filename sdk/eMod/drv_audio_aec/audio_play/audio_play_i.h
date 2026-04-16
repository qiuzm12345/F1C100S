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
#include "aumixcom.h"
#include "..\audio_libs\circle_buf.h"
#include "..\audio_libs\echo_effect.h"
#include "..\audio_libs\cedar_malloc.h"



#define AUDIO_SOUND_MAX             30          //audio play device volume max value
#define AUDIO_PLAY_MSGQ_SIZE        32          //main task message queue depth
#define AUDIO_PLAY_DMA_BUF_SIZE     (1024*8)    //dma cache buffer,必须大于等于AUDIO_REC_DMA_BUF_SIZE
#define AUDIO_PLAY_USER_BUF_SIZE    (1024*32)   //user cache buffer
#define AUDIO_RESAMPLE_BUF_SIZE     (1024*16)   //audio resample buffer

#define INVALID_PLAY_USR_ID         (-1)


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

