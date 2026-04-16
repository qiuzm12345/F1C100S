/*
*********************************************************************************************************
*                                                     eBase
*                                           the Abstract of Hardware
*
*                                   (c) Copyright 2006-2010, holigun China
*                                              All Rights Reserved
*
* File        :  tp_private.h
* Date        :  2010-12-20
* Author      :  Victor
* Version     :  v1.00
* Description:
*                                   Operation for TP module,aw1620
* History     :
*      <author>          <time>             <version >          <desc>
*       Victor         2010-12-20            1.0           create this file
*********************************************************************************************************
*/
#include "tp_private.h"

/* 设置tp的四种模式之一,mode : 0,1,2,3 */
void aw_tp_set_work_mode(__u32 base_addr, __u32 mode)
{
	__u32 reg_val = readl(base_addr + TP_REG_PMCTRL);
	mode &= TP_MODE_SELECT_MASK;
	reg_val &= ~(TP_MODE_SELECT_MASK);

	if (mode == TP_MODE_DUAL)
	{
		reg_val |= TP_DUAL_POINT_EN;
	}
	else if (mode & TP_MODE_Z1Z2) /* pressure measurement */
	{
		reg_val |= (TP_DUAL_POINT_EN | TP_PR_MM_EN);
	}

	reg_val |= mode;
	writel(reg_val, base_addr + TP_REG_PMCTRL);
}

/* 根据tp的不同模式，设置fifo的触发深度应该不同,fifo_depth: 1-32 */
void aw_tp_set_fifo_depth(__u32 base_addr, __u32 fifo_depth)
{
	__u32 reg_val = readl(base_addr + TP_REG_INT_FIFOC);
	fifo_depth &= 0x1f; //mask
	reg_val &= ~(TP_FIFO_LEVEL_MASK);
	reg_val |= ((fifo_depth - 1) << 8);
	writel(reg_val, base_addr + TP_REG_INT_FIFOC);
}

void aw_tp_flush_fifo(__u32 base_addr)
{
	__u32 reg_val = readl(base_addr + TP_REG_INT_FIFOC);
	reg_val |= TP_FLUSH_FIFO_FLAG;
	writel(reg_val, base_addr + TP_REG_INT_FIFOC);
}

/*  0:disable ; 1:enable */
void aw_tp_module_onoff(__u32 base_addr, __u32 on_off)
{
	__u32 reg_val = readl(base_addr + TP_REG_CTRL1);
	on_off &= 0x1;
	reg_val &= ~(TP_MODULE_EN);
	reg_val |= (on_off << TP_MODULE_EN_BIT_POS);
	writel(reg_val, base_addr + TP_REG_CTRL1);
}

/* 设置采样频率 */
void aw_tp_set_sample_rate(__u32 base_addr, __u32 sample_rate)
{
	__u32 reg_val = readl(base_addr + TP_REG_CTRL);
	sample_rate &= TP_SF_DIV_MASK; //mask
	reg_val &= ~(TP_SF_DIV_MASK);
	reg_val |= sample_rate;
	writel(reg_val, base_addr + TP_REG_CTRL);
}

/* range from 8us,16us,...512us,1ms */
void aw_tp_set_tacq(__u32 base_addr, __u32 tacq)
{
	__u32 reg_val = readl(base_addr + TP_REG_CTRL);

	tacq &= TP_TACQ_MASK; //mask
	reg_val &= ~(TP_TACQ_MASK);
	reg_val |= tacq;
	writel(reg_val, base_addr + TP_REG_CTRL);
}

void aw_tp_set_tc(__u32 base_addr, __u32 tc)
{
	__u32 reg_val = readl(base_addr + TP_REG_CTRL);
	tc &= TP_DR_SEL_MASK;
	reg_val &= ~(TP_DR_SEL_MASK);
	reg_val |= tc;
	writel(reg_val, base_addr + TP_REG_CTRL);
}

/* range from 00x-0xf */
void aw_tp_set_sensitivity(__u32 base_addr, __u32 sensitivity)
{
	__u32 reg_val = readl(base_addr + TP_REG_PMCTRL);
	sensitivity &= 0xf;
	reg_val &= ~TP_SENSITIVITY_MASK;
	reg_val |= (sensitivity << TP_SENSITIVITY_BIT_POS);
	writel(reg_val, base_addr + TP_REG_PMCTRL);
}

void aw_tp_pressure_detect_onoff(__u32 base_addr, __u32 on_off)
{
	__u32 reg_val = readl(base_addr + TP_REG_PMCTRL);
	on_off &= 0x1;
	reg_val &= ~TP_PR_MM_EN;
	reg_val |= (on_off << TP_PR_MM_EN_BIT_POS);
	writel(reg_val, base_addr + TP_REG_PMCTRL);
}

void aw_tp_set_pressure_threshold(__u32 base_addr, __u32 threshold)
{
	__u32 reg_val = readl(base_addr + TP_REG_PMCTRL);
	threshold &= TP_PR_MM_THRESHOLD_MASK;
	reg_val &= ~(TP_PR_MM_THRESHOLD_MASK << TP_PR_MM_THRESHOLD_BIT_POS);
	reg_val |= (threshold << TP_PR_MM_THRESHOLD_BIT_POS);
	writel(reg_val, base_addr + TP_REG_PMCTRL);
}

void aw_tp_set_pressure_current(__u32 base_addr, __u32 p_current)
{
	__u32 reg_val = readl(base_addr + TP_REG_PMCTRL);
	p_current &= TP_PR_MM_CC_MASK;
	reg_val &= ~(TP_PR_MM_CC_MASK << TP_PR_MM_CC_BIT_POS);
	reg_val |= (p_current << TP_PR_MM_CC_BIT_POS);
	writel(reg_val, base_addr + TP_REG_PMCTRL);
}

__u32 aw_tp_read_data(__u32 base_addr)
{
	return (TP_DATA_MASK & readl(base_addr + TP_REG_DATA));
}

void aw_tp_enable_irq(__u32 base_addr, __u32 irq_type)
{
	__u32 reg_val = readl(base_addr + TP_REG_INT_FIFOC);
	reg_val |= irq_type;
	writel(reg_val, base_addr + TP_REG_INT_FIFOC);
}

void aw_tp_disable_irq(__u32 base_addr, __u32 irq_type)
{
	__u32 reg_val = readl(base_addr + TP_REG_INT_FIFOC);
	reg_val &= ~irq_type;
	writel(reg_val, base_addr + TP_REG_INT_FIFOC);
}

/* interrupt & fifo status register */
__u32 aw_tp_qry_irq_pending(__u32 base_addr)
{
	return (TP_IRQ_PENDING_MASK & readl(base_addr + TP_REG_INT_FIFOS));
}

/* interrupt & fifo status register */
void aw_tp_clr_irq_pending(__u32 base_addr, __u32 pending_bit)
{
	__u32 reg_val = readl(base_addr + TP_REG_INT_FIFOS);
	reg_val |= pending_bit;
	writel(reg_val, base_addr + TP_REG_INT_FIFOS);
}

void aw_tp_set_calibration(__u32 base_addr)
{
	__u32 reg_val = readl(base_addr + TP_REG_CTRL1);
	// reg_val |= (TP_CALIBRATE_EN|TP_FORCE_CAL_EN);
	reg_val |= TP_CALIBRATE_EN;
	writel(reg_val, base_addr + TP_REG_CTRL1);
}

void aw_tp_set_fstdlytime(__u32 base_addr, __u32 delay_ms)
{
	__u32 reg_val = readl(base_addr + TP_REG_CTRL);
	delay_ms &= TP_FST_DLY_MASK;
	reg_val &= ~TP_FST_DLY_MASK;
	reg_val |= delay_ms;
	writel(reg_val, base_addr + TP_REG_CTRL);
}

void aw_tp_set_src_divider(__u32 base_addr, __u32 div)
{
	__u32 reg_val = readl(base_addr + TP_REG_CTRL);
	//select 24M clock
	reg_val &= ~TP_CLK_SRC_MASK;
	reg_val &= ~TP_ADC_CLK_DIV_MASK;
	reg_val |= (div | TP_HOSC_SRC);
	writel(reg_val, base_addr + TP_REG_CTRL);
}

void aw_tp_io_config(__u32 base_addr)
{
	__u32 reg_val = readl(base_addr + TP_IO_CONFIG);
	reg_val &= ~(0x2U << 0 | 0x2U << 4 | 0x2U << 8 | 0x2U << 12);
	reg_val |= (0x2U << 0 | 0x2U << 4 | 0x2U << 8 | 0x2U << 12);
	writel(reg_val, base_addr + TP_IO_CONFIG);
}

void aw_tpadc_select_channel(__u32 base_addr, __u32 channel)
{
	u32 reg_vale;
	u16 tp_io_config = 0;
	u16 tp_adc_config = 0;
	u16 tp_io_mask = 0;
	__u32 ioremap;

	if ((TP_X1 & channel) == TP_X1)
	{
		tp_io_config |= TP_X1;
		tp_io_mask |= TP_X1_MASK;
		tp_adc_config |= TP_CHAN0_SELECT;
		eLIBs_printf("config io tpx1\n");
	}
	if ((TP_X2 & channel) == TP_X2)
	{
		tp_io_config |= TP_X2;
		tp_io_mask |= TP_X2_MASK;
		tp_adc_config |= TP_CHAN1_SELECT;
		eLIBs_printf("config io tpx2\n");
	}
	if ((TP_Y1 & channel) == TP_Y1)
	{
		tp_io_config |= TP_Y1;
		tp_io_mask |= TP_Y1_MASK;
		tp_adc_config |= TP_CHAN2_SELECT;
		eLIBs_printf("config io tpy1\n");
	}
	if ((TP_Y2 & channel) == TP_Y2)
	{
		tp_io_config |= TP_Y2;
		tp_io_mask |= TP_Y2_MASK;
		tp_adc_config |= TP_CHAN3_SELECT;
		eLIBs_printf("config io tpy2\n");
	}
	//Write configuration register 1
	reg_vale = readl(base_addr + TP_REG_CTRL1);
	reg_vale &= ~TP_ADC_CHAN_MASK;
	reg_vale |= tp_adc_config;
	writel(reg_vale, base_addr + TP_REG_CTRL1);
	eLIBs_printf("tp_adc_config=%08x \n", tp_adc_config);
	eLIBs_printf("reg_vale=%08x \n", reg_vale);

	//Configure IO register
	ioremap = (__u32)OSAL_io_remap(TP_REG_IO_ADDR, 1024);
	reg_vale = readl(ioremap + TP_REG_IOCONFIG); //
	//__wrn("tp_io_config1 is 0x%x\n",reg_vale);
	reg_vale &= ~tp_io_mask;
	reg_vale |= tp_io_config;
	writel(reg_vale, ioremap + TP_REG_IOCONFIG);
	eLIBs_printf("tp_io_config=%08x \n", tp_io_config);
	eLIBs_printf("reg_vale=%08x \n", reg_vale);
}

//select tp mode: touch pad or adc
void aw_tp_select_mode(__u32 base_addr, __u32 mode)
{
	u32 reg_vale;
	reg_vale = readl(base_addr + TP_REG_CTRL1);
	reg_vale &= ~TP_MODE__MASK;
	if (mode == TP_MODE_TOUCH)
	{
		reg_vale |= TP_MODE_SELECT_TP;
	}
	else
	{
		eLIBs_printf("selected adc mode!\n");
		reg_vale |= TP_MODE_SELECT_ADC;
	}
	writel(reg_vale, base_addr + TP_REG_CTRL1);
}
