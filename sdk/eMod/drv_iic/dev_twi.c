/*
**********************************************************************************************************************
*											        Melis
*						           the Easy Portable/Player Operation System
*									           iic sub-system
*
*						         (c) Copyright 2010-2012, Steven.ZGJ.China
*											All	Rights Reserved
*
* File    : dev_twi_i.c
* By      : victor
* Version : v2.00
* Data    : 2010-11-16
* Note    : twi设备处理
**********************************************************************************************************************
*/
#include "drv_twi_i.h"//semaphore

extern __krnl_event_t     *twi_opera_sem[TWI_MOD_NUM]; // TWI的锁，占用了其他就得等待
extern __krnl_event_t     *twi_wakup_sem[TWI_MOD_NUM]; // TWI通信完成唤醒上层。
extern __u32               twi_flag[TWI_MOD_NUM];//成功为1， 出错为0
extern TWI_SETTING_T   twi[TWI_MOD_NUM];//初始化和退出使用


/* 轮询方式出错执行回调返回-2,也要执行pend动作，立刻返回。*/
#define POLL_CB_ERR_CODE   (-2)

/* iic dev 的hdle */
typedef struct _twi_dev_t
{
	__u32 used;
	__s32 bus_num;

}twi_dev_t;


static __u32     error[TWI_MOD_NUM]  = {0};//记录总线连续的错误
static twi_dev_t twi_bus[TWI_MOD_NUM] = {0};//TWI总线设备句柄

/*
****************************************************************************************************
*
*  FunctionName:           twi_wakup_sem_pend
*
*  Description:
*                   等待唤醒的信号量，跟驱动初始化时传入的post信号量一起使用，当iic通信结束或遇到
*               不知名错误时会post信号量，这时会唤醒等待的程序。
*
*  Parameters:
*       bus_num   :   twi总线号
*       wait_time :   超时返回的时间
*  Return value:
*           传输失败或超时出错返回EPDK_FAIL.被唤醒且成功返回EPDK_OK.
*  Notes:
*
****************************************************************************************************
*/
static __s32 twi_wakup_sem_pend(__s32 bus_num, __u32 wait_time)
{
	__u8 err;

	esKRNL_SemPend(twi_wakup_sem[bus_num], wait_time, &err);
	if(err == OS_TIMEOUT)
	{
		__wrn("twi%d bus timeout", bus_num);
		return EPDK_FAIL;
	}
	else
	{
		if(twi_flag[bus_num] == 1)
		{
			twi_flag[bus_num] = 0;
			return EPDK_OK;
		}
		else
		{
			return EPDK_FAIL;
		}
	}

}

/*
****************************************************************************************************
*
*  FunctionName:           twi_dev_para2twi_para_set
*
*  Description:
*                   外部参数到内部参数的转换。
*
*  Parameters:
*       external :   外部的参数，设置twi传输的基本参数，比如slave地址，地址位数等
*       internal :   内部的参数，同上。
*  Return value:
*           转换成功返回EPDK_OK，失败返回EPDK_FAIL
*  Notes:
*
****************************************************************************************************
*/
static __s32 twi_dev_para2twi_para_set(__twi_dev_para_ex_t *external, TWI_PARA_SET_T *internal)
{
	__s32 i = 0;
	__u32 temp_addr;

	internal->slave_addr = external->slave_addr;
	internal->slave_len  = external->slave_addr_flag;

	if(external->byte_addr_width == 0 )
	{
		internal->data_len = 0;
	}
	else if(external->byte_addr_width == 1)
	{
		internal->data_len = TWI_REG_ADDR_1_BYTE;
	}
	else if(external->byte_addr_width == 2)
	{
		internal->data_len = TWI_REG_ADDR_2_BYTE;
	}
	else if(external->byte_addr_width == 3)
	{
		internal->data_len = TWI_REG_ADDR_3_BYTE;
	}
	else if(external->byte_addr_width == 4)
	{
		internal->data_len = TWI_REG_ADDR_4_BYTE;
	}
	else
	{
		__err("register address error!\n");
		return EPDK_FAIL;
	}
	internal->data_addr = 0;
	if(internal->data_len != 0)
	{
		for(i = internal->data_len - 1; i >= 0; --i )
		{
			//internal->data_addr |= external->byte_addr[i];
			//internal->data_addr <<= (i<<3); //   i*8

			temp_addr = external->byte_addr[i];
			temp_addr <<= (i<<3);	//   i*8
			internal->data_addr |= temp_addr;

			//eLIBs_printf("internal->data_addr = %x\n",internal->data_addr);
		}
	}
	return EPDK_OK;
}

/*
****************************************************************************************************
*
*  FunctionName:           TWI_Lock
*
*  Description:
*                   对某个twi总线上锁，不在open或close时控制，而在ioctrl保护twi传输。
*
*  Parameters:
*       bus_num :   要上锁的twi总线号
*  Return value:
*           无。
*  Notes:
*
****************************************************************************************************
*/
static  void TWI_Lock(__s32 bus_num)
{
	__u8 err;
	esKRNL_SemPend(twi_opera_sem[bus_num], 0, &err);
}

/*
****************************************************************************************************
*
*  FunctionName:           TWI_UnLock
*
*  Description:
*                   对某个twi总线解锁，不在open或close时控制，而在ioctrl保护twi传输。
*
*  Parameters:
*       bus_num :   要解锁的twi总线号
*  Return value:
*           无。
*  Notes:
*
****************************************************************************************************
*/
static  void TWI_UnLock(__s32 bus_num)
{
	esKRNL_SemPost(twi_opera_sem[bus_num]);
	return;
}

/*
****************************************************************************************************
*
*  FunctionName:           twi_send_clk_9pulse
*
*  Description:
*                   对twi总线连续发送9个scl时钟信号，查询sda如果为高电平则退出。
*               用于sda被某些设备长期拉低时用到的处理方式。
*               挂死的表现就是SDA被嵌位在低电平,SDA被拉低应该(肯定)是从机的应答信号ACK所为.
*               需要9个时钟，而且每个时钟循环后，要检测当时钟为高电平时，数据端口是否升为高电平，
*               当它为高电平时设备才能消除挂死的情况.
*  Parameters:
*       bus_num :   twi总线号
*  Return value:
*           发送成功返回EPDK_OK，出错返回EPDK_FAIL.
*  Notes:
*
****************************************************************************************************
*/
static __s32 twi_send_clk_9pulse(__s32 bus_num)
{
	__u32 twi_scl = 1;
	__u32 twi_sda = 0;
	__u32 low = 0;
	__u32 high = 1;
	__u32 i = 0;
	__u32 j = 0;

	if( (bus_num >= TWI_MOD_NUM) || (bus_num < 0) )
	{
		__wrn("twi bus num = %d error!\n", bus_num);
		return EPDK_FAIL;
	}

	if( EPDK_FAIL == BSP_TWI_line_ctrl(bus_num, twi_scl, 1) )//enable
	{
		__wrn("twi line control error!\n");
		return EPDK_FAIL;
	}

	while(j < 10)
	{
		if( BSP_TWI_get_line_status(bus_num, twi_sda)
				&& BSP_TWI_get_line_status(bus_num, twi_sda)
					&& BSP_TWI_get_line_status(bus_num, twi_sda) )
		{
			if(EPDK_FAIL != BSP_TWI_get_line_status(bus_num, twi_sda))
			{
				break;
			}
		}
		//twi_scl -> low
		BSP_TWI_set_line_status(bus_num, twi_scl, low);
		for (i=0; i<100; i++);
		//twi_scl -> high
		BSP_TWI_set_line_status(bus_num, twi_scl, high);
		for (i=0; i<100; i++);
		j++;
	}
	if(BSP_TWI_get_line_status(bus_num, twi_sda))
	{
		__wrn("SDA is HIGH level now,okay. \n");
	}
	else
	{
		__wrn("SDA is still Stuck Low Error,failed. \n");
	}

	BSP_TWI_line_ctrl(bus_num, twi_scl, 0);//disable

	return EPDK_OK;
}

/*
****************************************************************************************************
*
*  FunctionName:           twi_check_error
*
*  Description:
*                  检查读写的返回值，连续出错三次，则发9个scl时钟，检查sda是否为高电平.
*  Parameters:
*       bus_num :   twi总线号
*       ret     :   检查返回值
*  Return value:
*           无。
*  Notes:
*
****************************************************************************************************
*/
static void twi_check_error(__s32 bus_num, __s32 ret)
{
	if (ret == EPDK_FAIL)
	{
		error[bus_num]++;
		if (error[bus_num] >= 3)//累计3次错误，自动发9个clock。
		{
			twi_send_clk_9pulse(bus_num);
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
*  FunctionName:           DEV_TWI_MOpen
*
*  Description:
*                  根据twi总线号，取得twi总线的句柄
*  Parameters:
*       open_arg : 打开参数标识，0,1,2
*           mode :
*  Return value:
*           成功返回句柄，失败返回NULL.
*  Notes:
*
****************************************************************************************************
*/
__hdle DEV_TWI_MOpen(void * open_arg, __u32 mode)
{
	__s32 bus_num = (__s32)open_arg;
	__hdle hTWI = NULL;

	if(bus_num < TWI_MOD_NUM && bus_num >= 0)
	{
		twi_bus[bus_num].used    = 1;
		twi_bus[bus_num].bus_num = bus_num;

		hTWI = (__hdle )&twi_bus[bus_num];

		return hTWI;
	}
	return (__hdle)0;
}

/*
****************************************************************************************************
*
*  FunctionName:           DEV_TWI_MClose
*
*  Description:
*                  根据twi总线号，释放句柄
*  Parameters:
*       bus_num :   twi总线号
*  Return value:
*           成功返回EPDK_OK，失败返回EPDK_FAIL.
*  Notes:
*
****************************************************************************************************
*/
__s32 DEV_TWI_MClose(__hdle hTWI)
{
	twi_dev_t *twi_dev = (twi_dev_t *)hTWI;
	if(twi_dev == NULL)
	{
		return EPDK_FAIL;
	}

	twi_dev->used    =  0;
	twi_dev->bus_num = -1;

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
__u32 DEV_TWI_MRead(void *pdata, __u32 size, __u32 n, __hdle hTWI)
{
	return 0;
}

/*
****************************************************************************************************
*
*  FunctionName:           DEV_TWI_MWrite
*
*  Description:
*                 根据不同的命令，执行不同的动作。
*               读写时，首先获取twi总线锁，再进行具体的读写操作，然后等待传输的完成唤醒等待
*               最后解twi总线锁，退出。
*  Parameters:
*       hTWI :   twi总线句柄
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
__u32 DEV_TWI_MWrite(const void *pdata, __u32 size, __u32 n, __hdle hTWI)
{
	return 0;
}


/*
****************************************************************************************************
*
*  FunctionName:           DEV_TWI_MClose
*
*  Description:
*                 根据不同的命令，执行不同的动作。
*               读写时，首先获取twi总线锁，再进行具体的读写操作，然后等待传输的完成唤醒等待
*               最后解twi总线锁，退出。
*  Parameters:
*       hTWI :   twi总线句柄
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
__s32 DEV_TWI_MIoctrl(__hdle  hTWI, __u32 cmd, __s32 aux, void *pbuffer)
{
	__s32  ret = EPDK_FAIL;
	__s32 bus_num = -1;
	TWI_PARA_SET_T  para;

	twi_dev_t *twi_dev = (twi_dev_t *)hTWI;
	__twi_dev_para_ex_t  *twi_para_ex = (__twi_dev_para_ex_t *)pbuffer;

	eLIBs_memset(&para, 0, sizeof(TWI_PARA_SET_T));
	if(twi_dev == NULL || twi_para_ex == NULL)
	{
		__wrn("hTWI or pbuffer is NULL!\n");
		return EPDK_FAIL;
	}

	bus_num = twi_dev->bus_num;
	if( (bus_num >= TWI_MOD_NUM) || (bus_num < 0))
	{
		__wrn("twi bus error, bus_num = %d\n",bus_num);
		return EPDK_FAIL;
	}

	if(cmd < TWI_SET_SCL_CLOCK)
	{
		ret = twi_dev_para2twi_para_set(twi_para_ex, &para);
		if(ret == EPDK_FAIL)
		{
			__wrn("twi_dev to twi_para err!\n");
			return ret;
		}
	}

	//用锁来保护twi传输的一致性
	TWI_Lock(bus_num);

	switch(cmd)
	{
		case TWI_WRITE_SPEC_RS: //标准的twi写规范，带restart
		{
			para.rw_flag    = TWI_WR_FLAG;
			para.rw_format  = TWI_WRITE_DATA_SPEC_RS;
			ret = BSP_TWI_write(bus_num, &para, twi_para_ex->data, twi_para_ex->byte_count);
			if(ret == EPDK_OK || ret == POLL_CB_ERR_CODE)
			{
				ret = twi_wakup_sem_pend(bus_num, 300); //10ms,wait here when irq;immediately go down when poll
			}
			break;
		}
		case TWI_READ_SPEC_RS: //标准的twi读规范，带restart,第1种读
		{
			para.rw_flag    = TWI_RD_FLAG;
			para.rw_format  = TWI_READ_DATA_SPEC_RS;
			ret = BSP_TWI_read(bus_num, &para, twi_para_ex->data, twi_para_ex->byte_count);
			if(ret == EPDK_OK || ret == POLL_CB_ERR_CODE)
			{
				ret = twi_wakup_sem_pend(bus_num, 300); //10ms,wait here when irq;immediately go down when poll
			}
			break;
		}
		case TWI_READ_EX_NO_RS://新的twi读命令，不带restart，第2种读
		{
			para.rw_flag    = TWI_RD_FLAG;
			para.rw_format  = TWI_READ_DATA_EX_NORS;
			ret = BSP_TWI_read(bus_num, &para, twi_para_ex->data, twi_para_ex->byte_count);
			if(ret == EPDK_OK || ret == POLL_CB_ERR_CODE)
			{
				ret = twi_wakup_sem_pend(bus_num, 300); //10ms,wait here when irq;immediately go down when poll
			}
			break;
		}
		case TWI_READ_EX_STP_RS://新的iic读命令，stop后发restart，第3种读
		{
			para.rw_flag    = TWI_RD_FLAG;
			para.rw_format  = TWI_READ_DATA_EX_STPRS;
			ret = BSP_TWI_read(bus_num, &para, twi_para_ex->data, twi_para_ex->byte_count);
			if(ret == EPDK_OK || ret == POLL_CB_ERR_CODE)
			{
				ret = twi_wakup_sem_pend(bus_num, 300); //10ms,wait here when irq;immediately go down when poll
			}
			break;
		}
		case TWI_SET_SCL_CLOCK: //设置twi的scl 时钟频率。单位为hz。
		{
			twi[bus_num].sclk_req = (__u32)pbuffer;
			if(twi[bus_num].sclk_req > TWI_SCLK_400KHZ)
			{
				twi[bus_num].sclk_req = TWI_SCLK_400KHZ;
			}
			ret = BSP_TWI_set_clock(bus_num, twi[bus_num].sclk_req);
			break;
		}
		default:
			__wrn("unkonw command = %d!\n", cmd);
			ret = EPDK_FAIL;
			break;
	}

	if(cmd != TWI_SET_SCL_CLOCK)//忽略这个命令的错误
	{
		twi_check_error(bus_num, ret);
	}

	TWI_UnLock(bus_num);

	return ret;
}

__dev_devop_t twi_dev_ops =
{
	DEV_TWI_MOpen,
	DEV_TWI_MClose,
	DEV_TWI_MRead,
	DEV_TWI_MWrite,
	DEV_TWI_MIoctrl
};

