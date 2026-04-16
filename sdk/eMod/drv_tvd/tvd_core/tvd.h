/*
**********************************************************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*                                              eBIOS Sub-System
*
*                                   (c) Copyright 2007-2009, Jshwang
*                                             All Rights Reserved
*
* Moudle  : tvd bios module
* File    : tvd.h
*
* By      : Jshwang
* Version : v1.00
* Date    : 2009-9-4 11:17:13
**********************************************************************************************************************
*/
#ifndef _TVD_H_
#define _TVD_H_

#include "epdk.h"

typedef enum
{
	TVD_PL_YUV422,
	TVD_PL_YUV420,
	TVD_MB_YUV420,
}tvd_fmt_t;

typedef enum
{
	TVD_NTSC,
	TVD_PAL,
}tvd_mode_t;

typedef enum
{
	TVD_FRAME_DONE,
	TVD_LOCK,
	TVD_UNLOCK,
}tvd_irq_t;

void	BSP_TVD_init(void);

void	BSP_TVD_irq_enable(__u32 id,tvd_irq_t irq);
void	BSP_TVD_irq_disable(__u32 id,tvd_irq_t irq);
__u32	BSP_TVD_irq_status_get(__u32 id,tvd_irq_t irq);
void	BSP_TVD_irq_status_clear(__u32 id,tvd_irq_t irq);

void	BSP_TVD_capture_on(__u32 id);
void	BSP_TVD_capture_off(__u32 id);

void	BSP_TVD_set_addr_y(__u32 id,__u32 addr);
void	BSP_TVD_set_addr_c(__u32 id,__u32 addr);

void	BSP_TVD_set_width(__u32 id,__u32 w);
void	BSP_TVD_set_width_jump(__u32 id,__u32 j);
void	BSP_TVD_set_height(__u32 id,__u32 h);
void 	BSP_TVD_set_hor_start(__u32 id,__u32 h_start);
void 	BSP_TVD_set_ver_start(__u32 id,__u32 v_start);
__u32 	BSP_TVD_get_hor_start(__u32 id);
__u32 	BSP_TVD_get_ver_start(__u32 id);

void	BSP_TVD_set_fmt(__u32 id,tvd_fmt_t fmt);
void 	BSP_TVD_config(__u32 interface, __u32 system, __u32 format,__u32 x_off,__u32 y_off );
__u32	BSP_TVD_get_status(__u32 id);

void 	BSP_TVD_3D_COMB_Filter(__u32 enable,__u32 addr);
void 	BSP_TVD_input_select(__u32 input);
void 	BSP_TVD_y_peak(__u32 enable);
void 	BSP_TVD_y_peak(__u32 enable);


#endif  /* _TVD_H_ */

