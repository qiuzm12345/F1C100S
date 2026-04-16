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
#ifndef __SPRITE_H__
#define __SPRITE_H__

#include "os_porting.h"

typedef struct mgpu_pic_type_tag
{
	__u32 size;
	__s32 bit;	//argb 32bit
	__s32 width;
	__s32 height;
}mgpu_pic_type;

typedef struct mgpu_sprite_tag
{
	void* sLayer;

	__u32 *sBuf;
	__s32 sWidth;
	__s32 sHeight;
	
	__s32 able;
	__s32 clone;

	__s32 layerX;//图层的坐标
	__s32 layerY;//图层的坐标
	__s32 srcX;//原图的坐标
	__s32 srcY;//原图的坐标
	__s32 showW;//显示的宽
	__s32 showH;//显示的高

} mgpu_sprite, *pmgpu_sprite;


typedef	pmgpu_sprite	sprite_handle;







#endif//__SPRITE_H__

