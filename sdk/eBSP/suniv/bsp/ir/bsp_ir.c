/*
*********************************************************************************************************
*                                                      eBase
*                                           the Abstract of Hardware
*
*                                   (c) Copyright 2006-2010, holigun China
*                                                   All Rights Reserved
*
* File        :  ir_private.c
* Date        :  2011-02-15
* Author      :  victor
* Version     :  v1.00
* Description :
*                   Operation for IR module,aw1619
*
* History     :
*      <author>          <time>             <version >          <desc>
*       victor         2011-02-15              1.0           create this file
*
*********************************************************************************************************
*/
#include "ir_i.h"
#include "ir_debug.h"
//#include <string.h>


//ir key process
static __ir_key_info_t g_IrKey;
//ir remote control receive data buffer
static aw_ir_buffer_t ir_rawbuf;

#if IR_DEBUG_LEVEL
static __ir_reg_t *g_pIR;
#endif

/*
****************************************************************************************************
*
*  FunctionName:     aw_ir_reset_rawbuffer
*
*  Description:
*              复位接收buffer，把计数器置0；
*  Parameters:
*              无。
*  Return value:
*              无。
*  Notes:
*
****************************************************************************************************
*/
static void aw_ir_reset_rawbuffer(void)
{
	ir_rawbuf.len = 0;
	return;
}

/*
****************************************************************************************************
*
*  FunctionName:     aw_ir_print_buffer
*
*  Description:
*              打印buffer的采样数据。
*  Parameters:
*              无。
*  Return value:
*              无。
*  Notes:
*
****************************************************************************************************
*/
static void aw_ir_print_buffer(void)
{
	__u32 i = 0;
	for(i = 0; i < ir_rawbuf.len; i++)
	{
		IR_DBG("data[%d] = %d \n", i, ir_rawbuf.buf[i]);
	}
	return;
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_ir_write_rawbuffer
*
*  Description:
*               写入buffer，如果满了输出出错信息。
*  Parameters:
*          data: 写入的数据。
*
*  Return value:
*           无。
*  Notes:
*
****************************************************************************************************
*/
static void aw_ir_write_rawbuffer(__u8 data)
{
	if(ir_rawbuf.len < IR_RAW_BUF_SIZE)
	{
		ir_rawbuf.buf[ir_rawbuf.len++] = data;
	}
	else
	{
		MSG_WRN("IR Rx Buffer Full!!\n");
	}
	return;
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_ir_read_rawbuffer
*
*  Description:
*               从buffer里读出数据。
*  Parameters:
*          无。
*
*  Return value:
*          如果buffer有数据 返回buffer的数据；如果buffer没有数据
*  Notes:
*           暂时不用，所以注释掉。
****************************************************************************************************
*/
/*
static __u8 aw_ir_read_rawbuffer(void)
{
	__u8 data = 0x00;

	if(ir_rawbuf.len > 0)
	{
		data = ir_rawbuf.buf[--ir_rawbuf.len];
	}

	return data;
}*/

/*
****************************************************************************************************
*
*  FunctionName:       aw_ir_rawbuffer_empty
*
*  Description:
*              buffer是否为空。
*  Parameters:
*               无。
*
*  Return value:
*               如果buffer为空返回EBSP_TRUE,如果buffer不为空返回EBSP_FALSE.
*  Notes:
*            暂时不用，所以注释掉。
****************************************************************************************************
*/
/*
static __s32 aw_ir_rawbuffer_empty(void)
{
	if(ir_rawbuf.len == 0)
	{
		return EBSP_TRUE;
	}
	else
	{
		return EBSP_FALSE;
	}
}*/

/*
****************************************************************************************************
*
*  FunctionName:       aw_ir_rawbuffer_full
*
*  Description:
*              buffer是否满。
*  Parameters:
*               无。
*
*  Return value:
*               如果buffer为满返回EBSP_TRUE,如果buffer不满返回EBSP_FALSE.
*  Notes:
*
****************************************************************************************************
*/
static __s32 aw_ir_rawbuffer_full(void)
{
	if(ir_rawbuf.len >= IR_RAW_BUF_SIZE)
	{
		return EBSP_TRUE;
	}
	else
	{
		return EBSP_FALSE;
	}
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_ir_key_keydown
*
*  Description:
*             发送按键抬起，按键值为扫描值，即原始值，需要在driver层转换为按键值。
*
*  Parameters:
*       ir_key      :   红外按键内部资源指针
*       key_value   :   按键值
*
*  Return value:
*            无。
*  Notes:
*
****************************************************************************************************
*/
static void aw_ir_key_keydown(__ir_key_info_t *ir_key, __u32 key_value)
{
	if(ir_key->key_down)
	{
		ir_key->key_down(key_value);
	}
	return;
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_ir_key_keyup
*
*  Description:
*             发送按键抬起，按键值为扫描值，即原始值，需要在driver层转换为按键值。
*
*  Parameters:
*       ir_key      :   红外按键内部资源指针
*       key_value   :  按键值
*
*  Return value:
*            无。
*  Notes:
*
****************************************************************************************************
*/
static  void  aw_ir_key_keyup(__ir_key_info_t *ir_key, __u32 key_value)
{
	ir_key->crt_value = 0xff;
	ir_key->pre_value = 0xff;
	if(ir_key->key_up)
	{
		ir_key->key_up(key_value);
	}

	return;
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_ir_set_gpio
*
*  Description:
*
*         设置ir模块的输出pin脚。
*
*  Parameters:
*       ctl    : 0：关闭；1：开启。
*
*  Return value:
*           无。
*  Notes:
*
****************************************************************************************************
*/
static __s32 aw_ir_set_gpio(__u32 ctl)
{
	__s32  ret;
	user_gpio_set_t  gpio_set[2];

	if(ctl == 0)
	{
		if(g_IrKey.hpin == NULL)
		{
			MSG_WRN("ir gpio is NULL!\n");
			return EBSP_FALSE;//immediately go out
		}
		OSAL_GPIO_Release(g_IrKey.hpin, 1);
	}
	else if(ctl == 1)
	{
		ret = OSAL_Script_FetchMainKey_GPIO_Data("ir_para", (void *)gpio_set, 1);
		if(!ret)
		{
			g_IrKey.hpin = OSAL_GPIO_Request(gpio_set, 1);
		}
		else
		{
			MSG_WRN("ir request gpio error \n");
			return EBSP_FALSE;
		}
	}

	return EBSP_TRUE;
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_ir_set_sysclk
*
*  Description:
*
*         设置IR模块的APB时钟。
*
*  Parameters:
*       ctl    : 0：关闭；1：开启。
*
*  Return value:
*           无。
*  Notes:
*
****************************************************************************************************
*/
static __s32 aw_ir_set_sysclk(__u32 ctl, __u32 div)
{
	__hdle hclk = NULL;

	if(ctl == 0)
	{
		if(g_IrKey.hclk_apb == NULL || g_IrKey.hclk_ir == NULL)
		{
			MSG_WRN("IR hclk is is NULL!\n");
			return EBSP_FALSE;
		}
	}
	else if(ctl == 1)
	{
		/* 1. ir apb clock */
		hclk = OSAL_CCMU_OpenMclk(CSP_CCM_MOD_CLK_APB_IR);
		if(hclk == NULL)
		{
			MSG_WRN("requset IR apb clock handle fail!\n");
			return EBSP_FALSE;
		}
		g_IrKey.hclk_apb = hclk;// for release
		OSAL_CCMU_MclkOnOff(g_IrKey.hclk_apb, 1);
		OSAL_CCMU_SetMclkSrc(hclk, CSP_CCM_SYS_CLK_APB); /* must set clock src */

		/* 2. ir module clock */
		hclk = OSAL_CCMU_OpenMclk(CSP_CCM_MOD_CLK_IR);
		if(hclk == NULL)
		{
			OSAL_CCMU_MclkOnOff(g_IrKey.hclk_apb, 0);/*close*/
			OSAL_CCMU_CloseMclk(g_IrKey.hclk_apb);
			MSG_WRN("requset IR module clock handle fail!\n");
			return EBSP_FALSE;
		}
		g_IrKey.hclk_ir = hclk;// for release
		OSAL_CCMU_SetMclkSrc(g_IrKey.hclk_ir, CSP_CCM_SYS_CLK_HOSC); /* must set clock src:24MHz */
		OSAL_CCMU_SetMclkDiv(g_IrKey.hclk_ir, div);/* (1-64) */
		OSAL_CCMU_MclkOnOff(g_IrKey.hclk_ir, 1);
		OSAL_CCMU_MclkReset(g_IrKey.hclk_ir, 0);
	}
	else
	{
		MSG_WRN("cmd = %d is undefined!\n", ctl);
		return EBSP_FALSE;
	}

	if(ctl == 0)
	{
		OSAL_CCMU_MclkOnOff(g_IrKey.hclk_apb, 0);/*close*/
		OSAL_CCMU_CloseMclk(g_IrKey.hclk_apb);

		OSAL_CCMU_MclkOnOff(g_IrKey.hclk_ir, 0);/*close*/
		OSAL_CCMU_CloseMclk(g_IrKey.hclk_ir);
		OSAL_CCMU_MclkReset(g_IrKey.hclk_ir, 1);
	}

	return EBSP_TRUE;
}

/*
****************************************************************************************************
*
*  FunctionName:       aw_ir_rawbuffer_full
*
*  Description:
*             红外按键中断处理函数。把接收到的采样数据放到buffer去，之后解码，
*           发送按键消息，起timer检测按键抬起，并检测是否为连按键。
*
*  Parameters:
*               无。
*
*  Return value:
*               正常返回EBSP_TRUE,不正常返回EBSP_FALSE.
*  Notes:
*
****************************************************************************************************
*/
static __s32 aw_ir_key_irq_handler(void *pArg)
{
	__u32 irq_no = 0;
	__u32 code   = 0; // user code + data
	__s32 valid  = 0;
	__u32 len    = 0; //data number in the rxFIFO
	__u32   i    = 0;

	__ir_key_info_t *ir_key = (__ir_key_info_t *)pArg;

	irq_no = aw_cir_qry_rxINT_status(ir_key->base_addr);

	if((irq_no&IR_RXSTA_REMOTE_CTL) == 0)
	{
		MSG_WRN("invalid interrupt = %d \n",irq_no);
		return EBSP_FALSE;
	}

	/*clear int flag*/
	aw_cir_clr_rxINT_status(irq_no, ir_key->base_addr);

	/*get data number in rxFIFO*/
	len =  aw_cir_get_rxfifo_cnt(ir_key->base_addr);

	if(ir_rawbuf.len == IR_RAW_BUF_SIZE)
	{
		for(i = 0; i < len; i++)
		{
			aw_cir_read_data(ir_key->base_addr);
		}
		aw_ir_reset_rawbuffer();
		return EBSP_FALSE;
	}

	/* Read FIFO */
	for(i = 0; i < len; i++)
	{
		if( EBSP_TRUE == aw_ir_rawbuffer_full())
		{
			MSG_WRN("Raw Buffer Full!!\n");
			break;
		}
		else
		{
			aw_ir_write_rawbuffer(aw_cir_read_data(ir_key->base_addr));
		}
	}

	if(irq_no & IR_RXSTA_RPE)         //数据结束标识
	{

#if IR_DECODE_DEBUG
		aw_ir_print_buffer();/* print buffer data */
#endif
		code  = ir_key->ir_data_decode(ir_rawbuf.buf, ir_rawbuf.len);
		aw_ir_reset_rawbuffer();
		if(IR_ERROR_CODE == code)
		{
			MSG_WRN("unknwon format ir remoter.\n");
			return EBSP_FALSE;
		}
		valid = ir_key->ir_code_valid(code, ir_key->user_code);//有效按键,repeat code为0
		if(ir_key->display_flag)
		{
			OSAL_printf("code value = %x\n", code);
		}

		if((valid == EBSP_TRUE) && (code != 0))//第一次按下
		{
			ir_key->crt_value = (code >> 16)&0xff;

			//几个按键交叉按时，发送之前的keyup
			if( (ir_key->pre_value != ir_key->crt_value)&&(ir_key->pre_value != 0xff) )
			{
				if(ir_key->key_up)
				{
					ir_key->key_up(ir_key->pre_value); // send keyup msg,previous key
				}
				IR_DBG("previous key up, key = %x \n", ir_key->pre_value);
				ir_key->pre_value = 0xff;
			}

			aw_ir_key_keydown(ir_key, ir_key->crt_value);//keydown
			ir_key->pre_value = ir_key->crt_value;//记录当前按键值
			ir_key->ignore_first = IR_IGNORE_FIRSTKEY_ON;//按键首次按下
			IR_DBG("1. key value = %d \n", ir_key->crt_value);
			/* 激活定时器检测按键抬起， */
			if(ir_key->hTimer)
			{
				OSAL_StartTimer(ir_key->hTimer);
			}
		}/* 如果为重复按键 */
		else if( (code == IR_REPEAT_CODE)&&(ir_key->pre_value == ir_key->crt_value)
					&&(ir_key->pre_value != 0xff) )
		{
			if(ir_key->ignore_first == IR_IGNORE_FIRSTKEY_ON )
			{
				ir_key->ignore_first = IR_IGNORE_FIRSTKEY_OFF;
				/* 激活定时器检测按键抬起，也可以修改expires后调用add_timer(); */
				if(ir_key->hTimer)
				{
					OSAL_StartTimer(ir_key->hTimer);
				}
				IR_DBG(" delay key up \n");
				return EBSP_TRUE;
			}

			aw_ir_key_keydown(ir_key, ir_key->crt_value);//keydown
			ir_key->pre_value = ir_key->crt_value;//记录当前按键值
			IR_DBG("2. key value = %d \n", ir_key->crt_value);
			/* 激活定时器检测按键抬起，也可以修改expires后调用add_timer(); */
			if(ir_key->hTimer)
			{
				OSAL_StartTimer(ir_key->hTimer);
			}
		}
	}

	if(irq_no & IR_RXSTA_ROI) // 出错
	{
		len =  aw_cir_get_rxfifo_cnt(ir_key->base_addr);
		for(i = 0; i < len; i++)
		{
			aw_cir_read_data(ir_key->base_addr);
		}
		aw_ir_reset_rawbuffer();
		return EBSP_FALSE;
	}

	return EBSP_TRUE;
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_ir_key_timer_do
*
*  Description:
*              按键抬起检测，及按键连续按下发送按键消息。
*
*  Parameters:
*       pArg   :  红外按键内部资源指针
*
*  Return value:
*            无。
*  Notes:
*
****************************************************************************************************
*/
static void aw_ir_key_timer_do(void *pArg)
{
	__ir_key_info_t *ir_key = (__ir_key_info_t *)pArg;
	ir_key = &g_IrKey;

	aw_ir_key_keyup(ir_key, ir_key->crt_value);
	ir_key->keyup_cnt  = 0;
	ir_key->repeat_key = IR_REPEAT_KEY_OFF;//repeat code flag
	IR_DBG("key up, key = %x \n", ir_key->crt_value);
	return;
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_ir_key_select_controller
*
*  Description:
*              选择红外遥控器的解码函数和校验解码是否正确函数。暂时支持NEC解码。
*
*  Parameters:
*       controller : 遥控器 1为NEC，2为RC5, 3为RC6，
*       pIrKey   :  外部按键资源，包含中断申请号，寄存器配置：采样率分频系数，滤波值，idle阈值等。
*
*  Return value:
*            成功返回EBSP_TRUE，失败返回EBSP_FALSE。
*  Notes:
*
****************************************************************************************************
*/
static __s32 aw_ir_key_select_controller(__u32 controller, __ir_key_info_t *pIrKey)
{
	__s32 ret = EBSP_FALSE;
	__u32 idle = NEC_IR_RXIDLE_VAL;
	__u32 filter = NEC_IR_RXFILT_VAL;
	__u32 src_div = NEC_IR_SRC_SAMPLE_DIV;
	__u32 mod_div = NEC_IR_MOD_SAMPLE_DIV;

	__msg("aw_ir_key_select_controller\n");

	switch(controller)
	{
		case NEC_REMOTE_CONTROLLER:
			MSG_DBG("NEC_REMOTE_CONTROLLER!\n");
			pIrKey->ir_code_valid  = ir_nec_code_valid;
			pIrKey->ir_data_decode = ir_nec_data_decode;
			idle = NEC_IR_RXIDLE_VAL;
			filter = NEC_IR_RXFILT_VAL;
			src_div = NEC_IR_SRC_SAMPLE_DIV;
			mod_div = NEC_IR_MOD_SAMPLE_DIV;
			ret = EBSP_TRUE;
			break;
		case RC5_REMOTE_CONTROLLER:
		case RC6_REMOTE_CONTROLLER:
		case RC7_REMOTE_CONTROLLER:
			MSG_DBG("RC5_REMOTE_CONTROLLER!\n");
			MSG_DBG("RC6_REMOTE_CONTROLLER!\n");
			MSG_DBG("RC7_REMOTE_CONTROLLER!\n");

			pIrKey->ir_code_valid  = ir_rc5_code_valid;
			pIrKey->ir_data_decode = ir_rc5_data_decode;
			ret = EBSP_TRUE;
			break;
		default:
			MSG_WRN("Not support this type of remote controller!\n");
			ret = EBSP_FALSE;
			return ret;
	}

	__msg("src_div = %d\n",src_div);
	//set clk
	ret = aw_ir_set_sysclk(1, src_div);/*3mhz*/
	//enable LRADC module
	aw_cir_init(filter, idle, mod_div, g_IrKey.base_addr);

	return ret;
}

/*
****************************************************************************************************
*
*  FunctionName:           BSP_IR_key_init
*
*  Description:
*               设置时钟，申请中断处理函数，没有做红外按键表的映射，直接在driver层做，这样更加灵活。
*           申请一个timer做按键抬起检测和连按键处理。
*
*  Parameters:
*       ioremap :  虚拟地址。
*       pIrKey   :  外部按键资源，包含中断申请号,
*
*  Return value:
*            成功返回EBSP_TRUE，失败返回EBSP_FALSE。
*  Notes:
*
****************************************************************************************************
*/
__s32 BSP_IR_key_init(__ir_key_setting_t *pIrKey)
{
	__u32 irq_enable = 0;
	__u32 pending_bit = 0;
	__u32 ioremap = 0;
	__s32 ret = EBSP_FALSE;
	EBSP_CPSR_REG cpu_sr;
	INIT_CRITICAL(cpu_sr);

	IR_DBG("Enter BSP_IR_key_init\n");

	memset(&g_IrKey, 0, sizeof(__ir_key_info_t));

	ioremap = (__u32)OSAL_io_remap(IR_REG_BASE_ADDR, 1024);

#if IR_DEBUG_LEVEL
	g_pIR = (__ir_reg_t *)ioremap;
#endif
	ENTER_CRITICAL(cpu_sr);
	g_IrKey.base_addr   = ioremap;
	g_IrKey.holdkey     = pIrKey->holdkey;  // ignore this;
	g_IrKey.user_code   = pIrKey->user_code;// user code or address code
	g_IrKey.key_down    = pIrKey->key_down;
	g_IrKey.key_up      = pIrKey->key_up;
	g_IrKey.rp_keytime  = pIrKey->rp_keytime;// periodly send keydwon msg when continuous press down key
	g_IrKey.keyup_times = pIrKey->keyup_times;
	EXIT_CRITICAL(cpu_sr);

	g_IrKey.crt_value = 0xff;
	g_IrKey.pre_value = 0xff;
	//set gpio
	ret = aw_ir_set_gpio(1);
	if(ret == -1)
	{
		MSG_WRN("ir set gpio error!\n");
		return EBSP_FALSE;
	}

	/*1. select remote controller for decoder and checker
	  2. set clock and sample divider for various remoter.*/

	ret = aw_ir_key_select_controller(pIrKey->remote_controller, &g_IrKey);
	if(ret == -1)
	{
		MSG_WRN("IR select controller error!\n");
		goto select_contler_err;
	}

	//register ISR
	ret = OSAL_RegISR(pIrKey->irq_no, pIrKey->irq_flags, aw_ir_key_irq_handler,
		&g_IrKey, sizeof(__ir_key_info_t), pIrKey->irq_prio);
	if(ret == -1)
	{
		MSG_WRN("ir request irq error!\n");
		goto select_contler_err;
	}
	OSAL_InterruptEnable(pIrKey->irq_no);

	//initial timer
	g_IrKey.hTimer = OSAL_CreateTimer(g_IrKey.rp_keytime, OSAL_TIMER_EVENT_TYPE_ONCE,
						aw_ir_key_timer_do, &g_IrKey);
	if(!g_IrKey.hTimer)
	{
		MSG_WRN("request timer error. it can run but no keyup msg!\n");
	}

	//clear interrupt pending bit,then enable IRQ
	pending_bit = IR_RXSTA_ALL_MASK;
	irq_enable = IR_RXINT_ROI_EN|IR_RXINT_RPEI_EN|IR_RXINT_RAI_EN;

	aw_cir_clr_rxINT_status(pending_bit, g_IrKey.base_addr);
	aw_cir_enable_rxINT(irq_enable, g_IrKey.base_addr);

	return EBSP_TRUE;

select_contler_err:
	aw_ir_set_gpio(0);

	return ret;
}

/*
****************************************************************************************************
*
*  FunctionName:           BSP_IR_key_exit
*
*  Description:
*               停止时钟，释放GPIO ,取消注册中断处理函数，关闭ir模块。
*
*  Parameters:
*
*       pIrKey   :  外部红外按键资源，包含中断申请号等。
*
*  Return value:
*            成功返回EBSP_TRUE，失败返回EBSP_FALSE。
*  Notes:
*
****************************************************************************************************
*/
__s32 BSP_IR_key_exit (__ir_key_setting_t *pIrKey)
{
	if(pIrKey == NULL)
	{
		MSG_WRN("BSP_IR_key_exit: pIrKey is NULL!\n");
		return EBSP_FALSE;
	}

	//unregister ISR
	OSAL_UnRegISR(pIrKey->irq_no, aw_ir_key_irq_handler, &g_IrKey);
	OSAL_InterruptDisable(pIrKey->irq_no);

	//Delete timer
	OSAL_DelTimer(g_IrKey.hTimer);

	//close ccmu
	aw_ir_set_sysclk(0, 0);
	//release gpio
	aw_ir_set_gpio(0);
	//disable ir module
	aw_cir_exit(g_IrKey.base_addr);

	return EBSP_TRUE;
}

/*
****************************************************************************************************
*
*  FunctionName:           BSP_IR_key_set_remoter_usercode
*
*  Description:
*              设置遥控器的用户码或者地址码，如果为0则表示不检测用户码或地址码。用户码或地址码
*           用来区分不同的遥控器。获取地址码或用户码，直接调用BSP_IR_key_display_scancode打印出来即可以。
*  Parameters:
*               user_code: 0表示不检查用户码或地址码，其他值表示需要检查用户码
*  Return value:
*            成功返回0，失败返回-1.
*  Notes:
*
****************************************************************************************************
*/
__s32 BSP_IR_key_set_remoter_usercode(__u32 user_code)
{
	if(g_IrKey.base_addr == 0)
	{
		MSG_WRN("ir key hasn't been actived!\n");
		return -1;
	}
	g_IrKey.user_code = user_code;

	return 0;
}

/*
****************************************************************************************************
*
*  FunctionName:           BSP_IR_key_display_scancode
*
*  Description:
*              显示扫描码，如果为1则控制台打印显示得到的扫描码，如果为0则关闭打印显示。
*           主要方便用户映射扫描码和按键消息。扫描码和用户码一起打印出来的。
*  Parameters:
*               on_off: 1为打印扫描码，0为关闭打印扫描码
*  Return value:
*            成功返回0，失败返回-1.
*  Notes:
*
****************************************************************************************************
*/
__s32 BSP_IR_key_display_scancode(__u32 on_off)
{
	if(g_IrKey.base_addr == 0)
	{
		MSG_WRN("ir key hasn't been actived!\n");
		return -1;
	}
	on_off &=0x1;
	if(on_off)
	{
		g_IrKey.display_flag = 1;
	}
	else
	{
		g_IrKey.display_flag = 0;
	}
	return 0;
}

/*
****************************************************************************************************
*
*  FunctionName:           BSP_IR_key_get_rp_keytime
*
*  Description:
*              获取红外按键抬起的检测时间，
*             (定时器的周期)*(操作系统的定时器的刻度)为实际的按键连续按下时发出按键消息的频率。
*  Parameters:
*               无。
*  Return value:
*            成功返回按键连续按下时发出按键消息的频率。
*  Notes:
*
****************************************************************************************************
*/
__u32 BSP_IR_key_get_rp_keytime(void)
{
	return g_IrKey.rp_keytime;
}

/*
****************************************************************************************************
*
*  FunctionName:           BSP_IR_key_set_rp_keytime
*
*  Description:
*               设置按键连续按下时的发送按键消息频率。注意，不是简单的设置，
*           而要把之间申请的timer删除后，再重新创建一个timer才能设置这个时间。
*
*  Parameters:
*
*       keyup_times   :  红外按键抬起的检测时间,
*
*  Return value:
*            成功返回EBSP_TRUE，失败返回EBSP_FALSE。
*  Notes:
*
****************************************************************************************************
*/
__s32 BSP_IR_key_set_rp_keytime(__u32 rp_keytime)
{
	__s32 ret = 0;
	if(rp_keytime == 0)
	{
		return EBSP_FALSE;
	}
	//1.delete timer
	if(g_IrKey.hTimer)
	{
		ret = OSAL_DelTimer(g_IrKey.hTimer);
		if(ret == -1)
		{
			MSG_WRN("del timer error!\n");
			return ret;
		}
	}

	//2.initial timer again
	g_IrKey.hTimer = OSAL_CreateTimer(g_IrKey.rp_keytime, OSAL_TIMER_EVENT_TYPE_ONCE,
				aw_ir_key_timer_do, &g_IrKey);
	if(!g_IrKey.hTimer)
	{
		MSG_WRN("request timer error. it can run but no keyup msg!\n");
		return EBSP_FALSE;
	}
	return EBSP_TRUE;
}

/*
****************************************************************************************************
*
*  FunctionName:           BSP_IR_key_get_keyup_times
*
*  Description:
*              获取红外按键抬起的检测时间。如果为N则表示
*             则N*(定时器的周期)*(操作系统的定时器的刻度)为实际的按键抬起检测。
*  Parameters:
*               无。
*  Return value:
*            成功返回红外按键抬起的检测时间。
*  Notes:
*
****************************************************************************************************
*/
__s32 BSP_IR_key_get_keyup_times(void)
{
	return g_IrKey.keyup_times;
}

/*
****************************************************************************************************
*
*  FunctionName:           BSP_IR_key_set_keyup_times
*
*  Description:
*               设置红外按键抬起的检测时间。如果为N则表示
*             则N*(定时器的周期)*(操作系统的定时器的刻度)为实际的按键抬起检测。
*  Parameters:
*
*       keyup_times   :  红外按键抬起的检测时间,
*
*  Return value:
*            成功返回EBSP_TRUE，失败返回EBSP_FALSE。
*  Notes:
*
****************************************************************************************************
*/
__s32 BSP_IR_key_set_keyup_times(__s32 keyup_times)
{
	if(keyup_times == 0)
	{
		return EBSP_FALSE;
	}

	g_IrKey.keyup_times = keyup_times;

	return EBSP_TRUE;
}

