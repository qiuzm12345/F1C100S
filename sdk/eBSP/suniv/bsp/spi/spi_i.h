/*
*********************************************************************************************************
*                                                           eBase
*                                           the Abstract of Hardware
*
*                                   (c) Copyright 2006-2010, holigun China
*                                                   All Rights Reserved
*
* File        :  spi_i.h
* Date        :  2011-02-15
* Author      :  Victor
* Version     :  v1.00
* Description:
*                                   Operation for SPI module,aw1619
* History     :
*      <author>          <time>             <version >          <desc>
*       Victor         2011-02-15            1.0           create this file
*********************************************************************************************************
*/
#ifndef _SPI_I_H_
#define _SPI_I_H_

#include "../bsp_i.h"

/*
* 1.初始化时，可以将片选信号可以'|'或起来，表示开启哪一路片选；
*   比如: (1) 开启片选cs1,即 cs_bitmap = SPI_CHIP_SELECT_CS1;
*         (2) 开启cs0和cs1,即cs_bitmap = SPI_CHIP_SELECT_CS0|SPI_CHIP_SELECT_CS1;
*
* 读写时，SPI某一个时刻只能对一个片选有效，对chip_select赋值。
*   比如: 调用读写接口时，要指定CS2,chip_select = SPI_CHIP_SELECT_CS2;
*/
#define SPI_CHIP_SELECT_CS0_ (0x01)
#define SPI_CHIP_SELECT_CS1_ (0x02)
#define SPI_CHIP_SELECT_CS2_ (0x04)
#define SPI_CHIP_SELECT_CS3_ (0x08)


/* 设置config的bit位 */
/*
*       工作模式，包括4种：
*         0: 工作模式0，POL=0,PAL=0;
*         1: 工作模式1，POL=0,PAL=1;
*         2: 工作模式2，POL=1,PAL=0;
*         3: 工作模式3，POL=1,PAL=1;
*/
#define SPI_PHA_ACTIVE_		    (0x01)
#define SPI_POL_ACTIVE_		    (0x02)

#define SPI_MODE_0_ACTIVE_		(0|0)
#define SPI_MODE_1_ACTIVE_		(0|SPI_PHA_ACTIVE)
#define SPI_MODE_2_ACTIVE_		(SPI_POL_ACTIVE|0)
#define SPI_MODE_3_ACTIVE_		(SPI_POL_ACTIVE|SPI_PHA_ACTIVE) /*默认为模式3*/
/* 下面属性少用 */
#define SPI_CS_HIGH_ACTIVE_		    (0x04)  /*默认为片选低电平有效，即低电平选中片选*/
#define SPI_LSB_FIRST_ACTIVE_		(0x08)  /*默认为先发送MSB，即先发送最低位*/

#define SPI_DUMMY_ONE_ACTIVE_        (0x10)  /*默认为接收时spi控制器自动填充0放在txFIFO */
#define SPI_RECEIVE_ALL_ACTIVE_      (0x20)  /*默认为放弃无用的burst，即发送的时候放弃rxFIFO接收到数据 */

#define SPI_RAPID_MODE_ACTIVE_       (0x40)  /*默认为一般通信速度，只有在>= 80MHz的时钟下才需要打开这个特性 */

/* can modify to adapt the application */
#define BULK_DATA_BOUNDARY    16

/* distinguish sdram and sram address */
#define SPI_RAM_BOUNDAY   (0x80000000)


/* function mode select */
#define SPI_MASTER_MODE     (0x1)
#define SPI_SLAVE_MODE      (0x0)

/* DMA method */
#define DMA_PLUS_POLL     1
#define DMA_PLUS_INT      0


/* POLL method */
#define SPI_IRQ_METHOD    0
#define SPI_POLL_METHOD   1

#define SPI_BUS_ACTIVE   (0x1)
#define SPI_BUS_INACTIVE (0x0)

#define SPI0_DMA  ("SPI-0")
#define SPI1_DMA  ("SPI-1")
#define SPI2_DMA  ("SPI-2")

/* distinguish rx or tx dma in the dma callback */
#define SPI_HDMA_NOT_USED   0x0
#define SPI_RX_HDMA_USED    0x1
#define SPI_TX_HDMA_USED    0x2


/* SPI internal managment */
typedef struct aw_spi_res
{
	volatile __s32  bus_num;   // -1: default value; 0: bus-0 ; 1:bus-1
	volatile __u32  base_addr;
	volatile __u32  actived;   // 0:inactived; 1:actived

	volatile __u32  cs_bitmap; // chip select bitmap,judge whether actived cs num
	volatile __u32  master;    // 0: slave ,1:master.
	volatile __u32  dma_poll;  // 0: dma+int,1: dma+poll

	volatile __hdle hdma; //dma  handler
	volatile __u32  rw_dma_flag;  // 0: none;1: rx dma; 2: tx dma

	volatile __u32  poll_method; // 0: interrupt; 1: not use interrupt,poll method

	void (*wakup_cb)(__s32 ret);
	
	volatile __u32  dual_output_mode;  // 0: stand spi,  1: dual spi
    
	volatile __hdle hpin; // gpio handle
	volatile __hdle hclk; // ccmu handle

}SPI_RES_T;

typedef SPI_RES_T __hSPI;


#endif
