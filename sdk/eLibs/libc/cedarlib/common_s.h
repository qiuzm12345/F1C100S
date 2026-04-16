/*
********************************************************************************
*                                    eMOD
*                   the Easy Portable/Player Develop Kits
*                               mod_cedar sub-system
*                          (module name, e.g.mpeg4 decoder plug-in) module
*
*          (c) Copyright 2010-2012, Allwinner Microelectronic Co., Ltd.
*                              All Rights Reserved
*
* File   : common_s.h
* Version: V1.0
* By     : Eric_wang
* Date   : 2011-2-18
* Description:
********************************************************************************
*/
#ifndef _COMMON_S_H_S_
#define _COMMON_S_H_S_
#include "epdk.h"
//#include "mod_cedar.h"

//对外的API
#include "cedar_malloc.h"
#include "cedar_string.h"

//#include "cedar_fs.h"

//内部共用头文件，定义的需要内部实现的头文件


//一些宏的转定义
//==============================================================================
//                              MEMORY MANAGEMENT MODULE
//==============================================================================
//如果有问题，需要调试，再重定义这些宏。一般打开它们，便于发现错误
#undef  MALLOC
#undef  malloc
#undef  FREE
#undef  free

#define MALLOC(size)                    CEDAR_malloc(size)
#define malloc(size)                    CEDAR_malloc(size)
#define FREE(pbuf)                      CEDAR_free(pbuf)
#define free(pbuf)                      CEDAR_free(pbuf)

#define PHY_MALLOC(size, align)         CEDAR_phymalloc(size, align)
#define PHY_FREE(pbuf)                  CEDAR_phyfree(pbuf)
//==============================================================================
//                      FILE SYSTEM SYSTEM-CALL
//==============================================================================
typedef struct __ESFILE                 FILE;
#undef FIOCTRL
#undef fioctrl
#undef FWRITE
#undef fwrite
#define FOPEN(name, mode)               eLIBs_fopen((name),(mode))
#define fopen(name, mode)               eLIBs_fopen((name),(mode))
#define FCLOSE(fptr)                    eLIBs_fclose((fptr))
#define fclose(fptr)                    eLIBs_fclose((fptr))
#define FREAD(buf,unit,size,fptr)       eLIBs_fread((buf),(unit),(size),(fptr))
#define fread(buf,unit,size,fptr)       eLIBs_fread((buf),(unit),(size),(fptr))
#define FSEEK(fptr,offset,origin)       eLIBs_fllseek((fptr),(offset),(origin))
#define fseek(fptr,offset,origin)       eLIBs_fllseek((fptr),(offset),(origin))
#define FTELL(fptr)                     eLIBs_flltell((fptr))
#define ftell(fptr)                     eLIBs_flltell((fptr))
#define FIOCTRL(fp, cmd, aud, pbuf)     eLIBs_fioctrl(fp, cmd, aud, pbuf)
#define fioctrl(fp, cmd, aud, pbuf)     eLIBs_fioctrl(fp, cmd, aud, pbuf)
#define FWRITE(buf,unit,size,fptr)      eLIBs_fwrite((buf),(unit),(size),(fptr))
#define fwrite(buf,unit,size,fptr)      eLIBs_fwrite((buf),(unit),(size),(fptr))

#define GETVOLFSPACE(partname)          eLIBs_GetVolFSpace((partname))

//==============================================================================
//                      PRINT INFORMATION SYSTEM-CALL
//==============================================================================
#define MSG                 __msg
#define MESSAGE             __msg
#define WRN                 __wrn
#define WARNING             __wrn
#define ERR                 __err
#define ERROR               __err
#define LOG                 __log
#define INF                 __inf
#define INFORMATION         __inf
#define DUMP_MEM(x, y, z)   eLIBs_dumpmem(x, y, z)
#define printf              eLIBs_printf
#if 0
//==============================================================================
//                      MEMORY OPERATION SYSTEM-CALL
//==============================================================================
#undef MALLOC
#undef malloc
#undef FREE
#undef free

#define MALLOC(x)                       esMEMS_Malloc(0, x)
#define malloc(x)                       esMEMS_Malloc(0, x)
#define FREE(x)                         esMEMS_Mfree(0, x)
#define free(x)                         esMEMS_Mfree(0, x)
#define realloc(f, x)                   esMEMS_Realloc(0, f, x)
#define REALLOC(f, x)                   esMEMS_Realloc(0, f, x)

#define palloc(x, y)                    esMEMS_Palloc(x, y)
#define pfree(x, y)                     esMEMS_Pfree(x, y)
#define BALLOC(x)                       esMEMS_Balloc(x)
#define BFREE(x, y)                     esMEMS_Bfree(x, y)
#endif
#define memset(buf, val, size)          eLIBs_memset(buf, val, size)
#define memcpy(dst, src, size)          eLIBs_memcpy(dst, src, size)
//#define memcmp(src1, src2, size)        eLIBs_memcmp(src1, src2, size)
#define memcmp(src1, src2, size)        cedar_memcmp(src1, src2, size)

//#define MEM_SET         memset
//#define MEM_CPY         memcpy
//#define MEMCMP          memcmp 

#undef MEM_SET
#undef MEM_CPY
#define MEM_SET(buf, val, size)         eLIBs_memset(buf, val, size)
#define MEM_CPY(dst, src, size)         eLIBs_memcpy(dst, src, size)
//#define MEMSET                          MEM_SET
//#define MEMCPY                          MEM_CPY


#define TOUPPER(n)                      eLIBs_toupper(n)
#define toupper(n)                      eLIBs_toupper(n)
#define STR_NCMP(dst, src, size)        eLIBs_strncmp(dst, src, size)
#define strncmp(dst, src, size)         eLIBs_strncmp(dst, src, size)
#define STR_CMP(s1, s2)                 eLIBs_strcmp(s1, s2)
#define strcmp(s1, s2)                  eLIBs_strcmp(s1, s2)
#define STR_LEN(s)                      eLIBs_strlen(s)
#define strlen(s)                       eLIBs_strlen(s)
#define STR_NCPY(s1, s2, n)             eLIBs_strncpy(s1, s2, n)
#define strncpy(s1, s2, n)              eLIBs_strncpy(s1, s2, n)
#define STR_CPY(s1, s2)                 eLIBs_strcpy(s1, s2)
#define strcpy(s1, s2)                  eLIBs_strcpy(s1, s2)
#define STR_CHR(s, ch)                  eLIBs_strchr(s,ch)
#define strchr(s, ch)                   eLIBs_strchr(s,ch)
#define STR_STR(s1, s2)                 eLIBs_strstr(s1, s2)
#define strstr(s1, s2)                  eLIBs_strstr(s1, s2)
#define STR_CAT(s1, s2)                 eLIBs_strcat(s1, s2)
#define strcat(s1, s2)                  eLIBs_strcat(s1, s2)

#define stricmp(s1, s2)                 eLIBs_stricmp(s1, s2)
#define strnicmp(dst, srt, size)        eLIBs_strnicmp(dst, srt, size)
#define strrchr(s, ch)                  eLIBs_strchrlast(s,ch)
#define sprintf                         eLIBs_sprintf

#endif  /* _COMMON_S_H_ */

