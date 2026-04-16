/*
*********************************************************************************************************
*                                                           eBase
*                                           the Abstract of Hardware
*
*                                   (c) Copyright 2006-2010, AW China
*                                                   All Rights Reserved
*
* File        :  lradc_private.h
* Date        :  2011-01-25
* Author      :  Victor
* Version     :  v1.00
* Description:
*                    Operation for LRADC module,aw1619,在20的基础上增加了hold key功能，连续按键时间设置功能。
*                       no need to configure clk, ccmu and GPIO
* History     :
*      <author>          <time>             <version >          <desc>
*       Victor        2011-01-25              1.0              create this file
*********************************************************************************************************
*/
#ifndef _LRADC_PRIVATE_H_
#define _LRADC_PRIVATE_H_

#include "../bsp_i.h"

#define LRADC_MODULE_NUM         (1)

#define LRADC_REG_BASE_ADDR     0x01C23400  // physical base address

/* register  offset */
#define LRADC_CTRL_REG          (0x00) //control register
#define LRADC_INTCTRL_REG       (0x04) //interrupt control register
#define LRADC_INTSTAT_REG       (0x08) //interrupt status register
#define LRADC_DATA0_REG         (0x0C) //data register for ADC0
#define LRADC_DATA1_REG         (0x10) //data register for ADC1


/* 1.lradc control register */
#define LRADCK_MOD_EN           (0x01<<0)
/* bit-1 reserved */
#define LRADCK_SAMPLE_MASK      (0x03<<2) /* first  &~() then |() */
#define LRADCK_SAMPLE_250HZ     (0x00<<2)
#define LRADCK_SAMPLE_125HZ     (0x01<<2)
#define LRADCK_SAMPLE_63HZ      (0x02<<2)
#define LRADCK_SAMPLE_32HZ      (0x03<<2)
#define LRADCK_SAMPLE_DEFAULT   LRADCK_SAMPLE_63HZ /* 16ms */

#define  LRADCK_LEVELB_MASK     (0x03<<4) /* first  &~() then |() */
#define  LRADCK_LEVELB_1_6V     (0x03<<4)
#define  LRADCK_LEVELB_1_7V     (0x02<<4)
#define  LRADCK_LEVELB_1_8V     (0x01<<4) /* 采用holdkey的话建议设置为1.8v */
#define  LRADCK_LEVELB_1_9V     (0x00<<4) /* 不用holdkey的话建议设置为1.9v */
#define  LRADCK_LEVELB_DEFALUT  LRADCK_LEVELB_1_9V

#define  LRADCK_SAMPLE_HOLD_EN  (0x01<<6)  /* lradc sample hold enable,default is enable.*/

#define  LRADCK_HOLDKEY_EN      (0x01<<7) /* 0:enable; 1:disable,waring: spec error! */

#define  LRADCK_HOLDKEY_INTERVAL (0xf<<8) /* levelA->levelB n+1 samples,default:3 samples */

#define  LRADCK_KEYMODE_MASK       (0x3<<12) /* mask */
#define  LRADCK_NORMAL_MODE     (0x0<<12) /* 推荐使用,默认值 */
#define  LRADCK_SINGLE_MODE     (0x1<<12) /* 不可用 */
#define  LRADCK_CONTINUOUS_MODE (0x2<<12) /* 16-19bits for continuous time key data */
/* 15:14bits reserved */
#define LRADCK_CONTINUOUS_TIME_MASK  (0xf<<16) /* continue mode time select,8*(N+1) samples as a valid sample data */
/* 21:20bits reserved */
#define LRADCK_CHAN_NUM            (2) /* 实际上只有ADC0 */
#define LRADCK_ONE_CHAN            (1) /* 1路adc */
#define LRADCK_TWO_CHAN            (2) /* 无用 */
#define LRADCK_CHAN_MASK         (0x03<<22)
#define LRADCK_ADC0_CHAN_MASK    (0x00<<22) /* one channel:  ADC 0,used! */
#define LRADCK_ADC1_CHAN_MASK    (0x01<<22) /* one channel:  ADC 1,not used!不可用 */
#define LRADCK_ADC01_CHAN_MASK   (0x02<<22) /* two channel: ADC 0 & ADC 1，不可用 */
#define LRADCK_DEBOUNCE_TIME     (0xff<<24) /* 设置为0,first key sample delay */


/* lradc interrupt control register default: 0x0000_0000 */
#define LRADCK0_DATA_IRQ_EN     (0x01<<0)
#define LRADCK0_FST_IRQ_EN      (0x01<<1) /* Key Down IRQ,必须在keyup后打开，第一次到来后关闭 */
#define LRADCK0_HOLDKEY_IRQ_EN  (0x01<<2) /* holdkey press down */
#define LRADCK0_HOLDALR_IRQ_EN  (0x01<<3) /* holdkey already press down */
#define LRADCK0_LAST_IRQ_EN     (0x01<<4) /* Key Up IRQ */
#define LRADCK0_IRQ_EN_ALL      (LRADCK0_DATA_IRQ_EN|LRADCK0_FST_IRQ_EN|LRADCK0_LAST_IRQ_EN)
/* 7-5bits reserved */
#define LRADCK1_DATA_IRQ_EN     (0x01<<8)
#define LRADCK1_FST_IRQ_EN      (0x01<<9)  /* Key Down IRQ,必须在keyup后打开，第一次到来后关闭 */
#define LRADCK1_HOLDKEY_IRQ_EN  (0x01<<10) /* holdkey press down */
#define LRADCK1_HOLDALR_IRQ_EN  (0x01<<11) /* holdkey already press down */
#define LRADCK1_LAST_IRQ_EN     (0x01<<12)  /* Key Up IRQ */
#define LRADCK1_IRQ_EN_ALL      (LRADCK1_DATA_IRQ_EN|LRADCK1_FST_IRQ_EN|LRADCK1_LAST_IRQ_EN)
/* 31:13 bits reserved */


/*-lradc Interrupt status register default: 0x0000_0000 -*/
#define LRADCK0_DATA_PENDING    (0x01<<0)  /* write 1 to clear it */
#define LRADCK0_FST_PENDING     (0x01<<1)  /* write 1 to clear it, Key Down */
#define LRADCK0_HOLDKEY_PENDING (0x01<<2)  /* write 1 to clear it，Hold key press down */
#define LRADCK0_HOLDALR_PENDING (0x01<<3)  /* write 1 to clear it, hold key already press down */
#define LRADCK0_LAST_PENDING    (0x01<<4)  /* write 1 to clear it,key up */
#define LRADCK0_PENDING_MASK    (0x1f<<0) /* adc0 pending bit */
/* 7:5bits reserved */
#define LRADCK1_DATA_PENDING    (0x01<<8)  /* write 1 to clear it */
#define LRADCK1_FST_PENDING     (0x01<<9)  /* write 1 to clear it,key down */
#define LRADCK1_HOLDKEY_PENDING (0x01<<10) /* write 1 to clear it,hold key press down */
#define LRADCK1_HOLDALR_PENDING (0x01<<11) /* write 1 to clear it,hold key already press down */
#define LRADCK1_LAST_PENDING    (0x01<<12)  /* write 1 to clear it */
#define LRADCK1_PENDING_MASK    (0x1f<<8)  /* adc1 pending bit */
/* 31:13 bits reserved */
#define LRADCK_PENDING_MASK (LRADCK0_PENDING_MASK|LRADCK1_PENDING_MASK)


/* Lradc data register */
#define LRADCK_DATA_MASK           (0x3f)
#define LRADCK_DEFAULT_KEYVALUE    (0x3f)
/* lradc data register 0 */
/* 31:6 bit reserved */
/* 5:0 bit ,lradc data for ADC0 */

/* lradc data register 1 */
/* 31:6 bit reserved */
/* 5:0 bit ,lradc data for ADC1 */


/* coherence with user interface,keep updated */
typedef enum
{
	 KEYC_SMAPLE_250HZ =  1,  //4ms
	 KEYC_SMAPLE_125HZ     ,  //8ms
	 KEYC_SMAPLE_63HZ      ,  //16ms
	 KEYC_SMAPLE_32HZ      ,  //32ms
}KEYC_SAMPLE_F;

typedef enum
{
	 KEYC_LEVELB_1_6V  =  1,
	 KEYC_LEVELB_1_7V      ,
	 KEYC_LEVELB_1_8V      ,
	 KEYC_LEVELB_1_9V      ,
}KEYC_LEVEL_B;


/* lradc BSP internel use only */
extern void aw_lradck_init(__u32 channel, __u32 sample, __u32 voltageB, __u32 base_addr);
extern void aw_lradck_exit(__u32 base_addr);
extern void aw_lradck_start(__u32 base_addr);
extern void aw_lradck_stop(__u32 base_addr);
extern void aw_lradck_enable_INT(__u32 irq_type, __u32 base_addr);
extern void aw_lradck_disable_INT(__u32 irq_type, __u32 base_addr);
extern __u32 aw_lradck_query_INT(__u32 base_addr);
extern void aw_lradck_clear_pending(__u32 pending_bit, __u32 base_addr);
extern __u32 aw_lradck_read_data0(__u32 base_addr);
extern __u32 aw_lradck_read_data1(__u32 base_addr);

extern __u32 aw_lradck_is_keydown_on(__u32 base_addr);


#endif
