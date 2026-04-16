/*
*********************************************************************************************************
*                                                    eMOD
*                                   the Easy Portable/Player Operation System
*                                              mod_mmp sub-system
*
*                                     (c) Copyright 2008-2009, Kevin.Z China
*                                              All Rights Reserved
*
* File   : audio_gain_lib.h
* Version: V1.0
* By     : kevin.z
* Date   : 2009-4-28 15:17
*********************************************************************************************************
*/
#ifndef _AUDIO_GAIN_LIB_H_
#define _AUDIO_GAIN_LIB_H_

typedef struct __AUDIO_GAIN_PARA
{
    //input para
    int     preamp;     // -20 -- 20 db
    int     InputChan;  // 1:mono; 2:stereo
    short   *InputPtr;  // input sample buffer
    int     InputLen;   // input sample total bytes

    int     OutputChan; // 0:left channel; 1:right channel; 2:stereo
    short   *OutputPtr; // output sample buffer

} __audio_gain_para_t;


typedef enum __AUDIO_GAIN_CHN_SELECT
{
    AUDIO_GAIN_CHN_LEFT_ONLY    = 0,
    AUDIO_GAIN_CHN_RIGHT_ONLY   = 1,
    AUDIO_GAIN_CHN_STEREO       = 2,
    AUDIO_GAIN_CHN_LEFT_STEREO  = 3,
    AUDIO_GAIN_CHN_RIGHT_STEREO = 4,
    AUDIO_GAIN_CHN_

} __audio_gain_chn_select_t;

int do_AudioGain(__audio_gain_para_t *AGX);

#endif //_AUDIO_GAIN_LIB_H_


