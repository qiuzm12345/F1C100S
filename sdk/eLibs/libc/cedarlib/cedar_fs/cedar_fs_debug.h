/*
*********************************************************************************************************
*                                                    eMOD
*                                   the Easy Portable/Player Operation System
*                                              mod_mmp sub-system
*
*                                    (c) Copyright 2008-2009, Kevin.Z China
*                                              All Rights Reserved
*
* File   : cedar_fs_debug.h
* Version: V1.0
* By     : kevin
* Date   : 2010-3-14 9:20:57
    目前是给cedar_fs_align.c专用的，用于debug。
*********************************************************************************************************
*/
#ifndef _CEDAR_FS_DEBUG_H_
#define _CEDAR_FS_DEBUG_H_

//#include	<stdarg.h>
//#include	"cedar_fs.h"

/* cedar logging levels */
#define		CEDAR_FS_INFO		((int)(1<<0))
#define		CEDAR_FS_WARNING	((int)(1<<1))
#define		CEDAR_FS_ERROR		((int)(1<<2))
#define		CEDAR_FS_FREAD		((int)(1<<3))
#define		CEDAR_FS_FSEEK		((int)(1<<4))
#define		CEDAR_FS_FTELL		((int)(1<<5))

/* cedar_fs_logging structure */
typedef struct __CEDAR_FS_LOGGING
{
    FILE	*fp;        	//file pointer for write log, if NULL, write to serial directly.
    int		level;
} __cedar_fs_logging_t;

/* open/close cedar fs log file 		*/
FILE *cedar_fs_open_log(const char *origin_path, int level);
int	cedar_fs_close_log(FILE *fp);

/* enable/disable certain log level 	*/
int cedar_fs_set_log_level(FILE *fp, int level);
int cedar_fs_clear_log_level(FILE *fp, int level);

/* write cedar fs log 					*/
int cedar_fs_log(FILE *fp, int level, const char *format, ...);

#endif 		/* _CEDAR_FS_DEBUG_H_ */
