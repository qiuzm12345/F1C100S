/*
**********************************************************************************************************************
*											        Melis
*						           the Easy Portable/Player Operation System
*									           iic sub-system
*
*						         (c) Copyright 2010-2012, Steven.ZGJ.China
*											All	Rights Reserved
*
* File    : dev_spi_i.c
* By      : victor
* Version : v2.00
* Data    : 2010-12-13
* Note    :
**********************************************************************************************************************
*/
#include "drv_spi_i.h"//semaphore

extern __krnl_event_t     *spi_opera_sem[SPI_MOD_NUM]; // spi的锁，占用了其他就得等待
extern __krnl_event_t     *spi_wakup_sem[SPI_MOD_NUM]; // spi通信完成唤醒上层。
extern __u32 spi_flag[SPI_MOD_NUM];

static __u32 error[SPI_MOD_NUM] = {0};
extern int spi1_full_duplex_en;

/*
****************************************************************************************************
*
*  FunctionName:           spi_wakup_sem_pend
*
*  Description:
*                   等待唤醒的信号量，跟驱动初始化时传入的post信号量一起使用，当spi通信结束或遇到
*               不知名错误时会post信号量，这时会唤醒等待的程序。
*
*  Parameters:
*       bus_num   :   spi总线号
*       wait_time :   超时返回的时间
*  Return value:
*           传输失败或超时出错返回EPDK_FAIL.被唤醒且成功返回EPDK_OK.
*  Notes:
*
****************************************************************************************************
*/
static __s32 spi_wakup_sem_pend(__s32 bus_num, __u32 wait_time)
{
	__u8 err;

	esKRNL_SemPend(spi_wakup_sem[bus_num], wait_time, &err);
	if(err == OS_TIMEOUT)
	{
		__wrn("spi%d bus timeout\n", bus_num);
		return EPDK_FAIL;
	}
	else
	{
		if(spi_flag[bus_num] == 1)
		{
			spi_flag[bus_num] = 0;
			return EPDK_OK;
		}
		else
		{
			spi_flag[bus_num] = 0;
			return EPDK_FAIL;
		}
	}
}


static __s32 __spi_set_work_mode(__u32 *config, __u32 work_mode)
{
	switch(work_mode)
	{
		case DRV_SPI_WORK_MODE0:
			*config |= SPI_MODE_0_ACTIVE;
			break;
		case DRV_SPI_WORK_MODE1:
			*config |= SPI_MODE_1_ACTIVE;
			break;
		case DRV_SPI_WORK_MODE2:
			*config |= SPI_MODE_2_ACTIVE;
			break;
		case DRV_SPI_WORK_MODE3:
			*config |= SPI_MODE_3_ACTIVE;
			break;
		default:
			__wrn("not support work mode = %d\n", work_mode);
			return EPDK_FAIL;
	}
	return EPDK_OK;
}

static __s32 __spi_set_chip_select(__u32 *chipSelsect, __s32 slot_num)
{
	switch(slot_num)
	{
		case DRV_SPI_SLOT_0:
			*chipSelsect |= SPI_CHIP_SELECT_CS0;
			break;
		case DRV_SPI_SLOT_1:
			*chipSelsect |= SPI_CHIP_SELECT_CS1;
			break;
#if 0
		case DRV_SPI_SLOT_2:
			*chipSelsect |= SPI_CHIP_SELECT_CS2;
			break;
		case DRV_SPI_SLOT_3:
			*chipSelsect |= SPI_CHIP_SELECT_CS3;
			break;
#endif
		default:
			__wrn("not support slot_num = %d\n", slot_num);
			return EPDK_FAIL;
	}
	return EPDK_OK;
}

/*
****************************************************************************************************
*
*  FunctionName:           SPI_Lock
*
*  Description:
*                   对某个spi总线上锁，不在open或close时控制，而在ioctrl保护spi传输。
*
*  Parameters:
*       bus_num :   要上锁的spi总线号
*  Return value:
*           无。
*  Notes:
*
****************************************************************************************************
*/
static  void SPI_Lock(__s32 bus_num)
{
	__u8 err;
	esKRNL_SemPend(spi_opera_sem[bus_num], 0, &err);
}

/*
****************************************************************************************************
*
*  FunctionName:           SPI_UnLock
*
*  Description:
*                   对某个spi总线解锁，不在open或close时控制，而在ioctrl保护spi传输。
*
*  Parameters:
*       bus_num :   要解锁的spi总线号
*  Return value:
*           无。
*  Notes:
*
****************************************************************************************************
*/
static  void SPI_UnLock(__s32 bus_num)
{
	esKRNL_SemPost(spi_opera_sem[bus_num]);
	return;
}

/*
****************************************************************************************************
*
*  FunctionName:           spi_check_error
*
*  Description:
*                  检查读写的返回值，连续出错三次，发送错误提示。
*  Parameters:
*       bus_num :   spi总线号
*       ret     :   检查返回值
*  Return value:
*           无。
*  Notes:
*
****************************************************************************************************
*/
static void spi_check_error(__s32 bus_num, __s32 ret)
{
	if (ret == EPDK_FAIL)
	{
		error[bus_num]++;
		if (error[bus_num] >= 3)//累计3次错误，自动发警告提示
		{
			/*出错处理*/
			DebugPrintf("spi continuous read/write error! please check it!\n");
			error[bus_num] = 0;
		}
	}
	else
	{
		error[bus_num] = 0;
	}
	return;
}

/*
****************************************************************************************************
*
*  FunctionName:           DEV_SPI_MOpen
*
*  Description:
*                  根据spi总线号，取得spi总线的句柄
*  Parameters:
*       open_arg : 打开参数标识，0,1,2
*           mode :
*  Return value:
*           成功返回句柄，失败返回NULL.
*  Notes:
*
****************************************************************************************************
*/
__hdle DEV_SPI_MOpen(void * open_arg, __u32 mode)
{
	__spi_dev_t *spi_dev = (__spi_dev_t *)open_arg;

	__hdle hSPI = NULL;
	if(spi_dev == NULL)
	{
		__wrn("spi device open failed,para error!\n");
		return (__hdle)0;
	}
	if( (spi_dev->bus_num < SPI_MOD_NUM) && (spi_dev->bus_num >= 0))
	{
		spi_dev->used = 1;
		hSPI = (__hdle )spi_dev;
		return hSPI;
	}
	return (__hdle)0;
}

/*
****************************************************************************************************
*
*  FunctionName:           DEV_SPI_MClose
*
*  Description:
*                  根据spi总线号，释放句柄
*  Parameters:
*       bus_num :   spi总线号
*  Return value:
*           成功返回EPDK_OK，失败返回EPDK_FAIL.
*  Notes:
*
****************************************************************************************************
*/
__s32 DEV_SPI_MClose(__hdle hSPI)
{
	__spi_dev_t *spi_dev = (__spi_dev_t *)hSPI;
	if(spi_dev == NULL)
	{
		return EPDK_FAIL;
	}
	spi_dev->used    =  0;
   // spi_dev->bus_num = -1;//can't set this!!!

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
__u32 DEV_SPI_MRead(void *pdata, __u32 size, __u32 n, __hdle hSPI)
{
	__inf("dev_spi_mread: do nothing!\n");
	return 0;
}

/*
****************************************************************************************************
*
*  FunctionName:           DEV_SPI_MWrite
*
*  Description:
*                 根据不同的命令，执行不同的动作。
*               读写时，首先获取spi总线锁，再进行具体的读写操作，然后等待传输的完成唤醒等待
*               最后解spi总线锁，退出。
*  Parameters:
*       hSPI :   spi总线句柄
*       cmd :    命令
*       aux :    辅助命令
*       pbuffer: 命令内容
*
*  Return value:
*
*  Notes:
*
****************************************************************************************************
*/
__u32 DEV_SPI_MWrite(const void *pdata, __u32 size, __u32 n, __hdle hSPI)
{
	__inf("dev_spi_mwrite: do nothing!\n");
	return 0;
}

/*
****************************************************************************************************
*
*  FunctionName:           DEV_SPI_MClose
*
*  Description:
*                 根据不同的命令，执行不同的动作。
*               读写时，首先获取spi总线锁，再进行具体的读写操作，然后等待传输的完成唤醒等待
*               最后解spi总线锁，退出。
*  Parameters:
*       hSPI :   spi总线句柄
*       cmd :    命令
*       aux :    辅助命令
*       pbuffer: 命令内容
*
*  Return value:
*           成功返回EPDK_OK，失败返回EPDK_FAIL.
*  Notes:
*
****************************************************************************************************
*/
__s32 DEV_SPI_MIoctrl(__hdle  hSPI, __u32 cmd, __s32 aux, void *pbuffer)
{
	__s32   ret = EPDK_FAIL;
	__s32   bus_num = -1;
	__spi_dev_t     *spi_dev = (__spi_dev_t *)hSPI;
	__spi_dev_set_xfer_t  *usr_para = (__spi_dev_set_xfer_t *)pbuffer;/*external para,from user*/
	__spi_setting_t  bsp_para;/*internal use,from bsp*/

	eLIBs_memset(&bsp_para, 0, sizeof(__spi_setting_t));
	if((spi_dev == NULL) || (usr_para == NULL))
	{
		__wrn("hSPI or pbuffer is NULL!\n");
		return EPDK_FAIL;
	}
	bus_num = spi_dev->bus_num;
	if( (bus_num >= SPI_MOD_NUM) || (bus_num < 0))
	{
		__wrn("spi[%d] bus is not supportted!\n",bus_num);
		return EPDK_FAIL;
	}
	//用锁来保护spi传输的一致性
	SPI_Lock(bus_num);

	switch(cmd)
	{
		case SPI_DEV_CMD_MASTER_RW: /* master模式下的读写 */
		{
			bsp_para.bus_num = spi_dev->bus_num;
			usr_para->work_slot &= 0xf;
			ret = __spi_set_chip_select(&(bsp_para.chip_select), usr_para->work_slot);
			if(ret == EPDK_FAIL || !(spi_dev->cs_bitmap & bsp_para.chip_select))
			{
				goto err_out;/*not support this device*/
			}
			bsp_para.bits_per_word = 0;

			if((bsp_para.bus_num == 1) && (0x01 ==spi1_full_duplex_en))
			{
				bsp_para.config |= 0x20;
			}
			__spi_set_work_mode(&(bsp_para.config), usr_para->work_mode);/*just set work mode*/
			bsp_para.spi_clk = usr_para->work_clk;
			ret = BSP_SPI_master_txrx(&bsp_para, usr_para->tx_addr, usr_para->tx_count, usr_para->rx_addr, usr_para->rx_count);

			if(ret != EPDK_OK)
			{
				DebugPrintf("spi xfer error,error code = %d\n", ret);
			}
			if(ret != -3)
			{
				ret = spi_wakup_sem_pend(bus_num, 300); //5ms,wait here when irq;immediately go down when poll
			}
			break;
		}
		case SPI_DEV_CMD_SLAVE_WRITE: /* slave模式下的写，发送数据 */
		{
			bsp_para.bus_num = spi_dev->bus_num;
			usr_para->work_slot &= 0xf;
			ret = __spi_set_chip_select(&(bsp_para.chip_select), usr_para->work_slot);
			if(ret == EPDK_FAIL || !(spi_dev->cs_bitmap & bsp_para.chip_select))
			{
				goto err_out;/*not support this device*/
			}
			bsp_para.bits_per_word = 0;
			__spi_set_work_mode(&(bsp_para.config), usr_para->work_mode);/*just set work mode*/
			ret = BSP_SPI_slave_tx(&bsp_para, usr_para->tx_addr, usr_para->tx_count);
			if(ret != EPDK_OK)
			{
				DebugPrintf("spi xfer error,error code = %d\n", ret);
			}
			if(ret != -3)
			{
				ret = spi_wakup_sem_pend(bus_num, 300); //ms,wait here when irq;immediately go down when poll
			}
			break;
		}
		case SPI_DEV_CMD_SLAVE_READ:/* slave模式下的读，接收数据 */
		{
			bsp_para.bus_num = spi_dev->bus_num;
			usr_para->work_slot &= 0xf;
			ret = __spi_set_chip_select(&(bsp_para.chip_select), usr_para->work_slot);
			if(ret == EPDK_FAIL || !(spi_dev->cs_bitmap & bsp_para.chip_select))
			{
				goto err_out;/*not support this device*/
			}
			bsp_para.bits_per_word = 0;
			__spi_set_work_mode(&(bsp_para.config), usr_para->work_mode);/*just set work mode*/
			ret = BSP_SPI_slave_rx(&bsp_para, usr_para->rx_addr, usr_para->rx_count);
			if(ret != EPDK_OK)
			{
				DebugPrintf("spi xfer error,error code = %d\n", ret);
			}
			if(ret != -3)
			{
				ret = spi_wakup_sem_pend(bus_num, 300); //ms,wait here when irq;immediately go down when poll
			}
			break;
		}
		case SPI_DEV_CMD_NONE: //设置spi的scl 时钟频率。单位为hz。
		{
			__inf("test spi device command!\n");
			break;
		}

        case SPI_DEV_CMD_CHECK_DUAL:
        {
            ret = BSP_SPI_dual_mode_check(bus_num);
            break;
        }
		default:
			__wrn("unkonw command = %d!\n", cmd);
			ret = EPDK_FAIL;
		break;
	}

	if(cmd != SPI_DEV_CMD_NONE)//忽略这个命令的错误
	{
		spi_check_error(bus_num, ret);
	}

err_out:
		SPI_UnLock(bus_num);

	return ret;
}

__dev_devop_t spi_dev_ops =
{
	DEV_SPI_MOpen,
	DEV_SPI_MClose,
	DEV_SPI_MRead,
	DEV_SPI_MWrite,
	DEV_SPI_MIoctrl
};

