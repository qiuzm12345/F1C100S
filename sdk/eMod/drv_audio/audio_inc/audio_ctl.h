/*
********************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*
*                                     (c) Copyright 2008-2009, Kevin China
*                                             				All Rights Reserved
*
* File    : audio_ctl.h
* By      : Sam.Wu
* Version : V1.00
* Date    : 2010/12/13 8:35 
* Description :  
* Update   :  date      author      version     notes    
********************************************************************************
*/
#ifndef _AUIDO_CTL_H_
#define _AUIDO_CTL_H_

extern __s32  AUDIO_CTRL_MInit(void);
extern __s32  AUDIO_CTRL_MExit(void);
extern __hdle AUDIO_CTRL_MOpen(void * open_arg, __u32 mode);
extern __s32  AUDIO_CTRL_MClose(__hdle hAudio);
extern __u32  AUDIO_CTRL_MRead(void *pdata, __u32 size, __u32 n, __hdle hAudio);
extern __u32  AUDIO_CTRL_MWrite(const void *pdata, __u32 size, __u32 n, __hdle hAudio);
extern __s32  AUDIO_CTRL_MIoctrl(__hdle  hAudio, __u32 cmd, __s32 aux, void *pbuffer);

#endif //#ifndef _AUIDO_CTL_H_

