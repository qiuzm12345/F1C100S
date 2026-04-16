/*
********************************************************************************
*                                                    Melis
*                                    the Easy Portable/Player Develop Kits
*
*                                     (c) Copyright 2008-2009, Kevin China
*                                             				All Rights Reserved
*
* File    : audio_spdif.h
* By      : Sam.Wu
* Version : V1.00
* Date    : 2011/3/7 9:57 
* Description :  
* Update   :  date      author      version     notes    
********************************************************************************
*/
#ifndef _AUDIO_SPDIF_H_
#define _AUDIO_SPDIF_H_



extern __s32 SPDIF_MInit(void);
extern __s32 SPDIF_MExit(void);
extern __s32 SPDIF_MEnable(__u32 uDevType);
extern __s32 SPDIF_MDisable(__u32 uDevType);
extern __s32 SPDIF_MStart(__u32 uDevType, __s32 *cb, __u32 start_mode);
extern __s32 SPDIF_MStop(__u32 uDevType);
extern __s32 SPDIF_MPause(__u32 uDevType, __s32 nMode);
extern __s32 SPDIF_MContinue(__u32 uDevType);

extern __s32 SPDIF_MSetVolume(__u32 uDevType, __s32 nVolume);
extern __s32 SPDIF_MGetVolume(__u32 uDevType);

extern __s32 SPDIF_MSetSampWidth(__u32 uDevType, __u32 nSampWidth);
extern __s32 SPDIF_MGetSampWidth(__u32 uDevType);

extern __s32 SPDIF_MSetSampRate(__u32 uDevType, __s32 nSampRate);
extern __s32 SPDIF_MGetSampRate(__u32 uDevType);


extern __s32 SPDIF_MSetChannel(__u32 uDevType, __u32 nChnCnt);
extern __s32 SPDIF_MGetChannel(__u32 uDevType);

extern __s32 SPDIF_MGetSampleCnt(__u32 uDevType);
extern __s32 SPDIF_MSetSampleCnt(__u32 uDevType, __u32 nCnt);


extern __s32 SPDIF_MSetRecSource(bsp_adda_rec_source_e source);
extern bsp_adda_rec_source_e SPDIF_MGetRecSource(void);


extern  __s32 SPDIF_MSetRecSourceGain(__s32 SourceGain);
extern  __s32 SPDIF_MSetRecAdcGain(__s32 AdcGain);
extern  __s32 SPDIF_MSetRecIfPlayBack(bsp_adda_rec_ifplayback_e IfPlayBack);


extern __s32 SPDIF_MGetDmaCfg(__u32 uDevType);
extern __s32 SPDIF_MGetFifoAddr(__u32 uDevType);
extern __s32 SPDIF_MEnterStandby(void);
extern __s32 SPDIF_MExitStandby(void);

extern __s32 SPDIF_MSetRecMode(__u32 uDevType, __u32 RecMode);
extern __s32 SPDIF_MGetRecMode(__u32 uDevType);
extern __s32 SPDIF_MSetRecPlayMode(__u32 uDevType, __u32 ifplay);

#endif //#ifndef _AUDIO_SPDIF_H_
