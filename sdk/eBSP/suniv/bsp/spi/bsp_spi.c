/*
*********************************************************************************************************
*                                                      eBase
*                                            the Abstract of Hardware
*
*                                   (c) Copyright 2006-2012, holigun China
*                                              All Rights Reserved
*
* File       :  bsp_spi.c
* Date       :  2011-02-15
* Author     :  Victor
* Version    :  v1.00
* Description:
*               Operation for SPI module,aw1619
* History    :
*      <author>          <time>             <version >          <desc>
*       Victor         2011-02-15              1.0           create this file
*********************************************************************************************************
*/
//#include <string.h>
#include "spi_private.h"
#include "spi_i.h"
#include "spi_debug.h"

static __hSPI spi_bus[SPI_MODULE_NUM]={NULL};


#define _SPI_DEBUG_ 0

#if _SPI_DEBUG_
static volatile __spi_reg* spi_reg;
#endif

/*
****************************************************************************************************
*
*  FunctionName:           aw_spi_dma_config
*
*  Description:
*                  配置dma传输参数，包括，源地址和目的地址相关信息。
*  Parameters:
*       rw_flag   :  读写标志；1-读；0-写
*       hspi      :   spi内部资源句柄
*           buf   :  数据的虚拟地址
*           len   :  传输数据的长度
*
*  Return value:
*       初始化成功返回EBSP_TRUE，失败返回-2，表示dma被占用了，同时使用两路dma。
*  Notes:
*
****************************************************************************************************
*/
static __s32 aw_spi_dma_config(__u32 rw_flag, __hSPI *hspi,  __u8 *rx_addr, __u8 *tx_addr)
{
	CSP_dma_config_t dma_config = {0};

	/* read-receive data */
	if(rw_flag)
	{
		//-- dma configuration parameter --//
		dma_config.src_drq_type		= hspi->bus_num == 0 ?  CSP_DMAC_CFG_DEST_TYPE_SPI0 : CSP_DMAC_CFG_DEST_TYPE_SPI1;
		dma_config.src_addr_type	= CSP_DMAC_CFG_SRC_ADDR_TYPE_IO_MODE;// 1: constant

		dma_config.dst_drq_type		= (SPI_RAM_BOUNDAY < OSAL_VAtoPA(rx_addr) )? CSP_DMAC_CFG_DEST_TYPE_N_SDRAM : CSP_DMAC_CFG_DEST_TYPE_N_SRAM;
		dma_config.dst_addr_type	= CSP_DMAC_CFG_DEST_ADDR_TYPE_LINEAR_MODE;// 0: increase

		dma_config.src_burst_length	= CSP_DMAC_CFG_SRC_1_BURST;// 1: four
		dma_config.src_data_width	= CSP_DMAC_CFG_SRC_DATA_WIDTH_8BIT;// 2: 8bits
		dma_config.dst_burst_length	= CSP_DMAC_CFG_DEST_1_BURST;// 1: four
		dma_config.dst_data_width	= CSP_DMAC_CFG_DEST_DATA_WIDTH_8BIT;// 2: 8bits

		dma_config.wait_state		= CSP_DMAC_CFG_WAIT_5_DMA_CLOCK; //0-7
		dma_config.continuous_mode	= CSP_DMAC_CFG_CONTINUOUS_DISABLE;//0:one time
		dma_config.cmt_blk_cnt		= 0;

		hspi->rw_dma_flag			= SPI_RX_HDMA_USED;
	}
	else /* write-transmit data */
	{
		dma_config.src_drq_type		= (SPI_RAM_BOUNDAY < OSAL_VAtoPA(tx_addr) )? CSP_DMAC_CFG_SRC_TYPE_N_SDRAM : CSP_DMAC_CFG_SRC_TYPE_N_SRAM;
		dma_config.src_addr_type	= CSP_DMAC_CFG_SRC_ADDR_TYPE_LINEAR_MODE;// 0: increase

		dma_config.dst_drq_type	= hspi->bus_num == 0 ?  CSP_DMAC_CFG_DEST_TYPE_SPI0: CSP_DMAC_CFG_DEST_TYPE_SPI1;
		dma_config.dst_addr_type	= CSP_DMAC_CFG_DEST_ADDR_TYPE_IO_MODE;// 1: constant

		dma_config.src_burst_length	= CSP_DMAC_CFG_SRC_1_BURST;// 1: four
		dma_config.src_data_width	= CSP_DMAC_CFG_SRC_DATA_WIDTH_8BIT;// 2: 8bits
		dma_config.dst_burst_length	= CSP_DMAC_CFG_DEST_1_BURST;// 1: four
		dma_config.dst_data_width	= CSP_DMAC_CFG_DEST_DATA_WIDTH_8BIT;// 2: 8bits

		dma_config.wait_state		= CSP_DMAC_CFG_WAIT_5_DMA_CLOCK; //0-7
		dma_config.continuous_mode	= CSP_DMAC_CFG_CONTINUOUS_DISABLE;//0:one time
		dma_config.cmt_blk_cnt		= 0;

		if(hspi->rw_dma_flag == SPI_RX_HDMA_USED)
		{
			MSG_WRN("rx and tx bulk data,just one dma!\n");
			return -2;
		}
		hspi->rw_dma_flag			= SPI_TX_HDMA_USED;
	}

	OSAL_DmaConfig(hspi->hdma, &dma_config);

	return EBSP_TRUE;

}

/*
****************************************************************************************************
*
*  FunctionName:           aw_spi_dma_start
*
*  Description:
*                   启动dma传输，刷cache，虚拟地址转物理地址。
*  Parameters:
*       rw_flag   :  读写标志；1-读；0-写
*       hspi      :   spi内部资源句柄
*           buf   :  数据的虚拟地址
*           len   :  传输数据的长度
*
*  Return value:
*       初始化成功返回EBSP_TRUE，失败返回-2，表示dma被占用了，同时使用两路dma。
*  Notes:
*
****************************************************************************************************
*/
static void aw_spi_dma_start(__u32 rw_flag, __hSPI *hspi, __u8 *buf, __u32 len)
{
	__u32 fifo = 0;
	/* read-receive data */
	if(rw_flag)
	{
		__u8 *rx_addr = buf;
		rx_addr = (__u8 *)OSAL_VAtoPA(rx_addr);
		fifo = OSAL_VAtoPA( (void *)(hspi->base_addr + SPI_RXDATA_REG) );

		//cleanflushDcache rx_addr, virtual address
		OSAL_CacheRangeFlush(buf, len, CACHE_CLEAN_FLUSH_D_CACHE_REGION);
		OSAL_DmaStart(hspi->hdma, fifo, (__u32)rx_addr, len);

	}
	else
	{
		__u8 *tx_addr = buf;
		fifo = OSAL_VAtoPA( (void *)(hspi->base_addr + SPI_TXDATA_REG) );

		//cleanflushDcache tx_addr, virtual address
		OSAL_CacheRangeFlush(tx_addr, len, CACHE_CLEAN_FLUSH_D_CACHE_REGION);
		tx_addr = (__u8 *)OSAL_VAtoPA(tx_addr);
		OSAL_DmaStart(hspi->hdma, (__u32)tx_addr, fifo, len);


	}
	return;
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_spi_set_gpio
*
*  Description:
*               配置SPI的输出pin脚MOSI/MISO/CS/CLK管脚，管脚的选择在初始化时配置好，
*       加载时只需按规定设置好。根据要设定的GPIO寄存器的句柄，
*        根据bitmap图设置GPIO做设备用，输入/输出，上拉/驱动等。
*       此函数在初始化时被调用。
*
*  Parameters:
*       bus_num   :   SPI的总线号
*       cs_bitmap :   片选配置位图
*           ctl   :  1-设置gpio为spi使用，0-恢复gpio的默认设置。
*
*  Return value:
*       初始化成功返回EBSP_TRUE，失败返回EBSP_FALSE。
*  Notes:
*
****************************************************************************************************
*/
static __s32 aw_spi_set_gpio(__s32 bus_num, __u32 cs_bitmap, __u32 ctl)
{
	char *spi_name[] = {"spi0_para", "spi1_para"};
	user_gpio_set_t  gpio_set[8];
	__s32  ret;

	if(ctl == 0)
	{
		if(spi_bus[bus_num].hpin == NULL)
		{
			MSG_DBG("spi gpio is NULL!\n");
			return EBSP_FALSE;//immediately go out
		}
		OSAL_GPIO_Release(spi_bus[bus_num].hpin, 1);
	}
	else
	{
		ret = OSAL_Script_FetchMainKey_GPIO_Data(spi_name[bus_num], (void *)gpio_set, 8);
		if(!ret)
		{
			spi_bus[bus_num].hpin = OSAL_GPIO_Request(gpio_set, 8);
		}
		else
		{
			MSG_WRN("spi%d request gpio failed!\n", bus_num);
			return EBSP_FALSE;
		}
	}

	return EBSP_TRUE;
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_spi_set_sysclk
*
*  Description:
*               开启或关闭AHB的spi时钟。
*
*  Parameters:
*       bus_num   :   SPI的总线号
*           ctl   :  1-开启AHB的spi时钟，0-关闭AHB的spi时钟。
*
*  Return value:
*       初始化成功返回EBSP_TRUE，失败返回EBSP_FALSE。
*  Notes:
*
****************************************************************************************************
*/
static __s32 aw_spi_set_sysclk(__s32 bus_num, __u32 ctl)
{
	__hdle hclk = NULL;
	CSP_CCM_modClkNo_t mod_id[SPI_MODULE_NUM] = {CSP_CCM_MOD_CLK_AHB_SPI0,CSP_CCM_MOD_CLK_AHB_SPI1};

	if(ctl == 0)
	{
		if(spi_bus[bus_num].hclk == NULL)
		{
			return EBSP_FALSE;
		}
	}
	else if(ctl == 1)
	{
		hclk = OSAL_CCMU_OpenMclk(mod_id[bus_num]);
		if(hclk == NULL)
		{
			MSG_WRN("requset spi clock handle fail!\n");
			return EBSP_FALSE;
		}
		spi_bus[bus_num].hclk = hclk;// for release
		OSAL_CCMU_SetMclkSrc(hclk, CSP_CCM_SYS_CLK_AHB); /* must set clock src */
		OSAL_CCMU_MclkReset(spi_bus[bus_num].hclk,0);
	}
	else
	{
		MSG_WRN("cmd = %d is undefined!\n", ctl);
		return EBSP_FALSE;
	}

	OSAL_CCMU_MclkOnOff(spi_bus[bus_num].hclk, ctl);

	if(ctl == 0)
	{
		OSAL_CCMU_MclkReset(spi_bus[bus_num].hclk,1);
		OSAL_CCMU_CloseMclk(spi_bus[bus_num].hclk);
	}

	return EBSP_TRUE;
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_spi_set_chipselect
*
*  Description:
*              仅仅开启一路,默认只开启第0路，具体运作时再填充
*
*  Parameters:
*       cs_bitmap :   片选位图
*       base_addr :   虚拟地址。
*
*  Return value:
*       初始化成功返回EBSP_TRUE，失败返回EBSP_FALSE。
*  Notes:
*
****************************************************************************************************
*/
static __s32 aw_spi_set_chipselect(__u32 cs_bitmap, __u32 base_addr)
{
	__u32 chipselect = 0;
	//set chip select - 1 pin
	if(cs_bitmap & SPI_CHIP_SELECT_CS0_)
	{
		chipselect = 0;
	}
	else if(cs_bitmap & SPI_CHIP_SELECT_CS1_)
	{
		chipselect = 1;
	}
	else if(cs_bitmap & SPI_CHIP_SELECT_CS2_)
	{
		chipselect = 2;
	}
	else if(cs_bitmap & SPI_CHIP_SELECT_CS3_)
	{
		chipselect = 3;
	}

	return aw_spi_set_cs(chipselect, base_addr);
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_spi_check_cs
*
*  Description:
*             校验片选是否已经开启激活
*
*  Parameters:
*       chipselect :  片选
*           hspi   :  spi内部资源句柄
*
*  Return value:
*       初始化成功返回EBSP_TRUE，失败返回EBSP_FALSE。
*  Notes:
*
****************************************************************************************************
*/
static __s32 aw_spi_check_cs(__u32 chipselect, __hSPI *hspi)
{
	__s32 ret = EBSP_FALSE;


	switch(chipselect)
	{
		case SPI_CHIP_SELECT_CS0_:
			ret = (hspi->cs_bitmap & SPI_CHIP_SELECT_CS0_) ? EBSP_TRUE : EBSP_FALSE;
			break;

		case SPI_CHIP_SELECT_CS1_:
			ret = (hspi->cs_bitmap & SPI_CHIP_SELECT_CS1_) ? EBSP_TRUE : EBSP_FALSE;
			break;

		case SPI_CHIP_SELECT_CS2_:
			ret = (hspi->cs_bitmap & SPI_CHIP_SELECT_CS2_) ? EBSP_TRUE : EBSP_FALSE;
			break;

		case SPI_CHIP_SELECT_CS3_:
			ret = (hspi->cs_bitmap & SPI_CHIP_SELECT_CS3_) ? EBSP_TRUE : EBSP_FALSE;
			break;

		default:
			MSG_WRN("chip select not support! cs = %d \n", chipselect);
			break;
	}
	return ret;
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_spi_dma_release
*
*  Description:
*            在退出spi模块时调用，停止dma，释放dma句柄，并赋值为NULL。
*
*  Parameters:
*           hspi   :  spi内部资源句柄
*
*  Return value:
*               无。
*  Notes:
*           在初始化时申请了dma资源及中断回调函数。
****************************************************************************************************
*/
static void aw_spi_dma_release(__hSPI *hspi)
{
	OSAL_DmaStop(hspi->hdma);
	OSAL_DmaRelease(hspi->hdma);
	hspi->hdma = NULL;
	return;
}

/*
****************************************************************************************************
*
*  FunctionName:           spi_tx_dma_callback
*
*  Description:
*                 DMA发送完毕回调函数，当DMA完成发送传输时，此函数被调用，关闭dma中断，
*              如果是slave模式，则把发送fifo为空中断打开，在中断完成通知上层。
*
*  Parameters:
*       pArg   :   传入的参数，spi内部资源句柄，注册的时候传入。
*
*  Return value:
*       无
*  Notes:
*
****************************************************************************************************
*/
static __s32 aw_spi_tx_dma_cb(void *pArg)
{
	__hSPI *hspi = (__hSPI *)pArg;

	MSG_DBG("dma tx ok\n");

	aw_spi_disable_dma_irq((SPI_DRQEN_TX), hspi->base_addr);
	hspi->rw_dma_flag = SPI_HDMA_NOT_USED;
	OSAL_DmaStop(hspi->hdma);
	//SLAVE MODE
	if(hspi->master == SPI_SLAVE_MODE)
	{
		// 2. txFIFO Empty Interrupt Enable.
		aw_spi_enable_irq(SPI_INTEN_TE, hspi->base_addr);
	}

	return 0;
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_spi_rx_dma_cb
*
*  Description:
*                 DMA接收完毕回调函数，当DMA完成接收传输时，此函数被调用，关闭dma中断，
*              如果是slave模式，则把接收fifo为RR打开，为下次接收作准备。
*
*  Parameters:
*       pArg   :   传入的参数，spi内部资源句柄，注册的时候传入。
*
*  Return value:
*       无
*  Notes:
*
****************************************************************************************************
*/
static __s32 aw_spi_rx_dma_cb(void *pArg)
{
	__hSPI *hspi = (__hSPI *)pArg;

	MSG_DBG("dma rx ok\n");

	aw_spi_disable_dma_irq((SPI_DRQEN_RX), hspi->base_addr);
	hspi->rw_dma_flag = SPI_HDMA_NOT_USED;
	OSAL_DmaStop(hspi->hdma);
	//SLAVE MODE
	if(hspi->master == SPI_SLAVE_MODE)
	{
		aw_spi_enable_irq(SPI_INTEN_RR, hspi->base_addr);// rxFIFO ready Interrupt Enable
		hspi->wakup_cb(0);//wakup the upper layer,sleep,not the read thread.
	}

	return 0;
}

/*  通过标志区分是rx dma callback还是tx dma callback */
static __s32 aw_spi_dma_cb(void *pArg)
{
	__hSPI *hspi = (__hSPI *)pArg;

	if(hspi->rw_dma_flag == SPI_TX_HDMA_USED)
	{
	   return aw_spi_tx_dma_cb(pArg);
	}
	else if(hspi->rw_dma_flag == SPI_RX_HDMA_USED)
	{
	   return aw_spi_rx_dma_cb(pArg);
	}
	else
	{
		return EBSP_FALSE;
	}
}

/*
****************************************************************************************************
*
*  FunctionName:           spi_irq_handler
*
*  Description:
*               SPI模块的中断处理函数:
*            1. master模式下，有TC中断，唤醒上层的休眠线程。
*                  传输出错处理有RO,RU和TO.
*            2. slave模式下，有RR，TE中断，分别唤醒上层的读写休眠线程。SSI一直开启。
*               TE过程RR关闭，接收过程，通过RR唤醒接收线程，之后关闭，处理完后开启RR。
*            (1)发送时，以TE为准，关闭RR，开启出错处理TO，忽略RO,RU，因为作为slave时，发送过程中，要
*               把接收fifo的数据取出来，否则报错，所以直接把RO和RU关闭。
*            (2)接收时，以RR为接收开始，接收时不需要往txfifo填充dummy，否则开启TU的话，会报错TU。
*               问题:slave模式下，不往txfifo填充数据，数据线的波形是否保持为高?
*
*  Parameters:
*       pArg   :   SPI的资源句柄
*
*  Return value:
*       无
*  Notes:
*
****************************************************************************************************
*/
static __s32 aw_spi_irq_handler(void *pArg)
{
	__hSPI *hspi = (__hSPI *)pArg;
	__u32 status = aw_spi_qry_irq_pending(hspi->base_addr);

	aw_spi_clr_irq_pending(status, hspi->base_addr);//write 1 to clear 0.

	//MSG_DBG("status = %x \n", status);

	//master mode, Transfer Complete Interrupt
	if( hspi->master == SPI_MASTER_MODE )
	{
		//MSG_DBG("\n***master mode***\n");
		if( status & SPI_STAT_TC )
		{
			aw_spi_disable_irq(SPI_STAT_TC|SPI_STAT_ERR, hspi->base_addr);
			/*
			  * just check dma+callback receive,skip other condition.
			  * dma+callback receive: when TC comes,dma may be still not complete fetch data from rxFIFO.
			  * other receive: cpu or dma+poll,just skip this.
			  */
			if(hspi->rw_dma_flag == SPI_RX_HDMA_USED)
			{
				__u32 poll_time = 0xffff;
				//during poll,dma maybe complete rx,rx_dma_used is 0. then return.
				while(OSAL_DmaQueryStatus(hspi->hdma)&&(--poll_time > 0));
				if(poll_time <= 0)
				{
					MSG_WRN("dma callback method,rx data time out in irq !\n");
					hspi->wakup_cb(EBSP_FALSE);//wakup uplayer, by the sem,okay
					return EBSP_FALSE;
				}
				else
				{
					MSG_DBG("TC comes,time=%x\n",poll_time);
				}
			}
			if(hspi->poll_method == SPI_POLL_METHOD)
			{
				aw_spi_restore_state(1, hspi->base_addr);
			}
			hspi->wakup_cb(0);//wakup uplayer, by the sem,okay
			return EBSP_TRUE;
		}
		else if( status & SPI_STAT_ERR )/*master mode:err*/
		{
			/*
			u32 reg = (u32)spi_reg;
			OSAL_printf("dma ctl = %x, dma stats = %x \n", readl(0xf1c02000),readl(0xf1c02004));
			OSAL_printf("dma0: cfg = %x, src = %x, des = %x, cnt = %x \n",
									readl(0xf1c02100),readl(0xf1c02104),readl(0xf1c02108),readl(0xf1c0210c));
			OSAL_printf("dma1: cfg = %x, src = %x, des = %x, cnt = %x \n",
									readl(0xf1c02120),readl(0xf1c02124),readl(0xf1c02128),readl(0xf1c0212c));
			OSAL_printf("dma2: cfg = %x, src = %x, des = %x, cnt = %x \n",
									readl(0xf1c02140),readl(0xf1c02144),readl(0xf1c02148),readl(0xf1c0214c));
			OSAL_printf("dma3: cfg = %x, src = %x, des = %x, cnt = %x \n",
									readl(0xf1c02160),readl(0xf1c02164),readl(0xf1c02168),readl(0xf1c0216c));
			OSAL_printf("ctl    = %x, intctl = %x, st      = %x \n",readl(reg),    readl(reg+0x4), readl(reg+0x8));
			OSAL_printf("dmactl = %x, wait   = %x, cctl    = %x \n",readl(reg+0xc),readl(reg+0x10), readl(reg+0x14));
			OSAL_printf("bc     = %x, tc     = %x, fifosta = %x \n",readl(reg+0x18),readl(reg+0x1c),readl(reg+0x20));
			*/

			//error process
			aw_spi_dma_cb(hspi);
			aw_spi_disable_irq(SPI_STAT_TC|SPI_STAT_ERR, hspi->base_addr);
			aw_spi_restore_state(1, hspi->base_addr);//  ??
			hspi->wakup_cb(EBSP_FALSE);
			MSG_WRN("error: txFIFO overflow/rxFIFO underrun or overflow\n");
			return EBSP_FALSE;
		}
	}
	else if(hspi->master == SPI_SLAVE_MODE)
	{
		MSG_DBG("\n***slave mode***\n");
		//2. slave mode
		if( status & SPI_STAT_RR )
		{
			//disable rxFIFO ready Interrupt
			aw_spi_disable_irq(SPI_INTEN_RR, hspi->base_addr);
			hspi->wakup_cb(1);//wakup the read thread, daemon
			return EBSP_TRUE;
		}
		else if( status & SPI_STAT_TE )
		{
			aw_spi_disable_irq(SPI_INTEN_TO|SPI_INTEN_TE, hspi->base_addr);
			//aw_spi_restore_state(0, hspi->base_addr);
			hspi->wakup_cb(0);//slave mode, txFIFO Empty Interrupt,TX
			//enable RR,it disable RR when start TX, enable RR when TX end.
			aw_spi_enable_irq(SPI_INTEN_RR, hspi->base_addr);
			return EBSP_TRUE;
		}
		else if( status & SPI_STAT_ERR )//slave mode, Error
		{
			//error process
			aw_spi_tx_dma_cb(hspi);
			aw_spi_rx_dma_cb(hspi);
			aw_spi_disable_irq(SPI_STAT_ERR, hspi->base_addr);
			//aw_spi_restore_state(0, hspi->base_addr);
			hspi->wakup_cb(EBSP_FALSE);
			//enable RR
			aw_spi_enable_irq(SPI_INTEN_RR, hspi->base_addr);
			return EBSP_FALSE;
		}
		else if( status & SPI_STAT_SSI )
		{
			//both master mode and slave mode can used this as transfer end.
			//but usually used in slave mode,notifier upper layer the end of transfer.
			//FIXME--not complete
			/*
			   * 1. when receiving: fecth the remain data in rxfifo then stop.
			   * 2. when sending  : stop send immediately.
			   */
			hspi->wakup_cb(2);//notifier the end of transfer
			return EBSP_TRUE;
		}
	}

	return -2;
}
#if 0
__s32 BSP_SPI0_print()
{
	__u32 *base;
	base = (__u32 *)((0xf1c05000 + 0x00));
	MSG_DBG("0x00 SPI_VER = %x\n",*base);
	base = (__u32 *)(0xf1c05000 + 0x04);
	MSG_DBG("0x04 SPI_GCR = %x\n",*base);
	base = (__u32 *)(0xf1c05000 + 0x08);
	MSG_DBG("0x08 SPI_TCR = %x\n",*base);
	base = (__u32 *)(0xf1c05000 + 0x10);
	MSG_DBG("0x10 SPI_IER = %x\n",*base);
	base = (__u32 *)(0xf1c05000 + 0x14);
	MSG_DBG("0x14 SPI_ISR = %x\n",*base);
	base = (__u32 *)(0xf1c05000 + 0x18);
	MSG_DBG("0x18 SPI_FCR = %x\n",*base);
	base = (__u32 *)(0xf1c05000 + 0x1c);
	MSG_DBG("0x1C SPI_FSR = %x\n",*base);
	base = (__u32 *)(0xf1c05000 + 0x24);
	MSG_DBG("0x1C SPI_CCR = %x\n",*base);

	return 0;

}
#endif

__u32 BSP_SPI_dual_mode_check(__u8 bus_num)
{
    return spi_bus[bus_num].dual_output_mode;
}
/*
****************************************************************************************************
*
*  FunctionName:           BSP_SPI_init
*
*  Description:
*       采用默认的方式配置，使能SPI模块，设为master/slave模式，设置DHB/DDB，复位FIFO，
*   片选低电平有效SSPOL=0，burst期间保持低电平SSCTL=1，调用内部处理配置片选引脚，
*   设置时钟AHB。开启中断错误类型underrun/overflow，传输模式0，DRQ关等，最后申请SPI中断处理函数。
*
*  Parameters:
*       spi       :   外部的资源句柄
*  Return value:
*       初始化成功返回0，失败返回-1
*  Notes:
*
****************************************************************************************************
*/
__s32 BSP_SPI_init(__spi_info_t *spi)
{
	__s32  bus_num = 0;
	__hSPI *hspi = NULL;
	EBSP_CPSR_REG cpu_sr;
	__u32 ioremap = 0;
	INIT_CRITICAL(cpu_sr);

	if(NULL == spi)
	{
		MSG_ERR("spi pointer is NULL!\n");
		goto err_out1;
	}
	if( (spi->bus_num > SPI_MODULE_NUM-1) || (spi->bus_num < 0) )
	{
		MSG_ERR("Bus num =[0,%d];check it!\n", (SPI_MODULE_NUM-1));
		goto err_out1;
	}

	ioremap = spi->bus_num == 0 ? SPI0_BASE_ADDR : SPI1_BASE_ADDR;
	MSG_DBG("ioremap = %x\n",ioremap);
	ioremap = (__u32)OSAL_io_remap(ioremap, 4096);
	MSG_DBG("ioremap = %x\n",ioremap);

#if _SPI_DEBUG_
	spi_reg = (__spi_reg *)(ioremap+8);
#endif

	ENTER_CRITICAL(cpu_sr);
	bus_num = spi->bus_num;
	eLIBs_memset(&spi_bus[bus_num], 0, sizeof(__hSPI));

	spi_bus[bus_num].actived		= SPI_BUS_ACTIVE;
	spi_bus[bus_num].bus_num		= bus_num;
	spi_bus[bus_num].base_addr	= ioremap;
	spi_bus[bus_num].master		= spi->master;// 0: slave 1:master
	spi_bus[bus_num].poll_method	= spi->poll_method;
	spi_bus[bus_num].cs_bitmap		= spi->cs_bitmap;// 选择哪一个路输出chip select信号。
	spi_bus[bus_num].dma_poll		= spi->dma_poll; //0 : dma+int; 1:dma+poll
	spi_bus[bus_num].wakup_cb		= spi->wakeup_callback;
	spi_bus[bus_num].rw_dma_flag	= SPI_HDMA_NOT_USED;
    spi_bus[bus_num].dual_output_mode = spi->dual_output_mode;
	hspi = &spi_bus[bus_num];
	EXIT_CRITICAL(cpu_sr);

	// enable GPIO pin,miso,mosi,clk,cs0&cs1
	if(EBSP_FALSE == aw_spi_set_gpio(bus_num, spi->cs_bitmap, 1))
	{
		/****/ //  goto err_out2;
	}

	//set chip select,one of four,if set multiple path,default is cs0.
	aw_spi_set_chipselect(spi->cs_bitmap, ioremap);

	// enable AHB clk
	if(EBSP_FALSE == aw_spi_set_sysclk(bus_num, 1))
	{
		/****/ //    goto err_out3;
	}

	// enable spi bus
	aw_spi_enable_bus(ioremap);

	/*
	* 1. master: set spi module clock;
	* 2. slave: needn't set clock.
	*/
	if(spi->master == SPI_MASTER_MODE)
	{
		__u32 ahb_clk  = OSAL_CCMU_GetSrcFreq(CSP_CCM_SYS_CLK_AHB);
		//DebugPrintf("start to set ahb clock ahb_clock=%x\n",ahb_clk);
		aw_spi_set_clk(spi->spi_clk, ahb_clk, ioremap);
		aw_spi_set_master(ioremap);
	}

	/*
	* 1.master : set POL,PHA,SSOPL,LMTF,DDB,DHB; default: SSCTL=0.
	* 2.slave  : set POL,PHA,SSPOL,LMTF;can't set DDB,DHB,SSCTL
	*/
	aw_spi_config(spi->master, spi->config, ioremap);
	//set bit width-default: 8 bits
	aw_spi_set_tbw(spi->bits_per_word, ioremap);

	/*slave RR irq for receive data,wakup the upper receive daemon */
	if(spi->master == SPI_SLAVE_MODE)
	{
		/* 1. rxFIFO ready receive Interrupt Enable
		* 2. Chip select from valid state to invalid state.
		*/
		aw_spi_enable_irq(SPI_INTEN_RR|SPI_INTEN_SSI, ioremap);
		aw_spi_set_slave(ioremap);
	}
	//poll method just used in master mode.
	if(spi->poll_method == SPI_IRQ_METHOD)
	{
		// master: enable spi irq in tx/rx function.
		// slave : receive ready-RR,ALWAYS enable; transmit empty-TE,enable when send data.
		// register irq and request irq handler
		__s32 ret = EBSP_FALSE;
		ret = OSAL_RegISR(spi->irq_no, spi->irq_flags, aw_spi_irq_handler, hspi, sizeof(__hSPI), spi->irq_prio);
		if(ret == EBSP_FALSE)
		{
			MSG_WRN("register irq handler fail!\n");
			goto err_out4;
		}
		OSAL_InterruptEnable(spi->irq_no);
	}
	//Normal DMA
	hspi->hdma = OSAL_DmaRequest("SPI", CSP_DMAC_DMATYPE_NORMAL);
	if(hspi->hdma == NULL)
	{
		MSG_ERR("request hdma failed!\n");
		goto err_out5;
	}

	// DMA interrupt,DMA callback
	if(spi->dma_poll == DMA_PLUS_INT)
	{
		__s32 ret = EBSP_FALSE;
		ret = OSAL_DmaRegIrq(hspi->hdma, CSP_DMA_TRANSFER_END_INT, aw_spi_dma_cb, hspi);
		if(ret == EBSP_FALSE)
		{
			goto err_out6;
		}
		OSAL_DmaEnableINT(hspi->hdma, CSP_DMA_TRANSFER_END_INT);
	}

	MSG_DBG("SPI-%d bus initialize succeed!\n", bus_num);

	return EBSP_TRUE;

err_out6:
	OSAL_DmaRelease(hspi->hdma);

err_out5:
	if(spi->poll_method == SPI_IRQ_METHOD)
	{
		OSAL_InterruptDisable(spi->irq_no);
		OSAL_UnRegISR(spi->irq_no, aw_spi_irq_handler, hspi);
	}

err_out4:
	aw_spi_disable_bus(ioremap);

err_out3:
	aw_spi_set_gpio(bus_num, spi->cs_bitmap, 0);

err_out2:
	memset(hspi, 0, sizeof(__hSPI));

err_out1:

	 return EBSP_FALSE;
}

/*
****************************************************************************************************
*
*  FunctionName:           BSP_SPI_exit
*
*  Description:
*           完成SPI的退出清理功能，释放SPI资源句柄，关闭SPI。
*       取消注册SPI中断处理函数。把AHB时钟关闭，释放pin脚。
*
*  Parameters:
*       spi:  外部的资源句柄
*
*  Return value:
*         退出成功返回0，失败返回-1
*  Notes:
*
****************************************************************************************************
*/
__s32 BSP_SPI_exit(__spi_info_t *spi)
{
	__u32 base_addr = 0;
	__hSPI *hspi = NULL;

	if(spi == NULL)
	{
		MSG_WRN("spi pointer is NULL!\n");
		return EBSP_FALSE;
	}

	if( (spi->bus_num > SPI_MODULE_NUM-1) || (spi->bus_num < 0) )
	{
		MSG_WRN("Bus num =[0,%d];check it!\n", (SPI_MODULE_NUM-1));
		return EBSP_FALSE;
	}
	if(spi_bus[spi->bus_num].actived != SPI_BUS_ACTIVE)
	{
		MSG_WRN("SPI-%d BUS is inactived!\n", spi->bus_num);
		return EBSP_FALSE;
	}

	base_addr = spi_bus[spi->bus_num].base_addr;
	if(base_addr == 0)
	{
		MSG_WRN("SPI register base address is zero!\n");
		return EBSP_FALSE;
	}
	hspi = &spi_bus[spi->bus_num];

	//disable module all irq
	aw_spi_disable_irq(SPI_INTEN_MASK, base_addr);
	//diable module all dma irq
	aw_spi_disable_dma_irq(SPI_DRQEN_MASK, base_addr);
	//clear all pending
	aw_spi_clr_irq_pending(aw_spi_qry_irq_pending(base_addr), base_addr);

	if(spi->dma_poll == DMA_PLUS_INT)
	{
		OSAL_DmaDisableINT(hspi->hdma, CSP_DMA_TRANSFER_END_INT);
		OSAL_DmaUnRegIrq(hspi->hdma, CSP_DMA_TRANSFER_END_INT, aw_spi_dma_cb);
	}

	aw_spi_dma_release(hspi);

	if(spi->poll_method == SPI_IRQ_METHOD)
	{    // disable sys interrupt
		OSAL_InterruptDisable(spi->irq_no);
		//unregister isr
		OSAL_UnRegISR(spi->irq_no, aw_spi_irq_handler, hspi);
	}

	// disable spi bus
	aw_spi_disable_bus(base_addr);

	// disable AHB clk
	aw_spi_set_sysclk(spi->bus_num, 0);

	// disable GPIO pin,miso,mosi,clk,cs0&cs1
	if(EBSP_FALSE == aw_spi_set_gpio(spi->bus_num, spi->cs_bitmap, 0))
	{
		return EBSP_FALSE;
	}

	memset(hspi, 0, sizeof(__hSPI));

	MSG_DBG("SPI-%d bus exit succeed!\n", spi->bus_num);

	return EBSP_TRUE;
}

/*
****************************************************************************************************
*
*  FunctionName:           BSP_SPI_master_txrx
*
*  Description:
*           master模式可调用，通过spi的资源句柄传入dma_used和dma_poll选择不同的传输方式，
*       内部设置BC/WTC。对于master模式来说，一般先发命令，即写操作，之后再读操作，结合使用；
*       DMA方式传输下有INT方式和POLL方式，CPU传输方式下有POLL方式，传输完成均由中断TC完成唤醒上层休眠线程,
*       或忙等程序。
*
*  Parameters:
*       spi:     外部的资源句柄
*       tx_buf:  发送buffer首地址
*       tx_len:  发送数据长度
*       rx_buf:  接收buffer首地址
*       rx_len:  接收数据长度
*  Return value:
*       成功返回EBSP_TRUE，失败返回EBSP_FALSE。
*  Notes:
*       传输过程中，始终保持片选。自动填充dummy。借助chipselect，每传输完一个transfer，根据
*   传输的需求是否保持片选。外部
****************************************************************************************************
*/
//单双线切换函数
#define SPI_DUAL_OUTPUT 0x3B
static void spi_dual_read_config(__u32 base_addr, __u32 tx_len, __u32 rx_len, __u32 mode)
{
    writel(tx_len + rx_len + mode, base_addr + SPI_BC_REG);
    writel((mode << 28) | (mode << 24) | tx_len, base_addr + SPI_MBC_REG);
}
__s32 BSP_SPI_master_txrx (__spi_setting_t *spi, void *tx_buf, u32 tx_len, void *rx_buf, u32 rx_len)
{
	__hSPI *hspi  = NULL;
	__u8 *tx_addr = NULL;
	__u8 *rx_addr = NULL;
	__s32 poll_time = 0;
	EBSP_CPSR_REG cpu_sr;

	if(spi == NULL)
	{
		MSG_WRN("spi pointer is NULL!\n");
		goto err_out;
	}

	if( (spi->bus_num > SPI_MODULE_NUM-1) || (spi->bus_num < 0) )
	{
		MSG_WRN("Bus num =[0,%d];check it!\n", (SPI_MODULE_NUM-1));
		goto err_out;
	}

	hspi = &spi_bus[spi->bus_num];
	if(hspi->actived != SPI_BUS_ACTIVE)
	{
		MSG_WRN("SPI-%d BUS is inactived!\n", spi->bus_num);
		goto err_out;
	}

	if (hspi->master != SPI_MASTER_MODE)
	{
		MSG_WRN("Master mode use only!\n");
		goto err_out;
	}

	if( (tx_len + rx_len) > SPI_TRANSFER_SIZE)/*8Mbytes*/
	{
		MSG_WRN("Exceed the max SPI transfer length!\n");
		goto err_out;
	}
	//check transfer para
	if( EBSP_TRUE == aw_spi_check_cs(spi->chip_select, hspi) )
	{
		//aw_spi_set_cs(spi->chip_select, hspi->base_addr);
		aw_spi_set_chipselect(spi->chip_select, hspi->base_addr);
	}
	else
	{
		MSG_WRN("chip select not support\n");
		goto err_out;
	}

	//Master mode config control register
	aw_spi_config(1, spi->config, hspi->base_addr);

	if(spi->spi_clk != 0)
	{
		__u32 ahb_clk = OSAL_CCMU_GetSrcFreq(CSP_CCM_SYS_CLK_AHB);
		aw_spi_set_clk(spi->spi_clk, ahb_clk, hspi->base_addr);
	}
#if 0
	aw_spi_set_tbw(spi->bits_per_word, hspi->base_addr);
#endif

	tx_addr = (__u8 *)tx_buf;
	rx_addr = (__u8 *)rx_buf;

	// write 1 to clear 0
	aw_spi_clr_irq_pending(SPI_STAT_MASK, hspi->base_addr);
	// disable all DRQ
	aw_spi_disable_dma_irq(SPI_DRQEN_MASK, hspi->base_addr);

	// reset tx/rx fifo
	aw_spi_reset_fifo(hspi->base_addr);

	// set the Burst Counter and Write Transmit Counter,auto put dummy data into the txFIFO!
	aw_spi_set_bc_wtc(tx_len, rx_len, hspi->base_addr);
    if (*(__u8 *)tx_buf == SPI_DUAL_OUTPUT)
    {
        spi_dual_read_config(hspi->base_addr, tx_len, rx_len, 1);
    }

	// 1. Tx/Rx error irq,process in IRQ;
	// 2. Transfer Complete Interrupt Enable
	aw_spi_enable_irq(SPI_INTEN_TC|SPI_INTEN_ERR, hspi->base_addr);

	MSG_DBG("rx_len = %d ,tx_len = %d \n", rx_len, tx_len);

	if( rx_len > BULK_DATA_BOUNDARY )/* Receive data > 16 bytes */
	{
		/* rxFIFO 1/4 full dma request enable,when 4 or more than 4 bytes */
		aw_spi_enable_dma_irq((SPI_DRQEN_RX|SPI_RXDMA_DMODE|(SPI_RX_WL<<0)), hspi->base_addr);

		//SPI_RX_TRIG_LEVEL_HALF |

		//-- dma configuration parameter --//
		aw_spi_dma_config(1 , hspi, rx_addr, NULL);

		MSG_DBG("virtual addr: rx_buf = %x, rxfifo = %x \n", rx_addr, hspi->base_addr + SPI_RXDATA_REG);
		//-- dma start flush cache --//
		aw_spi_dma_start(1 , hspi, rx_addr, rx_len);
		rx_len = 0;
	}

	//SMC=1,XCH trigger the transfer
	aw_spi_start_xfer(hspi->base_addr);

	if( tx_len )
	{
		if( tx_len > BULK_DATA_BOUNDARY )/* Transmit data > 16 bytes */
		{
			//txFIFO 1/2 empty dma request enable,when 4 or less than 4 bytes.
			aw_spi_enable_dma_irq(( SPI_DRQEN_TX|(SPI_TX_WL<<16)), hspi->base_addr);

			//SPI_TX_TRIG_LEVEL_HALF |

			//-- dma configuration parameter --//
			if( -2 == aw_spi_dma_config(0, hspi, rx_addr, tx_addr) )
			{
				MSG_WRN("rx and tx bulk data,just one dma!\n");
				goto err_out;
			}

			MSG_DBG("virtual addr: tx_buf = %x, txfifo = %x \n", tx_addr, hspi->base_addr + SPI_TXDATA_REG);
			//-- dma start flush cache --//
			aw_spi_dma_start(0 , hspi, tx_addr, tx_len);

			if( hspi->dma_poll == DMA_PLUS_POLL )
			{
				poll_time = 0xffffff;
				while((--poll_time > 0)&&(OSAL_DmaQueryStatus(hspi->hdma)));
				if(poll_time <= 0)
				{
					MSG_ERR("dma poll method,tx data time out!\n");
					aw_spi_tx_dma_cb(hspi); //diable tx dma interrupt
					goto err_out;
				}
				else
				{
					MSG_ERR(" Disable tx dma interrupt.\n");
					//disable dma interrupt,but spi controller still send remains data
					aw_spi_tx_dma_cb(hspi);
				}
			}
		}
		else
		{
			INIT_CRITICAL(cpu_sr);
			ENTER_CRITICAL(cpu_sr);

			for(; tx_len > 0; --tx_len)
			{
				writeb(*tx_addr++, hspi->base_addr + SPI_TXDATA_REG);
			}

			EXIT_CRITICAL(cpu_sr);
			poll_time = 0xffffff;
			while( (--poll_time > 0)&&aw_spi_query_txfifo(hspi->base_addr) );//txFIFO counter
			if(poll_time <= 0)
			{
				 MSG_ERR("cpu tx data time out!\n");
				goto err_out;
			}
		}
	}

	/* FIXME--bug, may be timeout when DRQ: send bulk data + receive few data*/
	poll_time = 0x7fffff;
	while(rx_len && (--poll_time >0))
	{
		if(aw_spi_query_rxfifo(hspi->base_addr))//rxFIFO counter
		{
			*rx_addr++ =  readb(hspi->base_addr + SPI_RXDATA_REG);//fetch data
			--rx_len;
			poll_time = 0xffff;
		}
	}

	if(poll_time <= 0)
	{
		MSG_WRN("cpu receive data timeout!\n");
		goto err_out;
	}
	//receive data, bulk data transfer, DMA+poll
	//use rx dma
	if( (hspi->dma_poll == DMA_PLUS_POLL) && (hspi->rw_dma_flag == SPI_RX_HDMA_USED) )
	{
		poll_time = 0xffffff;
		while((--poll_time > 0)&&(OSAL_DmaQueryStatus(hspi->hdma)));
		if(poll_time <= 0)
		{
			MSG_WRN("DMA+ POLL receive data timeout!\n");
			aw_spi_rx_dma_cb(hspi);
			goto err_out;
		}
		else
		{
			MSG_WRN("Disable rx dma interrupt.\n");
			aw_spi_rx_dma_cb(hspi);
		}
	}

	/*poll method*/
	if( hspi->poll_method == SPI_POLL_METHOD )
	{
		poll_time = 0xffff;
		while(--poll_time > 0)
		{
			if((SPI_STAT_TC|SPI_STAT_ERR)&aw_spi_qry_irq_pending(hspi->base_addr))
			{
				break;
			}
		}
		if(poll_time <= 0)
		{
			MSG_WRN("POLL method timeout!\n");
			goto err_out;
		}
		if(0 != aw_spi_irq_handler(hspi))
		{
			return EBSP_FALSE;
		}
	}
    if (*(__u8 *)tx_buf == SPI_DUAL_OUTPUT)
    {
        spi_dual_read_config(hspi->base_addr, tx_len, rx_len, 0);
    }

	return EBSP_TRUE;//return and sleep in the upper layer until the Transfer Complete Interrup Coming.

err_out:
	MSG_DBG("spi master rx/tx- err_out: \n");
	if(hspi)
	{
		aw_spi_clr_irq_pending(SPI_INTEN_MASK, hspi->base_addr);
		aw_spi_disable_irq(SPI_INTEN_ERR|SPI_INTEN_TC, hspi->base_addr);
		aw_spi_restore_state(1, hspi->base_addr);
		hspi->wakup_cb(-2);//wakup the upper layer
		return -2;
	}
	return -3;/* NO pend outside */
}

/*
****************************************************************************************************
*
*  FunctionName:           BSP_SPI_master_waitclk
*
*  Description:
*        设置等待时钟数目， 在每个data transfer 中，插入N个等待状态，spi模块计数SPI_SCLK作为N个WCC，
*         对下一个data transfer作延迟。
*
*  Parameters:
*         bus_num: spi的寄存器组句柄
*         waitclk_cnt:  插入的等待时钟数目
*
*  Return value:
*         成功返回EBSP_TRUE，失败返回EBSP_FALSE。
*  Notes:
*       仅仅在master模式下有效。
****************************************************************************************************
*/
__s32 BSP_SPI_master_waitclk(__s32 bus_num, __u32 waitclk_cnt)
{
	__hSPI *hspi = NULL;

	if( (bus_num > SPI_MODULE_NUM-1) || (bus_num < 0) )
	{
		MSG_WRN("Bus num =[0,%d];check it!\n", (SPI_MODULE_NUM-1));
		return EBSP_FALSE;
	}
	hspi = &spi_bus[bus_num];
	if( hspi->actived != SPI_BUS_ACTIVE )
	{
		MSG_WRN("SPI-%d BUS is inactived!\n", bus_num);
		return EBSP_FALSE;
	}
	if( SPI_MASTER_MODE != hspi->master)
	{
		MSG_WRN("It can't set wait clock counter(WCC) in slave mode.");
		return EBSP_FALSE;
	}

	aw_spi_set_waitclk_cnt(waitclk_cnt, hspi->base_addr);
	return EBSP_TRUE;
}

/*
****************************************************************************************************
*
*  FunctionName:           BSP_SPI_master_sampledly
*
*  Description:
*        设置采样延时，高速传输下使用。
*
*  Parameters:
*         bus_num: spi的寄存器组句柄
*         on_off:  1-打开，0-关闭
*
*  Return value:
*         成功返回EBSP_TRUE，失败返回EBSP_FALSE。
*  Notes:
*       仅仅在master下有效。
****************************************************************************************************
*/
__s32 BSP_SPI_master_sampledly(__s32 bus_num, __u32 on_off)
{
	__hSPI *hspi = NULL;
	if( (bus_num > SPI_MODULE_NUM-1) || (bus_num < 0) )
	{
		MSG_WRN("Bus num =[0,%d];check it!\n", (SPI_MODULE_NUM-1));
		return EBSP_FALSE;
	}
	hspi = &spi_bus[bus_num];
	if( hspi->actived != SPI_BUS_ACTIVE )
	{
		MSG_WRN("SPI-%d BUS is inactived!\n", bus_num);
		return EBSP_FALSE;
	}
	if( SPI_MASTER_MODE != hspi->master)
	{
		MSG_WRN("It can't set sample delay in slave mode.");
		return EBSP_FALSE;
	}

	aw_spi_set_sample_delay(on_off, hspi->base_addr);
	return EBSP_TRUE;
}

/*
****************************************************************************************************
*
*  FunctionName:           BSP_SPI_set_mode
*
*  Description:
*         设置模式主从模式。
*
*  Parameters:
*         bus_num: spi的寄存器组句柄
*         master: master/slave模式，0：slave；1：master
*
*  Return value:
*         成功返回EBSP_TRUE，失败返回EBSP_FALSE。
*  Notes:
*
****************************************************************************************************
*/
__s32 BSP_SPI_set_mode(__s32 bus_num, __u32 master)
{
	__hSPI *hspi = NULL;
	if( (bus_num > SPI_MODULE_NUM-1) || (bus_num < 0) )
	{
		MSG_WRN("Bus num =[0,%d];check it!\n", (SPI_MODULE_NUM-1));
		return EBSP_FALSE;
	}
	hspi = &spi_bus[bus_num];
	if(hspi->actived != SPI_BUS_ACTIVE)
	{
		MSG_WRN("SPI-%d BUS is inactived!\n", bus_num);
		return EBSP_FALSE;
	}

	if( SPI_MASTER_MODE == master)
	{
		aw_spi_set_master(hspi->base_addr);
		return EBSP_TRUE;
	}
	else if( SPI_SLAVE_MODE == master )
	{
		aw_spi_set_slave(hspi->base_addr);
		return EBSP_TRUE;
	}
	else
	{
		MSG_WRN("para error! master = %d\n", master);
		return EBSP_FALSE;
	}
}

/*
****************************************************************************************************
*
*  FunctionName:           BSP_SPI_config
*
*  Description:
*         实际上调用发送或接收接口时，已经设置了下面的所有属性。
*      master:可配置,模式-POL,PHA,片选极性-SSPOL,传输bit为开始-LMTF,自动填充0/1-DDB,放弃无效burst-DHB.
*      slave : POL,PHA,SSPOL,LMTF,
*
*  Parameters:
*       bus_num：  spi的总线号
*       bitmap:   设置参数，NULL表示保持默认值。
*
*  Return value:
*       成功返回EBSP_TRUE，失败返回EBSP_FALSE。
*  Notes:
*           每次传输过程中，已经设置了此接口的参数。
****************************************************************************************************
*/
__s32 BSP_SPI_config(__s32 bus_num, __u32 bitmap)
{
	__hSPI *hspi = NULL;
	if( (bus_num > SPI_MODULE_NUM-1) || (bus_num < 0) )
	{
		MSG_WRN("Bus num =[0,%d];check it!\n", (SPI_MODULE_NUM-1));
		return EBSP_FALSE;
	}

	hspi = &spi_bus[bus_num];
	if(hspi->actived != SPI_BUS_ACTIVE)
	{
		MSG_WRN("SPI-%d BUS is inactived!\n", bus_num);
		return EBSP_FALSE;
	}

	aw_spi_config(hspi->master, bitmap, hspi->base_addr);
	return EBSP_TRUE;
}

/*
****************************************************************************************************
*
*  FunctionName:           BSP_SPI_ss_ctrl
*
*  Description:
*         手工控制chip select信号，enable为1：用户控制片选高低电平；0：SPI控制器自动控制SS电平。
*     用户调用完后要将其disable。当master模式下，出现自动片选信号无效时采用此接口，存在于19/20芯片中。
*
*  Parameters:
*       bus_num:   spi的总线号
*       on_off: 使能参数，0: disable,1:enable.
*
*  Return value:
*          成功返回EBSP_TRUE，失败返回EBSP_FALSE。
*  Notes:
*   注意事项
****************************************************************************************************
*/
__s32 BSP_SPI_cs_ctrl(__s32 bus_num, __u32 on_off)
{
	__hSPI *hspi = NULL;
	if( (bus_num > SPI_MODULE_NUM-1) || (bus_num < 0) )
	{
		MSG_WRN("Bus num =[0,%d];check it!\n", (SPI_MODULE_NUM-1));
		return EBSP_FALSE;
	}

	hspi = &spi_bus[bus_num];
	if(hspi->actived != SPI_BUS_ACTIVE)
	{
		MSG_WRN("SPI-%d BUS is inactived!\n", bus_num);
		return EBSP_FALSE;
	}

	aw_spi_ss_ctrl(hspi->base_addr, on_off);
	return EBSP_TRUE;
}

/*
****************************************************************************************************
*
*  FunctionName:           BSP_SPI_ss_level
*
*  Description:
*         用户控制片选的高低电平。只有BSP_SPI_ctrl将片选设定为用户控制后使用这个函数才有意义。
*     当master模式下，出现自动片选信号无效时采用此接口，存在于19/20芯片中。
*    (       __u32 cs_change;
*       表示传输过程中，是否始终保持片选,0表示保持片选，如果跟之前一次相同则保持片选，
*       实现的时候借助20的手动控制片选，在下一个transfer的时候如果还是片选的芯片，则仍保持片选 .)
*  Parameters:
*         hSPI:  spi的寄存器组句柄；
*         hi_lo：设置高低电平，0: 低电平；1：高电平。
*
*  Return value:
*           成功返回EBSP_TRUE，失败返回EBSP_FALSE。
*  Notes:
*
****************************************************************************************************
*/
__s32 BSP_SPI_cs_level(__s32 bus_num, __u32 hi_lo)
{
	__hSPI *hspi = NULL;
	if( (bus_num > SPI_MODULE_NUM-1) || (bus_num < 0) )
	{
		MSG_WRN("Bus num =[0,%d];check it!\n", (SPI_MODULE_NUM-1));
		return EBSP_FALSE;
	}

	hspi = &spi_bus[bus_num];
	if(hspi->actived != SPI_BUS_ACTIVE)
	{
		MSG_WRN("SPI-%d BUS is inactived!\n", bus_num);
		return EBSP_FALSE;
	}

	if( (SPI_CTL_SS_CTRL&readl(hspi->base_addr + SPI_CTL_REG)) == 0 )
	{
		MSG_WRN("Automatic control chipselect,please change to Manual control first.\n");
		return EBSP_FALSE;
	}

	aw_spi_ss_level(hspi->base_addr, hi_lo);

	return EBSP_TRUE;
}

/*
****************************************************************************************************
*
*  FunctionName:           BSP_SPI_slave_tx
*
*  Description:
*                slave模式可调用，通过spi的资源句柄传入dma_used和dma_poll选择不同的传输方式。
*        对于slave模式来说，一般先收到命令，即读操作，之后再写操作；采用txFIFO empty作为传输完成中断。
*       DMA方式传输下有INT方式和POLL方式，CPU传输方式下有POLL方式，传输完成由中断TE完成唤醒上层休眠
*       线程或忙等程序。发送过程中，先关掉RR。发送什么数据，是由上层决定的。
*       出错处理: 开启TO。
*
*  Parameters:
*       spi:     外部的资源句柄
*       tx_buf:  发送buffer首地址
*       tx_len:  发送数据长度
*
*  Return value:
*       成功返回EBSP_TRUE，失败返回EBSP_FALSE。
*  Notes:
*       slave没有等待轮询方式。
****************************************************************************************************
*/
__s32 BSP_SPI_slave_tx(__spi_setting_t *spi, void *tx_buf, __u32 tx_len)
{
	__hSPI *hspi = NULL;
	__u8 *tx_addr = NULL;
	__s32 poll_time = 0;
	EBSP_CPSR_REG cpu_sr;

	if(spi == NULL)
	{
		MSG_WRN("spi pointer is NULL!\n");
		goto err_out;
	}
	if( (spi->bus_num > SPI_MODULE_NUM-1) || (spi->bus_num < 0) )
	{
		MSG_WRN("Bus num =[0,%d];check it!\n", (SPI_MODULE_NUM-1));
		goto err_out;
	}
	hspi = &spi_bus[spi->bus_num];
	if(hspi->actived != SPI_BUS_ACTIVE)
	{
		MSG_WRN("SPI-%d BUS is inactived!\n", spi->bus_num);
		goto err_out;
	}
	if (hspi->master != SPI_SLAVE_MODE)
	{
		MSG_WRN("Slave mode use only!\n");
		goto err_out;
	}

	//check transfer para
	if( EBSP_TRUE == aw_spi_check_cs(spi->chip_select, hspi) )
	{
		//aw_spi_set_cs(spi->chip_select, hspi->base_addr);
		aw_spi_set_chipselect(spi->chip_select, hspi->base_addr);
	}
	else
	{
		MSG_WRN("chip select not support");
		goto err_out;
	}
	//Slave mode
	aw_spi_config(0, spi->config, hspi->base_addr);

	tx_addr = (__u8 *)tx_buf;

	// write 1 to clear 0
	aw_spi_clr_irq_pending(SPI_STAT_MASK, hspi->base_addr);
	// disable all IRQ-disable RR too, except SSI.
	aw_spi_disable_irq(SPI_INTEN_MASK, hspi->base_addr);
	aw_spi_enable_irq(SPI_INTEN_SSI, hspi->base_addr);
	//disable all DRQ
	aw_spi_disable_dma_irq(SPI_DRQEN_MASK, hspi->base_addr);
	//reset tx/rx fifo
	aw_spi_reset_fifo(hspi->base_addr);

	// 1. txFIFO Overflow Interrupt Enable.
	//    Process in IRQ handler,ignore rxFIFO Overflow & txFIFO underrun.
	// 2. TE @dma tx callback or @cpu tx.
	aw_spi_enable_irq(SPI_INTEN_TO, hspi->base_addr);

	MSG_DBG("tx_len = %d \n",  tx_len);
	if ( tx_len > BULK_DATA_BOUNDARY)/* Transmit data > 16 bytes */
	{
		//txFIFO half empty dma request enable,when 4 or less than 4 bytes.
		aw_spi_enable_dma_irq((SPI_RX_WL | SPI_DRQEN_TX), hspi->base_addr);

		//-- dma configuration parameter --//
		if( -2 == aw_spi_dma_config(0, hspi, NULL, tx_addr) )
		{
			MSG_WRN("rx and tx bulk data,just one dma!\n");
			goto err_out;
		}

		MSG_DBG("virtual addr: tx_buf = %x, txfifo = %x \n", tx_addr, hspi->base_addr + SPI_TXDATA_REG);
		//-- start dma flush cache --//
		aw_spi_dma_start(0, hspi, tx_addr, tx_len);

		MSG_DBG("physical addr: tx_buf = %x\n", tx_addr);

		if(hspi->dma_poll == DMA_PLUS_POLL)
		{
			poll_time = 0xffffff;
			while((--poll_time > 0)&&(OSAL_DmaQueryStatus(hspi->hdma)));
			if(poll_time <= 0)
			{
				MSG_ERR("dma poll method,tx data time out!\n");
				aw_spi_tx_dma_cb(hspi);
				goto err_out;
			}
			else
			{
				//spi controller still send remains data
				aw_spi_tx_dma_cb(hspi);
			}
		}
	}
	else
	{
		__u32 tmp_len = SPI_FIFO_DEPTH - tx_len;
		// put data into txFIFO without interrupt.
		INIT_CRITICAL(cpu_sr);
		ENTER_CRITICAL(cpu_sr);
		while(tx_len--)
		{
			writeb(*tx_addr++, hspi->base_addr + SPI_TXDATA_REG);
		}
		EXIT_CRITICAL(cpu_sr);
		while(tmp_len--)
		{
			writeb(0xff, hspi->base_addr + SPI_TXDATA_REG);
		}
		// 2. txFIFO Empty Interrupt Enable.
		aw_spi_enable_irq(SPI_INTEN_TE, hspi->base_addr);
	}
	return EBSP_TRUE;

err_out:
	if(hspi)
	{   /* tx overflow,rx underrun/overflow  */
		aw_spi_clr_irq_pending(SPI_STAT_MASK, hspi->base_addr);
		aw_spi_disable_irq(SPI_INTEN_TO, hspi->base_addr);
		aw_spi_restore_state(0, hspi->base_addr);
		{
			__s32 i = 16;
			for(; i > 0; i--)
			{
				writel(0xffffffff, hspi->base_addr + SPI_TXDATA_REG);// 4bytes*16 = 64bytes
			}
		}
		//wakup the upper layer
		hspi->wakup_cb(-2);
		//enable RR
		aw_spi_enable_irq(SPI_INTEN_RR, hspi->base_addr);
		return EBSP_FALSE;
	}
	return -3;/* NO pend outside */
}

/*
****************************************************************************************************
*
*  FunctionName:           BSP_SPI_slave_rx
*
*  Description:
*           slave模式可调用，通过spi的资源句柄传入dma_used和dma_poll选择不同的传输方式。
*       对于slave模式来说，一般先收到命令，即读操作，之后再写操作；采用rxFIFO ready作为接收开始中断，
*       调用上层接收时，屏蔽这个RR中断，接收完成再开启RR中断，注意接收时要对txFIFO填充数据，不然出现txFIFO
*       underrun错误（可以考虑关闭这个中断），接收处理不过来会出现rxFIFO overflow。
*       DMA方式传输下有INT方式和POLL方式，CPU传输方式下有POLL方式，传输开始由中断RR唤醒上层休眠线程。
*       接收流程: RR-->关闭RR-->调用本接口接收-->根据接收的命令解析-->发送数据，或继续接收数据。
*
*  Parameters:
*       spi:     外部的资源句柄
*       rx_buf:  接收buffer首地址
*       rx_len:  接收数据长度
*
*  Return value:
*       成功返回EBSP_TRUE，失败返回EBSP_FALSE。
*  Notes:
*       slave没有等待轮询方式。
****************************************************************************************************
*/
__s32 BSP_SPI_slave_rx(__spi_setting_t *spi, void *rx_buf, u32 rx_len)
{
	__hSPI *hspi = NULL;
	__u8 *rx_addr = NULL;
	__s32 poll_time = 0;

	if(spi == NULL)
	{
		MSG_WRN("spi pointer is NULL!\n");
		goto err_out;
	}
	if( (spi->bus_num > SPI_MODULE_NUM-1) || (spi->bus_num < 0) )
	{
		MSG_WRN("Bus num =[0,%d];check it!\n", (SPI_MODULE_NUM-1));
		goto err_out;
	}
	hspi = &spi_bus[spi->bus_num];
	if(hspi->actived != SPI_BUS_ACTIVE)
	{
		MSG_WRN("SPI-%d BUS is inactived!\n", spi->bus_num);
		goto err_out;
	}
	if (hspi->master != SPI_SLAVE_MODE)
	{
		MSG_WRN("Slave mode use only!\n");
		goto err_out;
	}

	//check transfer para
	if( EBSP_TRUE == aw_spi_check_cs(spi->chip_select, hspi) )
	{
		//aw_spi_set_cs(spi->chip_select, hspi->base_addr);
		aw_spi_set_chipselect(spi->chip_select, hspi->base_addr);
	}
	else
	{
		MSG_WRN("chip select not support");
		goto err_out;
	}
	//Slave mode
	aw_spi_config(0, spi->config, hspi->base_addr);

	rx_addr = (__u8 *)rx_buf;

	// write 1 to clear 0
	aw_spi_clr_irq_pending(SPI_STAT_MASK, hspi->base_addr);
	//disable all DRQ
	aw_spi_disable_dma_irq(SPI_DRQEN_MASK, hspi->base_addr);
	//reset tx/rx fifo
	aw_spi_reset_fifo(hspi->base_addr);

	// 1. rxFIFO overflow and underrun Interrupt Enable.
	//   Process in IRQ handler,ignore txFIFO underrun interrupt.
	aw_spi_enable_irq(SPI_INTEN_RO|SPI_INTEN_RU, hspi->base_addr);

	MSG_DBG("rx_len = %d \n", rx_len);

	if( rx_len > BULK_DATA_BOUNDARY )
	{
		/* rxFIFO half full dma request enable,when 4 or more than 4 bytes */
		aw_spi_enable_dma_irq((SPI_RX_TRIG_LEVEL_HALF | SPI_DRQEN_RX), hspi->base_addr);

		//-- dma configuration parameter --//
		aw_spi_dma_config(1 , hspi, rx_addr, NULL);

		MSG_DBG("virtual addr: rx_buf = %x, rxfifo = %x \n", rx_addr, hspi->base_addr + SPI_RXDATA_REG);

		//-- dma start flush cache --//
		aw_spi_dma_start(1 , hspi, rx_addr, rx_len);
		rx_len = 0;

		MSG_DBG("physical addr: rx_buf = %x\n", rx_addr);

		//receive data, bulk data transfer, DMA+poll
		if(hspi->dma_poll == DMA_PLUS_POLL)
		{
			poll_time = 0xffffff;
			while((--poll_time > 0)&&(OSAL_DmaQueryStatus(hspi->hdma)));
			if(poll_time <= 0)
			{
				MSG_WRN("receive data timeout!\n");
				aw_spi_rx_dma_cb(hspi);
				goto err_out;
			}
			else
			{
				aw_spi_rx_dma_cb(hspi);//disable dma interrupt and enable RR then wakup the wait thread.
			}
		}

	}
	else
	{
		poll_time = 0xffffff;
		while(rx_len && (--poll_time >0))
		{
			if(aw_spi_query_rxfifo(hspi->base_addr))//rxFIFO counter
			{
				*rx_addr++ = readb(hspi->base_addr + SPI_RXDATA_REG);//fetch data
				//dummy data into txFIFO,NO txFIFO underrun.
				writeb(0xff, hspi->base_addr + SPI_RXDATA_REG);
				--rx_len;
				poll_time = 0xfffff;
			}
		}
		if(poll_time <= 0)
		{
			MSG_WRN("Slave mode: receive small data timeout!\n");
			goto err_out;
		}
		else
		{
			//wakup the upper layer
			hspi->wakup_cb(EBSP_TRUE);
			//Receive data Complete, Enable RR
			aw_spi_enable_irq(SPI_INTEN_RR, hspi->base_addr);
		}
	}

	return EBSP_TRUE;//return and sleep in the upper layer until the Transfer Complete Interrup Coming.

err_out:
	if(hspi)
	{
		aw_spi_clr_irq_pending(SPI_STAT_ERR, hspi->base_addr);
		aw_spi_disable_irq(SPI_INTEN_RO|SPI_INTEN_RU, hspi->base_addr);
		aw_spi_restore_state(0, hspi->base_addr);
		//wakup the upper layer
		hspi->wakup_cb(-2);
		//Enable RR
		aw_spi_enable_irq(SPI_INTEN_RR, hspi->base_addr);
		return EBSP_FALSE;
	}
	return -3;/* NO pend outside */
}

