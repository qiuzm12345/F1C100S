/*
*********************************************************************************************************
*                                                    eMOD
*                                   the Easy Portable/Player Operation System
*                                              mod_mmp sub-system
*
*                                    (c) Copyright 2008-2009, Kevin.Z China
*                                              All Rights Reserved
*
* File   : cedar_fs_debug.c
* Version: V1.0
* By     : kevin
* Date   : 2010-3-14 9:20:57
*********************************************************************************************************
*/
#include "cedar_fs_s.h"
#include "cedar_fs_debug.h"

#ifdef		CEDAR_FS_DEBUG

/* 
 * open cedar fs log file.
 *
 * Returns:  	log file handle  	succeeded
 *            	NULL  				failed
 */
FILE *cedar_fs_open_log(const char *origin_path, int level)
{
	char	tmpPath[512];
	char	*p		= NULL;
	__cedar_fs_logging_t *tmpLogFile;
	
	if (!origin_path)
	{
		__inf("CEDAR_FS WARNING : invalid parameter for cedar_fs_open_log\n");
		return NULL;
	}
	
	//request memory for cedar file handle
    tmpLogFile = (__cedar_fs_logging_t *)malloc(sizeof(__cedar_fs_logging_t));
    if(!tmpLogFile)
    {
    	__inf("Request memory for cedar log file handle failed!\n");
        return NULL;
    }
	memset(tmpPath, 0, 512);
	memset(tmpLogFile, 0, sizeof(__cedar_fs_logging_t));
	
	/* format logging file path name :
	 * the dest partition is "E:\\"
	 * the file name postfix is ".log"
	 */
	eLIBs_strcpy(tmpPath, "E:\\");
	p = (char *)(origin_path + eLIBs_strlen(origin_path));
	while (*p == '\\')
	{
		p--;
	}
	while (*p != '\\')
	{
		if (p == tmpPath)
		{
			break;
		}
		p--;
	}
	eLIBs_strcat(tmpPath, p);
	eLIBs_strcat(tmpPath, ".log");
	
	tmpLogFile->fp = eLIBs_fopen(tmpPath, "wb+");
	if (tmpLogFile->fp == NULL)
	{
		__inf("CEDAR_FS WARNING : create logging dest file failed\n");
		free(tmpLogFile);
		return NULL;
	}
	tmpLogFile->level |= level;
	return (FILE *)tmpLogFile;
}

/* 
 * close cedar fs log file.
 *
 * Returns:  	0  		succeeded
 *            	others  failed
 */
int	cedar_fs_close_log(FILE *fp)
{
	__cedar_fs_logging_t *tmpLogFile;
	if (!fp)
	{
		__inf("CEDAR_FS WARNING : close NULL file\n");
		return -1;
	}
	tmpLogFile = (__cedar_fs_logging_t *)fp;
	eLIBs_fclose(tmpLogFile->fp);
	free(tmpLogFile);
	return 0;
}

/* 
 * enable certain log level.
 */
int cedar_fs_set_log_level(FILE *fp, int level)
{	
	int old;
	__cedar_fs_logging_t *tmpLogFile;
	if (!fp)
	{
		__inf("CEDAR_FS WARNING : close NULL file\n");
		return -1;
	}
	tmpLogFile = (__cedar_fs_logging_t *)fp;
	old = tmpLogFile->level;
	tmpLogFile->level |= level;
	return old;
}

/* 
 * disable certain log level.
 */
int cedar_fs_clear_log_level(FILE *fp, int level)
{
	int old;
	__cedar_fs_logging_t *tmpLogFile;
	if (!fp)
	{
		__inf("CEDAR_FS WARNING : close NULL file\n");
		return -1;
	}
	tmpLogFile = (__cedar_fs_logging_t *)fp;
	old = tmpLogFile->level;
	tmpLogFile->level &= (~level);
	return old;
}

/**
 * cedar_fs_log_get_prefix - Default prefixes for logging levels
 * @level:	Log level to be prefixed
 *
 * Prefixing the logging output can make it easier to parse.
 *
 * Returns:  "string"  Prefix to be used
 */
static const char *cedar_fs_log_get_prefix(int level)
{
	const char *prefix;

	switch (level) 
	{
		case CEDAR_FS_ERROR:
			prefix = "Cedar fs error    : ";
			break;
			
		case CEDAR_FS_WARNING:
			prefix = "Cedar fs warning  : ";
			break;
			
		case CEDAR_FS_FREAD:
			prefix = "Cedar fs fread    : ";
			break;
			
		case CEDAR_FS_FSEEK:
			prefix = "Cedar fs fseek    : ";
			break;
			
		case CEDAR_FS_FTELL:
			prefix = "Cedar fs ftell    : ";
			break;
			
		default:
			prefix = "";
			break;
	}
	return prefix;
}

/**
 * cedar_fs_log - write cedar fs log information to logging file. 
 * 				- if logging file NULL, write to sieral directly.
 *
 * level	:	Level at which the line is logged
 * format	:	printf-style formatting string
 * ...		:	Arguments to be formatted
 *
 * Returns:  -1  Error occurred
 *            0  Message wasn't logged
 *          num  Number of output characters
 */
static char stream[1024];

/* use ARM libary */
extern int sprintf(char *buffer, const char *format, ...);
extern int vsnprintf(char * s, __size_t n, const char * format, va_list arg);
int cedar_fs_log(FILE *fp, int level, const char *format, ...)
{
	int ret;
	va_list args;
	int pos = 0;
	__cedar_fs_logging_t *tmpLogFile;
	
	if (!fp)
	{
		__inf("CEDAR_FS WARNING : close NULL file\n");
		return -1;
	}
	tmpLogFile = (__cedar_fs_logging_t *)fp;
	if (!(tmpLogFile->level & level))
	{
		return 0;							/* don't log this message */
	}
	
	/* get log prefix string */
	pos = sprintf(stream, "%s", cedar_fs_log_get_prefix(level));
	
	/* format arguments to stream buffer */
	va_start(args, format);
	ret = vsnprintf((stream + pos), 1024, format, args);
	va_end(args);
	
	eLIBs_fputs(stream, tmpLogFile->fp);
	return ret;
}

#endif		//CEDAR_FS_DEBUG

