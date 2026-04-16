/*
*********************************************************************************************************
*                                                           eBase
*                                           the Abstract of Hardware
*
*                                   (c) Copyright 2006-2010, AW China
*                                                   All Rights Reserved
*
* File        :  lradc_private.c
* Date        :  2011-01-25
* Author      :  Victor
* Version     :  v1.00
* Description:
*                                   Operation for LRADC module,aw1619
* History     :
*      <author>          <time>             <version >          <desc>
*       Victor         2011-01-25              1.0           create this file
*********************************************************************************************************
*/
#include "lradc_private.h"


/*
****************************************************************************************************
*
*  FunctionName:           aw_lradck_init
*
*  Description:
*               使能lradc模块，配置通道，采样率，电压B值。sample hold enable默认开启。
*           对lradc的控制寄存器配置。
*
*  Parameters:
*       channel  :  输出的通路，1：1路ADC0；2：两路，ADC0和ADC1.注意1619只能使用ADC0，ADC1不可用。
*       sample   :  采样率的选择，4个等级 1:250Hz,2:125Hz,3:63Hz, 4: 32Hz，默认值为63hz,即16ms。
*       voltageB :  电压B的选择， 4个等级 1：1.6v， 2: 1.7v，3: 1.8v，4：1.9v，默认值为1.8v。
*       base_addr:  寄存器基地址
*
*  Return value:
*       无。
*  Notes:
*
****************************************************************************************************
*/
void aw_lradck_init(__u32 channel, __u32 sample, __u32 voltageB, __u32 base_addr)
{
	__u32 tmp_reg;

	aw_lradck_start(base_addr);//enable LRADC module

	tmp_reg = readl(LRADC_CTRL_REG + base_addr);

	if( LRADCK_CHAN_NUM == channel )
	{
		tmp_reg &= ~LRADCK_CHAN_MASK;
		tmp_reg |= LRADCK_ADC0_CHAN_MASK;//default is ADC0
		MSG_WRN("adc0 available only!\n");
	}
	else
	{
		tmp_reg &= ~LRADCK_CHAN_MASK;
		tmp_reg |= LRADCK_ADC0_CHAN_MASK;//default is ADC0
	}

	//clear sample rate & voltage B
	tmp_reg &= ~(LRADCK_LEVELB_MASK|LRADCK_SAMPLE_MASK);

	switch(voltageB)
	{
		case KEYC_LEVELB_1_6V:
			tmp_reg |= LRADCK_LEVELB_1_6V;
			break;
		case KEYC_LEVELB_1_7V:
			tmp_reg |= LRADCK_LEVELB_1_7V;
			break;
		case KEYC_LEVELB_1_8V:
			tmp_reg |= LRADCK_LEVELB_1_8V;
			break;
		case KEYC_LEVELB_1_9V:
			tmp_reg |= LRADCK_LEVELB_1_9V;
			break;
		default:
			MSG_WRN("level B votage para error,set default value!\n");
			tmp_reg |= LRADCK_LEVELB_DEFALUT;
			break;
	}

	switch(sample)
	{
		case KEYC_SMAPLE_250HZ:
			tmp_reg |= LRADCK_SAMPLE_250HZ;
			break;
		case KEYC_SMAPLE_125HZ:
			tmp_reg |= LRADCK_SAMPLE_125HZ;
			break;
		case KEYC_SMAPLE_63HZ:
			tmp_reg |= LRADCK_SAMPLE_63HZ;
			break;
		case KEYC_SMAPLE_32HZ:
			tmp_reg |= LRADCK_SAMPLE_32HZ;
			break;
		default:
			MSG_WRN("sample para error,set default value!\n");
			tmp_reg |= LRADCK_SAMPLE_DEFAULT;
			break;
	}

	/* new feature-1. disable holdkey function: 0-enable,1-disable */
	tmp_reg |= LRADCK_HOLDKEY_EN;
	/* new feature-2. set key mode: normal mode */
	tmp_reg &= ~LRADCK_KEYMODE_MASK;
	tmp_reg |= LRADCK_NORMAL_MODE;
	/* new feature-3. set first adc conversion delay 0 sample */
	tmp_reg &= ~LRADCK_DEBOUNCE_TIME;

	writel(tmp_reg, LRADC_CTRL_REG + base_addr);
	return;
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_lradck_start
*
*  Description:
*                关闭lradc模块。
*
*  Parameters:
*       base_addr  :  寄存器基地址
*
*  Return value:
*            无。
*  Notes:
*
****************************************************************************************************
*/
void aw_lradck_exit(__u32 base_addr)
{
	aw_lradck_stop(base_addr);
	return;
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_lradck_start
*
*  Description:
*                使能lradc模块。
*
*  Parameters:
*       base_addr  :  寄存器基地址
*
*  Return value:
*            无。
*  Notes:
*
****************************************************************************************************
*/
void aw_lradck_start(__u32 base_addr)
{
	__u32 tmp_reg;

	tmp_reg = readl(LRADC_CTRL_REG + base_addr);

	tmp_reg |= LRADCK_MOD_EN;

	writel(tmp_reg, LRADC_CTRL_REG + base_addr);
	return;
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_lradck_stop
*
*  Description:
*                关闭lradc模块。
*
*  Parameters:
*       base_addr  :  寄存器基地址
*
*  Return value:
*            无。
*  Notes:
*
****************************************************************************************************
*/
void aw_lradck_stop(__u32 base_addr)
{
	__u32 tmp_reg;

	tmp_reg = readl(LRADC_CTRL_REG + base_addr);

	tmp_reg &= ~LRADCK_MOD_EN;

	writel(tmp_reg, LRADC_CTRL_REG + base_addr);
	return;
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_lradck_enable_INT
*
*  Description:
*                关闭对应中断的类型。
*
*  Parameters:
*       irq_type   :  中断类型
*       base_addr  :  寄存器基地址
*
*  Return value:
*            无。
*  Notes:
*
****************************************************************************************************
*/
void aw_lradck_enable_INT(__u32 irq_type, __u32 base_addr)
{
	__u32 tmp_reg;

	tmp_reg = readl(LRADC_INTCTRL_REG + base_addr);

	tmp_reg |= irq_type;

	writel(tmp_reg, LRADC_INTCTRL_REG + base_addr);
	return;
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_lradck_disable_INT
*
*  Description:
*                开启对应中断的类型。
*
*  Parameters:
*       irq_type   :  中断类型
*       base_addr  :  寄存器基地址
*
*  Return value:
*            无。
*  Notes:
*
****************************************************************************************************
*/
void aw_lradck_disable_INT(__u32 irq_type, __u32 base_addr)
{
	__u32 tmp_reg;

	tmp_reg = readl(LRADC_INTCTRL_REG + base_addr);

	tmp_reg &= ~irq_type;

	writel(tmp_reg, LRADC_INTCTRL_REG + base_addr);
	return;
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_lradck_query_INT
*
*  Description:
*                此函数其查询中断类型，并没有对pending位清零。
*            此函数一般跟aw_lradck_clear_pending()函数配合使用。
*
*  Parameters:
*       base_addr  :  寄存器基地址
*
*  Return value:
*            返回中断号，即什么中断类型，比如first IRQ，second IRQ，DATA IRQ或者last IRQ。
*  Notes:
*
****************************************************************************************************
*/
__u32 aw_lradck_query_INT(__u32 base_addr)
{
	__u32 tmp_reg;

	tmp_reg = readl(LRADC_INTSTAT_REG + base_addr);

	return (tmp_reg & LRADCK_PENDING_MASK);
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_lradck_clear_pending
*
*  Description:
*                 写1清0，清除中断的pending，
*           此函数一般跟aw_lradck_query_INT函数配合使用。
*  Parameters:
*       pending_bit:  需要清除的pending位
*       base_addr  :  寄存器基地址
*
*  Return value:
*                无
*  Notes:
*
****************************************************************************************************
*/
void aw_lradck_clear_pending(__u32 pending_bit, __u32 base_addr)
{
	__u32 tmp_reg;

	tmp_reg = readl(LRADC_INTSTAT_REG + base_addr);

	tmp_reg &= ~LRADCK_PENDING_MASK;

	tmp_reg |= pending_bit;//write 1 to clear 0

	writel(tmp_reg, LRADC_INTSTAT_REG + base_addr);
	return;
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_lradck_read_data0
*
*  Description:
*               读取6bit的数据，为采样数据。精度0-64级，读数据寄存器0。
*
*  Parameters:
*       base_addr:  寄存器基地址
*
*  Return value:
*                采样数据值。
*  Notes:
*
****************************************************************************************************
*/
__u32 aw_lradck_read_data0(__u32 base_addr)
{
	return (readl(LRADC_DATA0_REG + base_addr)&LRADCK_DATA_MASK);
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_lradck_read_data1
*
*  Description:
*               读取6bit的数据，为采样数据。精度0-64级，读数据寄存器1。
*
*  Parameters:
*       base_addr:  寄存器基地址
*
*  Return value:
*                采样数据值。
*  Notes:
*
****************************************************************************************************
*/
__u32 aw_lradck_read_data1(__u32 base_addr)
{
	return (readl(LRADC_DATA1_REG + base_addr)&LRADCK_DATA_MASK);
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_lradck_is_keydown_on
*
*  Description:
*               first key down中断是否开启了，
*
*  Parameters:
*       base_addr:  寄存器基地址
*
*  Return value:
*                1: 表示开启了；0:表示关闭了。
*  Notes:
*
****************************************************************************************************
*/
__u32 aw_lradck_is_keydown_on(__u32 base_addr)
{
	__u32 reg_val = readl(LRADC_INTCTRL_REG + base_addr);
	reg_val &= LRADCK0_FST_IRQ_EN;

	return (reg_val>>1);
}

