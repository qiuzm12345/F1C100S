/*
*********************************************************************************************************
*                                                    eMOD
*                                   the Easy Portable/Player Operation System
*                                              mod_mmp sub-system
*
*                                    (c) Copyright 2008-2009, Kevin.Z China
*                                              All Rights Reserved
*
* File   : cedar_fs_align.h
* Version: V1.0
* By     : kevin.z
* Date   : 2009-2-2 8:37
*********************************************************************************************************
*/
#ifndef _CEDAR_FS_USR_DEF_H_
#define _CEDAR_FS_USR_DEF_H_
//#include "cedar_malloc.h"
//#include "mod_cedar_i.h"
#include "cedar_fs_base.h"

#define CEDAR_FS_STREAM_MAX_CACHESIZE 10*1024 

typedef struct
{
    __s32 seek_data_len;         /*当前seek buffer中的有效数据长度*/
    __s32 seek_write_offset;     /*写指针在seekbuffer中的offset*/
    __s32 cache_size;
    __u8 * cache_data;
}__cedar_fs_circle_buf_t;

typedef struct
{
    __u32 fp;        
    __u32 flag;
    __s64 file_pos;
    __s64 file_size;
    __cedar_fs_circle_buf_t cache_buf;
    __pCBK_t usr_fread;
    __pCBK_t usr_fwrite;
    __pCBK_t usr_fseek;
}__cedar_ufile_ptr_t;


//extern FILE     *CEDAR_ufopen(const char *path, const char *mode);
//extern int      CEDAR_ufclose(FILE *fp);
//extern int      CEDAR_ufread(void *buf, int size, int count, FILE *fp);
//extern int      CEDAR_ufseek(FILE *fp, __s64 offset, int origin);
//extern __s64    CEDAR_uftell(FILE *fp);
//extern void CEDAR_ufinit(void *fop);

typedef struct tag_CEDARFSUSRDEF  //记录cedarfs工作模式和相关参数的struct, 用户自定义
{
    CedarFS CedarFSBase;
    __cedar_ufile_ptr_t UFilePtr;
}CedarFSUsrDef;

extern CedarFSUsrDef* newCedarFSUsrDef(void);
extern void deleteCedarFSUsrDef(CedarFSUsrDef *pCedarFSUsrDef);

#endif //_CEDAR_FS_USR_DEF_H_

