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
#ifndef __SOUND_H__
#define __SOUND_H__

#include "os_porting.h"

#define MSPU_SOUND_MAX		16

typedef struct mspu_sound_type_tag
{
	__u32 size;
}mspu_sound_type;

typedef struct mspu_sound_tag
{
	__s16 *sBuf;
	__u32 size;

	__s32 clone;
	__s32 loop;

	__u32 play;
	__u32 curIndex;

	__u32 play_temp;
	__u32 curIndex_temp;

} mspu_sound, *pmspu_sound;


typedef	pmspu_sound	sound_handle;


typedef struct mspu_tag
{
	sound_handle sounds[MSPU_SOUND_MAX];
	__s32 num;

}mspu, *pmspu;

#endif//__SOUND_H__






