/*
*********************************************************************************************************
*											        ePDK
*						            the Easy Portable/Player Develop Kits
*									           ir key driver
*
*						        (c) Copyright 2006-2007, Steven.ZGJ China
*											All	Rights Reserved
*
* File    : tp_para.h
* By      : Jerry
* Version : V1.00
*********************************************************************************************************
*/
#ifndef  _TP_PARAME_H_
#define  _TP_PARAME_H_

#include "touchpanel_main.h"

extern  __s32 tp_getpara(__s32 *tp_para, __u32 sid);      //读取校准参数
extern  __s32 tp_setpara(__s32 *tp_para);                 //存储校准参数


#endif  /* _TP_PARAME_H_ */
