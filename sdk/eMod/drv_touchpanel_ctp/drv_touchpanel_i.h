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
#ifndef	_DRV_TOUCHPANEL_I_H_
#define	_DRV_TOUCHPANEL_I_H_

#include "epdk.h"

#define INPUT_TP_DEV_NAME  "TP"

typedef struct STRUCT_TOUCHPANEL_DEV
{
	__u32 used;
} __touchpanel_dev_t;


typedef struct STRUCT_TOUCHPANEL_DRV
{
	__u32              mid;
	__u8                used;
	__u8                ndev;
	__touchpanel_dev_t  tp_dev;
	__input_dev_t       *tp_input_dev;
} __touchpanel_drv_t;


typedef struct TP_ADJUST_PT_SET
{
	__u16   disp_x;               //屏幕上的x坐标
	__u16   disp_y;               //屏幕上的y坐标
	__u16   tp_x;                 //TP转换的x坐标
	__u16   tp_y;                 //TP转换的y坐标
} _tp_adjust_pt_set_t;

//此数据结构保留
typedef struct TP_PRIVATE_DATA_SET
{
	__u8              main_tid;           //主线程的id
	__u8              calibrate_tid;      //校准线程的id
	__krnl_event_t   *tp_sem_adret;       //用于通知，表示当前次校准已经完成
	__krnl_event_t   *tp_sem_calibrate;   //用于启动校准线程
	__krnl_event_t   *tp_sem_data;        //用于通知数据采集已经ok
	__krnl_event_t   *tp_sem_main;        //用于通知采集数据线程

	__s16             xpre;               //前一次点的x坐标
	__s16             ypre;               //前一次点的y坐标

	__s32             calibrate_para[7];  //校准使用的参数

	__s16             tp_calibrate_enable;   //允许校准的参数，=0，表示禁止读取数据  =1，表示允许读取数据
	__s16             tp_calibrate_result;   //校准的结果, =0, 校准成功          =-1, 校准失败

	__u16             calibrate_x;        //校准得出的x坐标
	__u16             calibrate_y;        //校准得出的y坐标

	__s16             crt_x[4];           //当前的xAD
	__s16             crt_y[4];           //当前的yAD
	__s16             crt_pressure[4];
	__s16             crt_eventid[4];
	__s32             crt_enable;         //当前转换的标志
	ES_FILE          *hIIC;				  //iic接口句柄
	__hdle			  hReset;			  //reset pin
	__hdle			  hInt;				  //int pin
	__s32			  type;				  //0: GT827
	__s32             irq_mode;           //0x00:positive edge 0x01: negative edge 0x02:high level 0x03: low level 0x04:double edge
	__s32             screen_max_x;
	__s32             screen_max_y;

	__bool		tpDisable;			//触摸禁止
} _tp_private_data_set_t;


extern  __dev_devop_t  touchpanel_dev_ops;
extern __touchpanel_drv_t      touchpanel_drv;
extern _tp_private_data_set_t  tp_private;

__s32 DRV_TP_MInit(void);
__s32 DRV_TP_MExit(void);
__mp *DRV_TP_MOpen(__u32 mid, __u32 mode);
__s32 DRV_TP_MClose(__mp *mp);
__u32 DRV_TP_MRead(void *pdata, __u32 size, __u32 n, __mp *mp);
__u32 DRV_TP_MWrite(const void *pdata, __u32 size, __u32 n, __mp *mp);
__s32 DRV_TP_MIoctrl(__mp *mp, __u32 cmd, __s32 aux, void *pbuffer);



#endif	/* _DRV_TOUCHPANEL_I_H_ */
