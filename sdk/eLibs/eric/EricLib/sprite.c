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

extern __s32 MGPU_LayerAddSprite(layer_handle handleLayer, sprite_handle handleSprite);
extern void MGPU_LayerRemoveSprite(layer_handle handleLayer, sprite_handle handleSprite);
/**
描述:
	创建精灵
参数:
	char* sName;	//精灵的名字
	__s32 sWidth;	//精灵的内存宽
	__s32 sHeight;	//精灵内存高
	__s32 layerX;	//显示在图层的坐标
	__s32 layerY;	//显示在图层的坐标
	srcRect == NULL //不裁剪
	srcRect->x;		//裁剪原图的坐标
	srcRect->y;		//裁剪原图的坐标
	srcRect->width;	//裁剪显示到图层的宽
	srcRect->height;//裁剪显示到图层的高
返回:
	精灵句柄, NULL表示失败
*/
sprite_handle MGPU_CreateSprite(layer_handle sLayer, char* picNmae, __s32 layerX, __s32 layerY)
{
	mgpu_sprite* handle = NULL;
	mgpu_pic_type *picT;
	__u8* spBuf;

	spBuf = (__u8*)MRES_getResBuf(picNmae);

	if( spBuf == NULL )
	{
		eric_dbg("MGPU_CreateSprite fail spBuf == NULL\n");
		return NULL;
	}
	
	picT = (mgpu_pic_type*)spBuf;
	if( picT->bit != 32 )
	{
		eric_dbg("MGPU_CreateSprite only support argb\n");
		MRES_freeResBuf(spBuf);
		return NULL;
	}

	handle = (mgpu_sprite*)eric_balloc(sizeof(mgpu_sprite));
	if( handle == NULL )
	{
		eric_dbg("MGPU_CreateSprite eric_balloc fail 1\n");
		MRES_freeResBuf(spBuf);
		return NULL;
	}
	eric_memset(handle, 0, sizeof(mgpu_sprite));

	handle->sLayer = (void*)sLayer;
	handle->sWidth = picT->width;
	handle->sHeight = picT->height;
	handle->sBuf = (__u32*)(spBuf+sizeof(mgpu_pic_type));
	handle->layerX = layerX;
	handle->layerY = layerY;
	handle->srcX = 0;
	handle->srcY = 0;
	handle->showW = picT->width;
	handle->showH = picT->height;
	handle->able  = 1;
	handle->clone = 0;

	if( -1 == MGPU_LayerAddSprite(sLayer, handle) )
	{
		eric_dbg("MGPU_CreateSprite MGPU_LayerAddSprite fail\n");
		MRES_freeResBuf(spBuf);
		eric_bfree(handle, sizeof(mgpu_sprite));
		return NULL;
	}
	MGPU_NeedRender();

	return (sprite_handle)handle;
}

sprite_handle MGPU_CloneSprite(layer_handle sLayer, sprite_handle cloneSp, __s32 layerX, __s32 layerY)
{
	mgpu_sprite* handle = NULL;

	if( cloneSp == NULL )
		return NULL;

	handle = (mgpu_sprite*)eric_balloc(sizeof(mgpu_sprite));
	if( handle == NULL )
	{
		eric_dbg("MGPU_CloneSprite eric_balloc fail 1\n");
		return NULL;
	}
	eric_memset(handle, 0, sizeof(mgpu_sprite));

	handle->sLayer = sLayer;
	handle->sWidth = cloneSp->sWidth;
	handle->sHeight = cloneSp->sHeight;
	handle->sBuf = cloneSp->sBuf;
	handle->layerX = layerX;
	handle->layerY = layerY;
	handle->srcX = 0;
	handle->srcY = 0;
	handle->showW = handle->sWidth;
	handle->showH = handle->sHeight;
	handle->able  = 1;
	handle->clone = 1;

	if( -1 == MGPU_LayerAddSprite(sLayer, handle) )
	{
		eric_dbg("MGPU_CloneSprite MGPU_LayerAddSprite fail\n");
		eric_bfree(handle, sizeof(mgpu_sprite));
		return NULL;
	}
	MGPU_NeedRender();

	return (sprite_handle)handle;
}

sprite_handle MGPU_CloneSpriteBuf(layer_handle sLayer, __u32* buf, __s32 bufW, __s32 bufH, __s32 layerX, __s32 layerY)
{
	mgpu_sprite* handle = NULL;

	if( buf == NULL )
		return NULL;

	handle = (mgpu_sprite*)eric_balloc(sizeof(mgpu_sprite));
	if( handle == NULL )
	{
		eric_dbg("MGPU_CloneSprite eric_balloc fail 1\n");
		return NULL;
	}
	eric_memset(handle, 0, sizeof(mgpu_sprite));

	handle->sLayer = sLayer;
	handle->sWidth = bufW;
	handle->sHeight = bufH;
	handle->sBuf = buf;
	handle->layerX = layerX;
	handle->layerY = layerY;
	handle->srcX = 0;
	handle->srcY = 0;
	handle->showW = bufW;
	handle->showH = bufH;
	handle->able  = 1;
	handle->clone = 1;

	if( -1 == MGPU_LayerAddSprite(sLayer, handle) )
	{
		eric_dbg("MGPU_CloneSprite MGPU_LayerAddSprite fail\n");
		eric_bfree(handle, sizeof(mgpu_sprite));
		return NULL;
	}
	MGPU_NeedRender();

	return (sprite_handle)handle;
}

void MGPU_DestorySprite(sprite_handle handle)
{
	if( handle )
	{
		MGPU_LayerRemoveSprite((layer_handle)handle->sLayer, handle);

		if( handle->clone == 0 )
		{
			MRES_freeResBuf(((__u8*)handle->sBuf)-sizeof(mgpu_pic_type));
		}
		eric_bfree(handle, sizeof(mgpu_sprite));

		MGPU_NeedRender();
	}
}

__s32 MGPU_SetSpriteLayerCoor(sprite_handle handle, __s32 layerX, __s32 layerY)
{
	if( handle == NULL )
	{
		return -1;
	}

	if( !(handle->layerX == layerX && handle->layerY == layerY) )
		MGPU_NeedRender();

	handle->layerX = layerX;
	handle->layerY = layerY;

	return 0;
}

__s32 MGPU_SetSpriteSrcRect(sprite_handle handle, os_rect* srcRect)
{
	if( handle == NULL )
	{
		return -1;
	}

	if( !(handle->srcX == srcRect->x && handle->srcY == srcRect->y && handle->showW == srcRect->width && handle->showH == srcRect->height) )
		MGPU_NeedRender();

	handle->srcX = srcRect->x;
	handle->srcY = srcRect->y;
	handle->showW = srcRect->width;
	handle->showH = srcRect->height;

	return 0;
}

__s32 MGPU_SetSpriteAble(sprite_handle handle, __s32 able )
{
	if( handle == NULL )
	{
		return -1;
	}

	if( handle->able != able )
		MGPU_NeedRender();

	handle->able = able;

	return 0;
}







