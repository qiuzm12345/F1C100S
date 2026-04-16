/*
*********************************************************************************************************
*                                                           eBase
*                                           the Abstract of Hardware
*
*                                   (c) Copyright 2006-2010, holigun China
*                                                   All Rights Reserved
*
* File        :  tp_private.h
* Date        :  2011-02-24
* Author      :  Victor
* Version     :  v1.00
* Description:
*                                   Operation for TP module,aw1619
* History     :
*      <author>          <time>             <version >          <desc>
*       Victor         2011-02-24            1.0           create this file
*********************************************************************************************************
*/

#ifndef _TPC_PRIVATE_H_
#define _TPC_PRIVATE_H_

#include "../bsp_i.h"


#define TP_REG_BASE_ADDR    (0x01C24800)
#define TP_REG_IO_ADDR		(0X01C20800)
#define TP_IO_CONFIG 		(0X00)//IO 默认为一般io，使用TP时,必须将该寄存器设置为tp 功能

#define  TP_REG_CTRL                (0x00) /* TP control register */
#define  TP_REG_CTRL1				(0x04)
#define  TP_REG_PMCTRL              (0x08) /* TP pressure measurement control register */
#define  TP_REG_MAFILTER_CTRL       (0x0C) /* reserved for future  */
//#define  TP_REG_XXX_RESERVE1        (0) /* reserved for future  */
#define  TP_REG_INT_FIFOC           (0x10) /* TP Interrupt & FIFO control register */
#define  TP_REG_INT_FIFOS           (0x14) /* TP Interrupt & FIFO status register */
#define  TP_REG_COM_DATA            (0x1C) /*COMMOM DATA*/
#define  TP_REG_DATA                (0x24) /* TP Data register */
#define  TP_REG_IOCONFIG			(0X28)
#define  TP_REG_IOPORT_DATA			(0X2C)
/* tp control register 1 bitmap */
#define TP_MODULE_EN    		(0x1U << 5)
#define TP_MODULE_EN_BIT_POS 	(5)
#define TP_AUX_ANIN_EN  		(0x1U << 1)   /* not used */
#define TP_AUX_FUNC_SEL 		(0x1U << 2)   /* 0:TP ; 1:normal adc */
#define TP_AUX_ANIN_SEL_MASK 	(0x7<<3) /* not used */

#define TP_DR_SEL_MASK  (0x3U <<6) /* 转换速率,时间必须小 */
#define TP_DR_512K      (0x0U <<6) /* 2us */
#define TP_DR_1M        (0x1U <<6) /* 1us --used this */
#define TP_DR_2M        (0x2U <<6) /* 500ns */
#define TP_DR_4M        (0x3U <<6) /* 250ns */

// ((TACQ+1)*16 ) / clk_in  = time
#define TP_TACQ_MASK    (0xffff<<0)//) /* 捕获时间,时间长会准确，但是采样率会受限 */
#define TP_TACQ_LEVLE00 (0x08<<0)//
#define TP_TACQ_LEVLE01 (0x10<<0)//
#define TP_TACQ_LEVLE02 (0x20<<0)// if clk_in = 4M,time = ((32+1)*16)/4M = 132us
#define TP_TACQ_LEVLE03 (0x40<<0)// if clk_in = 4M,time = ((64+1)*16)/4M = 260us
#define TP_TACQ_LEVLE04 (0x80<<0)// if clk_in = 4M,time = ((128+1)*16)/4M = 516us
#define TP_TACQ_LEVLE05 (0x100<<0)// if clk_in = 4M,time = ((256+1)*16)/4M = 1.028ms
#define TP_TACQ_LEVLE06 (0x200<<0)// if clk_in = 4M,time = ((512+1)*16)/4M = 2.052ms
#define TP_TACQ_LEVLE07 (0x400<<0)//
#define TP_TACQ_LEVLE08 (0x4F<<0)

#define TP_TOGGLE_TIME_MASK (0x3U <<11)/* 19和20的这个bit，只是内部做了平均，实际上还是只有一个data输出 */
#define TP_TOGGLE_TIME01    (0x0U <<11) /* 默认设置为1个toogle */
#define TP_TOGGLE_TIME02    (0x1U <<11)
#define TP_TOGGLE_TIME03    (0x2U <<11)
#define TP_TOGGLE_TIME04    (0x3U <<11)

// 2^(20-TP_SF_DIVxx) / CLK_IN  =  time
/* 采样频率，受限于tacq 采样时间必须比TACQ算出的时间大,FS_TIME > N*TACQ (N为通道数)*/
#define TP_SF_DIV_MASK     (0xFU <<16)
#define TP_SF_DIV00        (0x0U <<16) /*  */
#define TP_SF_DIV01        (0x1U <<16)
#define TP_SF_DIV02        (0x2U <<16)
#define TP_SF_DIV03        (0x3U <<16)
#define TP_SF_DIV04        (0x4U <<16)
#define TP_SF_DIV05        (0x5U <<16)
#define TP_SF_DIV06        (0x6U <<16) /*if clk_in is 4M: 2^(20-6) / 4M = 4.096ms*/
#define TP_SF_DIV07        (0x7U <<16) /*if clk_in is 4M: 2^(20-6) / 4M = 2.048ms*/
#define TP_SF_DIV08        (0x8U <<16) /*if clk_in is 4M: 2^(20-6) / 4M = 1.024ms*/
#define TP_SF_DIV09        (0x9U <<16) /*if clk_in is 4M: 2^(20-6) / 4M = 512us*/
#define TP_SF_DIV10        (0xAU <<16) /*if clk_in is 4M: 2^(20-6) / 4M = 256us*/
#define TP_SF_DIV11        (0xBU <<16) /*if clk_in is 4M: 2^(20-6) / 4M = 128us*/
#define TP_SF_DIV12        (0xCU <<16) /*if clk_in is 4M: 2^(20-6) / 4M = 64us*/
#define TP_SF_DIV13        (0xDU <<16)
#define TP_SF_DIV14        (0xEU <<16)
#define TP_SF_DIV15        (0xFU <<16)

/*clk_in = src/div,if src = 24M,div = 6,then clk_in = 24M/6=4M*/
#define TP_CLK_SRC_MASK    (0x1U<<22)
#define TP_HOSC_SRC        (0x0U<<22)
#define TP_AUDIO_PLL_SRC   (0x1U<<22)

#define TP_CALIBRATE_EN   (0x1U<<7) //(0x1U<<18)
#define TP_FORCE_CAL_EN    (0x1U<<19)

#define TP_ADC_CLK_DIV_MASK (0x3U<<20)
#define TP_ADC_CLK_DIV_2    (0x0U<<20)
#define TP_ADC_CLK_DIV_3    (0x1U<<20)
#define TP_ADC_CLK_DIV_6    (0x2U<<20)  /* must set this option, 4MHZ */
/* 21bit reserved */
#define TP_FST_DLY_DIV     (0x1U <<23) /* 1ms first delay  */

#define TP_FST_DLY_MASK    (0xffU<<24)
#define TP_FST_DLY_0MS     (~(TP_FST_DLY_MASK))
#define TP_FST_DLY_1MS     (0x01U<<24)
#define TP_FST_DLY_2MS     (0x02U<<24)
#define TP_FST_DLY_3MS     (0x03U<<24)
#define TP_FST_DLY_4MS     (0x04U<<24)
#define TP_FST_DLY_5MS     (0x05U<<24)
#define TP_FST_DLY_10MS    (0x0AU<<24)
#define TP_FST_DLY_15MS    (0x10U<<24)
#define TP_FST_DLY_20MS    (0x14U<<24)


/* 2. TP touch mode, pressure measurement and touch sensitive control register */
#define TP_PR_MM_EN         (0x1U << 0)
#define TP_PR_MM_EN_BIT_POS  (0)
#define TP_DUAL_POINT_EN    (0x1U << 1)  /* dual point enable bit--必须设置 */
/* bit 2-3 reserved */
#define TP_PR_MM_CC_MASK    (0x7U)
#define TP_PR_MM_CC_BIT_POS  (4)
#define TP_PR_MM_CC_100uA   (0x0U)
#define TP_PR_MM_CC_200uA   (0x1U)
#define TP_PR_MM_CC_300uA   (0x2U)
#define TP_PR_MM_CC_400uA   (0x3U)
#define TP_PR_MM_CC_500uA   (0x4U)
/* bit-7 reserved */
//#define TP_PR_MM_THRESHOLD_MASK  (0x7ffU << 8)
//#define TP_MOST_SENSITIVE        (0x000U << 8)
//#define TP_LEAST_SENSITIVE       (0x3ffU << 8)
#define TP_PR_MM_THRESHOLD_MASK  	(0x7ffU)
#define TP_PR_MM_THRESHOLD_BIT_POS  (8)
#define TP_MOST_SENSITIVE        	(0x000U)
#define TP_LEAST_SENSITIVE       	(0x3ffU)

/* bit-19 reserved */
#define TP_MODE_SELECT_MASK   (0x3U << 26) /* tp mode select: 4 mode */
#define TP_MODE_SINGLE        (0x0U << 26) /* single mode : x,y.                         */
#define TP_MODE_DUAL          (0x1U << 26) /* dual mode   : x,y,delta_x,delta_y.         */
#define TP_MODE_DELTAZ        (0x2U << 26) /* presure mode: x,y,delta_x,delta_y,delta_z. */
#define TP_MODE_Z1Z2          (0x3U << 26) /* debug mode  : x,y,delta_x,delta_y,z1,z2.   */
/* bit 22-27 reserved */
#define TP_SENSITIVITY_MASK   	(0xFU << 28)
#define TP_SENSITIVITY_BIT_POS  (28)
#define TP_SENSITIVITY_LEVEL08 	(0x8U << 28)
#define TP_SENSITIVITY_LEVEL09 	(0x9U << 28)
#define TP_SENSITIVITY_LEVEL10 	(0xaU << 28)
#define TP_SENSITIVITY_LEVEL11 	(0xbU << 28)
#define TP_SENSITIVITY_LEVEL12 	(0xcU << 28)
#define TP_SENSITIVITY_LEVEL13 	(0xdU << 28)
#define TP_SENSITIVITY_LEVEL14 	(0xeU << 28)
#define TP_SENSITIVITY_LEVEL15 	(0xfU << 28)


/* interrupt & fifo control register */
#define TP_FIRST_IRQ_EN 	(0x01 << 0)
#define TP_LAST_IRQ_EN 		(0x01 << 1)
#define TP_DATA_IRQ_EN 		(0x01 << 16)
#define TP_FIFO_OV_IRQ_EN 	(0x01 << 17)
#define TP_DATA_DRQ_EN 		(0x01 << 7)
#define TP_IRQ_EN_MASK     	(TP_FIRST_IRQ_EN|TP_LAST_IRQ_EN|TP_DATA_IRQ_EN|TP_FIFO_OV_IRQ_EN|TP_DATA_DRQ_EN)

#define TP_FLUSH_FIFO_FLAG (0x1U << 4)

#define TP_FIFO_LEVEL_MASK  (0x1FU << 8)
#define TP_FIFO_BIT_POS     (8)
#define TP_FIFO_LEVEL_01    (0x0U << 8)
#define TP_FIFO_LEVEL_08    (0x7U << 8)
#define TP_FIFO_LEVEL_16    (0xFU << 8)
#define TP_FIFO_LEVEL_32    (0x1FU<< 8)
/* bit 13-31 reserved */


/* interrupt & fifo status register */
#define TP_FIRST_IRQ_PENDING    (0x1 << 0)
#define TP_LAST_IRQ_PENDING     (0x1 << 1)
#define TP_DATA_IRQ_PENDING     (0x1 << 16)
#define TP_FIFO_OV_IRQ_PENDING  (0x1 << 17)
#define TP_IRQ_PENDING_MASK     (TP_FIRST_IRQ_PENDING|TP_LAST_IRQ_PENDING \
									|TP_DATA_IRQ_PENDING|TP_FIFO_OV_IRQ_PENDING)
#define TP_FIFO_CNT_MASK  	(0x1f << 8)

/* fifo data */
#define TP_DATA_MASK        (0xfffU) //(0x7ff)


#define TP_FUNCTION_EN 		(0x1U << 5)	//TP function
/*TP ADC channel select*/
#define TP_ADC_CHAN_MASK 	(0xf << 0)
#define TP_CHAN0_SELECT 	(0x01U << 0) /* 0:disable 1:ennable*/
#define TP_CHAN1_SELECT 	(0x01U << 1)
#define TP_CHAN2_SELECT 	(0x01U << 2)
#define TP_CHAN3_SELECT 	(0x01U << 3)

#define TP_MODE__MASK 		(0x01U << 4) /*0:TP   1:auxiliary ADC*/
#define TP_MODE_SELECT_TP 	(0x00U << 4)
#define TP_MODE_SELECT_ADC 	(0x01U << 4)

/*TP port function select,channel select */
#define TP_X1_MASK 	(0Xf << 0)
#define TP_X2_MASK 	(0Xf << 4)
#define TP_Y1_MASK 	(0Xf << 8)
#define TP_Y2_MASK 	(0Xf << 12)
#define TP_X1 		(0X2 << 0)
#define TP_X2 		(0X2 << 4)
#define TP_Y1 		(0X2 << 8)
#define TP_Y2 		(0X2 << 12)


extern void aw_tp_set_work_mode(__u32 base_addr, __u32 mode);// new
extern void aw_tp_set_fifo_depth(__u32 base_addr, __u32 fifo_depth);
extern void aw_tp_flush_fifo(__u32 base_addr);
extern void aw_tp_module_onoff(__u32 base_addr, __u32 on_off);
extern void aw_tp_set_sample_rate(__u32 base_addr, __u32 sample_rate);
extern void aw_tp_set_tacq(__u32 base_addr, __u32 tacq);
extern void aw_tp_set_tc(__u32 base_addr, __u32 tc);// new
extern __u32 aw_tp_read_data(__u32 base_addr);
extern void aw_tp_set_sensitivity(__u32 base_addr, __u32 sensitivity);
extern void aw_tp_pressure_detect_onoff(__u32 base_addr, __u32 on_off);// new
extern void aw_tp_set_pressure_threshold(__u32 base_addr, __u32 threshold);// new
extern void aw_tp_set_pressure_current(__u32 base_addr, __u32 p_current);// new
extern void aw_tp_enable_irq(__u32 base_addr, __u32 irq_type);
extern void aw_tp_disable_irq(__u32 base_addr, __u32 irq_type);
extern __u32 aw_tp_qry_irq_pending(__u32 base_addr);
extern void aw_tp_clr_irq_pending(__u32 base_addr, __u32 pending_bit);
extern void aw_tp_set_calibration(__u32 base_addr);
extern void aw_tp_set_fstdlytime(__u32 base_addr, __u32 delay_ms);
extern void aw_tp_set_src_divider(__u32 base_addr, __u32 div);// change
extern void aw_tpadc_select_channel(__u32 base_addr, __u32 channel);//add
extern void aw_tp_select_mode(__u32 base_addr, __u32 mode);//add

#endif /* #ifndef _TP_PRIVATE_H_ */
