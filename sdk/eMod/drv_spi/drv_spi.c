/*
**********************************************************************************************************************
*											        Melis
*						           the Easy Portable/Player Operation System
*									           twi sub-system
*
*						         (c) Copyright 2010-2012, Steven.ZGJ.China
*											All	Rights Reserved
*
* File    : drv_spi.c
* By      : victor
* Version : v2.00
* Data    : 2010-11-16
* Note    :
**********************************************************************************************************************
*/
#include  "drv_spi_i.h"

extern cb_spi_clk_change spi_clk_change[SPI_MOD_NUM];

__krnl_event_t     *spi_opera_sem[SPI_MOD_NUM] ={NULL}; // SPI的锁，占用了其他就得等待
__krnl_event_t     *spi_wakup_sem[SPI_MOD_NUM] ={NULL}; // SPI通信完成唤醒上层。
__u32              spi_flag[SPI_MOD_NUM] = {0};//成功为1， 出错为0

static __spi_info_t   spi[SPI_MOD_NUM] = { 0 };//初始化和退出使用
static __drv_spi_t      drv_spi;//注册设备用
int spi1_full_duplex_en	= 0x00;

/*
****************************************************************************************************
*
*  FunctionName:           spi_wakup_msg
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
static void spi_wakup_msg(__s32 bus_num, __s32 ret)
{
	spi_flag[bus_num] = 0;
	switch(ret)
	{
		case -1:
			__wrn("transfer fail!\n");
			break;

		case -2:
			__wrn("set para failed!\n");
			break;

		case 0:
			spi_flag[bus_num] = 1;
			__inf("Succeed!\n");
			break;

		case 1:
			__wrn("slave mode: data available in the rxFIFO!\n");
			break;

		case 2:
			__wrn("slave mode: chip select is invalid!\n");
			break;

		default:
			__wrn("not define return value!\n");
			break;
	}

	return;
}

/*
****************************************************************************************************
*
*  FunctionName:           spi_wakup_sem_post
*
*  Description:
*                回调函数组成之一，spi通信完成或出错则唤醒读写程序。
*               跟文件dev_spi_i.c的函数spi_wakup_sem_pend一起使用。
*  Parameters:
*      bus_num: spi总线号
*
*  Return value:
*           无。
*  Notes:
*
****************************************************************************************************
*/
static void spi_wakup_sem_post(__s32 bus_num)
{
	//__inf("spi-%d xfer complete!",bus_num);//debug
	esKRNL_SemPost(spi_wakup_sem[bus_num]);
	return;
}

/*
****************************************************************************************************
*
*  FunctionName:           spi0_wakup_callback
*
*  Description:
*                spi bus 0的回调函数
*  Parameters:
*      ret :   返回值
*
*  Return value:
*           无。
*  Notes:
*
****************************************************************************************************
*/
static void spi0_wakup_callback(__s32 ret)
{
	spi_wakup_msg(0, ret);
	spi_wakup_sem_post(0);
	return;
}

/*
****************************************************************************************************
*
*  FunctionName:           spi1_wakup_callback
*
*  Description:
*                spi bus 1的回调函数
*  Parameters:
*      ret :   返回值
*
*  Return value:
*           无。
*  Notes:
*
****************************************************************************************************
*/
static void spi1_wakup_callback(__s32 ret)
{
	spi_wakup_msg(1, ret);
	spi_wakup_sem_post(1);
	return;
}

/*
****************************************************************************************************
*
*  FunctionName:           spi_init
*
*  Description:
*               根据板级信息初始化各个spi控制器，ccmu和pin的配置在bsp层。申请信号量等。
*  Parameters:
*           无
*
*  Return value:
*          成功返回EPDK_OK，失败返回EPDK_FAIL。
*  Notes:
*
****************************************************************************************************
*/
static  __s32 spi_init(void)
{
	__u8  bus = 0;
	__s32 ret = EPDK_FAIL;
	__u32  spi_status = 0;

	eLIBs_memset(&spi, 0, SPI_MOD_NUM*sizeof(__spi_info_t));

	/*获取iic  的配置参数*/
	esCFG_GetKeyValue("spi_global", "spi_used", &spi_status, 1);
	/*如果spi0被使用*/
	if(spi_status&0x1)
	{
		bus = 0;
		spi_opera_sem[bus] = esKRNL_SemCreate(1); //初始化为1
		spi_wakup_sem[bus] = esKRNL_SemCreate(0); //初始化为0

		spi[bus].bus_num		= bus;
		spi[bus].poll_method	= 0;   /* 0:DMA+CPU_INT  1:DMA+CPU_POLL */
		spi[bus].dma_poll		= 1;   /* 0:DMA+CALLBACK 1:DMA+POLL */
		/* 应该在board配置里包含开启哪一路cs */
		spi[bus].num_chipselect	= 1;
		spi[bus].cs_bitmap		= SPI_CHIP_SELECT_CS0;

		spi[bus].master		= 1;
		spi[bus].spi_clk		= 12000000; /* 12MHz */
		spi[bus].config			= SPI_MODE_3_ACTIVE;
		spi[bus].bits_per_word	= 0;/* 8bit for aw1620 */
        spi[bus].dual_output_mode = 1;
		eLIBs_printf(" dual_output_mode = %d\n",spi[bus].dual_output_mode);
		spi[bus].irq_no		= SPI0_IRQ_NUM;
		spi[bus].irq_flags		= 0;
		spi[bus].irq_prio		= 0;

		spi[bus].wakeup_callback = spi0_wakup_callback;

		ret = BSP_SPI_init(&spi[bus]);
		if(ret == -1)
		{
			__u8 err;
			esKRNL_SemDel(spi_opera_sem[bus], OS_DEL_ALWAYS, &err);
			esKRNL_SemDel(spi_wakup_sem[bus], OS_DEL_ALWAYS, &err);
			__wrn("spi[%d]bus initialize failed!\n", bus);
			return EPDK_FAIL;
		}
		//register call-back function
		esCLK_MclkRegCb(CSP_CCM_MOD_CLK_AHB_SPI0, spi_clk_change[bus]);

		/* set register infomation */
		drv_spi.spi_bus[bus].bus_num        = bus;
		drv_spi.spi_bus[bus].cs_bitmap      = spi[bus].cs_bitmap;
	}

	/*如果spi 1被使用*/
	if(spi_status&0x2)
	{
		int slave_en = 0;
		__u32 mode = 1;
		
		if (EPDK_OK == esCFG_GetKeyValue("spi1_para", "slave_en", &slave_en, 1))
		{
			if(slave_en)
			{
				mode	= 0;
				__msg("spi1 work in slave mode!\n");
			}
			else
			{
				mode	= 1;
			}
		}
		else
		{
			mode	= 1;
		}

		if(mode)// 只为master 模式开全双工
		{
			if (EPDK_OK == esCFG_GetKeyValue("spi1_para", "spi1_full_duplex_en", &spi1_full_duplex_en, 1))
			{
				spi1_full_duplex_en	= (spi1_full_duplex_en) ? 1 : 0;// 非零则为1
			}
			else
			{
				spi1_full_duplex_en	= 0;
			}
		}
		else
		{
			spi1_full_duplex_en	= 0;
		}
		
		bus = 1;
		spi_opera_sem[bus]	= esKRNL_SemCreate(1); //初始化为1
		spi_wakup_sem[bus]	= esKRNL_SemCreate(0); //初始化为0

		spi[bus].bus_num		= bus;
		spi[bus].poll_method	= 0;   /* 0:DMA+CPU_INT  1:DMA+CPU_POLL */
		spi[bus].dma_poll 		= 0;   /* 0:DMA+CALLBACK 1:DMA+POLL */
		/* 应该在board配置里包含开启哪一路cs */
		spi[bus].num_chipselect	= 1;
		spi[bus].cs_bitmap		= SPI_CHIP_SELECT_CS0;

		spi[bus].master		= mode;
		spi[bus].spi_clk		= 12000000; /* 10MHz */
		spi[bus].config			= SPI_MODE_3_ACTIVE;
		spi[bus].bits_per_word	= 0;/* 8bit for aw1620 */
        spi[bus].dual_output_mode = 0;
		spi[bus].irq_no		= SPI1_IRQ_NUM;
		spi[bus].irq_flags		= 0;
		spi[bus].irq_prio		= 0;

		spi[bus].wakeup_callback = spi1_wakup_callback;

		ret = BSP_SPI_init(&spi[bus]);
		if(ret == -1)
		{
			__u8 err;
			esKRNL_SemDel(spi_opera_sem[bus], OS_DEL_ALWAYS, &err);
			esKRNL_SemDel(spi_wakup_sem[bus], OS_DEL_ALWAYS, &err);
			__wrn("spi[%d]bus initialize failed!\n", bus);
			return EPDK_FAIL;
		}
		//register call-back function
		esCLK_MclkRegCb(CSP_CCM_MOD_CLK_AHB_SPI1, spi_clk_change[bus]);
		/* set register infomation */
		drv_spi.spi_bus[bus].bus_num        = bus;
		drv_spi.spi_bus[bus].cs_bitmap      = spi[bus].cs_bitmap;
	}

	return EPDK_OK;
}

/*
****************************************************************************************************
*
*  FunctionName:           spi_exit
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
static __s32 spi_exit(void)
{
	__u8 err;
	__u32 i = 0;

	for(i = 0; i< SPI_MOD_NUM; i++)
	{
		if(spi_opera_sem[i])
		{
			esCLK_MclkUnregCb( (CSP_CCM_MOD_CLK_AHB_SPI0+i), spi_clk_change[i]);
			esKRNL_SemDel(spi_opera_sem[i], OS_DEL_ALWAYS, &err);
		}
		if(spi_wakup_sem[i])
		{
			esKRNL_SemDel(spi_wakup_sem[i], OS_DEL_ALWAYS, &err);
		}

		if(spi[i].wakeup_callback)
		{
			BSP_SPI_exit(&spi[i]);
		}
	}

	eLIBs_memset(&spi, 0, SPI_MOD_NUM*sizeof(__spi_info_t));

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
__s32 DRV_SPI_MInit(void)
{
	__inf("drv_spi:Init!\n");

	eLIBs_memset(&drv_spi, 0, sizeof(__drv_spi_t));

	return spi_init();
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
__s32 DRV_SPI_MExit(void)
{
	__inf("drv_spi: Exit!\n");
	spi_exit();
	eLIBs_memset(&drv_spi, 0, sizeof(__drv_spi_t));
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
__mp *DRV_SPI_MOpen(__u32 mid, __u32 mod)
{
	__s32 cpu_sr;

	ENTER_CRITICAL(cpu_sr);
	if(drv_spi.used)
	{
		__wrn("spi driver already openned by someone else!\n");
		EXIT_CRITICAL(cpu_sr);
		return (__mp *)0;
	}
	drv_spi.used = 1;
	EXIT_CRITICAL(cpu_sr);

	drv_spi.mod = mid;
	return (__mp *)&drv_spi;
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
__s32 DRV_SPI_MClose(__mp *mp)
{
	__drv_spi_t   *hSPI = (__drv_spi_t *)mp;

	hSPI->used = 0;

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
__u32 DRV_SPI_MRead(void *pdata, __u32 size, __u32 n, __mp *mp)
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
__u32 DRV_SPI_MWrite(const void *pdata, __u32 size, __u32 n, __mp *mp)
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
__s32 DRV_SPI_MIoctrl(__mp *mp, __u32 cmd, __s32 aux, void *pbuffer)
{
	__s32 ret = EPDK_OK;
	__s32 cpu_sr;
	switch(cmd)
	{
		case DRV_CMD_PLUGIN:
		{
			// spi 0
			ENTER_CRITICAL(cpu_sr);
			drv_spi.busy_cnt++ ;
			EXIT_CRITICAL(cpu_sr);

			drv_spi.hReg[0] = esDEV_DevReg("BUS", "SPI0", &spi_dev_ops, &(drv_spi.spi_bus[0]));
			if(!drv_spi.hReg[0]) //注册SPI设备节点0
			{
				__wrn("BUS SPI0 registered Error!\n");
				ret = EPDK_FAIL;
			}
			else
			{
				__inf("BUS SPI0 registered Successed!\n");
			}
			//spi 1
			drv_spi.hReg[1] = esDEV_DevReg("BUS", "SPI1", &spi_dev_ops, &(drv_spi.spi_bus[1]));
			if(!drv_spi.hReg[1]) //注册SPI设备节点1
			{
				__wrn("BUS SPI1 registered Error!\n");
				ret = EPDK_FAIL;
			}
			else
			{
				__inf("BUS SPI1 registered Successed!\n");
			}
			break;
		}
		case DRV_CMD_PLUGOUT:
		{
			//spi 0
			if(drv_spi.hReg[0])
			{
				esDEV_DevUnreg(drv_spi.hReg[0]);
			}
			else
			{
				__wrn("spi 0 not plug in\n");
			}
			//spi 1
			if(drv_spi.hReg[1])
			{
				esDEV_DevUnreg(drv_spi.hReg[1]);
			}
			else
			{
				__wrn("spi 1 not plug in\n");
			}
			ENTER_CRITICAL(cpu_sr);
			drv_spi.busy_cnt-- ;
			EXIT_CRITICAL(cpu_sr);

			break;
		}
		case DRV_CMD_GET_STATUS:
		{
			ret = drv_spi.busy_cnt;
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

