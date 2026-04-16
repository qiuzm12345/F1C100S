
#ifndef __ZLIB_SYS_H__
#define __ZLIB_SYS_H__

#define WINDOWS_OS		0
#define MELIS_OS		1

#define EMULATOR_OS		MELIS_OS


#if EMULATOR_OS == WINDOWS_OS

#include <assert.h>
#include <limits.h>
#include <string.h>
#include <stdlib.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
//#include <memory.h>
#include <ctype.h>
#include <stdarg.h>


#elif EMULATOR_OS == MELIS_OS

#define _MOD_WILLOW_H_
#include "epdk.h"

typedef unsigned int size_t;

#define  time_t          	int
#define  clock_t         	unsigned int

#define CLOCKS_PER_SEC  	100

#define FILENAME_MAX    	260
#define DBL_MAX         	1.7976931348623158e+308 /* max value */
#define LONG_MAX      		2147483647L   /* maximum (signed) long value */
#define ULONG_MAX     		0xffffffffUL  /* maximum unsigned long value */

int strcasecmp(const char *lStr ,const char *rStr);
char *strdup(const char *s);

void * calloc( size_t _Count, size_t _Size);
void   free( void * _Memory);
void * malloc( size_t _Size);
void * realloc( void * _Memory, size_t _NewSize);

clock_t clock(void);

#define INLINE


#define nil 				((void*)0)
#define offsetof(s, m) 		(unsigned long)(&(((s*)0)->m))
#define nelem(x) 			(sizeof(x)/sizeof((x)[0]))
#define ABS(x) 				( (x) < 0 ? -(x) : (x) )
#define MAX(a,b) 			( (a) > (b) ? (a) : (b) )
#define MIN(a,b) 			( (a) < (b) ? (a) : (b) )
#define CLAMP(x,a,b) 		( (x) > (b) ? (b) : ( (x) < (a) ? (a) : (x) ) )
#define MAX4(a,b,c,d) 		MAX(MAX(a,b), MAX(c,d))
#define MIN4(a,b,c,d) 		MIN(MIN(a,b), MIN(c,d))
#define STRIDE(n, bcp) 		(((bpc) * (n) + 7) / 8)


#define	tolower				ZLIB_tolower

#define	revcpy				ZLIB_revcpy
#define	strlcpy				ZLIB_strlcpy
#define	strlcat				ZLIB_strlcat
#define	strrev				ZLIB_strrev
#define	strupr				ZLIB_strupr
#define	strlwr				ZLIB_strlwr
char *strrchr(const char *string, int c);//#define	strrchr				ZLIB_strrchr
#define	ltoa				ZLIB_ltoa
#define	ultoa				ZLIB_ultoa
#define	strtol				ZLIB_strtol
#define	strtoul				ZLIB_strtoul
#define	strtod				ZLIB_strtod
#define strlen				eLIBs_strlen
#define	strcpy				eLIBs_strcpy
#define	strncpy				eLIBs_strncpy
#define	strcat				eLIBs_strcat
#define	strncat				eLIBs_strncat
#define strcmp				eLIBs_strcmp
#define stricmp				eLIBs_stricmp
#define strncmp				eLIBs_strncmp
#define strnicmp			eLIBs_strnicmp
#define strchr				eLIBs_strchr
#define strnchr				eLIBs_strnchr
#define strchrlast			eLIBs_strchrlast
#define strstr				eLIBs_strstr
char* strtok( char * string, const char * control );
#define memclr				eLIBs_memclr
#define memset				eLIBs_memset
#define memcpy				eLIBs_memcpy
#define memcmp				eLIBs_memcmp                 //EPDK_TRUE,,,该函数的返回值和标准库不一致
#define	strncasecmp			ZLIB_strncasecmp

#define sprintf     		eLIBs_sprintf
#define	snprintf			ZLIB_snprintf

#define FILE				ES_FILE
#define	printf				__log
#define sscanf

#define	fopen				eLIBs_fopen
#define	fclose				eLIBs_fclose
#define	fread				eLIBs_fread
#define	fwrite				eLIBs_fwrite
#define	fseek				eLIBs_fseek
#define	ftell				eLIBs_ftell
#define ferror     			eLIBs_ferror//文件出错处理
#define EOF 				-1
#define clearerr			eLIBs_ferrclr
#define fgetc				eLIBs_fgetc
#define fputc				eLIBs_fputc
#define fgets				eLIBs_fgets
#define fputs				eLIBs_fputs
#define fflush				eLIBs_fsync
#define fgets            	eLIBs_fgets

#define getchar          	__getc

int zlib_vsnprintf(char *text, size_t maxlen, const char *fmt, va_list ap);
int zlib_fprintf(FILE * /*stream*/, const char * /*format*/, ...);
#define fprintf zlib_fprintf

int fsyslib_vfprintf(FILE *fp, const char * str, va_list argp);
#define	vfprintf			fsyslib_vfprintf
#define	vsnprintf			zlib_vsnprintf

#define stdout				(ES_FILE *)0
#define	stdin    			(ES_FILE *)1
#define	stderr   			(ES_FILE *)2

#define assert(exp)  { if (!(exp)) \
                      __err( "assertion failed \n"); }

#endif
                      
#endif//__ZLIB_SYS_H__
                      
