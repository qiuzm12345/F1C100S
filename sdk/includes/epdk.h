/*
************************************************************************************************************************
*											        ePDK
*						            the Easy Portable/Player Developent Kits
*									           ePDK interface
*
*                                   (c) Copyright 2007-2008, steven.zgj.china
*                                            All Rights Reserved
*
* File    : epdk.h
* By      : Steven.ZGJ
* Version : V0.1
*
*	若需要使用ePDK做开发，只需要将此头文件添加到自己的代码中，同时要将eslibc.o + epdk.o文件也添加到工程文件中。
*做完以上动作，你就可以调用ePDK公开的所有系统调用和驱动
*
************************************************************************************************************************
*/

#ifndef EPDK_H
#define EPDK_H


#include    "cfgs.h"        /* 系统配置     */
#include    "typedef.h"     /* 类型定义     */

#if(EPDK_OS == EPDK_OS_EPOS)
#include    "configs.h"
#include    "dbgs.h"
#include    "ebios.h"       /* bios调用     */
#include	"epos.h"        /* 系统调用     */
#include    "emod.h"        /* module调用   */
#include    "elibs.h"       /* 标准库      */
#include    "cplus.h"       /* c++库        */

#elif((EPDK_OS == EPDK_OS_WIN2K) || (EPDK_OS == EPDK_OS_WINXP))

#else
    #error please select os platform!
#endif

#define EPDK_AUDIO_READY 1
#define EPDK_SPI_READY 1
#define EPDK_AUTO_PLAY_MOVIE_ENABLE 	0
#define EPDK_PLAY_VIDEO_AUDIO_ENABLE 	0
#define EPDK_LOAD_FROM_SD 0
#define	EPDK_ROOTFS_PATH						"f:\\rootfs\\"
//#define	EPDK_TRANS_KEY_LONGLEFT2LONGVADD		1
#define EPDK_USE_ONLY_ONE_SD 1//多媒体卡和启动卡是否同一个
#define	EPDK_USE_EBOOK_TEST_TVIN				1
#define EPDK_PLAY_AUDIO_ENABLE			1




#define EPOS_MEM_DBG	0

#define CONFIG_SLAB_DEBUG 0
#define CONFIG_MMLK_DEBUG 0

#if EPOS_MEM_DBG//test123 epos debug mem
#define esMEMS_Balloc(x) (eLIBs_printf("esMEMS_Balloc,@L%d(%s):size=%d b\n", __LINE__, __FILE__ , x), esMEMS_Balloc_ex(x))
#define esMEMS_Bfree(x,s) (eLIBs_printf("esMEMS_Bfree,@L%d(%s)addr=0x%x\n", __LINE__, __FILE__, x), esMEMS_Bfree_ex(x,s))
#define esMEMS_Malloc(a, x) (eLIBs_printf("esMEMS_Malloc,@L%d(%s)size=%d b\n", __LINE__, __FILE__, x), esMEMS_Malloc_ex(a, x))
#define esMEMS_Realloc(b, a, x) (eLIBs_printf("esMEMS_Realloc,@L%d(%s)size=%d b\n", __LINE__, __FILE__, x), esMEMS_Realloc_ex(b, a, x))
#define esMEMS_Calloc(a, n, m) (eLIBs_printf("esMEMS_Calloc,@L%d(%s)size=%d b\n", __LINE__, __FILE__, n*m), esMEMS_Calloc_ex(a, n, m))
#define esMEMS_Mfree(a, x) (eLIBs_printf("esMEMS_Mfree,@L%d(%s)addr=0x%x\n", __LINE__, __FILE__, x), esMEMS_Mfree_ex(a, x))
#define eLIBs_malloc(x) (eLIBs_printf("eLIBs_malloc,@L%d(%s)size=%d b\n", __LINE__, __FILE__, x), esMEMS_Malloc_ex(0, x))
#define eLIBs_free(x) (eLIBs_printf("eLIBs_free,@L%d(%s)addr=0x%x\n", __LINE__, __FILE__, x), esMEMS_Mfree_ex(0, x) )
#define esMEMS_Palloc(x, a) (eLIBs_printf("esMEMS_Palloc,@L%d(%s)size=0x%x k\n", __LINE__, __FILE__, x), esMEMS_Palloc_ex(x, a))
#define esMEMS_Pfree(x, a) (eLIBs_printf("esMEMS_Pfree,@L%d(%s)addr=0x%x\n", __LINE__, __FILE__, x), esMEMS_Pfree_ex(x, a))

#define eLIBs_memset(a,b,c) (eLIBs_printf("eLIBs_memset,@L%d(%s)addr=0x%x\n", __LINE__, __FILE__, a), esMEMS_memset(a,b,c))
#define eLIBs_memcpy(a,b,c) (eLIBs_printf("eLIBs_memcpy,@L%d(%s)addr=0x%x\n", __LINE__, __FILE__, a), esMEMS_memcpy(a,b,c))
#endif


/**********************************************************************************************************************/
#endif		//#define EPDK_H

