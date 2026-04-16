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

#if USE_HIPASS
#include "highpass.h"
#endif

extern __audio_rec_dev_t      *audio_rec_dev;

extern __s32 AudioRecDmaIsr(void);
extern void  audio_rec_task(void *parg);


#endif  /*_AUDIO_REC_I_H_*/

