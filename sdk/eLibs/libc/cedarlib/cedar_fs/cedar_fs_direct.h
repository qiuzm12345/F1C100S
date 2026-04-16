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
* File   : cedar_fs_direct.h
* Version: V1.0
* By     : Eric_wang
* Date   : 2011-2-18
* Description:
    直接使用系统提供的文件操作函数的类
********************************************************************************
*/
#ifndef _CEDAR_FS_DIRECT_H_
#define _CEDAR_FS_DIRECT_H_

#include "cedar_fs_base.h"

typedef struct tag_CEDARFSDIRECT  //记录cedarfs工作模式和相关参数的struct, byte align,字节对齐
{
    CedarFS CedarFSBase;
    FILE    *fp;
}CedarFSDirect;
extern CedarFSDirect* newCedarFSDirect(void);
extern void deleteCedarFSDirect(CedarFSDirect *pCedarFSDirect);

#endif  /* _CEDAR_FS_DIRECT_H_ */


