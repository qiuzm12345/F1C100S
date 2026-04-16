/*
*********************************************************************************************************
*											        ePDK
*						            the Easy Portable/Player Develop Kits
*									          ir keyboard driver
*
*						        (c) Copyright 2006-2007, Steven.ZGJ China
*											All	Rights Reserved
*
* File    : drv_touchpanel_i.h
* By      : jerry
* Version : V1.00
*********************************************************************************************************
*/
#ifndef  _TOUCHPANEL_MAIN_H_
#define  _TOUCHPANEL_MAIN_H_

#include  "drv_touchpanel_i.h"
#include  "stroke.h"
#include  "tp_para.h"
#include  "tp_bitops.h"


#define   TP_LP_OFFSET           16         //区分点和移动的像素大小,需要是4的倍数,strock.c
#define   PIO_IRQ_MAJOR           (9)

#define    TP_ABS(x)            (((x)>0)?(x):(-(x)))
#define    TP_MAX(a,b)          (((a) > (b)) ? (a) : (b))
#define    TP_MIN(a,b)          (((a) < (b)) ? (a) : (b))

#define    TP_FIFO_TIRGGER_LEVEL    TP_FIFO_LEVEL08          /* 必须是偶数 */
#define    TP_GET_DATA_SIZE        (TP_FIFO_TIRGGER_LEVEL>>1)/* 一次取x，y值的数目 */
#define    TP_ONE_TIME              TP_GET_DATA_SIZE         /* 一次采样过程中，采集数据的次数 */
#define    TP_DATA_BUFFER_MASK     (0x3f) /* 掩码 */
#define    TP_DATA_BUFFER_SIZE     (0x40) /* 本地存储采样信息大小，64 bytes */
#define    TP_START_POINT          (1)    /* 第一点开始发送消息 */

typedef struct tag_tp_point
{
    __s32 x[TP_DATA_BUFFER_SIZE];
    __s32 y[TP_DATA_BUFFER_SIZE];
    __s32 dx[TP_DATA_BUFFER_SIZE];
    __s32 dy[TP_DATA_BUFFER_SIZE];
    __s32 dist[TP_DATA_BUFFER_SIZE];
}
__tp_point_t;

typedef struct tag_tp_delta_xy
{
    __s32 dx;
    __s32 dy;
}
__tp_delta_xy;

typedef struct __TP_INFO_SET
{
    __u32   pertime;            //描述间隔多少次发送一次消息
    __u32   offset;             //描述x或者y方向偏差多少像素认为是一次move动作
}
__tp_info_set_t;

extern  __s32  touchpanel_init(void);
extern  __s32  touchpanel_exit(void);

extern void tp_set_onepoint_mode(void);
extern void tp_set_dualpoint_mode(void);

#endif  /*_TOUCHPANEL_MAIN_H_*/
