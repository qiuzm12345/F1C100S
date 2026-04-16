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

static mgpu_layerManage* g_layers = NULL;

__s32 MGPU_InitLayer(__s32 scnW, __s32 scnH)
{
	g_layers = (mgpu_layerManage*)eric_balloc(sizeof(mgpu_layerManage));
	if( g_layers == NULL )
	{
		eric_dbg("MGPU_InitLayer eric_balloc fail 1\n");
		return -1;
	}
	eric_memset(g_layers, 0, sizeof(mgpu_layerManage));
	g_layers->scnW = scnW;
	g_layers->scnH = scnH;

	g_layers->blend = 0;

	g_layers->renderState = 0;

	return 0;
}

void MGPU_UninitLayer(void)
{
	if( g_layers )
	{
		eric_bfree(g_layers, sizeof(mgpu_layerManage));
		g_layers = NULL;
	}
}

void MGPU_NeedRender(void)
{
	g_layers->renderState = 1;
}

void MGPU_SetLayerBlend(__s32 blendAble)
{
	g_layers->blend = blendAble;
}

__s32 MGPU_RegLayer(layer_handle handle)
{
	layer_handle layers[MGPU_LAYERS_MAX] = {0};
	__s32 i = 0, i_temp = 0;

	if( g_layers == NULL )
	{
		eric_dbg("MGPU_RegLayer fail, g_layers == NULL\n");
		return -1;
	}

	for( i = 0; i < MGPU_LAYERS_MAX; i++ )
	{
		if( g_layers->layers[i] )
		{
			layers[i_temp] = g_layers->layers[i];
			i_temp++;
		}
	}
	if( i_temp == MGPU_LAYERS_MAX )
	{
		eric_dbg("MGPU_RegLayer fail, layers over %d\n", MGPU_LAYERS_MAX);
		return -1;
	}
	layers[i_temp] = handle;

	eric_memcpy(g_layers->layers, layers, sizeof(layer_handle)*MGPU_LAYERS_MAX);
	g_layers->lNum = i_temp+1;

	MGPU_NeedRender();

	return i_temp;
}

void MGPU_UnregLayer(layer_handle handle)
{
	layer_handle layers[MGPU_LAYERS_MAX] = {0};
	__s32 i = 0, i_temp = 0;

	if( g_layers == NULL )
	{
		eric_dbg("MGPU_UnregLayer fail, g_layers == NULL\n");
	}

	for( i = 0; i < MGPU_LAYERS_MAX; i++ )
	{
		if( g_layers->layers[i] && g_layers->layers[i] != handle )
		{
			layers[i_temp] = g_layers->layers[i];
			i_temp++;
		}
	}

	eric_memcpy(g_layers->layers, layers, sizeof(layer_handle)*MGPU_LAYERS_MAX);
	g_layers->lNum = i_temp;

	MGPU_NeedRender();
}

void MGPU_SetLayerTop(layer_handle handle)
{
	layer_handle layers[MGPU_LAYERS_MAX] = {0};
	__s32 i = 0, i_temp = 0;

	if( g_layers == NULL )
	{
		eric_dbg("MGPU_SetLayerTop fail, g_layers == NULL\n");
	}

	for( i = 0; i < MGPU_LAYERS_MAX; i++ )
	{
		if( g_layers->layers[i] && g_layers->layers[i] != handle )
		{
			layers[i_temp] = g_layers->layers[i];
			i_temp++;
		}
	}
	layers[i_temp] = handle;

	eric_memcpy(g_layers->layers, layers, sizeof(layer_handle)*MGPU_LAYERS_MAX);
	
	MGPU_NeedRender();
}

void MGPU_SetLayerBottom(layer_handle handle)
{
	layer_handle layers[MGPU_LAYERS_MAX] = {0};
	__s32 i = 0, i_temp = 0;

	if( g_layers == NULL )
	{
		eric_dbg("MGPU_SetLayerTop fail, g_layers == NULL\n");
	}
	
	layers[i_temp] = handle;
	i_temp++;
	for( i = 0; i < MGPU_LAYERS_MAX; i++ )
	{
		if( g_layers->layers[i] && g_layers->layers[i] != handle )
		{
			layers[i_temp] = g_layers->layers[i];
			i_temp++;
		}
	}

	eric_memcpy(g_layers->layers, layers, sizeof(layer_handle)*MGPU_LAYERS_MAX);
	
	MGPU_NeedRender();
}

void MGPU_LayersUpdate_Blend(__u32* interfaceBuf)
{
	__s32 i = 0, s = 0;

	if( g_layers == NULL )
	{
		eric_dbg("MGPU_LayersUpdate fail, g_layers == NULL\n");
	}
	eric_memset(interfaceBuf, 0, g_layers->scnH*g_layers->scnW*4);
	for( i = g_layers->lNum-1; i >= 0 ; i-- )
	{
		if( g_layers->layers[i]->able)
		{
			for( s = g_layers->layers[i]->sNum-1; s >= 0  ; s-- )
			{
				if( g_layers->layers[i]->sprite[s]->able )
				{
					MGPU_Mixing_NoLoop_Blend(interfaceBuf, g_layers->layers[i]->sprite[s]->layerX+g_layers->layers[i]->scnX,								\
						g_layers->layers[i]->sprite[s]->layerY+g_layers->layers[i]->scnY,								\
						g_layers->scnW, g_layers->scnH,																\
						g_layers->layers[i]->sprite[s]->sBuf, g_layers->layers[i]->sprite[s]->sWidth, g_layers->layers[i]->sprite[s]->sHeight,		\
						g_layers->layers[i]->sprite[s]->srcX, g_layers->layers[i]->sprite[s]->srcY,													\
						g_layers->layers[i]->sprite[s]->showW, g_layers->layers[i]->sprite[s]->showH);
				}
			}
			if( g_layers->layers[i]->loop )
			{
				MGPU_Mixing_Loop_Blend(interfaceBuf, g_layers->layers[i]->scnX,												\
					g_layers->layers[i]->scnY,												\
					g_layers->scnW, g_layers->scnH,										\
					g_layers->layers[i]->lBuf, g_layers->layers[i]->lWidth, g_layers->layers[i]->lHeight,	\
					g_layers->layers[i]->srcX, g_layers->layers[i]->srcY,									\
					g_layers->layers[i]->showW, g_layers->layers[i]->showH);
			}
			else
			{
				MGPU_Mixing_NoLoop_Blend(interfaceBuf, g_layers->layers[i]->scnX,												\
					g_layers->layers[i]->scnY,												\
					g_layers->scnW, g_layers->scnH,										\
					g_layers->layers[i]->lBuf, g_layers->layers[i]->lWidth, g_layers->layers[i]->lHeight,	\
					g_layers->layers[i]->srcX, g_layers->layers[i]->srcY,									\
					g_layers->layers[i]->showW, g_layers->layers[i]->showH);
			}
		}
	}
}

void MGPU_LayersUpdate(__u32* interfaceBuf)
{
	__s32 i = 0, s = 0;

	if( g_layers == NULL )
	{
		eric_dbg("MGPU_LayersUpdate fail, g_layers == NULL\n");
	}

	for( i = 0; i < g_layers->lNum; i++ )
	{
		if( g_layers->layers[i]->able)
		{
			if( g_layers->layers[i]->loop )
			{
				MGPU_Mixing_Loop(interfaceBuf, g_layers->layers[i]->scnX,												\
					g_layers->layers[i]->scnY,												\
					g_layers->scnW, g_layers->scnH,										\
					g_layers->layers[i]->lBuf, g_layers->layers[i]->lWidth, g_layers->layers[i]->lHeight,	\
					g_layers->layers[i]->srcX, g_layers->layers[i]->srcY,									\
					g_layers->layers[i]->showW, g_layers->layers[i]->showH);
			}
			else
			{
				MGPU_Mixing_NoLoop(interfaceBuf, g_layers->layers[i]->scnX,												\
					g_layers->layers[i]->scnY,												\
					g_layers->scnW, g_layers->scnH,										\
					g_layers->layers[i]->lBuf, g_layers->layers[i]->lWidth, g_layers->layers[i]->lHeight,	\
					g_layers->layers[i]->srcX, g_layers->layers[i]->srcY,									\
					g_layers->layers[i]->showW, g_layers->layers[i]->showH);
			}
			for( s = 0; s < g_layers->layers[i]->sNum; s++ )
			{
				if( g_layers->layers[i]->sprite[s]->able )
				{
					MGPU_Mixing_NoLoop(interfaceBuf, g_layers->layers[i]->sprite[s]->layerX+g_layers->layers[i]->scnX,								\
						g_layers->layers[i]->sprite[s]->layerY+g_layers->layers[i]->scnY,								\
						g_layers->scnW, g_layers->scnH,																\
						g_layers->layers[i]->sprite[s]->sBuf, g_layers->layers[i]->sprite[s]->sWidth, g_layers->layers[i]->sprite[s]->sHeight,		\
						g_layers->layers[i]->sprite[s]->srcX, g_layers->layers[i]->sprite[s]->srcY,													\
						g_layers->layers[i]->sprite[s]->showW, g_layers->layers[i]->sprite[s]->showH);
				}
			}
		}
	}
}

__s32 MGPU_Render(__u32* interfaceBuf)
{
	OS_AddTick();

	MSPU_PlayAudio();

	//eric_dbg("%d\n", g_layers->renderState);

	if( g_layers->renderState )
	{
		if( g_layers->blend )
			MGPU_LayersUpdate_Blend(interfaceBuf);
		else
			MGPU_LayersUpdate(interfaceBuf);

		g_layers->renderState = 0;

		return 0;
	}

	return -1;
}

/**
描述:
	创建图层
参数:
	char* lName;	//图层的名字
	__s32 lWidth;	//图层的内存宽
	__s32 lHeight;	//图层内存高
	__s32 scnX;		//显示在屏幕的坐标
	__s32 scnY;		//显示在屏幕的坐标
	srcRect == NULL //不裁剪
	srcRect->x;		//裁剪原图的坐标
	srcRect->y;		//裁剪原图的坐标
	srcRect->width;	//裁剪显示到屏幕的宽
	srcRect->height;//裁剪显示到屏幕的高
返回:
	图层句柄, NULL表示失败
*/
layer_handle MGPU_CreateLayer(__s32 lWidth, __s32 lHeight, __s32 scnX, __s32 scnY)
{
	mgpu_layer* handle = NULL;

	handle = (mgpu_layer*)eric_balloc(sizeof(mgpu_layer));
	if( handle == NULL )
	{
		eric_dbg("MGPU_CreateLayer eric_balloc fail 1\n");
		return NULL;
	}
	eric_memset(handle, 0, sizeof(mgpu_layer));

	handle->lWidth = lWidth;
	handle->lHeight = lHeight;
	handle->lBuf = (__u32*)eric_malloc(lWidth*lHeight*4);
	if( handle->lBuf == NULL )
	{
		eric_dbg("MGPU_CreateLayer eric_malloc fail 2\n");
		eric_bfree(handle, sizeof(mgpu_layer));
		return NULL;
	}
	eric_memset(handle->lBuf, 0, lWidth*lHeight*4);
	handle->scnX = scnX;
	handle->scnY = scnY;
	handle->srcX = 0;
	handle->srcY = 0;
	handle->showW = lWidth;
	handle->showH = lHeight;
	handle->able  = 1;
	handle->loop  = 0;

	if( -1 == MGPU_RegLayer((layer_handle)handle) )
	{
		eric_dbg("MGPU_CreateLayer MGPU_RegLayer fail\n");
		eric_free(handle->lBuf);
		eric_bfree(handle, sizeof(mgpu_layer));
		return NULL;
	}

	MGPU_NeedRender();
	
	return (layer_handle)handle;
}

/**
描述:
	销毁图层
参数:
	layer_handle handle;	//图层的句柄
返回:
	无
*/
void MGPU_DestoryLayer(layer_handle handle)
{
	if( handle )
	{
		MGPU_UnregLayer(handle);
		eric_free(handle->lBuf);
		eric_bfree(handle, sizeof(mgpu_layer));

		MGPU_NeedRender();
	}
}

__s32 MGPU_SetLayerBG(layer_handle handle, char* picNmae, __s32 layerX, __s32 layerY)
{	
	__u8* bgBuf;
	mgpu_pic_type *picT;

	bgBuf = (__u8*)MRES_getResBuf(picNmae);
	if( bgBuf == NULL )
	{
		eric_dbg("MGPU_SetLayerBG bgBuf == NULL\n");
		return -1;
	}	
	picT = (mgpu_pic_type*)bgBuf;
	if( picT->bit != 32 )
	{
		eric_dbg("MGPU_SetLayerBG only support argb\n");
		MRES_freeResBuf(bgBuf);
		return -1;
	}

	if( layerX == 0 && layerY == 0 && handle->lWidth == picT->width && handle->lHeight == picT->height )
		eric_memcpy(handle->lBuf, (void*)(bgBuf+sizeof(mgpu_pic_type)), handle->lWidth*handle->lHeight*4);
	else
		MGPU_Mixing_NoLoop(handle->lBuf, layerX, layerY, handle->lWidth, handle->lHeight,
							(__u32*)(bgBuf+sizeof(mgpu_pic_type)), picT->width, picT->height, 0, 0,
							picT->width, picT->height);

	
	MRES_freeResBuf(bgBuf);

	MGPU_NeedRender();

	return 0;
}

void MGPU_CleanLayerRect(layer_handle handle, os_rect *prect)
{
	if( handle )
	{
		MGPU_Mixing_Cpy(handle->lBuf, prect->x, prect->y, handle->lWidth, handle->lHeight,
			NULL, prect->width, prect->height, 0, 0,
			prect->width, prect->height);
		MGPU_NeedRender();

	}
}

__s32 MGPU_SetLayerScnCoor(layer_handle handle, __s32 scnX, __s32 scnY)
{
	if( handle == NULL )
	{
		eric_dbg("MGPU_SetLayerCoor handle == NULL\n");
		return -1;
	}

	if( !(handle->scnX == scnX && handle->scnY == scnY ) )
		MGPU_NeedRender();

	handle->scnX = scnX;
	handle->scnY = scnY;

	return 0;
}

__s32 MGPU_SetLayerSrcRect(layer_handle handle, os_rect* srcRect)
{
	if( handle == NULL )
	{
		eric_dbg("MGPU_SetLayerCoor handle == NULL\n");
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

__s32 MGPU_SetLayerAble(layer_handle handle, __s32 able )
{
	if( handle == NULL )
	{
		eric_dbg("MGPU_SetLayerCoor handle == NULL\n");
		return -1;
	}

	if( handle->able != able )
		MGPU_NeedRender();

	handle->able = able;
	
	return 0;
}

__s32 MGPU_SetLayerLoop(layer_handle handle, __s32 able )
{
	if( handle == NULL )
	{
		eric_dbg("MGPU_SetLayerLoop handle == NULL\n");
		return -1;
	}

	handle->loop = able;

	MGPU_NeedRender();

	return 0;
}

__s32 MGPU_LayerAddSprite(layer_handle handleLayer, sprite_handle handleSprite)
{
	sprite_handle sprite[MGPU_SPRITE_MAX] = {0};
	__s32 i = 0, i_temp = 0;
	
	for( i = 0; i < MGPU_SPRITE_MAX; i++ )
	{
		if( handleLayer->sprite[i] )
		{
			sprite[i_temp] = handleLayer->sprite[i];
			i_temp++;
		}
	}
	if( i_temp == MGPU_SPRITE_MAX )
	{
		eric_dbg("MGPU_LayerAddSprite fail, sprites over %d\n", MGPU_SPRITE_MAX);
		return -1;
	}
	sprite[i_temp] = handleSprite;

	eric_memcpy(handleLayer->sprite, sprite, sizeof(sprite_handle)*MGPU_SPRITE_MAX);
	handleLayer->sNum = i_temp+1;

	MGPU_NeedRender();

	return i_temp;
}

void MGPU_LayerRemoveSprite(layer_handle handleLayer, sprite_handle handleSprite)
{
	sprite_handle sprite[MGPU_SPRITE_MAX] = {0};
	__s32 i = 0, i_temp = 0;
	
	for( i = 0; i < MGPU_SPRITE_MAX; i++ )
	{
		if( handleLayer->sprite[i] && handleLayer->sprite[i] != handleSprite )
		{
			sprite[i_temp] = handleLayer->sprite[i];
			i_temp++;
		}
	}

	eric_memcpy(handleLayer->sprite, sprite, sizeof(sprite_handle)*MGPU_SPRITE_MAX);
	handleLayer->sNum = i_temp;

	MGPU_NeedRender();
}

void MGPU_SpriteDraw2Layer(layer_handle handleLayer, sprite_handle handleSprite, __s32 layerX, __s32 layerY)
{
	MGPU_Mixing_Cpy(handleLayer->lBuf, layerX, layerY, handleLayer->lWidth, handleLayer->lHeight,
			handleSprite->sBuf, handleSprite->sWidth, handleSprite->sHeight, 0, 0,
			handleSprite->sWidth, handleSprite->sHeight);

	MGPU_NeedRender();
}












