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
* File   : cedar_fs_base.h
* Version: V1.0
* By     : Eric_wang
* Date   : 2011-2-18
* Description:
    作为内部共用的头文件
    作为基类使用
    子类中初始化，这里不提供初始化函数
********************************************************************************
*/
#ifndef _CEDAR_FS_BASE_H_
#define _CEDAR_FS_BASE_H_

typedef __s32   (* __pCBK_t )(void* /*p_arg*/);     /* call back function pointer                                   */

typedef struct tag_CEDARFS CedarFS;
//虚函数
typedef FILE*   (*CedarFS_fopen)(CedarFS *thiz, const char *path, const char *mode);   //打开文件,返回的是真正的文件指针
typedef int     (*CedarFS_fclose)(CedarFS *thiz);   //关闭文件
typedef int     (*CedarFS_fread)(CedarFS *thiz, void *buf, int size, int count);   //读文件
typedef int     (*CedarFS_fwrite)(CedarFS *thiz, void *buf, int size, int count);   //写文件
typedef int     (*CedarFS_fseek)(CedarFS *thiz, __s64 offset, int origin);   //fseek
typedef __s64   (*CedarFS_ftell)(CedarFS *thiz);   //ftell
typedef __s32   (*CedarFS_SetCacheSize)(CedarFS *thiz, int cache_size);   //适用于mode = CEDAR_FS_WORK_MODE_SECTALIGN等有cache的模式
typedef FILE*   (*CedarFS_GetFp)(CedarFS *thiz);   //得到真正的文件指针

//typedef __u32   (*CedarFS_fsize)(CedarFS *thiz);   //计算文件size
//typedef __s32   (*CedarFS_SetWorkMode)(CedarFS *thiz, __s32 mode);   //设置cedarfs的工作模式, mode = CEDAR_FS_WORK_MODE_SECTALIGN等
//typedef __s32   (*CedarFS_GetWorkMode)(CedarFS *thiz);
/*******************************************************************************
Function name: tag_CEDARFS
Members: 
    这里大部分函数接口都视作虚函数，但也有些callback函数不是, 所以需要初始化操作.
    因为初始化操作没有malloc内存，所以不需要exit函数
    
*******************************************************************************/
typedef struct tag_CEDARFS  //记录cedarfs工作模式和相关参数的struct
{
    __s32       cedar_fs_work_mode; //CEDAR_FS_WORK_MODE_SECTALIGN;用于debug
    //虚函数
    CedarFS_fopen           cedarfs_fopen;  //CEDAR_FS_WORK_MODE_SECTALIGN等带缓存的fs机制，会在这里malloc内存
    CedarFS_fclose          cedarfs_fclose;
    CedarFS_fread           cedarfs_fread;
    CedarFS_fwrite          cedarfs_fwrite;  //
    CedarFS_fseek           cedarfs_fseek;
    CedarFS_ftell           cedarfs_ftell;
    CedarFS_SetCacheSize    SetCacheSize;   //一般要求在fopen之前设置，否则后果难料
    CedarFS_GetFp           GetFp;          //得到真正的文件指针.
    //    CedarFS_fsize           fsize;
    //    CedarFS_SetWorkMode     SetWorkMode;
    //    CedarFS_GetWorkMode     GetWorkMode;
}CedarFS;
extern __s32 CedarFS_Init(CedarFS *thiz);
#endif  /* _CEDAR_FS_BASE_H_ */

