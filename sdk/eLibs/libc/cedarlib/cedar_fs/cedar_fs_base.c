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
* File   : cedar_fs_base.c
* Version: V1.0
* By     : Eric_wang
* Date   : 2011-2-21
* Description:
********************************************************************************
*/
#include "cedar_fs_s.h"
#include "cedar_fs_base.h"
__s32 CedarFS_Init(CedarFS *thiz)
{
    memset(thiz, 0, sizeof(CedarFS));
    return EPDK_OK;
}

