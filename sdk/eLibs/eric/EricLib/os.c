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
#include "os.h"
#include "eric_interface.h"



static __u32  os_tick = 0;
static __u32  os_hz = 0;



void OS_SetHZ(__u32 hz)
{
	os_hz = hz;
}

__u32 OS_GetHZ(void)
{
	return os_hz;
}

void OS_AddTick(void)
{
	os_tick++;
}

__u32 OS_GetTick(void)
{
	return os_tick;
}

__u32 OS_Getms(void)
{
	return ERIC_GetMS();
}







