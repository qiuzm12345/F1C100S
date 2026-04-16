/*
********************************************************************************
*                                ERIC MODULE
*
*                (c) Copyright 2017-2020, All winners Co,Ld.
*                        All Right Reserved
*
* Author		:  Kingvan
* Date			:  2017/01/20
* Description	:  eric for game
* History:
*		<time> 			<author>	 <version >		<desc>
*	   2017.01.20		Kingvan			1.0			build this file
*
********************************************************************************
*/
#ifndef __MIXING_H__
#define __MIXING_H__


#include "os_porting.h"



//void MGPU_Mixing(__s32 destNULL, __u32* destBuf, __s32 destShowX, __s32 destShowY, __s32 destW, __s32 destH, __u32* srcBuf, __s32 srcW, __s32 srcH, __s32 srcShowX, __s32 srcShowY, __s32 srcShowW, __s32 srcShowH);


void MGPU_Mixing_Loop(__u32* destBuf, __s32 destShowX, __s32 destShowY, __s32 destW, __s32 destH, __u32* srcBuf, __s32 srcW, __s32 srcH, __s32 srcShowX, __s32 srcShowY, __s32 srcShowW, __s32 srcShowH);

void MGPU_Mixing_NoLoop(__u32* destBuf, __s32 destShowX, __s32 destShowY, __s32 destW, __s32 destH, __u32* srcBuf, __s32 srcW, __s32 srcH, __s32 srcShowX, __s32 srcShowY, __s32 srcShowW, __s32 srcShowH);

void MGPU_Mixing_Loop_Blend(__u32* destBuf, __s32 destShowX, __s32 destShowY, __s32 destW, __s32 destH, __u32* srcBuf, __s32 srcW, __s32 srcH, __s32 srcShowX, __s32 srcShowY, __s32 srcShowW, __s32 srcShowH);

void MGPU_Mixing_NoLoop_Blend(__u32* destBuf, __s32 destShowX, __s32 destShowY, __s32 destW, __s32 destH, __u32* srcBuf, __s32 srcW, __s32 srcH, __s32 srcShowX, __s32 srcShowY, __s32 srcShowW, __s32 srcShowH);

void MGPU_Mixing_Cpy(__u32* destBuf, __s32 destShowX, __s32 destShowY, __s32 destW, __s32 destH, __u32* srcBuf, __s32 srcW, __s32 srcH, __s32 srcShowX, __s32 srcShowY, __s32 srcShowW, __s32 srcShowH);

#endif//__MIXING_H__







