/*
*********************************************************************************************************
*                                                    eMOD
*                                   the Easy Portable/Player Operation System
*                                              mod_mmp sub-system
*
*                                    (c) Copyright 2008-2009, Kevin.Z China
*                                              All Rights Reserved
*
* File   : cedar_fs_normal.c
* Version: V1.0
* By     : kevin
* Date   : 2009-2-2 11:38
* Description:
    普通fs缓存模式，因为没有考虑扇区对齐,所以读取方面会慢很多。目前基本放弃
    使用了。
*********************************************************************************************************
*/
#include "cedar_fs_s.h"
#include "cedar_fs_normal.h"

//#define CEDAR_FS_CACHE_SIZE     (1024 * 64)
//extern __s32    CEDAR_FS_CACHE_SIZE;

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
FILE* CEDAR_nfopen(CedarFS *thiz, const char *path, const char *mode)   //打开文件,返回的是真正的文件指针
{
    CedarFSNormal *pFSNormal = (CedarFSNormal*)thiz;
    __cedar_nfile_ptr_t  *tmpCedarFile = &pFSNormal->NFilePtr;

    if(!path || !mode)
    {
        WARNING("Parameter for open cedar file is invalid!\n");
        goto _err0_cedar_fopen;
    }

    //request memory for cedar file handle
    //tmpCedarFile = (__cedar_nfile_ptr_t *)CEDAR_malloc(sizeof(__cedar_nfile_ptr_t));
//    if(!tmpCedarFile)
//    {
//        WARNING("Request memory for cedar file handle failed!\n");
//        goto _err0_cedar_fopen;
//    }
    //memset(tmpCedarFile, 0, sizeof(__cedar_nfile_ptr_t));

    //open cedar file from file system
    tmpCedarFile->fp = fopen(path, mode);
    if(!tmpCedarFile->fp)
    {
        WARNING("Open cedar file failed!\n");
        goto _err1_cedar_fopen;
    }

    //request memory for cache file data
    tmpCedarFile->cache = PHY_MALLOC(tmpCedarFile->buf_size, 1024);
    if(!tmpCedarFile->cache)
    {
        WARNING("Request memory for cedar fs cache failed!\n");
        goto _err2_cedar_fopen;
    }
    //tmpCedarFile->buf_size = CEDAR_FS_CACHE_SIZE;

    tmpCedarFile->file_pst  = ftell(tmpCedarFile->fp);  //一般是0
    tmpCedarFile->cache_pst = tmpCedarFile->file_pst;
    tmpCedarFile->cur_ptr   = tmpCedarFile->cache;
    tmpCedarFile->left_len  = 0;

    fseek(tmpCedarFile->fp, 0, SEEK_END);
    tmpCedarFile->file_size = ftell(tmpCedarFile->fp);
    fseek(tmpCedarFile->fp, tmpCedarFile->file_pst, SEEK_SET);

    return (FILE *)tmpCedarFile->fp;

_err2_cedar_fopen:
    fclose(tmpCedarFile->fp);
_err1_cedar_fopen:
    //CEDAR_free(tmpCedarFile);
_err0_cedar_fopen:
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
int CEDAR_nfclose(CedarFS *thiz)   //关闭文件
{
    CedarFSNormal *pFSNormal = (CedarFSNormal*)thiz;
    __cedar_nfile_ptr_t  *tmpCedarFile = &pFSNormal->NFilePtr;
    int   ret = EPDK_OK;
    if(!tmpCedarFile->fp)
    {
        WARNING("file handle is invalid when close cedar file!\n");
        return -1;
    }

    //release cache buffer
    //tmpCedarFile = (__cedar_nfile_ptr_t *)fp;
    if(tmpCedarFile->cache)
    {
        PHY_FREE(tmpCedarFile->cache);
        tmpCedarFile->cache = NULL;
    }

    //close file handle
    if(tmpCedarFile->fp)
    {
        if((ret = fclose(tmpCedarFile->fp))!=EPDK_OK)
        {
            WARNING("eLIBs_fclose FAIL, [%d]\n", ret);
        }
        tmpCedarFile->fp = 0;
    }

    //release cedar file handle
    //CEDAR_free(tmpCedarFile);

    return ret;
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
int CEDAR_nfwrite(CedarFS *thiz, void *buf, int size, int count)   //读文件
{
    
    WARNING("when cedar_fs_work_mode = CEDAR_FS_WORK_MODE_BYTEALIGN, CEDAR_nfwrite() is unsuccessful!\n");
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
* Note       : if we read some small block from file system frequently, the speed will
*              be very slow, so, we add an adapt layer to accelerate the access speed.
*********************************************************************************************************
*/
int CEDAR_nfread(CedarFS *thiz, void *buf, int size, int count)   //读文件
{
    CedarFSNormal *pFSNormal = (CedarFSNormal*)thiz;
    __cedar_nfile_ptr_t  *tmpCedarFile = &pFSNormal->NFilePtr;
    __s32               tmpDataSize;    //还要读取的字节数
    __s32               tmpCount;
#if 0
    __s32               tmpOffset;
#endif
    __u8                *tmpUsrPtr; //在buf的当前的位置
    //__cedar_nfile_ptr_t  *tmpCedarFile = (__cedar_nfile_ptr_t *)fp;

    if(!tmpCedarFile->fp || !size || !count)
    {
        WARNING("File handle or parameter is invalid when read file!\n");
        return 0;
    }

    tmpDataSize = size * count;

#if 0
    //check if size of user need is larger than cache size, if so, read file data
    //to user buffer directly
    if(tmpDataSize >= CEDAR_FS_CACHE_SIZE)
    {
        //seek file pointer to the position that user accessing
        tmpOffset = tmpCedarFile->cache_pst - tmpCedarFile->file_pst;
        if(eLIBs_fllseek(tmpCedarFile->fp, tmpOffset, SEEK_CUR))
        {
            WARNING("Seek file pointer failed when read file!\n");
            return 0;
        }
        //flush cache and calculate the cedar file handle parameter
        tmpCedarFile->cur_ptr = tmpCedarFile->cache;
        tmpCedarFile->left_len = 0;

        //read file data to user buffer directly
        tmpCount = eLIBs_fread(buf, size, count, tmpCedarFile->fp);
        //set file position and cache file position
        tmpCedarFile->file_pst = eLIBs_flltell(tmpCedarFile->fp);
        tmpCedarFile->cache_pst = tmpCedarFile->file_pst;
        return tmpCount;
    }
#else
//如果要读的字节数超出left_len和cache_size的总和，直接读取
    if(tmpDataSize >= tmpCedarFile->left_len + tmpCedarFile->buf_size)
    {
        tmpUsrPtr = (__u8 *)buf;
        //read left cache
        if(tmpCedarFile->left_len)
        {
            memcpy(tmpUsrPtr, tmpCedarFile->cur_ptr, tmpCedarFile->left_len);
            tmpUsrPtr += tmpCedarFile->left_len;
            tmpDataSize -= tmpCedarFile->left_len;
        }
        //flush file data cache
        tmpCedarFile->cur_ptr = tmpCedarFile->cache;
        tmpCedarFile->cache_pst = tmpCedarFile->file_pst;
        tmpCedarFile->left_len = 0;
        //read file data to user buffer derectly.
        tmpCount = fread(tmpUsrPtr, 1, tmpDataSize, tmpCedarFile->fp);
        if(tmpCount < 0)
        {
            WARNING("fread [%d] bytes\n", tmpCount);
            return 0;
        }
        //set file position and cache file postion
        tmpCedarFile->file_pst = ftell(tmpCedarFile->fp);
        tmpCedarFile->cache_pst = tmpCedarFile->file_pst;
        tmpDataSize -= tmpCount;//还有多少字节没有读。这里一般是0
        tmpCount = (size * count - tmpDataSize)/size;
        return tmpCount;
    }
#endif
//需要使用cache了，可以确定再读64k字节，就一定可以读完要读的字节数
    tmpUsrPtr = (__u8 *)buf;

    //check if data is enough for user, or, need read data from file
    //如果cache里现有的字节数不够，那么先读完,再读满cache，或者读完文件
    if(tmpCedarFile->left_len < tmpDataSize)
    {
        if(tmpCedarFile->left_len)
        {
            //copy the left data to user buffer first
            memcpy(tmpUsrPtr, tmpCedarFile->cur_ptr, tmpCedarFile->left_len);
            tmpUsrPtr += tmpCedarFile->left_len;
            tmpDataSize -= tmpCedarFile->left_len;
        }

        //flush file data cache
        tmpCedarFile->cur_ptr = tmpCedarFile->cache;
        tmpCedarFile->cache_pst = tmpCedarFile->file_pst;
        tmpCedarFile->left_len = 0;

        //read file data to buffer
        if (tmpCedarFile->file_size - tmpCedarFile->file_pst < tmpCedarFile->buf_size)  //CEDAR_FS_CACHE_SIZE
        {
            tmpCount = fread(tmpCedarFile->cache,
                                   1,
                                   tmpCedarFile->file_size - tmpCedarFile->file_pst,
                                   tmpCedarFile->fp);
        }
        else
        {
            tmpCount = fread(tmpCedarFile->cache,
                                   1,
                                   tmpCedarFile->buf_size, //CEDAR_FS_CACHE_SIZE,
                                   tmpCedarFile->fp);
        }
        if(tmpCount < 0)
        {
            WARNING("fread [%d] bytes\n", tmpCount);
            return 0;
        }
        //update file handle parameter
        //tmpCedarFile->cur_ptr = tmpCedarFile->cache;  //已经赋过值了
        tmpCedarFile->file_pst += tmpCount;
        tmpCedarFile->left_len = tmpCount;
    }
    //现在cache里的数据一定足够读取了，除非文件已经读完
    //copy data to user buffer
    if(tmpCedarFile->left_len >= tmpDataSize)
    {
        //copy the data to user buffer
        memcpy(tmpUsrPtr, tmpCedarFile->cur_ptr, tmpDataSize);
        //update file handle parameter
        tmpCedarFile->cache_pst  += tmpDataSize;
        tmpCedarFile->cur_ptr    += tmpDataSize;
        tmpCedarFile->left_len   -= tmpDataSize;
        tmpCount = count;
    }
    else    //这种情况就是文件读完了，数据不够才会遇到
    {
        if(tmpCedarFile->left_len)
        {
            //copy the data to user buffer
            memcpy(tmpUsrPtr, tmpCedarFile->cur_ptr, tmpCedarFile->left_len);
            //update file handle parameter
            tmpCedarFile->cache_pst  = tmpCedarFile->file_pst;
            tmpCedarFile->cur_ptr    = tmpCedarFile->cache;
            tmpDataSize -= tmpCedarFile->left_len;//还有多少字节没有读。
            tmpCedarFile->left_len   = 0;
        }

        tmpCount = ((size * count) - tmpDataSize) / size;
    }

    return tmpCount;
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
int CEDAR_nfseek(CedarFS *thiz, __s64 offset, int origin)   //fseek
{
    CedarFSNormal *pFSNormal = (CedarFSNormal*)thiz;
    __cedar_nfile_ptr_t  *tmpCedarFile = &pFSNormal->NFilePtr;
    __s64   tmpCPos;    //用户在cache读到的地方在文件中的映射位置
    __s64   tmpSeekOffset;  //fseek的目的地相对于用户在cahce里读到的地方的偏移量
    __s64   cacheOffset;    //当前读到的位置在cache中的偏移量
    if(!tmpCedarFile->fp)
    {
        WARNING("File handle is invalid when read data!\n");
        return 0;
    }
    tmpCPos = tmpCedarFile->file_pst - tmpCedarFile->left_len;
    //calcute seek offset and adjust file position
    switch (origin)
    {
        case SEEK_CUR :
            tmpSeekOffset = offset;
            break;

        case SEEK_END : //不管SEEK_END,SEEK_SET，offset为负都表示向文件头靠近
            tmpSeekOffset = tmpCedarFile->file_size - tmpCPos + offset;
            break;
            
        case SEEK_SET :
            tmpSeekOffset = offset - tmpCPos;
            break;
            
        default      : 
            WARNING("parameter is invalid when seek file pointer!\n");
            return -1;
    }

    //判断fseek的目的地是否超出了cache的范围
    cacheOffset = (__s64)(tmpCedarFile->cur_ptr - tmpCedarFile->cache);
    if(cacheOffset + tmpSeekOffset < 0 || tmpCedarFile->left_len <= tmpSeekOffset)  //超出了cache范围
    {
        if(tmpCedarFile->left_len > 0)
        {
            tmpSeekOffset -= tmpCedarFile->left_len;    //把tmpSeekOffset变为真正的相对于文件指针的偏移量
        }
        //seek file pointer directly
        if(fseek(tmpCedarFile->fp, tmpSeekOffset, SEEK_CUR))
        {
            //seek file pointer failed, need not invalid cache
            WARNING("cedar_nfseek: fseek fail\n");
            return -1;
        }
        //重新配置cache的描述变量
        tmpCedarFile->cur_ptr = tmpCedarFile->cache;
        tmpCedarFile->left_len = 0;
        tmpCedarFile->file_pst += tmpSeekOffset;
        tmpCedarFile->cache_pst = tmpCedarFile->file_pst;
    }
    else
    {
        tmpCedarFile->cur_ptr += tmpSeekOffset;
        tmpCedarFile->left_len -= tmpSeekOffset;
        tmpCedarFile->cache_pst +=  tmpSeekOffset;
    }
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
* Note       : if we read some small block from file system frequently, the speed will
*              be very slow, so, we add an adapt layer to accelerate the access speed.
*********************************************************************************************************
*/
__s64 CEDAR_nftell(CedarFS *thiz)   //ftell
{
    CedarFSNormal *pFSNormal = (CedarFSNormal*)thiz;
    __cedar_nfile_ptr_t  *tmpCedarFile = &pFSNormal->NFilePtr;

    if(!tmpCedarFile)
    {
        WARNING("File handle is invalid when tell file pointer!\n");
        return -1;
    }

    return tmpCedarFile->cache_pst;
}

__s32 CEDAR_nSetCacheSize(CedarFS *thiz, int cache_size)   //适用于mode = CEDAR_FS_WORK_MODE_SECTALIGN等有cache的模式
{
    CedarFSNormal *pCedarFSNormal = (CedarFSNormal*)thiz;
    pCedarFSNormal->NFilePtr.buf_size = cache_size;
    return EPDK_OK;
}
FILE* CEDAR_nGetFp(CedarFS *thiz)   //得到真正的文件指针
{
    CedarFSNormal *pCedarFSNormal = (CedarFSNormal*)thiz;
    __cedar_nfile_ptr_t  *tmpCedarFile = &pCedarFSNormal->NFilePtr;
    return tmpCedarFile->fp;
}

CedarFSNormal* newCedarFSNormal()
{
    CedarFSNormal *pFSNormal = (CedarFSNormal*)malloc(sizeof(CedarFSNormal));
    if(NULL == pFSNormal)
    {
        WARNING("NewCedarFSNormal malloc fail\n");
        return NULL;
    }
    memset(pFSNormal, 0, sizeof(CedarFSNormal));
    CedarFS_Init((CedarFS*)pFSNormal);
    //先重新覆盖基类
    pFSNormal->CedarFSBase.cedar_fs_work_mode = CEDAR_FS_WORK_MODE_BYTEALIGN;
    pFSNormal->CedarFSBase.cedarfs_fopen = CEDAR_nfopen;
    pFSNormal->CedarFSBase.cedarfs_fclose = CEDAR_nfclose;
    pFSNormal->CedarFSBase.cedarfs_fread = CEDAR_nfread;
    pFSNormal->CedarFSBase.cedarfs_fwrite = CEDAR_nfwrite;
    pFSNormal->CedarFSBase.cedarfs_fseek = CEDAR_nfseek;
    pFSNormal->CedarFSBase.cedarfs_ftell = CEDAR_nftell;
    pFSNormal->CedarFSBase.SetCacheSize = CEDAR_nSetCacheSize;
    pFSNormal->CedarFSBase.GetFp = CEDAR_nGetFp;

    //再初始化其他成员变量
    memset(&pFSNormal->NFilePtr, 0, sizeof(__cedar_nfile_ptr_t));
    return pFSNormal;
}

void deleteCedarFSNormal(CedarFSNormal *pCedarFSNormal)
{
    free(pCedarFSNormal);
    return;
}

#if 0
FILE* CEDAR_nfopen0(const char *path, const char *mode)
{
    __cedar_nfile_ptr_t  *tmpCedarFile;

    if(!path || !mode)
    {
        WARNING("Parameter for open cedar file is invalid!\n");
        goto _err0_cedar_fopen;
    }

    //request memory for cedar file handle
    tmpCedarFile = (__cedar_nfile_ptr_t *)CEDAR_malloc(sizeof(__cedar_nfile_ptr_t));
    if(!tmpCedarFile)
    {
        WARNING("Request memory for cedar file handle failed!\n");
        goto _err0_cedar_fopen;
    }
    memset(tmpCedarFile, 0, sizeof(__cedar_nfile_ptr_t));

    //open cedar file from file system
    tmpCedarFile->fp = eLIBs_fopen(path, mode);
    if(!tmpCedarFile->fp)
    {
        WARNING("Open cedar file failed!\n");
        goto _err1_cedar_fopen;
    }

    //request memory for cache file data
    tmpCedarFile->cache = CEDAR_phymalloc(CEDAR_FS_CACHE_SIZE, 1024);
    if(!tmpCedarFile->cache)
    {
        WARNING("Request memory for cedar fs cache failed!\n");
        goto _err2_cedar_fopen;
    }
    tmpCedarFile->buf_size = CEDAR_FS_CACHE_SIZE;

    tmpCedarFile->file_pst  = eLIBs_flltell(tmpCedarFile->fp);
    tmpCedarFile->cache_pst = tmpCedarFile->file_pst;
    tmpCedarFile->cur_ptr   = tmpCedarFile->cache;
    tmpCedarFile->left_len  = 0;

    eLIBs_fllseek(tmpCedarFile->fp, 0, SEEK_END);
    tmpCedarFile->file_size = eLIBs_flltell(tmpCedarFile->fp);
    eLIBs_fllseek(tmpCedarFile->fp, tmpCedarFile->file_pst, SEEK_SET);

    return (FILE *)tmpCedarFile;

_err2_cedar_fopen:
    eLIBs_fclose(tmpCedarFile->fp);
_err1_cedar_fopen:
    CEDAR_free(tmpCedarFile);
_err0_cedar_fopen:
    return 0;
}


int CEDAR_nfclose0(FILE *fp)
{
    __cedar_nfile_ptr_t  *tmpCedarFile;
    int   ret = EPDK_OK;
    if(!fp)
    {
        WARNING("file handle is invalid when close cedar file!\n");
        return -1;
    }

    //release cache buffer
    tmpCedarFile = (__cedar_nfile_ptr_t *)fp;
    if(tmpCedarFile->cache)
    {
        CEDAR_phyfree(tmpCedarFile->cache);
        tmpCedarFile->cache = 0;
    }

    //close file handle
    if(tmpCedarFile->fp)
    {
        if((ret = eLIBs_fclose(tmpCedarFile->fp))!=EPDK_OK)
        {
            WARNING("eLIBs_fclose FAIL, [%d]\n", ret);
        }
        tmpCedarFile->fp = 0;
    }

    //release cedar file handle
    CEDAR_free(tmpCedarFile);

    return ret;
}

int CEDAR_nfread0(void *buf, int size, int count, FILE *fp)
{
    __s32               tmpDataSize, tmpCount;
#if 0
    __s32               tmpOffset;
#endif
    __u8                *tmpUsrPtr;
    __cedar_nfile_ptr_t  *tmpCedarFile = (__cedar_nfile_ptr_t *)fp;

    if(!tmpCedarFile || !size || !count)
    {
        WARNING("File handle or parameter is invalid when read file!\n");
        return 0;
    }

    tmpDataSize = size * count;

#if 0
    //check if size of user need is larger than cache size, if so, read file data
    //to user buffer directly
    if(tmpDataSize >= CEDAR_FS_CACHE_SIZE)
    {
        //seek file pointer to the position that user accessing
        tmpOffset = tmpCedarFile->cache_pst - tmpCedarFile->file_pst;
        if(eLIBs_fllseek(tmpCedarFile->fp, tmpOffset, SEEK_CUR))
        {
            WARNING("Seek file pointer failed when read file!\n");
            return 0;
        }
        //flush cache and calculate the cedar file handle parameter
        tmpCedarFile->cur_ptr = tmpCedarFile->cache;
        tmpCedarFile->left_len = 0;

        //read file data to user buffer directly
        tmpCount = eLIBs_fread(buf, size, count, tmpCedarFile->fp);
        //set file position and cache file position
        tmpCedarFile->file_pst = eLIBs_flltell(tmpCedarFile->fp);
        tmpCedarFile->cache_pst = tmpCedarFile->file_pst;
        return tmpCount;
    }
#else
    if(tmpDataSize >= tmpCedarFile->left_len + CEDAR_FS_CACHE_SIZE)
    {
        tmpUsrPtr = (__u8 *)buf;
        //read left cache
        if(tmpCedarFile->left_len)
        {
            memcpy(tmpUsrPtr, tmpCedarFile->cur_ptr, tmpCedarFile->left_len);
            tmpUsrPtr += tmpCedarFile->left_len;
            tmpDataSize -= tmpCedarFile->left_len;
        }
        //flush file data cache
        tmpCedarFile->cur_ptr = tmpCedarFile->cache;
        tmpCedarFile->cache_pst = tmpCedarFile->file_pst;
        tmpCedarFile->left_len = 0;
        //read file data to user buffer derectly.
        tmpCount = eLIBs_fread(tmpUsrPtr, 1, tmpDataSize, tmpCedarFile->fp);
        if(tmpCount < 0)
        {
            WARNING("fread [%d] bytes\n", tmpCount);
            return 0;
        }
        //set file position and cache file postion
        tmpCedarFile->file_pst = eLIBs_flltell(tmpCedarFile->fp);
        tmpCedarFile->cache_pst = tmpCedarFile->file_pst;
        tmpDataSize -= tmpCount;//还有多少字节没有读。
        tmpCount = (size * count - tmpDataSize)/size;
        return tmpCount;
    }
#endif
    tmpUsrPtr = (__u8 *)buf;

    //check if data is enough for user, or, need read data from file
    if(tmpCedarFile->left_len < tmpDataSize)
    {
        if(tmpCedarFile->left_len)
        {
            //copy the left data to user buffer first
            memcpy(tmpUsrPtr, tmpCedarFile->cur_ptr, tmpCedarFile->left_len);
            tmpUsrPtr += tmpCedarFile->left_len;
            tmpDataSize -= tmpCedarFile->left_len;
        }

        //flush file data cache
        tmpCedarFile->cur_ptr = tmpCedarFile->cache;
        tmpCedarFile->cache_pst = tmpCedarFile->file_pst;
        tmpCedarFile->left_len = 0;

        //read file data to buffer
        if (tmpCedarFile->file_size - tmpCedarFile->file_pst < CEDAR_FS_CACHE_SIZE)
        {
            tmpCount = eLIBs_fread(tmpCedarFile->cache,
                                   1,
                                   tmpCedarFile->file_size - tmpCedarFile->file_pst,
                                   tmpCedarFile->fp);
        }
        else
        {
            tmpCount = eLIBs_fread(tmpCedarFile->cache,
                                   1,
                                   CEDAR_FS_CACHE_SIZE,
                                   tmpCedarFile->fp);
        }
        if(tmpCount < 0)
        {
            WARNING("fread [%d] bytes\n", tmpCount);
            return 0;
        }
        //update file handle parameter
        tmpCedarFile->cur_ptr = tmpCedarFile->cache;
        tmpCedarFile->file_pst += tmpCount;
        tmpCedarFile->left_len = tmpCount;
    }

    //copy data to user buffer
    if(tmpCedarFile->left_len >= tmpDataSize)
    {
        //copy the data to user buffer
        memcpy(tmpUsrPtr, tmpCedarFile->cur_ptr, tmpDataSize);
        //update file handle parameter
        tmpCedarFile->cache_pst  += tmpDataSize;
        tmpCedarFile->cur_ptr    += tmpDataSize;
        tmpCedarFile->left_len   -= tmpDataSize;
        tmpCount = count;
    }
    else
    {
        if(tmpCedarFile->left_len)
        {
            //copy the data to user buffer
            memcpy(tmpUsrPtr, tmpCedarFile->cur_ptr, tmpCedarFile->left_len);
            //update file handle parameter
            tmpCedarFile->cache_pst  = tmpCedarFile->file_pst;
            tmpCedarFile->cur_ptr    = tmpCedarFile->cache;
            tmpDataSize -= tmpCedarFile->left_len;//还有多少字节没有读。
            tmpCedarFile->left_len   = 0;
        }

        tmpCount = ((size * count) - tmpDataSize) / size;
    }

    return tmpCount;
}

int CEDAR_nfseek0(FILE *fp, __s64 offset, int origin)
{
    __cedar_nfile_ptr_t  *tmpCedarFile = (__cedar_nfile_ptr_t *)fp;

    if(!tmpCedarFile)
    {
        WARNING("File handle is invalid when read data!\n");
        return 0;
    }

    if(origin == SEEK_END)
    {
        //seek file pointer directly
        if(eLIBs_fllseek(tmpCedarFile->fp, offset, origin))
        {
            //seek file pointer failed, need not upate cache parameter
            return -1;
        }

        //seek file pointer successed, flush the file data cache
        tmpCedarFile->file_pst   = eLIBs_flltell(tmpCedarFile->fp);
        tmpCedarFile->cache_pst  = tmpCedarFile->file_pst;
        tmpCedarFile->cur_ptr    = tmpCedarFile->cache;
        tmpCedarFile->left_len   = 0;
        return 0;
    }

    if(origin == SEEK_SET)
    {
        offset -= tmpCedarFile->cache_pst;
        origin = SEEK_CUR;
    }
    if(origin == SEEK_CUR)
    {
        //check if the position has out of the cache
        if(    (tmpCedarFile->cur_ptr+offset < tmpCedarFile->cache)
           || !(tmpCedarFile->cur_ptr+offset < tmpCedarFile->cur_ptr + tmpCedarFile->left_len))
        {
            //the position is out of the cache, and seek file pointer
            if(eLIBs_fllseek(tmpCedarFile->fp, offset - tmpCedarFile->left_len, origin))
            {
                //seek file pointer failed
                return -1;
            }

            //seek file pointer successed, flush the file data cache
            tmpCedarFile->file_pst   = eLIBs_flltell(tmpCedarFile->fp);
            tmpCedarFile->cache_pst  = tmpCedarFile->file_pst;
            tmpCedarFile->cur_ptr    = tmpCedarFile->cache;
            tmpCedarFile->left_len   = 0;

            return 0;
        }

        // the position is in the cache, update file cache parameter
        tmpCedarFile->cache_pst  += offset;
        tmpCedarFile->cur_ptr    += offset;
        tmpCedarFile->left_len   -= offset;

        return 0;
    }
    else
    {
        WARNING("parameter is invalid when seek file pointer!\n");
        return -1;
    }
}

__s64 CEDAR_nftell0(FILE *fp)
{
    __cedar_nfile_ptr_t  *tmpCedarFile = (__cedar_nfile_ptr_t *)fp;

    if(!tmpCedarFile)
    {
        WARNING("File handle is invalid when tell file pointer!\n");
        return -1;
    }

    return tmpCedarFile->cache_pst;
}
#endif

