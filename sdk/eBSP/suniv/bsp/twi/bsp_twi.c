/*
*********************************************************************************************************
*                                                      eBase
*                                           the Abstract of Hardware
*
*                                   (c) Copyright 2006-2010, AW China
*                                                   All Rights Reserved
*
* File        :  bsp_twi.c
* Date        :  2011-01-22
* Author      :  Victor
* Version     :  v1.00
* Description:
*                                   Operation for TWI module,aw1619
* History     :
*      <author>          <time>             <version >          <desc>
*       Victor         2011-01-22              1.0           create this file
*
*********************************************************************************************************
*/
#include "twi_i.h"
//#include <string.h> //memset
#include "twi_debug.h"

static __hTWI twi_adapter[TWI_MODULE_NUM] = {0};

#if 1
static __twi_reg_t *twi_reg;
#endif

static __s32  aw_twi_irq_handler(void * pArg);

/*
****************************************************************************************************
*
*  FunctionName:           aw_twi_start
*
*  Description:
*            发出START信号，清中断标志。供外部接口调用，内部实现。
*           start置位：
*                检测两个条件才向下执行：
*                1. start位为0；(必须检测这个条件，而不能检测中断条件，
*                            因为一旦设置了，中断就会把flag清除，回来这里是瞎等  )
*                2. int flag为1；(在中断方式下不可以使用这个条件，轮询方式下可以)
*                否则认为start发不出去，设定超时报错。
*  Parameters:
*       base_addr   :   twi模块的基地址
*
*  Return value:
*
*  Notes:
*       没有清int flag
****************************************************************************************************
*/
static __s32 aw_twi_start(__u32 base_addr)
{
	__u32 timeout = 0xfff;

	aw_twi_set_start(base_addr);
	while((1 == aw_twi_get_start(base_addr))&&(--timeout));
	if(timeout == 0)
	{
		MSG_WRN("START can't sendout!\n");
		return EBSP_FALSE;
	}
	return EBSP_TRUE;
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_twi_restart
*
*  Description:
*                发出RESTART信号，清中断标志。虽然功能跟start函数相同，
*            另外起名字有助于IIC协议的理解。供外部接口调用，内部实现。
*
*  Parameters:
*      base_addr   :   twi模块的基地址
*
*  Return value:
*           无
*  Notes:
*       清了int flag
****************************************************************************************************
*/
static __s32 aw_twi_restart(__u32 base_addr)
{
	__s32 ret = -1;

	ret = aw_twi_start(base_addr);
	if(ret == EBSP_FALSE)
	{
		return EBSP_FALSE;
	}
	aw_twi_clear_irq_flag(base_addr);
	return EBSP_TRUE;
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_twi_stop
*
*  Description:
*            发出STOP信号，清中断标志。供外部接口调用，内部实现。
*           stop置位：
*                顺序检测三个条件才向下执行：
*                1. stop位为0,
*                2. 状态为0xf8；
*                3. 线控寄存器为0x3a；
*                否则认为stop发不出去，设定超时报错。
*  Parameters:
*       base_addr   :   twi模块的基地址
*
*  Return value:
*          0 ok；-1 failed
*  Notes:
*       调用者检测返回状态，如果为-1必须上报错误。
****************************************************************************************************
*/
static __s32 aw_twi_stop(__u32 base_addr)
{
	__u32 timeout = 0xfff;

	aw_twi_set_stop(base_addr);
	aw_twi_clear_irq_flag(base_addr);

	aw_twi_get_stop(base_addr);/* it must delay 1 nop to check stop bit */
	while(( 1 == aw_twi_get_stop(base_addr))&&(--timeout));
	if(timeout == 0)
	{
		MSG_WRN("1.STOP can't sendout!\n");
		return EBSP_FALSE;
	}

	timeout = 0x7ff;
	while((TWI_STAT_IDLE != readl(base_addr + TWI_STAT_REG))&&(--timeout));
	if(timeout == 0)
	{
		MSG_WRN("2.STOP fail!TWI isn't idle(0xf8)\n");
		return EBSP_FALSE;
	}

	timeout = 0x7ff;
	while((TWI_LCR_IDLE_STATUS != readl(base_addr + TWI_LCR_REG))&&(--timeout));
	if(timeout == 0)
	{
		MSG_WRN("3.STOP can't sendout!\n");
		return EBSP_FALSE;
	}

	return EBSP_TRUE;
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_twi_addr_byte
*
*  Description:
*            发送slave地址，7bit的全部信息，及10bit的第一部分地址。供外部接口调用，内部实现。
*         7bits addr: 7-1bits addr+0 bit r/w
*         10bits addr: 1111_11xx_xxxx_xxxx-->1111_0xx_rw,xxxx_xxxx
*         send the 7 bits addr,or the first part of 10 bits addr
*  Parameters:
*       i2c   :   内部twi资源句柄
*
*  Return value:
*           无
*  Notes:
*
****************************************************************************************************
*/
static void aw_twi_addr_byte(void *i2c)
{
	__hTWI *pTWI =(__hTWI *)i2c;
	__u8 addr = 0;//address
	__u8 tmp  = 0;

	if(pTWI->msg[pTWI->msg_idx].flags & TWI_M_TEN)
	{
		tmp = 0x78 | ( ( (pTWI->msg[pTWI->msg_idx].addr)>>8 ) & 0x03);//0111_10xx,ten bits address--9:8bits
		addr = tmp << 1;//1111_0xx0
		//how about the second part of ten bits addr???
		//Answer: deal at twi_core_process()
	}
	else
	{
		addr = (pTWI->msg[pTWI->msg_idx].addr & 0x7f) << 1;// 7-1bits addr,xxxx_xxx0
	}
	//read,default value is write
	if (pTWI->msg[pTWI->msg_idx].flags & TWI_M_RD)
	{
		addr |= 1;
	}
	//send 7bits+r/w or the first part of 10bits
	aw_twi_put_byte(pTWI->base_addr, &addr);

	return;
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_twi_transfer
*
*  Description:
*            传输数据，初始化计数器，启动start信号后，退出。供外部接口调用，内部实现。
*        轮询方式在read write时必须设定超时退出功能。
*  Parameters:
*       i2c :   内部twi资源句柄
*       num :   msg的数目
*
*  Return value:
*           启动传输成功返回EBSP_TRUE,一般失败返回EBSP_FALSE.轮询方式出错执行回调返回-2.
*  Notes:
*
****************************************************************************************************
*/
static __s32 aw_twi_transfer(void *i2c, __u32 num)
{
	__hTWI *pTWI = (__hTWI *)i2c;
	EBSP_CPSR_REG cpu_sr;
	__u32 retry = 0;
	__s32 ret = EBSP_FALSE;
	__u32 i = 0;

	aw_twi_soft_reset(pTWI->base_addr);
	for(i = 0; i < 100; ++i);//delay

	//test the bus is free,already protect by the semaphore at DEV layer
	while( TWI_STAT_IDLE != aw_twi_query_irq_status(pTWI->base_addr)&&
			TWI_STAT_BUS_ERR != aw_twi_query_irq_status(pTWI->base_addr) &&
			 TWI_STAT_ARBLOST_SLAR_ACK != aw_twi_query_irq_status(pTWI->base_addr) )
	{
		for(i = 0; i < 500; ++i);//delay
		if(retry++ > 3 )
		{
			MSG_WRN("twi bus fault!status = %x\n", aw_twi_query_irq_status(pTWI->base_addr));
			return ret;
		}
	}

	INIT_CRITICAL(cpu_sr);
	ENTER_CRITICAL(cpu_sr);
	pTWI->msg_num = num;
	pTWI->msg_idx = 0;
	pTWI->msg_ptr = 0;
	pTWI->reg_ptr = 0;
	pTWI->status = TWI_XFER_RUNNING;
	EXIT_CRITICAL(cpu_sr);

	if(!pTWI->poll_flag)
	{
		aw_twi_enable_irq(pTWI->base_addr);//irq method
	}
	aw_twi_disable_ack(pTWI->base_addr);//disabe ACK
	aw_twi_set_EFR(pTWI->base_addr, 0);//set the special function register,default:0.

	ret = aw_twi_start(pTWI->base_addr);//START signal,don't clear int flag
	if(ret == EBSP_FALSE)
	{
		aw_twi_soft_reset(pTWI->base_addr);
		return EBSP_FALSE;/* START signal can't sendout */
	}

	//do the transfer @interrupt handler,wakup upper layer by callback
	if(pTWI->poll_flag)//poll method
	{
		i = 0;
		while(1)
		{
			ret = aw_twi_irq_handler(pTWI);//call back function set status
			i++;
			if(pTWI->status == TWI_XFER_IDLE)/* call wakup sem post,need pend outside */
			{
				if(ret == EBSP_FALSE)
				{
					ret = -2;/* poll method error! */
					MSG_WRN("twi poll method error.\n");
				}
				break;
			}
			else if(i > 0xfffff)/* haven't call wakup sem post,need't pend outside */
			{
				MSG_WRN("twi poll method overtime,cycle = %x \n", i);
				ret = EBSP_FALSE;
				break;
			}
		}
	}
	else
	{
		ret = EBSP_TRUE;//interrupt method
	}

	return ret;
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_twi_master_complete
*
*  Description:
*             调用外部传入的回调函数，唤醒上层休眠的线程。
*         处理成功返回EBSP_TRUE，逻辑错误返回EBSP_FALSE。TWI线路错误返回相应出错代码。
*  Parameters:
*       i2c :   内部twi资源句柄
*       ret :   返回值。
*
*  Return value:
*           成功返回EBSP_TRUE，失败返回EBSP_FALSE.
*  Notes:
*
****************************************************************************************************
*/
static __s32 aw_twi_master_complete(void *i2c, __s32 err)
{
	__hTWI *pTWI = (__hTWI *)i2c;
	__s32 ret = EBSP_FALSE;

	pTWI->msg_num = 0;
	pTWI->msg_idx = 0;
	pTWI->msg_ptr = 0;
	pTWI->reg_ptr = 0;
	pTWI->status = TWI_XFER_IDLE;

	if(err == EBSP_TRUE)
	{
		pTWI->wakup_cb(EBSP_TRUE);
		ret = EBSP_TRUE;
	}
	else if(err == EBSP_FALSE)
	{
		pTWI->wakup_cb(EBSP_FALSE);//logic error
		MSG_WRN("Perhaps Logic Error,debug it!\n");
		ret = EBSP_FALSE;
	}
	else
	{
		pTWI->wakup_cb(err);//return the ERROR code, for debug or detect error type
		ret = EBSP_FALSE;
	}
	return ret;
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_twi_core_process
*
*  Description:
*             在transfer函数启动START信号后，后续处理在这个处理函数完成。被中断函数调用。
*         注意中断到来先关闭中断，再查询状态，完成相应操作之后要clear掉中断标志。
*         处理完成或出错调用aw_twi_master_complete唤醒上层
*  Parameters:
*       i2c :   内部twi资源句柄
*
*  Return value:
*           成功返回EBSP_TRUE,失败返回EBSP_FALSE.
*  Notes:
*
****************************************************************************************************
*/
static __s32 aw_twi_core_process(void *i2c)
{
	__hTWI *pTWI = (__hTWI *)i2c;
	__u32 base_addr = pTWI->base_addr;
	__s32 ret = EBSP_FALSE;
	__s32  err_code = 0;
	__u8  state = 0;
	__u8  tmp   = 0;

	state = aw_twi_query_irq_status(base_addr);

	TWI_DBG(" state = %x\n", state);
	switch(state)
	{
	case 0xf8: /* On reset or stop the bus is idle, use only at poll method */
		{
			err_code = 0xf8;
			goto err_out;
		}
	case 0x08: /* A START condition has been transmitted */
	case 0x10: /* A repeated start condition has been transmitted */
		{
			aw_twi_addr_byte(pTWI);//send slave address
			break;
		}
	case 0xd8://second addr has transmitted,ACK not received!
	case 0x20: /* SLA+W has been transmitted; NOT ACK has been received */
		{
			err_code = 0x20;
			goto err_out;
		}
	case 0x18: /* SLA+W has been transmitted; ACK has been received */
		{
			//if any,send second part of 10 bits addr
			if (pTWI->msg[pTWI->msg_idx].flags & TWI_M_TEN)
			{
				tmp = pTWI->msg[pTWI->msg_idx].addr & 0x7f;  //the remaining 8 bits of address
				aw_twi_put_byte(base_addr, &tmp); // case 0xd0:
				break;
			}
			//for 7 bit addr, then directly send data byte--case 0xd0:
		}
	case 0xd0: //second addr has transmitted,ACK received!
	case 0x28: /* Data byte in DATA REG has been transmitted; ACK has been received */
		{
			//write N bytes after read command, then jump to read status
			if (pTWI->msg[pTWI->msg_idx].flags & TWI_M_RFW)//support for special read command
			{
				//send data register complete,then enable the A_ACK and get ready for receiving data
				if( pTWI->reg_ptr == pTWI->reg_addr.len )
				{
					if(pTWI->msg[pTWI->msg_idx].len > 1)//enable A_ACK need it(receive data len) more than 1.
					{
						aw_twi_enable_ack(base_addr);
					}
					pTWI->msg[pTWI->msg_idx].flags &= ~TWI_M_RFW;
					pTWI->reg_ptr = 0;
					aw_twi_clear_irq_flag(base_addr);//trigger the state machine to received data
					goto do_out;// then received data + ack or nack; @case 0x50 or 0x58
				}
				aw_twi_put_byte(base_addr, &pTWI->reg_addr.buf[pTWI->reg_ptr]);
				pTWI->reg_ptr++;
				break;
			}
			else if(pTWI->msg[pTWI->msg_idx].flags & TWI_M_WFW)//support for write SPEC,step1.write data addr register
			{
				if(pTWI->reg_addr.len == pTWI->reg_ptr)
				{
					pTWI->msg[pTWI->msg_idx].flags &= ~TWI_M_WFW;
					pTWI->reg_ptr = 0;
					//after send register address then START send write data
					if (pTWI->msg_ptr < pTWI->msg[pTWI->msg_idx].len)
					{
						aw_twi_put_byte(base_addr, &pTWI->msg[pTWI->msg_idx].buf[pTWI->msg_ptr]);
						pTWI->msg_ptr++;
					}
					goto do_out;
				}
				aw_twi_put_byte(base_addr, &pTWI->reg_addr.buf[pTWI->reg_ptr]);
				pTWI->reg_ptr++;
				break;
			}
			//two read format ---send register address first,but register address may be empty!!!okay
			// send data to slave,just received ack and terminal
			if (pTWI->msg_ptr < pTWI->msg[pTWI->msg_idx].len)
			{
				aw_twi_put_byte(base_addr, &pTWI->msg[pTWI->msg_idx].buf[pTWI->msg_ptr]);
				pTWI->msg_ptr++;
				break;
			}

			pTWI->msg_idx++; //the other msg
			pTWI->msg_ptr = 0;
			if (pTWI->msg_idx == pTWI->msg_num)
			{
				//write operation--1--both 7 bits and 10 bits addr are okay!
				err_code = EBSP_TRUE;//Success,wakeup the thread
				goto ok_out;
			}
			else if((pTWI->msg[pTWI->msg_idx].flags & TWI_M_STO_RS)
				&&(pTWI->msg_idx < pTWI->msg_num))//read operation--3--the flag is temporary not defined.
			{   /* stop + clear flag,then set start(restart):0x28->0xf8->0x08 */
				ret = aw_twi_stop(base_addr);// 0x28->0xf8   ;   if AWxx has stop flag, judge@stop ,
				if(ret == EBSP_FALSE)
				{
					err_code = -3;
					goto stop_err;/* STOP can't sendout */
				}
				ret = aw_twi_start(base_addr);//0xf8->0x08; in the stop process judge the msg num,then start the second msg.
				if(ret == EBSP_FALSE)
				{
					err_code = -2;
					goto err_out;/* START can't sendout */
				}
			}
			else if(pTWI->msg_idx < pTWI->msg_num)//for restart pattern
			{
				ret = aw_twi_restart(base_addr);/*read operation --1--okay */
				if(ret == EBSP_FALSE)
				{
					err_code = -2;
					goto err_out;/* START can't sendout */
				}
			}
			else
			{
				err_code = EBSP_FALSE;//err,wakeup the thread
				goto err_out;
			}
			break;
		}
	case 0x30: /* Data byte in I2CDAT has been transmitted; NOT ACK has been received */
		{
			if(pTWI->msg_ptr == pTWI->msg[0].len)
			{
				MSG_WRN("Last byte send,but no ack!\n");
			}
			else
			{
				MSG_WRN("already send %d bytes\n", pTWI->msg_ptr);
			}
			err_code = 0x30;//err,wakeup the thread
			goto err_out;
		}
	case 0x38: /* Arbitration lost during SLA+W, SLA+R or data bytes */
		{
			err_code = 0x38;//err,wakeup the thread
			goto err_out;
		}
	case 0x40: /* SLA+R has been transmitted; ACK has been received */
		{
			//with Restart,needn't to send second part of 10 bits addr,refer- "I2C-SPEC v2.1"

			//read operation--2--,no restart only read command.
			//support for 7 bits adrr, but 10 bits addr is UNKNOWN--FIXME--
			if (pTWI->msg[pTWI->msg_idx].flags & TWI_M_RFW)
			{
				 if( pTWI->reg_ptr == pTWI->reg_addr.len )//len = 0;specail case
				 {
					//with zero byte
					if(pTWI->msg[pTWI->msg_idx].len > 1)//enable A_ACK need it(receive data len) more than 1.
					{
						aw_twi_enable_ack(base_addr);
					}
					pTWI->msg[pTWI->msg_idx].flags &= ~TWI_M_RFW;
					pTWI->reg_ptr = 0;
					aw_twi_clear_irq_flag(base_addr);//trigger the state machine to received data
					break;// then received data + ack or nack; @case 0x50 or 0x58
				 }
				 aw_twi_set_EFR(base_addr, pTWI->reg_addr.len);
				 //write N bytes after read command, then jump to read status
				 aw_twi_put_byte(base_addr, &pTWI->reg_addr.buf[pTWI->reg_ptr]);
				 pTWI->reg_ptr++;
				//then interrupt come in ,and jump to case 0x28:
				break;
			}
			else if(pTWI->msg[pTWI->msg_idx].len > 1)//enable A_ACK need it(receive data len) more than 1.
			{
				//send register addr complete,then enable the A_ACK and get ready for receiving data
				aw_twi_enable_ack(base_addr);
				aw_twi_clear_irq_flag(base_addr);//jump to case 0x50
			}
			else if(pTWI->msg[pTWI->msg_idx].len == 1)
			{
				aw_twi_clear_irq_flag(base_addr);//jump to case 0x58:
			}
			break;
		}
	case 0x48: /* SLA+R has been transmitted; NOT ACK has been received */
		{
			err_code = 0x48;//err,wakeup the thread
			goto err_out;
		}
	case 0x50: /* Data bytes has been received; ACK has been transmitted */
		{
			/* receive first data byte */
			if (pTWI->msg_ptr < pTWI->msg[pTWI->msg_idx].len)
			{
				//more than 2 bytes, the last byte need not to send ACK
				if( (pTWI->msg_ptr + 2) == pTWI->msg[pTWI->msg_idx].len )
				{
					aw_twi_disable_ack(base_addr);/* 2011-01-07,last byte no ACK */
				}
				/* 0x40(spec read) or 0x28(specail read) clear flag and data comming,get data then clear flag */
				aw_twi_get_byte(base_addr, &pTWI->msg[pTWI->msg_idx].buf[pTWI->msg_ptr]);
				pTWI->msg_ptr++;

				break;
			}
			//err process, the last byte should be @case 0x58:
			err_code = EBSP_FALSE;//err, wakeup the thread
			goto err_out;
		}
	case 0x58: /* Data byte has been received; NOT ACK has been transmitted */
		{
			if ( pTWI->msg_ptr == pTWI->msg[pTWI->msg_idx].len - 1 ) //received the last byte
			{
				aw_twi_get_last_byte(base_addr, &pTWI->msg[pTWI->msg_idx].buf[pTWI->msg_ptr]);
				pTWI->msg_idx++;
				pTWI->msg_ptr = 0;
				if (pTWI->msg_idx == pTWI->msg_num)
				{
					err_code = EBSP_TRUE; // succeed,wakeup the thread
					goto ok_out;
				}
				else
				{
					err_code = EBSP_FALSE;//err, wakeup the thread
					goto err_out;
				}
			}
			else
			{
				err_code = 0x58;
				goto err_out;
			}
		   // break;
		}
	case 0x00: /* Bus error during master or slave mode due to illegal level condition */
		{
			err_code = 0xff;
			goto err_out;
		}
	default:
		{
			err_code = state;
			goto err_out;
		}
	}
	pTWI->debug_state = state;/* just for debug */
	return ret;

ok_out:
err_out:
	ret = aw_twi_stop(base_addr);
	if(ret == EBSP_FALSE)
	{
		MSG_WRN("STOP failed!\n");
	}
stop_err:
	ret = aw_twi_master_complete(pTWI, err_code);//err,wakeup the thread

do_out:
	pTWI->debug_state = state;/* just for debug */
	return ret;
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_twi_irq_handler
*
*  Description:
*
*         先关闭中断，处理完后，开中断。
*
*  Parameters:
*       pArg :   中断传入的参数，在init函数申请绑定中断处理函数。
*
*  Return value:
*           无。
*  Notes:
*
****************************************************************************************************
*/
static __s32  aw_twi_irq_handler(void * pArg)
{
	__hTWI *pTWI = (__hTWI *)pArg;
	__s32 ret = EBSP_FALSE;

	if(!aw_twi_query_irq_flag(pTWI->base_addr))
	{
		if(pTWI->poll_flag)
		{
			TWI_DBG("poll method!\n");
		}
		else
		{
			MSG_WRN("unknown interrupt!");
		}
		return ret = EBSP_FALSE;
	}
	//close irq
	aw_twi_disable_irq(pTWI->base_addr);
	//twi core process
	ret = aw_twi_core_process(pTWI);
	//open irq only when twi is transfering,otherwise,disable irq
	if((pTWI->status != TWI_XFER_IDLE) && (!pTWI->poll_flag))
	{
		aw_twi_enable_irq(pTWI->base_addr);
	}
	return ret;
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_twi_set_gpio
*
*  Description:
*
*         设置TWI模块的输出pin脚。
*
*  Parameters:
*       busnum : 根据总线号选择pin脚。
*       group :  gpio的输出组，可能一个模块有几个输出组。
*       ctl    : 0：关闭；1：开启。
*
*  Return value:
*           无。
*  Notes:
*
****************************************************************************************************
*/
static __s32 aw_twi_set_gpio(__s32 bus_num, __u32 ctl)
{
	__s32 ret;
	user_gpio_set_t  gpio_set[2];
	char  *para[] = {"twi0_para", "twi1_para","twi2_para"};

	if(ctl == 1)
	{
		ret = OSAL_Script_FetchMainKey_GPIO_Data(para[bus_num], (void *)gpio_set, 2);
		if(!ret)
		{
			twi_adapter[bus_num].hpin = OSAL_GPIO_Request(gpio_set, 2);
		}else
		{
			MSG_WRN("twi%d request gpio failed!\n", bus_num);
			return EBSP_FALSE;
		}
	}
	else if(ctl == 0)
	{
		if(twi_adapter[bus_num].hpin == NULL)
		{
			return EBSP_FALSE;
		}

		OSAL_GPIO_Release(twi_adapter[bus_num].hpin, 0);
	}

	return EBSP_TRUE;
}

/*
****************************************************************************************************
*
*  FunctionName:           aw_twi_set_sysclk
*
*  Description:
*
*         设置TWI模块的APB时钟。
*
*  Parameters:
*       busnum : 根据总线号选择TWI模块的APB时钟。
*       ctl    : 0：关闭；1：开启。
*
*  Return value:
*           无。
*  Notes:
*
****************************************************************************************************
*/
static __s32 aw_twi_set_sysclk(__s32 bus_num, __u32 ctl)
{
	__hdle hclk = NULL;
	CSP_CCM_modClkNo_t mod_id[TWI_MODULE_NUM] = {CSP_CCM_MOD_CLK_APB_TWI0,CSP_CCM_MOD_CLK_APB_TWI1,CSP_CCM_MOD_CLK_APB_TWI2};

	 if(ctl == 0)
	 {
		 if(twi_adapter[bus_num].hclk == NULL)
		 {
			 return EBSP_FALSE;
		 }
	 }
	 else if(ctl == 1)
	 {
		 hclk = OSAL_CCMU_OpenMclk(mod_id[bus_num]);
		 if(hclk == NULL)
		 {
			 MSG_WRN("requset twi clock handle fail!\n");
			 return EBSP_FALSE;
		 }
		 twi_adapter[bus_num].hclk = hclk;// for release
		 OSAL_CCMU_SetMclkSrc(hclk, CSP_CCM_SYS_CLK_APB); /* must set clock src */

		 //for reset
		 {
			__u32 *base;
		__u32  data;

		base = (__u32 *)0xf1c202d0;
		data = *base;

		if(bus_num == 0)
		{
			data |= 1<<16;
		}
		else if(bus_num == 1)
		{
			data |= 1<<17;
		}
		else
		{
			data |= 1<<18;
		}

		*base = data;

		 }


	 }
	 else
	 {
		 MSG_WRN("cmd = %d is undefined!\n", ctl);
		 return EBSP_FALSE;
	 }

	 OSAL_CCMU_MclkOnOff(twi_adapter[bus_num].hclk, ctl);

	 if(ctl == 0)
	 {
		 OSAL_CCMU_CloseMclk(twi_adapter[bus_num].hclk);
	 }

	 return EBSP_TRUE;
}


/*
****************************************************************************************************
*
*  FunctionName:           aw_twi_set_reg_data_addr
*
*  Description:
*
*         设置slave的寄存器数据地址。适合于一个msg的情况。写SPEC和读特殊方式需要借助这个函数设置。
*         先发高地址，再发低地址。高地址放在[0],低地址放在[1]，[2]
*  Parameters:
*       twi           : twi内部资源句柄
*       reg_data_addr : 寄存器数据地址
*       reg_data_len  ：寄存器数据地址长度，1,2,3或者0
*  Return value:
*           无。
*  Notes:
*
****************************************************************************************************
*/
static void aw_twi_set_reg_data_addr(void *i2c, __u32 reg_addr, __u8 reg_addr_len)
{
	__hTWI *pTWI = (__hTWI *)i2c;

	//TWI_DBG("register address length = %d\n", reg_addr_len);

	switch(reg_addr_len)
	{
		case TWI_DATA_REG_1_BYTE:
			pTWI->reg_addr.len = 1;
			pTWI->reg_addr.buf[0] = reg_addr;
			pTWI->reg_addr.buf[1] = 0;
			pTWI->reg_addr.buf[2] = 0;
			break;
		case TWI_DATA_REG_2_BYTE:
			pTWI->reg_addr.len = 2;
			pTWI->reg_addr.buf[0] = reg_addr >> 8;
			pTWI->reg_addr.buf[1] = reg_addr;
			pTWI->reg_addr.buf[2] = 0;
			break;
		case TWI_DATA_REG_3_BYTE:
			pTWI->reg_addr.len = 3;
			pTWI->reg_addr.buf[0] = reg_addr >> 16;
			pTWI->reg_addr.buf[1] = reg_addr >> 8;
			pTWI->reg_addr.buf[2] = reg_addr;
			break;
		case TWI_DATA_REG_4_BYTE:
			pTWI->reg_addr.len = 4;
			pTWI->reg_addr.buf[0] = reg_addr >> 24;
			pTWI->reg_addr.buf[1] = reg_addr >> 16;
			pTWI->reg_addr.buf[2] = reg_addr >> 8;
			pTWI->reg_addr.buf[3] = reg_addr;
			break;
		case TWI_DATA_REG_0_BYTE:
			pTWI->reg_addr.len    = 0;
			pTWI->reg_addr.buf[0] = 0;
			pTWI->reg_addr.buf[1] = 0;
			pTWI->reg_addr.buf[2] = 0;
			break;
		default:
			MSG_WRN("register address length error!\n");
			break;
	}

	return;
}

/*
****************************************************************************************************
*
*  FunctionName:           BSP_TWI_init
*
*  Description:
*           完成TWI的基本初始化功能，调用内部接口函数，配置寄存器，比如打开总线，设置PIN脚和APB clock，
*        设置twi模块时钟，软复位等。传入虚拟地址，根据中断号申请中断处理函数。可供上层init初始化函数。
*
*  Parameters:
*       ioremap   :   虚拟地址
*       twi       :   外部的资源句柄
*  Return value:
*           初始化成功返回0，失败返回-1。
*  Notes:
*
****************************************************************************************************
*/
__s32 BSP_TWI_init(TWI_SETTING_T *twi)
{
	__u32  apb_clk = 0;//from internal
	__s32  bus_num = 0;
	__hTWI *htwi = NULL;
	EBSP_CPSR_REG cpu_sr;
	__u32 ioremap = 0;
	INIT_CRITICAL(cpu_sr);

	if(NULL == twi)
	{
		MSG_ERR("twi pointer is NULL!\n");
		goto err_out1;
	}

	if( (twi->bus_num > TWI_MODULE_NUM-1) && (twi->bus_num < 0) )
	{
		MSG_ERR("Bus num =[0,%d];check it!\n", (TWI_MODULE_NUM-1));
		goto err_out1;
	}



	if(twi->bus_num == 0)
	{
		ioremap = TWI0_BASE_ADDR;
	}
	else if(twi->bus_num == 1)
	{
		ioremap = TWI1_BASE_ADDR;
	}
	else
	{
		ioremap = TWI2_BASE_ADDR;
	}
	ioremap = (__u32)OSAL_io_remap(ioremap, 1024);

#if 1
	twi_reg = (__twi_reg_t *)ioremap;
#endif

	ENTER_CRITICAL(cpu_sr);
	bus_num = twi->bus_num;
	memset(&twi_adapter[bus_num], 0, sizeof(__hTWI));
	htwi = &twi_adapter[bus_num];
	twi_adapter[bus_num].actived   = 1;
	twi_adapter[bus_num].busnum    = bus_num;
	twi_adapter[bus_num].base_addr = ioremap;
	twi_adapter[bus_num].status    = TWI_XFER_IDLE;
	twi_adapter[bus_num].poll_flag = twi->poll_flag;
	if(twi->wakup_callback)
	{
		twi_adapter[bus_num].wakup_cb = twi->wakup_callback;
	}
	else
	{
		MSG_ERR("wakup_callback is NULL!\n");
		EXIT_CRITICAL(cpu_sr);
		goto err_out2;
	}
	EXIT_CRITICAL(cpu_sr);

	// enable GPIO pin
	if(EBSP_FALSE == aw_twi_set_gpio(bus_num, 1))
	{
		MSG_ERR("twi set gpio fail!\n");
		goto err_out2;
	}

	// enable APB clk
	if(EBSP_FALSE == aw_twi_set_sysclk(bus_num, 1))
	{
		MSG_ERR("twi set sys clock fail!\n");
		goto err_out3;
	}
	// enable twi bus
	aw_twi_enable_bus(ioremap);

	// set twi module clock
	apb_clk  =  OSAL_CCMU_GetSrcFreq(CSP_CCM_SYS_CLK_APB);
	aw_twi_set_clock(apb_clk, twi->sclk_req, ioremap);
	// soft reset
	aw_twi_soft_reset(ioremap);

	if(!twi->poll_flag)
	{
		__s32 ret = 0;
		//register irq and request irq handler
		ret = OSAL_RegISR(twi->irq_no, twi->irq_flags, aw_twi_irq_handler,
						htwi, sizeof(__hTWI), twi->irq_prio);
		if(ret == EBSP_FALSE)
		{
			MSG_WRN("register irq handler fail!\n");
			goto err_out4;
		}
		OSAL_InterruptEnable(twi->irq_no);
	}

	return EBSP_TRUE;

err_out4:
	// disable twi bus
	aw_twi_disable_bus(ioremap);
	aw_twi_set_sysclk(bus_num, 0);

err_out3:
	aw_twi_set_gpio(bus_num, 0);

err_out2:
	memset(htwi, 0, sizeof(__hTWI));

err_out1:
	return EBSP_FALSE;
}

/*
****************************************************************************************************
*
*  FunctionName:           BSP_twi_exit
*
*  Description:
*           完成TWI的退出清理功能，调用内部接口函数，比如关闭总线，停止时钟，
*        软复位等。取消中断注册，释放twi资源句柄。可供上层exit初始化函数。
*       把apb时钟关闭，释放pin脚。
*  Parameters:
*       bus_num:  twi模块的总线号
*
*  Return value:
*         退出成功返回EBSP_TRUE，失败返回EBSP_FALSE
*  Notes:
*
****************************************************************************************************
*/
__s32 BSP_TWI_exit(TWI_SETTING_T *twi)
{
	__u32 base_addr = 0;

	if( (twi->bus_num > TWI_MODULE_NUM-1) && (twi->bus_num < 0) )
	{
		MSG_ERR("Bus num =[0,%d];check it!\n", (TWI_MODULE_NUM-1));
		return EBSP_FALSE;
	}
	if(twi_adapter[twi->bus_num].actived == 0)
	{
		MSG_ERR("twi bus is inactived.\n");
		return EBSP_FALSE;
	}
	base_addr = twi_adapter[twi->bus_num].base_addr;

	aw_twi_disable_irq(base_addr);

	if(!twi->poll_flag)
	{
		OSAL_InterruptDisable(twi->irq_no);
		//unregister isr
		OSAL_UnRegISR(twi->irq_no, aw_twi_irq_handler, &twi_adapter[twi->bus_num]);
	}

	// disable twi bus
	aw_twi_disable_bus(base_addr);
	// disable APB clk
	aw_twi_set_sysclk(twi->bus_num, 0);
	// disable GPIO pin
	aw_twi_set_gpio(twi->bus_num, 0);

	memset(&twi_adapter[twi->bus_num], 0, sizeof(__hTWI));

	return EBSP_TRUE;
}

/*
****************************************************************************************************
*
*  FunctionName:           BSP_TWI_read
*
*  Description:
*               接收数据，即读操作。读操作要填充i2c的slave地址，寄存器地址，以及选择读的方式。
*           目前支持三种读方式。读规范方式支持7bit和10bit地址。其他两种读方式支持7比特地址。10bit地址
*        尚不明确。
*
*  Parameters:
*            bus_num: twi总线号码
*           para   :  设置的读写命令方式
*            buffer:  接收数据的缓冲区首地址
*            len   :  接收数据的长度。
*  Return value:
*           读启动成功返回EBSP_TRUE，一般失败返回EBSP_FALSE.轮询方式出错执行回调返回-2.
*  Notes:
*
****************************************************************************************************
*/
__s32 BSP_TWI_read(__s32 bus_num, TWI_PARA_SET_T *para, __u8 *buffer, __u32 len)
{
	__hTWI *pTWI = NULL;
	__u32 num = 0;
	__s32 ret = EBSP_FALSE;

	if((bus_num > TWI_MODULE_NUM-1) && (bus_num < 0) )
	{
		MSG_ERR("Bus num =[0,%d];check it!\n", (TWI_MODULE_NUM-1));
		return ret;
	}
	pTWI = &twi_adapter[bus_num];
	if(pTWI->actived == 0)
	{
		MSG_ERR("twi bus is inactived.\n");
		return EBSP_FALSE;
	}

	if(para->rw_flag != TWI_READ_FLAG)
	{
		MSG_ERR(" i2c read method,rw_flag = %d!\n", para->rw_flag);
		return EBSP_FALSE;
	}

	pTWI->status = TWI_XFER_START;//transfer start

	TWI_DBG("RD: Slave Address = %x \n", para->slave_addr);

	switch(para->rw_format)
	{
		case TWI_READ_DATA_RS:
			num = 2;
			//msg- 0,write data address register
			pTWI->msg[0].addr  = para->slave_addr;
			pTWI->msg[0].flags = TWI_M_WR;
			if(para->slave_len == TWI_SLAVE_10BITS_ADDR)
			{
				pTWI->msg[0].flags |= TWI_M_TEN;
			}
			aw_twi_set_reg_data_addr(pTWI, para->data_addr, para->data_len);
			pTWI->msg[0].buf = pTWI->reg_addr.buf;
			pTWI->msg[0].len = pTWI->reg_addr.len;
			//msg- 1,read data
			pTWI->msg[1].addr  = para->slave_addr;
			pTWI->msg[1].flags = TWI_M_RD;
			pTWI->msg[1].buf   = buffer;
			pTWI->msg[1].len   = len;
			break;

		case TWI_READ_DATA_EX_NO_RS:
			num = 1;
			pTWI->msg[0].addr  = para->slave_addr;
			pTWI->msg[0].flags = (TWI_M_RFW|TWI_M_RD) ;//enhance feature register
			if(para->slave_len == TWI_SLAVE_10BITS_ADDR)
			{
				pTWI->msg[0].flags |= TWI_M_TEN;// FIXME---unknown exactly the 10bit address format
			}
			pTWI->msg[0].buf = buffer;
			pTWI->msg[0].len = len;
			aw_twi_set_reg_data_addr(pTWI, para->data_addr, para->data_len); // send data addr register
			break;

		case TWI_READ_DATA_EX_STP_RS:
			num = 2;
			//msg- 0 , write data address register
			pTWI->msg[0].addr  = para->slave_addr;
			pTWI->msg[0].flags = TWI_M_WR;
			if(para->slave_len == TWI_SLAVE_10BITS_ADDR)
			{
				pTWI->msg[0].flags |= TWI_M_TEN;
			}
			aw_twi_set_reg_data_addr(pTWI,para->data_addr, para->data_len);
			pTWI->msg[0].buf = pTWI->reg_addr.buf;
			pTWI->msg[0].len = pTWI->reg_addr.len;
			//msg- 1 , read data
			pTWI->msg[1].addr  = para->slave_addr;
			pTWI->msg[1].flags = (TWI_M_RD|TWI_M_STO_RS);
			pTWI->msg[1].buf   = buffer;
			pTWI->msg[1].len   = len;
			break;

		default:
			MSG_WRN(" i2c read format invalid! rw_format = %d \n",para->rw_format);
			return EBSP_FALSE;
	}

	return  aw_twi_transfer(pTWI, num);
}

/*
****************************************************************************************************
*
*  FunctionName:           BSP_TWI_write
*
*  Description:
*               发送数据，即写操作。写操作要填充i2c的slave地址，寄存器地址，以及选择写方式。
*           目前支持一种写方式。写规范方式支持7bit和10bit地址。
*
*  Parameters:
*           bus_num: twi总线号码
*           para   :  设置的读写命令方式
*            buffer:  发送数据的缓冲区首地址
*            len   :  发送数据的长度
*  Return value:
*           写启动成功返回EBSP_TRUE，一般失败返回EBSP_FALSE.轮询方式出错执行回调返回-2.
*  Notes:
*
****************************************************************************************************
*/
__s32 BSP_TWI_write(__s32 bus_num, TWI_PARA_SET_T *para, const __u8 *buffer, __u32 len)
{
	__hTWI *pTWI = NULL;
	__u32 num = 0;
	__s32 ret = EBSP_FALSE;

	if((bus_num > TWI_MODULE_NUM-1) && (bus_num < 0) )
	{
		MSG_ERR("Bus num =[0,%d];check it!\n", (TWI_MODULE_NUM-1));
		return ret;
	}
	pTWI = &twi_adapter[bus_num];
	if(pTWI->actived == 0)
	{
		MSG_ERR("twi bus is inactived.\n");
		return EBSP_FALSE;
	}

	if(para->rw_flag != TWI_WRITE_FLAG)
	{
		MSG_ERR(" i2c write method,rw_flag = %d\n", para->rw_flag);
		return EBSP_FALSE;
	}

	TWI_DBG("WR: Slave Address = %x \n", para->slave_addr);

	pTWI->status = TWI_XFER_START;//transfer start

	switch(para->rw_format)
	{
		case TWI_WRITE_DATA_RS:
			num = 1;
			pTWI->msg[0].addr = para->slave_addr;
			pTWI->msg[0].flags = (TWI_M_WFW|TWI_M_WR) ;
			if(para->slave_len == TWI_SLAVE_10BITS_ADDR)
			{
				pTWI->msg[0].flags |= TWI_M_TEN ;
			}
			pTWI->msg[0].buf = (__u8 *)buffer;
			pTWI->msg[0].len = len;
			aw_twi_set_reg_data_addr(pTWI, para->data_addr, para->data_len);
			break;

		default:
			MSG_WRN("i2c  write format invalid! rw_format = %d\n",para->rw_format);
			return EBSP_FALSE;
	}

	return aw_twi_transfer(pTWI, num);
}

/*
****************************************************************************************************
*
*  FunctionName:           BSP_TWI_set_clock
*
*  Description:
*              设置工作时钟，scl的时钟。
*  Parameters:
*       busnum    :  twi的总线号
*       sclk_reg : 100000 or 400000即100khz或400khz
*
*  Return value:
*         退出成功返回EBSP_TRUE，失败返回EBSP_FALSE
*  Notes:
*
****************************************************************************************************
*/
__s32 BSP_TWI_set_clock(__s32 bus_num, __u32 sclk_req)
{
	__s32 ret = EBSP_FALSE;
	__u32 base_addr = 0;
	__u32  apb_clk  =  OSAL_CCMU_GetSrcFreq(CSP_CCM_SYS_CLK_APB);
	if((bus_num > TWI_MODULE_NUM-1) && (bus_num < 0) )
	{
		MSG_ERR("Bus num =[0,%d];check it!\n", (TWI_MODULE_NUM-1));
		return ret;
	}
	if(twi_adapter[bus_num].actived == 0)
	{
		MSG_ERR("twi bus is inactived.\n");
		return EBSP_FALSE;
	}
	base_addr = twi_adapter[bus_num].base_addr;

	//get apb_clk
	aw_twi_set_clock(apb_clk, sclk_req, base_addr);
	return EBSP_TRUE;
}

/*
****************************************************************************************************
*
*  FunctionName:           BSP_TWI_get_line_status
*
*  Description:
*               供检测i2c通信出错用，比如SDA或SCL被长期拉低等，通过此接口用户可以知道SDA和SCL的状态，
*           以作出错处理。调用内部函数aw_twi_get_sda和aw_twi_get_scl实现。
*
*  Parameters:
*           bus_num:     TWI模块的总线号
*            sda_scl:  选择SDA或SCL，0：SDA，1：SCL.
*  Return value:
*           返回sda或scl的状态，高电平为1， 低电平为0。错误返回-1。
*  Notes:
*
****************************************************************************************************
*/
__s32 BSP_TWI_get_line_status(__s32 bus_num, __u32 sda_scl)
{
	__s32 ret = EBSP_FALSE;
	__u32 base_addr = 0;

	if((bus_num > TWI_MODULE_NUM-1) && (bus_num < 0) )
	{
		MSG_ERR("Bus num =[0,%d];check it!\n", (TWI_MODULE_NUM-1));
		return ret;
	}
	if(twi_adapter[bus_num].actived == 0)
	{
		MSG_ERR("twi bus is inactived.\n");
		return EBSP_FALSE;
	}
	base_addr = twi_adapter[bus_num].base_addr;

	if(sda_scl)
	{
		ret = aw_twi_get_scl(base_addr);
	}
	else
	{
		ret = aw_twi_get_sda(base_addr);
	}

	return ret;
}

/*
****************************************************************************************************
*
*  FunctionName:           BSP_TWI_set_line_status
*
*  Description:
*           设置SDA或SCL的状态，即拉高或拉低，使用此接口前应该先调用eBSP_twi_usr_ctrl开启用户控制功能。
*        要关闭用户自控twi状态则需要调用外部接口eBSP_twi_self_ctrl。
*
*  Parameters:
*            bus_num    :  twi的总线号
*            sda_scl:  选择SDA或SCL，0：SDA，1：SCL.
*            hi_lo  :  1:高电平；0：低电平
*  Return value:
*           返回sda或scl的状态，高电平为1， 低电平为0。
*  Notes:
*
****************************************************************************************************
*/
__s32 BSP_TWI_set_line_status(__s32 bus_num, __u32 sda_scl, __u32 hi_low)
{
	__s32 ret = EBSP_FALSE;
	__u32 base_addr = 0;

	if((bus_num > TWI_MODULE_NUM-1) && (bus_num < 0) )
	{
		MSG_ERR("Bus num =[0,%d];check it!\n", (TWI_MODULE_NUM-1));
		return ret;
	}
	if(twi_adapter[bus_num].actived == 0)
	{
		MSG_ERR("twi bus is inactived.\n");
		return EBSP_FALSE;
	}

	base_addr = twi_adapter[bus_num].base_addr;

	if(sda_scl)
	{
		aw_twi_set_scl(base_addr, hi_low);
	}
	else
	{
		aw_twi_set_sda(base_addr, hi_low);
	}

	return EBSP_TRUE;
}

/*
****************************************************************************************************
*
*  FunctionName:           BSP_TWI_line_ctrl
*
*  Description:
*               设置SDA或SCL的是否处于受控状态。注意设置是直接开启或关闭SDA或SCL的受控状态，
*            此函数关闭SDA和SCL受控状态，返回自控状态。
*
*  Parameters:
*            bus_num    :  twi的总线号
*            sda_scl:  选择SDA或SCL，0：SDA，1：SCL.
*            ctl    :  0：关闭用户控制，返回自控。1：使能用户控制，用户可以控制SDA或SCL的电平。
*  Return value:
*          成功返回EBSP_TRUE,失败返回EBSP_FALSE.
*  Notes:
*
****************************************************************************************************
*/
__s32 BSP_TWI_line_ctrl(__s32 bus_num, __u32 sda_scl, __u32 ctl)
{
	__s32 ret = EBSP_FALSE;
	__u32 base_addr = 0;

	if((bus_num > TWI_MODULE_NUM-1) && (bus_num < 0) )
	{
		MSG_ERR("Bus num =[0,%d];check it!\n", (TWI_MODULE_NUM-1));
		return ret;
	}
	if(twi_adapter[bus_num].actived == 0)
	{
		MSG_ERR("twi bus is inactived.\n");
		return EBSP_FALSE;
	}

	base_addr = twi_adapter[bus_num].base_addr;

	if(ctl)
	{
		aw_twi_enable_LCR(base_addr, sda_scl);
	}
	else
	{
		aw_twi_disable_LCR(base_addr, sda_scl);
	}

	return EBSP_TRUE;
}

