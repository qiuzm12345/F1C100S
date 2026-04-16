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

#ifndef _TVD_DEV_I_H
#define _TVD_DEV_I_H

#include "tvd_inc.h"

#define		AUTO_CHANGE_SYSTEM_EN

extern __tvd_mode_t tvd_mode;   								//符合用户设置的当前的tvd_mode
extern __tvd_mode_all_t tvd_mode_all;   						//所有设置的tvd_mode

extern __s32  tvd_clk_on(void);

extern __s32  tvd_clk_off(void);

extern __s32  tvd_dev_init(__u32 interface, __u32 system,__u32 format,__u32 x_off,__u32 y_off);

extern __s32  tvd_dev_exit(void);

extern __s32 tvd_dev_set_mode(__u32 mode);

#endif

