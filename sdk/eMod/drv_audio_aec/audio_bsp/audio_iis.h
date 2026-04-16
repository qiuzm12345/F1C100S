/*
*********************************************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*                                             audio driver Module
*
*                                    (c) Copyright 2008-2009, kevin China
*                                             All Rights Reserved
*
* File    : audio_iis.h
* By      : kevin
* Version : V1.0
* Date    : 2009-4-5 8:45
*********************************************************************************************************
*/
#ifndef _AUDIO_IIS_H_
#define _AUDIO_IIS_H_

#define ENABLE_IIS_MODULE           (1)



extern __s32 IIS_MInit(void);
extern __s32 IIS_MExit(void);
extern __s32 IIS_MEnable(__u32 uDevType);
extern __s32 IIS_MDisable(__u32 uDevType);
extern __s32 IIS_MStart(__u32 uDevType, __s32 *cb, __u32 start_mode);
extern __s32 IIS_MStop(__u32 uDevType);
extern __s32 IIS_MPause(__u32 uDevType, __s32 nMode);
extern __s32 IIS_MContinue(__u32 uDevType);

extern __s32 IIS_MSetVolume(__u32 uDevType, __s32 nVolume);
extern __s32 IIS_MGetVolume(__u32 uDevType);

extern __s32 IIS_MSetSampWidth(__u32 uDevType, __u32 nSampWidth);
extern __s32 IIS_MGetSampWidth(__u32 uDevType);

extern __s32 IIS_MSetSampRate(__u32 uDevType, __s32 nSampRate);
extern __s32 IIS_MGetSampRate(__u32 uDevType);

extern __s32 IIS_MSetChannel(__u32 uDevType, __u32 nChnCnt);
extern __s32 IIS_MGetChannel(__u32 uDevType);

extern __s32 IIS_MGetSampleCnt(__u32 uDevType);
extern __s32 IIS_MSetSampleCnt(__u32 uDevType, __u32 nCnt);

extern __s32 IIS_MSetRecSource(bsp_adda_rec_source_e source);
extern bsp_adda_rec_source_e IIS_MGetRecSource(void);

extern __s32 IIS_MGetFifoAddr(__u32 uDevType);
extern __s32 IIS_MEnterStandby(void);
extern __s32 IIS_MExitStandby(void);

extern __s32 IIS_MSetRecSourceGain(__u32 uDevType);
extern __s32 IIS_MSetRecAdcGain(void);
extern __s32 IIS_MSetRecIfPlayBack(void);

extern __s32 IIS_MSetRecMode(__u32 uDevType, __u32 RecMode);
extern __s32 IIS_MGetRecMode(__u32 uDevType);
extern __s32 IIS_MSetRecPlayMode(__u32 uDevType, __u32 ifplay);

#endif  /*_AUDIO_IIS_H_*/

