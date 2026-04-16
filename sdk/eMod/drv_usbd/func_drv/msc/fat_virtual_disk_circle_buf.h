/*
*********************************************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*                                             audio driver Module
*
*                                    (c) Copyright 2008-2009, kevin China
*                                             All Rights Reserved
*
* File    : circle_buf.h
* By      : kevin
* Version : V1.0
* Date    : 2009-4-2 19:46
*********************************************************************************************************
*/
#ifndef _CIRCLE_BUF_H_
#define _CIRCLE_BUF_H_
#include "usb_config.h"
typedef struct __virtual_disk_DEV_BUF_MANAGER
{
    __u8        *pStart;        //buffer start address
    __u32       uTotalSize;     //buffer total size
    __u32       uBufSize;       //buffer use size, should be part or full of total size

    __u8        *pRdPtr;        //read pointer
    __u8        *pWrPtr;        //write pointer

    __u32       uDataSize;      //data size
    __u32       uFreeSize;      //free buffer size

} virtual_disk_dev_buf_manager_t;

typedef enum __QUERY_BUF_SIZE_TYPE
{
	VIRTUAL_DISK_QUERY_BUF_SIZE_NONE = 0,      /* 未定义要获取空间的类型           */
	VIRTUAL_DISK_QUERY_BUF_SIZE_DATA,          /* 获取缓冲区内的数据size           */
	VIRTUAL_DISK_QUERY_BUF_SIZE_FREE,          /* 获取缓冲区内的空闲空间size       */
	VIRTUAL_DISK_QUERY_BUF_SIZE_TOTAL,         /* 获取缓冲区总空间                 */
	VIRTUAL_DISK_QUERY_BUF_SIZE_

} query_buf_size_type_t;

__s32 virtual_disk_CircleBufCreate(virtual_disk_dev_buf_manager_t *buf_par, __u32 size);
__s32 virtual_disk_CircleBufDestroy(virtual_disk_dev_buf_manager_t *buf_par);
__s32 virtual_disk_CircleBufRead(virtual_disk_dev_buf_manager_t *buf_par, __u8 *buf, __u32 size);
__s32 virtual_disk_CircleBufReadZero(virtual_disk_dev_buf_manager_t *buf_par, __u8 *buf, __u32 size);
__s32 virtual_disk_CircleBufWrite(virtual_disk_dev_buf_manager_t *buf_par, __u8 *buf, __u32 size);
__s32 virtual_disk_CircleBufFlush(virtual_disk_dev_buf_manager_t *buf_par);
__s32 virtual_disk_CircleBufQuerySize(virtual_disk_dev_buf_manager_t *buf_par, query_buf_size_type_t type);
__s32 virtual_disk_CircleBufResize(virtual_disk_dev_buf_manager_t *buf_par, __s32 size);


#endif /* _CIRCLE_BUF_I_H_ */

