/*
********************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*
*                                     (c) Copyright 2008-2009, Kevin China
*                                             				All Rights Reserved
*
* File    : audio_paly.h
* By      : Sam.Wu
* Version : V1.00
* Date    : 2010/12/13 8:31 
* Description :  
* Update   :  date      author      version     notes    
********************************************************************************
*/
#ifndef _AUDIO_PLAY_H_
#define _AUDIO_PLAY_H_

extern __s32  AUDIO_PLAY_MInit(void);
extern __s32  AUDIO_PLAY_MExit(void);
extern __hdle AUDIO_PLAY_MOpen(void * open_arg, __u32 mode);
extern __s32  AUDIO_PLAY_MClose(__hdle hAudio);
extern __u32  AUDIO_PLAY_MRead(void *pdata, __u32 size, __u32 n, __hdle hAudio);
extern __u32  AUDIO_PLAY_MWrite(const void *pdata, __u32 size, __u32 n, __hdle hAudio);
extern __s32  AUDIO_PLAY_MIoctrl(__hdle  hAudio, __u32 cmd, __s32 aux, void *pbuffer);
extern __s32  AUDIO_PLAY_SendMsg(void *msg);

#endif //#ifndef _AUDIO_PLAY_H_

