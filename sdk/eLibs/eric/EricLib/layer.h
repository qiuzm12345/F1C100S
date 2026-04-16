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
#ifndef __LAYER_H__
#define __LAYER_H__

#include "os_porting.h"
#include "res.h"
#include "mixing.h"
#include "sprite.h"
#include "animation.h"
#include "font.h"
#include "sound.h"
#include "os.h"
#include "core.h"

#define MGPU_LAYERS_MAX		8
#define MGPU_SPRITE_MAX		115

typedef struct mgpu_layer_tag
{
	__u32 *lBuf;
	__s32 lWidth;
	__s32 lHeight;

	__s32 able;
	__s32 loop;

	__s32 scnX;//屏幕的坐标
	__s32 scnY;//屏幕的坐标
	__s32 srcX;//原图的坐标
	__s32 srcY;//原图的坐标
	__s32 showW;//显示的宽
	__s32 showH;//显示的高

	sprite_handle sprite[MGPU_SPRITE_MAX];
	__s32		sNum;
} mgpu_layer, *pmgpu_layer;

typedef	pmgpu_layer	layer_handle;


typedef struct mgpu_layerManage_tag
{
	__s32 renderState;
	__s32 blend;

	__s32 scnW;
	__s32 scnH;

	layer_handle	layers[MGPU_LAYERS_MAX];
	__s32		lNum;
}mgpu_layerManage;


extern __s32 MGPU_InitLayer(__s32 scnW, __s32 scnH);
extern void MGPU_UninitLayer(void);
extern void MGPU_NeedRender(void);
extern void MGPU_SetLayerBlend(__s32 blendAble);
extern void MGPU_SetLayerTop(layer_handle handle);
extern void MGPU_SetLayerBottom(layer_handle handle);

extern __s32 MGPU_Render(__u32* interfaceBuf);

extern layer_handle MGPU_CreateLayer(__s32 lWidth, __s32 lHeight, __s32 scnX, __s32 scnY);
extern void MGPU_DestoryLayer(layer_handle handle);

extern __s32 MGPU_SetLayerBG(layer_handle handle, char* picNmae, __s32 layerX, __s32 layerY);
extern void MGPU_CleanLayerRect(layer_handle handle, os_rect *prect);
extern __s32 MGPU_SetLayerScnCoor(layer_handle handle, __s32 scnX, __s32 scnY);
extern __s32 MGPU_SetLayerSrcRect(layer_handle handle, os_rect* srcRect);

extern __s32 MGPU_SetLayerAble(layer_handle handle, __s32 able );
extern __s32 MGPU_SetLayerLoop(layer_handle handle, __s32 able );
extern void MGPU_SpriteDraw2Layer(layer_handle handleLayer, sprite_handle handleSprite, __s32 layerX, __s32 layerY);

extern sprite_handle MGPU_CreateSprite(layer_handle sLayer, char* picNmae, __s32 layerX, __s32 layerY);
extern sprite_handle MGPU_CloneSprite(layer_handle sLayer, sprite_handle cloneSp, __s32 layerX, __s32 layerY);
extern sprite_handle MGPU_CloneSpriteBuf(layer_handle sLayer, __u32* buf, __s32 bufW, __s32 bufH, __s32 layerX, __s32 layerY);
extern void MGPU_DestorySprite(sprite_handle handle);
extern __s32 MGPU_SetSpriteLayerCoor(sprite_handle handle, __s32 layerX, __s32 layerY);
extern __s32 MGPU_SetSpriteSrcRect(sprite_handle handle, os_rect* srcRect);
extern __s32 MGPU_SetSpriteAble(sprite_handle handle, __s32 able );


extern anim_handle MGPU_CreateAnim(layer_handle aLayer, char* animName);
extern anim_handle MGPU_CloneAnim(layer_handle aLayer, anim_handle cAnim);
extern void MGPU_DestoryAnim(anim_handle handle);
extern __s32 MGPU_SetAnimSrcRect(anim_handle handle, os_rect* srcRect);
extern __s32 MGPU_RunAnim(anim_handle handle, __s32 layerX, __s32 layerY, __s32 isOne, __s32 frame);
extern void MGPU_RestAnim(anim_handle handle);

extern __s32 MSPU_SoundInit(void);
extern void MSPU_SoundUninit(void);
extern sound_handle MSPU_CreateSound(char* sName);
extern sound_handle MSPU_CloneSound(sound_handle cloneSnd);
extern void MSPU_DestorySound(sound_handle handle);
extern void MSPU_SoundPlay(sound_handle handle, __s32 isLoop);
extern void MSPU_SoundStop(sound_handle handle);
extern void MSPU_PlayAudio(void);

extern font_handle MGPU_CreateFont(char* fName);
extern void MGPU_DestoryFont(font_handle handle);
extern void MGPU_StringDraw2Layer(layer_handle handleLayer, font_handle handle, char* str, os_rect rest, OS_ALIGNED flag);


extern __s32 MDE_LcdInit(__s32 winW, __s32 winH);
extern void MDE_LcdUninit(void);
extern void MDE_UpdateView(void);
extern void MDE_GetLcdWH(__s32 *w, __s32 *h);



#endif//__LAYER_H__


