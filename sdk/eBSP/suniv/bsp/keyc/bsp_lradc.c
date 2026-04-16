/*
*********************************************************************************************************
*                                                     eBase
*                                           the Abstract of Hardware
*
*                                   (c) Copyright 2006-2010, AW China
*                                              All Rights Reserved
*
* File        :  bsp_lradc.c
* Date        :  2011-01-25
* Author      :  Victor
* Version     :  v1.00
* Description:
*                                   Operation for LRADC module,aw1619
* History     :
*      <author>          <time>             <version >          <desc>
*       Victor         2012-01-25             1.0           create this file
*********************************************************************************************************
*/
#include "lradc_i.h"
#include "lradc_debug.h"
//#include <string.h>//memset

#if LRADC_DEBUG_LEVEL
static __lradc_reg_t *plradc_reg;
#endif

static LRADC_KEY_INFO *g_pLRADC = NULL;

static LRADC_KEY_SCANCODE lradc_scan2key[]={
/* { Min,      Max,      Keycode } */
	{0,     4,      0},
	{5, 	7, 		0},
	{8, 	15, 	0},
	{16,	23, 	0},
	{24,	31, 	0},
	{0, 	0, 		0},
	{0, 	0, 		0},
	{0, 	0, 		0},
	{0, 	0, 		0},  // 9
	{0, 	0, 	    0}, // 10
	{0, 	0, 	    0}, // 11
	{0, 	0, 	    0}, // 12
	{0, 	0, 	    0}, // 13
	{0, 	0, 	    0}, // 14
	{0, 	0, 	    0}, // 15
	{0, 	0, 	    0}, // 16
	{0, 	0, 	    0}  // 17
};//default value,setting by user.


/*
****************************************************************************************************
*
*  FunctionName:           aw_lradck_get_keycode
*
*  Description:
*               根据扫描码获取键值码。
*
*  Parameters:
*       scanCode  :  扫描码，对应数据寄存器读出来的值。
*
*  Return value:
*            返回键值码，失败返回0。
*  Notes:
*
****************************************************************************************************
*/
static __u32 aw_lradck_get_keycode(__u32 scanCode)
{
	__u32 i = 0;
	__u32 counter = sizeof(lradc_scan2key)/sizeof(lradc_scan2key[0]);

	if(scanCode < LRADCK_SCANCODE_BOUNDARY)
	{
		for(i = 0; i < counter; ++i)
		{
			if( (scanCode >= lradc_scan2key[i].keyMin)
					&& (scanCode <= lradc_scan2key[i].keyMax) )
			{
				return lradc_scan2key[i].keyCode;
			}
		}
	}

	return 0;//error
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_lradck_set_keycode
*
*  Description:
*               根据外部传入的指针设置键值映射表。
*
*
*  Parameters:
*         pArray:  映射表指针
*         size  :  映射表的大小
*
*  Return value:
*            无
*  Notes:
*
****************************************************************************************************
*/
static void aw_lradck_set_keycode(LRADC_KEY_SCANCODE *pArray, __u32 size)
{
	__u32 i;

	for (i = 0; i < size; ++i)
	{
	   lradc_scan2key[i].keyMin = pArray->keyMin;
	   lradc_scan2key[i].keyMax = pArray->keyMax;
	   lradc_scan2key[i].keyCode = pArray->keyCode;
	   pArray++;
	}

	return;
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_lradck_keydown
*
*  Description:
*               按键按下，调用用户传入的回调函数通知上层。
*
*  Parameters:
*         lradc          :  按键内部资源句柄
*         key_value  :  键值
*
*  Return value:
*            无
*  Notes:
*
****************************************************************************************************
*/
static void aw_lradck_keydown(void *lradc, __u32 key_value)
{
	LRADC_KEY_INFO *pKey = (LRADC_KEY_INFO *)lradc;

	/* ignore if things not happen */
	if((pKey->effective_value != key_value)
			&& (pKey->effective_value != LRADCK_DEFAULT_KEYVALUE) )
	{
		if(pKey->keyup)
		{
			pKey->keyup(pKey->effective_value); //key up msg to upper layer
			pKey->keydown_cnt = 0;
		}
	}

	if(pKey->keydown)
	{
		pKey->keydown(key_value); //key down msg to upper layer
	}

	pKey->effective_value = pKey->crt_value;
	pKey->last_tick = 0;
	++pKey->keydown_cnt;

	if(pKey->keydown_cnt == 1)
	{
		pKey->debounce_time = pKey->first_key_delay;// first_delay > first_time.
	}
	else if(pKey->keydown_cnt > 1)
	{
		pKey->debounce_time = pKey->repeat_key_time;//repeat_time < first_delay.
	}

	return;
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_lradck_keyup
*
*  Description:
*               按键释放，调用用户传入的回调函数通知上层。
*
*  Parameters:
*         lradc          :  按键内部资源句柄
*         key_value  :  键值
*
*  Return value:
*            无
*  Notes:
*
****************************************************************************************************
*/
static void aw_lradck_keyup(void *lradc, __u32 key_value)
{
	LRADC_KEY_INFO *pKey = (LRADC_KEY_INFO *)lradc;

	if(pKey->keyup && pKey->keydown_cnt)
	{
		pKey->keyup(key_value); //key up msg to upper layer
	}
	pKey->pre_value   = LRADCK_DEFAULT_KEYVALUE;
	pKey->keydown_cnt = 0;
	pKey->last_tick   = 0;

	return;
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_lradck_process
*
*  Description:
*               按键处理，在指定的debounce time后判定为按键按下，在eGON2.0下没有长按键。
*
*
*  Parameters:
*         lradc      :  按键内部资源句柄
*
*  Return value:
*            无
*  Notes:
*
****************************************************************************************************
*/
static void aw_lradck_process(void *lradck)
{
	LRADC_KEY_INFO *pKey = (LRADC_KEY_INFO *)lradck;
	__u32 scancode = 0;

	if(pKey->key_adc == LRADC_0)
	{
		scancode = aw_lradck_read_data0(pKey->base_addr);
		KEYC_DBG("\n scancode = %d \n",scancode);
	}
	else if(pKey->key_adc == LRADC_1)
	{
	   scancode = aw_lradck_read_data0(pKey->base_addr);
	}
	else
	{
		MSG_ERR("No this channel = %d!\n", pKey->key_adc);
		return;//err
	}

	pKey->crt_value = aw_lradck_get_keycode(scancode);


	if((pKey->pre_value == pKey->crt_value) && (++pKey->last_tick < pKey->debounce_time) )
	{
	   KEYC_DBG("last_tick = %d \n", pKey->last_tick);
	   return;//debounce filter
	}

	if( pKey->pre_value == pKey->crt_value)
	{
		aw_lradck_keydown(pKey, pKey->crt_value); //key press down
		KEYC_DBG("keydown: key_value is = %d !\n\n", pKey->crt_value);
	}

	pKey->pre_value = pKey->crt_value;

	return;
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_lradck_irq_handler
*
*  Description:
*               按键中断处理函数，不同的中断类型不同的处理。
*
*
*  Parameters:
*         pArg:  按键内部资源句柄
*
*  Return value:
*            无
*  Notes:
*
****************************************************************************************************
*/
static __s32 aw_lradck_irq_handler(void *pArg)
{
	LRADC_KEY_INFO *pKey = (LRADC_KEY_INFO *)pArg;
	__u32 irq_no = 0;
	__u32 pending_bit = 0;
	__u32 irq_enable = 0;

	irq_no = aw_lradck_query_INT(pKey->base_addr);

	if( (aw_lradck_is_keydown_on(pKey->base_addr) )
					&& (irq_no & LRADCK0_FST_PENDING) )
	{
		KEYC_DBG("\n--First Interrupt--\n");
		if(pKey->key_adc == LRADC_0)
		{
			pending_bit = LRADCK0_FST_PENDING;
		}
		else if(pKey->line_adc)
		{
			KEYC_DBG("line control directly return!\n");
			if(pKey->line_adc == LRADC_0)
			{
				pending_bit = LRADCK0_FST_PENDING;
			}
			aw_lradck_clear_pending(pending_bit, pKey->base_addr);
			//FIXME,call notifier here or data pending???
			return EBSP_TRUE;
		}
		aw_lradck_clear_pending(pending_bit, pKey->base_addr);

		/* aw1619-bug
		  *1.keydown then disable keydown(first) irq
		  *2.keyup   then enable  keydown(first) irq
		  */
		aw_lradck_disable_INT(LRADCK0_FST_IRQ_EN, pKey->base_addr);

		pKey->pre_value    = LRADCK_DEFAULT_KEYVALUE;
		pKey->effective_value = LRADCK_DEFAULT_KEYVALUE;
		pKey->keydown_cnt  = 0;
		pKey->last_tick    = 0;
		pKey->debounce_time = pKey->first_key_time;

		return EBSP_TRUE;
	}

	if(irq_no & LRADCK0_DATA_PENDING)
	{
		if(pKey->key_adc == LRADC_0)
		{
			irq_enable  = LRADCK0_DATA_IRQ_EN;
			pending_bit = LRADCK0_DATA_PENDING;
		}
		else if(pKey->line_adc)//1,2
		{
			if(pKey->line_adc == LRADC_0)
			{
				pending_bit = LRADCK0_DATA_PENDING;
				irq_enable  = LRADCK0_DATA_IRQ_EN;
			}
			aw_lradck_clear_pending(pending_bit, pKey->base_addr);
			aw_lradck_disable_INT(irq_enable, pKey->base_addr);  /*enable data irq @ user, call interface: lineCtrl_irq() */
			if(pKey->line_notifier)
			{
				pKey->line_notifier(LRADC_LINE_INT_COME);//interrupt coming,line control callback
			}
			return EBSP_TRUE;
		}
		KEYC_DBG("\n--Data interrupt--\n");

		aw_lradck_clear_pending(pending_bit, pKey->base_addr);
		aw_lradck_disable_INT(irq_enable, pKey->base_addr);
		aw_lradck_process(pKey);//key process
		aw_lradck_enable_INT(irq_enable, pKey->base_addr);
		return EBSP_TRUE;
	 }

	if(irq_no & LRADCK0_LAST_PENDING)
	{
		//FIXME-what about application of line control???
		//okay for key.
		if(pKey->key_adc == LRADC_0)
		{
			irq_enable  = LRADCK0_LAST_IRQ_EN;
			pending_bit = LRADCK0_LAST_PENDING;
		}
		else if(pKey->line_adc)//1,2
		{
			if(pKey->line_adc == LRADC_0)
			{
				pending_bit = LRADCK0_LAST_PENDING;
				irq_enable  = LRADCK0_LAST_IRQ_EN;
			}
			aw_lradck_clear_pending(pending_bit, pKey->base_addr);
			aw_lradck_disable_INT(irq_enable, pKey->base_addr); /*enable data irq @ user, call interface: lineCtrl_irq() */
			if(pKey->line_notifier)
			{
				pKey->line_notifier(LRADC_LINE_INT_GO);//interrupt GO,line control callback
			}
			return EBSP_TRUE;
		}
		KEYC_DBG("\n--key up--\n");
		aw_lradck_clear_pending(pending_bit, pKey->base_addr);
		aw_lradck_disable_INT(irq_enable, pKey->base_addr);
		aw_lradck_keyup(pKey, pKey->effective_value);
		aw_lradck_enable_INT(irq_enable, pKey->base_addr);

		/* aw1619-bug
		  *1.keydown then disable keydown(first) irq
		  *2.keyup   then enable  keydown(first) irq
		  */
		aw_lradck_enable_INT(LRADCK0_FST_IRQ_EN, pKey->base_addr);
		return EBSP_TRUE;
   }

	return EBSP_FALSE;
}

/*
****************************************************************************************************
*
*  FunctionName:           BSP_LRADCK_init
*
*  Description:
*               设置时钟，申请中断处理函数，键值映射表的初始化。
*
*
*  Parameters:
*       ioremap :  虚拟地址。
*       pKeyc   :  外部按键资源，包含中断申请号，寄存器配置：电压B，采样率，通道的选择。
*
*  Return value:
*            成功返回EBSP_TRUE，失败返回EBSP_FALSE。
*  Notes:
*
****************************************************************************************************
*/
__s32 BSP_LRADCK_init(KEYC_SETTING *pKeyc)
{
	__u32 irq_enable = 0;
	__u32 pending_bit = 0;
	EBSP_CPSR_REG cpu_sr;
	__u32 ioremap = (__u32)OSAL_io_remap(LRADC_REG_BASE_ADDR, 1024);
	INIT_CRITICAL(cpu_sr);

#if LRADC_DEBUG_LEVEL
	plradc_reg = (__lradc_reg_t *)ioremap;
#endif

	if(pKeyc->channel == 0)
	{
		MSG_ERR("ADC channel can't be zero!\n");
		return EBSP_FALSE;
	}

	g_pLRADC = (LRADC_KEY_INFO *)OSAL_malloc(sizeof(LRADC_KEY_INFO));
	if(g_pLRADC == NULL)
	{
		MSG_ERR("memory malloc error!\n");
		return EBSP_FALSE;
	}
	memset(g_pLRADC, 0 ,sizeof(LRADC_KEY_INFO));

	ENTER_CRITICAL(cpu_sr);
	g_pLRADC->base_addr = ioremap;
	g_pLRADC->key_adc   = pKeyc->key_adc;//key0:not use,1:ADC0,2:ADC1,

	g_pLRADC->first_key_time  = pKeyc->first_key_time;
	g_pLRADC->first_key_delay = pKeyc->first_key_delay;
	g_pLRADC->repeat_key_time = pKeyc->repeat_key_time;

	g_pLRADC->keydown = pKeyc->key_down;
	g_pLRADC->keyup   = pKeyc->key_up;

	g_pLRADC->line_adc      = pKeyc->line_adc;//line control 0:not use,1:ADC0,2:ADC1
	g_pLRADC->line_notifier = pKeyc->line_notifier;
	EXIT_CRITICAL(cpu_sr);

	//needn't set gpio
	//needn't set CCMU

	//enable LRADC module
	aw_lradck_init(pKeyc->channel, pKeyc->sample, pKeyc->voltageB, g_pLRADC->base_addr);

	//set keycode mapping
	if(pKeyc->pKeycode)
	{
		aw_lradck_set_keycode(pKeyc->pKeycode, pKeyc->kc_size);
	}
	else
	{
		OSAL_free(g_pLRADC);
		g_pLRADC = NULL;
		MSG_ERR("MUST set keycode mapping!\n");
		return EBSP_FALSE;
	}

	//register ISR
	OSAL_RegISR(pKeyc->irq_no, pKeyc->irq_flags, aw_lradck_irq_handler,
		g_pLRADC, sizeof(LRADC_KEY_INFO), pKeyc->irq_prio);

	//enable IRQ
	if(pKeyc->channel == LRADCK_ONE_CHAN)//one channel,ADC0
	{
		irq_enable = LRADCK0_IRQ_EN_ALL;
		pending_bit = LRADCK0_PENDING_MASK;
	}
	else if(pKeyc->channel == LRADCK_TWO_CHAN)//two channel,ADC0 &ADC1. aw1619--adc0 only
	{
		irq_enable = LRADCK0_IRQ_EN_ALL;
		pending_bit = LRADCK0_PENDING_MASK;
		MSG_WRN("adc0 valid,adc1 invalid\n");
	}
	aw_lradck_clear_pending(pending_bit, g_pLRADC->base_addr);
	OSAL_InterruptEnable(pKeyc->irq_no);
	aw_lradck_enable_INT(irq_enable, g_pLRADC->base_addr);

	return EBSP_TRUE;
}

/*
****************************************************************************************************
*
*  FunctionName:           BSP_LRADCK_exit
*
*  Description:
*               停止时钟，取消注册中断处理函数，关闭lradc模块。
*
*
*  Parameters:
*
*       pKeyc   :  外部按键资源，包含中断申请号，寄存器配置：电压B，采样率，通道的选择。
*
*  Return value:
*            成功返回EBSP_TRUE，失败返回EBSP_FALSE。
*  Notes:
*
****************************************************************************************************
*/
s32 BSP_LRADCK_exit(KEYC_SETTING *pKeyc)
{
	if(NULL == pKeyc)
	{
		MSG_ERR("BSP_LRADCK_exit: pKeyc is NULL!\n");
		return EBSP_FALSE;
	}

	if(g_pLRADC)
	{
		//unregister ISR
		OSAL_UnRegISR(pKeyc->irq_no, aw_lradck_irq_handler, g_pLRADC);
		OSAL_InterruptDisable(pKeyc->irq_no);

		//need't close CLK,CCMU
		//need't release GPIO

		//disable lradc module
		aw_lradck_exit(g_pLRADC->base_addr);

		//release memory
		memset(g_pLRADC, 0 ,sizeof(LRADC_KEY_INFO));
		OSAL_free(g_pLRADC);
		g_pLRADC = NULL;
	}

	return EBSP_TRUE;
}

/*
****************************************************************************************************
*
*  FunctionName:           BSP_LRADCK_set_firstKeyTime
*
*  Description:
*                   设置按键第一次按下时的响应时间，
*               在模块初始化时指定的采样频率*first_time为按键第一次按下的响应时间。
*
*  Parameters:
*       first_time   : 按键第一次按下时的响应时间。
*
*  Return value:
*            成功返回EBSP_TRUE，失败返回EBSP_FALSE。
*  Notes:
*
****************************************************************************************************
*/
__s32 BSP_LRADCK_set_firstKeyTime(__u32 first_time)
{
	if(first_time == 0)
	{
		MSG_WRN("first_time can't set to be zero! select other value.\n");
		return EBSP_FALSE;
	}
	if(g_pLRADC)
	{
		g_pLRADC->first_key_time = first_time;
		return EBSP_TRUE;
	}
	else
	{
		MSG_ERR("lradc key hasn't been initial!\n");
		return EBSP_FALSE;
	}
}

/*
****************************************************************************************************
*
*  FunctionName:           BSP_LRADCK_get_firstKeyTime
*
*  Description:
*                   获取按键第一次按下时的响应时间，
*
*  Parameters:
*       无。
*
*  Return value:
*           返回按键第一次按下时的响应时间。返回0表示错误，其他值正确。
*  Notes:
*
****************************************************************************************************
*/
__u32 BSP_LRADCK_get_firstKeyTime(void)
{
	if(g_pLRADC)
	{
		return g_pLRADC->first_key_time;
	}
	else
	{
		MSG_ERR("lradc key hasn't been initial!\n");
		return 0;
	}
}

/*
****************************************************************************************************
*
*  FunctionName:           BSP_LRADCK_set_firstKeyDelay
*
*  Description:
*                   设置第一次按键按下后发第二次按键消息的间隔时间。也是长按键的阈值时间。
*  Parameters:
*       无。
*
*  Return value:
*            成功返回EBSP_TRUE，失败返回EBSP_FALSE。
*  Notes:
*
****************************************************************************************************
*/
__s32 BSP_LRADCK_set_firstKeyDelay(__u32 first_delay)
{
	if(first_delay == 0)
	{
		MSG_WRN("first_delay can't set to be zero! select other value.\n");
		return EBSP_FALSE;
	}
	if(g_pLRADC)
	{
		g_pLRADC->first_key_delay = first_delay;
		return EBSP_TRUE;
	}
	else
	{
		MSG_ERR("lradc key hasn't been initial!\n");
		return EBSP_FALSE;
	}
}

/*
****************************************************************************************************
*
*  FunctionName:           BSP_LRADCK_get_firstKeyDelay
*
*  Description:
*                   获取第一次按键按下后发第二次按键消息的间隔时间。也是长按键的阈值时间。
*  Parameters:
*       无。
*
*  Return value:
*           返回第一次按键按下后发第二次按键消息的间隔时间。返回0表示错误，其他值正确。
*  Notes:
*
****************************************************************************************************
*/
__u32 BSP_LRADCK_get_firstKeyDelay(void)
{
	if(g_pLRADC)
	{
		return g_pLRADC->first_key_delay;
	}
	else
	{
		MSG_ERR("lradc key hasn't been initial!\n");
		return 0;
	}
}

/*
****************************************************************************************************
*
*  FunctionName:           BSP_LRADCK_set_rpKeyTime
*
*  Description:
*                   设置按键按住不放时的按键发送消息频率时间。
*  Parameters:
*       无。
*
*  Return value:
*           成功返回EBSP_TRUE，失败返回EBSP_FALSE。
*  Notes:
*
****************************************************************************************************
*/
__s32 BSP_LRADCK_set_rpKeyTime(__u32 repeat_time)
{
	if(repeat_time == 0)
	{
		MSG_WRN("repeat_time can't set to be zero! select other value.\n");
		return EBSP_FALSE;
	}
	if(g_pLRADC)
	{
		g_pLRADC->repeat_key_time = repeat_time;
		return EBSP_TRUE;
	}
	else
	{
		MSG_ERR("lradc key hasn't been initial!\n");
		return EBSP_FALSE;
	}
}

/*
****************************************************************************************************
*
*  FunctionName:           BSP_LRADCK_get_rpKeyTime
*
*  Description:
*                   获取按键按住不放时的按键发送消息频率时间。
*  Parameters:
*       无。
*
*  Return value:
*           返回按键按住不放时的按键发送消息频率时间。返回0表示错误，其他值正确。
*  Notes:
*
****************************************************************************************************
*/
__u32 BSP_LRADCK_get_rpKeyTime(void)
{
	if(g_pLRADC)
	{
		return g_pLRADC->repeat_key_time;
	}
	else
	{
		MSG_ERR("lradc key hasn't been initial!\n");
		return 0;
	}
}

/*
****************************************************************************************************
*
*  FunctionName:           BSP_LRADCK_lineCtrl_irq
*
*  Description:
*               线控开启或关闭中断类型,线控一般需要开启的中断为first irq和last irq
*
*  Parameters:
*
*       irq_type   :  三种中断类型，first irq,data irq,keyup irq.
*       ctl: 0:disable；1:enable.
*
*  Return value:
*            成功返回EBSP_TRUE，失败返回EBSP_FALSE。
*  Notes:
*           只有在初始化函数中开启线控功能此函数才能使用，否则返回EBSP_FALSE.
****************************************************************************************************
*/
__s32 BSP_LRADCK_lineCtrl_irq(__u32 irq_type, __u32 ctl)
{
	__u32 irq = 0;

	if(g_pLRADC == NULL)
	{
		MSG_ERR("lradc module hasn't been initial!\n");
		return EBSP_FALSE;
	}

	if(g_pLRADC->line_adc == LRADC_0)
	{
		irq = irq_type & LRADCK0_PENDING_MASK;

	}
	else if(g_pLRADC->line_adc == LRADC_1)
	{
	   irq = irq_type & LRADCK0_PENDING_MASK;
	   MSG_WRN("ADC0 Available Only!\n");
	}
	else
	{
		MSG_ERR("Line control function hasn't been initial!\n");
		return EBSP_FALSE;
	}

	if(ctl)
	{
		aw_lradck_enable_INT(irq, g_pLRADC->base_addr);
	}
	else
	{
		aw_lradck_disable_INT(irq, g_pLRADC->base_addr);
	}

	return EBSP_TRUE;
}
