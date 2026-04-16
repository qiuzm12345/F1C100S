/**
 * \file platform.h
 *
 * \brief mbed TLS Platform abstraction layer
 *
 *  Copyright (C) 2006-2015, ARM Limited, All Rights Reserved
 *  SPDX-License-Identifier: GPL-2.0
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License along
 *  with this program; if not, write to the Free Software Foundation, Inc.,
 *  51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 *
 *  This file is part of mbed TLS (https://tls.mbed.org)
 */
#ifndef MBEDTLS_PLATFORM_H
#define MBEDTLS_PLATFORM_H

#if !defined(MBEDTLS_CONFIG_FILE)
#include "config.h"
#else
#include MBEDTLS_CONFIG_FILE
#endif

#ifdef __cplusplus
extern "C" {
#endif

/**
 * \name SECTION: Module settings
 *
 * The configuration options you can set for this module are in this section.
 * Either change them in config.h or define them on the compiler command line.
 * \{
 */
#if  0
#if !defined(MBEDTLS_PLATFORM_NO_STD_FUNCTIONS)
#include <stdio.h>
#include <stdlib.h>
#if !defined(MBEDTLS_PLATFORM_STD_SNPRINTF)
#if defined(_WIN32)
#define MBEDTLS_PLATFORM_STD_SNPRINTF   mbedtls_platform_win32_snprintf /**< Default snprintf to use  */
#else
#define MBEDTLS_PLATFORM_STD_SNPRINTF   snprintf /**< Default snprintf to use  */
#endif
#endif
#if !defined(MBEDTLS_PLATFORM_STD_PRINTF)
#define MBEDTLS_PLATFORM_STD_PRINTF   printf /**< Default printf to use  */
#endif
#if !defined(MBEDTLS_PLATFORM_STD_FPRINTF)
#define MBEDTLS_PLATFORM_STD_FPRINTF fprintf /**< Default fprintf to use */
#endif
#if !defined(MBEDTLS_PLATFORM_STD_CALLOC)
#define MBEDTLS_PLATFORM_STD_CALLOC   calloc /**< Default allocator to use */
#endif
#if !defined(MBEDTLS_PLATFORM_STD_FREE)
#define MBEDTLS_PLATFORM_STD_FREE       free /**< Default free to use */
#endif
#if !defined(MBEDTLS_PLATFORM_STD_EXIT)
#define MBEDTLS_PLATFORM_STD_EXIT      exit /**< Default free to use */
#endif
#else /* MBEDTLS_PLATFORM_NO_STD_FUNCTIONS */
#if defined(MBEDTLS_PLATFORM_STD_MEM_HDR)
#include MBEDTLS_PLATFORM_STD_MEM_HDR
#endif
#endif /* MBEDTLS_PLATFORM_NO_STD_FUNCTIONS */
#endif
/* \} name SECTION: Module settings */
#if 1//MELIS_TLS
typedef unsigned int size_t;

#undef   time_t
#define  time_t      int


char *strstr_ssl(const char*s1,const char*s2);
void *memmove_ssl(void *dest, const void *src, size_t count);
int memcmp_ssl(const void *s1,const void *s2,size_t count) ;
time_t time_ssl(time_t* t);

#define FILE                ES_FILE
#define DIR                 ES_DIR
#define DIRENT              ES_DIRENT


#define malloc(size)           esMEMS_Malloc(0, size)
#define free(p)                esMEMS_Mfree(0, p)
#define realloc(p, size)       esMEMS_Realloc(0, p, size)
#define calloc(n, m)           esMEMS_Calloc(0, n, m)
#define return_if_fail(p) if(!(p)) { __msg(" "#p" failed \n"); return;}

//extern void  memset(void * pmem, __u8 data_val, __size_t size);
//extern void *memcpy(void * pdest, const void * psrc, __size_t size);

#undef MEM_SET
#undef MEM_CPY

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

#define strstr(s1, s2)                  strstr_ssl(s1, s2)
#define STR_CAT(s1, s2)                 eLIBs_strcat(s1, s2)
#define strcat(s1, s2)                  eLIBs_strcat(s1, s2)

#define stricmp(s1, s2)                 eLIBs_stricmp(s1, s2)
#define strnicmp(dst, srt, size)        eLIBs_strnicmp(dst, srt, size)
#define strrchr(s, ch)                  eLIBs_strchrlast(s,ch)
#define sprintf                         eLIBs_sprintf
#define memset          eLIBs_memset
#define memcpy          eLIBs_memcpy
#define memcmp        memcmp_ssl
 #define  vsnprintf     eLIBs_vsnprintf
#define memmove     memmove_ssl
#define time time_ssl

#define       mbedtls_free          free
#define       mbedtls_calloc    calloc
#define       mbedtls_fprintf    epos_fprintf
#define      mbedtls_printf(...)      do{} while(0)//eLIBs_printf
#define       mbedtls_snprintf eLIBs_snprintf
#define      mbedtls_exit         return_if_fail

#define fopen(filename, mode)             eLIBs_fopen(filename, mode)
#define fclose(stream)                    eLIBs_fclose(stream)
#define fread(ptr, size, nmemb, stream)   eLIBs_fread(ptr, size, nmemb, stream)
#define fwrite(ptr, size, nmemb, stream)  eLIBs_fwrite(ptr, size, nmemb, stream)
#define fseek(stream, offset, whence)     eLIBs_fseek(stream, offset, whence)
#define ftell(stream)                     eLIBs_ftell(stream)
#define ferror(stream)                    eLIBs_ferror(stream)
#define ferrclr(stream)                   eLIBs_ferrclr(stream)
#define fgets            eLIBs_fgets
#define feof            eLIBs_feof



#define remove(filename)                  eLIBs_remove(filename)

#define rand() esKSRV_Random(32767)

#else
/*
 * The function pointers for calloc and free
 */
#if defined(MBEDTLS_PLATFORM_MEMORY)
#if defined(MBEDTLS_PLATFORM_FREE_MACRO) && \
    defined(MBEDTLS_PLATFORM_CALLOC_MACRO)
#define mbedtls_free       MBEDTLS_PLATFORM_FREE_MACRO
#define mbedtls_calloc     MBEDTLS_PLATFORM_CALLOC_MACRO
#else
/* For size_t */
#include <stddef.h>
extern void * (*mbedtls_calloc)( size_t n, size_t size );
extern void (*mbedtls_free)( void *ptr );

/**
 * \brief   Set your own memory implementation function pointers
 *
 * \param calloc_func   the calloc function implementation
 * \param free_func     the free function implementation
 *
 * \return              0 if successful
 */
int mbedtls_platform_set_calloc_free( void * (*calloc_func)( size_t, size_t ),
                              void (*free_func)( void * ) );
#endif /* MBEDTLS_PLATFORM_FREE_MACRO && MBEDTLS_PLATFORM_CALLOC_MACRO */
#else /* !MBEDTLS_PLATFORM_MEMORY */
#define mbedtls_free       free
#define mbedtls_calloc     calloc
#endif /* MBEDTLS_PLATFORM_MEMORY && !MBEDTLS_PLATFORM_{FREE,CALLOC}_MACRO */

/*
 * The function pointers for fprintf
 */
#if defined(MBEDTLS_PLATFORM_FPRINTF_ALT)
/* We need FILE * */
#include <stdio.h>
extern int (*mbedtls_fprintf)( FILE *stream, const char *format, ... );

/**
 * \brief   Set your own fprintf function pointer
 *
 * \param fprintf_func   the fprintf function implementation
 *
 * \return              0
 */
int mbedtls_platform_set_fprintf( int (*fprintf_func)( FILE *stream, const char *,
                                               ... ) );
#else
#if defined(MBEDTLS_PLATFORM_FPRINTF_MACRO)
#define mbedtls_fprintf    MBEDTLS_PLATFORM_FPRINTF_MACRO
#else
#define mbedtls_fprintf    fprintf
#endif /* MBEDTLS_PLATFORM_FPRINTF_MACRO */
#endif /* MBEDTLS_PLATFORM_FPRINTF_ALT */

/*
 * The function pointers for printf
 */
#if defined(MBEDTLS_PLATFORM_PRINTF_ALT)
extern int (*mbedtls_printf)( const char *format, ... );

/**
 * \brief   Set your own printf function pointer
 *
 * \param printf_func   the printf function implementation
 *
 * \return              0
 */
int mbedtls_platform_set_printf( int (*printf_func)( const char *, ... ) );
#else /* !MBEDTLS_PLATFORM_PRINTF_ALT */
#if defined(MBEDTLS_PLATFORM_PRINTF_MACRO)
#define mbedtls_printf     MBEDTLS_PLATFORM_PRINTF_MACRO
#else
#define mbedtls_printf     printf
#endif /* MBEDTLS_PLATFORM_PRINTF_MACRO */
#endif /* MBEDTLS_PLATFORM_PRINTF_ALT */

/*
 * The function pointers for snprintf
 *
 * The snprintf implementation should conform to C99:
 * - it *must* always correctly zero-terminate the buffer
 *   (except when n == 0, then it must leave the buffer untouched)
 * - however it is acceptable to return -1 instead of the required length when
 *   the destination buffer is too short.
 */
#if defined(_WIN32)
/* For Windows (inc. MSYS2), we provide our own fixed implementation */
int mbedtls_platform_win32_snprintf( char *s, size_t n, const char *fmt, ... );
#endif

#if defined(MBEDTLS_PLATFORM_SNPRINTF_ALT)
extern int (*mbedtls_snprintf)( char * s, size_t n, const char * format, ... );

/**
 * \brief   Set your own snprintf function pointer
 *
 * \param snprintf_func   the snprintf function implementation
 *
 * \return              0
 */
int mbedtls_platform_set_snprintf( int (*snprintf_func)( char * s, size_t n,
                                                 const char * format, ... ) );
#else /* MBEDTLS_PLATFORM_SNPRINTF_ALT */
#if defined(MBEDTLS_PLATFORM_SNPRINTF_MACRO)
#define mbedtls_snprintf   MBEDTLS_PLATFORM_SNPRINTF_MACRO
#else
#define mbedtls_snprintf   snprintf
#endif /* MBEDTLS_PLATFORM_SNPRINTF_MACRO */
#endif /* MBEDTLS_PLATFORM_SNPRINTF_ALT */

/*
 * The function pointers for exit
 */
#if defined(MBEDTLS_PLATFORM_EXIT_ALT)
extern void (*mbedtls_exit)( int status );

/**
 * \brief   Set your own exit function pointer
 *
 * \param exit_func   the exit function implementation
 *
 * \return              0
 */
int mbedtls_platform_set_exit( void (*exit_func)( int status ) );
#else
#if defined(MBEDTLS_PLATFORM_EXIT_MACRO)
#define mbedtls_exit   MBEDTLS_PLATFORM_EXIT_MACRO
#else
#define mbedtls_exit   exit
#endif /* MBEDTLS_PLATFORM_EXIT_MACRO */
#endif /* MBEDTLS_PLATFORM_EXIT_ALT */

#endif /*MELIS_TLS*/
#ifdef __cplusplus
}
#endif

#endif /* platform.h */
