/*
********************************************************************************
*                                ERIC INTERFACE
*
*                (c) Copyright 2017-2020, All winners Co,Ld.
*                        All Right Reserved
*
* Author		:  Kingvan
* Date			:  2017/01/20
* Description	:  eric for porting
* History:
*		<time> 			<author>	 <version >		<desc>
*	   2017.01.20		Kingvan			1.0			build this file
*
********************************************************************************
*/
#ifndef __OS_PORTING_H__
#define __OS_PORTING_H__


/**************************系统平台定义**************************/
#define OS_MELIS	1
#define OS_WINDOWS	2
#define OS_LINUX	3
#if WINDOWS_ERIC
#define OS_SYS_PLATFORM		OS_WINDOWS
#elif MELIS_ERIC
#define OS_SYS_PLATFORM		OS_MELIS
#else
#error "This os don't support!"
#endif

/**********************系统平台移植函数定义***********************/
#if OS_SYS_PLATFORM == OS_WINDOWS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned int        __u32;
typedef unsigned short      __u16;
typedef unsigned char       __u8;

typedef int					__s32;
typedef short				__s16;
typedef char				__s8;

#define eric_dbg			printf

#define eric_sprintf		sprintf

#define eric_memset			memset
#define eric_memcpy			memcpy
#define eric_strcpy			strcpy
#define eric_strlen			strlen
#define eric_strncpy		strncpy
#define eric_strcmp			strcmp
#define eric_strstr			strstr

#define eric_atoi			atoi

#define ERIC_SEEK_CUR		1
#define ERIC_SEEK_END		2
#define ERIC_SEEK_SET		0
#define ERIC_FILE			FILE
#define eric_fopen			fopen
#define eric_fread			fread
#define eric_fwrite			fwrite
#define eric_fseek			fseek
#define eric_ftell			ftell
#define eric_fclose			fclose

#define eric_rand()			rand()

#define eric_malloc(size)		malloc(size)
#define eric_free(ptr)			free(ptr)
#define eric_balloc(size)		malloc(size)
#define eric_bfree(addr, size)	free(addr)


#elif OS_SYS_PLATFORM == OS_MELIS

#include "epdk.h"
extern int eLIBs_atoi(const char *s);

#define eric_dbg(...)				(eLIBs_printf("ERIC L%d:", __LINE__),                 \
	eLIBs_printf(__VA_ARGS__)									        )

#define eric_sprintf		eLIBs_sprintf

#define abs(val) ((((val) < 0) ? (-(val)) : (val)))

#define eric_memset			eLIBs_memset
#define eric_memcpy			eLIBs_memcpy
#define eric_strcpy			eLIBs_strcpy
#define eric_strlen			eLIBs_strlen
#define eric_strncpy		eLIBs_strncpy
#define eric_strcmp			eLIBs_strcmp
#define eric_strstr			eLIBs_strstr

#define eric_atoi			eLIBs_atoi

#define ERIC_SEEK_CUR		1
#define ERIC_SEEK_END		2
#define ERIC_SEEK_SET		0
#define ERIC_FILE			ES_FILE
#define eric_fopen			eLIBs_fopen
#define eric_fread			eLIBs_fread
#define eric_fwrite			eLIBs_fwrite
#define eric_fseek			eLIBs_fseek
#define eric_ftell			eLIBs_ftell
#define eric_fclose			eLIBs_fclose

#define eric_rand()			esKSRV_Random(0xFFFFFFFF)

#define eric_malloc(size)		esMEMS_Malloc(0, size)
#define eric_free(ptr)			esMEMS_Mfree(0, ptr)
#define eric_balloc(size)		esMEMS_Balloc(size)
#define eric_bfree(addr, size)	esMEMS_Bfree(addr, size)


#else
#error "This OS don't support!"
#endif

/**************************加密密匙自定义**************************/
#define USER_KEYS	"Kingvan"

/***************************通用数据结构***************************/
typedef struct os_point_tag
{
	__s32 x;
	__s32 y;
}os_point;

typedef struct os_rect_tag
{
	__s32 x;
	__s32 y;
	__s32 width;
	__s32 height;
}os_rect;

typedef enum OS_ALIGNED_e
{
	LEFT_ALIGNED,
	RIGHT_ALIGNED,
	CENTER_ALIGNED
}OS_ALIGNED;






#endif//__OS_PORTING_H__

