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
#include "eric_interface.h"
#include "layer.h"

#if OS_SYS_PLATFORM == OS_WINDOWS
#include <SDL.h>
#include <crtdbg.h>
#endif

__u32 ERIC_GetMS(void)
{
#if OS_SYS_PLATFORM == OS_WINDOWS
	return SDL_GetTicks();
#elif OS_SYS_PLATFORM == OS_MELIS
	return esKRNL_TimeGet()*10;
#endif
}

void ERIC_Dly(__u32 ms)
{
#if OS_SYS_PLATFORM == OS_WINDOWS
	SDL_Delay(ms/10);
#elif OS_SYS_PLATFORM == OS_MELIS
	esKRNL_TimeDly(ms/10);
#endif
}

__s32 ERIC_Init(char* ericPath, char* keys, eric_callback mainCallback, __s32 winDbgFps)
{
	__s32 winW, winH;

	OS_SetHZ(winDbgFps);

	if( MRES_init(ericPath, keys) )
	{
		ERIC_Unint();
		return -1;
	}
	MRES_getWinWH(&winW, &winH);

	if( MDE_LcdInit( winW, winH) )
	{
		return -1;
	}

	if( MGPU_InitLayer(winW, winH) )
	{
		ERIC_Unint();
		return -1;
	}

	if( MSPU_SoundInit() )
	{
		ERIC_Unint();
		return -1;
	}

	if( MCORE_CoreInit(mainCallback, winDbgFps) )
	{
		ERIC_Unint();
		return -1;
	}

	return 0;
}
void ERIC_Unint(void)
{
	MCORE_CoreUnint();
	MSPU_SoundUninit();
	MGPU_UninitLayer();
	MDE_LcdUninit();
	MRES_uninit();
#if OS_SYS_PLATFORM == OS_WINDOWS
	_CrtDumpMemoryLeaks();
#endif
}
void ERIC_KeyDown(__u32 value)
{
	MCORE_CoreKeyDown(value);
}
void ERIC_KeyUp(__u32 value)
{
	MCORE_CoreKeyUp(value);
}
void ERIC_TouchDown(__s32 x, __s32 y)
{
	MCORE_CoreTouchDown(x, y);
}
void ERIC_TouchMove(__s32 x, __s32 y)
{
	MCORE_CoreTouchMove(x, y);
}
void ERIC_TouchUp(__s32 x, __s32 y)
{
	MCORE_CoreTouchUp(x, y);
}
void ERIC_SysMsg(ERIC_MSG_SYS_TYPE value)
{
	MCORE_CoreSysMsg(value);
}

void ERIC_SetLayerBlend(__s32 blendAble)
{
	MGPU_SetLayerBlend(blendAble);
}
void ERIC_SetLayerTop(eric_layer handle)
{
	MGPU_SetLayerTop((layer_handle)handle);
}
void ERIC_SetLayerBottom(eric_layer handle)
{
	MGPU_SetLayerBottom((layer_handle)handle);
}
eric_layer ERIC_CreateLayer(__s32 lWidth, __s32 lHeight, __s32 scnX, __s32 scnY)
{
	return (layer_handle)MGPU_CreateLayer(lWidth, lHeight, scnX, scnY);
}
void ERIC_DestoryLayer(eric_layer handle)
{
	MGPU_DestoryLayer((layer_handle)handle);
}
__s32 ERIC_SetLayerBG(eric_layer handle, char* picName, __s32 layerX, __s32 layerY)
{
	return MGPU_SetLayerBG((layer_handle)handle, picName, layerX, layerY);
}
void ERIC_CleanLayerRect(eric_layer handle, os_rect *prect)
{
	MGPU_CleanLayerRect((layer_handle)handle, prect);
}
__s32 ERIC_SetLayerScnCoor(eric_layer handle, __s32 scnX, __s32 scnY)
{
	return MGPU_SetLayerScnCoor((layer_handle)handle, scnX, scnY);
}
__s32 ERIC_SetLayerSrcRect(eric_layer handle, os_rect* srcRect)
{
	return MGPU_SetLayerSrcRect((layer_handle)handle, srcRect);
}
__s32 ERIC_SetLayerAble(eric_layer handle, __s32 able )
{
	return MGPU_SetLayerAble((layer_handle)handle, able );
}
__s32 ERIC_SetLayerLoop(eric_layer handle, __s32 able )
{
	return MGPU_SetLayerLoop((layer_handle)handle, able );
}

eric_font ERIC_CreateFont(char* fName)
{
	return MGPU_CreateFont(fName);
}
void ERIC_DestoryFont(eric_font handle)
{
	MGPU_DestoryFont((font_handle)handle);
}
void ERIC_StringDraw2Layer(eric_layer lHandle, eric_font handle, char* str, os_rect rest, OS_ALIGNED flag)
{
	MGPU_StringDraw2Layer((layer_handle)lHandle, (font_handle)handle, str, rest, flag);
}

eric_sprite ERIC_CreateSprite(eric_layer sLayer, char* picName, __s32 layerX, __s32 layerY)
{
	return (eric_sprite)MGPU_CreateSprite((layer_handle)sLayer, picName, layerX, layerY);
}
eric_sprite ERIC_CloneSprite(eric_layer sLayer, eric_sprite cloneSp, __s32 layerX, __s32 layerY)
{
	return (eric_sprite)MGPU_CloneSprite((layer_handle)sLayer, (sprite_handle)cloneSp, layerX, layerY);
}
eric_sprite ERIC_CloneSpriteBuf(eric_layer sLayer, __u32* buf, __s32 bufW, __s32 bufH, __s32 layerX, __s32 layerY)
{
	return (eric_sprite)MGPU_CloneSpriteBuf((layer_handle)sLayer, buf, bufW, bufH, layerX, layerY);
}
void ERIC_DestorySprite(eric_sprite handle)
{
	MGPU_DestorySprite((sprite_handle)handle);
}
__s32 ERIC_SetSpriteLayerCoor(eric_sprite handle, __s32 layerX, __s32 layerY)
{
	return MGPU_SetSpriteLayerCoor((sprite_handle)handle, layerX, layerY);
}
__s32 ERIC_SetSpriteSrcRect(eric_sprite handle, os_rect* srcRect)
{
	return MGPU_SetSpriteSrcRect((sprite_handle)handle, srcRect);
}
__s32 ERIC_SetSpriteAble(eric_sprite handle, __s32 able )
{
	return MGPU_SetSpriteAble((sprite_handle)handle, able );
}
void ERIC_SpriteDraw2Layer(eric_layer handleLayer, eric_sprite handleSprite, __s32 layerX, __s32 layerY)
{
	MGPU_SpriteDraw2Layer((layer_handle)handleLayer, (sprite_handle)handleSprite, layerX, layerY);
}

eric_anim ERIC_CreateAnim(eric_layer aLayer, char* animName)
{
	return (eric_anim)MGPU_CreateAnim((layer_handle)aLayer, animName);
}
eric_anim ERIC_CloneAnim(eric_layer aLayer, eric_anim cAnim)
{
	return (eric_anim)MGPU_CloneAnim((layer_handle)aLayer, (anim_handle)cAnim);
}
void ERIC_DestoryAnim(eric_anim handle)
{
	MGPU_DestoryAnim((anim_handle)handle);
}
__s32 ERIC_SetAnimSrcRect(eric_anim handle, os_rect* srcRect)
{
	return MGPU_SetAnimSrcRect((anim_handle)handle, srcRect);
}
__s32 ERIC_RunAnim(eric_anim handle, __s32 layerX, __s32 layerY, __s32 isOne, __s32 frame)
{
	return MGPU_RunAnim((anim_handle)handle, layerX, layerY, isOne, frame);
}
void ERIC_RestAnim(eric_anim handle)
{
	MGPU_RestAnim((anim_handle)handle);
}

eric_sound ERIC_CreateSound(char* sName)
{
	return (eric_sound)MSPU_CreateSound(sName);
}
eric_sound ERIC_CloneSound(eric_sound cloneSnd)
{
	return (eric_sound)MSPU_CloneSound((sound_handle)cloneSnd);
}
void ERIC_DestorySound(eric_sound handle)
{
	MSPU_DestorySound((sound_handle)handle);
}
void ERIC_SoundPlay(eric_sound handle, __s32 isLoop)
{
	MSPU_SoundPlay((sound_handle)handle, isLoop);
}
void ERIC_SoundStop(eric_sound handle)
{
	MSPU_SoundStop((sound_handle)handle);
}



