/*
*********************************************************************************************************
*                                                           eBase
*                                           the Abstract of Hardware
*
*                                   (c) Copyright 2006-2010, holigun China
*                                                   All Rights Reserved
*
* File        :  bsp_tp.h
* Date        :  2010-12-20
* Author      :  Victor
* Version     :  v1.00
* Description:
*                                   Operation for TP module,aw1619
* History     :
*      <author>          <time>             <version >          <desc>
*       Victor         2010-12-20            1.0           create this file
*********************************************************************************************************
*/

#include "tp_private.h"
#include "tp_i.h"
#include "tp_debug.h"

static __tp_info_t tp_info;
static __u32 s_tp_mode;
static __u32 s_tp_adc_mode;

#if TP_DEBUG_LEVEL
static __tp_reg_t *tp_reg;
#endif

/*
**********************************************************************************************************************
*                                               aw_tp_dma_config
*
* Description: Configure the source address type and destination address type of DMA
*
* Arguments  :   __tp_info_t *htp: the handle of bsp_tp
*
* Returns    :     EBSP_TRUE = successed;   EBSP_FALSE = failed
*
* Notes      :     none
*
**********************************************************************************************************************
*/
static __s32 aw_tp_dma_config(__tp_info_t *htp)
{
	CSP_dma_config_t tp_dma_para = {
		CSP_DMAC_CFG_SRC_TYPE_TP,			//Set the source address to TP mode
		CSP_DMAC_CFG_SRC_ADDR_TYPE_IO_MODE, //Tp fifo is a register, so it can only be in io mode
		CSP_DMAC_CFG_SRC_4_BURST,			//4 burst beat
		CSP_DMAC_CFG_SRC_DATA_WIDTH_32BIT,	//32bit width

		CSP_DMAC_CFG_DEST_TYPE_N_SDRAM,			 //The destination address is memory
		CSP_DMAC_CFG_DEST_ADDR_TYPE_LINEAR_MODE, //Memory address auto increment
		CSP_DMAC_CFG_DEST_4_BURST,				 //4 burst beat
		CSP_DMAC_CFG_SRC_DATA_WIDTH_32BIT,		 //32bit width

		CSP_DMAC_CFG_WAIT_4_DMA_CLOCK,	 //
		CSP_DMAC_CFG_CONTINUOUS_DISABLE, //disable continue mode
		0,								 //
	};
	return OSAL_DmaConfig(htp->hdma, &tp_dma_para);
}

/*
**********************************************************************************************************************
*                                               aw_tp_dma_start
*
* Description: start DMA transmission
*
* Arguments  :
*				__tp_info_t *htp: the handle of bsp_tp
*				__u8 *buf:  the buffer of destination address
*				__u32 len: the len of this buffer.
*
* Returns    :     none
*
* Notes      :     none
*
**********************************************************************************************************************
*/
static void aw_tp_dma_start(__tp_info_t *htp, __u8 *buf, __u32 len)
{
	__u32 *fifo = 0;
	__u8 *rx_addr = buf;
	fifo = (__u32 *)esMEMS_VA2PA((void *)(htp->base_addr + TP_REG_DATA));
	rx_addr = (__u8 *)esMEMS_VA2PA(rx_addr);
	esDMA_Start(htp->hdma, (__u32)fifo, (__u32)rx_addr, len);
	return;
}

/*
**********************************************************************************************************************
*                                               aw_tp_dma_release
*
* Description: release DMA handle.
*
* Arguments  :
*				__tp_info_t *htp: the handle of bsp_tp
*
*
* Returns    :     none
*
* Notes      :     none
*
**********************************************************************************************************************
*/
static void aw_tp_dma_release(__tp_info_t *htp)
{
	esDMA_Stop(htp->hdma);
	esDMA_Release(htp->hdma);
	htp->hdma = NULL;
	return;
}

/* Transmission completion interrupt callback */
/* 将本地缓存中的数据拷贝到用户缓存中,并调用用户注册的回调函数*/
static __s32 aw_tp_end_dma_cb(void *pArg)
{
	__tp_info_t *htp = (__tp_info_t *)pArg;
	if (htp->tranfer_end_callback == NULL)
		return EBSP_FALSE;

	if ((htp->buf_in != NULL) && (htp->buf_len_in != 0))
	{
		eLIBs_memcpy(htp->buf_in, htp->buf_local, htp->buf_len_in);
	}

	eLIBs_free(htp->buf_local);
	htp->buf_len_local = 0;


	htp->tranfer_end_callback(htp->buf_in, htp->buf_len_in);

	return 0;
}

/* Transmission half interrupt callback */
/* 将本地缓存中的数据拷贝到用户缓存中,并调用用户注册的回调函数*/
static __s32 aw_tp_hf_dma_cb(void *pArg)
{
	__tp_info_t *htp = (__tp_info_t *)pArg;
	if (htp->tranfer_half_callback == NULL)
		return EBSP_FALSE;

	if ((htp->buf_in != NULL) && (htp->buf_len_in != 0))
	{
		eLIBs_memcpy(htp->buf_in, htp->buf_local, htp->buf_len_in);
	}

	eLIBs_free(htp->buf_local);
	htp->buf_len_local = 0;

	htp->tranfer_half_callback(htp->buf_in, htp->buf_len_in);

	return EBSP_TRUE;
}

/*
**********************************************************************************************************************
*                                               aw_tp_dma_init
*
* Description: Apply for DMA handle.
*
* Arguments  :
*				__tp_info_t *htp: the handle of bsp_tp
*
*
* Returns    :     EBSP_TRUE = successed;   EBSP_FALSE = failed
*
* Notes      :     none
*
**********************************************************************************************************************
*/
static __s32 aw_tp_dma_init(__tp_info_t *tp_info)
{
	/*Create DMA operation handle*/
	eLIBs_printf("\n************aw_tp_dma_init**************\n");
	tp_info->hdma =
		esDMA_Request("TP", CSP_DMAC_DMATYPE_NORMAL);
	if (tp_info->hdma == NULL)
	{
		eLIBs_printf("request hdma failed!\n");
		return EBSP_FALSE;
	}

	return EBSP_TRUE;
}

/*
**********************************************************************************************************************
*                                               BSP_TP_DMA_Config
*
* Description: Register DMA transfer interrupt callback function and configure the source address type and destination address type of DMA.
*
* Arguments  :
				__u32 call_back_type: TP_DMA_TRANSFER_HALF_INT or TP_DMA_TRANSFER_END_INT
*				void (*tranfer_end_callback)(__u8 *buf, __u32 len) :Function pointer of callback function.
*
* Returns    :     EBSP_TRUE = successed;   EBSP_FALSE = failed
*
* Notes      :  When entering callback, the parameter "__u8 *buf, __u32 len" is buf passed in "BSP_TP_Start_DMA".
				So don't free your buf,when you are using BSP_TP_Start_DMA.
*
**********************************************************************************************************************
*/
__s32 BSP_TP_DMA_Config(__u32 call_back_type, void (*callback)(__u8 *buf, __u32 len))
{
	__s32 ret = 0;
	if (!tp_info.hdma)
		return EBSP_FALSE;

	//Registering Callbacks
	if (call_back_type == TP_DMA_TRANSFER_HALF_INT)
	{
		//save the callback function
		tp_info.tranfer_half_callback = callback;

		ret = esDMA_RegDmaHdler(tp_info.hdma, CSP_DMA_TRANSFER_HALF_INT,
								aw_tp_hf_dma_cb, &tp_info);
		if (ret == EBSP_FALSE)
		{
			return EBSP_FALSE;
		}
		//enable DMA irq
		esDMA_EnableINT(tp_info.hdma, CSP_DMA_TRANSFER_HALF_INT);
	}
	else if (call_back_type == TP_DMA_TRANSFER_END_INT)
	{
		//save the callback function
		tp_info.tranfer_end_callback = callback;

		ret = esDMA_RegDmaHdler(tp_info.hdma, CSP_DMA_TRANSFER_END_INT,
								aw_tp_end_dma_cb, &tp_info);
		if (ret == EBSP_FALSE)
		{
			return EBSP_FALSE;
		}
		esDMA_EnableINT(tp_info.hdma, CSP_DMA_TRANSFER_END_INT);
	}

	return aw_tp_dma_config(&tp_info);
}

/*
**********************************************************************************************************************
*                                               BSP_TP_Start_DMA
*
* Description: start DMA transmission.
*
* Arguments  :
*				__u8 *buf:  the buffer of destination address
*				__u32 len: the len of this buffer.
*
* Returns    :     EBSP_TRUE = successed;   EBSP_FALSE = failed
*
* Notes      :     none
*
**********************************************************************************************************************
*/
__s32 BSP_TP_Start_DMA(__u8 *buf, __u32 len)
{
	if (!buf || !len)
		return EBSP_FALSE;

	if (!tp_info.hdma)
		aw_tp_dma_init(&tp_info);

	tp_info.buf_in = buf;
	tp_info.buf_len_in = len;
	//BSP_RK_ClearFifo();
	tp_info.buf_local = eLIBs_malloc(len);
	tp_info.buf_len_local = len;
	aw_tp_dma_start(&tp_info, tp_info.buf_local, tp_info.buf_len_local);
	return EBSP_TRUE;
}

/*
**********************************************************************************************************************
*                                               BSP_TP_Stop_DMA
*
* Description: start DMA transmission.
*
* Arguments  :    none
*
* Returns    :    none
*
* Notes      :     none
*
**********************************************************************************************************************
*/
void BSP_TP_Stop_DMA(void)
{
	esDMA_Stop(tp_info.hdma);
}

void BSP_TP_Release_DMA(void)
{
	if (tp_info.hdma)
		aw_tp_dma_release(&tp_info);
}

/*
**********************************************************************************************************************
*                                               TP_Init
*
* Description:	Initialize the functional mode of TP. TP function depends on global variable: s_tp_mode.
*				When using touch panel mode, interrupt mode is adopted.
*				When using ADC mode, DMA or interrupt are adopted.
* Arguments  :
*				__u32 freq : Data sampling rate
*				__u32 fifo_depth: the depth of FIFO register.
*				__u32 aux:  1.When using touch panel mode, this is sensitivity of touch pad.
							2.When using ADC mode, this is channel select.example: "TP_SELECT_CHANNEL_X1 | TP_SELECT_CHANNEL_Y1"
*
* Returns    :     EBSP_TRUE = successed;   EBSP_FALSE = failed
*
* Notes      :    Steps to initialize ADC and use DMA : BSP_TP_Set_Mode-->BSP_TP_Set_ADC_Mode-->BSP_TP_Init
														-->BSP_TP_DMA_Config-->BSP_TP_ClearFifo-->BSP_TP_Start_DMA;
*
**********************************************************************************************************************
*/
__s32 BSP_TP_Init(__u32 freq, __u32 fifo_depth, __u32 aux)
{
	__u32 ioremap = (__u32)OSAL_io_remap(TP_REG_BASE_ADDR, 1024);
	//__u32 TP_CTRL;
	__u32 reg_val = 0;
	tp_info.base_addr = ioremap;

	if (tp_info.used)
	{
		__wrn("this mode is already on use,please use release and try again!\n");
		return EBSP_FALSE;
	}
#if TP_DEBUG_LEVEL
	tp_reg = (__tp_reg_t *)ioremap; /*just for debug*/
#endif
	/* 打开模块 */
	aw_tp_module_onoff(ioremap, 1);
	/* 设置时钟源和分频系数*/
	aw_tp_set_src_divider(ioremap, TP_ADC_CLK_DIV_2);
	/* 设置捕获时间*/
	aw_tp_set_tacq(ioremap, TP_TACQ_LEVLE06);
	/* 设置转换时间 */
	//  aw_tp_set_tc(ioremap, TP_DR_1M);
	/* 设置采样率 */
	switch (freq)
	{
	case TP_SAMP_LEVEL0:
		aw_tp_set_sample_rate(ioremap, TP_SF_DIV06);
		break;
	case TP_SAMP_LEVEL1:
		aw_tp_set_sample_rate(ioremap, TP_SF_DIV07);
		break;
	case TP_SAMP_LEVEL2:
		aw_tp_set_sample_rate(ioremap, TP_SF_DIV08);
		break;
	case TP_SAMP_LEVEL3:
		aw_tp_set_sample_rate(ioremap, TP_SF_DIV09);
		break;
	case TP_SAMP_LEVEL4:
		aw_tp_set_sample_rate(ioremap, TP_SF_DIV10);
		break;
	case TP_SAMP_LEVEL5:
	case TP_SAMP_LEVEL6:
	default:
		aw_tp_set_sample_rate(ioremap, TP_SF_DIV09);
		break;
	}

	/*设置FIFO深度*/
	if (fifo_depth & 0x01)
	{
		fifo_depth--; //keep even,it can't be odd.
	}
	if (fifo_depth >= 32) // max is 32
	{
		fifo_depth = 32;
	}
	else if (fifo_depth == 0)
	{
		fifo_depth = 16;
	}
	// set fifo trigger level
	aw_tp_set_fifo_depth(ioremap, fifo_depth);
	//set first bounce time
	//aw_tp_set_fstdlytime(ioremap, TP_FST_DLY_0MS);
	//reset fifo
	aw_tp_flush_fifo(ioremap);

	//设置滤波
	ioremap = (__u32)OSAL_io_remap(TP_REG_BASE_ADDR, 1024);
	writel(0x6, ioremap + TP_REG_MAFILTER_CTRL);

	if (s_tp_mode == TP_MODE_TOUCH) //touch pad 功能
	{
		/* 设置tp的四种模式之一,默认为SINGLE */
		eLIBs_printf("tp work on touch pad mode.\n");
		aw_tp_set_work_mode(ioremap, TP_MODE_SINGLE);
		aw_tp_set_sensitivity(ioremap, aux);
		// set calibration
		aw_tp_set_calibration(ioremap);

		//设置为touch pad功能,使能TP功能
		writel(0x1220, ioremap + TP_REG_CTRL1);
		//aw_tp_select_mode(ioremap,TP_MODE_SELECT_TP);
	}
	else //ADC
	{
		eLIBs_printf("tp work on ADC mode.\n");
		reg_val = readl(ioremap + TP_REG_CTRL);
		reg_val |= (0XF << 24); // time setting
		reg_val |= (1 << 23);	// mode select
		writel(reg_val, ioremap + TP_REG_CTRL);

		aw_tp_select_mode(ioremap, TP_MODE_SELECT_ADC);
		aw_tp_enable_irq(ioremap, TP_DATA_IRQ_EN);
		aw_tpadc_select_channel(ioremap, aux);

		reg_val = readl(tp_info.base_addr + TP_REG_CTRL1);
		eLIBs_printf("tpadc regist1 : %08x \n", reg_val);
		reg_val = readl(tp_info.base_addr + TP_REG_CTRL);
		eLIBs_printf("tpadc regist0 : %08x \n", reg_val);
		reg_val = readl(tp_info.base_addr + TP_REG_INT_FIFOC);
		eLIBs_printf("tpadc register_int : %08x \n", reg_val);

		if (s_tp_adc_mode == TP_ADC_USE_DMA)
		{
			aw_tp_disable_irq(ioremap, TP_DATA_IRQ_EN);
			aw_tp_enable_irq(ioremap, TP_DATA_DRQ_EN);
			aw_tp_dma_init(&tp_info);
		}
	}

	/*设置port为TP模式*/
	ioremap = (__u32)OSAL_io_remap(TP_REG_IO_ADDR, 1024);
	writel(0x2222, ioremap + TP_IO_CONFIG);
	//aw_tp_io_config(ioremap);
	// __wrn("aw_tp_io_config\n");
	// TP_CTRL=readl(ioremap + TP_IO_CONFIG  );
	// __wrn("TP_REG_IOCONFIG  is 0x%x\n",TP_CTRL);

	tp_info.used = 1;

	return EBSP_TRUE;
}

/*
**********************************************************************************************************************
*                                               BSP_TP_Exit
*
* Description:
*
* Arguments  :   none
*
* Returns    :     EBSP_TRUE = successed;   EBSP_FALSE = failed
*
* Notes      :     none
*
**********************************************************************************************************************
*/
__s32 BSP_TP_Exit(void)
{
	__u32 base_addr = tp_info.base_addr;
	aw_tp_clr_irq_pending(base_addr, TP_IRQ_PENDING_MASK);
	aw_tp_disable_irq(base_addr, TP_IRQ_EN_MASK);
	aw_tp_module_onoff(base_addr, 0); /* diable TP module */

	if (s_tp_mode == TP_MODE_ADC)
	{
		BSP_TP_Stop_DMA();
		BSP_TP_Release_DMA();
	}

	tp_info.used = 0;

	return EBSP_TRUE;
}

/*
**********************************************************************************************************************
*                                               BSP_TP_SetWorkMode
*
* Description:
*
* Arguments  :   __u32 work_mode : TP_MODE_SINGLE, TP_MODE_DUAL , TP_MODE_DELTAZ or TP_MODE_Z1Z2.
*
* Returns    :     EBSP_TRUE = successed;   EBSP_FALSE = failed
*
* Notes      :     none
*
**********************************************************************************************************************
*/
__s32 BSP_TP_SetWorkMode(__u32 work_mode)
{
	__s32 ret = EBSP_TRUE;
	__u32 base_addr = tp_info.base_addr;

	switch (work_mode)
	{
	case TP_SINGLE_POINT_MODE:
		aw_tp_set_work_mode(base_addr, TP_MODE_SINGLE);
		break;
	case TP_DUAL_POINT_MODE:
		aw_tp_set_work_mode(base_addr, TP_MODE_DUAL);
		break;
	case TP_PRESSURE_MODE:
		aw_tp_set_work_mode(base_addr, TP_MODE_DELTAZ);
		break;
	case TP_DEBUG_MODE:
		aw_tp_set_work_mode(base_addr, TP_MODE_Z1Z2);
	default:
		ret = EBSP_FALSE;
		break;
	}

	return ret;
}

/*  */
__s32 BSP_TP_SetPressThreshold(__u32 pressure, __u32 p_current)
{
	__u32 base_addr = tp_info.base_addr;

	aw_tp_set_pressure_threshold(base_addr, pressure);
	aw_tp_set_pressure_current(base_addr, p_current);
	return EBSP_TRUE;
}

__s32 BSP_TP_SetSampleRate(__u32 level)
{
	__u32 base_addr = tp_info.base_addr;

	switch (level)
	{
	case TP_SAMP_LEVEL0:
		aw_tp_set_sample_rate(base_addr, TP_SF_DIV05);
		break;
	case TP_SAMP_LEVEL1:
		aw_tp_set_sample_rate(base_addr, TP_SF_DIV06);
		break;
	case TP_SAMP_LEVEL2:
		aw_tp_set_sample_rate(base_addr, TP_SF_DIV07);
		break;
	case TP_SAMP_LEVEL3:
		aw_tp_set_sample_rate(base_addr, TP_SF_DIV08);
	case TP_SAMP_LEVEL4:
	case TP_SAMP_LEVEL5:
	case TP_SAMP_LEVEL6:
	default:
		aw_tp_set_sample_rate(base_addr, TP_SF_DIV09);
		break;
	}

	return EBSP_TRUE;
}

__s32 BSP_TP_GetData(__s16 *dataX, __s16 *dataY, __u32 data_count)
{
	__u32 i = 0;
	__u32 base_addr = tp_info.base_addr;

	if ((dataX != NULL) && (dataY != NULL))
	{
		for (i = 0; i < data_count; i++)
		{
			dataX[i] = aw_tp_read_data(base_addr); /* 获取X数值 */
			dataY[i] = aw_tp_read_data(base_addr); /* 获取Y数值 */
		}
	}
	else if ((dataX != NULL) && (dataY == NULL))
	{
		for (i = 0; i < data_count; i++)
		{
			dataX[i] = aw_tp_read_data(base_addr); /* 获取数值 */
		}
	}
	else if ((dataY != NULL) && (dataX == NULL))
	{
		for (i = 0; i < data_count; i++)
		{
			dataY[i] = aw_tp_read_data(base_addr); /* 获取数值 */
		}
	}
	else
	{
		return EBSP_FALSE;
	}

	return EBSP_TRUE;
}

void BSP_TP_ClearFifo(void)
{
	aw_tp_flush_fifo(tp_info.base_addr); //reset fifo
}

__s32 BSP_TP_EnableInt(__u32 int_no)
{
	aw_tp_enable_irq(tp_info.base_addr, int_no); /* enable irq ,4 types */

	return EBSP_TRUE;
}

__s32 BSP_TP_DisableInt(__u32 int_no)
{
	aw_tp_disable_irq(tp_info.base_addr, int_no); /* disable irq ,4 types */

	return EBSP_TRUE;
}

/* Query pending */
__u32 BSP_TP_QueryIntPending(void)
{
	__u32 reg_val = aw_tp_qry_irq_pending(tp_info.base_addr);

	return reg_val;
}

/* Clear pending */
__s32 BSP_TP_ClearIntPending(__u32 pending)
{
	aw_tp_clr_irq_pending(tp_info.base_addr, pending); /* write 1 to clear 0 */
	return EBSP_TRUE;
}

/*
**********************************************************************************************************************
*                                               BSP_TP_Set_Mode
*
* Description:   set TP work on TP mode or ADC mode.
*				 When using touch panel mode, interrupt mode is adopted.
*				 When using ADC mode, DMA interrupt is adopted, and if use DMA mode DMA interface needs to be initialized.
*
* Arguments  :   __u32 work_mode : TP_MODE_TOUCH or TP_MODE_ADC
*
* Returns    :     EBSP_TRUE = successed;   EBSP_FALSE = failed
*
* Notes      :     none
*
**********************************************************************************************************************
*/
__s32 BSP_TP_Set_Mode(__u32 mode)
{
	if (tp_info.used)
	{
		__wrn("TP already on use,can not change mode!please use release and try again!\n");
		return EBSP_FALSE;
	}
	eLIBs_printf(" BSP_TP_Set_Mode mode : %u \n", mode);
	if (mode == TP_MODE_TOUCH)
	{
		s_tp_mode = TP_MODE_TOUCH;
		return EBSP_TRUE;
	}
	else if (mode == TP_MODE_ADC)
	{
		s_tp_mode = TP_MODE_ADC;
		return EBSP_TRUE;
	}
	else
	{
		__wrn("mode set eror,no this mode!");
		return EBSP_FALSE;
	}
}
/*
**********************************************************************************************************************
*                                               BSP_TP_Get_Mode
*
* Description:   Get TP work on TP mode or ADC mode.
*
* Arguments  :
*
* Returns    :     TP_MODE_TOUCH or TP_MODE_ADC
*
* Notes      :     none
*
**********************************************************************************************************************
*/
__u32 BSP_TP_Get_Mode(void)
{
	return s_tp_mode;
}
/*
**********************************************************************************************************************
*                                               BSP_TP_Set_Mode
*
* Description:   set TP ADC work on adc mode or dma mode.
*
* Arguments  :   __u32 work_mode : TP_ADC_USE_INT or TP_ADC_USE_DMA
*
* Returns    :     EBSP_TRUE = successed;   EBSP_FALSE = failed
*
* Notes      :     none
*
**********************************************************************************************************************
*/
__s32 BSP_TP_Set_ADC_Mode(__u32 mode)
{
	if (tp_info.used)
	{
		__wrn("TP already on use,can not change mode!please use release and try again!\n");
		return EBSP_FALSE;
	}
	if (mode == TP_ADC_USE_INT)
	{
		s_tp_adc_mode = TP_ADC_USE_INT;
		return EBSP_TRUE;
	}
	else if (mode == TP_ADC_USE_DMA)
	{
		s_tp_adc_mode = TP_ADC_USE_DMA;
		return EBSP_TRUE;
	}
	else
	{
		__wrn("mode set eror,no this mode!");
		return EBSP_FALSE;
	}
}
/*
**********************************************************************************************************************
*                                               BSP_TP_Get_Mode
*
* Description:   get TPADC work on IRQ mode or DMA mode.
*
* Arguments  :
*
* Returns    :     TP_ADC_USE_INT or TP_ADC_USE_DMA
*
* Notes      :     none
*
**********************************************************************************************************************
*/
__u32 BSP_TP_Get_ADC_Mode(void)
{
	return s_tp_adc_mode;
}

/*
**********************************************************************************************************************
*                                               BSP_TP_Get_ADC_Data
*
* Description:   get data from FIFO register
*
* Arguments  :  __u32 *dataX : recive data buffer.
*				__u32 data_count : recive data buffer len.
*
* Returns    :     EBSP_TRUE
*
* Notes      :     none
*
**********************************************************************************************************************
*/
__s32 BSP_TP_Get_ADC_Data(__u32 *dataX, __u32 data_count)
{
	__u32 i = 0;
	__u32 base_addr = tp_info.base_addr;
	for (i = 0; i < data_count; i++)
	{
		dataX[i] = aw_tp_read_data(base_addr); /* 获取数值 */
	}
	return EBSP_TRUE;
}
