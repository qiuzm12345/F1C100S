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
#include "layer.h"

static char *font_strrchr(const char *s, int c)
{
	const char *p = s + eric_strlen(s);
	do {
		if (*p == (char)c)
			return (char *)p;
	} while (--p >= s);
	return NULL;
}

static  __s32 MGPU_GetCharPic(char* script, __s32 index, mgpu_pic_type** ppic)
{
	__s32 cnt = 0;
	char pName[64] = {0};
	char *picName;

	//得到索引
	while(index && (*script) != '\0')
	{
		if( (*script) == '\n' )
			index--;

		script++;
	}
	if( index != 0 )
		return -1;
	
	//得到sound文件名
	while( (*script) != '\r' && (*script) != '\n' && (*script) != '\0' && cnt < 64 )
	{
		pName[cnt++] = (*script);
		script++;
	}
	pName[cnt] = '\0';
	//生成sound
	picName = font_strrchr(pName, ':')+1;

	*ppic = (mgpu_pic_type*)MRES_getResBuf(picName);
	if( *ppic == NULL )
		return -1;
	else
		return 0;
}

font_handle MGPU_CreateFont(char* fName)
{
	int i = 0;
	mgpu_font_type *fontT;
	font_handle handle;

	fontT = (mgpu_font_type*)MRES_getResBuf(fName);
	if( fontT == NULL )
	{
		eric_dbg("MGPU_CreateFont fail fontT == NULL\n");
		return NULL;
	}

	handle = eric_balloc(sizeof(mgpu_font));
	if( handle == NULL )
	{
		eric_dbg("MGPU_CreateFont alloc fail\n");
		MRES_freeResBuf(fontT);
		return NULL;
	}
	eric_memset(handle, 0, sizeof(mgpu_font));

	for( i = 0; i < MGPU_CHARS_MAX; i++ )
	{
		if( 0 == MGPU_GetCharPic((char*)((__u8*)fontT+sizeof(mgpu_font_type)), i, &handle->chars[i] ) )
		{
			if( handle->charW < handle->chars[i]->width )
				handle->charW = handle->chars[i]->width;
			if( handle->charH < handle->chars[i]->height )
				handle->charH = handle->chars[i]->height;
		}
	}
	MRES_freeResBuf(fontT);

	return handle;
}

void MGPU_DestoryFont(font_handle handle)
{
	int i = 0;
	if( handle != NULL )
	{
		for( i = 0; i < MGPU_CHARS_MAX; i++ )
		{
			if( handle->chars[i] )
				MRES_freeResBuf(handle->chars[i]);
		}
		eric_bfree(handle, sizeof(mgpu_font));
		handle = NULL;
	}
}

void MGPU_StringDraw2Layer(layer_handle handleLayer, font_handle handle, char* str, os_rect rest, OS_ALIGNED flag)
{
	__s32 strWidth = 0;
	char *strTemp = NULL;

	if( str == NULL || handleLayer == NULL )
	{
		return;
	}

	if( handle == NULL )
	{
		eric_dbg("You need create font!\n");
		return;
	}

	strTemp = str;
	while(*str != '\0')
	{
		if( handle->chars[(*str)-32] )
		{
			strWidth += handle->chars[(*str)-32]->width;
		}
		else
		{
			strWidth += handle->charW;
		}
		str++;
	}
	if( flag == CENTER_ALIGNED )
	{
		rest.x += (rest.width/2 - strWidth/2);
		rest.y += (rest.height/2 - handle->charH/2);
	}
	else if( flag == RIGHT_ALIGNED )
	{
		rest.x += (rest.width - strWidth);
	}

	str = strTemp;
	while(*str != '\0')
	{
		if( handle->chars[(*str)-32] )
		{
			MGPU_Mixing_Cpy(handleLayer->lBuf, rest.x, rest.y, handleLayer->lWidth, handleLayer->lHeight,
								(__u32*)((__u8*)handle->chars[(*str)-32]+sizeof(mgpu_pic_type)), handle->chars[(*str)-32]->width, handle->chars[(*str)-32]->height, 0, 0,
								handle->chars[(*str)-32]->width, handle->chars[(*str)-32]->height);

			rest.x += handle->chars[(*str)-32]->width;
		}
		else
		{
			rest.x += handle->charW;
		}
		str++;
	}

	MGPU_NeedRender();
}







