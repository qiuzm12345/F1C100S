/*
********************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*
*                                     (c) Copyright 2008-2009, Kevin China
*                                             				All Rights Reserved
*
* File    : audio_record.h
* By      : Sam.Wu
* Version : V1.00
* Date    : 2010/12/13 8:37 
* Description :  
* Update   :  date      author      version     notes    
********************************************************************************
*/
#ifndef _AUDIO_RECORD_H_
#define _AUDIO_RECORD_H_

extern __s32  AUDIO_REC_MInit(void);
extern __s32  AUDIO_REC_MExit(void);
extern __hdle AUDIO_REC_MOpen(void * open_arg, __u32 mode);
extern __s32  AUDIO_REC_MClose(__hdle hAudio);
extern __u32  AUDIO_REC_MRead(void *pdata, __u32 size, __u32 n, __hdle hAudio);
extern __u32  AUDIO_REC_MWrite(const void *pdata, __u32 size, __u32 n, __hdle hAudio);
extern __s32  AUDIO_REC_MIoctrl(__hdle  hAudio, __u32 cmd, __s32 aux, void *pbuffer);
extern __s32  AUDIO_REC_SendMsg(void *msg);

#endif //#ifndef _AUDIO_RECORD_H_


