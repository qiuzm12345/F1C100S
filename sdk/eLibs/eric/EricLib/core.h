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
#ifndef __CORE_H__
#define __CORE_H__


#include "os_porting.h"
#include "eric_interface.h"
#if OS_SYS_PLATFORM == OS_WINDOWS
#include <SDL.h>
#endif

#define ERIC_MSG_NUM	6

typedef struct mcore_msg_t
{
	eric_msg event;
	__u32 ok;
}mcore_msg;

typedef struct mcore_core_t
{
#if OS_SYS_PLATFORM == OS_MELIS
	__u8				thdid;
#elif OS_SYS_PLATFORM == OS_WINDOWS
	SDL_TimerID tID;
	__s32 run;
#endif
	mcore_msg msg[ERIC_MSG_NUM];
	__u32	  msgCnt;

	eric_callback gameMain;

	__s32 scnW;
	__s32 scnH;
	__s32 winW;
	__s32 winH;

}mcore_core, *pmcore_core;



extern __s32 MCORE_CoreInit(eric_callback GameMain, __s32 winDbgFps);
extern void MCORE_CoreUnint(void);
extern void MCORE_CoreKeyDown(__u32 value);
extern void MCORE_CoreKeyUp(__u32 value);
extern void MCORE_CoreTouchDown(__s32 x, __s32 y);
extern void MCORE_CoreTouchMove(__s32 x, __s32 y);
extern void MCORE_CoreTouchUp(__s32 x, __s32 y);
extern void MCORE_CoreSysMsg(ERIC_MSG_SYS_TYPE value);










#endif//__CORE_H__


