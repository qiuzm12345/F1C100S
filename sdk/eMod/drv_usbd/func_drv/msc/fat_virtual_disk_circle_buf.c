/*
*********************************************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*                                              dac driver module
*
*                                     (c) Copyright 2008-2009, Kevin China
*                                             All Rights Reserved
*
* File    : cirle_buf.c
* By      : kevin.z
* Version : V1.00
* Date    : 2009-4-5 15:00
*********************************************************************************************************
*/
#include "fat_virtual_disk_circle_buf.h"

#define DISABLE_OS_TASK_SWITCH()        esKRNL_SchedLock()
#define ENABLE_OS_TASK_SWITCH()         esKRNL_SchedUnlock()
/*
*********************************************************************************************************
*                           CIRCLE BUFFER CREATE
*
*Description: circle buffer create.
*
*Arguments  : buf_par   pointer to buffer parameter.
*             size      buffer total size;
*
*Return     : result;
*               EPDK_OK     create circle buffer successed;
*               EPDK_FAIL   create circle buffer failed;
*********************************************************************************************************
*/
__s32 virtual_disk_CircleBufCreate(virtual_disk_dev_buf_manager_t *buf_par, __u32 size)
{
    if(!buf_par || !size)
    {
        __wrn("parameter is invalid when create circle buffer!\n");
        return EPDK_FAIL;
    }

    //clear buffer parameter
    eLIBs_memset(buf_par, 0, sizeof(virtual_disk_dev_buf_manager_t));

    //request buffer circle buffer
    buf_par->pStart = esMEMS_Palloc(size/1024, \
                MEMS_PALLOC_MODE_BND_NONE | MEMS_PALLOC_MODE_BNK_NONE);
    if(!buf_par->pStart)
    {
        __wrn("Palloc buffer for audio circle buffer failed!\n");
        return EPDK_FAIL;
    }

    __msg("virtual_disk_CircleBufCreate, size=%dk \n", size/1024);

    buf_par->uTotalSize = size;
    buf_par->uBufSize = size;
    buf_par->uDataSize = 0;
    buf_par->uFreeSize = buf_par->uBufSize;
    buf_par->pRdPtr = buf_par->pStart;
    buf_par->pWrPtr = buf_par->pStart;

    return EPDK_OK;
}


/*
*********************************************************************************************************
*                           CIRCLE BUFFER DESTROY
*
*Description: circle buffer destroy.
*
*Arguments  : buf_par   pointer to buffer parameter.
*
*Return     : result;
*               EPDK_OK     destroy circle buffer successed;
*               EPDK_FAIL   destroy circle buffer failed;
*********************************************************************************************************
*/
__s32 virtual_disk_CircleBufDestroy(virtual_disk_dev_buf_manager_t *buf_par)
{
    if(!buf_par)
    {
        __wrn("Circle buffer parameter is invalid when destroy it!\n");
        return EPDK_FAIL;
    }

    if(buf_par->pStart && buf_par->uTotalSize)
    {
        esMEMS_Pfree(buf_par->pStart, buf_par->uTotalSize/1024);
    }

    eLIBs_memset(buf_par, 0, sizeof(virtual_disk_dev_buf_manager_t));

    return EPDK_OK;
}


/*
*********************************************************************************************************
*                           CIRCLE BUFFER READ
*
*Description: circle buffer read.
*
*Arguments  : buf_par   buffer parameter.
*             buf       dstination buffer address;
*             size      size of data need be read;
*
*Return     : result, size of data actully be read.
*********************************************************************************************************
*/
__s32 virtual_disk_CircleBufRead(virtual_disk_dev_buf_manager_t *buf_par, __u8 *buf, __u32 size)
{
    __s32                       result = 0;
    __u32                       tmpSize0, tmpSize1;
    __u8                        *tmpPtr0, *tmpPtr1;
    

    if(!buf_par || !buf || !size)
    {
        __wrn("No data need be read!\n");
        return 0;
    }

    if(!buf_par->uDataSize)
    {
        __msg("No audio data in buffer!\n");
        return 0;
    }

    //calculate current cache data status
    if((buf_par->pRdPtr + buf_par->uDataSize) > (buf_par->pStart + buf_par->uBufSize))
    {
        tmpPtr0 = buf_par->pRdPtr;
        tmpSize0 = buf_par->pStart + buf_par->uBufSize - buf_par->pRdPtr;

        tmpPtr1 = buf_par->pStart;
        tmpSize1 = buf_par->uDataSize - tmpSize0;
    }
    else
    {
        tmpPtr0 = buf_par->pRdPtr;
        tmpSize0 = buf_par->uDataSize;

        tmpPtr1 = buf_par->pRdPtr + tmpSize0;
        tmpSize1 = 0;
    }

    if((tmpSize0 + tmpSize1) >= size)
    {
        //cache data is enough for read
        if(tmpSize0 >= size)
        {
            eLIBs_memcpy(buf, tmpPtr0, size);
        }
        else
        {
            eLIBs_memcpy(buf, tmpPtr0, tmpSize0);
            eLIBs_memcpy(buf+tmpSize0, tmpPtr1, size-tmpSize0);
        }

        //update buffer parameter
        DISABLE_OS_TASK_SWITCH();
        buf_par->pRdPtr    += size;
        buf_par->uDataSize -= size;
        buf_par->uFreeSize += size;
        if(buf_par->pRdPtr >= buf_par->pStart + buf_par->uBufSize)
        {
            buf_par->pRdPtr -= buf_par->uBufSize;
        }
        ENABLE_OS_TASK_SWITCH();

        result = size;
    }
    else
    {
        //cache data is not enough for read
        eLIBs_memcpy(buf, tmpPtr0, tmpSize0);
        if(tmpSize1)
        {
            eLIBs_memcpy(buf+tmpSize0, tmpPtr1, tmpSize1);
        }

        //update buffer parameter
        DISABLE_OS_TASK_SWITCH();
        buf_par->pRdPtr    += tmpSize0+tmpSize1;
        buf_par->uDataSize -= tmpSize0+tmpSize1;
        buf_par->uFreeSize += tmpSize0+tmpSize1;
        if(buf_par->pRdPtr >= buf_par->pStart + buf_par->uBufSize)
        {
            buf_par->pRdPtr -= buf_par->uBufSize;
        }
        ENABLE_OS_TASK_SWITCH();

        result = tmpSize0+tmpSize1;
    }

    return result;
}


__s32 virtual_disk_CircleBufReadZero(virtual_disk_dev_buf_manager_t *buf_par, __u8 *buf, __u32 size)
{
    __s32                       result = 0;
    __u32                       tmpSize0, tmpSize1;
    __u8                        *tmpPtr0, *tmpPtr1;

    if(!buf_par || !buf || !size)
    {
        __wrn("No data need be read!\n");
        return 0;
    }

    if(!buf_par->uDataSize)
    {
        __msg("No audio data in buffer!\n");
        return 0;
    }

    //calculate current cache data status
    if((buf_par->pRdPtr + buf_par->uDataSize) > (buf_par->pStart + buf_par->uBufSize))
    {
        tmpPtr0 = buf_par->pRdPtr;
        tmpSize0 = buf_par->pStart + buf_par->uBufSize - buf_par->pRdPtr;

        tmpPtr1 = buf_par->pStart;
        tmpSize1 = buf_par->uDataSize - tmpSize0;
    }
    else
    {
        tmpPtr0 = buf_par->pRdPtr;
        tmpSize0 = buf_par->uDataSize;

        tmpPtr1 = buf_par->pRdPtr + tmpSize0;
        tmpSize1 = 0;
    }

    if((tmpSize0 + tmpSize1) >= size)
    {
        //cache data is enough for read
        if(tmpSize0 >= size)
        {
            eLIBs_memcpy(buf, tmpPtr0, size);
            eLIBs_memset(buf, 0, size);
        }
        else
        {
            eLIBs_memcpy(buf, tmpPtr0, tmpSize0);
            eLIBs_memset(buf, 0, tmpSize0);
            eLIBs_memcpy(buf+tmpSize0, tmpPtr1, size-tmpSize0);
            eLIBs_memset(buf+tmpSize0, 0, size-tmpSize0);
        }

        //update buffer parameter
        DISABLE_OS_TASK_SWITCH();
        buf_par->pRdPtr    += size;
        buf_par->uDataSize -= size;
        buf_par->uFreeSize += size;
        if(buf_par->pRdPtr >= buf_par->pStart + buf_par->uBufSize)
        {
            buf_par->pRdPtr -= buf_par->uBufSize;
        }
        ENABLE_OS_TASK_SWITCH();

        result = size;
    }
    else
    {
        //cache data is not enough for read
        eLIBs_memcpy(buf, tmpPtr0, tmpSize0);
        eLIBs_memset(buf, 0, tmpSize0);
        if(tmpSize1)
        {
            eLIBs_memcpy(buf+tmpSize0, tmpPtr1, tmpSize1);
            eLIBs_memset(buf+tmpSize0, 0, tmpSize1);
        }

        //update buffer parameter
        DISABLE_OS_TASK_SWITCH();
        buf_par->pRdPtr    += tmpSize0+tmpSize1;
        buf_par->uDataSize -= tmpSize0+tmpSize1;
        buf_par->uFreeSize += tmpSize0+tmpSize1;
        if(buf_par->pRdPtr >= buf_par->pStart + buf_par->uBufSize)
        {
            buf_par->pRdPtr -= buf_par->uBufSize;
        }
        ENABLE_OS_TASK_SWITCH();

        result = tmpSize0+tmpSize1;
    }

    return result;
}



/*
*********************************************************************************************************
*                           CIRCLE BUFFER WRITE
*
*Description: circle buffer write.
*
*Arguments  : buf_par   buffer parameter.
*             src       source buffer address;
*             size      size of data need be write;
*
*Return     : result, size of data actully be write.
*********************************************************************************************************
*/
__s32 virtual_disk_CircleBufWrite(virtual_disk_dev_buf_manager_t *buf_par, __u8 *buf, __u32 size)
{
    __s32                       result = 0;
    __u32                       tmpSize0, tmpSize1;
    __u8                        *tmpPtr0, *tmpPtr1;

    if(!buf_par || !buf || !size)
    {
        __wrn("No data need be write!\n");
        return 0;
    }
 
    if(!buf_par->uFreeSize)
    {
        __msg("No free buffer for store audio data!\n");
        return 0;
    }

    //calculate current free buffer status
    if((buf_par->pWrPtr + buf_par->uFreeSize) > (buf_par->pStart + buf_par->uBufSize))
    {
        //free buffer is two segment
        tmpPtr0 = buf_par->pWrPtr;
        tmpSize0 = buf_par->pStart + buf_par->uBufSize - buf_par->pWrPtr;

        tmpPtr1 = buf_par->pStart;
        tmpSize1 = buf_par->uFreeSize - tmpSize0;
   }
    else
    {
        tmpPtr0 = buf_par->pWrPtr;
        tmpSize0 = buf_par->uFreeSize;

        tmpPtr1 = buf_par->pWrPtr + tmpSize0;
        tmpSize1 = 0;
    }

    if((tmpSize0 + tmpSize1) >= size)
    {
        //free buffer is enough for write
        if(tmpSize0 >= size)
        {
            eLIBs_memcpy(tmpPtr0, buf, size);
        }
        else
        {
            eLIBs_memcpy(tmpPtr0, buf, tmpSize0);
            eLIBs_memcpy(tmpPtr1, buf+tmpSize0, size-tmpSize0);
        }

        //update buffer parameter
        DISABLE_OS_TASK_SWITCH();
        buf_par->pWrPtr    += size;
        buf_par->uFreeSize -= size;
        buf_par->uDataSize += size;
        if(buf_par->pWrPtr >= buf_par->pStart + buf_par->uBufSize)
        {
            buf_par->pWrPtr -= buf_par->uBufSize;
        }
        ENABLE_OS_TASK_SWITCH();

        result = size;
    }
    else
    {
        //cache data is not enough for read
        eLIBs_memcpy(tmpPtr0, buf, tmpSize0);
        if(tmpSize1)
        {
            eLIBs_memcpy(tmpPtr1, buf+tmpSize0, tmpSize1);
        }

        //update buffer parameter
        DISABLE_OS_TASK_SWITCH();
        buf_par->pWrPtr    += tmpSize0+tmpSize1;
        buf_par->uDataSize += tmpSize0+tmpSize1;
        buf_par->uFreeSize -= tmpSize0+tmpSize1;
        if(buf_par->pWrPtr >= buf_par->pStart + buf_par->uBufSize)
        {
            buf_par->pWrPtr -= buf_par->uBufSize;
        }
        ENABLE_OS_TASK_SWITCH();

        result = tmpSize0+tmpSize1;
    }

    //__msg("current data size:%x\n", buf_par->uDataSize);
    return result;
}


/*
*********************************************************************************************************
*                           CIRCLE BUFFER FLUSH
*
*Description: circle buffer flush.
*
*Arguments  : buf_par   buffer parameter.
*
*Return     :
*********************************************************************************************************
*/
__s32 virtual_disk_CircleBufFlush(virtual_disk_dev_buf_manager_t *buf_par)
{
    if(!buf_par)
    {
        __wrn("buffer manager parameter is invalid!\n");
        return EPDK_FAIL;
    }

    DISABLE_OS_TASK_SWITCH();
    buf_par->pRdPtr  = buf_par->pWrPtr;
    buf_par->uDataSize = 0;
    buf_par->uFreeSize = buf_par->uBufSize;
    ENABLE_OS_TASK_SWITCH();

    return EPDK_OK;
}


/*
*********************************************************************************************************
*                           QUERY BUFFER SIZE
*
*Description: query buffer size.
*
*Arguments  : buf_par   buffer parameter.
*             type      buffer type need be queried, free/data/total...
*
*Return     : buffer size;
*********************************************************************************************************
*/
__s32 virtual_disk_CircleBufQuerySize(virtual_disk_dev_buf_manager_t *buf_par, query_buf_size_type_t type)
{
    if(!buf_par)
    {
        __wrn("buffer manager parameter is invalid!\n");
        return 0;
    }

    switch(type)
    {
        case VIRTUAL_DISK_QUERY_BUF_SIZE_DATA:
            return buf_par->uDataSize;

        case VIRTUAL_DISK_QUERY_BUF_SIZE_FREE:
            return buf_par->uFreeSize;

        case VIRTUAL_DISK_QUERY_BUF_SIZE_TOTAL:
            return buf_par->uBufSize;

        default:
        {
            __wrn("Unknown type when query buffer size!\n");
            return -1;
        }
    }
}


/*
*********************************************************************************************************
*                           CIRCLE BUFFER RESIZE
*
*Description: circle buffer resize, adjust the buffer size.
*
*Arguments  : buf_par   pointer to buffer parameter.
*             size      buffer size givern from user.
*
*Return     : result;
*               EPDK_OK     resize circle buffer successed;
*               EPDK_FAIL   resize circle buffer failed;
*********************************************************************************************************
*/
__s32 virtual_disk_CircleBufResize(virtual_disk_dev_buf_manager_t *buf_par, __s32 size)
{
    if(!buf_par)
    {
        __wrn("Circle buffer parameter is invalid when resize buffer!\n");
        return EPDK_FAIL;
    }

    DISABLE_OS_TASK_SWITCH();

    __msg("virtual_disk_CircleBufResize\n");
    virtual_disk_CircleBufDestroy(buf_par);
    
    virtual_disk_CircleBufCreate(buf_par, size);        

    ENABLE_OS_TASK_SWITCH();

    return EPDK_OK;
}
