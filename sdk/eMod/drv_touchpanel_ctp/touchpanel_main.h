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

#include "epdk.h"


#define DEV_TP_GSL2681		0
#define DEV_TP_GSL1680		1
#define DEV_TP_ICN8826		2

#define DEV_TP_SELECT		DEV_TP_ICN8826


#define SLAVE_ADDR_GSL2681		0x80
#define SLAVE_ADDR_GSL1680		0x80
#define SLAVE_ADDR_ICN8826		0x90

#if (DEV_TP_SELECT == DEV_TP_GSL2681)
	#define SLAVE_ADDR_DRIVER_IC	SLAVE_ADDR_GSL2681
#elif (DEV_TP_SELECT == DEV_TP_GSL1680)
	#define SLAVE_ADDR_DRIVER_IC	SLAVE_ADDR_GSL1680
#elif (DEV_TP_SELECT == DEV_TP_ICN8826)
	#define SLAVE_ADDR_DRIVER_IC	SLAVE_ADDR_ICN8826
#else
	#error DEV_TP_SELECT is error, please config DEV_TP_SELECT to 0/1/2/!
#endif


#define    TP_ABS(x)            (((x)>0)?(x):(-(x)))
#define    TP_MAX(a,b)          (((a) > (b)) ? (a) : (b))
#define    TP_MIN(a,b)          (((a) < (b)) ? (a) : (b))

#define    TP_FIFO_TIRGGER_LEVEL    TP_FIFO_LEVEL08          /* 必须是偶数 */
#define    TP_GET_DATA_SIZE        (TP_FIFO_TIRGGER_LEVEL>>1)/* 一次取x，y值的数目 */
#define    TP_ONE_TIME              TP_GET_DATA_SIZE         /* 一次采样过程中，采集数据的次数 */
#define    TP_DATA_BUFFER_MASK     (0x3f) /* 掩码 */
#define    TP_DATA_BUFFER_SIZE     (0x40) /* 本地存储采样信息大小，64 bytes */
#define    TP_START_POINT          (1)    /* 第一点开始发送消息 */

#define TABLE_SIZE(a) (sizeof(a)/sizeof(a[0]))

extern  __s32  touchpanel_init(void);
extern  __s32  touchpanel_exit(void);
extern void tp_send_msg(__input_dev_t *dev, __ev_tp_msg_t *msg);

#endif  /*_TOUCHPANEL_MAIN_H_*/

