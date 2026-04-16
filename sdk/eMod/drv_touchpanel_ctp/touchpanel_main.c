/*
*********************************************************************************************************
*											        ePDK
*						            the Easy Portable/Player Develop Kits
*									           ir key driver
*
*						        (c) Copyright 2006-2007, Steven.ZGJ China
*											All	Rights Reserved
*
* File    : touchpanel_main.c
* By      : Jerry
* Version : V1.00
*********************************************************************************************************
*/
#include "touchpanel_main.h"
#include "stroke.h"
#include "tp_bus_interface.h"
#if ((DEV_TP_SELECT == DEV_TP_GSL2681) || (DEV_TP_SELECT == DEV_TP_GSL1680))
#include  "GSLX68X/GSLX68X_device.h"
#elif (DEV_TP_SELECT == DEV_TP_ICN8826)
#include  "ICN8XXX/ICN8XXX_device.h"
#endif

__s32 reset_pin_bit	= 0;

static  __s32      tp_flag    = 0;/* 滤波，移动过程中可能压力不够 */
static  __u32      sid        = 0;/* sid--是否安装反了 */

__s32 x_revert = 0;
__s32 y_revert = 0;
__ev_tp_msg_t   drv_tp_msg = {0};/* TP消息，包含坐标及动作信息 */

__bool(*tp_isr_task_p)(__s32 irq) = NULL;
void (*tp_catch_data)(void) = NULL;

/*  发送消息类型，坐标，速度和方向 */
void tp_send_msg(__input_dev_t *dev, __ev_tp_msg_t *msg)
{
	__wrn("tp_send_msg, msg->msg_type=%d, msg->xpoint=%d, msg->ypoint=%d\n"
	      , msg->msg_type, msg->xpoint, msg->ypoint);

	esINPUT_SendEvent(dev, EV_ABS, ABS_MISC, msg->msg_type);
	esINPUT_SendEvent(dev, EV_ABS, ABS_X, msg->xpoint);
	esINPUT_SendEvent(dev, EV_ABS, ABS_Y, msg->ypoint);
	esINPUT_SendEvent(dev, EV_ABS, ABS_RUDDER, msg->speed_dir);
	esINPUT_SendEvent(dev, EV_ABS, ABS_BRAKE, msg->speed_val);
	// esINPUT_SendEvent(dev, EV_KEY, BTN_TOUCH, 0);/* KEY UP */
	esINPUT_SendEvent(dev, EV_SYN, SYN_REPORT, 0);
}


/*  获取采样原始数据点,单点 */
static  __s32  touchpanel_get_data(void)
{
	__s32 bok;
	__u8  err;

	esKRNL_SemPend(tp_private.tp_sem_data, 5, &err);

	if(err != OS_NO_ERR)
	{
		eLIBs_printf("sem time out\n");   //超时，取消这次取数
		return EPDK_FAIL;
	}
	#if (DEV_TP_SELECT == DEV_TP_GSL2681)
		bok = gslX680_ts_worker();
	#elif (DEV_TP_SELECT == DEV_TP_GSL1680)
	#elif (DEV_TP_SELECT == DEV_TP_ICN8826)
		bok = icn8826_tp_get_data();
	#else
	#endif

	if(EPDK_OK == bok)
	{
		esKRNL_SemPost(tp_private.tp_sem_data);
		__wrn("fetch point xy ok...\n");
		return EPDK_OK;
	}
	else
	{
		return EPDK_FAIL;
	}
}

/*
****************************************************************************************************
*
*             tp_catch_data_normal
*
*  Description:   普通模式下的数据处理函数
*
*  Parameters:
*
*  Return value:
*       EPDK_OK
*       EPDK_FAIL
****************************************************************************************************
*/
void  tp_catch_data_normal(void)
{
	__s32    ret, data_ret;

	tp_flag	= 1;

	ret = EPDK_FAIL;
	data_ret = EPDK_FAIL;
	__wrn("simon tp_catch_data_normal \n");

	while(tp_flag)  /* 当tp存活时，这是为了避免在移动触摸的时候可能出现的触摸压力不足导致误判为松开 */
	{
		tp_flag --;
		//fecth sample data
		eLIBs_memset(tp_private.crt_x, 0, sizeof(tp_private.crt_x));
		eLIBs_memset(tp_private.crt_y, 0, sizeof(tp_private.crt_y));
		__wrn("simon touchpanel_get_data\n");
		data_ret = touchpanel_get_data();

		if(EPDK_OK == data_ret)   //112358
		{
			tp_flag ++;
		}

		/* 延时，释放时间给其它任务运行,做快速键盘输入和手写时无延时,要去掉 */
		esKRNL_TimeDly(2);
	}

	if(tp_private.hInt)
	{
		ret = esPINS_EnbaleInt(tp_private.hInt);

		if(EPDK_FAIL == ret)
		{
			__wrn("enable one pio int fail...\n");
		}
	}
}

//为了简化函数函数，创建函数指针
__bool tp_isr_task_normal(__s32 irq)
{
	OS_SEM_DATA    pdata;

	if(NULL == tp_private.tp_sem_data)
	{
		__wrn("sem is null...\n");
		return EPDK_FAIL;
	}

	if(NULL == tp_private.tp_sem_main)
	{
		__wrn("sem is null...\n");
		return EPDK_FAIL;
	}

	__inf(">>>>>>>>>>>>>>>>>>>>>>>>>>ctp int come, tp_isr_task_normal...\n");
	esKRNL_SemQuery(tp_private.tp_sem_data, &pdata);

	if(0 == pdata.OSCnt) {
		esKRNL_SemPost(tp_private.tp_sem_data);
	} else {
	}

	esKRNL_SemQuery(tp_private.tp_sem_main, &pdata);

	if(0 == pdata.OSCnt)
	{
		esKRNL_SemPost(tp_private.tp_sem_main);
	}

	return EPDK_TRUE;
}

static __s32 touchpanel_isr_task_pio(void *arg)
{
	__s32 ret;

	__inf("touchpanel_isr_task_pio...\n");

	if(tp_private.tpDisable)
	{
		return EPDK_TRUE;
	}

	if(NULL == tp_private.hInt)
	{
		__err("int pin hdl is null...\n");
		return EPDK_FAIL;
	}

	ret = esPINS_DisbaleInt(tp_private.hInt);

	if(EPDK_FAIL == ret) {
	}

	return  tp_isr_task_p(0);
}

/*
****************************************************************************************************
*
*             touchpanel_main_task
*
*  Description:
*       touchpanel_main_task
*
*  Parameters:
*
*  Return value:
*       none
*
****************************************************************************************************
*/
static void  touchpanel_main_task(void *p_arg)
{
	__u8 err;

	while(1)
	{
		esKRNL_SemPend(tp_private.tp_sem_main, 0, &err);

		if(esKRNL_TDelReq(OS_PRIO_SELF) == OS_TASK_DEL_REQ)
		{
			esKRNL_TDel(OS_PRIO_SELF);
		}

		tp_catch_data();
		esKRNL_TimeDly(1);
	}
}

//屏初始化函数
static __s32 ctp_shutdown_reset(void)
{
	__s32 ret;

	ES_FILE *extern_io_hdle = NULL;

	extern_io_hdle	= eLIBs_fopen("b:\\BUS\\EXTIO", "rb+");
	if(extern_io_hdle)
	{
		ret = eLIBs_fioctrl(extern_io_hdle, DRV_EXTIO_CMD_CLEAR_PIN, reset_pin_bit, (void*)NULL);

		if(EPDK_FAIL == ret)
		{
			__log("warning: ctp_shutdown_reset clear exio failed!!\n");
			ret	= EPDK_FAIL;
			goto out1;
		}

		esKRNL_TimeDly(20);

		ret = eLIBs_fioctrl(extern_io_hdle, DRV_EXTIO_CMD_SET_PIN, reset_pin_bit, (void*)NULL);

		if(EPDK_FAIL == ret)
		{
			__log("warning: ctp_shutdown_reset back to normal exio failed!!\n");
			ret	= EPDK_FAIL;
			goto out1;
		}
		esKRNL_TimeDly(20);
		ret	= EPDK_OK;
		goto out1;
	}
	else
	{
		__log("ctp_shutdown_reset : request open exio fail\n");
	}
out1:
	if(extern_io_hdle)
	{
		eLIBs_fclose(extern_io_hdle);
		extern_io_hdle	= NULL;
	}
	return ret;
}

__s32 ctp_shutdown_en(__s32 en)
{
	return EPDK_OK;
}

__s32 touchpanel_init(void)//112358
{
	__s32 ret;
	__hdle hdl;
	user_gpio_set_t  gpio_set[1];

	if(EPDK_FAIL == esCFG_GetKeyValue("tp_para", "change_xy", (__s32 *)&sid, 1))
	{
		__wrn("get cfg fail, tp_para, change_xy\n");
		sid = 0;
	}

	__wrn("sid=%d\n", sid);

	if(EPDK_FAIL == esCFG_GetKeyValue("tp_para", "revert_x", (__s32 *)&x_revert, 1))
	{
		__wrn("get cfg fail, tp_para, revert_x\n");
		x_revert = 0;
	}

	__wrn("x_revert=%d\n", x_revert);

	if(EPDK_FAIL == esCFG_GetKeyValue("tp_para", "revert_y", (__s32 *)&y_revert, 1))
	{
		__wrn("get cfg fail, tp_para, revert_y\n");
		y_revert = 0;
	}

	__wrn("y_revert=%d\n", y_revert);

	if(EPDK_FAIL == esCFG_GetKeyValue("tp_para", "type", (__s32 *)&tp_private.type, 1))
	{
		__wrn("get cfg fail, tp_para, type\n");
		tp_private.type = 0;
	}

	__wrn("tp_private.type=%d\n", tp_private.type);

	if(EPDK_FAIL == esCFG_GetKeyValue("tp_para", "irq_mode", (__s32 *)&tp_private.irq_mode, 1))
	{
		__wrn("get cfg fail, tp_para, irq_mode\n");
		tp_private.irq_mode = 3;
	}

	__wrn("tp_private.irq_mode=%d\n", tp_private.irq_mode);


	if(EPDK_FAIL == esCFG_GetKeyValue("tp_para", "screen_max_x", (__s32 *)&tp_private.screen_max_x, 1))
	{
		__wrn("get cfg fail, tp_para, screen_max_x\n");
		tp_private.screen_max_x = 800;
	}

	__wrn("tp_private.screen_max_x=%d\n", tp_private.screen_max_x);

	if(EPDK_FAIL == esCFG_GetKeyValue("tp_para", "screen_max_y", (__s32 *)&tp_private.screen_max_y, 1))
	{
		__wrn("get cfg fail, tp_para, screen_max_y\n");
		tp_private.screen_max_y = 480;
	}

	__wrn("tp_private.screen_max_y=%d\n", tp_private.screen_max_y);

	tp_private.hIIC = eLIBs_fopen("b:\\BUS\\TWI0", "rb+");
	if(NULL == tp_private.hIIC)
	{
		__wrn("open twi2 fail...\n");
		return EPDK_FAIL;
	}

	ret = eLIBs_fioctrl(tp_private.hIIC, TWI_SET_SCL_CLOCK, 0, (void *)(100 * 1000));
	eLIBs_fclose( tp_private.hIIC);
	tp_private.hIIC = NULL;
	/*F1C200S develop board, reset pin is on the external IO*/
	{
		int pinbit 	= 0;

		ret = esCFG_GetKeyValue("tp_para", "reset_pinbit", &pinbit, 1);
		if(EPDK_FAIL == ret)
		{
			__wrn("please config reset pin bit on the extern io.\n");
			return EPDK_FAIL;
		}
		reset_pin_bit	= 1 << pinbit;
		__wrn("reset_pin_bit = [%d]\n", reset_pin_bit);
	}

	ret = esCFG_GetKeyValue("tp_para", "int", (int *)gpio_set, sizeof(user_gpio_set_t) / 4);
	if(EPDK_FAIL == ret)
	{
		__wrn("read cfg file fail:tp_para int...\n");
		return EPDK_FAIL;
	}
	hdl = esPINS_PinGrpReq(gpio_set, 1);
	if(!hdl)
	{
		__wrn("request pin failed int \n");
		return EPDK_FAIL;
	}

	tp_private.hInt = hdl;
	eLIBs_printf("tp_private.hInt: %s[%d][%d]<%d>\n", gpio_set[0].gpio_name, gpio_set[0].port, gpio_set[0].port_num, gpio_set[0].mul_sel);

	#if (DEV_TP_SELECT == DEV_TP_GSL2681)
		ret	= gsl2681_init();
	#elif (DEV_TP_SELECT == DEV_TP_GSL1680)
		ret	= gsl1680_init();
	#elif (DEV_TP_SELECT == DEV_TP_ICN8826)
		ctp_shutdown_reset();
		ret	= icn8826_init();
	#else
	#endif

	if(EPDK_FAIL == ret)
	{
		__wrn("ctp_init fail...\n");
		return EPDK_FAIL;
	}

	tp_isr_task_p      = tp_isr_task_normal; //中断处理
	tp_catch_data     = tp_catch_data_normal;//获取数据

	tp_private.tp_sem_main  = esKRNL_SemCreate(0);
	tp_private.tp_sem_data  = esKRNL_SemCreate(0);
	tp_private.main_tid        = esKRNL_TCreate(touchpanel_main_task, 0, 0x800, KRNL_priolevel1);

	if(tp_private.hInt)
	{
		__wrn("install pio isr\n");
		ret = esPINS_RegIntHdler(tp_private.hInt, touchpanel_isr_task_pio, NULL);

		if(EPDK_FAIL == ret)
		{
			__wrn("install pio isr fail...\n");
		}

		//tp_private.irq_mode	= 2;
		__log("set int pin irq mode = %d.\n", tp_private.irq_mode);
		ret = esPINS_SetIntMode(tp_private.hInt, tp_private.irq_mode);

		if(EPDK_FAIL == ret)
		{
			__wrn("set irq mode fail...\n");
		}

		__wrn("enable one pio int\n");
		ret = esPINS_EnbaleInt(tp_private.hInt);

		if(EPDK_FAIL == ret)
		{
			__wrn("enable one pio int fail...\n");
		}
	}

	__wrn("ctp init finish\n");
	return EPDK_OK;
}

/*
****************************************************************************************************
*
*             touchpanel_exit
*
*  Description:
*       touchpanel_exit
*
*  Parameters:
*
*  Return value:
*       none
*
****************************************************************************************************
*/
__s32 touchpanel_exit(void)
{
	__u8  err;

	__wrn("touchpanel_exit   \n");

	if(tp_private.main_tid)
	{
		esKRNL_SemPost(tp_private.tp_sem_main);
		esKRNL_TDel(tp_private.main_tid);
		esKRNL_TimeDly(4);
	}

	if(tp_private.hIIC)
	{
		eLIBs_fclose(tp_private.hIIC);
		tp_private.hIIC = 0;
	}

	ctp_shutdown_en(1);

	if(tp_private.hInt)
	{
		esPINS_DisbaleInt(tp_private.hInt);
		esPINS_UnregIntHdler(tp_private.hInt, NULL);
		esPINS_PinGrpRel(tp_private.hInt, 2);
		tp_private.hInt = NULL;
	}

	esKRNL_SemDel(tp_private.tp_sem_main, OS_DEL_ALWAYS, &err);
	esKRNL_SemDel(tp_private.tp_sem_data, OS_DEL_ALWAYS, &err);

	__wrn("tp exit\n");

	return EPDK_OK;
}

