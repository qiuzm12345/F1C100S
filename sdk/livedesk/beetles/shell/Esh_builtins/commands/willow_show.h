/*
********************************************************************************
*                                willow show
*
*                (c) Copyright 2015-2016, All winners Co,Ld.
*                        All Right Reserved
*
* FileName		:  willow_show.h
*
* Author		:  Kingvan
*
* Date			:  2015/09/08
*
* Description	:  willow show
*
* Others		:  NULL
*
* History:
*		<time> 			<author>	 <version >		<desc>
*	   2015/09/08		Kingvan			1.0			build this file
*
********************************************************************************
*/

#ifndef __WILLOW_SHOW_H__
#define __WILLOW_SHOW_H__


#include "epdk.h"

typedef struct THUMB_PARA
{
    __u32   format;
    SIZE    size;
    void * thumb_buf;
}thumb_para_t;

typedef struct SHOW_PARA
{
    ES_FILE*    g_pdisp;

    __s32       layer_hdle;

    SIZE        dis_size;
    void 		*dis_buf;

}show_para_t;


extern show_para_t* photo_show_init(int w, int h);
extern __s32 photo_show_file(char * file, show_para_t* show, __u32 format, int x, int y, int level);
extern int photo_show_uninit(show_para_t* show);

#endif//__WILLOW_SHOW_H__

