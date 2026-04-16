/*
********************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*
*                                     (c) Copyright 2008-2009, Kevin China
*                                             				All Rights Reserved
*
* File    : audio_fm.h
* By      : Sam.Wu
* Version : V1.00
* Date    : 2010/12/13 8:38 
* Description :  
* Update   :  date      author      version     notes    
********************************************************************************
*/
#ifndef _AUDIO_FM_H_
#define _AUDIO_FM_H_

extern __hdle AUDIO_FM_MOpen(void * open_arg, __u32 mode);
extern __s32  AUDIO_FM_MClose(__hdle hAudio);
extern __u32  AUDIO_FM_MRead(void *pdata, __u32 size, __u32 n, __hdle hAudio);
extern __u32  AUDIO_FM_MWrite(const void *pdata, __u32 size, __u32 n, __hdle hAudio);
extern __s32  AUDIO_FM_MIoctrl(__hdle  hAudio, __u32 cmd, __s32 aux, void *pbuffer);


#endif //#ifndef _AUDIO_FM_H_


