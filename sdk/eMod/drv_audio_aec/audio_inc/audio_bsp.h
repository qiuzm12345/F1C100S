/*
********************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*
*                                     (c) Copyright 2008-2009, Kevin China
*                                             				All Rights Reserved
*
* File    : audio_bsp.h
* By      : Sam.Wu
* Version : V1.00
* Date    : 2010/12/12 16:05 
* Description :  
* Update   :  date      author      version     notes    
********************************************************************************
*/
#ifndef _AUDIO_BSP_H_
#define _AUDIO_BSP_H_

extern __s32 AUDIO_PHY_Init(void);
extern __s32 AUDIO_PHY_Exit(void);
extern __s32 AUDIO_PHY_Open(__u32 uDevType);
extern __s32 AUDIO_PHY_Close(__u32 uDevType);
extern __s32 AUDIO_PHY_Start(__u32 uDevType, audio_callback  *cb, __u32 start_mode);
extern __s32 AUDIO_PHY_Stop(__u32 uDevType);
extern __s32 AUDIO_PHY_Pause(__u32 uDevType, __s32 nMode);
extern __s32 AUDIO_PHY_SetChannel(__u32 uDevType, __u32 nChnCnt);
extern __s32 AUDIO_PHY_SetSampWidth(__u32 uDevType, __u32 nSampWidth);
extern __s32 AUDIO_PHY_SetSampRate(__u32 uDevType, __s32 nSampRate);
extern __s32 AUDIO_PHY_SetVolume(__u32 uDevType, __s32 nVolume);
extern __s32 AUDIO_PHY_GetVolume(__u32 uDevType);
extern __s32 AUDIO_PHY_SetSampleCnt(__u32 uDevType, __u32 nCnt);
extern __u32 AUDIO_PHY_GetSampleCnt(__u32 uDevType);
extern __s32 AUDIO_PHY_SetDma(__u32 uDevType, __u32 hDmaHdl, __s32 bCfg, __u32 uMode);
extern __s32 AUDIO_PHY_StartDma(__u32 uDevType, __u32 hDmaHdl, __u8 *pBuf, __u32 uSize);
extern __s32 AUDIO_PHY_StopDma(__u32 uDevType, __u32 hDmaHdl);
extern __s32 AUDIO_PHY_RestartDma(__u32 uDevType, __u32 hDmaHdl);
//extern __s32 AUDIO_PHY_SwitchInterface(__u32 uIfMod);
extern __s32 AUDIO_PHY_EnterStandby(void);
extern __s32 AUDIO_PHY_ExitStandby(void);

extern __s32 AUDIO_PHY_SetRecMode(__u32 uDevType, __u32 RecMode);
extern __s32 AUDIO_PHY_GetRecMode(__u32 uDevType);
extern __s32 AUDIO_PHY_SetRecPlayMode(__u32 uDevType, __u32 ifplay);


extern __s32 AUDIO_PHY_set_sw_volume_max_value(const __u32 swVolMax);
extern __u32 AUDIO_PHY_get_sw_volume_max_value(void);

extern __s32 AUDIO_PHY_set_play_hw_Pa_volume_max_value(const __u32 hwPaVolMax);
extern __u32 AUDIO_PHY_get_play_hw_Pa_volume_max_value(void);

extern __s32  AUDIO_PHY_set_user_volume_map(__u32* map_arry);

extern __s32 AUDIO_PHY_set_mic_pregain(__s32 pregain);

extern __s32 AUDIO_PHY_mic_pregain_onoff(__s32 onoff);

#endif //#ifndef _AUDIO_BSP_H_


