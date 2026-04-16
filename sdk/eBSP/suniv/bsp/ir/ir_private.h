/*
*********************************************************************************************************
*                                                      eBase
*                                           the Abstract of Hardware
*
*                                   (c) Copyright 2006-2010, holigun China
*                                              All Rights Reserved
*
* File        :  ir_private.h
* Date        :  2011-02-15
* Author      :  Victor
* Version     :  v1.00
* Description:
*                     Operation for IR module,aw1619
*                   这里定义的宏主要是针对IR remote control使用的，对MIR和FIR功能不做任何的定义。
*                   如果使用MIR和FIR则应该在其他文件夹下单独创建新的接口以支持IrDA协议栈。
*                   MIR/FIR主要用作红外数据通信。
* History     :
*      <author>          <time>             <version >          <desc>
*       Victor         2011-02-15              1.0              create this file
*
*********************************************************************************************************
*/
#ifndef _IR_PRIVATE_H_
#define _IR_PRIVATE_H_

#include "../bsp_i.h"

#define IR_MODULE_NUM         (1)

#define IR_REG_BASE_ADDR     0x01C22C00

#define IR_FIFO_SIZE         (64)

/*---------register  offset---------

IR remote control just use:
		1.control register
		2.rx FIFO register
		3.rx interrupt control register
		4.rx status register
		5.cir configure register
*/

#define  IR_REG_o_CTRL     (0x00)  /*IR Control Register---used for ir */
#define  IR_REG_o_RXCTL    (0x10)  /*IR RX Configure Register */
#define  IR_REG_o_RXFIFO   (0x20)  /*IR RX Configure Register */
#define  IR_REG_o_RXINT    (0x2C)  /*IR RX Configure Register */
#define  IR_REG_o_RXSTA    (0x30)  /*IR RX Address Register */
#define  IR_REG_o_CONFIG   (0x34)  /*IR RX Counter Register */



/* (1) IR control register */
/* 31:9 bit reserved */
#define IR_CTRL_CGPO         (0x01<<8) /*CIR Mode for Tx pin,0:low level,1:high level,not used! */
/* 7:6bit reserved */
#define IR_CTRL_MODE_MASK    (0x03<< 4) /*irDA mode */
#define IR_MIR_0576_MODE     (0x00<< 4) /*0.576Mbit/s-MIR mode,not used! */
#define IR_MIR_1152_MODE     (0x01<< 4) /*1.152Mbit/s-MIR mode,not used! */
#define IR_FIR_4_MODE        (0x02<< 4) /*4.0Mbit/s-FIR mode,not used! */
#define IR_CIR_MODE          (0x03<< 4) /* CIR mode for remote control or wireless keyboard */

#define IR_CTRL_LOOP    (0x01<<3) /* 0:normal mode,1:loop back test,not used! */
#define IR_CTRL_RXEN    (0x01<<1) /* Receiver Block Enable 0:disable 1:enable */
#define IR_CTRL_GEN     (0x01<<0) /* Global Enable,flush all FIFOs and overrides any other block and channel */


/* (2) IR receiver Configure Register */
/* 31:4bit reserved */
#define IR_RXCTL_RPA    (0x01<<3) /* receive packet abort bit,0: not clear rxFIFO upon detect illegal symbol,not used! */
#define IR_RXCTL_RPPI   (0x01<<2) /* receiver pulse polarity invert,0:not invert receiver signal.1:invert receiver signal */
/* IR receiver counter register,not used in ir remote control! */
/* 31:12bit reserved */
#define IR_RXCNT_RPL_MASK (0xfff<<0) /* received packet length,auto clear when new packet found */
//mainly used in MIR/FIR


/* (3) IR receiver FIFO register */
/* 31:8bit reserved */
#define IR_RXFIFO  (0xff<<0) //receiver byte FIFO


/* (4) IR receiver Interrupt Control register */
/*31:12bit reserved */
#define IR_RXINT_RAL_SHIFT   (8)    /* TRIGGER_LEVEL-1 << IR_RXINT_RAL_SHIFT*/
#define IR_RXINT_RAL_MASK    (0x3f<<IR_RXINT_RAL_SHIFT)/* Rx FIFO Available Received Byte Level for interrupt and DMA request */
#define IR_RXINT_RAL_MIDDLE_LEVEL  (((IR_FIFO_SIZE>>1)-1)<<IR_RXINT_RAL_SHIFT)
/*
 * when rxFIFO bytes >= 8 bytes.recommend for FIFOsize/2.
 * TRIGGER_LEVLE = RAL + 1; RAL = {0,1,...,15};According to 16 bytes-FIFO,RAL has 16 levels.
 */
#define IR_RXINT_ALL_EN    (0x33)
#define IR_RXINT_DRQ_EN   (0x01<<5) /* rxFIFO DMA enable 0:disable 1:enable.asserted if reaching RAL.not used! */
#define IR_RXINT_RAI_EN   (0x01<<4) /* rxFIFO Available Interrupt Enable.asserted if reaching RAL. */
#define IR_RXINT_RPEI_EN  (0x01<<1) /* receiver packet end interrupt enable,process frame */
#define IR_RXINT_ROI_EN   (0x01<<0) /* receiver FIFO Over interrupt enable,overflow */


/* (5) IR receivr status reigster */
#define IR_RXSTA_ALL_MASK   (0x13)
#define IR_RXSTA_RA    (0x01<<4) /* rxFIFO available,write 1 to clear 0. 0:rxFIFO not available according its level */
#define IR_RXSTA_RPE   (0x01<<1) /* Receiver packet end flag. 0: in CIR mode,one CIR symbol is receiving or not detect.1:one CIR symbol is received. */
#define IR_RXSTA_ROI   (0x01<<0) /* receiver FIFO Overrun. 0:not overrun. 1:overrun. write 1 to clear 0.  */
#define IR_RXSTA_REMOTE_CTL (IR_RXSTA_RA|IR_RXSTA_RPE|IR_RXSTA_ROI)  /* remote control:three types of interrupt */
#define IR_RXSTA_RAC  (0x7f<<8) /* rxFIFO Available Counter.0:no data,16:16 byte in rxFIFO */

/*CIR configure register*/
/* 31:16bit reserved */
#define IR_CIR_ITHR_MASK        (0xff<<8) /* Idle Threshold for CIR: (ITHR+1)*128*sample_clk */
#define IR_CIR_ITHR_DEFAULT     (0x18<<8)/* if sample no signal exceed idle threshold, ir control enter idle state. */
/* idle threshold,according to the leading word */
#define IR_CIR_NTHR_MASK        (0x3f<<2) /* Noiser Threshold for CIR. <= 0,1,...61 sample durations,taken as noise. */
#define IR_CIR_NTHR_DEFAULT     (0x0a<<2)
/* noise filter,according to the pulse of remoter */
#define IR_CIR_SCS_MASK         (0x03<<0) /* sample clock select for CIR: */
#define IR_CIR_SCS_LEVLE0       (0x00)    /* sample_clk = ir_clk/64 -used for ir */
#define IR_CIR_SCS_LEVLE1       (0x01)    /* sample_clk = ir_clk/128 */
#define IR_CIR_SCS_LEVLE2       (0x02)    /* sample_clk = ir_clk/256 */
#define IR_CIR_SCS_LEVLE3       (0x03)    /* sample_clk = ir_clk/512 */


/* internel use only */
extern void aw_cir_init(__u32 filter, __u32 idle, __u32 sample, __u32 base_addr);
extern void aw_cir_exit(__u32 base_addr);
extern __u8 aw_cir_read_data(__u32 base_addr);
extern __u32  aw_cir_qry_rxINT_status(__u32 base_addr);
extern void aw_cir_clr_rxINT_status(__u32 pending_bit, u32 base_addr);
extern __u32 aw_cir_get_rxfifo_cnt(__u32 base_addr);
extern void aw_cir_enable_rxINT(__u32 irq_type, __u32 base_addr);
extern void aw_cir_disable_rxINT(__u32 irq_type, __u32 base_addr);


#endif //end of file
