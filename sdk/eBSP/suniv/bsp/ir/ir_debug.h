/*
*********************************************************************************************************
*                                                   eBase
*                                           the Abstract of Hardware
*
*                                   (c) Copyright 2006-2010, holigun China
*                                              All Rights Reserved
*
* File        :  ir_debug.h
* Date        :  2011-02-15
* Author      :  Victor
* Version     :  v1.00
* Description:
*                Operation for IR module,aw1619,调试使用
* History     :
*      <author>          <time>             <version >          <desc>
*       Victor         2011-02-15              1.0           create this file
*
*********************************************************************************************************
*/
#ifndef _IR_DEBUG_H_
#define _IR_DEBUG_H_

/* OSAL提供的打印接口 */
extern  int  OSAL_printf( const char * str, ...);

#define ir__dbg(...)    		(OSAL_printf("IR:L%d(%s):", __LINE__, __FILE__),    \
									OSAL_printf(__VA_ARGS__))

#define IR_DEBUG_LEVEL  0

#if(IR_DEBUG_LEVEL == 0)
#define  IR_DBG(...)
//#define  IR_DBG		__log
#elif(IR_DEBUG_LEVEL == 1)
#define  IR_DBG    ir__dbg
#endif

/* printf receive data, for decode various ir remote format */
#define IR_DECODE_DEBUG (0)

typedef struct tag_ir_ctrl_reg
{
	__u32 GEN:1;
	__u32 RXEN:1;
	__u32 TXEN:1;
	__u32 LOOP:1;
	__u32 MD:2;
	__u32 reserved0:2;
	__u32 CGPO:1;
	__u32 reserved1:23;
}__ir_ctrl_reg_t;

typedef struct tag_ir_rxfifo_reg
{
	__u32 rx_data:8;
	__u32 reserved:24;
}__ir_rxfifo_reg_t;


typedef struct tag_ir_rxirq_reg
{
	__u32 ROI_EN:1;
	__u32 RPEI_EN:1;
	__u32 RISI_EN:1;
	__u32 CRCI_EN:1;
	__u32 RAI_EN:1;
	__u32 DRQ_EN:1;
	__u32 reserved0:2;
	__u32 RAL:4;
	__u32 reserved1:20;
}__ir_rxirq_reg_t;


typedef struct tag_ir_rxsta_reg
{
	__u32 ROI:1;
	__u32 RPE:1;
	__u32 RIS:1;
	__u32 CRC:1;
	__u32 RA:1;
	__u32 reserved0:3;
	__u32 Rx_cnt:5;
	__u32 reserved1:19;
}__ir_rxsta_reg_t;


typedef struct tag_cir_reg
{
	__u32 SCS:2;
	__u32 NTHR:6;
	__u32 ITHR:8;
	__u32 reserved:16;
}__ir_cir_reg_t;


// register
typedef struct tag_ir_reg
{
  __ir_ctrl_reg_t ctrl;      /*IR Control Register---used for ir */
  __u32 tx_ctl;     /*IR Tx Configure Register */
  __u32 tx_adr;    /*IR Tx Address Register */
  __u32 tx_cnt;    /*IR Tx Counter Register */
  __u32 rx_ctl;    /*IR Rx Configure Register */
  __u32 rx_adr;    /*IR Rx Address Register */
  __u32 rx_cnt;    /*IR Rx Counter Register */
  __u32 tx_fifo;   /*IR Tx FIFO */
  __ir_rxfifo_reg_t rx_fifo;   /*IR Rx FIFO---used for ir */
  __u32 tx_irq;     /*IR Tx Interrupt Control Register */
  __u32 tx_sta;    /*IR Tx Status Register */
  __ir_rxirq_reg_t rx_irq;    /*IR Rx Interrupt Control Register---used for ir */
  __ir_rxsta_reg_t rx_sta;     /*IR Rx Status Register---used for ir */
  __ir_cir_reg_t cir;       /*Consumer IR Configure Register---used for ir*/

}__ir_reg_t;

#endif

