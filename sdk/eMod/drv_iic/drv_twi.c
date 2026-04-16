/*
**********************************************************************************************************************
*											        Melis
*						           the Easy Portable/Player Operation System
*									           twi sub-system
*
*						         (c) Copyright 2010-2012, Steven.ZGJ.China
*											All	Rights Reserved
*
* File    : drv_twi.c
* By      : victor
* Version : v2.00
* Data    : 2010-11-16
* Note    :
**********************************************************************************************************************
*/
#include  "drv_twi_i.h"

extern cb_twi_clk_change twi_clk_change[TWI_MOD_NUM];

__krnl_event_t     *twi_opera_sem[TWI_MOD_NUM] ={NULL}; // twi的锁，占用了其他就得等待
__krnl_event_t     *twi_wakup_sem[TWI_MOD_NUM] ={NULL}; // twi通信完成唤醒上层。
__u32              twi_flag[TWI_MOD_NUM] = {0};//成功为1， 出错为0

TWI_SETTING_T   twi[TWI_MOD_NUM] = { 0 };//初始化和退出使用

static __drv_twi_t      drv_twi;//注册设备用




/*
****************************************************************************************************
*
*  FunctionName:           twi_wakup_msg
*
*  Description:
*                回调函数组成之一，调试用途，根据bsp层的返回值跟踪出错信息  。
*  Parameters:
*       ret :   返回值
*
*  Return value:
*           无。
*  Notes:
*
****************************************************************************************************
*/
static void twi_wakup_msg(__s32 bus_num, __s32 ret)
{
	twi_flag[bus_num] = 0;
	switch(ret)
	{
		case -1:
			__wrn("twi transfer failed!\n");
			break;
		case -2:
			__wrn("twi start failed!\n");
			break;
		case -3:
			__wrn("twi stop failed!\n");
			break;

		case  0:
			twi_flag[bus_num] = 1;
			__inf("succeed!\n");
			break;
		case 0xff:
			__wrn("Bus error!\n");
			break;
		case 0xf8:
			__wrn("On reset or stop the bus is idle\n");
			break;

		case 0xd8:
			__wrn("second slave address has been transmitted; NOT ACK has been received\n");
			break;

		case 0x20:
			__wrn("SLA+W has been transmitted; NOT ACK has been received\n");
			break;

		case 0x30:
			__wrn("Data byte in I2CDAT has been transmitted; NOT ACK has been received\n");
			break;

		case 0x48:
			__wrn("SLA+R has been transmitted; NOT ACK has been received \n");
			break;

		case 0x58:
			__wrn("Data byte has been received; NOT ACK has been transmitted \n");
			break;

		default:
			__wrn("twi failed! Error code = %x\n", ret);
			break;
	}

	return;
}

/*
****************************************************************************************************
*
*  FunctionName:           twi_wakup_sem_post
*
*  Description:
*                回调函数组成之一，twi通信完成或出错则唤醒读写程序。
*               跟文件dev_twi_i.c的函数twi_wakup_sem_pend一起使用。
*  Parameters:
*      bus_num: twi总线号
*
*  Return value:
*           无。
*  Notes:
*
****************************************************************************************************
*/
static void twi_wakup_sem_post(__s32 bus_num)
{
	esKRNL_SemPost(twi_wakup_sem[bus_num]);
	return;
}

/*
****************************************************************************************************
*
*  FunctionName:           iic0_wakup_callback
*
*  Description:
*                twi bus 0的回调函数
*  Parameters:
*      ret :   返回值
*
*  Return value:
*           无。
*  Notes:
*
****************************************************************************************************
*/
static void twi0_wakup_callback(__s32 ret)
{
	twi_wakup_msg(0,ret);
	twi_wakup_sem_post(0);
	return;
}

/*
****************************************************************************************************
*
*  FunctionName:           twi1_wakup_callback
*
*  Description:
*                twi bus 1的回调函数
*  Parameters:
*      ret :   返回值
*
*  Return value:
*           无。
*  Notes:
*
****************************************************************************************************
*/
static void twi1_wakup_callback(__s32 ret)
{
	twi_wakup_msg(1,ret);
	twi_wakup_sem_post(1);
	return;
}


/*
****************************************************************************************************
*
*  FunctionName:           twi1_wakup_callback
*
*  Description:
*                twi bus 1的回调函数
*  Parameters:
*      ret :   返回值
*
*  Return value:
*           无。
*  Notes:
*
****************************************************************************************************
*/
static void twi2_wakup_callback(__s32 ret)
{
	twi_wakup_msg(2,ret);
	twi_wakup_sem_post(2);
	return;
}


/*
****************************************************************************************************
*
*  FunctionName:           twi_init
*
*  Description:
*               根据板级信息初始化各个twi控制器，ccmu和pin的配置在bsp层。申请信号量等。
*  Parameters:
*           无
*
*  Return value:
*          成功返回EPDK_OK，失败返回EPDK_FAIL。
*  Notes:
*
****************************************************************************************************
*/
static  __s32 twi_init(void)
{
	__s32  bus = 0;
	__s32  twi_used = 0;

	eLIBs_memset(&twi, 0, TWI_MOD_NUM*sizeof(TWI_SETTING_T));

	/*获取iic的配置参数*/
	esCFG_GetKeyValue("twi0_para", "twi0_used", &twi_used, 1);
	/*如果twi0被使用*/


	if(twi_used)
	{
		bus = 0;
		twi_opera_sem[bus] = esKRNL_SemCreate(1); //初始化为1
		twi_wakup_sem[bus] = esKRNL_SemCreate(0); //初始化为0
		twi[bus].bus_num        = bus;
		twi[bus].sclk_req       = TWI_SCLK_400KHZ;
		twi[bus].poll_flag      = TWI_RW_POLLING_METHOD;//TWI_RW_INTERRUPT_METHOD;
		twi[bus].wakup_callback = twi0_wakup_callback;
		twi[bus].irq_no         = TWI0_IRQ_NO;/* when polling method,irq is invalid */
		twi[bus].irq_flags      = 0;
		twi[bus].irq_prio       = 0;

		BSP_TWI_init(&twi[bus]);
		//register call-back function
		esCLK_MclkRegCb(CSP_CCM_MOD_CLK_APB_TWI0, twi_clk_change[bus]);
	}
	esCFG_GetKeyValue("twi1_para", "twi1_used", &twi_used, 1);
	/*如果twi1被使用*/


	if(twi_used)
	{
		bus = 1;
		twi_opera_sem[bus] = esKRNL_SemCreate(1);
		twi_wakup_sem[bus] = esKRNL_SemCreate(0);
		twi[bus].bus_num        = bus;
		twi[bus].sclk_req       = TWI_SCLK_400KHZ;
		twi[bus].poll_flag      = TWI_RW_POLLING_METHOD;
		twi[bus].wakup_callback = twi1_wakup_callback;
		twi[bus].irq_no         = TWI1_IRQ_NO;/* when polling method,irq is invalid */
		twi[bus].irq_flags      = 0;
		twi[bus].irq_prio       = 0;

		BSP_TWI_init(&twi[bus]);
		//register call-back function
		esCLK_MclkRegCb(CSP_CCM_MOD_CLK_APB_TWI1, twi_clk_change[bus]);
	}

	esCFG_GetKeyValue("twi2_para", "twi2_used", &twi_used, 1);
	/*如果twi2被使用*/


	if(twi_used)
	{
		bus = 2;
		twi_opera_sem[bus] = esKRNL_SemCreate(1);
		twi_wakup_sem[bus] = esKRNL_SemCreate(0);
		twi[bus].bus_num        = bus;
		twi[bus].sclk_req       = TWI_SCLK_400KHZ;
		twi[bus].poll_flag      = TWI_RW_POLLING_METHOD;
		twi[bus].wakup_callback = twi2_wakup_callback;
		twi[bus].irq_no         = TWI2_IRQ_NO;/* when polling method,irq is invalid */
		twi[bus].irq_flags      = 0;
		twi[bus].irq_prio       = 0;

		BSP_TWI_init(&twi[bus]);
		//register call-back function
		esCLK_MclkRegCb(CSP_CCM_MOD_CLK_APB_TWI2, twi_clk_change[bus]);
	}
	return EPDK_OK;
}

/*
****************************************************************************************************
*
*  FunctionName:           twi_exit
*
*  Description:
*               释放资源，删除信号量。
*  Parameters:
*           无
*
*  Return value:
*          成功返回EPDK_OK，失败返回EPDK_FAIL。
*  Notes:
*
****************************************************************************************************
*/
static __s32 twi_exit(void)
{
	__u8 err;
	__u32 i = 0;

	for(i = 0; i< TWI_MOD_NUM; i++)
	{
		if(twi_opera_sem[i])
		{
			esCLK_MclkUnregCb(CSP_CCM_SYS_CLK_APB, twi_clk_change[i]);
			esKRNL_SemDel(twi_opera_sem[i], OS_DEL_ALWAYS, &err);
		}
		if(twi_wakup_sem[i])
		{
			esKRNL_SemDel(twi_wakup_sem[i], OS_DEL_ALWAYS, &err);
		}

		if(twi[i].wakup_callback)
		{
			BSP_TWI_exit(&twi[i]);
		}
	}
	eLIBs_memset(&twi, 0, TWI_MOD_NUM*sizeof(TWI_SETTING_T));

	return EPDK_OK;
}

/*
*********************************************************************************************************
*                             DRIVER MODULE INIT
*
*Description: twi driver module init.
*
*Arguments  : None.
*
*Return     : Always return successful.
*********************************************************************************************************
*/
__s32 DRV_TWI_MInit(void)
{

	eLIBs_memset(&drv_twi, 0, sizeof(__drv_twi_t));

	return twi_init();
}

/*
*********************************************************************************************************
*                             DRIVER MODULE EXIT
*
*Description:
*
*Arguments  : None.
*
*Return     : Moule exit result;
*               == 0    module exit successful;
*               != 0    module exit failed, maybe the module is used by other module.
*********************************************************************************************************
*/
__s32 DRV_TWI_MExit(void)
{
	twi_exit();
	eLIBs_memset(&drv_twi, 0, sizeof(__drv_twi_t));
	return EPDK_OK;
}
/*
*********************************************************************************************************
*                            DRIVER MODULE EXIT
*
*Description:
*
*Arguments  : None.
*
*Return     : Moule exit result;
*               == 0    module exit successful;
*               != 0    module exit failed, maybe the module is used by other module.
*********************************************************************************************************
*/
__mp *DRV_TWI_MOpen(__u32 mid, __u32 mod)
{
	__s32 cpu_sr;



	ENTER_CRITICAL(cpu_sr);
	if(drv_twi.used)
	{
		__wrn("twi driver already openned by someone else!\n");
		EXIT_CRITICAL(cpu_sr);
		return (__mp *)0;
	}
	drv_twi.used = 1;
	EXIT_CRITICAL(cpu_sr);

	drv_twi.mod = mid;
	return (__mp *)&drv_twi;
}

/*
*********************************************************************************************************
*                           DAC DRIVER MODULE EXIT
*
*Description: AVI file parser module exit.
*
*Arguments  : None.
*
*Return     : Moule exit result;
*               == 0    module exit successful;
*               != 0    module exit failed, maybe the module is used by other module.
*********************************************************************************************************
*/
__s32 DRV_TWI_MClose(__mp *mp)
{
	__drv_twi_t   *hTWI = (__drv_twi_t *)mp;




	hTWI->used = 0;

	return EPDK_OK;
}
/*
*********************************************************************************************************
*                           DAC DRIVER MODULE READ
*
*Description: dac driver module read, do nothing.
*
*Arguments  :
*
*Return     :
*
*Note       : may be useful for audio record, to get pcm data;
*********************************************************************************************************
*/
__u32 DRV_TWI_MRead(void *pdata, __u32 size, __u32 n, __mp *mp)
{
	return 0;
}
/*
*********************************************************************************************************
*                           DAC DRIVER MODULE WRITE
*
*Description: dac driver module write, do nothing.
*
*Arguments  :
*
*Return     :
*
*Note       : may be useful for audio play, to write pcm data;
*********************************************************************************************************
*/
__u32 DRV_TWI_MWrite(const void *pdata, __u32 size, __u32 n, __mp *mp)
{
	return 0;
}

/*
*********************************************************************************************************
*                           DAC DRIVER MODULE IO CONTROL
*
*Description: dac driver module IO control.
*
*Arguments  : mp        the handle of the dac driver module;
*             cmd       the command send to dac driver;
*             aux       user define;
*             pbuffer   user define;
*
*Return     :
*********************************************************************************************************
*/
__s32 DRV_TWI_MIoctrl(__mp *mp, __u32 cmd, __s32 aux, void *pbuffer)
{
	__s32 ret = EPDK_OK;

	switch(cmd)
	{

	case DRV_CMD_PLUGIN:
	{
		// twi 0
		drv_twi.hReg[0] = esDEV_DevReg("BUS", "TWI0", &twi_dev_ops, (void *)0);
		if(!drv_twi.hReg[0]) //注册TWI设备节点0
		{
			__wrn("BUS TWI0 registered Error!\n");
			ret = EPDK_FAIL;
		}
		else
		{
			__inf("BUS TWI0 registered Successed!\n");
		}
		//twi 1
		drv_twi.hReg[1] = esDEV_DevReg("BUS", "TWI1", &twi_dev_ops, (void *)1);
		if(!drv_twi.hReg[1]) //注册TWI设备节点1
		{
			__wrn("BUS TWI1 registered Error!\n");
			ret = EPDK_FAIL;
		}
		else
		{
			__inf("BUS TWI1 registered Successed!\n");
		}

		//twi 2
		drv_twi.hReg[2] = esDEV_DevReg("BUS", "TWI2", &twi_dev_ops, (void *)2);
		if(!drv_twi.hReg[2]) //注册TWI设备节点2
		{
			__wrn("BUS TWI2 registered Error!\n");
			ret = EPDK_FAIL;
		}
		else
		{
			__inf("BUS TWI2 registered Successed!\n");
		}

		break;
	}

	case DRV_CMD_PLUGOUT:
	{
		//twi0
		if(drv_twi.hReg[0])
		{
			esDEV_DevUnreg(drv_twi.hReg[0]);
		}
		else
		{
			__wrn("twi0 not plug in\n");
		}
		//twi1
		if(drv_twi.hReg[1])
		{
			esDEV_DevUnreg(drv_twi.hReg[1]);
		}
		else
		{
			__wrn("twi1 not plug in\n");
		}

		//twi2
		if(drv_twi.hReg[2])
		{
			esDEV_DevUnreg(drv_twi.hReg[2]);
		}
		else
		{
			__wrn("twi2 not plug in\n");
		}

		break;
	}

	case DRV_CMD_GET_STATUS:
	{
		ret = drv_twi.used;
		break;
	}

	default:
	{
		ret = EPDK_FAIL;
		__wrn("unknown command!\n");
		break;
	}

	}

	return  ret;
}
