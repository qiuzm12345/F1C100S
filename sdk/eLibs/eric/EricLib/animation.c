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
#include "animation.h"
#include "layer.h"

static  __s32 MGPU_GetAnimSp(char* script, __s32 index, layer_handle aLayer, __s32 layerX, __s32 layerY, __s32* pTime, os_point* pt, sprite_handle* psprite, sound_handle* psound)
{
	__s32 cnt = 0;
	char sName[128] = {0};
	char sTime[16] = {0};
	char sX[8] = {0};
	char sY[8] = {0};

	//得到索引
	while(index && (*script) != '\0')
	{
		if( (*script) == '\n' )
			index--;

		script++;
	}
	if( index != 0 )
		return -1;
	//得到帧时间
	cnt = 0;
	while( (*script) != ' ' && (*script) != '\0' && cnt < 14)
	{
		sTime[cnt++] = (*script);
		script++;
	}
	script++;
	*pTime = eric_atoi(sTime);
	if( *pTime == 0 )
	{
		//eric_dbg("MGPU_GetAnimSp time = 0\n");
		return -1;
	}
	//得到X坐标
	cnt = 0;
	while( (*script) != ' ' && (*script) != '\0' && cnt < 6)
	{
		sX[cnt++] = (*script);
		script++;
	}
	script++;
	pt->x = eric_atoi(sX);
	//得到Y坐标
	cnt = 0;
	while( (*script) != ' ' && (*script) != '\0' && cnt < 6)
	{
		sY[cnt++] = (*script);
		script++;
	}
	script++;
	pt->y = eric_atoi(sY);
	//得到sprite文件名
	cnt = 0;
	while( (*script) != ' ' && (*script) != '\0' )
	{
		sName[cnt++] = (*script);
		script++;
	}
	script++;
	//生成sprite
	*psprite = MGPU_CreateSprite(aLayer, sName, layerX, layerY);

	//得到sound文件名
	cnt = 0;
	while( (*script) != '\r' && (*script) != '\n' && (*script) != '\0' )
	{
		sName[cnt++] = (*script);
		script++;
	}
	sName[cnt] = '\0';
	//生成sound
	if( 4 < eric_strlen(sName) )
	{
		*psound = MSPU_CreateSound(sName);
	}
	else
	{
		*psound = NULL;
	}

	return 0;
}

anim_handle MGPU_CreateAnim(layer_handle aLayer, char* animName)
{
	mgpu_anim* handle = NULL;
	mgpu_anim_type *animT;
	__u8* animBuf;
	char* anim = NULL;
	__s32 i = 0;

	animBuf = (__u8*)MRES_getResBuf(animName);
	if( animBuf == NULL )
	{
		eric_dbg("MGPU_CreateAnim fail animBuf == NULL\n");
		return NULL;
	}
	animT = (mgpu_anim_type*)animBuf;
	if( animT->type != 0 && animT->type != 1 )
	{
		eric_dbg("MGPU_CreateAnim only support animation anim, %d\n", animT->type);
		MRES_freeResBuf(animBuf);
		return NULL;
	}
	anim = (char*)(animBuf+sizeof(mgpu_anim_type));

	handle = (mgpu_anim*)eric_balloc(sizeof(mgpu_anim));
	if( handle == NULL )
	{
		eric_dbg("MGPU_CreateAnim eric_balloc fail 1\n");
		MRES_freeResBuf(animBuf);
		return NULL;
	}
	eric_memset(handle, 0, sizeof(mgpu_anim));
	handle->curIndex = -1;
	handle->curTime = -1;	
	handle->resBuf = (void*)animBuf;
	if( animT->type == 0 )
	{
		for( i = 0; i < MGPU_ANIM_MAX; i++ )
		{
			if( MGPU_GetAnimSp(anim, i, aLayer, 0, 0, &handle->spritesTime[i], &handle->spritesPt[i], &handle->sprites[i], &handle->sounds[i]) )
			{
				break;
			}
			else
			{
				MGPU_SetSpriteAble(handle->sprites[i], 0 );
			}
			handle->spritesNum++;
			handle->animTime += handle->spritesTime[i];
		}
	}
	else if( animT->type == 1 )
	{
		__s32* tempData = NULL;
		for( i = 0; i < animT->frames && i < MGPU_ANIM_MAX; i++ )
		{
			tempData = (__s32*)(anim+i*(animT->width*animT->height*4+4));
			handle->spritesTime[i] = tempData[0];
			handle->spritesPt[i].x = 0;
			handle->spritesPt[i].y = 0;
			handle->sounds[i] = NULL;
			handle->sprites[i] = MGPU_CloneSpriteBuf(aLayer, ((__u32*)tempData)+1, animT->width, animT->height, 0, 0);
			MGPU_SetSpriteAble(handle->sprites[i], 0 );

			handle->spritesNum++;
			handle->animTime += handle->spritesTime[i];
		}
	}
	
	return handle;
}

anim_handle MGPU_CloneAnim(layer_handle aLayer, anim_handle cAnim)
{
	mgpu_anim* handle = NULL;
	__s32 i = 0;

	if( cAnim == NULL )
		return NULL;

	handle = (mgpu_anim*)eric_balloc(sizeof(mgpu_anim));
	if( handle == NULL )
	{
		eric_dbg("MGPU_CloneAnim eric_balloc fail 1\n");
		return NULL;
	}
	eric_memset(handle, 0, sizeof(mgpu_anim));
	handle->curIndex = -1;
	handle->curTime = -1;
	for( i = 0; i < cAnim->spritesNum; i++ )
	{
		handle->sounds[i] = MSPU_CloneSound(cAnim->sounds[i]);
		handle->sprites[i] = MGPU_CloneSprite(aLayer, cAnim->sprites[i], 0, 0);
		MGPU_SetSpriteAble(handle->sprites[i], 0 );
		handle->spritesNum++;
		handle->spritesTime[i] = cAnim->spritesTime[i];
		handle->spritesPt[i].x = cAnim->spritesPt[i].x;
		handle->spritesPt[i].y = cAnim->spritesPt[i].y;
		handle->animTime += handle->spritesTime[i];
	}

	return handle;
}

void MGPU_DestoryAnim(anim_handle handle)
{
	int i = 0;
	
	if( handle == NULL )
		return;

	for( i = 0; i < handle->spritesNum; i++ )
	{
		if( handle->sprites[i] )
		{
			MGPU_DestorySprite(handle->sprites[i]);
		}
		if( handle->sounds[i] )
		{
			MSPU_DestorySound(handle->sounds[i]);
		}
	}
	if( handle->resBuf )
		MRES_freeResBuf(handle->resBuf);

	eric_bfree(handle, sizeof(mgpu_anim));
}

__s32 MGPU_RunAnim(anim_handle handle, __s32 layerX, __s32 layerY, __s32 isOne, __s32 frame)
{
	__s32 i = 0, tTemp = 0;
		
	if( handle == NULL )
		return -2;

	if( handle->curTime == -1 )
	{
		handle->curTime = OS_Getms();
	}
	
	if( frame >= 0 && frame < handle->spritesNum )
	{
		handle->curIndex = frame;
		MGPU_SetSpriteAble(handle->sprites[frame], 1 );
		MGPU_SetSpriteLayerCoor(handle->sprites[frame], handle->spritesPt[frame].x+layerX, handle->spritesPt[frame].y+layerY);
		MSPU_SoundPlay(handle->sounds[frame], 0);
		return 0;
	}

	if( isOne == 0 )
	{
		tTemp = (OS_Getms()-handle->curTime)% handle->animTime;
	}
	else
	{
		tTemp = OS_Getms()-handle->curTime;
		if( tTemp > handle->animTime )
		{
			MGPU_SetSpriteAble(handle->sprites[handle->curIndex], 0 );
			return 0;
		}
	}

	for( i = 0; i < handle->spritesNum; i++ )
	{
		if( tTemp < handle->spritesTime[i] )
		{
			if( handle->curIndex != i )
			{
				MSPU_SoundPlay(handle->sounds[i], 0);
				if( handle->curIndex != -1 )
					MGPU_SetSpriteAble(handle->sprites[handle->curIndex], 0 );
			}
			handle->curIndex = i;
			MGPU_SetSpriteAble(handle->sprites[i], 1 );
			MGPU_SetSpriteLayerCoor(handle->sprites[i], handle->spritesPt[i].x+layerX, handle->spritesPt[i].y+layerY);
			break;
		}
		else
		{
			tTemp -= handle->spritesTime[i];
		}
	}
	return -1;
}

void MGPU_RestAnim(anim_handle handle)
{
	if( handle == NULL )
		return;

	handle->curTime = -1;
	if( handle->curIndex != -1 )
	{
		MGPU_SetSpriteAble(handle->sprites[handle->curIndex], 0 );
	}
}

__s32 MGPU_SetAnimSrcRect(anim_handle handle, os_rect* srcRect)
{
	int i = 0;

	if( handle == NULL )
	{
		eric_dbg("MGPU_SetAnimSrcRect handle == NULL\n");
		return -1;
	}

	for( i = 0; i < handle->spritesNum; i++ )
	{
		if( handle->sprites[i] )
		{
			MGPU_SetSpriteSrcRect(handle->sprites[i], srcRect);
		}
	}

	return 0;
}


















