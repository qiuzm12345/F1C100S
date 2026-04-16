/*
********************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*
*                                     (c) Copyright 2008-2009, Kevin China
*                                             				All Rights Reserved
*
* File    : audio_bsp_i.h
* By      : Sam.Wu
* Version : V1.00
* Date    : 2010/12/12 15:21 
* Description :  common dependent declarations for the this package
* Update   :  date      author      version     notes    
********************************************************************************
*/
#ifndef _AUDIO_BSP_I_H_
#define _AUDIO_BSP_I_H_

#include "drv_audio_i.h"
#include "audio_inc/audio_bsp.h"
//#include "common_inc.h"


typedef struct __AUDIO_PHYSIC_LAYER
{
    //audio device global setting parameter
    __s8                    cur_if_flag;    //current audio inter face,maybe codec, iis ex.
    __u8                    audio_dev_flag; //current opened audio devices flag,
    __u8                    dev_run_flag;   //audio device run flag
    __krnl_event_t          *dev_lock;      //lock for protect device operation

    //iis interface and codec interface parameter


    //audio play device setting parameter
    __u32                   play_volume;    //audio play device volume
    __u32                   play_chncnt;    //audio play device channel count
    __u32                   play_samprate;  //audio play device sample rate
    __u32                   play_sampwidth; //audio play device sample width

    //audio record device setting parameter
    __u32                   rec_volume;     //audio record device volume
    __u32                   rec_chncnt;     //audio record device channel count
    __u32                   rec_samprate;   //audio record device sample rate
    __u32                   rec_sampwidth;  //audio record device sample width

    //fm device setting parameter


  
   
  

    //audio device operation function pointer
    __s32       (*PHY_Init)         (void);
    __s32       (*PHY_Exit)         (void);
    __s32       (*PHY_Enable)       (__u32 uDevType);
    __s32       (*PHY_Disable)      (__u32 uDevType);
    __s32       (*PHY_Start)        (__u32 uDevType, __s32 *cb, __u32 start_mode);
    __s32       (*PHY_Stop)         (__u32 uDevType);
    __s32       (*PHY_Pause)        (__u32 uDevType, __s32 nMode);
    __s32       (*PHY_Continue)     (__u32 uDevType);
    __s32       (*PHY_SetChannel)   (__u32 uDevType, __u32 nChnCnt);
    __s32       (*PHY_GetChannel)   (__u32 uDevType);
    __s32       (*PHY_SetSampWidth) (__u32 uDevType, __u32 nSampWidth);
    __s32       (*PHY_GetSampWidth) (__u32 uDevType);


    
    __s32       (*PHY_SetSampRate)  (__u32 uDevType, __s32 nSampRate);
    __s32       (*PHY_GetSampRate)  (__u32 uDevType);


    
    __s32       (*PHY_SetVolume)    (__u32 uDevType, __s32 nVolume);
    __s32       (*PHY_GetVolume)    (__u32 uDevType);

    
    __s32       (*PHY_SetSampleCnt) (__u32 uDevType, __u32 nCnt);
    __s32       (*PHY_GetSampleCnt) (__u32 uDevType);
    
    __s32       (*PHY_GetFifoAddr)  (__u32 uDevType);
    __s32       (*PHY_GetRecMode)   (__u32 uDevType);
    __s32       (*PHY_SetRecMode)   (__u32 uDevType, __u32 RecMode);
    __s32       (*PHY_SetRecPlayMode)(__u32 uDevType, __u32 ifplay);
    __s32       (*PHY_EnterStandby) (void);
    __s32       (*PHY_ExitStandby)  (void);

    __s32       (*PHY_SetRecSource)  (bsp_adda_rec_source_e source);
    __s32       (*PHY_GetRecSource)  (void);


    __s32       (*PHY_SetRecSourceGain)  (__s32 SourceGain);
    __s32       (*PHY_SetRecAdcGain)     (__s32 AdcGain);    
    __s32       (*PHY_SetRecIfPlayBack)  (bsp_adda_rec_ifplayback_e IfPlayBack);    

    

} __audio_physic_layer_t;


extern __audio_physic_layer_t  *g_pAudioPhyDev;

#endif //#ifndef _AUDIO_BSP_I_H_
