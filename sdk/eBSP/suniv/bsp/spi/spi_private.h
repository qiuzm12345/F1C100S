/*
*********************************************************************************************************
*                                                           eBase
*                                           the Abstract of Hardware
*
*                                   (c) Copyright 2006-2010, holigun China
*                                                   All Rights Reserved
*
* File        :  spi_private.h
* Date        :  2011-02-12
* Author      :  Victor
* Version     :  v1.00
* Description:
*                                   Operation for SPI module,aw1619
* History     :
*      <author>          <time>             <version >          <desc>
*       Victor         2011-02-12              1.0           create this file
*********************************************************************************************************
*/
#ifndef _SPI_PRIVATE_H_
#define _SPI_PRIVATE_H_

#include "../bsp_i.h"

#define SPI_MODULE_NUM      (2)

#define SPI_FIFO_DEPTH      (16)

#define SPI0_BASE_ADDR      (0x01C05000)
#define SPI1_BASE_ADDR      (0x01C06000)

/* SPI Registers offsets from peripheral base address */
#define SPI_RXDATA_REG		(0x300) /* rx data register */
#define SPI_TXDATA_REG		(0x200) /* tx data register */
#define SPI_GLB_CTL_REG		(0x04) /* control register */
#define SPI_CTL_REG			(0x08) /* control register */
#define SPI_INT_CTL_REG		(0x10) /* interrupt control register */
#define SPI_STATUS_REG		(0x14) /* status register */
#define SPI_DMA_CTL_REG		(0x18) /* dma control register */
#define SPI_WAIT_REG			(0x20) /* wait clock counter register */
#define SPI_CLK_RATE_REG		(0x24) /* clock rate control register */
#define SPI_BC_REG			(0x30) /* burst counter register   */
#define SPI_TC_REG			(0x34) /* transmit counter register */
#define SPI_MBC_REG			(0x38)
#define SPI_FIFO_STA_REG		(0x1c) /* fifo status register */
#define SPI_FIFO_CTL_REG		(0x18) /*FIFO  control register */

/* SPI Rx data register,default value: 0x0000_0000 */
/* readonly
8-bits: accessed in   byte    rxFIFO decreased by 1.
		accessed in half-word rxFIFO decreased by 2.
		accessed in   word    rxFIFO decreased by 4.
*/
/* SPI Tx data register,default value: 0x0000_0000 */
/* write only
   same as Rx data register
*/

/* SPI GLOBAL Control Register Bit Fields & Masks,defualt value:0x0002_001C */
#define SPI_GLB_CTL_EN			(0x1 << 0) /* SPI module enable control 1:enable;0:disable;default:0 */
#define SPI_GLB_CTL_FUNC_MODE	(0x1 << 1) /* SPI function mode select 1:master;0:slave;default:0 */
#define SPI_GLB_CTL_T_PAUSE_EN	(0x1 << 7) /* Transmit Pause Enable;Master mode: 1-stop when RXFIFO full;0-ignore rxFIFO */
#define SPI_GLB_CTL_SOFT_RESET	(0x1 << 31)

/* default work mode3: pol = 1,pha = 1; */
#define SPI_CTL_PHA				(0x1 << 0) /* SPI Clock polarity control,  0: phase0,1: phase1;default:1  */
#define SPI_CTL_POL				(0x1 << 1) /* SPI Clock/Data phase control,0:low level idle,1:high level idle;default:1 */
#define SPI_POL_PHA_BIT_POS		(2)

#define SPI_CTL_SSPOL		(0x1 << 2) /* SPI Chip select signal polarity control,default: 1,low effective like this:~~|_____~~ */
#define SPI_CTL_SSCTL		(0x1 << 3) /* SPI chip select control,default 0:SPI_SSx remains asserted between SPI bursts,1:negate SPI_SSx between SPI bursts */

#define SPI_CTL_SS_MASK		(0x3 << 4) /* SPI chip select:00-SPI_SS0;01-SPI_SS1;10-SPI_SS2;11-SPI_SS3*/
#define SPI_SS_BIT_POS		(4)

/* bit5 reserved */
#define SPI_CTL_LMTF			(0x1 << 12) /* LSB/MSB transfer first select 0:MSB,1:LSB,default 0:MSB first */
#define SPI_SAMPLE_MODE		(0x1 << 13)

#define SPI_CTL_XCH			(0x1 << 31) /* Exchange burst default 0:idle,1:start exchange;when BC is zero,this bit cleared by SPI controller*/
/* 19 只有smart模式,去掉了normal模式 去掉宏 SPI_CTL_SMC  */
#define SPI_CTL_RAPID		(0x1 << 10) /* 1:enable,> 80MHz(spi nor flash);0:disable,<80MHz(default).*/

#define SPI_CTL_DDB			(0x1 << 9) /* Dummy burst Type,default 0: dummy spi burst is zero;1:dummy spi burst is one */
#define SPI_CTL_DHB			(0x1 << 8) /* Discard Hash Burst,default 0:receiving all spi burst in BC period 1:discard unused,fectch WTC bursts */

#define SPI_CTL_SS_CTRL		(0x1 << 6) /* SS output mode select default is 0:automatic output SS;1:manual output SS */
#define SPI_CTL_SS_LEVEL		(0x1 << 7) /* defautl is 1:set SS to high;0:set SS to low */

#define SPI_CTL_MASTER_SDC	(0x1 << 11) /* master sample data control, 1: delay--high speed operation;0:no delay. */
/* aw1620 control register 31-20bit reserved bit */

/* SPI Interrupt Register Bit Fields & Masks,default value:0x0000_0000 */
#define SPI_INTEN_RR		(0x1 << 0)  /* rxFIFO Ready Interrupt Enable,---used for immediately received,0:disable;1:enable */
#define SPI_INTEN_RE		(0x1 << 1)  /* rxFIFO ENPTY Interrupt Enable ---used for IRQ received */
#define SPI_INTEN_RF		(0x1 << 2)  /* rxFIFO Full Interrupt Enable ---seldom used */
#define SPI_INTEN_RO		(0x1 << 8)  /* rxFIFO Overflow Interrupt Enable ---used for error detect */
#define SPI_INTEN_RU		(0x1 << 9)  /* rxFIFO Underrun Interrupt Enable ---used for error detect */

#define SPI_INTEN_TR		(0x1 << 4)  /* txFIFO Ready Interrupt Enable,*/
#define SPI_INTEN_TE		(0x1 << 5)  /* txFIFO Empty Interrupt Enable ---seldom used */
#define SPI_INTEN_TF		(0x1 << 6) /* txFIFO Full Interrupt Enable ---seldom used */
#define SPI_INTEN_TO		(0x1 << 10) /* txFIFO Overflow Interrupt Enable ---used for error detect */
#define SPI_INTEN_TU		(0x1 << 11) /* txFIFO Underrun Interrupt Enable ---not happened */

#define SPI_INTEN_TC		(0x1 << 12) /* Transfer Completed Interrupt Enable  ---used */
#define SPI_INTEN_SSI	(0x1 << 13) /* SSI interrupt Enable,chip select from valid state to invalid state,for slave used only */

#define SPI_INTEN_ERR	(SPI_INTEN_TO|SPI_INTEN_RU|SPI_INTEN_RO) //NO txFIFO underrun
#define SPI_INTEN_MASK	((0x7<<0)|(0x7<<4)|(0x3F<<8))


/* SPI Status Register Bit Fields & Masks,default value:0x0000_1B00 all bits are written 1 to clear 0 */
#define SPI_STAT_RR		(0x1 << 0) /* rxFIFO ready, 0:no valid data;1:more than 1 word in rxfifo */
#define SPI_STAT_RE		(0x1 << 1) /* rxFIFO ENPTY  in rxfifo */
#define SPI_STAT_RF		(0x1 << 2) /* rxFIFO full,0:not full;1:full */
#define SPI_STAT_RO		(0x1 << 8) /* rxFIFO overflow, 0: rxfifo is available;1:rxfifo has overflowed! */
#define SPI_STAT_RU		(0x1 << 9) /* rxFIFO underrun,fectch data with no data available in FIFO */
/* 7bit reserved */

#define SPI_STAT_TR		(0x1 << 4)
#define SPI_STAT_TE		(0x1 << 5)  /* txFIFO empty,0:txfifo contains one or more words;1:txfifo is empty.default value:1 */
#define SPI_STAT_TF		(0x1 << 6) /* txFIFO Full */
#define SPI_STAT_TO		(0x1 << 10) /* txFIFO overflow 0:not overflow;1:overflow */
#define SPI_STAT_TU		(0x1 << 11) /* txFIFO underrun 0:not underrun;1:undrrun */

#define SPI_STAT_TC		(0x1 << 12) /* Transfer Complete, 0:BUSY;1:transfer completed */
#define SPI_STAT_SSI		(0x1 << 13) /* SS Invalid Interrupt ,for slave used only */

#define SPI_STAT_MASK	((0x7<<0)|(0x7<<4)|(0x3F<<8))

#define SPI_STAT_ERR		(SPI_STAT_TO|SPI_STAT_RU|SPI_STAT_RO) //Slave mode,no SPI_STAT_TU

#define SPI_DRQEN_TX	(0x1 << 24)
#define SPI_DRQEN_RX	(0x1 << 8)
#define SPI_RXDMA_DMODE	(0x1 << 9)

#define SPI_TX_WL		(32)
#define SPI_RX_WL		(32)

//TX FIFO Enpty Request Trigger Level
#define SPI_TX_TRIG_LEVEL_HALF	(0x80 << 16)
#define SPI_RX_TRIG_LEVEL_HALF	(0x80 << 0)

#define SPI_DRQEN_MASK		((0x1<<8)|(0x1<<24)|(0xff<<16)|0xff)

/* SPI Wait Clock Register Bit Fields & Masks,default value:0x0000_0000 */
#define SPI_WAIT_CLK_MASK	(0xFFFF << 0)	/* used only in master mode: Wait Between Transactions */
/* 31:16bit reserved */

/* SPI Wait Clock Register Bit Fields & Masks,default:0x0000_0002 */
#define SPI_CLKCTL_CDR2		(0xFF << 0)  /* Clock Divide Rate 2,master mode only : SPI_CLK = AHB_CLK/(2*(n+1)) */
#define SPI_CLKCTL_CDR1		(0xF  << 8)  /* Clock Divide Rate 1,master mode only : SPI_CLK = AHB_CLK/2^(n+1) */
#define SPI_CLKCTL_DRS		(0x1  << 12) /* Divide rate select,default,0:rate 1;1:rate 2 */
#define SPI_CLK_SCOPE		(SPI_CLKCTL_CDR2+1)
/* 31:13bits reserved */

/* SPI Burst Counter Register Bit Fields & Masks,default value: 0x0000_0000 */
/* master mode: when SMC = 1,BC specifies total burst number, Max length is 16Mbytes */
#define SPI_BC_BC_MASK		(0x7FFFFF << 0 ) /* Total Burst Counter,tx length + rx length  */
#define SPI_TRANSFER_SIZE	(SPI_BC_BC_MASK)

/* SPI Transmit Counter reigster default:0x0000_0000,Max length is 16Mbytes */
#define SPI_TC_WTC_MASK		(0x7FFFFF << 0) /* Write Transmit Counter,tx length, NOT rx length!!! */

/* SPI FIFO status register default is 0x0000_0000 */
#define SPI_FIFO_RXCNT		(0x3F << 0) /* rxFIFO counter,how many bytes in the rxFIFO */
#define SPI_RXCNT_BIT_POS	(0)
/* 15:7bits reserved */

#define SPI_FIFO_TXCNT     (0x3F << 16) /* txFIFO counter,how many bytes in the txFIFO */
#define SPI_TXCNT_BIT_POS     (16)

#define SPI_FIFO_CTL_RST_TXFIFO   (0x1 << 31) /* SPI reset rxFIFO write 1 automatic clear 0*/
#define SPI_FIFO_CTL_RST_RXFIFO   (0x1 << 15) /* SPI reset txFIFO write 1 automatic clear 0*/

/*   internal use only  */
extern __s32 aw_spi_set_cs(__u32 chipselect, __u32 base_addr);
extern void  aw_spi_config(__u32 master, __u32 config,__u32 base_addr);
extern void  aw_spi_restore_state(__u32 master, __u32 base_addr);
extern void  aw_spi_set_clk(__u32 spi_clk, __u32 ahb_clk, __u32 base_addr);
extern void  aw_spi_start_xfer(__u32 base_addr);
extern  __u32 aw_spi_query_xfer(__u32 base_addr);
extern  void aw_spi_enable_bus(__u32 base_addr);
extern  void aw_spi_disable_bus(__u32 base_addr);
extern  void aw_spi_set_master(__u32 base_addr);
extern  void aw_spi_set_slave(__u32 base_addr);
extern  void aw_spi_set_tbw(__u32 bits_per_word, __u32 base_addr);
extern  void aw_spi_disable_irq(__u32 bitmap, __u32 base_addr);
extern  void aw_spi_enable_irq(__u32 bitmap, __u32 base_addr);
extern  void aw_spi_disable_dma_irq(__u32 bitmap, __u32 base_addr);
extern  void aw_spi_enable_dma_irq(__u32 bitmap, __u32 base_addr);
extern  __u32 aw_spi_qry_irq_pending(__u32 base_addr);
extern  void aw_spi_clr_irq_pending(__u32 pending_bit, __u32 base_addr);
extern  __u32 aw_spi_query_txfifo(__u32 base_addr);
extern __u32 aw_spi_query_rxfifo(__u32 base_addr);
extern void aw_spi_reset_fifo(__u32 base_addr);
extern void aw_spi_set_bc_wtc(__u32 tx_len, __u32 rx_len, __u32 base_addr);
extern void aw_spi_ss_ctrl(__u32 base_addr, __u32 on_off);
extern void aw_spi_ss_level(__u32 base_addr, __u32 hi_lo);
extern void aw_spi_set_waitclk_cnt(__u32 waitclk_cnt, __u32 base_addr);
extern void aw_spi_set_sample_delay(__u32 on_off, __u32 base_addr);

#endif
