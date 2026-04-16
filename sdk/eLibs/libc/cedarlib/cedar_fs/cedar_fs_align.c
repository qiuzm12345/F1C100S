/*
*********************************************************************************************************
*                                                    eMOD
*                                   the Easy Portable/Player Operation System
*                                              mod_mmp sub-system
*
*                                    (c) Copyright 2008-2009, Kevin.Z China
*                                              All Rights Reserved
*
* File   : cedar_fs_align.c
* Version: V1.0
* By     : kevin
* Date   : 2009-2-2 11:38
*********************************************************************************************************
*/
#include "cedar_fs_s.h"
#include "cedar_fs_align.h"
#include "cedar_fs_debug.h"

//#define CEDAR_FS_CACHE_SIZE     (1024 * 64)
//#define CEDAR_FS_CACHE_BITS      16
#define	CEDAR_FS_SECTOR_SIZE	 512    //扇区的大小，单位byte
#define	CEDAR_FS_SECTOR_BITS	 9      //2的9次方 = 512Byte

/*
*********************************************************************************************************
*                           CEDAR FILE OPEN
*
* Description: open cedar media file;
*               默认调用本函数前，cache_size和cache_bits已通过CEDAR_aSetCacheSize()设置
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
FILE* CEDAR_afopen(CedarFS *thiz, const char *path, const char *mode)   //打开文件,返回的是真正的文件指针
{
    CedarFSAlign *pCedarFSAlign = (CedarFSAlign*)thiz;
    __cedar_afile_ptr_t  *tmpCedarFile = &pCedarFSAlign->AFilePtr;

    if(!path || !mode)
    {
        WARNING("Parameter for open cedar file is invalid!\n");
        goto _err0_cedar_fopen;
    }

    //request memory for cedar file handle
    //tmpCedarFile = (__cedar_afile_ptr_t *)malloc(sizeof(__cedar_afile_ptr_t));
//    if(!tmpCedarFile)
//    {
//        WARNING("Request memory for cedar file handle failed!\n");
//        goto _err0_cedar_fopen;
//    }
    //memset(tmpCedarFile, 0, sizeof(__cedar_afile_ptr_t));

    //open cedar file from file system
    tmpCedarFile->fp = fopen(path, mode);
    if(!tmpCedarFile->fp)
    {
        WARNING("Open cedar file failed!,path:%s\n", path);
        goto _err1_cedar_fopen;
    }

    //request memory for cache file data
    tmpCedarFile->cache = PHY_MALLOC(tmpCedarFile->cache_size, 1024);
    if(!tmpCedarFile->cache)
    {
        WARNING("Request memory for cedar fs cache failed!\n");
        goto _err2_cedar_fopen;
    }
    WARNING("new tmpCedarFile->cache:%p\n", tmpCedarFile->cache);
	//initialize cache information
    //tmpCedarFile->cache_size 	= CEDAR_FS_CACHE_SIZE;
    //tmpCedarFile->cache_bits 	= CEDAR_FS_CACHE_BITS;
    tmpCedarFile->cache_offset 	= 0;
    tmpCedarFile->cache_left 	= 0;
	
	//initilize fs sector information,
	//FIXME : maybe sector size is not 512 byte, should maybe get from fs.
	tmpCedarFile->sector_size 	= CEDAR_FS_SECTOR_SIZE;
    tmpCedarFile->sector_bits 	= CEDAR_FS_SECTOR_BITS;
	
	//initialize file position information
	tmpCedarFile->file_pos 		= 0;//eLIBs_flltell(tmpCedarFile->fp);
	
	//get file size
    fseek(tmpCedarFile->fp, 0, SEEK_END);
    tmpCedarFile->file_size = ftell(tmpCedarFile->fp);
    fseek(tmpCedarFile->fp, tmpCedarFile->file_pos, SEEK_SET);

#ifdef	CEDAR_FS_DEBUG
	tmpCedarFile->log_fp = cedar_fs_open_log(path, CEDAR_FS_INFO);
	//initialize cache statistical parameters
	tmpCedarFile->cache_hits		=	0;
	tmpCedarFile->cache_discard_cnt	=	0;
	tmpCedarFile->direct_read_cnt	=	0;
	tmpCedarFile->total_read_cnt	=	0;
	tmpCedarFile->total_read_size	=	0;
	tmpCedarFile->total_seek_cnt	=	0;
#endif

    return (FILE *)tmpCedarFile->fp;

_err2_cedar_fopen:
    fclose(tmpCedarFile->fp);
_err1_cedar_fopen:
    //free(tmpCedarFile);
_err0_cedar_fopen:
    return (FILE*)0;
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
int CEDAR_afclose(CedarFS *thiz)   //关闭文件
{
    CedarFSAlign *pCedarFSAlign = (CedarFSAlign*)thiz;
    __cedar_afile_ptr_t  *tmpCedarFile = &pCedarFSAlign->AFilePtr;
    int ret = EPDK_OK;
    if(!tmpCedarFile->fp)
    {
        WARNING("file handle is invalid when CEDAR_afclose()!\n");
        return -1;
    }
#ifdef	CEDAR_FS_DEBUG
    {
        //report cache statistical state
        FILE *log_fp = tmpCedarFile->log_fp;
        cedar_fs_log(log_fp, CEDAR_FS_INFO, "\n========================================\n");
        cedar_fs_log(log_fp, CEDAR_FS_INFO, "   file cache statistical information:\n");
        cedar_fs_log(log_fp, CEDAR_FS_INFO, "========================================\n");
        cedar_fs_log(log_fp, CEDAR_FS_INFO, " cache hit times       : %d\n", tmpCedarFile->cache_hits);
        cedar_fs_log(log_fp, CEDAR_FS_INFO, " cache discard times   : %d\n", tmpCedarFile->cache_discard_cnt);
        cedar_fs_log(log_fp, CEDAR_FS_INFO, " direct read times     : %d\n", tmpCedarFile->direct_read_cnt);
        cedar_fs_log(log_fp, CEDAR_FS_INFO, " total read times      : %d\n", tmpCedarFile->total_read_cnt);
        cedar_fs_log(log_fp, CEDAR_FS_INFO, " total read size       : %d\n", tmpCedarFile->total_read_size);
        cedar_fs_log(log_fp, CEDAR_FS_INFO, " average read size     : %d\n", 
        tmpCedarFile->total_read_cnt ? tmpCedarFile->total_read_size / tmpCedarFile->total_read_cnt : 0);
        cedar_fs_log(log_fp, CEDAR_FS_INFO, " total seek times      : %d\n", tmpCedarFile->total_seek_cnt);
        cedar_fs_log(log_fp, CEDAR_FS_INFO, "========================================\n");
        cedar_fs_close_log(log_fp);
    }
#endif

    WARNING("free tmpCedarFile->cache:%p\n", tmpCedarFile->cache);
    //release cache buffer
    if(tmpCedarFile->cache)
    {
        PHY_FREE(tmpCedarFile->cache);
        tmpCedarFile->cache = 0;
    }

    //close file handle
    if(tmpCedarFile->fp)
    {
        if((ret = fclose(tmpCedarFile->fp))!= EPDK_OK)
        {
            WARNING("eLIBs_fclose fail, [%d]\n", ret);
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
* Description: close cedar media file;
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
int CEDAR_afread(CedarFS *thiz, void *buf, int size, int count)   //读文件
{
    __u32               tmpDataSize;    //还要读进buf的字节总数
    __u8                *tmpUsrPtr;     //当前在buf中写到的位置
    
    __s32               tmpCount;       //读到cache里面的字节长度
    __u32               tmpCopyCount;   //要拷贝的字节数， bytes
    __s32               tmpOffset;      //在文件中读到的位置距离靠近文件头的sector的偏差
    
    CedarFSAlign        *pCedarFSAlign = (CedarFSAlign*)thiz;
    __cedar_afile_ptr_t *tmpCedarFile = &pCedarFSAlign->AFilePtr;

    if(!tmpCedarFile || !size || !count)
    {
        WARNING("File handle or parameter is invalid when read file!\n");
        return 0;
    }
    
    tmpDataSize = size * count;
    tmpUsrPtr = (__u8 *)buf;
    
    //maybe aligned by cache size
    tmpOffset = (__s32)(tmpCedarFile->file_pos & (tmpCedarFile->sector_size - 1));
    if (tmpOffset || tmpCedarFile->cache_left)
    {
        if (tmpCedarFile->cache_left)
        {
            //cache have data, copy left data directly.
            tmpCopyCount = (tmpDataSize < tmpCedarFile->cache_left) ? tmpDataSize : tmpCedarFile->cache_left;
            memcpy(tmpUsrPtr, (tmpCedarFile->cache + tmpCedarFile->cache_offset), tmpCopyCount);
            
            //update user buffer position
            tmpDataSize -= tmpCopyCount;
            tmpUsrPtr   += tmpCopyCount;
            
            //update file handle parameter
            tmpCedarFile->cache_offset  += tmpCopyCount;
            tmpCedarFile->cache_left    -= tmpCopyCount;
            
    	#ifdef	CEDAR_FS_DEBUG
            //update cache statistical parameters
            if (tmpDataSize == 0)
            {
                //cache hit one time
                tmpCedarFile->cache_hits++;
            }
		#endif
        }
        else
        {
            if(tmpDataSize >= tmpCedarFile->sector_size - tmpOffset + tmpCedarFile->cache_size) //要读的数据除包括一个未读的sector外，还包括大于等于1个的cachesize，那么在这里直接读取，读取完后就是sector对齐了
            {
                tmpCopyCount = (((tmpDataSize - (tmpCedarFile->sector_size - tmpOffset))>>tmpCedarFile->cache_bits)<<tmpCedarFile->cache_bits)
                    + (tmpCedarFile->sector_size - tmpOffset);
                tmpCount = fread(tmpUsrPtr, 1, tmpCopyCount , tmpCedarFile->fp);
                if(tmpCount < 0)
                {
                    WARNING("fread [%d] bytes, fatal error!\n", tmpCount);
                    return 0;
                }
                //update user buffer position
                tmpDataSize -= tmpCount;
                tmpUsrPtr   += tmpCount;
                //update file handle parameter
                tmpCedarFile->file_pos += tmpCount;
        	#ifdef	CEDAR_FS_DEBUG
                //update cache statistical parameters
                tmpCedarFile->direct_read_cnt++;
        	#endif
            }
            else
            {
                //adjust file position to aligned by sector
                if(fseek(tmpCedarFile->fp, -tmpOffset, SEEK_CUR))
                {
                    //seek file pointer failed, need not invalid cache
                    WARNING("fseek fail\n");
                    return 0;
                }
                
                //use cache to read
                tmpCount = fread(tmpCedarFile->cache,
                                       1,
                                       tmpCedarFile->cache_size,
                                       tmpCedarFile->fp);
                if(tmpCount < 0)
                {
                    WARNING("fread [%d] bytes, fatal error\n", tmpCount);
                    return 0;
                }
                if (tmpCount <= tmpOffset)  // =是可能的吧?
                {
                    //read failed
                    WARNING("fread [%d] bytes <= tmpOffset[%d], size[%d], count[%d],fatal error\n", tmpCount, tmpOffset, size, count);
                    return 0;
                }
                //copy data to user buffer first
                tmpCopyCount = (tmpDataSize < (tmpCount - tmpOffset)) ? tmpDataSize : (tmpCount - tmpOffset);
                memcpy(tmpUsrPtr, (tmpCedarFile->cache + tmpOffset), tmpCopyCount);
                
                //update user buffer position
                tmpDataSize -= tmpCopyCount;
                tmpUsrPtr   += tmpCopyCount;
                
                //update file handle parameter
                tmpCedarFile->cache_offset  =  tmpOffset + tmpCopyCount;
                tmpCedarFile->cache_left    =  tmpCount - tmpOffset - tmpCopyCount;
                tmpCedarFile->file_pos      += (tmpCount - tmpOffset);
            }
        }
    }
    //经过上面的读取，对于剩下的要读进buf的字节数。先把整数个cache_size读进buf，如果大于1个的话.
    //这样可以减少内存拷贝量，会有相当一部分数据是直接读进buf，而不是经过cachebuf中转，减少了一次内存拷贝，提高了效率
    if (tmpDataSize>>(tmpCedarFile->cache_bits))    
    {
        //read data size should aligned by sector size ??maybe aligned by cache size
        tmpCopyCount = (tmpDataSize>>tmpCedarFile->sector_bits)<<tmpCedarFile->sector_bits;
        
        //use user buffer to read directly
        tmpCount = fread(tmpUsrPtr,
                               1,
                               tmpCopyCount,
                               tmpCedarFile->fp);
        if(tmpCount < 0)
        {
            WARNING("fread [%d] bytes, fatal error!\n", tmpCount);
            return 0;
        }
        //update user buffer position
        tmpDataSize -= tmpCount;
        tmpUsrPtr   += tmpCount;
        
        //update file handle parameter
        tmpCedarFile->file_pos += tmpCount;
        
	#ifdef	CEDAR_FS_DEBUG
        //update cache statistical parameters
        tmpCedarFile->direct_read_cnt++;
	#endif
    }
    //如果还没读完，那么剩下的要读取的字节数已经不到一个cachesize了，再读一个cachesize的大小，cachesize保证是sector的整数倍
    //这样就实现了以sector为单位的读取，加快读取速度
    if (tmpDataSize)
    {
        //use cache to read
        tmpCount = fread(tmpCedarFile->cache,
                               1,
                               tmpCedarFile->cache_size,
                               tmpCedarFile->fp);
        if(tmpCount < 0)
        {
            WARNING("fread [%d] bytes\n", tmpCount);
            return 0;
        }
        //copy data to user buffer first
        tmpCopyCount = (tmpDataSize < tmpCount) ? tmpDataSize : tmpCount;
        memcpy(tmpUsrPtr, tmpCedarFile->cache, tmpCopyCount);
        
        //update user buffer position
        tmpDataSize -= tmpCopyCount;
        tmpUsrPtr   += tmpCopyCount;//no use after this step
        
        //update file handle parameter
        tmpCedarFile->cache_offset  =  tmpCopyCount;
        tmpCedarFile->cache_left    =  tmpCount - tmpCopyCount;
        tmpCedarFile->file_pos      += tmpCount;
    }
    //如果是文件末尾，那么可能还没装满buf，但已经没法再读取了
    //caclute read items count
    tmpCount = ((size * count) - tmpDataSize) / size;
    
#ifdef	CEDAR_FS_DEBUG
    cedar_fs_log(tmpCedarFile->log_fp, CEDAR_FS_FREAD, 
                 "fp (%x), size (%d), count (%d)\n", tmpCedarFile->fp, size, count);
    //update cache statistical parameters
    tmpCedarFile->total_read_cnt++;
    tmpCedarFile->total_read_size += ((__u32)(size * count)) - tmpDataSize;
#endif
    
    return tmpCount;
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
* Note       : if we read some small block from file system frequently, the speed will
*              be very slow, so, we add an adapt layer to accelerate the access speed.
*********************************************************************************************************
*/
int CEDAR_afwrite(CedarFS *thiz, void *buf, int size, int count)   //读文件
{
    
    WARNING("when cedar_fs_work_mode = CEDAR_FS_WORK_MODE_SECTALIGN, CEDAR_afwrite() is unsuccessful!\n");
    return 0;
   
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
int CEDAR_afseek(CedarFS *thiz, __s64 offset, int origin)   //fseek
{
    CedarFSAlign *pCedarFSAlign = (CedarFSAlign*)thiz;
    __cedar_afile_ptr_t  *tmpCedarFile = &pCedarFSAlign->AFilePtr;
    __s64                tmpSeekOffset; //相对于用户以为读到的地方的偏移量
    __s64                tmpCPos;   //用户以为读到的地方，在文件中的映射
    
    if(!tmpCedarFile || !tmpCedarFile->fp)
    {
        WARNING("File handle is invalid when read data!\n");
        return 0;
    }
    
#ifdef	CEDAR_FS_DEBUG
    cedar_fs_log(tmpCedarFile->log_fp, CEDAR_FS_FSEEK, 
                "fp (%x), offset (%d%d), origin (%d)\n", 
                tmpCedarFile->fp, (__s32)(offset>>32), (__s32)offset, origin);
    tmpCedarFile->total_seek_cnt++;
#endif
    
    tmpCPos = tmpCedarFile->file_pos - tmpCedarFile->cache_left;
    
    //calcute seek offset and adjust file position
    switch (origin) 
    {
        case SEEK_CUR :
            tmpSeekOffset = offset;
            break;

        case SEEK_END :
            tmpSeekOffset = tmpCedarFile->file_size - tmpCPos + offset;
            break;
            
        case SEEK_SET :
            tmpSeekOffset = offset - tmpCPos;
            break;
            
        default      : 
            WARNING("parameter is invalid when seek file pointer!\n");
            return -1;
    }

    if (((tmpCedarFile->cache_offset + tmpSeekOffset) < 0) ||
        (tmpCedarFile->cache_left <= tmpSeekOffset))    //若fseek的目的地超出了cache的范围，那么直接忽略cache
    {
        //do actually fs seek operation
        
        //discard cache left data
        if (tmpCedarFile->cache_left)   //向文件尾端fseek，那么就要计算真正的相对于文件已读到的位置的偏移量
        {
            tmpSeekOffset -= tmpCedarFile->cache_left;  //变为真正的相对于文件已读到的位置的偏移量
            
		#ifdef	CEDAR_FS_DEBUG
            cedar_fs_log(tmpCedarFile->log_fp, CEDAR_FS_WARNING, 
                         "discard cache data, left len [%d]\n", 
                         tmpCedarFile->cache_left);
            //update cache discard time
            tmpCedarFile->cache_discard_cnt++;
		#endif
        }
        
        //seek file pointer directly
        if(fseek(tmpCedarFile->fp, tmpSeekOffset, SEEK_CUR))
        {
            //seek file pointer failed, need not invalid cache
            WARNING("cedar_afseek: fseek fail\n");
            return -1;
        }
        
        //cache invalid
        tmpCedarFile->cache_offset  = 0;
        tmpCedarFile->cache_left    = 0;
        
        //update file position
        tmpCedarFile->file_pos += tmpSeekOffset;
    }
    else    //若fseek的目的地没有超出范围
    {
        //seek within cache
        
        //adjust cache paramaters
        tmpCedarFile->cache_offset  += (__u32)(tmpSeekOffset);
        tmpCedarFile->cache_left    -= (__u32)(tmpSeekOffset);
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
__s64 CEDAR_aftell(CedarFS *thiz)   //ftell
{
    CedarFSAlign *pCedarFSAlign = (CedarFSAlign*)thiz;
    __cedar_afile_ptr_t  *tmpCedarFile = &pCedarFSAlign->AFilePtr;

    if(!tmpCedarFile || !tmpCedarFile->fp)
    {
        WARNING("File handle is invalid when tell file pointer!\n");
        return -1;
    }
#ifdef	CEDAR_FS_DEBUG
    cedar_fs_log(tmpCedarFile->log_fp, CEDAR_FS_FTELL, 
                "fp (%x), position (%d%d)\n", tmpCedarFile->fp, 
                 (tmpCedarFile->file_pos - (__s64)(tmpCedarFile->cache_left))>>32, 
                 (__u32)(tmpCedarFile->file_pos - (__s64)(tmpCedarFile->cache_left)));
#endif
    return (tmpCedarFile->file_pos - (__s64)(tmpCedarFile->cache_left));
}

__s32 CEDAR_aSetCacheSize(CedarFS *thiz, int cache_size)   //适用于mode = CEDAR_FS_WORK_MODE_SECTALIGN等有cache的模式
{
    __u32   cache_bits = 0;
    CedarFSAlign *pCedarFSAlign = (CedarFSAlign*)thiz;
    pCedarFSAlign->AFilePtr.cache_size = cache_size;
    while(cache_size!=0)
    {
        cache_size = cache_size>>1;
        cache_bits++;
    }
    pCedarFSAlign->AFilePtr.cache_bits = cache_bits - 1;
    return EPDK_OK;
}
FILE* CEDAR_aGetFp(CedarFS *thiz)   //得到真正的文件指针
{
    CedarFSAlign *pCedarFSAlign = (CedarFSAlign*)thiz;
    __cedar_afile_ptr_t  *tmpCedarFile = &pCedarFSAlign->AFilePtr;
    return tmpCedarFile->fp;
}

/*******************************************************************************
Function name: NewCedarFSAlign
Description: 
    1.
Parameters: 
    
Return: 
    
Time: 2011/2/18
*******************************************************************************/
CedarFSAlign* newCedarFSAlign()
{
    CedarFSAlign *pFSAlign = (CedarFSAlign*)malloc(sizeof(CedarFSAlign));
    if(NULL == pFSAlign)
    {
        WARNING("NewCedarFSAlign malloc fail\n");
        return NULL;
    }
    WARNING("newCedarFSAlign pFSAlign:%p\n", pFSAlign);
    memset(pFSAlign, 0, sizeof(CedarFSAlign));
    CedarFS_Init((CedarFS*)pFSAlign);
    //先重新覆盖基类
    pFSAlign->CedarFSBase.cedar_fs_work_mode = CEDAR_FS_WORK_MODE_SECTALIGN;
    pFSAlign->CedarFSBase.cedarfs_fopen = CEDAR_afopen;
    pFSAlign->CedarFSBase.cedarfs_fclose = CEDAR_afclose;
    pFSAlign->CedarFSBase.cedarfs_fread = CEDAR_afread;
    pFSAlign->CedarFSBase.cedarfs_fwrite = CEDAR_afwrite;
    pFSAlign->CedarFSBase.cedarfs_fseek = CEDAR_afseek;
    pFSAlign->CedarFSBase.cedarfs_ftell = CEDAR_aftell;
    pFSAlign->CedarFSBase.SetCacheSize = CEDAR_aSetCacheSize;
    pFSAlign->CedarFSBase.GetFp = CEDAR_aGetFp;

    //再初始化其他成员变量
    memset(&pFSAlign->AFilePtr, 0, sizeof(__cedar_afile_ptr_t));
    return pFSAlign;
}

/*******************************************************************************
Function name: deleteCedarFSAlign
Description: 
    1.默认在fclose之后调用，所以不检查了，直接释放内存
Parameters: 
    
Return: 
    
Time: 2011/2/20
*******************************************************************************/
void deleteCedarFSAlign(CedarFSAlign *pCedarFSAlign)
{
    WARNING("deleteCedarFSAlign free:%p\n", pCedarFSAlign);
    free(pCedarFSAlign);
    return;
}


#if 0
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
* Note       : if we read some small block from file system frequently, the speed will
*              be very slow, so, we add an adapt layer to accelerate the access speed.
*********************************************************************************************************
*/
FILE* CEDAR_afopen0(const char *path, const char *mode)
{
    __cedar_afile_ptr_t  *tmpCedarFile;

    if(!path || !mode)
    {
        WARNING("Parameter for open cedar file is invalid!\n");
        goto _err0_cedar_fopen;
    }

    //request memory for cedar file handle
    tmpCedarFile = (__cedar_afile_ptr_t *)malloc(sizeof(__cedar_afile_ptr_t));
    if(!tmpCedarFile)
    {
        WARNING("Request memory for cedar file handle failed!\n");
        goto _err0_cedar_fopen;
    }
    memset(tmpCedarFile, 0, sizeof(__cedar_afile_ptr_t));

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
    
	//initialize cache information
    tmpCedarFile->cache_size 	= CEDAR_FS_CACHE_SIZE;
    tmpCedarFile->cache_bits 	= CEDAR_FS_CACHE_BITS;
    tmpCedarFile->cache_offset 	= 0;
    tmpCedarFile->cache_left 	= 0;
	
	//initilize fs sector information,
	//FIXME : maybe sector size is not 512 byte, should maybe get from fs.
	tmpCedarFile->sector_size 	= CEDAR_FS_SECTOR_SIZE;
    tmpCedarFile->sector_bits 	= CEDAR_FS_SECTOR_BITS;
	
	//initialize file position information
	tmpCedarFile->file_pos 		= 0;//eLIBs_flltell(tmpCedarFile->fp);
	
	//get file size
    eLIBs_fllseek(tmpCedarFile->fp, 0, SEEK_END);
    tmpCedarFile->file_size = eLIBs_flltell(tmpCedarFile->fp);
    eLIBs_fllseek(tmpCedarFile->fp, tmpCedarFile->file_pos, SEEK_SET);

#ifdef	CEDAR_FS_DEBUG
	tmpCedarFile->log_fp = cedar_fs_open_log(path, CEDAR_FS_INFO);
	//initialize cache statistical parameters
	tmpCedarFile->cache_hits		=	0;
	tmpCedarFile->cache_discard_cnt	=	0;
	tmpCedarFile->direct_read_cnt	=	0;
	tmpCedarFile->total_read_cnt	=	0;
	tmpCedarFile->total_read_size	=	0;
	tmpCedarFile->total_seek_cnt	=	0;
#endif

    return (FILE *)tmpCedarFile;

_err2_cedar_fopen:
    eLIBs_fclose(tmpCedarFile->fp);
_err1_cedar_fopen:
    CEDAR_free(tmpCedarFile);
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
int CEDAR_afclose0(FILE *fp)
{
    __cedar_afile_ptr_t  *tmpCedarFile;
    int ret = EPDK_OK;
    if(!fp)
    {
        WARNING("file handle is invalid when close cedar file!\n");
        return -1;
    }
	tmpCedarFile = (__cedar_afile_ptr_t *)fp;

#ifdef	CEDAR_FS_DEBUG
	{
		//report cache statistical state
		FILE *log_fp = tmpCedarFile->log_fp;
		cedar_fs_log(log_fp, CEDAR_FS_INFO, "\n========================================\n");
		cedar_fs_log(log_fp, CEDAR_FS_INFO, "   file cache statistical information:\n");
		cedar_fs_log(log_fp, CEDAR_FS_INFO, "========================================\n");
		cedar_fs_log(log_fp, CEDAR_FS_INFO, " cache hit times		: %d\n", tmpCedarFile->cache_hits);
		cedar_fs_log(log_fp, CEDAR_FS_INFO, " cache discard times 	: %d\n", tmpCedarFile->cache_discard_cnt);
		cedar_fs_log(log_fp, CEDAR_FS_INFO, " direct read times   	: %d\n", tmpCedarFile->direct_read_cnt);
		cedar_fs_log(log_fp, CEDAR_FS_INFO, " total read times    	: %d\n", tmpCedarFile->total_read_cnt);
		cedar_fs_log(log_fp, CEDAR_FS_INFO, " total read size     	: %d\n", tmpCedarFile->total_read_size);
		cedar_fs_log(log_fp, CEDAR_FS_INFO, " average read size		: %d\n", 
		tmpCedarFile->total_read_cnt ? tmpCedarFile->total_read_size / tmpCedarFile->total_read_cnt : 0);
		cedar_fs_log(log_fp, CEDAR_FS_INFO, " total seek times    	: %d\n", tmpCedarFile->total_seek_cnt);
		cedar_fs_log(log_fp, CEDAR_FS_INFO, "========================================\n");
		cedar_fs_close_log(log_fp);
	}
#endif

    //release cache buffer
    if(tmpCedarFile->cache)
    {
        CEDAR_phyfree(tmpCedarFile->cache);
        tmpCedarFile->cache = 0;
    }

    //close file handle
    if(tmpCedarFile->fp)
    {
        if((ret = eLIBs_fclose(tmpCedarFile->fp))!= EPDK_OK)
        {
            WARNING("eLIBs_fclose fail, [%d]\n", ret);
        }
        tmpCedarFile->fp = 0;
    }

    //release cedar file handle
    CEDAR_free(tmpCedarFile);

    return ret;
}


/*
*********************************************************************************************************
*                           READ CEDAR FILE DATA
*
* Description: close cedar media file;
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
int CEDAR_afread0(void *buf, int size, int count, FILE *fp)
{
    __u32               tmpDataSize;
    __s32				tmpCount;
    __u32               tmpCopyCount;
    __s32               tmpOffset;
    __u8                *tmpUsrPtr;
    __cedar_afile_ptr_t  *tmpCedarFile = (__cedar_afile_ptr_t *)fp;

    if(!tmpCedarFile || !size || !count)
    {
        WARNING("File handle or parameter is invalid when read file!\n");
        return 0;
    }
    
    tmpDataSize = size * count;
	tmpUsrPtr = (__u8 *)buf;
	
	//maybe aligned by cache size
	tmpOffset = (__s32)(tmpCedarFile->file_pos & (tmpCedarFile->sector_size - 1));
	if (tmpOffset || tmpCedarFile->cache_left)
	{
		if (tmpCedarFile->cache_left)
		{
			//cache have data, copy left data directly.
			tmpCopyCount = (tmpDataSize < tmpCedarFile->cache_left) ? tmpDataSize : tmpCedarFile->cache_left;
			memcpy(tmpUsrPtr, (tmpCedarFile->cache + tmpCedarFile->cache_offset), tmpCopyCount);
			
			//update user buffer position
			tmpDataSize -= tmpCopyCount;
			tmpUsrPtr	+= tmpCopyCount;
			
			//update file handle parameter
        	tmpCedarFile->cache_offset 	+= tmpCopyCount;
        	tmpCedarFile->cache_left 	-= tmpCopyCount;
        	
        	#ifdef	CEDAR_FS_DEBUG
			//update cache statistical parameters
			if (tmpDataSize == 0)
			{
				//cache hit one time
				tmpCedarFile->cache_hits++;
			}
			#endif
		}
		else
		{
			//adjust file position to aligned by sector
			eLIBs_fllseek(tmpCedarFile->fp, -tmpOffset, SEEK_CUR);
			
			//use cache to read
	        tmpCount = eLIBs_fread(tmpCedarFile->cache,
	                               1,
	                               tmpCedarFile->cache_size,
	                               tmpCedarFile->fp);
            if(tmpCount < 0)
            {
                WARNING("fread [%d] bytes\n", tmpCount);
                return 0;
            }
	        if (tmpCount <= tmpOffset)
	        {
	        	//read failed
	        	return 0;
	        }
	        //copy data to user buffer first
	        tmpCopyCount = (tmpDataSize < (tmpCount - tmpOffset)) ? tmpDataSize : (tmpCount - tmpOffset);
	        memcpy(tmpUsrPtr, (tmpCedarFile->cache + tmpOffset), tmpCopyCount);
	        
	        //update user buffer position
	        tmpDataSize -= tmpCopyCount;
	        tmpUsrPtr	+= tmpCopyCount;
	        
	        //update file handle parameter
	        tmpCedarFile->cache_offset 	=  tmpOffset + tmpCopyCount;
	        tmpCedarFile->cache_left 	=  tmpCount - tmpOffset - tmpCopyCount;
	        tmpCedarFile->file_pos 		+= (tmpCount - tmpOffset);
		}
	}
	if (tmpDataSize>>(tmpCedarFile->cache_bits))
	{
		//read data size should aligned by sector size ??maybe aligned by cache size
		tmpCopyCount = (tmpDataSize>>tmpCedarFile->sector_bits)<<tmpCedarFile->sector_bits;
		
		//use user buffer to read directly
		tmpCount = eLIBs_fread(tmpUsrPtr,
                               1,
                               tmpCopyCount,
                               tmpCedarFile->fp);
		if(tmpCount < 0)
        {
            WARNING("fread [%d] bytes\n", tmpCount);
            return 0;
        }
		//update user buffer position
        tmpDataSize -= tmpCount;
        tmpUsrPtr	+= tmpCount;
        
        //update file handle parameter
        tmpCedarFile->file_pos += tmpCount;
        
		#ifdef	CEDAR_FS_DEBUG
		//update cache statistical parameters
		tmpCedarFile->direct_read_cnt++;
		#endif
	}
	if (tmpDataSize)
	{
		//use cache to read
        tmpCount = eLIBs_fread(tmpCedarFile->cache,
                               1,
                               tmpCedarFile->cache_size,
                               tmpCedarFile->fp);
        if(tmpCount < 0)
        {
            WARNING("fread [%d] bytes\n", tmpCount);
            return 0;
        }
		//copy data to user buffer first
        tmpCopyCount = (tmpDataSize < tmpCount) ? tmpDataSize : tmpCount;
        memcpy(tmpUsrPtr, tmpCedarFile->cache, tmpCopyCount);
        
        //update user buffer position
        tmpDataSize -= tmpCopyCount;
        tmpUsrPtr	+= tmpCopyCount;//no use after this step
        
        //update file handle parameter
        tmpCedarFile->cache_offset 	=  tmpCopyCount;
        tmpCedarFile->cache_left 	=  tmpCount - tmpCopyCount;
        tmpCedarFile->file_pos 		+= tmpCount;
	}
	
	//caclute read items count
	tmpCount = ((size * count) - tmpDataSize) / size;
	
#ifdef	CEDAR_FS_DEBUG
	cedar_fs_log(tmpCedarFile->log_fp, CEDAR_FS_FREAD, 
				 "fp (%x), size (%d), count (%d)\n", fp, size, count);
	//update cache statistical parameters
	tmpCedarFile->total_read_cnt++;
	tmpCedarFile->total_read_size += ((__u32)(size * count)) - tmpDataSize;
#endif
	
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
int CEDAR_afseek0(FILE *fp, __s64 offset, int origin)
{
    __cedar_afile_ptr_t  *tmpCedarFile = (__cedar_afile_ptr_t *)fp;
    __s64				 tmpSeekOffset;
	__s64				 tmpCPos;
	
    if(!tmpCedarFile)
    {
        WARNING("File handle is invalid when read data!\n");
        return 0;
    }
    
#ifdef	CEDAR_FS_DEBUG
	cedar_fs_log(tmpCedarFile->log_fp, CEDAR_FS_FSEEK, 
				"fp (%x), offset (%d%d), origin (%d)\n", 
				fp, (__s32)(offset>>32), (__s32)offset, origin);
	tmpCedarFile->total_seek_cnt++;
#endif
	
	tmpCPos = tmpCedarFile->file_pos - tmpCedarFile->cache_left;
	
    //calcute seek offset and adjust file position
    switch (origin) 
    {
		case SEEK_CUR :
			tmpSeekOffset = offset;
			break;

		case SEEK_END :
			tmpSeekOffset = tmpCedarFile->file_size - tmpCPos + offset;
			break;
			
		case SEEK_SET :
			tmpSeekOffset = offset - tmpCPos;
			break;
			
		default		 : 
			WARNING("parameter is invalid when seek file pointer!\n");
        	return -1;
	}

    if (((tmpCedarFile->cache_offset + tmpSeekOffset) < 0) ||
    	(tmpCedarFile->cache_left <= tmpSeekOffset))
    {
    	//do actually fs seek operation
    	
    	//discard cache left data
    	if (tmpCedarFile->cache_left)
    	{
	    	tmpSeekOffset -= tmpCedarFile->cache_left;
	    	
    		#ifdef	CEDAR_FS_DEBUG
			cedar_fs_log(tmpCedarFile->log_fp, CEDAR_FS_WARNING, 
						 "discard cache data, left len [%d]\n", 
						 tmpCedarFile->cache_left);
			//update cache discard time
			tmpCedarFile->cache_discard_cnt++;
			#endif
    	}
    	
		//seek file pointer directly
	    if(eLIBs_fllseek(tmpCedarFile->fp, tmpSeekOffset, SEEK_CUR))
	    {
	        //seek file pointer failed, need not invalid cache
	        return -1;
	    }
	    
	    //cache invalid
		tmpCedarFile->cache_offset 	= 0;
		tmpCedarFile->cache_left 	= 0;
		
	    //update file position
    	tmpCedarFile->file_pos += tmpSeekOffset;
    }
    else
    {
    	//seek within cache
    	
    	//adjust cache paramaters
		tmpCedarFile->cache_offset 	+= (__u32)(tmpSeekOffset);
		tmpCedarFile->cache_left 	-= (__u32)(tmpSeekOffset);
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
__s64 CEDAR_aftell0(FILE *fp)
{
    __cedar_afile_ptr_t  *tmpCedarFile = (__cedar_afile_ptr_t *)fp;

    if(!tmpCedarFile)
    {
        WARNING("File handle is invalid when tell file pointer!\n");
        return -1;
    }
#ifdef	CEDAR_FS_DEBUG
	cedar_fs_log(tmpCedarFile->log_fp, CEDAR_FS_FTELL, 
				"fp (%x), position (%d%d)\n", fp, 
				 (tmpCedarFile->file_pos - (__s64)(tmpCedarFile->cache_left))>>32, 
				 (__u32)(tmpCedarFile->file_pos - (__s64)(tmpCedarFile->cache_left)));
#endif
    return (tmpCedarFile->file_pos - (__s64)(tmpCedarFile->cache_left));
}
#endif

