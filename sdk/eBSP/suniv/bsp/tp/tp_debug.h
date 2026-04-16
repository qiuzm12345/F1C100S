/*
*********************************************************************************************************
*                                                     eBase
*                                           the Abstract of Hardware
*
*                                   (c) Copyright 2007-2011, holigun China
*                                                   All Rights Reserved
*
* File        :  tp_debug.h
* Date        :  2011-3-2
* Author      :  Victor
* Version     :  v1.00
* Description:
*                                   Operation for TP module,aw1619;just for debugging
* History     :
*      <author>          <time>             <version >          <desc>
*       Victor         2011-3-2               1.0           create this file
*********************************************************************************************************
*/

#ifndef _TP_DEBUG_H_
#define _TP_DEBUG_H_

/* OSAL提供的打印接口 */
extern  int  OSAL_printf( const char * str, ...);

#define tp__dbg(...)    		(OSAL_printf("TP:L%d(%s):", __LINE__, __FILE__),    \
									OSAL_printf(__VA_ARGS__))

#define TP_DEBUG_LEVEL  1

#if(TP_DEBUG_LEVEL == 0)
#define  TP_DBG(...)
#elif(TP_DEBUG_LEVEL == 1)
#define  TP_DBG    tp__dbg
#endif

// register
typedef struct tag_tp_ctl_reg
{
	__u32 tp_enable    : 1;
	__u32 aul_input_en : 1;
	__u32 fun_select   : 1;
	__u32 aul_input    : 3;
	__u32 tc           : 2;
	__u32 tacq         : 3;
	__u32 toggle_time  : 2;
	__u32 sample_rate  : 4;
	__u32 src          : 1;
	__u32 cal_enable   : 1;
	__u32 force_cal    : 1;
	__u32 clk_div      : 2; /* 20 bit */
	__u32 reserved0    : 1; /* 22 bit */
	__u32 delay_src    : 1;
	__u32 delay_val    : 8;
}__tp_ctl_reg_t;


typedef struct tag_tp_pmm_reg
{
	__u32 pmm_en: 1;
	__u32 dual_en: 1;
	__u32 reserved0:2;
	__u32 pmm_c: 3;
	__u32 reserved1:1;
	__u32 pmm_thr:11;
	__u32 reserved2:1;
	__u32 tp_mode:2;
	__u32 reserved3:6;
	__u32 sensitivity:4;
}__tp_pmm_reg_t;

typedef struct tag_tp_irq_fifo_ctl_reg
{
	__u32 first_IRQ   : 1;
	__u32 last_IRQ    : 1;
	__u32 reserved0   : 2;
	__u32 flush_fifo  : 1;
	__u32 data_IRQ    : 1;
	__u32 OV_IRQ      : 1;
	__u32 data_DRQ    : 1;
	__u32 fifo_level  : 5; /* 32 level */
	__u32 reserved1   : 15;
	__u32 sensity     : 4;

}__tp_irq_fifo_ctl_reg_t;

typedef struct tag_tp_irq_fifo_sta_reg
{
	__u32 first_pending : 1;
	__u32 last_pending  : 1;
	__u32 idle_flag     : 1;
	__u32 reserved2     : 2;
	__u32 data_pending  : 1;
	__u32 OV_pending    : 1;
	__u32 reserved1     : 1;
	__u32 fifo_cnt      : 6;
	__u32 reserved0     : 18;

}__tp_irq_fifo_sta_reg_t;

typedef struct tag_tp_data_reg
{
	__u32 data     : 11;
	__u32 reserved : 21;

}__tp_data_reg_t;


typedef struct tag_tp_reg_info
{
	__tp_ctl_reg_t              ctl;     //0x00
	__tp_pmm_reg_t              pmm;     //0x04
	__u32  reserved0;                    //0x08, reserved for future use
	__u32  reserved1;                    //0x0c, reserved for future use
	__tp_irq_fifo_ctl_reg_t     irq_ctl; //0x10
	__tp_irq_fifo_sta_reg_t     irq_sta; //0x14
 //   __tp_data_reg_t             data;  //0x18

}__tp_reg_t;




#endif
