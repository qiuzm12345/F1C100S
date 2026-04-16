/*
********************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*
*                                     (c) Copyright 2008-2009, Kevin China
*                                             				All Rights Reserved
*
* File    : adda.h
* By      : Sam.Wu
* Version : V1.00
* Date    : 2010/12/12 15:08 
* Description :  
* Update   :  date      author      version     notes    
********************************************************************************
*/
#ifndef _AUDIO_ADDA_H_
#define _AUDIO_ADDA_H_


extern __s32 ADDA_MInit(void);
extern __s32 ADDA_MExit(void);
extern __s32 ADDA_MEnable(__u32 uDevType);
extern __s32 ADDA_MDisable(__u32 uDevType);
extern __s32 ADDA_MStart(__u32 uDevType, __s32 *cb, __u32 start_mode);
extern __s32 ADDA_MStop(__u32 uDevType);
extern __s32 ADDA_MPause(__u32 uDevType, __s32 nMode);
extern __s32 ADDA_MContinue(__u32 uDevType);
extern __s32 ADDA_MSetVolume(__u32 uDevType, __s32 nVolume);
extern __s32 ADDA_MGetVolume(__u32 uDevType);
extern __s32 ADDA_MSetSampWidth(__u32 uDevType, __u32 nSampWidth);
extern __s32 ADDA_MGetSampWidth(__u32 uDevType);
extern __s32 ADDA_MSetSampRate(__u32 uDevType, __s32 nSampRate);
extern __s32 ADDA_MGetSampRate(__u32 uDevType);
extern __s32 ADDA_MSetChannel(__u32 uDevType, __u32 nChnCnt);
extern __s32 ADDA_MGetChannel(__u32 uDevType);
extern __s32 ADDA_MGetSampleCnt(__u32 uDevType);
extern __s32 ADDA_MSetSampleCnt(__u32 uDevType, __u32 nCnt);
extern __s32 ADDA_MSetRecSource(bsp_adda_rec_source_e source);
extern bsp_adda_rec_source_e ADDA_MGetRecSource(void);

extern __s32 ADDA_MSetRecSourceGain(__s32 SourceGain);
extern __s32 ADDA_MSetRecAdcGain(__s32 AdcGain);
extern __s32 ADDA_MSetRecIfPlayBack(bsp_adda_rec_ifplayback_e IfPlayBack);

extern __s32 ADDA_MGetDmaCfg(__u32 uDevType);
extern __s32 ADDA_MGetFifoAddr(__u32 uDevType);
extern __s32 ADDA_MEnterStandby(void);
extern __s32 ADDA_MExitStandby(void);

extern __s32 ADDA_MSetRecMode(__u32 uDevType, __u32 RecMode);
extern __s32 ADDA_MGetRecMode(__u32 uDevType);
extern __s32 ADDA_MSetRecPlayMode(__u32 uDevType, __u32 ifplay);


extern __s32 ADDA_set_sw_volume_max_value(const __u32 swVolMax);
extern __u32 ADDA_get_sw_volume_max_value(void);

extern __s32 ADDA_set_play_hw_Pa_volume_max_value(const __u32 hwPaVolMax);
extern __u32 ADDA_get_play_hw_Pa_volume_max_value(void);

extern __s32 ADDA_set_user_volume_map(__u32 *map_arry);


#endif //#ifndef _AUDIO_ADDA_H_
