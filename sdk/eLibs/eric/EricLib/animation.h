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
#ifndef __ANIMATION_H__
#define __ANIMATION_H__

#include "os_porting.h"
#include "sprite.h"
#include "sound.h"

#define MGPU_ANIM_MAX	24

typedef struct mgpu_anim_type_tag
{
	__u32 size;
	__s32 type;//0 script, 1 gif
	__s32 frames;
	__s32 width;
	__s32 height;
}mgpu_anim_type;

typedef struct mgpu_anim_tag
{
	sound_handle  sounds[MGPU_ANIM_MAX];
	sprite_handle sprites[MGPU_ANIM_MAX];
	__s32		spritesTime[MGPU_ANIM_MAX];
	os_point	spritesPt[MGPU_ANIM_MAX];
	__s32		animTime;
	__s32		spritesNum;

	__s32		curIndex;
	__s32		curTime;

	void*		resBuf;
}mgpu_anim, *pmgpu_anim;


typedef	pmgpu_anim	anim_handle;



#endif//__ANIMATION_H__













