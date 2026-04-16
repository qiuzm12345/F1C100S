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
* File   : cedar_fs_sys.c
* Version: V1.0
* By     : Eric_wang
* Date   : 2011-2-18
* Description:
********************************************************************************
*/
#include "cedar_fs_s.h"
#include "cedar_fs_direct.h"
/*
*********************************************************************************************************
*                           CEDAR FILE OPEN
*
* Description: open cedar media file;
*
* Arguments  : path     media file path;
*              mode     open mode;
*
* Returns    : handle for the file operation;真正的fp
*               =   0, open media file failed;
*              !=   0, open media file successed;
* Note       : if we read some small block from file system frequently, the speed will
*              be very slow, so, we add an adapt layer to accelerate the access speed.
*********************************************************************************************************
*/
FILE* CEDAR_dfopen(CedarFS *thiz, const char *path, const char *mode)   //打开文件,返回的是真正的文件指针
{
    CedarFSDirect *pFSDirect = (CedarFSDirect*)thiz;
    if(!path || !mode)
    {
        WARNING("Parameter for open cedar file is invalid!\n");
        //goto _err0_cedar_fopen;
        return NULL;
    }
    pFSDirect->fp = fopen(path, mode);
    if(!pFSDirect->fp)
    {
        WARNING("Open cedar file failed!\n");
        //goto _err1_cedar_fopen;
    }
    return pFSDirect->fp;
}

/*
*********************************************************************************************************
*                           CEDAR FILE CLOSE
*
* Description: close cedar media file;
*
* Arguments  : fp       cedar file handle;
*
* Returns    : clsoe file result;
*               =   0, close file successed;
*               <   0, close file failed;
* Note       : if we read some small block from file system frequently, the speed will
*              be very slow, so, we add an adapt layer to accelerate the access speed.
*********************************************************************************************************
*/
int CEDAR_dfclose(CedarFS *thiz)   //关闭文件
{
    CedarFSDirect *pFSDirect = (CedarFSDirect*)thiz;
    //int   ret = EPDK_OK;
    if(!pFSDirect->fp)
    {
        WARNING("file handle is invalid when close cedar file!\n");
        return -1;
    }
    return fclose(pFSDirect->fp);
}


/*
*********************************************************************************************************
*                           READ CEDAR FILE DATA
*
* Description: read cedar media file;
*
* Arguments  : buf      buffer for store file data;
*              size     size of block for read;
*              count    block count for read;
*              fp       cedar file handle;
*
* Returns    : size of data read from file;
*
* Note       : if we read some small block from file system frequently, the speed will
*              be very slow, so, we add an adapt layer to accelerate the access speed.
*********************************************************************************************************
*/
int CEDAR_dfread(CedarFS *thiz, void *buf, int size, int count)   //读文件
{
    CedarFSDirect *pFSDirect = (CedarFSDirect*)thiz;
    if(!pFSDirect->fp || !size || !count)
    {
        WARNING("File handle or parameter is invalid when read file!\n");
        return 0;
    }
    return fread(buf, size, count, pFSDirect->fp);
}

/*
*********************************************************************************************************
*                           WRITE CEDAR FILE DATA
*
* Description: write cedar media file;
*
* Arguments  : buf      buffer for store file data;
*              size     size of block for write;
*              count    block count for write;
*              fp       cedar file handle;
*
* Returns    : size of data read from file;
*
* Note       : if we read some small block from file system frequently, the speed will
*              be very slow, so, we add an adapt layer to accelerate the access speed.
*********************************************************************************************************
*/
int CEDAR_dfwrite(CedarFS *thiz, void *buf, int size, int count)   //写文件
{
    CedarFSDirect *pFSDirect = (CedarFSDirect*)thiz;
    if(!pFSDirect->fp || !size || !count)
    {
        WARNING("File handle or parameter is invalid when write file!\n");
        return 0;
    }
    return fwrite(buf, size, count, pFSDirect->fp);
}


/*
*********************************************************************************************************
*                           SEEK CEDAR FILE POINTER
*
* Description: seek cedar media file;
*
* Arguments  : fp       cedar file handle;
*              offset   offset for seek file pointer;
*              origin   position mode for seek file pointer;
*
* Returns    : result;
*               =   0, seek cedar file pointer successed;
*              !=   0, seek cedar file pointer failed;
*
* Note       : if we read some small block from file system frequently, the speed will
*              be very slow, so, we add an adapt layer to accelerate the access speed.
*********************************************************************************************************
*/
int CEDAR_dfseek(CedarFS *thiz, __s64 offset, int origin)   //fseek
{
    CedarFSDirect *pFSDirect = (CedarFSDirect*)thiz;
    if(!pFSDirect->fp)
    {
        WARNING("File handle is invalid when read data!\n");
        return 0;
    }
    return fseek(pFSDirect->fp, offset, origin);
}

/*
*********************************************************************************************************
*                           TELL THE POSITION OF CEDAR FILE POINTER
*
* Description: tell the position of cedar media file;
*
* Arguments  : fp       cedar file handle;
*
* Returns    : result, file pointer position;
*
* Note       : if we read some small block from file system frequently, the speed will
*              be very slow, so, we add an adapt layer to accelerate the access speed.
*********************************************************************************************************
*/
__s64 CEDAR_dftell(CedarFS *thiz)   //ftell
{
    CedarFSDirect *pFSDirect = (CedarFSDirect*)thiz;
    if(!pFSDirect->fp)
    {
        WARNING("File handle is invalid when tell file pointer!\n");
        return -1;
    }
    return ftell(pFSDirect->fp);
}

__s32 CEDAR_dSetCacheSize(CedarFS *thiz, int cache_size)   //适用于mode = CEDAR_FS_WORK_MODE_SECTALIGN等有cache的模式
{
    return EPDK_OK;
}
FILE* CEDAR_dGetFp(CedarFS *thiz)   //得到真正的文件指针
{
    CedarFSDirect *pCedarFSAlign = (CedarFSDirect*)thiz;
    return pCedarFSAlign->fp;
}

CedarFSDirect* newCedarFSDirect()
{
    CedarFSDirect *pFSDirect = (CedarFSDirect*)malloc(sizeof(CedarFSDirect));
    if(NULL == pFSDirect)
    {
        WARNING("NewCedarFSDirect malloc fail\n");
        return NULL;
    }
    memset(pFSDirect, 0, sizeof(CedarFSDirect));
    CedarFS_Init((CedarFS*)pFSDirect);
    //先重新覆盖基类
    pFSDirect->CedarFSBase.cedar_fs_work_mode = CEDAR_FS_WORK_MODE_NO_CACHE;
    pFSDirect->CedarFSBase.cedarfs_fopen = CEDAR_dfopen;
    pFSDirect->CedarFSBase.cedarfs_fclose = CEDAR_dfclose;
    pFSDirect->CedarFSBase.cedarfs_fread = CEDAR_dfread;
    pFSDirect->CedarFSBase.cedarfs_fwrite = CEDAR_dfwrite;
    pFSDirect->CedarFSBase.cedarfs_fseek = CEDAR_dfseek;
    pFSDirect->CedarFSBase.cedarfs_ftell = CEDAR_dftell;
    pFSDirect->CedarFSBase.SetCacheSize = CEDAR_dSetCacheSize;
    pFSDirect->CedarFSBase.GetFp = CEDAR_dGetFp;

    //再初始化其他成员变量
    pFSDirect->fp = NULL;
    return pFSDirect;
}

void deleteCedarFSDirect(CedarFSDirect *pCedarFSDirect)
{
    free(pCedarFSDirect);
    return;
}


