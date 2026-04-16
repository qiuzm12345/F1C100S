/*
*********************************************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*                                             audio driver Module
*
*                                    (c) Copyright 2008-2009, kevin China
*                                             All Rights Reserved
*
* File    : audio_ctrl_i.h
* By      : kevin
* Version : V1.0
* Date    : 2009-4-7 14:47
*********************************************************************************************************
*/
#ifndef  _AUDIO_CTRL_I_H_
#define  _AUDIO_CTRL_I_H_

#include "drv_audio_i.h"

typedef struct __AUDIO_CTRL_DEV
{
    __u32               mod_id;     //设备模块id
    __u32               usr_cnt;    //用户数
    __u32               interface;  //设备接口类型

}__audio_ctrl_dev_t;


#endif  /*_AUDIO_CTRL_I_H_*/
