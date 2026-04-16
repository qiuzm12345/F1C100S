/*
*********************************************************************************************************
*                                                    eMOD
*                                   the Easy Portable/Player Operation System
*                                              mod_mmp sub-system
*
*                                    (c) Copyright 2008-2009, Kevin.Z China
*                                              All Rights Reserved
*
* File   : cedar_fs_usr_def.c
* Version: V1.0
* By     : xiechr
* Date   : 2009-6-12 11:38
*********************************************************************************************************
*/
#include "cedar_fs_s.h"
#include "cedar_fs_usr_def.h"
//#include "cedar_fs_debug.h"

__cedar_usr_file_op_t g_cedar_usr_fop;
void CEDAR_ufinit(void *fop)
{
    if (fop != NULL)
    {
        MEM_CPY((void *)&g_cedar_usr_fop, fop, sizeof(__cedar_usr_file_op_t));
    }
    else
    {
        WARNING("fatal error! cedar_fs_work_mode[%x] != CEDAR_FS_WORK_MODE_USER_DEFINED\n", CEDAR_fs_get_workmod());
        CEDAR_fs_set_workmod(CEDAR_FS_WORK_MODE_SECTALIGN);
    }
}

/// Seek flags, if not mannualy set and s->seek isn't NULL
/// MP_STREAM_SEEK is automaticly set
#define CEDAR_STREAM_SEEK_BW  2
#define CEDAR_STREAM_SEEK_FW  4
#define CEDAR_STREAM_SEEK  (CEDAR_STREAM_SEEK_BW|CEDAR_STREAM_SEEK_FW)
/** This is a HACK for live555 that does not respect the
    separation between stream an demuxer and thus is not
    actually a stream cache can not be used */
#define CEDAR_STREAM_NON_CACHEABLE 8

//static void _write_to_cache(__cedar_fs_circle_buf_t *pcache_buf, void *pBuf, __s32 nSize);
//static __s32 _read_from_cache(__cedar_fs_circle_buf_t *pcache_buf, __s32 offset, void *pBuf, __s32 nSize);
//static __s32 _read_from_usr_file(__cedar_ufile_ptr_t  *pCedarFile, void *pBuf, __s32 nSize);

/*
*********************************************************************************************************
*                           CEDAR FILE OPEN
*
* Description: open cedar media file;
*
* Arguments  : path     media file path;
*              mode     open mode;
*
* Returns    : handle for the file operation;
*               =   0, open media file failed;
*              !=   0, open media file successed;
* Note       : 
*********************************************************************************************************
*/
FILE* CEDAR_ufopen(CedarFS *thiz, const char *path, const char *mode)   //打开文件,返回的是一个数据结构
{
    CedarFSUsrDef   *pFSUsrDef = (CedarFSUsrDef*)thiz;
    __cedar_ufile_ptr_t  *tmpCedarFile = &pFSUsrDef->UFilePtr;
    WARNING("WRN:L%d(%s):\n", __LINE__, __FILE__);

    //request memory for cedar file handle
    //tmpCedarFile = (__cedar_ufile_ptr_t *)CEDAR_malloc(sizeof(__cedar_ufile_ptr_t));
    if(!tmpCedarFile)
    {
        WARNING("Request memory for cedar file handle failed!\n");
        goto _err_cedar_fopen;
    }
    //memset(tmpCedarFile, 0, sizeof(__cedar_ufile_ptr_t));

    //initialize file position information
    tmpCedarFile->file_pos = 0;
    tmpCedarFile->fp = g_cedar_usr_fop.fp;
    tmpCedarFile->file_size = g_cedar_usr_fop.file_size;
    tmpCedarFile->usr_fread = g_cedar_usr_fop.usr_fread;
    tmpCedarFile->usr_fwrite= g_cedar_usr_fop.usr_fwrite;
    tmpCedarFile->flag = g_cedar_usr_fop.flag;
    tmpCedarFile->usr_fseek = g_cedar_usr_fop.usr_fseek;

    if (tmpCedarFile->file_size == 0)
    {
        tmpCedarFile->file_size = 0xFFFFFF;
    }
    
    if ((tmpCedarFile->flag|CEDAR_STREAM_SEEK) == 0 || tmpCedarFile->usr_fseek == NULL)
    {
        tmpCedarFile->flag &= ~CEDAR_STREAM_SEEK;
        tmpCedarFile->usr_fseek = NULL;
    }
    
    tmpCedarFile->cache_buf.cache_data = malloc(CEDAR_FS_STREAM_MAX_CACHESIZE);
    if (tmpCedarFile->cache_buf.cache_data != NULL)
    {
        tmpCedarFile->cache_buf.cache_size = CEDAR_FS_STREAM_MAX_CACHESIZE;
    }
    
    WARNING("WRN:L%d(%s):\n", __LINE__, __FILE__);
    //return (FILE *)tmpCedarFile;
    return (FILE*)pFSUsrDef;

_err_cedar_fopen:
    return 0;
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
int CEDAR_ufclose(CedarFS *thiz)   //关闭文件
{
    CedarFSUsrDef   *pFSUsrDef = (CedarFSUsrDef*)thiz;
    __cedar_ufile_ptr_t  *tmpCedarFile = &pFSUsrDef->UFilePtr;
    WARNING("WRN:L%d(%s):\n", __LINE__, __FILE__);

    if(!tmpCedarFile)
    {
        WARNING("file handle is invalid when close cedar file!\n");
        return -1;
    }
    if (tmpCedarFile->cache_buf.cache_data != NULL)
    {
        free(tmpCedarFile->cache_buf.cache_data);
        tmpCedarFile->cache_buf.cache_data = NULL;
    }

    //release cedar file handle
    //CEDAR_free(tmpCedarFile);

    WARNING("WRN:L%d(%s):\n", __LINE__, __FILE__);
    return 0;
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
* Note       : use the callback function to read data.
*********************************************************************************************************
*/
int CEDAR_ufread(CedarFS *thiz, void *buf, int size, int count)   //读文件
{
    CedarFSUsrDef   *pFSUsrDef = (CedarFSUsrDef*)thiz;
    __cedar_ufile_ptr_t  *tmpCedarFile = &pFSUsrDef->UFilePtr;
    __s32               tmpCount;
    __cedar_usr_file_op_para_t tmp_para;
    
    if(!tmpCedarFile || !size || !count)
    {
        WARNING("File handle or parameter is invalid when read file!%x, size:%d, count:%d\n",tmpCedarFile,size,count);
        return 0;
    }
    tmp_para.fp = tmpCedarFile->fp;
    tmp_para.buffer = buf;
    tmp_para.pos = tmpCedarFile->file_pos;
    tmp_para.size = size * count;
    tmpCount = esKRNL_CallBack(tmpCedarFile->usr_fread, &tmp_para);
    
//    tmpCount = tmpCedarFile->usr_fread(tmpCedarFile->fp, tmpCedarFile->file_pos, buf, size*count);
    if (tmpCount != size * count)
    {
        WARNING("read end of file! read size:%d, size*count:%d\n",tmpCount, size*count);
    }

    tmpCedarFile->file_pos += tmpCount;
//    if (tmpCedarFile->file_pos >= tmpCedarFile->file_size)
//    {
//        tmpCedarFile->file_pos = tmpCedarFile->file_size - 1;
//    }
    if (tmpCedarFile->file_pos > tmpCedarFile->file_size)
    {
        WARNING("fatal error! pos[%x], size[%x]\n", tmpCedarFile->file_pos, tmpCedarFile->file_size);
        tmpCedarFile->file_pos = tmpCedarFile->file_size;
    }
    return tmpCount/size;
}

/*
*********************************************************************************************************
*                           WRITE CEDAR FILE DATA
*
* Description: write cedar media file;
*
* Arguments  : buf      buffer for store file data;
*              size     size of block for read;
*              count    block count for read;
*              fp       cedar file handle;
*
* Returns    : size of data read from file;
*
* Note       : use the callback function to read data.
*********************************************************************************************************
*/
int CEDAR_ufwrite(CedarFS *thiz, void *buf, int size, int count)   //读文件
{
    
    CedarFSUsrDef   *pFSUsrDef = (CedarFSUsrDef*)thiz;
    __cedar_ufile_ptr_t  *tmpCedarFile = &pFSUsrDef->UFilePtr;
    __s32               tmpCount;
    __cedar_usr_file_op_para_t tmp_para;
    
    if(!tmpCedarFile || !size || !count)
    {
        WARNING("File handle or parameter is invalid when write file!%x, size:%d, count:%d\n",tmpCedarFile,size,count);
        return 0;
    }
    tmp_para.fp = tmpCedarFile->fp;
    tmp_para.buffer = buf;
    tmp_para.pos = tmpCedarFile->file_pos;
    tmp_para.size = size * count;
    tmpCount = esKRNL_CallBack(tmpCedarFile->usr_fwrite, &tmp_para);
    
//    tmpCount = tmpCedarFile->usr_fread(tmpCedarFile->fp, tmpCedarFile->file_pos, buf, size*count);
    if (tmpCount != size * count)
    {
        WARNING("write end of file! write size:%d, size*count:%d\n",tmpCount, size*count);
    }

    tmpCedarFile->file_pos += tmpCount;
//    if (tmpCedarFile->file_pos >= tmpCedarFile->file_size)
//    {
//        tmpCedarFile->file_pos = tmpCedarFile->file_size - 1;
//    }
    if (tmpCedarFile->file_pos > tmpCedarFile->file_size)
    {
        WARNING("fatal error! pos[%x], size[%x]\n", tmpCedarFile->file_pos, tmpCedarFile->file_size);
        tmpCedarFile->file_pos = tmpCedarFile->file_size;
    }
    return tmpCount/size;
    
//    WARNING("when cedar_fs_work_mode = CEDAR_FS_WORK_MODE_USER_DEFINED, CEDAR_ufwrite() is unsuccessful!\n");
//    return 0;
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
* Note       : only set the file position .
*********************************************************************************************************
*/
int CEDAR_ufseek(CedarFS *thiz, __s64 offset, int origin)   //fseek
{
    CedarFSUsrDef   *pFSUsrDef = (CedarFSUsrDef*)thiz;
    __cedar_ufile_ptr_t  *tmpCedarFile = &pFSUsrDef->UFilePtr;
    __s64 tmpOffset = tmpCedarFile->file_pos;
    
    if(!tmpCedarFile)
    {
        WARNING("File handle is invalid when read data!\n");
        return 0;
    }
    
    //calcute seek offset and adjust file position
    switch (origin) 
    {
        case SEEK_CUR :
            tmpOffset += offset;
            break;

        case SEEK_END :
            tmpOffset = tmpCedarFile->file_size + offset;
            break;
            
        case SEEK_SET :
            tmpOffset = offset;
            break;
            
        default      : 
            WARNING("parameter is invalid when seek file pointer!\n");
            return -1;
    }
    if ((tmpOffset < 0) || (tmpOffset > tmpCedarFile->file_size))
    {
        WARNING("seek file pointer failed\n");
        return -1;
    }
    tmpCedarFile->file_pos = tmpOffset;
    
    return 0;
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
* Note       : 
*********************************************************************************************************
*/
__s64 CEDAR_uftell(CedarFS *thiz)   //ftell
{
    CedarFSUsrDef   *pFSUsrDef = (CedarFSUsrDef*)thiz;
    __cedar_ufile_ptr_t  *tmpCedarFile = &pFSUsrDef->UFilePtr;

    if(!tmpCedarFile)
    {
        WARNING("File handle is invalid when tell file pointer!\n");
        return -1;
    }
    return (tmpCedarFile->file_pos);
}
__s32 CEDAR_uSetCacheSize(CedarFS *thiz, int cache_size)   //适用于mode = CEDAR_FS_WORK_MODE_SECTALIGN等有cache的模式
{
    return EPDK_OK;
}
FILE* CEDAR_uGetFp(CedarFS *thiz)   //得到真正的文件指针
{
    CedarFSUsrDef *pCedarFSNormal = (CedarFSUsrDef*)thiz;
    __cedar_ufile_ptr_t  *tmpCedarFile = &pCedarFSNormal->UFilePtr;
    return (FILE*)tmpCedarFile->fp;
}

/*
*********************************************************************************************************
*                           INITIAL THE USER DEFINED OPERATION
*
* Description: initial the user defined operation;
*
* Arguments  : fop       user defined operation;
*
* Returns    : 
*
*********************************************************************************************************
*/
CedarFSUsrDef* newCedarFSUsrDef()
{
    CedarFSUsrDef *pFSUsrDef = (CedarFSUsrDef*)malloc(sizeof(CedarFSUsrDef));
    if(NULL == pFSUsrDef)
    {
        WARNING("NewCedarFSUsrDef malloc fail\n");
        return NULL;
    }
    memset(pFSUsrDef, 0, sizeof(CedarFSUsrDef));
    CedarFS_Init((CedarFS*)pFSUsrDef);
    //先重新覆盖基类
    pFSUsrDef->CedarFSBase.cedar_fs_work_mode = CEDAR_FS_WORK_MODE_USER_DEFINED;
    pFSUsrDef->CedarFSBase.cedarfs_fopen = CEDAR_ufopen;
    pFSUsrDef->CedarFSBase.cedarfs_fclose = CEDAR_ufclose;
    pFSUsrDef->CedarFSBase.cedarfs_fread = CEDAR_ufread;
    pFSUsrDef->CedarFSBase.cedarfs_fwrite = CEDAR_ufwrite;
    pFSUsrDef->CedarFSBase.cedarfs_fseek = CEDAR_ufseek;
    pFSUsrDef->CedarFSBase.cedarfs_ftell = CEDAR_uftell;
    pFSUsrDef->CedarFSBase.SetCacheSize = CEDAR_uSetCacheSize;
    pFSUsrDef->CedarFSBase.GetFp = CEDAR_uGetFp;

    //再初始化其他成员变量
    memset(&pFSUsrDef->UFilePtr, 0, sizeof(__cedar_ufile_ptr_t));
    return pFSUsrDef;
}

void deleteCedarFSUsrDef(CedarFSUsrDef *pCedarFSUsrDef)
{
    free(pCedarFSUsrDef);
    return;
}


#if 0
FILE* CEDAR_ufopen0(const char *path, const char *mode)
{
    __cedar_ufile_ptr_t  *tmpCedarFile;
    eLIBs_printf("WRN:L%d(%s):\n", __LINE__, __FILE__);

    //request memory for cedar file handle
    tmpCedarFile = (__cedar_ufile_ptr_t *)CEDAR_malloc(sizeof(__cedar_ufile_ptr_t));
    if(!tmpCedarFile)
    {
        WARNING("Request memory for cedar file handle failed!\n");
        goto _err_cedar_fopen;
    }
    memset(tmpCedarFile, 0, sizeof(__cedar_ufile_ptr_t));

    //initialize file position information
    tmpCedarFile->file_pos = 0;
    tmpCedarFile->fp = g_cedar_usr_fop.fp;
    tmpCedarFile->file_size = g_cedar_usr_fop.file_size;
    tmpCedarFile->usr_fread = g_cedar_usr_fop.usr_fread;
    tmpCedarFile->flag = g_cedar_usr_fop.flag;
    tmpCedarFile->usr_fseek = g_cedar_usr_fop.usr_fseek;

    if (tmpCedarFile->file_size == 0)
    {
        tmpCedarFile->file_size = 0xFFFFFF;
    }
    
    if ((tmpCedarFile->flag|CEDAR_STREAM_SEEK) == 0 || tmpCedarFile->usr_fseek == NULL)
    {
        tmpCedarFile->flag &= ~CEDAR_STREAM_SEEK;
        tmpCedarFile->usr_fseek = NULL;
    }
    
    tmpCedarFile->cache_buf.cache_data = CEDAR_malloc(CEDAR_FS_STREAM_MAX_CACHESIZE);
    if (tmpCedarFile->cache_buf.cache_data != NULL)
    {
        tmpCedarFile->cache_buf.cache_size = CEDAR_FS_STREAM_MAX_CACHESIZE;
    }
    
    eLIBs_printf("WRN:L%d(%s):\n", __LINE__, __FILE__);
    return (FILE *)tmpCedarFile;

_err_cedar_fopen:
    return 0;
}

int CEDAR_ufclose0(FILE *fp)
{
    __cedar_ufile_ptr_t  *tmpCedarFile;
    eLIBs_printf("WRN:L%d(%s):\n", __LINE__, __FILE__);

    if(!fp)
    {
        WARNING("file handle is invalid when close cedar file!\n");
        return -1;
    }
    tmpCedarFile = (__cedar_ufile_ptr_t *)fp;
    if (tmpCedarFile->cache_buf.cache_data != NULL)
    {
        CEDAR_free(tmpCedarFile->cache_buf.cache_data);
        tmpCedarFile->cache_buf.cache_data = NULL;
    }

    //release cedar file handle
    CEDAR_free(tmpCedarFile);

    eLIBs_printf("WRN:L%d(%s):\n", __LINE__, __FILE__);
    return 0;
}

int CEDAR_ufread0(void *buf, int size, int count, FILE *fp)
{
    __s32               tmpCount;
    __cedar_ufile_ptr_t  *tmpCedarFile = (__cedar_ufile_ptr_t *)fp;
    __cedar_usr_file_op_para_t tmp_para;
    
    if(!tmpCedarFile || !size || !count)
    {
        WARNING("File handle or parameter is invalid when read file!%x, size:%d, count:%d\n",tmpCedarFile,size,count);
        return 0;
    }
    tmp_para.fp = tmpCedarFile->fp;
    tmp_para.buffer = buf;
    tmp_para.pos = tmpCedarFile->file_pos;
    tmp_para.size = size * count;
    tmpCount = esKRNL_CallBack(tmpCedarFile->usr_fread, &tmp_para);
    
//    tmpCount = tmpCedarFile->usr_fread(tmpCedarFile->fp, tmpCedarFile->file_pos, buf, size*count);
    if (tmpCount != size * count)
    {
        WARNING("read end of file! read size:%d, size*count:%d\n",tmpCount, size*count);
    }

    tmpCedarFile->file_pos += tmpCount;
    if (tmpCedarFile->file_pos >= tmpCedarFile->file_size)
    {
        tmpCedarFile->file_pos = tmpCedarFile->file_size - 1;
    }
    return tmpCount/size;
}

int CEDAR_ufseek0(FILE *fp, __s64 offset, int origin)
{
    __cedar_ufile_ptr_t  *tmpCedarFile = (__cedar_ufile_ptr_t *)fp;
    __s64 tmpOffset = tmpCedarFile->file_pos;
    
    if(!tmpCedarFile)
    {
        WARNING("File handle is invalid when read data!\n");
        return 0;
    }
    
    //calcute seek offset and adjust file position
    switch (origin) 
    {
        case SEEK_CUR :
            tmpOffset += offset;
            break;

        case SEEK_END :
            tmpOffset = tmpCedarFile->file_size + offset;
            break;
            
        case SEEK_SET :
            tmpOffset = offset;
            break;
            
        default      : 
            WARNING("parameter is invalid when seek file pointer!\n");
            return -1;
    }
    if ((tmpOffset < 0) || (tmpOffset > tmpCedarFile->file_size))
    {
        WARNING("seek file pointer failed\n");
        return -1;
    }
    tmpCedarFile->file_pos = tmpOffset;
    
    return 0;
}

__s64 CEDAR_uftell0(FILE *fp)
{
    __cedar_ufile_ptr_t  *tmpCedarFile = (__cedar_ufile_ptr_t *)fp;

    if(!tmpCedarFile)
    {
        WARNING("File handle is invalid when tell file pointer!\n");
        return -1;
    }
    return (tmpCedarFile->file_pos);
}
#endif 

#if 0
/*
*********************************************************************************************************
*                       _read_from_usr_file
*
*Description: read data through usr defined fread func.
*
*Arguments  : pCedarFile       file information handle;
*             pBuf          data buf addr;
*             nSize         the size of data.
*
*Return     : none
*********************************************************************************************************
*/
static __s32 _read_from_usr_file(__cedar_ufile_ptr_t  *pCedarFile, void *pBuf, __s32 nSize)
{
    __s32 tmpCount;
    __cedar_usr_file_op_para_t tmp_para;
    
    if(!pCedarFile || !nSize || !pBuf)
    {
        WARNING("File handle or parameter is invalid when read file!%x, size:%d, count:%d\n",pCedarFile,nSize,pBuf);
        return 0;
    }
    tmp_para.fp = pCedarFile->fp;
    tmp_para.buffer = pBuf;
    tmp_para.pos = pCedarFile->file_pos;
    tmp_para.size = nSize;
    tmpCount = esKRNL_CallBack(pCedarFile->usr_fread, &tmp_para);
    
//    tmpCount = tmpCedarFile->usr_fread(tmpCedarFile->fp, tmpCedarFile->file_pos, buf, size*count);
    if (tmpCount != nSize)
    {
        WARNING("read end of file! read size:%d, nSize:%d\n",tmpCount, nSize);
    }

    pCedarFile->file_pos += tmpCount;
    if (pCedarFile->file_pos >= pCedarFile->file_size)
    {
        pCedarFile->file_pos = pCedarFile->file_size - 1;
    }
    _write_to_cache(&pCedarFile->cache_buf, pBuf, nSize);
    return nSize;

}


/*
*********************************************************************************************************
*                       _write_to_cache
*
*Description: backup the data to cache.
*
*Arguments  : 
*             pcache_buf       cache_buf information handle;
*             pBuf          data to be backup;
*             nSize         the size of data.
*
*Return     : none
*********************************************************************************************************
*/
static void _write_to_cache(__cedar_fs_circle_buf_t *pcache_buf, void *pBuf, __s32 nSize)
{
    __u32 dstSize0;
    __u8 *pdstPtr0;
    __u8 *psrcPtr = pBuf;
    __u32 srcSize = nSize;
    __s32 datalen = pcache_buf->seek_data_len;
    __s32 buflen = pcache_buf->cache_size;

    if(!pBuf || !nSize || (buflen == 0))
    {
        __wrn("No data need be backup!\n");
        return ;
    }

    //calculate current free buffer status
    pdstPtr0 = pcache_buf->cache_data + pcache_buf->seek_write_offset;
    dstSize0 = buflen - pcache_buf->seek_write_offset;

    if(srcSize > buflen)
    {
        psrcPtr += (srcSize - buflen);
        srcSize = buflen;
        
        pdstPtr0 = pcache_buf->cache_data;
        dstSize0 = srcSize;
        pcache_buf->seek_write_offset = 0;

    }

    if(dstSize0 >= srcSize)
    {
        eLIBs_memcpy(pdstPtr0, psrcPtr, srcSize);
    }
    else
    {
        eLIBs_memcpy(pdstPtr0, psrcPtr, dstSize0);
        eLIBs_memcpy(pcache_buf->cache_data, psrcPtr + dstSize0, srcSize - dstSize0);
    }
    datalen += srcSize;
    datalen = (datalen > buflen)?buflen:datalen;
    pcache_buf->seek_write_offset += srcSize;
    if (pcache_buf->seek_write_offset >= buflen)
    {
        pcache_buf->seek_write_offset -= buflen;
    }
    pcache_buf->seek_data_len = datalen;

    return;
}



/*
*********************************************************************************************************
*                       _read_from_seek_buffer
*
*Description: backup the data to seek buffer.
*
*Arguments  : pDevInf       audio file information handle;
*             pBuf          data to be backup;
*             nSize         the size of data.
*
*Return     : none
*********************************************************************************************************
*/
static __s32 _read_from_cache(__cedar_fs_circle_buf_t *pcache_buf, __s32 offset, void *pBuf, __s32 nSize)
{
    __u32 tmpSize0;
    __u8 *tmpPtr0;

    if (nSize == 0)
    {
        return 0;
    }
    //get file data
    if ((offset >= 0) || (nSize > pcache_buf->seek_data_len))
    {
        WARNING("read from seek buffer err!\n");
        return 0;
    }

    tmpPtr0 = pcache_buf->cache_data + pcache_buf->seek_write_offset;
    tmpPtr0 += offset;
    if (tmpPtr0 < pcache_buf->cache_data)
    {
        tmpPtr0 += pcache_buf->cache_size;
    }
    tmpSize0 = pcache_buf->cache_size - (tmpPtr0 - pcache_buf->cache_data);

    if(tmpSize0 >= nSize)
    {
        eLIBs_memcpy(pBuf, tmpPtr0, nSize);
    }
    else
    {
        eLIBs_memcpy(pBuf, tmpPtr0, tmpSize0);
        eLIBs_memcpy((__u8 *)pBuf + tmpSize0, pcache_buf->cache_data, nSize - tmpSize0);
    }
    return nSize;
    
}
#endif

