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
#ifndef __RES_H__
#define __RES_H__

#include "os_porting.h"

typedef struct mResHead_tag
{
	char flag[8];
	__s32 winW;
	__s32 winH;
	__u32 size;
}resHead;

typedef struct mRes_tag
{
	ERIC_FILE *resF;
	__u8 *map; 
	__s32 mapLen;
	__s32 elfLen;

	__s32 winW;
	__s32 winH;

}mRes, *pmRes;

typedef	pmRes	res_handle;

extern __s32 MRES_init(char* path, char* keys);
extern void MRES_uninit(void);
extern void MRES_getWinWH(__s32 *w, __s32 *h);
extern void* MRES_getResBuf(char* name);
extern void MRES_freeResBuf(void* resBuf);

#endif//__RES_H__











