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
#ifndef __FONT_H__
#define __FONT_H__

#include "os_porting.h"


#define MGPU_CHARS_MAX	96

typedef struct mgpu_font_type_tag
{
	__u32 size;
}mgpu_font_type;

typedef struct mgpu_font_tag
{
	mgpu_pic_type* chars[MGPU_CHARS_MAX];
	__s32		charW;
	__s32		charH;
} mgpu_font, *pmgpu_font;

typedef	pmgpu_font	font_handle;








#endif//__FONT_H__



