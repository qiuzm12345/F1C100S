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
#ifndef __DISPLAY_H__
#define __DISPLAY_H__

#include "os_porting.h"
#if OS_SYS_PLATFORM == OS_WINDOWS
#include <SDL.h>
#endif

typedef struct mde_lcd_t
{
#if OS_SYS_PLATFORM == OS_WINDOWS
	SDL_Surface *screen;
#elif OS_SYS_PLATFORM == OS_MELIS
	ES_FILE* hdis;
	__hdle hlayer;

	__u32* layer_buf[2];
	__s32 bufIndex;

#endif
	__s32 scnW;
	__s32 scnH;
	__s32 winW;
	__s32 winH;

}mde_lcd, *pmde_lcd;


#endif//__DISPLAY_H__














