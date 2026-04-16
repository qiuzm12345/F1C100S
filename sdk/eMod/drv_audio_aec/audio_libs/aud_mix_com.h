/*
*********************************************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*                                             audio driver Module
*
*                                    (c) Copyright 2008-2009, kevin China
*                                             All Rights Reserved
*
* File    : aud_mix_com.h
* By      : kevin
* Version : V1.0
* Date    : 2009-5-19 10:30
*********************************************************************************************************
*/
#ifndef _AUD_MIX_COM_H_
#define _AUD_MIX_COM_H_

typedef struct __PCM_INFO
{
    //input infor
    __u32       SampleRate;
    __s16       *PCMPtr;
    __u32       PcmLen;
    __u32       Chan;
    __s32       preamp;//-20 -- 20 db

}__pcm_info_t;

typedef struct __AUDIO_MIX_INFO
{
    //input para
    __pcm_info_t        *InputA;
    __pcm_info_t        *InputB;
    __pcm_info_t        *TempBuf;
    __pcm_info_t        *Output;
    __u32               ByPassflag; //0: need mix A+B ==¡·A  1£ºbypass   A==>A

    //output para
    __s16               *MixbufPtr;
    __u32               MixLen;
    __u32               Mixch;

}__audio_mix_info_t;

extern __s32 do_AuMIX(__audio_mix_info_t *AMX);
extern int   AudioResample(__pcm_info_t *Input,__pcm_info_t *Output);

#endif  //_AUD_MIX_COM_H_


