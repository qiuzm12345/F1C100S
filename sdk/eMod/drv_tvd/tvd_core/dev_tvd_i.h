/*
*********************************************************************************************************
*                                                    MELIS
*                                    the Easy Portable/Player Develop Kits
*                                                 TVD Driver
*
*                                    (c) Copyright 2012-2016, Kingvan.Tong China
*                                             All Rights Reserved
*
* File    : drv_tvd.h
* By      : Kingvan
* Version : v1.0
* Date    : 2012-9-27
* Descript:
* Update  : date                auther         ver     notes
*           2012-9-27 11:09:13  Kingvan.Tong   2.0     build the file.
*********************************************************************************************************
*/
#ifndef _DEV_TVD_I_H_
#define _DEV_TVD_I_H_

#include "tvd_inc.h"
#include "tvd.h"
#include "tvd_linklist_manager.h"

#define DI_BUFFER_NUM	(TVD_BUFFER_NUM)
typedef struct tag_TVD_DI_MODE
{
	 __u8						di_task ;
	__u32 						video_src_size ;
	ES_FILE  					*fp_di;
	DI_Fb_Addr_t 				DI_Fb_Addr ;
	DI_Source_Config_t 			DI_Source_Config;
	__tvd_frame_t 				di_frame[DI_BUFFER_NUM];
	__s32						size;
	__tvd_frame_t 				*p_di_frame[DI_BUFFER_NUM];

	__tvd_linklist_manager_t 	*di_full ;
	__tvd_linklist_manager_t	*di_free ;
}__tvd_di_mode_t ;
typedef struct STRUCT_TVD_DEV
{
	__u32			interface;
	__u32 			system;
	__u32			tvd_id;

	__krnl_event_t  *tvd_lock;    ///对TVD_DEV操作进行互斥的semaphore

	__hdle  		tvd_ahbclk;
	__hdle  		tvd_sdramclk;
	__hdle  		tvd_outclk;


	__s32   tvd_frame_num;  //表示有效的tvd_frame的个数, <= TVD_BUFFER_NUM
	__tvd_frame_t tvd_frame[TVD_BUFFER_NUM];
	__tvd_frame_t *p_tvd_frame[TVD_BUFFER_NUM];
	__s32 frame_id_last;//存放上一次index
	__s32 frame_id_last_b;//
	__tvd_linklist_manager_t    *full2; //管理帧队列,分为装完的帧，和空闲的帧
	__tvd_linklist_manager_t    *free2;
	__s32       diftion;
	__s64       pts;  //记录得到的当前的PTS
	__u32       pts_flag; //设置PTS的获取方式，aux = 0:CSI自己算PTS; 1:通过回调函数得到PTS; 2.不需要PTS
	__pCBK_t    CB_GetPts;

	__tvd_mode_t tvd_mode_last;//最后一次的配置，某些场合需要暂存下来
	tvd_fmt_t		format ;
	__u32			filter_3D_en ;
	__u32 			status_task_id;
	//	供用户配置参数，用于某些不是标准的cvbs 输入，左右上下可能会有一些
	// 黑边，通过这两个 值来修改
	__u32			x_off ;
	__u32			y_off ;
}__tvd_dev_t;

#endif  /* _DEV_TVD_I_H_ */

