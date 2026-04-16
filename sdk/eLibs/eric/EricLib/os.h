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
#ifndef __OS_H__
#define __OS_H__


#include "os_porting.h"







extern void OS_SetHZ(__u32 hz);
extern __u32 OS_GetHZ(void);
extern void OS_AddTick(void);
extern __u32 OS_GetTick(void);
extern __u32 OS_Getms(void);









#endif//__OS_H__







