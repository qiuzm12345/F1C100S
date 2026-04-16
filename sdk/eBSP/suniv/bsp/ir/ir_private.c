/*
*********************************************************************************************************
*                                                           eBase
*                                           the Abstract of Hardware
*
*                                   (c) Copyright 2006-2010, holigun China
*                                                   All Rights Reserved
*
* File        :  ir_private.c
* Date        :  2011-02-15
* Author      :  Victor
* Version     :  v1.00
* Description:
*                   Operation for IR module,aw1619
*                   仅仅涉及IR remote control
* History     :
*      <author>          <time>             <version >          <desc>
*       Victor         2011-02-15              1.0           create this file
*
*********************************************************************************************************
*/
#include "ir_private.h"






/*
****************************************************************************************************
*
*  FunctionName:           aw_cir_init
*
*  Description:
*                1. set CIR mode
*                2. invert input signal
*                3. set idle threshold, noise threshold and sample clock
*                4. clear all rx interrupt pending bit
*                5. trigger level = FIFO_SIZE/2
*                6. enable ir and rx block.
*
*  Parameters:
*       filter    :  滤波参数
*       idle      :
*       sample    :  采样的时间
*       base_addr :  ir模块的基地址
*
*  Return value:
*            无。
*  Notes:
*           这里并没有开启ir模块的接收中断。
****************************************************************************************************
*/
void   aw_cir_init(__u32 filter, __u32 idle, __u32 sample, __u32 base_addr)
{
	__u32  reg_val = 0;

	/* 1-control register: enable ir module and rx block */
	reg_val = readl(base_addr + IR_REG_o_CTRL);
	reg_val |=  (IR_CTRL_RXEN | IR_CTRL_GEN);
	writel(reg_val, base_addr + IR_REG_o_CTRL);

	/* 2-control register: set CIR mode */
	reg_val = readl(base_addr + IR_REG_o_CTRL);
	reg_val &= ~(IR_CTRL_MODE_MASK);
	reg_val |= (IR_CIR_MODE);
	writel(reg_val, base_addr + IR_REG_o_CTRL);


	/* 3-receiver configure register: invert input signal */
	reg_val = readl(base_addr + IR_REG_o_RXCTL);
	reg_val |= IR_RXCTL_RPPI;//invert polarity
	writel(reg_val, base_addr + IR_REG_o_RXCTL);

	/* 4- receiver status register: clear all rx interrupt pending bit,write 1 clear 0. */
	reg_val = readl(base_addr + IR_REG_o_RXSTA);
	reg_val |= IR_RXSTA_ALL_MASK;
	writel(reg_val, base_addr + IR_REG_o_RXSTA);


	/* 5-receiver interrupt control register: trigger level = FIFO_SIZE/2 */
	reg_val = readl(base_addr + IR_REG_o_RXINT);
	reg_val &= ~IR_RXINT_RAL_MASK;
	reg_val |= IR_RXINT_RAL_MIDDLE_LEVEL;
	writel(reg_val, base_addr + IR_REG_o_RXINT);

	writel(0x140543, base_addr + IR_REG_o_CONFIG);

	return;
}

/*
****************************************************************************************************
*
*  FunctionName:    aw_cir_exit
*
*  Description:
*              disable ir moudle and rx block.
*
*  Parameters:
*     base_addr  :  ir模块的基地址
*
*  Return value:
*           无。
*  Notes:
*
****************************************************************************************************
*/
void aw_cir_exit(__u32 base_addr)
{
	__u32 reg_val;

	reg_val = readl(base_addr + IR_REG_o_CTRL);
	reg_val &= ~(IR_CTRL_RXEN | IR_CTRL_GEN);
	writel(reg_val, base_addr + IR_REG_o_CTRL);

	return;
}

/*
****************************************************************************************************
*
*  FunctionName:    aw_cir_read_data
*
*  Description:
*              get data from rxFIFO
*
*  Parameters:
*     base_addr  :  ir模块的基地址
*
*  Return value:
*           返回采样值，一个字节。
*  Notes:
*         调用频繁，只在一处用，所以用内联。
****************************************************************************************************
*/
__u8 aw_cir_read_data(__u32 base_addr)
{
	return (__u8)(readl(base_addr + IR_REG_o_RXFIFO));
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_cir_qry_rxINT_status
*
*  Description:
*              查询中断pending bit
*
*  Parameters:
*     base_addr  :  ir模块的基地址
*
*  Return value:
*           返回中断pending bit。
*  Notes:
*
****************************************************************************************************
*/
__u32 aw_cir_qry_rxINT_status(__u32 base_addr)
{
	return readl(base_addr + IR_REG_o_RXSTA);
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_cir_clr_rxINT_status
*
*  Description:
*              清除中断pending bit
*              clear interrupt pending bit,write 1 to clear 0.
*  Parameters:
*    pending_bit :  要清掉的中断pending bit
*     base_addr  :  ir模块的基地址
*
*  Return value:
*            无。
*  Notes:
*         调用频繁
****************************************************************************************************
*/
void aw_cir_clr_rxINT_status(__u32 pending_bit, __u32 base_addr)
{
	__u32 reg_val = readl(base_addr + IR_REG_o_RXSTA);

	reg_val &= ~IR_RXSTA_ALL_MASK;
	reg_val |= (pending_bit&IR_RXSTA_ALL_MASK);
	writel(reg_val, base_addr + IR_REG_o_RXSTA);

	return;
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_cir_get_rxfifo_cnt
*
*  Description:
*              查询接收fifo的数据数目
*
*  Parameters:
*     base_addr  :  ir模块的基地址
*
*  Return value:
*           返回接收fifo的数据数目。
*  Notes:
*
****************************************************************************************************
*/
__u32 aw_cir_get_rxfifo_cnt(__u32 base_addr)
{
  return (aw_cir_qry_rxINT_status(base_addr)&IR_RXSTA_RAC) >> 8;
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_cir_enable_rxINT
*
*  Description:
*              开启接收中断类型。
*              mainly use three types of interrupts:1.overflow,2.available,3.packet end.
*  Parameters:
*       irq_type :  中断类型，IR_RXINT_ROI_EN, IR_RXINT_RPEI_EN, IR_RXINT_RAI_EN
*     base_addr  :  ir模块的基地址
*
*  Return value:
*            无。
*  Notes:
*
****************************************************************************************************
*/
void aw_cir_enable_rxINT(__u32 irq_type, __u32 base_addr)
{
	__u32 reg_val = readl(base_addr + IR_REG_o_RXINT);

	reg_val &= ~IR_RXINT_ALL_EN;
	reg_val |= (irq_type&IR_RXINT_ALL_EN);
	writel(reg_val, base_addr + IR_REG_o_RXINT);

	return;
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_cir_disable_rxINT
*
*  Description:
*               关闭接收中断类型。
*             mainly use three types of interrupts:1.overflow,2.available,3.packet end.
*  Parameters:
*       irq_type :  中断类型，IR_RXINT_ROI_EN, IR_RXINT_RPEI_EN, IR_RXINT_RAI_EN
*     base_addr  :  ir模块的基地址
*
*  Return value:
*            无。
*  Notes:
*
****************************************************************************************************
*/
void aw_cir_disable_rxINT(__u32 irq_type, __u32 base_addr)
{
	__u32 reg_val = readl(base_addr + IR_REG_o_RXINT);



	irq_type  &= IR_RXINT_ALL_EN;
	reg_val &= ~(irq_type&IR_RXINT_ALL_EN);
	writel(reg_val, base_addr + IR_REG_o_RXINT);

	return;
}

