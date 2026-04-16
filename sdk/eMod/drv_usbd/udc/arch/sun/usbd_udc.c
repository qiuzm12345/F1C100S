/*
**************************************************************************************************
*                                                                                                *
* MMMMMMMM  MMMMMMM    MMMMMMM  MMMMMMMM    MMMMMMMM       MM      MM    MMMMMMMMMMMMM           *
*    MMM      MMM        MMM      MMM          MM      MM        . MM        MMM        MM       *
*    MMM      MMM        MMM      MMM          MM      MM          MM        MMM        MM.      *
*    MMM      MMM        MMM      MMM          MM    . MM          MM        MMM        MMMM     *
*    MMM      MMM        MMM      MMM          MM      MMMM                  MMM        MM       *
*    MMMMMMMMMMMM        MMM      MMM          MM          MMMM              MMMMMMMMMMM         *
*    MMM      MMM        MMM      MMM          MM              MMMM          MMM          .      *
*    MMM      MMM        MMM      MMM          MM                . MM        MMM          MM     *
*    MMM      MMM        MMM      MMM          .     MM            MMMM      MMM          MMMM   *
*    MMM      MMM        MM        MM                MM            MM.       MMM          MM     *
*    MMM      MMM  .     MM        MM.               MMMM          MM        MMM          MM     *
* MMMMMMMM  MMMMMMM  MM.                MMMMM         MM      MMMM        MMMMMMMMMMMMM.         *
*                                                                                                *
**************************************************************************************************
*/

/*
**************************************************************************************************
*									               USB Device Driver
*
* File        :  usbd_duc.c
* Version     :  V1.0
* By          :  javen
* Data        :  2008-08-25
* description :  operation of usb device controller
* histoy      :
*     2008.12.18   解决了dam中断处理函数残留的bug
*     2008.12.18   加入了usbd buffer管理，目的是解决了req_list频繁malloc的问题
***************************************************************************************************
*/

#include "usb_config.h"
#include "usb_base_types.h"

#include "udc_platform_os.h"
#include "usb_ch9.h"
#include "usb_list.h"
#include "usb_slave_interface.h"
#include "usb_slave_msc.h"

#include "usbd_sys_regs.h"
#include "usbd_udc.h"
//#define USBD_HID_REPORT_LENGTH_1024 //this just for 1663,beause of 1663 usb ip fifo just 2K
static struct env_s env_all;
static __s32 usbd_func = 0;
static struct usb_gadget  my_usb_gadget;
static struct usbd_udc my_usbd_udc;
static struct usb_gadget_ops my_usb_gadget_ops;

static struct usb_ep_ops my_usb_ep_ops;

static struct usbd_udc *the_controller;

static u8 crq_bRequest 			= 0;

static usb_board_info_t board_info_glabol;

static __hdle usbd_bsp_hdle 	= NULL;

static __hdle DMA_Hdle			= NULL;   //申请的dma中断号

//usb时钟管理
static __hdle clock_ahb 		= NULL;
static __hdle clock_phy 		= NULL;

static u8 is_in_bulk  			= 0;          //进入bulk传输
static u8 is_hs_to_fs 			= 0;

static u32 usbd_port_no = 0;     //usb端口号

static const unsigned char TestPkt[54] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xAA,
									 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xEE, 0xEE, 0xEE,
									 0xEE, 0xEE, 0xEE, 0xEE, 0xEE, 0xFE, 0xFF, 0xFF, 0xFF, 0xFF,
									 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x7F, 0xBF, 0xDF,
									 0xEF, 0xF7, 0xFB, 0xFD, 0xFC, 0x7E, 0xBF, 0xDF, 0xEF, 0xF7,
									 0xFB, 0xFD, 0x7E, 0x00};

extern u8  is_usb_audio;
extern u32 FEL_ENDPOINTS;
/* 查询当前操作的是哪个USB端口 */
static __s32 usbd_get_usbd_port(void)
{
	__s32 port = 0;

	ES_FILE *usbm_dev_hadle = NULL;

	/* 打开 hwsc 设备 */
	usbm_dev_hadle = eLIBs_fopen("b:\\HWSC\\hwsc", "r");
	if(usbm_dev_hadle == NULL){
		__wrn("ERR: eLIBs_fopen failed\n");
		return EPDK_FAIL;
	}

	/* 发送加载host命令 */
	port = eLIBs_fioctrl(usbm_dev_hadle, DEV_IOC_USR_GET_CURRENT_PORT, 0, NULL);
	if(port == EPDK_FAIL){
		__inf("ERR: execute DEV_IOC_USR_GET_CURRENT_PORT failed\n");

		eLIBs_fclose(usbm_dev_hadle);
		usbm_dev_hadle = NULL;

		return EPDK_FAIL;
	}

	/* 关闭 hwsc 设备 */
	eLIBs_fclose(usbm_dev_hadle);
	usbm_dev_hadle = NULL;

	return port;
}

/*
*******************************************************************************
*                     GetUsbCtrollerHdle
*
* Description:
*    获得USB device的句柄
*
* Parameters:
*    void
*
* Return value:
*    void
*
* note:
*    void
*
*******************************************************************************
*/
__u32 GetUsbCtrollerHdle(void)
{
	return usbd_bsp_hdle;
}

/*
**********************************************************
*    关USB模块中断
**********************************************************
*/
static void disable_irq_udc(u32 port)
{
	USB_OS_ISR_DISABLE_INT(INTC_IRQNO_USB0);
}

/*
**********************************************************
*    开USB模块中断
**********************************************************
*/
static void enable_irq_udc(u32 port)
{
	USB_OS_ISR_ENABLE_INT(INTC_IRQNO_USB0);
}

/*
*******************************************************************************
*                     open_usb_clock
*
* Description:
*    void
*
* Parameters:
*    void
*
* Return value:
*    void
*
* note:
*    void
*
*******************************************************************************
*/
s32  open_usb_clock(u32 port)
{
	s32  ret = 0, i;
	__u32 USB_AHB_CLK_NO = 0;
	__u32 USB_MOD_CLK_NO = 0;

	USB_AHB_CLK_NO = CSP_CCM_MOD_CLK_AHB_USB;
	USB_MOD_CLK_NO = CSP_CCM_MOD_CLK_USB_PHY;


	//--<1>--开usb sie时钟
	clock_ahb = USB_esCLK_Open(USB_AHB_CLK_NO);
	if(clock_ahb == NULL){
		DMSG_PANIC("usbd_drv: open usb AHB clock failed\n");
		return -1;
	}

	ret = USB_esCLK_OnOff(clock_ahb, CLK_ON);
	if(ret != EPDK_OK){
		DMSG_PANIC("usbd_drv: on usbd AHB clock failed\n");
		return -1;
	}


		//phy reset




	//--<2>--开usb phy时钟
	clock_phy = USB_esCLK_Open(USB_MOD_CLK_NO);
	if(clock_phy == NULL){
		DMSG_PANIC("usbd_drv: open usb AHB clock failed\n");
		return -1;
	}
	esCLK_MclkReset(clock_phy, 1); //add by hot.lee for test   1---> 0

	for(i=0; i<1000; i++);
	ret = USB_esCLK_OnOff(clock_phy, CLK_ON);
	if(ret != EPDK_OK){
		DMSG_PANIC("usbd_drv: on usbd PHY clock failed\n");
		return -1;
	}


	esCLK_MclkReset(clock_phy, 0); //add by hot.lee for test  0 ---->1


	//__log("2,clock:60:%x,2c0:%x\n", (*(volatile unsigned int *)(0xf1c20060)), (*(volatile unsigned int *)(0xf1c202c0)));

	esKRNL_TimeDly(3);

	return 0;
}

/*
*******************************************************************************
*                     close_usb_clock
*
* Description:
*    关usb clock
*
* Parameters:
*    void
*
* Return value:
*    void
*
* note:
*    void
*
*******************************************************************************
*/
s32  close_usb_clock(u32 port)
{
	s32  ret = 0;

	ret = USB_esCLK_OnOff(clock_ahb, CLK_OFF);
	if(ret != EPDK_OK){
		DMSG_PANIC("usbd_drv: off usbd PHY clock failed\n");
		return -1;
	}

	ret = USB_esCLK_Close(clock_ahb);
	if(ret != EPDK_OK){
		DMSG_PANIC("usbd_drv: close usbd AHB clock failed\n");
		return -1;
	}

	ret = USB_esCLK_OnOff(clock_phy, CLK_OFF);
	if(ret != EPDK_OK){
		DMSG_PANIC("usbd_drv: off usbd PHY clock failed\n");
		return -1;
	}

	ret = USB_esCLK_Close(clock_phy);
	if(ret != EPDK_OK){
		DMSG_PANIC("usbd_drv: close usbd PHY clock failed\n");
		return -1;
	}

	return 0;
}


/*
**********************************************************
*   ep 使能
**********************************************************
*/
static void _select_active_ep(u8 ep_index)
{
	USBC_SelectActiveEp(usbd_bsp_hdle, ep_index);
}

/*
**********************************************************
*   获得当前活动端点的信息
**********************************************************
*/
static u8 _get_active_ep(void)
{
	return USBC_GetActiveEp(usbd_bsp_hdle);
}

/*
*******************************************************************************
*                     _select_fifo
*
* Description:
*    通过抽象ep 找到物理ep号和FIFO
*
* Parameters:
*    ep       :  抽象ep
*    index    :  ep 编号
*    fifo_reg :  ep 的fifo
*
* Return value:
*    0  :  成功
*    1  :  失败
* note:
*    无
*******************************************************************************
*/
static int _select_fifo(struct usbd_ep * ep ,u32 * index, u32 *fifo_reg)
{
	if((ep->bEndpointAddress & 0x7F) > USBC_MAX_EP_NUM){
		DMSG_PANIC("ERR: _select_fifo: unkown ep index(%d)\n", (ep->bEndpointAddress & 0x7F));
		return -1;
	}

	*index = ep->bEndpointAddress & 0x7F;
	*fifo_reg = USBC_SelectFIFO(usbd_bsp_hdle, *index);

	return 0;
}

/*
**********************************************************
*   清空等待处理的中断请求
**********************************************************
*/
/*
static void clear_irq_pendding_udc()
{
	USBC_INT_ClearEpPendingAll(usbd_bsp_hdle, USBC_EP_TYPE_TX);
	USBC_INT_ClearEpPendingAll(usbd_bsp_hdle, USBC_EP_TYPE_RX);
	USBC_INT_ClearMiscPendingAll(usbd_bsp_hdle);
}
*/

/*
**********************************************************
*   读取TX 中断pendding
**********************************************************
*/
static inline int read_INT_pendding_tx(struct env_s * env)
{
	//如软INT为空，则更新之
	if(env->int_pendding_regs.reg_int_pendding_tx== 0){
		env->int_pendding_regs.reg_int_pendding_tx = USBC_INT_EpPending(usbd_bsp_hdle, USBC_EP_TYPE_TX);
	}

	return env->int_pendding_regs.reg_int_pendding_tx;
}

/*
**********************************************************
*   读取RX 中断pendding
**********************************************************
*/
static inline int read_INT_pendding_rx(struct env_s * env)
{
	//如软INT为空，则更新之
	if(env->int_pendding_regs.reg_int_pendding_rx == 0){
		env->int_pendding_regs.reg_int_pendding_rx = USBC_INT_EpPending(usbd_bsp_hdle, USBC_EP_TYPE_RX);
	}

	return env->int_pendding_regs.reg_int_pendding_rx;
}

/*
**********************************************************
*   读取USB 中断pendding
**********************************************************
*/
static inline int read_INT_pendding_misc(struct env_s * env)
{
	//如软INT为空，则更新之
	if(env->int_pendding_regs.reg_int_pendding_misc == 0){
		env->int_pendding_regs.reg_int_pendding_misc = USBC_INT_MiscPending(usbd_bsp_hdle);
	}

	return env->int_pendding_regs.reg_int_pendding_misc;
}

//清空某bit
static inline int clear_INT_pendding_bits_tx(struct env_s * env,u8 mask)
{
	return ((env->int_pendding_regs.reg_int_pendding_tx) &= (~mask));
}

static inline int clear_INT_pendding_bits_rx(struct env_s * env,u8 mask)
{
	return ((env->int_pendding_regs.reg_int_pendding_rx) &= (~mask));
}

static inline int clear_INT_pendding_bits_misc(struct env_s * env,u8 mask)
{
	return ((env->int_pendding_regs.reg_int_pendding_misc) &= (~mask));
}

/*
**********************************************************
*   清空所有bit
**********************************************************
*/
static inline void clear_INT_pendding_all(struct env_s * env)
{
	env->int_pendding_regs.reg_int_pendding_misc = 0;
	env->int_pendding_regs.reg_int_pendding_tx = 0;
	env->int_pendding_regs.reg_int_pendding_rx = 0;
}

/*
**********************************************************
*   设备上电       //d+上拉
**********************************************************
*/
static inline void udc_connect_pullup(void)
{
	USBC_Dev_ConectSwitch(usbd_bsp_hdle, USBC_DEVICE_SWITCH_ON);
}

/*
**********************************************************
*   设备掉电
**********************************************************
*/
void udc_connect_pulldown(void)
{
	USBC_Dev_ConectSwitch(usbd_bsp_hdle, USBC_DEVICE_SWITCH_OFF);	//默认为pulldown
}

/*
*******************************************************************************
*                     nuke
*
* Description:
*    销毁ep 请求队列中的所有请求
*
* Parameters:
*    udc :   USB device controller
*    _ep :   目标ep
*
* Return value:
*    无
*
* note:
*    无
*******************************************************************************
*/
static void nuke(struct usbd_udc *udc, struct usb_ep *_ep)
{
	struct usbd_ep * ep = NULL;
	struct usb_request *req = NULL;

	if(udc == NULL || _ep == NULL){
		DMSG_PANIC("PANIC : nuke() : udc = %x, _ep = %x\n", udc , _ep);
		return ;
	}

	if(_ep->usb_ep_extend == NULL){
		DMSG_PANIC("PANIC : nuke() : _ep->usb_ep_extend = %x\n", _ep->usb_ep_extend);
		return ;
	}

	ep = (struct usbd_ep *)_ep->usb_ep_extend;

	//check
	USB_OS_ENTER_CRITICAL(udc->lock);
	if (ep->queue != NULL){
		struct list_head * list_head	= ep->queue;
		struct list_head * list_now 	= NULL;
		struct list_head * list_next 	= NULL;

		//--<1>--queue中有多个成员,删到只剩下头
		if(!list_empty(list_head)){
			list_now = list_head->next;
			while(list_now != list_head){
				list_next = list_now->next;

				//--<3-1>--删除每一个req
				req = (struct usb_request *)(list_now->data);
				if(req && req->wrapper){
					//--<3-2>--删除req的list
					list_del_init(list_now);
					_list_head_free(list_now);
					list_now = NULL;

					//--<3-3>--req callback
					req->status 	= -ECONNRESET;
					req->wrapper	= NULL;
					req->actual 	= 0;
					USB_OS_MEMSET(req->buf, 0, req->length);
					req->complete(_ep, req);
				}else{
					DMSG_PANIC("ERR: nuke req or req->wrapper invalid\n");
				}

				list_now = list_next;
			}
		}

		//--<2>--queue中只有一个成员
		if(list_empty(list_head)){
			req = (struct usb_request *)(list_head->data);
			if(req && req->wrapper){
				_list_head_free(list_head);
				list_head = NULL;
				ep->queue = NULL;

				req->actual 	= 0;
				req->status 	= -ECONNRESET;
				req->wrapper 	= NULL;
				USB_OS_MEMSET(req->buf, 0, req->length);
				req->complete(_ep, req);
			}else{
				DMSG_PANIC("ERR: nuke list_head req or req->wrapper invalid\n");
			}
		}
	}
	USB_OS_CPU_SR_Restore(udc->lock);

	return;
}

/*
*******************************************************************************
*                     done
*
* Description:
*    request 请求处理完成以后，将其从队列中删除并且调用req->req.complete  回调函数
*
* Parameters:
*    _ep   :   目标ep
*    req   :   完成了的request
*    status :  request 完成的状态
*
* Return value:
*    无
*
* note:
*    无
*******************************************************************************
*/
static void done(struct usb_ep *_ep, struct usb_request *req, int status)
{
	//--1--del list_head,del from list
	if(req->wrapper ){
		struct usbd_ep *my_ep = (struct usbd_ep *)(_ep->usb_ep_extend);

		//装载req的list在req做完后应该释放掉
		//在下次queue的时候会重新分配新的list
		//2个buffer就有2个req同时存在，这里只是处理2个req的情况
		if(list_empty(req->wrapper)){ //只有一个req
			my_ep->queue = NULL;
		}else{						  //有多个req,就删除头
			struct list_head  *q = NULL;

			q = my_ep->queue->next;
			list_del_init(req->wrapper);
			my_ep->queue = q;
		}

		_list_head_free(req->wrapper);
		req->wrapper = NULL;
	}else{
		DMSG_PANIC("ERR: done req->wrapper invalid\n");
	}

	//--2--callback
	if (req->status == -EINPROGRESS){
		req->status = status;
	}else{
		status = req->status;
	}

	DMSG_DEDUG("d:(%d,%d,%d)\n", req->status, req->length, req->actual);

	req->complete(_ep, req);
}


/*
**********************************************************
*   设置ep 的状态
**********************************************************
*/
static inline void _set_ep0_state(struct usb_ep *ep,int state)
{
	struct usbd_ep * my_ep = NULL;

	my_ep = (struct usbd_ep *)ep->usb_ep_extend;
	my_ep->dev->ep0state = state;
}

#ifndef USB_MOV_DATA_BY_DMA
/*
***************************************************************
*                             write_fifo
*
* Description:
*     把请求包写到FIFO中
*
* Parameters:
*     ep    :   目标ep
*     req   :   request
*     env   :   全局变量
* Return value:
*     返回是否是最后一个包
* Notes:
*     将尽可能多的请求包写到一个IN端点的FIFO。
*
* 判断是不是最后一个包，并且根据端点的信息设置中断位。
*
* ep0
*    如果是最后一包并且非整包，则设置(0x0012)寄存器的
* 相应位( DataEnd, TxPktRdy)，并且设置ep0的状态。
*    如果是最后一包并且是整包，则设置(0x0012)寄存器的
* 相应位(TxPktRdy)。
*
* ep1-4
* 设置USB_TXCSR(0x0012)寄存器的相应位(TxPktRdy)
* 如果是非整包都被done
*
* History:
*       无
***************************************************************
*/
static int write_fifo(struct usb_ep *ep, struct usb_request *req,struct env_s * env)
{
	u8	*buff          = NULL;
	u32 count          = 0;	    //写入到数据的大小
	u32 this_len       = 0;
	int is_last        = 0;		//是否是最后一个包
	u32 idx            = 0;		//端点索引
	u32 old_ep_index   = 0;     //旧的ep号
	u32 fifo_reg       = 0;		//端点的FIFO
	s32 ret            = 0;

	if(ep == NULL || req == NULL || env == NULL){
		DMSG_PANIC("ERR: write_fifo: input = NULL\n");
		return -1;
	}

	//保存旧的ep
	old_ep_index = _get_active_ep();

	//--<1>--通过ep 找到fifo
	if(_select_fifo((struct usbd_ep *)(ep->usb_ep_extend), &idx, &fifo_reg) != 0){
		DMSG_PANIC("ERR: write_fifo: _select_fifo, failed\n");
		return -1;
	}

	//--<2>--一次向fifo里面至多写512个字节
	buff  = (u8 *)((u32)(req->buf) + (u32)(req->actual));
	count = min(ep->maxpacket, (req->length - req->actual));

	this_len = USBC_WritePacket(usbd_bsp_hdle, fifo_reg, count, buff);

	//--<3>--判断是否为整包
	req->actual += this_len;
	if(req->length == req->actual){
		is_last = 1;
	}else if(this_len != count || (req->length < req->actual)){
		//数据全部被写到fifo, 或者接收数据超过了预期, 都视为错误
		is_last = 2;
		req->status = -EFIFO;
		DMSG_PANIC("ERR: write_fifo: dispose urb error\n");
   }else{
		is_last = 0;
	}

	//--<4>--写tx 状态寄存器
	if(idx){  //ep1~4
		ret = USBC_Dev_WriteDataStatus(usbd_bsp_hdle, USBC_EP_TYPE_TX, is_last);
		if(ret != EPDK_OK){
			DMSG_PANIC("ERR: USBC_Dev_WriteDataStatus, failed\n");
			req->status = -EFIFO;
		}
	}else{  //ep0
		ret = USBC_Dev_WriteDataStatus(usbd_bsp_hdle, USBC_EP_TYPE_EP0, is_last);
		if(ret != EPDK_OK){
			DMSG_PANIC("ERR: USBC_Dev_WriteDataStatus, failed\n");
			req->status = -EFIFO;
		}
	}

	//--<5>--如果是最后一个包，就done
	if(is_last){
		if(!idx){
			_set_ep0_state(ep ,EP0_IDLE);
		}

		done(ep,req,0);
	}

	//--<6>--恢复旧的ep
	_select_active_ep(old_ep_index);

	return is_last;
}

/*
*******************************************************************************
*                     read_fifo
*
* Description:
*    读ep 的FIFO 中的数据
*
* Parameters:
*    ep    :   目标ep
*    req   :   request
*    env   :   全局变量
*
* Return value:
*    读的长度
*
* note:
*    无
*
*******************************************************************************
*/
static int read_fifo(struct usb_ep *ep, struct usb_request *req ,struct env_s * env)
{
	u8  *buf          = NULL;
	u32 read_len      = 0;
	u32 is_last       = 0;
	int fifo_count    = 0;
	u32 idx           = 0;
	u32 fifo_reg      = 0;
	u32 old_ep_index  = 0;     //旧的ep号
	s32 ret           = 0;

	if(ep == NULL || req == NULL || env == NULL){
		DMSG_PANIC("ERR: write_fifo: input = NULL\n");
		return -1;
	}

	//保存旧的ep
	old_ep_index = _get_active_ep();

	//--<1>--通过ep 找到fifo
	if(_select_fifo((struct usbd_ep *)(ep->usb_ep_extend),&idx,&fifo_reg) != 0){
		DMSG_PANIC("PANIC : select fifo error\n");
		return -1;
	}

	_select_active_ep(idx);

	//--<2>--获得存放读结果的buffer信息
	buf = (u8 *)((u32)(req->buf) + (u32)(req->actual));

   //--<3>--获得读的长度
	fifo_count = USBC_ReadLenFromFifo(usbd_bsp_hdle, USBC_EP_TYPE_RX);   //pc发送的数据

	//一定要保证fifo里的数据被读完, 这样USB的状态机就可以继续转起来
	if(fifo_count > ep->maxpacket){
		DMSG_PANIC("ERR: read_fifo: fifo_count(%d) > ep->maxpacket(%d)", fifo_count, ep->maxpacket);
	}

	//--<4>--读fifo的数据，并且判断是否是最后一个包
	read_len = USBC_ReadPacket(usbd_bsp_hdle, fifo_reg, fifo_count, buf);
	req->actual += read_len;
	if(req->length == req->actual){ //所有数据已经读完
		is_last = 1;
	}else if((read_len != fifo_count) || (req->length < req->actual)){
		//fifo数据没有全部读走, 或者接收数据超过了预期, 都视为错误
		is_last = 1;
		req->status = -EFIFO;
		DMSG_PANIC("ERR: read_fifo: dispose urb error\n");
	}else{
		is_last = 0;
	}

	//--<5>--告诉状态控制寄存器读的结果
	if (idx){   //ep1~4
		ret = USBC_Dev_ReadDataStatus(usbd_bsp_hdle, USBC_EP_TYPE_RX, is_last);
		if(ret != EPDK_OK){
			DMSG_PANIC("ERR: pio_read_fifo: USBC_Dev_WriteDataStatus, failed\n");
			req->status = -EFIFO;
		}
	}else{  //ep0
		ret = USBC_Dev_ReadDataStatus(usbd_bsp_hdle, USBC_EP_TYPE_EP0, is_last);
		if(ret != EPDK_OK){
			DMSG_PANIC("ERR: pio_read_fifo: USBC_Dev_WriteDataStatus, failed\n");
			req->status = -EFIFO;
		}
	}

	//--<7>--如果是最后一个包，就done
	if(is_last){
		if(!idx){
			_set_ep0_state(ep ,EP0_IDLE);
		}

		done(ep, req, 0);
	}

	//--<6>--恢复旧的ep
	_select_active_ep(old_ep_index);

	return is_last;
}

#else

/* enable ep's tx_irq or rx_irq */
static void enable_ep_irq(struct usbd_ep *ep_ext)
{
	if ( (ep_ext->bEndpointAddress) & USB_DIR_IN ){
		USBC_INT_EnableEp(usbd_bsp_hdle, USBC_EP_TYPE_TX, ep_ext->ep_index);
	}else{
		USBC_INT_EnableEp(usbd_bsp_hdle, USBC_EP_TYPE_RX, ep_ext->ep_index);
	}
}

/* disable ep's tx_irq or rx_irq */
static void disable_ep_irq(struct usbd_ep *ep_ext)
{
	if ( (ep_ext->bEndpointAddress) & USB_DIR_IN ){
		USBC_INT_DisableEp(usbd_bsp_hdle, USBC_EP_TYPE_TX, ep_ext->ep_index);
	}else{
		USBC_INT_DisableEp(usbd_bsp_hdle, USBC_EP_TYPE_RX, ep_ext->ep_index);
	}
}

/* 开DMA子中断 */
static void enable_dma_sub_irq(void)
{
	USB_OS_DMA_EnableINT(DMA_Hdle, CSP_DMA_TRANSFER_END_INT);
}

/* 关DMA子中断 */
static void disable_dma_sub_irq(void)
{
	USB_OS_DMA_DisableINT(DMA_Hdle, CSP_DMA_TRANSFER_END_INT);
}

/* 配置DMA，这里使用的dedicate DMA */
static void dma_set_config(struct usbd_ep *ep)
{
	CSP_dma_config_t  parg;
	__u32 usbc_no          = 0;
	__u32 usb_cmt_blk_cnt  = 0;
	__u32 dram_cmt_blk_cnt = 0;

	/* 变量初始化 */
	USB_OS_MEMSET(&parg, 0, sizeof(CSP_dma_config_t));

	// (maxpacket / 4) - 1 = fifo
	usb_cmt_blk_cnt = ((((ep->ep_father->maxpacket) >> 2) - 1) << 8) | 0x0f;
	dram_cmt_blk_cnt = ((((ep->ep_father->maxpacket) >> 2) - 1) << 8);

	/* 配置 DMA */
	if(ep->bEndpointAddress & USB_DIR_IN){  /* device to host */
		usbc_no = CSP_DMAC_CFG_DEST_TYPE_USB0;

		parg.src_drq_type 		= CSP_DMAC_CFG_SRC_TYPE_D_SDRAM;
		parg.src_addr_type		= CSP_DMAC_CFG_SRC_ADDR_TYPE_LINEAR_MODE;
		parg.src_burst_length	= CSP_DMAC_CFG_SRC_4_BURST;
		parg.src_data_width		= CSP_DMAC_CFG_SRC_DATA_WIDTH_32BIT;

		parg.dst_drq_type		= usbc_no;
		parg.dst_addr_type		= CSP_DMAC_CFG_DEST_ADDR_TYPE_IO_MODE;
		parg.dst_burst_length	= CSP_DMAC_CFG_DEST_4_BURST;
		parg.dst_data_width		= CSP_DMAC_CFG_DEST_DATA_WIDTH_32BIT;

		parg.wait_state			= 0;
		parg.continuous_mode	= CSP_DMAC_CFG_CONTINUOUS_DISABLE;
		parg.cmt_blk_cnt		= (usb_cmt_blk_cnt << 16) | dram_cmt_blk_cnt;
	}else{  /* host to deivce */
		usbc_no = CSP_DMAC_CFG_SRC_TYPE_USB0;

		parg.src_drq_type 		= usbc_no;
		parg.src_addr_type		= CSP_DMAC_CFG_SRC_ADDR_TYPE_IO_MODE;
		parg.src_burst_length	= CSP_DMAC_CFG_SRC_4_BURST;
		parg.src_data_width		= CSP_DMAC_CFG_SRC_DATA_WIDTH_32BIT;

		parg.dst_drq_type		= CSP_DMAC_CFG_DEST_TYPE_D_SDRAM;
		parg.dst_addr_type		= CSP_DMAC_CFG_DEST_ADDR_TYPE_LINEAR_MODE;
		parg.dst_burst_length	= CSP_DMAC_CFG_DEST_4_BURST;
		parg.dst_data_width		= CSP_DMAC_CFG_DEST_DATA_WIDTH_32BIT;

		parg.wait_state			= 0;
		parg.continuous_mode	= CSP_DMAC_CFG_CONTINUOUS_DISABLE;
		parg.cmt_blk_cnt		= usb_cmt_blk_cnt | (dram_cmt_blk_cnt << 16);
	}

	USB_OS_DMA_Setting(DMA_Hdle, (void *)&parg);

	return ;
}

/* 切换总线到DMA */
static void dma_bus(struct usbd_ep *ep)
{
	if(ep->bEndpointAddress & USB_DIR_IN){
		USBC_SelectBus(usbd_bsp_hdle, USBC_IO_TYPE_DMA, USBC_EP_TYPE_TX, ep->ep_index);
	}else{
		USBC_SelectBus(usbd_bsp_hdle, USBC_IO_TYPE_DMA, USBC_EP_TYPE_RX, ep->ep_index);
	}
}

/* 切换总线到PIO */
static void pio_bus(void)
{
	USBC_SelectBus(usbd_bsp_hdle, USBC_IO_TYPE_PIO, 0, 0);
}

/*
*******************************************************************************
*                     clean_ep_dma_status
*
* Description:
*    void
*
* Parameters:
*    void
*
* Return value:
*    void
*
* note:
*    void
*
*******************************************************************************
*/
s32  clean_ep_dma_status(struct usbd_udc * udc, u32 ep_no)
{
	struct usbd_ep  *ep_ext = NULL;
	struct usb_ep  *ep = NULL;
	struct usb_request *req = NULL;
	u8  ep_index = 0;

	ep_index= _get_active_ep();  //保存旧的ep

	//--<1>--找到ep所属的中断
	ep = &udc->ep[ep_no];
	ep_ext = &udc->extend_ep[ep_no];
	if(ep_ext->dma.dma_working == 0){
		DMSG_PANIC("ERR: clean_ep_dma_status: ep is not working in dma status\n");
		return -1;
	}

	_select_active_ep(ep_ext->ep_index);

	//--<2>--清除ep的dma配置
	if((ep_ext->bEndpointAddress) & USB_DIR_IN){  //dma_mode1
		USBC_Dev_ClearEpDma(usbd_bsp_hdle, USBC_EP_TYPE_TX);
	}else{  //dma_mode0
		USBC_Dev_ClearEpDma(usbd_bsp_hdle, USBC_EP_TYPE_RX);
	}

	//--<3>--清理ep的dma相关状态
	ep_ext->dma.dma_working = 0;
	ep_ext->dma.dma_bytes = 0;

	//--<4>--选择vbus,关dma中断,开usb中断, 选择传输方式为bus
	disable_dma_sub_irq();
	pio_bus();
	enable_ep_irq(ep_ext);

	//--<5>--还原旧的ep
	_select_active_ep(ep_index);

	//--<6>--done urb
	if(ep_ext->queue){
		req = (struct usb_request *)ep_ext->queue->data;
		if(req){
			req->status = -ECONNRESET;
			req->actual = 0;
			done(ep, req, 0);
		}
	}else{
		DMSG_PANIC("ERR: clear dma state, but no urb in dma\n");
	}

	return 0;
}

/*
*******************************************************************************
*                     do_usbd_dma_work
*
* Description:
*    void
*
* Parameters:
*    void
*
* Return value:
*    void
*
* note:
*    void
*
*******************************************************************************
*/
static u32 do_usbd_dma_work(struct usbd_udc * udc)
{
	u32 i = 0;

	//--<1>--找到ep所属的中断
	for(i = 1; i < USBD_UDC_MAX_EP_NR; i++){
		if(udc->extend_ep[i].dma.dma_working){
			DMSG_PANIC("wrn: reset happen during ep working in dma status\n");

			//--<2-4-1>--stop dma
			USB_OS_DMA_Stop(DMA_Hdle);

			//--<2-4-2>--clean all ep_dma status
			clean_ep_dma_status(udc, i);
		}
	}

	return 0;
}


/*
***************************************************************
*                             pio_read_fifo
*
* Description:
*     读FIFO
*
* Parameters:
*     ep     :   目标ep
*     req    :   request
*     idx    :   ep号
*     buf    :   存放写的数据
*     fifo   :   FIFO号
*     len    :   写的长度
*     env    :   全局变量
*
* Return value:
*     返回是否是最后一个包
*
* History:
*     无
***************************************************************
*/
static int pio_read_fifo(struct usb_ep *ep, struct usb_request *req,
						  u32 idx, u8 *buf, u32 fifo, u32 len,
						  struct env_s * env)
{
	u32 this_len = 0;
	u32 is_last    = 0;
	s32 ret        = 0;

	if(!ep || !req || !buf){
		DMSG_PANIC("PANIC: pio_read_fifo, parameter err!\n");
		return -1;
	}

	//--<1>--选择传输方式为bus
	pio_bus();

	//--<2>--写fifo
	this_len = USBC_ReadPacket(usbd_bsp_hdle, fifo, len, buf);

	//--<3>--判断是否是最后一个包
	req->actual += this_len;
	if((req->length == req->actual) || (1 == is_usb_audio && this_len < ep->maxpacket)){ //所有数据已经读完, 短包
		is_last = 1;
	} 
	else if (req->actual < req->length && this_len < ep->maxpacket)
	{
		is_last = 1;
	} else if((this_len != len) || (req->length < req->actual)){
		//fifo数据没有全部读走, 或者接收数据超过了预期, 都视为错误
		is_last = 2;
		req->status = -EFIFO;

		DMSG_PANIC("ERR: pio_read_fifo: dispose urb error\n");
		DMSG_PANIC("ERR: pio_read_fifo: want(%d), real(%d), req->length(%d), req->actual(%d)\n",
				   len, this_len, req->length, req->actual);
	}else{
		is_last = 0;
	}

	//--<4>--告诉rxcsr读的结果
	if (idx){
		ret = USBC_Dev_ReadDataStatus(usbd_bsp_hdle, USBC_EP_TYPE_RX, is_last);
		if(ret != EPDK_OK){
			DMSG_PANIC("ERR: pio_read_fifo: USBC_Dev_WriteDataStatus, failed\n");
			req->status = -EFIFO;
		}
	}else{
		ret = USBC_Dev_ReadDataStatus(usbd_bsp_hdle, USBC_EP_TYPE_EP0, is_last);
		if(ret != EPDK_OK){
			DMSG_PANIC("ERR: pio_read_fifo: USBC_Dev_WriteDataStatus, failed\n");
			req->status = -EFIFO;
		}
	}

	//--<5>--如果是最后一个包，就done
	if(is_last){
		if(!idx){
			_set_ep0_state(ep ,EP0_IDLE);
		}

		done(ep, req, 0);
	}

	return is_last;
}

/*
***************************************************************
*                             pio_write_fifo
*
* Description:
*     把请求包写到FIFO中
*
* Parameters:
*     ep     :   目标ep
*     req    :   request
*     idx    :   ep号
*     buf    :   存放写的数据
*     fifo   :   FIFO号
*     len    :   写的长度
*     env    :   全局变量
*
* Return value:
*     返回是否是最后一个包
* Notes:
*     将尽可能多的请求包写到一个IN端点的FIFO。
*
* 判断是不是最后一个包，并且根据端点的信息设置中断位。
*
* ep0
*    如果是最后一包并且非整包，则设置(0x0012)寄存器的
* 相应位( DataEnd, TxPktRdy)，并且设置ep0的状态。
*    如果是最后一包并且是整包，则设置(0x0012)寄存器的
* 相应位(TxPktRdy)。
*
* ep1-4
* 设置USB_TXCSR(0x0012)寄存器的相应位(TxPktRdy)
* 如果是非整包都被done
*
* History:
*       无
***************************************************************
*/
static int pio_write_fifo(struct usb_ep *ep, struct usb_request *req,
						  u32 idx, u8 *buf, u32 fifo, u32 len,
						  struct env_s * env)
{
	u32 this_len     = 0;
	u32 is_last      = 0;
	s32 ret          = 0;

	if(!ep || !req || !buf){
		DMSG_PANIC("PANIC: pio_write_fifo, parameter err!\n");
		return -1;
	}

	//--<1>--选择传输方式为bus
	pio_bus();

	//--<2>--向fifo里面写数据，接下来把写的结果报告给tx 状态寄存器
	if (len >= ep->maxpacket)
	{
		this_len = ep->maxpacket;
	} 
	else
	{
		this_len = len;
	}
	
	USBC_WritePacket(usbd_bsp_hdle, fifo, this_len, buf);
	//--<3>--判断是否为整包
	req->actual += this_len;
	if((req->length == req->actual) || (1 == is_usb_audio && this_len < ep->maxpacket)){
		is_last = 1;
	}else if(req->length < req->actual){
		//数据全部被写到fifo, 或者接收数据超过了预期, 都视为错误
		is_last = 2;
		req->status = -EFIFO;
		DMSG_PANIC("ERR: pio_write_fifo: dispose urb error\n");
		DMSG_PANIC("ERR: pio_write_fifo: want(%d), real(%d), req->length(%d), req->actual(%d)\n",
				   len, this_len, req->length, req->actual);
	}else{
		is_last = 0;
	}

	//--<4>--告诉TX_CS，数据已经写完
	if(idx){  //ep1~4
		ret = USBC_Dev_WriteDataStatus(usbd_bsp_hdle, USBC_EP_TYPE_TX, is_last);
		if(ret != EPDK_OK){
			DMSG_PANIC("ERR: USBC_Dev_WriteDataStatus, failed\n");
			req->status = -EFIFO;
		}
	}else{  //ep0
		ret = USBC_Dev_WriteDataStatus(usbd_bsp_hdle, USBC_EP_TYPE_EP0, is_last);
		if(ret != EPDK_OK){
			DMSG_PANIC("ERR: USBC_Dev_WriteDataStatus, failed\n");
			req->status = -EFIFO;
		}
	}

	//--<5>--如果是最后一个包，就done
	if(is_last){
		if(!idx){
			_set_ep0_state(ep ,EP0_IDLE);
		}

		done(ep,req,0);
	}

	return is_last;
}

/*
***************************************************************
*                             dma_read_fifo
*
* Description:
*     读FIFO
*
* Parameters:
*     ep     :   目标ep
*     req    :   request
*     idx    :   ep号
*     buf    :   存放写的数据
*     fifo   :   FIFO号
*     len    :   写的长度
*     env    :   全局变量
*
* Return value:
*     返回是否是最后一个包
*
* History:
*       无
***************************************************************
*/
static int dma_read_fifo(struct usb_ep *ep, struct usb_request *req,
						  u32 idx, u8 *buf, u32 fifo, u32 len,
						  struct env_s * env)
{
	struct usbd_ep *ep_ext = NULL;
	u32 daddr = 0;
	u32 fifo_reg = 0;

	if(!ep || !req || !buf || !len){
		DMSG_PANIC("PANIC: dma_read_fifo, parameter err!\n");
		return -1;
	}

	ep_ext = (struct usbd_ep *)(ep->usb_ep_extend);
	daddr = (u32)USB_OS_VA2PA((void *)buf);
	fifo_reg = (u32)USB_OS_VA2PA((void *)fifo);

	//--<1>--选择传输方式为dma,关usb中断，开dma中断
	disable_ep_irq(ep_ext);
	enable_dma_sub_irq();
	dma_bus(ep_ext);

	//--<2>--刷cache
#ifdef USB_DMA_CACHE
	USB_OS_FLUSH_DCACHE(buf, len);
#endif

	//--<3>--ep使用DMA传输，记录本次传输大小
	ep_ext->dma.dma_working = 1;
	ep_ext->dma.dma_bytes = len;

	//--<4>--配置ep，auto_clear, dma_rx_en, mode0

	USBC_Dev_ConfigEpDma(usbd_bsp_hdle, USBC_EP_TYPE_RX);

	//--<5>--配置DMA
	dma_set_config(ep_ext);

	//--<6>--start dma transfer, mem to fifo
	USB_OS_DMA_Start(DMA_Hdle, fifo_reg, daddr, len);

	return 1;
}


/*
***************************************************************
*                             dma_write_fifo
*
* Description:
*     把请求包写到FIFO中
*
* Parameters:
*     ep     :   目标ep
*     req    :   request
*     idx    :   ep号
*     buf    :   存放写的数据
*     fifo   :   FIFO号
*     len    :   写的长度
*     env    :   全局变量
*
* Return value:
*     返回是否是最后一个包
*
* History:
*       无
***************************************************************
*/
static int dma_write_fifo(struct usb_ep *ep, struct usb_request *req,
						  u32 idx, u8 *buf, u32 fifo, u32 len,
						  struct env_s * env)
{
	struct usbd_ep *ep_ext = NULL;
	u32 saddr = 0;
	u32 fifo_reg = 0;

	if(!ep || !req || !buf || !len){
		DMSG_PANIC("PANIC: dma_write_fifo, parameter err!\n");
		return -1;
	}

	ep_ext = (struct usbd_ep *)ep->usb_ep_extend;
	saddr = (u32)USB_OS_VA2PA((void *)buf);
	fifo_reg = (u32)USB_OS_VA2PA((void *)fifo);

	//--<1>--选择传输方式为dma,关usb中断，开dma中断
	disable_ep_irq(ep_ext);
	enable_dma_sub_irq();
	dma_bus(ep_ext);

	//--<2>--清cache
#ifdef USB_DMA_CACHE
	USB_OS_CLEAN_DCACHE(buf, len);
#endif

	//--<3>--设置ep的工作状态
	ep_ext->dma.dma_working = 1;
	ep_ext->dma.dma_bytes = len;

	//--<4>--auto_set, tx_mode, dma_tx_en, mode1
	USBC_Dev_ConfigEpDma(usbd_bsp_hdle, USBC_EP_TYPE_TX);

	//--<5>--配置dma
	dma_set_config(ep_ext);

	//--<6>--start dma transfer, mem to fifo
	USB_OS_DMA_Start(DMA_Hdle, saddr, fifo_reg, len);

	return 1;
}

/*
***************************************************************
*                             write_fifo
*
* Description:
*     把请求包写到FIFO中
*
* Parameters:
*     ep    :   目标ep
*     req   :   request
*     env   :   全局变量
* Return value:
*     返回是否是最后一个包
* Notes:
*     将尽可能多的请求包写到一个IN端点的FIFO。
*
* 判断是不是最后一个包，并且根据端点的信息设置中断位。
*
* ep0
*    如果是最后一包并且非整包，则设置(0x0012)寄存器的
* 相应位( DataEnd, TxPktRdy)，并且设置ep0的状态。
*    如果是最后一包并且是整包，则设置(0x0012)寄存器的
* 相应位(TxPktRdy)。
*
* ep1-4
* 设置USB_TXCSR(0x0012)寄存器的相应位(TxPktRdy)
* 如果是非整包都被done
*
* History:
*       无
***************************************************************
*/
static int write_fifo(struct usb_ep *ep, struct usb_request *req,struct env_s * env)
{
	u8  *buf         = NULL;	//要写入数据的首地址
	u32 left_len     = 0;	//写入到数据的大小
	u32 is_last      = 0;	//是否是最后一个包
	u32 idx          = 0;	//端点索引
	u32 fifo_reg     = 0;	//端点的FIFO
	u32 old_ep_index = 0;
	struct usbd_ep *ep_ext = (struct usbd_ep *)(ep->usb_ep_extend);

	old_ep_index = _get_active_ep();

	//--<1>--通过ep 找到fifo
	if(_select_fifo(ep_ext,&idx,&fifo_reg) != 0){
		DMSG_PANIC("ERR: _select_fifo failed\n");
		return -1;
	}

	//--<2>--获得本次传输的buf和length
	buf =(u8 *)( (u32)(req->buf) + (u32)(req->actual));
	left_len = req->length - req->actual;

	_select_active_ep(idx);
	//--<3>--本次传输大于整包就用DMA传输，否则使用PIO传输
	if(1 == is_usb_audio)
	{
		if((left_len > ep->maxpacket)  && ep_ext->ep_index){
			//--<3-1>--截取非整包部分
			left_len = left_len - (left_len % ep->maxpacket);

			//--<3-2>--dma传输
			if(!ep_ext->dma.dma_working){
				dma_write_fifo(ep, req, idx, buf, fifo_reg, left_len, env);
			}
		}else{
			left_len = USB_MIN(left_len, ep->maxpacket);
			is_last = pio_write_fifo(ep, req, idx, buf, fifo_reg, left_len, env);
		}
	}
	else
	{
		if( left_len >= ep->maxpacket && idx != 0 && (usbd_func != 2)) {
//		if( left_len >= ep->maxpacket && idx != 0) {
			//--<3-1>--截取非整包部分
			left_len = left_len - (left_len % ep->maxpacket);

			//--<3-2>--dma传输
			if(!ep_ext->dma.dma_working){
				dma_write_fifo(ep, req, idx, buf, fifo_reg, left_len, env);
			}
		} else {
			is_last = pio_write_fifo(ep, req, idx, buf, fifo_reg, left_len, env);
		}
	}

	//--<4>--还原旧的ep
	_select_active_ep(old_ep_index);
	DMSG_TEST("write_fifo: req->length = %d, req->actual = %d is_last:%d\n", req->length, req->actual, is_last);

	return is_last;
}


/*
*******************************************************************************
*                     read_fifo
*
* Description:
*    读ep 的FIFO 中的数据
*
* Parameters:
*    ep    :   目标ep
*    req   :   request
*    env   :   全局变量
*
* Return value:
*    读的长度
*
* note:
*    无
*
*******************************************************************************
*/
static int read_fifo(struct usb_ep *ep, struct usb_request *req ,struct env_s * env)
{
	u8  *buf        = NULL;
	u32 left_len    = 0;
	u32 this_len    = 0;
	u32 is_last     = 1;
	u32 fifo_count  = 0;
	u32 idx         = 0;
	u32 fifo_reg    = 0;
	u32 old_ep_index = 0;
	struct usbd_ep *ep_ext = (struct usbd_ep *)(ep->usb_ep_extend);

	old_ep_index = _get_active_ep();

	//--<1>--通过ep 找到 idx 和 fifo
	if(_select_fifo(ep_ext,&idx,&fifo_reg) != 0){
		DMSG_PANIC("PANIC : select fifo error\n");
		return -1;
	}

	//--<2>--获得本次传输的buf和length
	buf = (u8 *)((u32)(req->buf) + (u32)(req->actual));
	left_len = req->length - req->actual;
	if (!left_len || (req->length < req->actual)){
		DMSG_PANIC("PANIC : read_fifo: Buffer full, left(%d), want(%d), actual(%d)\n",
				   left_len, req->length, req->actual);
		return -1;
	}

	_select_active_ep(idx);

	//1: DMA传输   0: PIO传输
	fifo_count = USBC_ReadLenFromFifo(usbd_bsp_hdle, USBC_EP_TYPE_RX);
	if (fifo_count%ep->maxpacket) {
		this_len   = USB_MIN(left_len, fifo_count);
	} 
	else
	{
		this_len   = USB_MAX(left_len, fifo_count);
	}

	//--<3>--本次传输大于整包就用DMA传输，否则使用PIO传输
	if(1 == is_usb_audio)
	{
		if((this_len > ep->maxpacket) && ep_ext->ep_index){
			//截取非整包部分
			this_len   = USB_MAX(left_len, fifo_count);
			this_len = this_len - (this_len % ep->maxpacket);
			if(!ep_ext->dma.dma_working){
				 is_last = dma_read_fifo(ep, req, idx, buf, fifo_reg, this_len, env);
			}
		}else{
			this_len = fifo_count;
			is_last = pio_read_fifo(ep, req, idx, buf, fifo_reg, this_len, env);
		}
	}
	else
	{
		if(this_len > ep->maxpacket){
			//截取非整包部分
			this_len = this_len - (this_len % ep->maxpacket);
			if(!ep_ext->dma.dma_working){
				 is_last = dma_read_fifo(ep, req, idx, buf, fifo_reg, this_len, env);
			}
		}else{
			is_last = pio_read_fifo(ep, req, idx, buf, fifo_reg, this_len, env);
		}
	}

	//--<4>--还原旧的ep
	_select_active_ep(old_ep_index);

	DMSG_TEST("read_fifo: fifo_count = %d, want = %d, real = %d is_last:%d\n", fifo_count, req->length, req->actual, is_last);

	return is_last;
}

#endif


/*
*******************************************************************************
*                     read_fifo_crq
*
* Description:
*    读控制传输请求
*
* Parameters:
*    crq   :   ctrl request
*
* Return value:
*    读的长度
*
* note:
*    无
*
*******************************************************************************
*/
static int read_fifo_crq(struct usb_ctrlrequest *crq)
{
#if 0
	u32 fifo_count = 0;
	u32 i          = 0;
	u8  *pOut = (u8 *) crq;
	u32 fifo = 0;
	u8 bus_status = 0;
	__u32 len = 0;

	fifo = USBC_SelectFIFO(usbd_bsp_hdle, 0);
	fifo_count = USBC_ReadLenFromFifo(usbd_bsp_hdle, USBC_EP_TYPE_EP0);
	//--<1>--获得长度
	if(fifo_count != 8){
		i = 0;
		while(i < 16 && (fifo_count != 8) ){
			fifo_count = USBC_ReadLenFromFifo(usbd_bsp_hdle, USBC_EP_TYPE_EP0);
			i++;
		}

		if(i >= 16){
			eLIBs_printf("ERR: get ep0 fifo len failed\n");
			show_enable = 1;
		}
	}
	/*如果当前设置为dma bus，改为pio bus*/
	bus_status = USBC_Get_Bus_status(usbd_bsp_hdle);
	if (bus_status) {
		pio_bus();
	}	

	//--<2>--读fifo
	len = USBC_ReadPacket(usbd_bsp_hdle, fifo, fifo_count, pOut);

	/*如果之前设置为dma bus，重置为dma bus*/
	if (bus_status) {
		USBC_Set_Bus_status(usbd_bsp_hdle, bus_status);
	}
	return len;
#else
	u32 fifo_count = 0;
	u32 i		   = 0;
	u8	*pOut = (u8 *) crq;
	u32 fifo = 0;
		
	fifo = USBC_SelectFIFO(usbd_bsp_hdle, 0);
	fifo_count = USBC_ReadLenFromFifo(usbd_bsp_hdle, USBC_EP_TYPE_EP0);
	//--<1>--获得长度
	if(fifo_count != 8){
		i = 0;

		while(i < 16 && (fifo_count != 8) ){
			fifo_count = USBC_ReadLenFromFifo(usbd_bsp_hdle, USBC_EP_TYPE_EP0);
			i++;
		}

		if(i >= 16){
			DMSG_PANIC("ERR: get ep0 fifo len failed\n");
		}
	}
	//--<2>--读fifo
	return USBC_ReadPacket(usbd_bsp_hdle, fifo, fifo_count, pOut);
#endif
}

/*
*******************************************************************************
*                     handle_ep0
*
* Description:
*    ep0 处理
*
* Parameters:
*    udc   :   usb device controller
*    env   :   全局变量
*
* Return value:
*    无
*
* note:
*    1、控制传输中, 无data阶段的命令, SIE在收到setup包以后自动发零包结束数据阶段,
* 因此对于这些命令软件不需要发零包, 以免零包多发造成状态机混乱。
*
*    2、由于 DataEnd 位必须在清RxPkReady之前，或者同时处理。因此收到没有数据阶段
* 的Setup包后，应该把 DataEnd 和 RxPkReady同时处理掉。即
*    NoData-Setup : USBC_Dev_ReadDataComplete.
*    Data-Setup   : USBC_Dev_ReadDataHalf.
*
*******************************************************************************
*/
static void handle_ep0(struct usbd_udc * udc ,struct env_s *env)
{
	u32 old_ep_index = 0;
	struct usb_ep *ep0 = NULL ;
	struct usbd_ep * ep0_ext = NULL;
	struct usb_request *req = NULL;

	ep0 = &(udc->ep[FEL_EP_CTRL_INDEX]);
	ep0_ext = (struct usbd_ep *)(ep0->usb_ep_extend);

	old_ep_index = _get_active_ep();

	//--<1>--从请求队列中取出一个ep0 操作请求
	if(ep0_ext->queue == NULL){
		req = NULL;
	}else{
		if(ep0_ext->queue->data){
			req = (struct usb_request *)( ep0_ext->queue->data);
		}else{
			DMSG_PANIC("PANIC : handle_ep0() : ep0_ext->queue->data == NULL\n");
			return;
		}
	}

	_select_active_ep(ep0_ext->bEndpointAddress);

	//--<2>--读0x184，既ctrl的c/s

	//--<3>--clear stall status
	if (USBC_Dev_IsEpStall(usbd_bsp_hdle, USBC_EP_TYPE_EP0)){
		DMSG_PANIC("handle_ep0: ep0 stall\n");

		nuke(udc, ep0);
		USBC_Dev_EpClearStall(usbd_bsp_hdle, USBC_EP_TYPE_EP0);
		udc->ep0state = EP0_IDLE;

		goto ep0_END;
	}

	//--<4>--clear setup end
	if (USBC_Dev_Ctrl_IsSetupEnd(usbd_bsp_hdle)){
		DMSG_PANIC("handle_ep0: ep0 setup end\n");

		nuke(udc, ep0);
		USBC_Dev_Ctrl_ClearSetupEnd(usbd_bsp_hdle);
		udc->ep0state = EP0_IDLE;
	}

	//--<5>--根据ep0 端点的状态，做相应的处理
	switch (udc->ep0state){
		case EP0_IDLE:
			//处理控制传输请求
			if (USBC_Dev_IsReadDataReady(usbd_bsp_hdle, USBC_EP_TYPE_EP0)){
				s32	ret = 0;
				u32 len = 0;
				struct usb_ctrlrequest crq;

				nuke(udc, ep0);

				USB_OS_MEMSET(&crq, 0, sizeof(struct usb_ctrlrequest));
				len = read_fifo_crq(&crq);
				if (len != sizeof(crq)){
					USBC_Dev_ReadDataStatus(usbd_bsp_hdle, USBC_EP_TYPE_EP0, 0);
					USBC_Dev_EpSendStall(usbd_bsp_hdle, USBC_EP_TYPE_EP0);

					goto ep0_END;
				}

				DMSG_TEST("crq.bRequest     = %x\n", crq.bRequest);

				//--<5-1>--分析control request
				udc->req_pending = 1;
				switch (crq.bRequest){
					case USB_REQ_SET_CONFIGURATION:
						 if (crq.bRequestType == USB_RECIP_DEVICE){
config_change:
							udc->req_config = 1;
						}

					break;

					case USB_REQ_SET_INTERFACE:
						 if (crq.bRequestType == USB_RECIP_INTERFACE){
							 goto config_change;
						 }
					break;

					case USB_REQ_SET_ADDRESS:
						if (crq.bRequestType == USB_RECIP_DEVICE){
							u32 tmp = 0;
							tmp = crq.wValue & 0x7F;
							udc->address = tmp;

							//rx接收完毕、dataend、tx_pakect准备就绪
							USBC_Dev_ReadDataStatus(usbd_bsp_hdle, USBC_EP_TYPE_EP0, 1);

							udc->ep0state = EP0_END_XFER;

							crq_bRequest = USB_REQ_SET_ADDRESS;

							goto ep0_END;
						}
					break;
/*
					case USB_REQ_CLEAR_FEATURE:
						//--<1>--数据方向必须为 host to device
						if(test_bit(crq.bRequestType, 7) == 1){
							DMSG_PANIC("USB_REQ_CLEAR_FEATURE: data is not host to device\n");
							break;
						}

						//--<2>--令牌阶段结束
						writew(USBD_UDC_CS_EP0_SERVICED_RX_PKT_READY ,
							USBD_UDC_CS_EP0);

						DMSG_PANIC("WRN: clean feature is not support. bRequestType=0x%x\n", crq.bRequestType);

						if(crq.bRequestType == USBD_CLEAN_SET_FEATURE_DEVICE){
							//--<2>--禁用设备唤醒

						}else if(crq.bRequestType == USBD_CLEAN_SET_FEATURE_INTERFACE){
							//不处理

						}else if(crq.bRequestType == USBD_CLEAN_SET_FEATURE_ENDPOINT){
							//--<3>--解除ep的禁用状态
						}else{
							DMSG_PANIC("PANIC : nonsupport clean feature request. (%d)\n", crq.bRequestType);

							writew(USBD_UDC_CS_EP0_SEND_STALL | USBD_UDC_CS_EP0_SERVICED_RX_PKT_READY,
									 USBD_UDC_CS_EP0);

							writew(USBD_UDC_CS_EP0_DATA_END | USBD_UDC_CS_EP0_SERVICED_RX_PKT_READY,
									USBD_UDC_CS_EP0);

							udc->ep0state = EP0_IDLE;
						}

						//--<4>--
						udc->ep0state = EP0_IDLE;
					break;
*/
					case USB_REQ_SET_FEATURE:
						//--<1>--数据方向必须为 host to device
						if(test_bit(crq.bRequestType, 7) == 1){
							DMSG_PANIC("USB_REQ_CLEAR_FEATURE: data is not host to device\n");
							break;
						}

						//--<3>--数据阶段
						if(crq.bRequestType == USBD_CLEAN_SET_FEATURE_DEVICE){
							if((crq.wValue == USBD_TEST_MODE) && (crq.wIndex == 0x0400)){
								//setup packet包接收完毕
								USBC_Dev_ReadDataStatus(usbd_bsp_hdle, USBC_EP_TYPE_EP0, 1);

								udc->ep0state = EP0_END_XFER;
								crq_bRequest = USB_REQ_SET_FEATURE;

								goto ep0_END;
							}
						}else if(crq.bRequestType == USBD_CLEAN_SET_FEATURE_INTERFACE){
							//--<2>--令牌阶段结束
							USBC_Dev_ReadDataStatus(usbd_bsp_hdle, USBC_EP_TYPE_EP0, 0);

							//不处理

						}else if(crq.bRequestType == USBD_CLEAN_SET_FEATURE_ENDPOINT){
							//--<3>--禁用ep
							USBC_Dev_ReadDataStatus(usbd_bsp_hdle, USBC_EP_TYPE_EP0, 0);

						}else{
							DMSG_PANIC("PANIC : nonsupport set feature request. (%d)\n", crq.bRequestType);

							USBC_Dev_ReadDataStatus(usbd_bsp_hdle, USBC_EP_TYPE_EP0, 0);
							USBC_Dev_EpSendStall(usbd_bsp_hdle, USBC_EP_TYPE_EP0);

							udc->ep0state = EP0_IDLE;
						}

						//--<4>--
						udc->ep0state = EP0_IDLE;
					break;

					default:
						/* 只收setup数据包，不能置DataEnd */
						USBC_Dev_ReadDataStatus(usbd_bsp_hdle, USBC_EP_TYPE_EP0, 0);
						break;
				}

				//--<5-2>--设置data阶段的方向
				if (crq.bRequestType & USB_DIR_IN){
					udc->ep0state = EP0_IN_DATA_PHASE;
				}else{
					if(1 == is_usb_audio)
					{
						if((crq.bRequest != USB_REQ_SET_CONFIGURATION)&&(crq.bRequest != USB_REQ_SET_INTERFACE)){
							udc->ep0state = EP0_OUT_DATA_PHASE;
						}
					}
					else
					{
						if(crq.bRequest != USB_REQ_SET_CONFIGURATION) {
							udc->ep0state = EP0_OUT_DATA_PHASE;
						}
					}
				}

				//--<5-3>--调用功能驱动的setup
				ret = udc->driver->setup(udc->gadget, &crq);
				if (ret < 0) {
					eLIBs_printf("PANIC : dev->driver->setup failed. (%d)\n", ret);
					USBC_Dev_ReadDataStatus(usbd_bsp_hdle, USBC_EP_TYPE_EP0, 1);
					USBC_Dev_EpSendStall(usbd_bsp_hdle, USBC_EP_TYPE_EP0);

					udc->ep0state = EP0_IDLE;
				}else if (udc->req_pending){
					udc->req_pending = 0;
				}

				if(crq.bRequest == USB_REQ_SET_CONFIGURATION || crq.bRequest == USB_REQ_SET_INTERFACE){
					is_in_bulk = 1;

					//rx_packet包接收完毕
					USBC_Dev_ReadDataStatus(usbd_bsp_hdle, USBC_EP_TYPE_EP0, 1);
				}

			}
		break;

		case EP0_IN_DATA_PHASE:    // GET_DESCRIPTOR etc
			if (!USBC_Dev_IsWriteDataReady(usbd_bsp_hdle, USBC_EP_TYPE_EP0) && req){
				write_fifo(ep0,req, env);
			}
		break;

		case EP0_OUT_DATA_PHASE:   //SET_DESCRIPTOR etc
			if (USBC_Dev_IsReadDataReady(usbd_bsp_hdle, USBC_EP_TYPE_EP0) && req){
				read_fifo(ep0,req, env);
			}
		break;

		case EP0_END_XFER:
			switch (crq_bRequest){
				case USB_REQ_SET_ADDRESS:
					USBC_Dev_Ctrl_ClearSetupEnd(usbd_bsp_hdle);
					USBC_Dev_SetAddress(usbd_bsp_hdle, udc->address);
				break;

				case USB_REQ_SET_FEATURE:
				{

					//--<3-1>--发送数据
#ifdef USB_MOV_DATA_BY_DMA
					u32 fifo = 0;

					fifo = USBC_SelectFIFO(usbd_bsp_hdle, 0);
					//write_packet((u32 *)TestPkt, fifo, 54);
					USBC_WritePacket(usbd_bsp_hdle, fifo, 54, (u32 *)TestPkt);
#endif
					//--<3-3>--置标志位
					USBC_EnterMode_TestPacket(usbd_bsp_hdle);
					USBC_Dev_WriteDataStatus(usbd_bsp_hdle, USBC_EP_TYPE_EP0, 1);
				}
				break;

				default:
				break;
			}

			crq_bRequest = 0;

			udc->ep0state = EP0_IDLE;
		break;

		case EP0_STALL:
			udc->ep0state = EP0_IDLE;
		break;

		default:
		break;
	}

ep0_END:

	//还原旧的ep
	_select_active_ep(old_ep_index);
}

/*
*******************************************************************************
*                     handle_ep
*
* Description:
*    bluk ep 数据传输
* Parameters:
*    ep   :   目标ep
* Return value:
*    无
* note:
*    无
*******************************************************************************
*/
static void handle_ep(struct usbd_ep * ep)
{
	struct usb_request *req = NULL;
	s32 is_in        = ep->bEndpointAddress & USB_DIR_IN;
	u32 index        = 0;
	u32 old_ep_index = 0;

	old_ep_index = _get_active_ep();

	//--<1>--获得ep request
	if (ep->queue != NULL)
	{
		req = (struct usb_request *) ep->queue->data;
	}
	else
	{
		req = NULL;
		DMSG_PANIC("wrn: handle_ep, %d no urb\n", ep->bEndpointAddress);
		return ;
	}

	//--<2>--找到需要处理的端点，并且使能这个端点
	index = (u32)(ep->bEndpointAddress & 0x7f);
	_select_active_ep(index);

	//--<3>--数据传输
	if(is_in){//in ep
		//stall
		if (USBC_Dev_IsEpStall(usbd_bsp_hdle, USBC_EP_TYPE_TX)){
			USBC_Dev_EpClearStall(usbd_bsp_hdle, USBC_EP_TYPE_TX);

			goto ep_END;
		}

		//如果fifo里面没有数据，则write_fifo,写req的buffer数据到端点FIFO中
		if (!USBC_Dev_IsWriteDataReady(usbd_bsp_hdle, USBC_EP_TYPE_TX) && req){
			write_fifo(ep->ep_father, req, &env_all);
		}
	}else{  //OUT ep
		if (USBC_Dev_IsEpStall(usbd_bsp_hdle, USBC_EP_TYPE_RX)){
			USBC_Dev_EpClearStall(usbd_bsp_hdle, USBC_EP_TYPE_RX);

			goto ep_END;
		}

		//当fifo内有数据的时候，就继续读取之
		if (USBC_Dev_IsReadDataReady(usbd_bsp_hdle, USBC_EP_TYPE_RX) && req){
		   read_fifo(ep->ep_father, req,&env_all);
		}
	}

ep_END:
	//还原旧的ep
	_select_active_ep(old_ep_index);
}

/* 过滤没用的中断, 保留 disconect, reset, resume, suspend */
static u32 filtrate_irq_misc(u32 irq_misc)
{
	u32 irq = irq_misc;

	irq &= ~(USBC_INTUSB_VBUS_ERROR | USBC_INTUSB_SESSION_REQ | USBC_INTUSB_CONNECT | USBC_INTUSB_SOF);
	USBC_INT_ClearMiscPending(usbd_bsp_hdle, USBC_INTUSB_VBUS_ERROR);
	USBC_INT_ClearMiscPending(usbd_bsp_hdle, USBC_INTUSB_SESSION_REQ);
	USBC_INT_ClearMiscPending(usbd_bsp_hdle, USBC_INTUSB_CONNECT);
	USBC_INT_ClearMiscPending(usbd_bsp_hdle, USBC_INTUSB_SOF);

	return irq;
}

static void throw_away_all_urb(struct usbd_udc * udc)
{
	int k = 0;

	DMSG_TEST("irq: reset happen, throw away all urb\n");
	for(k = 0; k < FEL_ENDPOINTS; k++){
		nuke(udc, (struct usb_ep * )&(udc->ep[k]));
	}
}

/*
*******************************************************************************
*                     usbd_udc_irq
*
* Description:
*    中断处理函数
*
* Parameters:
*    irq  :   中断模式
*
* Return value:
*    无
*
* note:
*    无
*
*******************************************************************************
*/

void usbd_udc_irq(void *p_arg)
{
	struct usbd_udc * udc 	= &my_usbd_udc;
	s32 i 					= 0;
	s32 int_pendding_misc 	= 0;
	s32 int_pendding_tx04 	= 0;
	s32 int_pendding_rx14 	= 0;
	u32 reg_temp 			= 0;

	USB_OS_ENTER_CRITICAL(udc->lock);

	//--<1>--读中断寄存器, tx 中断寄存器, rx 中断寄存器
	int_pendding_misc = read_INT_pendding_misc(&env_all);
	int_pendding_tx04 = read_INT_pendding_tx(&env_all);
	int_pendding_rx14 = read_INT_pendding_rx(&env_all);
	int_pendding_misc = filtrate_irq_misc(int_pendding_misc);
	//__msg("usbd irq coming.....int_pendding_misc=%d ..int_pendding_tx04=%d......int_pendding_rx14=%d\n",int_pendding_misc,int_pendding_tx04,int_pendding_rx14);
	while(int_pendding_misc || int_pendding_tx04 || int_pendding_rx14)
	{
		DMSG_TEST("irq: misc = %x, tx = %x, rx = %x\n", int_pendding_misc, int_pendding_tx04, int_pendding_rx14);

		//--<2>--reset处理
		if (int_pendding_misc & USBC_INTUSB_RESET)
		{
			DMSG_INFO("IRQ: reset\n");
			//clear_irq_pendding_udc();
			USBC_INT_ClearMiscPending(usbd_bsp_hdle, USBC_INTUSB_RESET);
			clear_INT_pendding_all(&env_all);
			USBC_SelectActiveEp(usbd_bsp_hdle, 0);
			USBC_Dev_SetAddress_default(usbd_bsp_hdle);
			#ifdef USB_MOV_DATA_BY_DMA
				//--<2-4>--如果DMA正在工作就停止dma，并且把bus切回到pio
				if(DMA_Hdle != NULL)
				{
					do_usbd_dma_work(udc);
				}
			#endif

			throw_away_all_urb(udc);

			//--<2-1>--sent msg to monitor
			if(is_in_bulk)
			{
				#ifdef  USBD_PARTITION_MANAGER
					part_callback(USB_PART_RESET);
				#endif
			}

			//--<2-2>--清除suspend标志
			is_in_bulk = 0;

			#ifdef    USBD_HS_TO_FS
				//--<2-3>--默认为hs，中途转fs
				reg_temp = USBC_Dev_QueryTransferMode(usbd_bsp_hdle);
				if((reg_temp != USBC_TS_MODE_HS || is_in_bulk) && (is_hs_to_fs == 0) && (usbd_func != 2))
				{
					//--<2-3-1>--清除hs使能
					USBC_Dev_ConfigTransferMode(usbd_bsp_hdle, USBC_TS_TYPE_BULK, USBC_TS_MODE_FS);

					//--<2-3-2>--进入低速模式
					udc->gadget->speed 	= USB_SPEED_FULL;
					udc->ep0state		= EP0_IDLE;
					eLIBs_printf("\n+++++++++++++++++++++++++++++++++++++\n");
					eLIBs_printf(" usb enter full speed. reset\n");
					eLIBs_printf("\n+++++++++++++++++++++++++++++++++++++\n");
					//--<2-3-3>--清除所有ep请求
					nuke(udc, &udc->ep[0]);
					is_hs_to_fs = 1;
				}
			#endif  /* USBD_HS_TO_FS */

			udc->ep0state = EP0_IDLE;
			USB_OS_CPU_SR_Restore(udc->lock);
			return ;
		}

		//--<3>--suspend ,resume 不支持，只是清理中断而已
		if (int_pendding_misc & USBC_INTUSB_RESUME)
		{
			DMSG_INFO("IRQ: resume\n");
			clear_INT_pendding_bits_misc(&env_all, USBC_INTUSB_RESUME);
			USBC_INT_ClearMiscPending(usbd_bsp_hdle, USBC_INTUSB_RESUME);
			udc->ep0state = EP0_IDLE;
		}

		if (int_pendding_misc & USBC_INTUSB_SUSPEND)
		{
			DMSG_INFO("IRQ: suspend\n");
			clear_INT_pendding_bits_misc(&env_all, USBC_INTUSB_SUSPEND);
			USBC_INT_ClearMiscPending(usbd_bsp_hdle, USBC_INTUSB_SUSPEND);

			if(is_in_bulk)
			{
				//--<3-1>--卸载分区
                if (usbd_func == 1)
                {                	
					extern void hid_callback(u32  state);
                    hid_callback(USB_PART_SUSPEND);
                }
				else if (usbd_func == 2)
				{
					extern void cdc_callback(u32  state);
					cdc_callback(USB_PART_SUSPEND);
				}
                else
                {
#ifdef  USBD_PARTITION_MANAGER
					extern void part_callback(u32  state);
						part_callback(USB_PART_SUSPEND);
#endif
				}
            }
			//--<3-3>--清理状态
			udc->ep0state = EP0_IDLE;
		}
		//ubsd 断开连接中断
		if(int_pendding_misc & USBC_INTUSB_DISCONNECT)
		{
			clear_INT_pendding_bits_misc(&env_all, USBC_INTUSB_DISCONNECT);
			USBC_INT_ClearMiscPending(usbd_bsp_hdle, USBC_INTUSB_DISCONNECT);
			DMSG_INFO("usbd: irq disconnect\n");
            {
                if (usbd_func == 1)
                {
					extern void hid_callback(u32  state);
                    hid_callback(USBC_INTUSB_DISCONNECT);
                }
				else if (usbd_func == 2)
				{
					extern void cdc_callback(u32  state);
					cdc_callback(USBC_INTUSB_DISCONNECT);
				}
                else
                {
#ifdef  USBD_PARTITION_MANAGER
					extern void part_callback(u32  state);
					part_callback(USBC_INTUSB_DISCONNECT);
#endif
				}
            }

        }
		//--<4>--其他类型的中断
		#if 0
			if(int_pendding_misc != 0)
			{
				DMSG_PANIC("\n\nERROR : have some misc INT not processed ,int_pendding_misc = 0x%x\n\n\n",int_pendding_misc);
			}
		#endif

		//--<5>--ep0中断处理
		if (int_pendding_tx04 & USBC_INTTx_FLAG_EP0)
		{
			DMSG_TEST("IRQ: ep0\n");

			//clear irq pendding
			clear_INT_pendding_bits_tx(&env_all, USBC_INTTx_FLAG_EP0);
			USBC_INT_ClearEpPending(usbd_bsp_hdle, USBC_EP_TYPE_TX, 0);

			//选择USB速度
			if(udc->gadget->speed == USB_SPEED_UNKNOWN)
			{
				if(USBC_Dev_QueryTransferMode(usbd_bsp_hdle) == USBC_TS_MODE_HS)
				{
					udc->gadget->speed = USB_SPEED_HIGH;
				}
				else
				{
					udc->gadget->speed= USB_SPEED_FULL;

					DMSG_INFO("\n+++++++++++++++++++++++++++++++++++++\n");
					DMSG_INFO(" usb enter full speed. ep0\n");
					DMSG_INFO("\n+++++++++++++++++++++++++++++++++++++\n");
				}
			}

			handle_ep0(udc , &env_all);
		}

		//--<6>--check tx
		for (i = 1; i <= USBC_MAX_EP_NUM; i++)
		{
			u32 tmp = 1 << i;

			if (int_pendding_tx04 & tmp)
			{
				int j = 0;

				//Clear the interrupt bit
				clear_INT_pendding_bits_tx(&env_all, tmp);
				USBC_INT_ClearEpPending(usbd_bsp_hdle, USBC_EP_TYPE_TX, i);

				//找到IN方向的
				for(j = 1 ;j < FEL_ENDPOINTS;j++)
				{
					if((((struct usbd_ep * )(udc->ep[j].usb_ep_extend))->bEndpointAddress & 0x80) == 0x80)
					{
						handle_ep((struct usbd_ep *)(udc->ep[j].usb_ep_extend));
					}
				}
			}
		}

		//--<7>--check rx
		for (i = 1; i <= USBC_MAX_EP_NUM; i++)
		{
			u32 tmp = 1 << i;

			if (int_pendding_rx14 & tmp)
			{
				int j = 0;

				//Clear the interrupt bit
				clear_INT_pendding_bits_rx(&env_all, tmp);
				USBC_INT_ClearEpPending(usbd_bsp_hdle, USBC_EP_TYPE_RX, i);

				for(j = 1 ;j < FEL_ENDPOINTS;j++)
				{
					if((((struct usbd_ep * )(udc->ep[j].usb_ep_extend))->bEndpointAddress & 0x80) == 0x00)
					{
						handle_ep((struct usbd_ep * )(udc->ep[j].usb_ep_extend));
					}
				}
			}
		}

		//clear_irq_pendding_udc();
		clear_INT_pendding_all(&env_all);

		//--<8>--读中断寄存器, tx 中断寄存器, rx 中断寄存器
		int_pendding_misc = read_INT_pendding_misc(&env_all);
		int_pendding_tx04 = read_INT_pendding_tx(&env_all);
		int_pendding_rx14 = read_INT_pendding_rx(&env_all);

		//----SOF中断会时常发生，这里先过滤掉??????????
		int_pendding_misc = filtrate_irq_misc(int_pendding_misc);
	}

	clear_INT_pendding_all(&env_all);

	USB_OS_CPU_SR_Restore(udc->lock);
}


/*
*******************************************************************************
*                     usbd_udc_enable
*
* Description:
*    udc使能，并且初始化
*
* Parameters:
*    udc  :   usb device controller
*
* Return value:
*    无
*
* note:
*    无
*
*******************************************************************************
*/
static void usbd_udc_enable(struct usbd_udc * udc)
{
	if(udc == NULL ){
		DMSG_PANIC("PANIC : usbd_udc_enable() : input == NULL\n");
		return ;
	}

	//--<1>--电源管理，选择USB 速度模式
#ifdef	CONFIG_USB_GADGET_DUALSPEED
	USBC_Dev_ConfigTransferMode(usbd_bsp_hdle, USBC_TS_TYPE_BULK, USBC_TS_MODE_HS);
#else
	USBC_Dev_ConfigTransferMode(usbd_bsp_hdle, USBC_TS_TYPE_BULK, USBC_TS_MODE_FS);
#endif

	if(0 == is_usb_audio)
	{
		//--<2>--配置ep1、ep2 的属性，设置FIFO的size和addr
		//ep2 //rx		
		_select_active_ep(FEL_EP_BULK_OUT_INDEX);		
#ifdef USBD_HID_REPORT_LENGTH_1024	
		if (usbd_func == 1) //hid
		{
			USBC_ConfigFifo(usbd_bsp_hdle, USBC_EP_TYPE_RX, 0, 1024, 64 + 1024);
		}
		else
#endif			
		{
			USBC_ConfigFifo(usbd_bsp_hdle, USBC_EP_TYPE_RX, USBD_FIFO_NUM, 512, 64 + 1024);
		}

		//ep1 //tx
		_select_active_ep(FEL_EP_BULK_IN_INDEX);
#ifdef USBD_HID_REPORT_LENGTH_1024	
		if (usbd_func == 1) //hid
		{
			USBC_ConfigFifo(usbd_bsp_hdle, USBC_EP_TYPE_TX, 0, 1024, 64);
		}
		else
#endif			
		{
			USBC_ConfigFifo(usbd_bsp_hdle, USBC_EP_TYPE_TX, USBD_FIFO_NUM, 512, 64);
		}
	}

	//--<3>--disable all interrupt
	USBC_INT_DisableUsbMiscAll(usbd_bsp_hdle);
	USBC_INT_DisableEpAll(usbd_bsp_hdle, USBC_EP_TYPE_RX);
	USBC_INT_DisableEpAll(usbd_bsp_hdle, USBC_EP_TYPE_TX);

	//--<4>--开启session end, reset、resume、suspend中断
	USBC_INT_EnableUsbMiscUint(usbd_bsp_hdle, USBC_BP_INTUSB_SUSPEND);
	USBC_INT_EnableUsbMiscUint(usbd_bsp_hdle, USBC_BP_INTUSB_RESUME);
	USBC_INT_EnableUsbMiscUint(usbd_bsp_hdle, USBC_BP_INTUSB_RESET);
	USBC_INT_EnableUsbMiscUint(usbd_bsp_hdle, USBC_BP_INTUSB_DISCONNECT);

	//--<5>--enbale ep0_tx_irq
	USBC_INT_EnableEp(usbd_bsp_hdle, USBC_EP_TYPE_TX, 0);
}

/*
*******************************************************************************
*                     usbd_udc_enable
*
* Description:
*    udc使能，并且初始化
*
* Parameters:
*    udc  :   usb device controller
*
* Return value:
*    0   :  成功
*    !1  :  失败
*
* note:
*    无
*
*******************************************************************************
*/
static int usbd_ep_enable(struct usb_ep *_ep, const struct usb_endpoint_descriptor *desc)
{
	struct usbd_udc *dev = NULL;
	struct usbd_ep *ep   = NULL;
	u32 max              = 0;
	u32 old_ep_index     = 0;

	//--<1>--找到需要初始化的ep
	if (!_ep || !desc || _ep->name == ep0name || desc->bDescriptorType != USB_DT_ENDPOINT){
		DMSG_PANIC("PANIC : input error,_ep = %x , desc = %x\n", _ep ,  desc);
		return -EINVAL;
	}

	if (_ep->name == ep0name || desc->bDescriptorType != USB_DT_ENDPOINT){
		DMSG_PANIC("PANIC : _ep->name(%s) == ep0name || desc->bDescriptorType(%d) != USB_DT_ENDPOINT\n",
				   _ep->name , desc->bDescriptorType);
		return -EINVAL;
	}

	ep = (struct usbd_ep *)(_ep->usb_ep_extend);
	if(ep == NULL){
		DMSG_PANIC("ERR: usbd_ep_enable, ep = NULL\n");
		return -EINVAL;
	}

	if(ep->desc){
		DMSG_PANIC("ERR: usbd_ep_enable, ep->desc is not NULL\n");
		return -EINVAL;
	}

	dev = ep->dev;
	if (!dev->driver || dev->gadget->speed == USB_SPEED_UNKNOWN){
		DMSG_PANIC("PANIC : dev->driver = %x ?= NULL  dev->gadget->speed =%d ?= USB_SPEED_UNKNOWN\n",
				   dev->driver ,dev->gadget->speed);
		return -ESHUTDOWN;
	}

	max = le16_to_cpu(desc->wMaxPacketSize) & 0x1fff;
	USB_OS_ENTER_CRITICAL(dev->lock);

	old_ep_index = _get_active_ep();

	//--<2>--初始化ep，并且选中ep
	_ep->maxpacket       = max & 0x7ff;
	ep->desc             = desc;
	ep->bEndpointAddress = desc->bEndpointAddress;
	ep->ep_index         = (ep->bEndpointAddress & 0x7f);

	_select_active_ep(ep->ep_index);

	//--<3>--set max packet ,type, direction, address; reset fifo counters
	//enable irq
	if ((ep->bEndpointAddress) & USB_DIR_IN){ /* tx */
#ifdef USBD_HID_REPORT_LENGTH_1024	
		if (usbd_func == 1) //hid
		{
			USBC_Dev_ConfigEp(usbd_bsp_hdle, USBC_TS_TYPE_BULK, USBC_EP_TYPE_TX, 0, _ep->maxpacket & 0x7ff);
			USBC_ConfigFifo(usbd_bsp_hdle, USBC_EP_TYPE_TX, 0, 1024, 64); 
		}
		else
#endif			
		{
			USBC_Dev_ConfigEp(usbd_bsp_hdle, USBC_TS_TYPE_BULK, USBC_EP_TYPE_TX, 1, _ep->maxpacket & 0x7ff);
			USBC_ConfigFifo(usbd_bsp_hdle, USBC_EP_TYPE_TX, USBD_FIFO_NUM, 512, 64); 
		}

		//--<3-1>--开启该ep的tx_irq en
		USBC_INT_EnableEp(usbd_bsp_hdle, USBC_EP_TYPE_TX, ep->ep_index);
	}else{	 /* rx */
#ifdef USBD_HID_REPORT_LENGTH_1024	
		if (usbd_func == 1) //hid
		{
			USBC_Dev_ConfigEp(usbd_bsp_hdle, USBC_TS_TYPE_BULK, USBC_EP_TYPE_RX, 0, _ep->maxpacket & 0x7ff);
			USBC_ConfigFifo(usbd_bsp_hdle, USBC_EP_TYPE_RX, 0, 1024, 1024 + 64);
		}
		else
#endif			
		{
			USBC_Dev_ConfigEp(usbd_bsp_hdle, USBC_TS_TYPE_BULK, USBC_EP_TYPE_RX, 1, _ep->maxpacket & 0x7ff);
			USBC_ConfigFifo(usbd_bsp_hdle, USBC_EP_TYPE_RX, USBD_FIFO_NUM, 512, 1024 + 64);
		}

		//--<3-2>--开启该ep的rx_irq
		USBC_INT_EnableEp(usbd_bsp_hdle, USBC_EP_TYPE_RX, ep->ep_index);
	}

	//还原旧的ep
	_select_active_ep(old_ep_index);

	USB_OS_CPU_SR_Restore(dev->lock);

	return 0;
}


static int usbd_ep_enable_uac(struct usb_ep *_ep, const struct usb_endpoint_descriptor *desc)
{
	struct usbd_udc *dev = NULL;
	struct usbd_ep *ep   = NULL;
	u32 max              = 0;
	u32 old_ep_index     = 0;
	u32 ep_type          = 0;
	u32 ts_type          = 0;
	u32 fifo_size        = 0;
	u32 fifo_addr        = 0;

	//--<1>--找到需要初始化的ep
	if (!_ep || !desc || _ep->name == ep0name || desc->bDescriptorType != USB_DT_ENDPOINT){
		DMSG_PANIC("PANIC : input error,_ep = %x , desc = %x\n", _ep ,  desc);
		return -EINVAL;
	}

	if (_ep->name == ep0name || desc->bDescriptorType != USB_DT_ENDPOINT){
		DMSG_PANIC("PANIC : _ep->name(%s) == ep0name || desc->bDescriptorType(%d) != USB_DT_ENDPOINT\n",
				   _ep->name , desc->bDescriptorType);
		return -EINVAL;
	}

	ep = (struct usbd_ep *)(_ep->usb_ep_extend);
	if(ep == NULL){
		DMSG_PANIC("ERR: usbd_ep_enable, ep = NULL\n");
		return -EINVAL;
	}

	if(ep->desc){
		DMSG_PANIC("ERR: usbd_ep_enable, ep->desc is not NULL\n");
		return -EINVAL;
	}

	dev = ep->dev;
	if (!dev->driver || dev->gadget->speed == USB_SPEED_UNKNOWN){
		DMSG_PANIC("PANIC : dev->driver = %x ?= NULL  dev->gadget->speed =%d ?= USB_SPEED_UNKNOWN\n",
				   dev->driver ,dev->gadget->speed);
		return -ESHUTDOWN;
	}

	USB_OS_ENTER_CRITICAL(dev->lock);

	max = le16_to_cpu(desc->wMaxPacketSize) & 0x1fff;

	//--<2>--初始化ep，并且选中ep
	_ep->maxpacket       = max & 0x7ff;
	ep->desc             = desc;
	ep->bEndpointAddress = desc->bEndpointAddress;
	ep->ep_index         = (ep->bEndpointAddress & 0x7f);

	old_ep_index = _get_active_ep();
	_select_active_ep(ep->ep_index);

	switch(desc->bmAttributes & USB_ENDPOINT_XFERTYPE_MASK){
		case USB_ENDPOINT_XFER_CONTROL:  //ep0(0, 1023)
			ts_type   = USBC_TS_TYPE_CTRL;
			fifo_size = 1024;
			fifo_addr = 0;
		break;

		case USB_ENDPOINT_XFER_BULK:  //ep1(1023, 2047), ep2(2048, 3071)
			ts_type   = USBC_TS_TYPE_BULK;
			fifo_size = 512;
			fifo_addr = ep->ep_index * 1024;
		break;

		case USB_ENDPOINT_XFER_ISOC:  //ep3(3072, 5119)
			ts_type   = USBC_TS_TYPE_ISO;
			fifo_size = 1024;
			fifo_addr = 3072;
	   break;

		case USB_ENDPOINT_XFER_INT:  //ep4(5120, 6143)
			ts_type = USBC_TS_TYPE_INT;
			fifo_size = 1024;
			fifo_addr = 5120;
		break;

		default:
			DMSG_PANIC("err: unkown ep type(%d)\n", (desc->bmAttributes & USB_ENDPOINT_XFERTYPE_MASK));
			goto end;
	}

	if ((ep->bEndpointAddress) & USB_DIR_IN){ /* tx */
		ep_type = USBC_EP_TYPE_TX;
	}else{	 /* rx */
		ep_type = USBC_EP_TYPE_RX;
	}

	DMSG_UDC_DEBUG("usbd_ep_enable: ts_type(%d), ep_type(%d), fifo_size(%d), fifo_addr(%d)\n",
			  ts_type, ep_type, fifo_size, fifo_addr);

	USBC_Dev_ConfigEp(usbd_bsp_hdle, ts_type, ep_type, USBD_FIFO_NUM, (_ep->maxpacket & 0x7ff));
	USBC_ConfigFifo(usbd_bsp_hdle, ep_type, USBD_FIFO_NUM, fifo_size, fifo_addr);

	if(ts_type == USBC_TS_TYPE_ISO){
		USBC_Dev_IsoUpdateEnable(usbd_bsp_hdle);
	}

	USBC_INT_EnableEp(usbd_bsp_hdle, ep_type, ep->ep_index);

end:
	//还原旧的ep
	_select_active_ep(old_ep_index);

	//USBC_PrintUSBReg(usbd_bsp_hdle, 0, 5, "usbd_ep_enable", eLIBs_printf);

	USB_OS_CPU_SR_Restore(dev->lock);

	return 0;
}

/*
*******************************************************************************
*                     usbd_ep_disable
*
* Description:
*    禁止ep
*
* Parameters:
*    ep  :   目标ep
*
* Return value:
*    0   :  成功
*    !1  :  失败
*
* note:
*    无
*
*******************************************************************************
*/
static int usbd_ep_disable(struct usb_ep *_ep)
{
	struct usbd_ep *ep = NULL;
	u32 old_ep_index     = 0;

	if(_ep == NULL){
		DMSG_PANIC("ERR: usbd_ep_disable: input = NULL\n");
		return -EINVAL;
	}

	ep = (struct usbd_ep *)_ep->usb_ep_extend;

	//--<1>--找到需要初始化的ep
	if (!_ep || !ep || !ep->desc){
		DMSG_PANIC("PANIC : %s not enabled\n", _ep ? _ep->name : "");
		return -EINVAL;
	}

	ep = (struct usbd_ep *)(_ep->usb_ep_extend);

	USB_OS_ENTER_CRITICAL(ep->dev->lock);

	old_ep_index = _get_active_ep();

	_select_active_ep(ep->ep_index);

	//--<2>--情况ep的所有req
	ep->desc = NULL;
	nuke(ep->dev, _ep);

	//--<3>--ep disable
	if ((ep->bEndpointAddress) & USB_DIR_IN){ /* tx */
		USBC_Dev_ConfigEp_Default(usbd_bsp_hdle, USBC_EP_TYPE_TX);
		USBC_INT_DisableEp(usbd_bsp_hdle, USBC_EP_TYPE_TX, ep->ep_index);
	}else{ /* rx */
		USBC_Dev_ConfigEp_Default(usbd_bsp_hdle, USBC_EP_TYPE_RX);
		USBC_INT_DisableEp(usbd_bsp_hdle, USBC_EP_TYPE_RX, ep->ep_index);
	}

	//--<4>--还原旧的ep
	_select_active_ep(old_ep_index);

	USB_OS_CPU_SR_Restore(ep->dev->lock);

	return 0;
}

/*
*******************************************************************************
*                     usbd_alloc_request
*
* Description:
*    申请ep操作请求
*
* Parameters:
*    _ep       :  目标ep
*    mem_flags :  内存分配方式
*
* Return value:
*    返回申请的请求的地址
*
* note:
*    无
*
*******************************************************************************
*/
static struct usb_request *usbd_alloc_request(struct usb_ep *_ep, unsigned int mem_flags)
{
	struct usbd_ep *ep = NULL;
	struct usb_request *req = NULL;

	if(_ep == NULL){
		DMSG_PANIC("PANIC : usbd_alloc_request() input == NULL\n");
		return NULL;
	}

	//--<1>--找到ep
	ep = (struct usbd_ep *)(_ep->usb_ep_extend);

	//--<2>--为ep的request 分配内存
	req = (struct usb_request *)usbd_req_buffer_malloc();
	if (req == NULL){
		DMSG_PANIC("ERR : usbd_req_buffer_malloc() malloc requset == NULL\n");
		return NULL;
	}

	USB_OS_MEMSET(req, 0, sizeof *req);

	ep->queue = NULL;

	return req;
}

/*
*******************************************************************************
*                     usbd_free_request
*
* Description:
*    释放申请ep操作请求
*
* Parameters:
*    _ep  :  req所属的ep
*    req :  请求
*
* Return value:
*    无
*
* note:
*    无
*
*******************************************************************************
*/
static void usbd_free_request(struct usb_ep *_ep, struct usb_request *_req)
{
	//--<1>--只释放usb_request结构，不关心别的
	if(_ep == NULL || _req == NULL){
		DMSG_PANIC("PANIC : usbd_free_request() input == NULL\n");
		return ;
	}

	usbd_req_buffer_free((void *)_req);

	_req = NULL;
}

static int _adjust_bytes_2_npage_1k(int bytes)
{
	return  (bytes + (1024-1)) >> 10;
}

/*
*******************************************************************************
*                     usbd_alloc_buffer
*
* Description:
*    请存储空间
*
* Parameters:
*    ep    :  目标ep
*    bytes :  存储空间大小
*    dma   :  dma地址
*
* Return value:
*    无
*
* note:
*    无
*
*******************************************************************************
*/
static void *usbd_alloc_buffer(struct usb_ep *_ep, unsigned bytes, void * dma, unsigned int mem_flags)
{
	void *retval = 0;
	int npage_1k = 0;

	if(_ep == NULL || bytes == 0 || dma == NULL ){
		DMSG_PANIC("PANIC : usbd_alloc_buffer() input == NULL\n");

		return NULL;
	}

	if (!the_controller->driver){
		return 0;
	}

	//调整
	npage_1k = _adjust_bytes_2_npage_1k(bytes);

	retval = (void *)USB_OS_PAGE_MALLOC(npage_1k);
	if (retval == NULL){
		DMSG_PANIC("PANIC : usbd_alloc_buffer() malloc fail\n");
		return NULL;
	}
	*(int *)dma =NULL;

	return retval;
}

/*
*******************************************************************************
*                     usbd_alloc_buffer
*
* Description:
*    释放申请的存储空间
*
* Parameters:
*    ep  :  目标ep
*    buf ： 存储空间首地址
*    dma :  dma地址
*    bytes : 存储空间的长度
*
* Return value:
*    无
*
* note:
*    无
*
*******************************************************************************
*/
static void usbd_free_buffer(struct usb_ep *_ep, void *buf, void * dma, u32 bytes)
{
	int npage_1k = 0;

	if(_ep == NULL || bytes == 0){
		DMSG_PANIC("PANIC : usbd_free_buffer() input == NULL\n");
		return ;
	}

	//调整
	npage_1k = _adjust_bytes_2_npage_1k(bytes);

	if (bytes){
		USB_OS_PAGE_FREE(buf,npage_1k);
		buf = NULL;
	}
}

/*
*******************************************************************************
*                     usbd_queue
*
* Description:
*    ep请求处理。ep->queue为空，就直接处理。否则就去排队。
*
* Parameters:
*    _ep  :  目标ep
*    req  ： ep操作请求
*
* Return value:
*    无
*
* note:
*    无
*
*******************************************************************************
*/
static int usbd_queue(struct usb_ep *_ep, struct usb_request *req)
{
	struct usbd_ep *ep = NULL;
	struct usbd_udc *dev = NULL;

	//--<1>--判断端点和请求是否有效
	if(_ep == NULL || req == NULL ){
		DMSG_PANIC("PANIC : usbd_queue() input == NULL\n");
		return -EINVAL;
	}

	//--<2>--找到ep
	ep = (struct usbd_ep *)(_ep->usb_ep_extend);
	if ((ep == NULL || (!ep->desc && _ep->name != ep0name))){
		DMSG_PANIC("PANIC : usbd_queue: inval 2\n");
		return -EINVAL;
	}

	//--<3>--判断设备的操作函数是否有效，并且速度时可知的
	dev = ep->dev;
	if (!dev->driver || dev->gadget->speed == USB_SPEED_UNKNOWN){
		DMSG_PANIC("ERR : dev->driver=%x, dev->gadget->speed=%x\n",
				   dev->driver, dev->gadget->speed);
		return -ESHUTDOWN;
	}

	USB_OS_ENTER_CRITICAL(dev->lock);

	if (!req){
		 DMSG_PANIC("ERR: req is NULL\n");

		USB_OS_CPU_SR_Restore(dev->lock);
		return -EINVAL;
	}

	if (!req->complete || !req->buf){
		 DMSG_PANIC("PANIC : usbd_queue: req = 0x%x,complete = 0x%x ,buf = 0x%x ,req_list = 0x%x\n",
						req ,req->complete, req->buf, list_empty(ep->queue));

		USB_OS_CPU_SR_Restore(dev->lock);
		return -EINVAL;
	}

	req->status = -EINPROGRESS;
	req->actual = 0;

	//--<4>--req入对,队列的是没有头的
	if ((req != NULL)){
		struct list_head * list = _list_head_malloc_init();

		if (list)
		{
			list->data = req;
			req->wrapper = list;

			if(ep->queue == NULL)
			{
				ep->queue = list;
			}
			else
			{
				//把请求加入ep 队列中
				list_add_tail(list, ep->queue);
			}
		}else{
			DMSG_PANIC("PANIC : usbd_queue(): no mem\n");
			USB_OS_CPU_SR_Restore(dev->lock);

			return -ENOMEM;
		}
	}

	//--<5>--根据ep 的属性，选择相应的状态控制寄存器
	if (ep->bEndpointAddress){
		_select_active_ep(ep->bEndpointAddress & 0x7F);
	}

	DMSG_DEDUG("q:(%d)\n", req->length);
	DMSG_TEST("queue: ep = (%d, %d), tx = %x, rx = %x, conter = %d\n", ep->ep_index, (ep->bEndpointAddress & 0x7F),
													USBC_TestMode_ReadReg(usbd_bsp_hdle, 0x12, 16),
													USBC_TestMode_ReadReg(usbd_bsp_hdle, 0x16, 16),
													USBC_ReadLenFromFifo(usbd_bsp_hdle, USBC_EP_TYPE_RX));

	//--<6>--处理req
	if (list_empty(ep->queue)){
		if (ep->bEndpointAddress == 0 /* ep0 */ ){
			switch (dev->ep0state){
				case EP0_IN_DATA_PHASE:
					 if (write_fifo(_ep, req, &env_all)){
						req = NULL;
					 }
				break;

				case EP0_OUT_DATA_PHASE:
					if(1 == is_usb_audio)
					{
						if(req->length == 0)
						{
						// nothing to do here
						 //dev->ep0state = EP0_IDLE;
						 //req = NULL;
							 if(read_fifo(_ep, req, &env_all)){
								req = NULL;
							 }
						}
					}
					else
					{
						if (req->length && dev->ep0state == EP0_OUT_DATA_PHASE) {
							while (!USBC_Dev_IsReadDataReady(usbd_bsp_hdle, USBC_EP_TYPE_EP0));
//							eLIBs_printf("%s %d req->length:%d\n", __func__, __LINE__, req->length);
						}
						if ((!req->length) || (USBC_Dev_IsReadDataReady(usbd_bsp_hdle, USBC_EP_TYPE_EP0) && read_fifo(_ep, req, &env_all))) {					
								dev->ep0state = EP0_IDLE;
								req = NULL;
						}
										// nothing to do here
						dev->ep0state = EP0_IDLE;
						req = NULL;
					}
				break;

				default:
					 USB_OS_CPU_SR_Restore(dev->lock);
					 return -EL2HLT;
			}
		}else if ((ep->bEndpointAddress & USB_DIR_IN) != 0 && (!USBC_Dev_IsWriteDataReady(usbd_bsp_hdle, USBC_EP_TYPE_TX))){
			if(write_fifo(_ep, req,&env_all)){
				req = NULL;
			}
		}else if(((ep->bEndpointAddress & USB_DIR_IN) == 0) && USBC_Dev_IsReadDataReady(usbd_bsp_hdle, USBC_EP_TYPE_RX)){
			if(read_fifo(_ep, req ,&env_all)){
				req = NULL;
			}
		}
	}else{
		DMSG_TEST("usbd_queue: ep->queue have tow member\n");
	}

	USB_OS_CPU_SR_Restore(dev->lock);

	return 0;
}

/*
*******************************************************************************
*                     usbd_dequeue
*
* Description:
*    从ep->queue中找出对应的req，并且删除。
*
* Parameters:
*    _ep  :  目标ep
*    req  ： ep操作请求
*
* Return value:
*    无
*
* note:
*    无
*
*******************************************************************************
*/
static int usbd_dequeue(struct usb_ep *_ep, struct usb_request *req)
{
	struct usbd_ep *ep;
	struct usbd_udc *udc;
	int retval = -EINVAL;

	if (!the_controller->driver){
		DMSG_PANIC("PANIC : usbd_dequeue() driver == NULL\n");
		return -ESHUTDOWN;
	}

	if (!_ep || !req){
		DMSG_PANIC("PANIC : usbd_dequeue() input == NULL\n");
		return retval;
	}

	ep = (struct usbd_ep *)(_ep->usb_ep_extend);
	udc = ep->dev;

	//--<1>--del this req from the ep
	USB_OS_ENTER_CRITICAL(udc->lock);
	{
		struct list_head * list_head	= ep->queue;
		struct list_head * list_now 	= NULL;
		struct list_head * list_next 	= NULL;

		//--<2>--查找queue的头
		if(list_head != NULL){
			if(req == list_head->data){
				//--<2-1>--如果queue还有其他成员，就把ep->queue指向成员
				if(list_empty(list_head)){
					ep->queue = NULL;
				}else{
					ep->queue = list_head->next;
					list_del_init(list_head);
				}

				_list_head_free(list_head);
				list_head = NULL;
				retval = 0;

				goto do_req;
			}
		}else{
			DMSG_PANIC("ERR: ep->queue == NULL\n");
			USB_OS_CPU_SR_Restore(udc->lock);
			return retval;
		}

		//--<3>--从queue头以外的node查找，遇到链表头就退出
		list_now = list_head->next;
		while(list_now != list_head){
			list_next = list_now->next;

			//--<3-1>--找到req就将其从链表中删除, 并释放资源
			if(list_now->data == req){
				list_del_init(list_now);
				_list_head_free(list_now);
				list_now = NULL;

				retval = 0;
				break;
			}

			list_now = list_next;
		}
	}

do_req:
	//--<4>--唤醒msc的线程
	if(retval == 0){
		req->status 	= -ECONNRESET;
		req->wrapper	= NULL;
		req->actual 	= 0;

		//为了避免get_command获得错误数据
		USB_OS_MEMSET(req->buf, 0, req->length);

		req->complete(_ep, req);
	}

	USB_OS_CPU_SR_Restore(udc->lock);

	return retval;
}

static int usbd_set_halt(struct usb_ep *_ep, int value)
{
	//DMSG_PANIC("PANIC : usbd_set_halt() not support now!!!\n");

	return 0;
}

static int usbd_fifo_status(struct usb_ep *_ep)
{
	//DMSG_PANIC("PANIC : usbd_fifo_status() not support now!!!\n");

	return 0;
}

static void usbd_fifo_flush(struct usb_ep *_ep)
{
	//DMSG_PANIC("PANIC : usbd_fifo_flush() not support now!!!\n");

	return;
}

//====================================================
static int usbd_usb_gadget_ops_get_frame(struct usb_gadget * p_usb_gadget)
{
	if(p_usb_gadget == NULL ){
		DMSG_PANIC("PANIC : usbd_usb_gadget_ops_get_frame() : input == NULL\n");
		return -1;
	}
	//DMSG_PANIC("PANIC : usbd_usb_gadget_ops_get_frame()  not support now:(\n");

	return 0;
}
static int usbd_usb_gadget_ops_wakeup(struct usb_gadget * p_usb_gadget)
{
	if(p_usb_gadget == NULL ){
		DMSG_PANIC("PANIC : usbd_usb_gadget_ops_wakeup() : input == NULL\n");
		return -1;
	}
	//DMSG_PANIC("PANIC : usbd_usb_gadget_ops_wakeup()  not support now:(\n");

	return 0;
}

static int usbd_usb_gadget_ops_set_selfpowered(struct usb_gadget * p_usb_gadget,int is_selfpowered)
{
	if(p_usb_gadget == NULL ){
		DMSG_PANIC("PANIC : usbd_usb_gadget_ops_set_selfpowered() : input == NULL\n");
		return -1;
	}
	//DMSG_PANIC("PANIC : usbd_usb_gadget_ops_set_selfpowered()  not support now:(\n");
	return 0;
}

static int usbd_usb_gadget_ops_vbus_session(struct usb_gadget * p_usb_gadget,int is_active)
{
	if(p_usb_gadget == NULL ){
		DMSG_PANIC("PANIC : usbd_usb_gadget_ops_vbus_session() : input == NULL\n");
		return -1;
	}
	//DMSG_PANIC("PANIC : usbd_usb_gadget_ops_vbus_session()  not support now:(\n");
	return 0;
}

static int usbd_usb_gadget_ops_vbus_draw(struct usb_gadget * p_usb_gadget,int mA)
{
	if(p_usb_gadget == NULL ){
		DMSG_PANIC("PANIC : usbd_usb_gadget_ops_vbus_draw() : input == NULL\n");
		return -1;
	}
	//DMSG_PANIC("PANIC : usbd_usb_gadget_ops_vbus_draw()  not support now:(\n");
	return 0;
}

static int usbd_usb_gadget_ops_pullup(struct usb_gadget * p_usb_gadget,int is_on)
{
	if(p_usb_gadget == NULL ){
		DMSG_PANIC("PANIC : usbd_usb_gadget_ops_pullup() : input == NULL\n");
		return -1;
	}
	//DMSG_PANIC("PANIC : usbd_usb_gadget_ops_pullup()  not support now:(\n");
	return 0;
}

static int usbd_usb_gadget_ops_ioctl(struct usb_gadget * p_usb_gadget,u32  code ,u32 para)
{
	if(p_usb_gadget == NULL ){
		DMSG_PANIC("PANIC : usbd_usb_gadget_ops_ioctl() : input == NULL\n");
		return -1;
	}
	//DMSG_PANIC("PANIC : usbd_usb_gadget_ops_ioctl()  not support now:(\n");
	return 0;
}

#ifdef  USB_MOV_DATA_BY_DMA

/*
***************************************************************
*                             usbd_udc_probe
*
* Description:
*     dma中断处理函数
* Parameters:
*     无
* Return value:
*     无
* Notes:
*     无
* history:
*     注意这里的状态清理步骤, 没有十足的把握，请不要改动
*
*     2008.12.18 修改了清理tx/rx的dma state的方法，
*                以前是取整个16bit，修改高8bit，再写回去，现在
*                改为只修改高8bit，后写回去
***************************************************************
*/
static void handle_dma(void)
{
	struct usbd_udc * udc = &my_usbd_udc;
	struct usb_ep  *ep = NULL;
	struct usbd_ep  *ep_ext = NULL;
	struct usb_request *req = NULL;
	u8  old_ep_index = 0;
	u32 half = 0;     //半包
	int i = 0;
	int is_complete = 0;

	DMSG_TEST("ds\n");

	USB_OS_ENTER_CRITICAL(udc->lock);

	//--<1>--找到ep所属的中断
	for(i = 1; i < USBD_UDC_MAX_EP_NR; i++){
		if(udc->extend_ep[i].dma.dma_working){
			ep = &udc->ep[i];
			ep_ext = &udc->extend_ep[i];
			break;
		}
	}

	if(i >= USBD_UDC_MAX_EP_NR){
		DMSG_PANIC("ERR: handle_dma: unkown dma irq happen\n");
		goto dma_failed;
	}

	old_ep_index = _get_active_ep();  //保存旧的ep

	_select_active_ep(ep_ext->ep_index);

	//--<2>--如果最后一个包是半包，清除tx的autoset或rx的autoclear
	half = ep_ext->dma.dma_bytes % (ep->maxpacket);
	if(half){
		if((ep_ext->bEndpointAddress) & USB_DIR_IN){
			USBC_Dev_ClearEpDma(usbd_bsp_hdle, USBC_EP_TYPE_TX);
			USBC_Dev_WriteDataStatus(usbd_bsp_hdle, USBC_EP_TYPE_TX, 1);
		}else{
			USBC_Dev_ClearEpDma(usbd_bsp_hdle, USBC_EP_TYPE_RX);
			USBC_Dev_ReadDataStatus(usbd_bsp_hdle, USBC_EP_TYPE_RX, 1);
		}
	}

	//--<3>--清除autoset/autoclear、ep_dma_en、ep_dma_mode
	if((ep_ext->bEndpointAddress) & USB_DIR_IN){  //dma_mode1
		USBC_Dev_ClearEpDma(usbd_bsp_hdle, USBC_EP_TYPE_TX);
	}else{  //dma_mode0
		USBC_Dev_ClearEpDma(usbd_bsp_hdle, USBC_EP_TYPE_RX);
	}

	//如果下一个req无效或半包，下一次到来的应该是usb中断
	//--<4>--选择vbus,关dma中断,开usb中断
	disable_dma_sub_irq();
	enable_ep_irq(ep_ext);
	pio_bus();

	//--<5>--一次传输完毕，判断是否传输完毕，
	//半包处理，如果完了，就done掉；如果没有完就继续传
	if(ep_ext->queue != NULL){
		req = (struct usb_request *)ep_ext->queue->data;
		if(req == NULL){
			DMSG_PANIC("handle_dma: %s, req == NULL.\n", ep->name);
			goto dma_failed;
		}

		req->actual += ep_ext->dma.dma_bytes;
		if(req->actual != req->length){
			DMSG_TEST("handle_dma: do half packet, want(%d), real(%d)\n", req->length, req->actual);

			if(req && (ep_ext->bEndpointAddress & USB_DIR_IN)
				&& (!USBC_Dev_IsWriteDataReady(usbd_bsp_hdle, USBC_EP_TYPE_TX))){

				if(write_fifo(ep, req,&env_all)){
					req = NULL;
					is_complete = 1;
				}
			}else if(req && ((ep_ext->bEndpointAddress & USB_DIR_IN) == 0)
					&& USBC_Dev_IsReadDataReady(usbd_bsp_hdle, USBC_EP_TYPE_RX)){

				 if(read_fifo(ep, req , &env_all)){
					req = NULL;
					is_complete = 1;
				 }
			}
		}else{
			done(ep, req, 0);
			is_complete = 1;
		}
	}else{
		DMSG_PANIC("handle_dma: %s, ep_ext->queue == NULL.\n", ep->name);
		goto dma_failed;
	}

	//--<6>--清理ep的dma相关状态
	ep_ext->dma.dma_working = 0;
	ep_ext->dma.dma_bytes = 0;

	//--<7>--取出ep的下一个req,可能是double buffer的req
	if(is_complete){
		struct usb_request *req_next = NULL;

		if (ep_ext->queue != NULL /*|| !list_empty(ep_ext->queue)*/){
			req_next = (struct usb_request *)ep_ext->queue->data;

			DMSG_TEST("handle_dma: tow member, want(%d), real(%d)\n", req_next->length, req_next->actual);

			if(req_next && (ep_ext->bEndpointAddress & USB_DIR_IN)
				&& (!USBC_Dev_IsWriteDataReady(usbd_bsp_hdle, USBC_EP_TYPE_TX))){
				if(write_fifo(ep, req_next, &env_all)){
					req_next = NULL;
				}
			}else if(req_next && ((ep_ext->bEndpointAddress & USB_DIR_IN) == 0)
				  && USBC_Dev_IsReadDataReady(usbd_bsp_hdle, USBC_EP_TYPE_RX)){
				if(read_fifo(ep, req_next , &env_all)){
					req_next = NULL;
				}
			}
		}
	}

	_select_active_ep(old_ep_index);

dma_failed:

	USB_OS_CPU_SR_Restore(udc->lock);

	DMSG_TEST("de\n");

	return ;
}

/*
***********************************************************
* dma中断处理
***********************************************************
*/
__s32 dma_irq_os(void *p_arg)
{
	handle_dma();

	return EPDK_TRUE;
}

/*
***********************************************************
* dma初始化
*
* bit31~24     main interrupt no
* bit23~16     sub interrupt no
* bit1         dma end interrupt flag
* bit0         dma half end interrupt flag
*
***********************************************************
*/
static s32 dma_probe(void)
{
	__s32 ret = 0;

	/* 申请 DMA */
	DMA_Hdle = USB_OS_DMA_Request("USB_DEIVCE", CSP_DMAC_DMATYPE_DEDICATED);
	if(DMA_Hdle == NULL){
		DMSG_PANIC("ERR: USB_OS_DMA_Request failed\n");
		return -1;
	}

	/* 注册 DMA 中断 */
	ret = USB_OS_DMA_RegDmaHdler(DMA_Hdle, CSP_DMA_TRANSFER_END_INT, (__pCBK_t)dma_irq_os, NULL);
	if(ret != EPDK_OK){
		DMSG_PANIC("ERR: USB_OS_DMA_RegDmaHdler failed\n");
		USB_OS_DMA_Release(DMA_Hdle);
		return -1;
	}

	return 0;
}

/*
***********************************************************
* dma注销
***********************************************************
*/
static s32 dma_remove(void)
{
	/* 把dma停下来，并且把bus切回到pio */
	disable_dma_sub_irq();
	USB_OS_DMA_Stop(DMA_Hdle);
	pio_bus();

	/* 注销 DMA 中断 */
	USB_OS_DMA_UnregDmaHdler(DMA_Hdle, CSP_DMA_TRANSFER_END_INT, (__pCBK_t)dma_irq_os);

	/* 释放 DMA 句柄 */
	USB_OS_DMA_Release(DMA_Hdle);

	return 0;
}

#endif

/*
***********************************************************
*初始化struct usb_ep_ops
***********************************************************
*/
static void _init_struct_usb_ep_ops(struct usb_ep_ops * p_usb_ep_ops)
{
	if(p_usb_ep_ops == NULL ){
		DMSG_PANIC("PANIC : _init_struct_usb_ep_ops() : input == NULL\n");
		return ;
	}

	USB_OS_MEMSET(p_usb_ep_ops,0,sizeof(struct usb_ep_ops));

	if(1 == is_usb_audio)
	{
		p_usb_ep_ops->enable		= usbd_ep_enable_uac;
	}
	else
	{
		p_usb_ep_ops->enable		= usbd_ep_enable;
	}
	p_usb_ep_ops->disable		= usbd_ep_disable;

	p_usb_ep_ops->alloc_request	= usbd_alloc_request;
	p_usb_ep_ops->free_request	= usbd_free_request;

	p_usb_ep_ops->alloc_buffer	= usbd_alloc_buffer;
	p_usb_ep_ops->free_buffer	= usbd_free_buffer;

	p_usb_ep_ops->queue			= usbd_queue;
	p_usb_ep_ops->dequeue		= usbd_dequeue;

	p_usb_ep_ops->set_halt		= usbd_set_halt;
	p_usb_ep_ops->fifo_status	= usbd_fifo_status;
	p_usb_ep_ops->fifo_flush	= usbd_fifo_flush;
}

/*
***********************************************************
*初始化struct  usb_gadget_ops
***********************************************************
*/
static void _init_struct_usb_gadget_ops(struct  usb_gadget_ops * p_usb_gadget_ops)
{
	if(p_usb_gadget_ops == NULL ){
		DMSG_PANIC("PANIC : _init_struct_usb_gadget_ops() : input == NULL\n");
		return ;
	}

	USB_OS_MEMSET(p_usb_gadget_ops,0,sizeof(struct usb_gadget_ops));
	p_usb_gadget_ops->get_frame 		= usbd_usb_gadget_ops_get_frame;
	p_usb_gadget_ops->wakeup 			= usbd_usb_gadget_ops_wakeup;
	p_usb_gadget_ops->set_selfpowered 	= usbd_usb_gadget_ops_set_selfpowered;
	p_usb_gadget_ops->vbus_session 		= usbd_usb_gadget_ops_vbus_session;
	p_usb_gadget_ops->vbus_draw 		= usbd_usb_gadget_ops_vbus_draw;
	p_usb_gadget_ops->pullup 			= usbd_usb_gadget_ops_pullup;
	p_usb_gadget_ops->ioctl 			= usbd_usb_gadget_ops_ioctl;
}

/*
***********************************************************
*初始化struct usb_gadget
***********************************************************
*/
static void _init_struct_usb_gadget_and_usbd_udc(struct usb_gadget *p_usb_gadget ,
									struct usbd_udc *p_usbd_udc,
									struct usb_gadget_ops *p_usb_gadget_ops,
									struct usb_ep_ops *p_usb_ep_ops)
{
	if(p_usb_gadget == NULL || p_usbd_udc == NULL || p_usb_ep_ops == NULL){
		DMSG_PANIC("PANIC : _init_usb_gadget_and_usbd_udc() : input == NULL\n");
		return ;
	}

	//usbd_udc
	USB_OS_MEMSET(p_usbd_udc,0,sizeof(struct usbd_udc));
	p_usbd_udc->gadget	 	= p_usb_gadget;
	p_usbd_udc->driver 		= NULL;
	p_usbd_udc->ep0state 	= EP0_IDLE;

	p_usbd_udc->ep[0].driver_data 	= NULL;
	p_usbd_udc->ep[0].name 			= ep_name[0];
	p_usbd_udc->ep[0].ops 			= p_usb_ep_ops;

#ifdef  CONFIG_USB_GADGET_DUALSPEED
	p_usbd_udc->ep[0].maxpacket 	= USBD_EP_CTL_FIFO_SIZE_64;
#else
	p_usbd_udc->ep[0].maxpacket 	= USBD_EP_CTL_FIFO_SIZE_8;
#endif

	p_usbd_udc->ep[0].usb_ep_extend = &(p_usbd_udc->extend_ep[0]);	///

	p_usbd_udc->ep[1].driver_data 	= NULL;
	p_usbd_udc->ep[1].name 			= ep_name[1];
	p_usbd_udc->ep[1].ops 			= p_usb_ep_ops;
	if (usbd_func == 1) //hid
	{
		p_usbd_udc->ep[1].maxpacket 	= USBD_EP_BULK_FIFO_SIZE*2;
	}
	else
	{
		p_usbd_udc->ep[1].maxpacket 	= USBD_EP_BULK_FIFO_SIZE;
	}
	p_usbd_udc->ep[1].usb_ep_extend = &(p_usbd_udc->extend_ep[1]);;	///

	p_usbd_udc->ep[2].driver_data 	= NULL;
	p_usbd_udc->ep[2].name 			= ep_name[2];
	p_usbd_udc->ep[2].ops 			= p_usb_ep_ops;
#ifdef USBD_HID_REPORT_LENGTH_1024	
	if (usbd_func == 1) //hid
	{
		p_usbd_udc->ep[2].maxpacket 	= USBD_EP_BULK_FIFO_SIZE*2;
	}
	else
#endif		
	{
		p_usbd_udc->ep[2].maxpacket 	= USBD_EP_BULK_FIFO_SIZE;
	}
	p_usbd_udc->ep[2].usb_ep_extend = &(p_usbd_udc->extend_ep[2]);;	///

	if(1 == is_usb_audio)
	{
		p_usbd_udc->ep[3].driver_data 	= NULL;
		p_usbd_udc->ep[3].name 			= ep_name[3];
		p_usbd_udc->ep[3].ops 			= p_usb_ep_ops;
		p_usbd_udc->ep[3].maxpacket 	= INT_HS_PACKET_SIZE;
		p_usbd_udc->ep[3].usb_ep_extend = &(p_usbd_udc->extend_ep[3]);;	///

		p_usbd_udc->ep[4].driver_data 	= NULL;
		p_usbd_udc->ep[4].name 			= ep_name[4];
		p_usbd_udc->ep[4].ops 			= p_usb_ep_ops;
		p_usbd_udc->ep[4].maxpacket 	= INT_HS_PACKET_SIZE;
		p_usbd_udc->ep[4].usb_ep_extend = &(p_usbd_udc->extend_ep[4]);;	///

	}
	//ep0
	p_usbd_udc->extend_ep[0].queue 				= NULL;
	p_usbd_udc->extend_ep[0].gadget 			= p_usb_gadget;
	p_usbd_udc->extend_ep[0].dev 				= p_usbd_udc;
	p_usbd_udc->extend_ep[0].desc 				= NULL;
	p_usbd_udc->extend_ep[0].ep_father 			= &(p_usbd_udc->ep[0]);
#ifdef  CONFIG_USB_GADGET_DUALSPEED
	p_usbd_udc->extend_ep[0].fifo_size 			= USBD_EP_CTL_FIFO_SIZE_64;
#else
	p_usbd_udc->extend_ep[0].fifo_size 			= USBD_EP_CTL_FIFO_SIZE_8;
#endif
	p_usbd_udc->extend_ep[0].bEndpointAddress 	= 0;
	p_usbd_udc->extend_ep[0].ep_index 			= p_usbd_udc->extend_ep[0].bEndpointAddress ;
	p_usbd_udc->extend_ep[0].bmAttributes 		= USB_ENDPOINT_XFER_CONTROL;

	//ep1
	p_usbd_udc->extend_ep[1].queue 				= NULL;
	p_usbd_udc->extend_ep[1].gadget 			= p_usb_gadget;
	p_usbd_udc->extend_ep[1].dev 				= p_usbd_udc;
	p_usbd_udc->extend_ep[1].desc 				= NULL;
	p_usbd_udc->extend_ep[1].ep_father 			= &(p_usbd_udc->ep[1]);
#ifdef USBD_HID_REPORT_LENGTH_1024	
	if (usbd_func == 1) //hid
	{
		p_usbd_udc->extend_ep[1].fifo_size 	= USBD_EP_BULK_FIFO_SIZE*2;
	}
	else
#endif		
	{
		p_usbd_udc->extend_ep[1].fifo_size 			= USBD_EP_BULK_FIFO_SIZE;
	}
	p_usbd_udc->extend_ep[1].bEndpointAddress 	= 1;
	p_usbd_udc->extend_ep[1].ep_index 			= p_usbd_udc->extend_ep[0].bEndpointAddress ;
	p_usbd_udc->extend_ep[1].bmAttributes 		= USB_ENDPOINT_XFER_BULK;

	//ep2
	p_usbd_udc->extend_ep[2].queue 				= NULL;
	p_usbd_udc->extend_ep[2].gadget 			= p_usb_gadget;
	p_usbd_udc->extend_ep[2].dev 				= p_usbd_udc;
	p_usbd_udc->extend_ep[2].desc 				= NULL;
	p_usbd_udc->extend_ep[2].ep_father 			= &(p_usbd_udc->ep[2]);	
#ifdef USBD_HID_REPORT_LENGTH_1024	
	if (usbd_func == 1) //hid
	{
		p_usbd_udc->extend_ep[2].fifo_size 			= USBD_EP_BULK_FIFO_SIZE*2;
	}
	else
#endif	
	{
		p_usbd_udc->extend_ep[2].fifo_size 			= USBD_EP_BULK_FIFO_SIZE;
	}
	p_usbd_udc->extend_ep[2].bEndpointAddress 	= 2;
	p_usbd_udc->extend_ep[2].ep_index 			= p_usbd_udc->extend_ep[0].bEndpointAddress ;
	p_usbd_udc->extend_ep[2].bmAttributes 		= USB_ENDPOINT_XFER_BULK;

	if(1 == is_usb_audio)
	{
		//ep3-iso
		p_usbd_udc->extend_ep[3].queue 				= NULL;
		p_usbd_udc->extend_ep[3].gadget 			= p_usb_gadget;
		p_usbd_udc->extend_ep[3].dev 				= p_usbd_udc;
		p_usbd_udc->extend_ep[3].desc 				= NULL;
		p_usbd_udc->extend_ep[3].ep_father 			= &(p_usbd_udc->ep[3]);
		p_usbd_udc->extend_ep[3].fifo_size 			= INT_HS_PACKET_SIZE;
		p_usbd_udc->extend_ep[3].bEndpointAddress 	= 3;
		p_usbd_udc->extend_ep[3].ep_index 			= p_usbd_udc->extend_ep[0].bEndpointAddress;
		p_usbd_udc->extend_ep[3].bmAttributes 		= USB_ENDPOINT_XFER_ISOC;

		//ep4-int
		p_usbd_udc->extend_ep[4].queue 				= NULL;
		p_usbd_udc->extend_ep[4].gadget 			= p_usb_gadget;
		p_usbd_udc->extend_ep[4].dev 				= p_usbd_udc;
		p_usbd_udc->extend_ep[4].desc 				= NULL;
		p_usbd_udc->extend_ep[4].ep_father 			= &(p_usbd_udc->ep[4]);
		p_usbd_udc->extend_ep[4].fifo_size 			= INT_HS_PACKET_SIZE;
		p_usbd_udc->extend_ep[4].bEndpointAddress 	= 4;
		p_usbd_udc->extend_ep[4].ep_index 			= p_usbd_udc->extend_ep[0].bEndpointAddress;
		p_usbd_udc->extend_ep[4].bmAttributes 		= USB_ENDPOINT_XFER_INT;

	}

	//usb_gadget
	USB_OS_MEMSET(p_usb_gadget,0,sizeof(struct usb_gadget));
	p_usb_gadget->ops = p_usb_gadget_ops;
	p_usb_gadget->ep0 = &(p_usbd_udc->ep[0]);

	//把所有有效的ep 都list上来。目前只有两个
	if(1 == is_usb_audio){
		struct list_head * head = _list_head_malloc_init();
		struct list_head * temp1 = _list_head_malloc_init();
		struct list_head * temp2 = _list_head_malloc_init();
		struct list_head * temp3 = _list_head_malloc_init();

		if(head == NULL || temp1 == NULL || temp2 == NULL || temp3 == NULL){
			DMSG_PANIC("ERR: _list_head_malloc_init failed\n");
			return;
		}

		head->data = &(p_usbd_udc->ep[1]);

		temp1->data = &(p_usbd_udc->ep[2]);
		list_add_tail(temp1 ,head);

		temp2->data = &(p_usbd_udc->ep[3]);
		list_add_tail(temp2 ,head);

		temp3->data = &(p_usbd_udc->ep[4]);
		list_add_tail(temp3 ,head);

		p_usb_gadget->ep_list = head;
	}
	else
		//把所有有效的ep 都list上来。目前只有两个
	{
			struct list_head * head = _list_head_malloc_init();
			struct list_head * temp = _list_head_malloc_init();

			if(head == NULL || temp == NULL){
				DMSG_PANIC("ERR: _list_head_malloc_init failed\n");
				return;
			}

			head->data = &(p_usbd_udc->ep[1]);
			temp->data = &(p_usbd_udc->ep[2]);
			list_add_tail(temp ,head);
			p_usb_gadget->ep_list = head;
	 }

	p_usb_gadget->is_dualspeed = 1;	//支持双速
	p_usb_gadget->usb_gadget_extend =(void *)p_usbd_udc;

	return;
}

static void _free_struct_usb_gadget_and_usbd_udc(struct usb_gadget *p_usb_gadget ,
												 struct usbd_udc *p_usbd_udc,
												 struct usb_gadget_ops *p_usb_gadget_ops,
												 struct usb_ep_ops *p_usb_ep_ops)
{
	u32  lock;
	struct list_head *ep_list_next = p_usb_gadget->ep_list->next;
	struct list_head *ep_list_next2 = p_usb_gadget->ep_list->next->next;
	struct list_head *ep_list_next3 = p_usb_gadget->ep_list->next->next->next;

	USB_OS_ENTER_CRITICAL(lock);

	if(1 == is_usb_audio)
	{
		//--<1>--free ep4
		list_del(ep_list_next3);
		_list_head_free(ep_list_next3);
		ep_list_next3 = NULL;

		//--<1>--free ep3
		list_del(ep_list_next2);
		_list_head_free(ep_list_next2);
		ep_list_next2 = NULL;
	}

	//--<1>--free ep2
	list_del(p_usb_gadget->ep_list->next);
	_list_head_free(ep_list_next);
	p_usb_gadget->ep_list->next = NULL;

	//--<2>--free ep1
	_list_head_free(p_usb_gadget->ep_list);
	p_usb_gadget->ep_list = NULL;

	USB_OS_CPU_SR_Restore(lock);
}

/*
***********************************************************************
*初始化: ep 操作、gadget操作和一些数据结构
*
*************************************************************************
*/
static void _init_structs(void)
{
	_init_struct_usb_ep_ops(&my_usb_ep_ops);
	_init_struct_usb_gadget_ops(&my_usb_gadget_ops);
	_init_struct_usb_gadget_and_usbd_udc(&my_usb_gadget,
										 &my_usbd_udc,
										 &my_usb_gadget_ops,
										 &my_usb_ep_ops);
}

static void _init_int_env(struct env_s * env )
{
	USB_OS_MEMSET(env ,0 , sizeof(struct env_s));
	USB_OS_MEMSET(&(env->int_pendding_regs),0,sizeof(struct usbd_int_pendding_regs));
}

/*
***********************************************************
*初始化USB 的外部硬件环境
***********************************************************
*/
static void _init_usb_hardware(void)
{


	//--<1>--设置bus的访问方式
	USBC_SelectBus(usbd_bsp_hdle, USBC_IO_TYPE_PIO, 0, 0);

	//--<2>--映射SRAM D给usb使用
	USBC_ConfigFIFO_Base(usbd_bsp_hdle, USBC_FIFO_MODE_4K);

	//--<3>--usb信号加强
	USBC_EnhanceSignal(usbd_bsp_hdle);

}

s32  usbd_start_work(void)
{
	//usb 上电

	enable_irq_udc(usbd_port_no);
	udc_connect_pullup();

	return 0;
}

s32  usbd_stop_work(void)
{
	//关中断，usb 掉电
	disable_irq_udc(usbd_port_no);
	udc_connect_pulldown();

	return 0;
}

/*
***********************************************************
*注册U盘控制器功能驱动
***********************************************************
*/
int usb_gadget_register_func_driver (struct usb_func_driver *func_driver)
{
	int ret = 0;
	struct usbd_udc * udc = the_controller;

	//check
	if(func_driver == NULL){
		DMSG_PANIC("PANIC : usb_gadget_register_driver() : input == NULL\n");
		return -EINVAL;
	}

	if(func_driver->bind == NULL
		|| func_driver->setup == NULL
		|| func_driver->speed == USB_SPEED_UNKNOWN){
		DMSG_PANIC("PANIC : usb_gadget_register_driver() : input == NULL\n");
		return -EINVAL;
	}

	if( udc == NULL ){
		DMSG_PANIC("PANIC : usb_gadget_register_driver() : NO DEV\n");
		return -EINVAL;
	}

	if(udc->driver ){
		DMSG_PANIC("PANIC : usb_gadget_register_driver() : DEV BUSY NOW,has driver reg on it:(\n");
		return -EBUSY;
	}

	//hold the dirver
	udc->driver = func_driver;

	//driver 绑定UDC
	ret = func_driver->bind(udc->gadget);
	if(ret != 0){
		udc->driver = 0;
		DMSG_PANIC("PANIC : usb_gadget_register_driver() : bind func dirver fail:(\n");

		return ret;
	}

	//usb 上电
	usbd_start_work();

	return 0;
}

/*
************************************************************
*注销U 盘控制器功能驱动
*
************************************************************
*/
int usb_gadget_unregister_func_driver(struct usb_func_driver *func_driver)
{
	struct usbd_udc *udc = the_controller;

	if (!udc){
		DMSG_PANIC("PANIC : unable to unreg func_driver ,as udc == NULL\n");
		return -ENODEV;
	}
	if (!func_driver || func_driver != udc->driver){
		DMSG_PANIC("PANIC : unable to unreg func_dirver,as func_driver == NULL\n");
		return -EINVAL;
	}

	//driver 反绑定UDC
	func_driver->unbind(udc->gadget);
	udc->driver = NULL;

	//关中断，usb 掉电
	usbd_stop_work();

	return 0;
}

/*
*************************************************************
*中断处理操作
*
*************************************************************
*/
__s32 usbd_udc_irq_os(void *p_arg)
{
	usbd_udc_irq(p_arg);

	return EPDK_TRUE;
}

/*
***************************************************************
*                             usbd_udc_probe
*
* Description:
*     U盘控制器初始化
* Parameters:
*     无
* Return value:
*     无
* Notes:
*     无
***************************************************************
*/
static s32 usbd_udc_probe(void)
{
	s32 ret = 0;
	__u32 usb_irq_no = 0;

	the_controller = &my_usbd_udc;
	is_in_bulk     = 0;
	DMA_Hdle       = NULL;
	is_hs_to_fs    = 0;
	crq_bRequest = 0;

	//--<1>--关中断，usb 掉电
	disable_irq_udc(usbd_port_no);

	udc_connect_pulldown();	    //默认为pulldown

	//--<2>--usb controller初始化
	_init_usb_hardware();

	_init_structs();

	_init_int_env(&env_all);

	//--<3>--注册usb中断处理函数
	usb_irq_no = INTC_IRQNO_USB0;

	ret = USB_OS_ISR_INSTALL(usb_irq_no, (__pISR_t)usbd_udc_irq_os, NULL);
	if(ret != USB_OS_EPDK_SUCCESS){
		DMSG_PANIC("PANIC : reg isr fail\n");
		return -1;
	}

	//--<4>--使能usb device controller
	usbd_udc_enable(&my_usbd_udc);

	//--<5>--dma初始化
#ifdef USB_MOV_DATA_BY_DMA
	ret = dma_probe();
	if(ret != 0){
		DMSG_PANIC("ERR: dma_probe failed\n");
		return -1;
	}
#endif

	return 0;
}


/*
***************************************************************
*                             usbd_udc_remove
*
* Description:
*     U盘控制器断开
*
* Parameters:
*     无
*
* Return value:
*     无
*
* Notes:
*     无
*
***************************************************************
*/
static s32 usbd_udc_remove(void)
{
	s32 ret = 0;
	__u32 usb_irq_no = 0;

	usb_irq_no = INTC_IRQNO_USB0;

	//--<1>--uninstall usb irq handle function
	ret = USB_OS_ISR_UNINSTALL(usb_irq_no, (__pISR_t)usbd_udc_irq_os);
	if(ret != USB_OS_EPDK_SUCCESS){
		DMSG_PANIC("PANIC : unreg isr fail\n");
		return -1;
	}

	//--<2>--uninstall dma irq handle function
#ifdef USB_MOV_DATA_BY_DMA
	ret = dma_remove();
	if(ret != 0){
		DMSG_PANIC("ERR: dma_remove failed\n");
		return -1;
	}
#endif

	//--<3>--free ep_list
	_free_struct_usb_gadget_and_usbd_udc(&my_usb_gadget,
											&my_usbd_udc,
											&my_usb_gadget_ops,
											&my_usb_ep_ops);

	return 0;
}

/*
*******************************************************************************
*                     usb_wakeup_change_detect_enable
*
* Description:
*    void
*
* Parameters:
*    void
*
* Return value:
*    void
*
* note:
*    void
*
*******************************************************************************
*/
void usb_wakeup_change_detect_enable(void)
{
	s32 cpu_sr = 0;

	ENTER_CRITICAL(cpu_sr);
	USBC_EnableWakeIrq(usbd_bsp_hdle);
	USBC_EnableVbusChange(usbd_bsp_hdle);
	USBC_EnableIdChange(usbd_bsp_hdle);
	USBC_EnableDpDmChange(usbd_bsp_hdle);
	EXIT_CRITICAL(cpu_sr);
}

/*
*******************************************************************************
*                     usb_wakeup_change_detect_disable
*
* Description:
*    void
*
* Parameters:
*    void
*
* Return value:
*    void
*
* note:
*    void
*
*******************************************************************************
*/
void usb_wakeup_change_detect_disable(void)
{
	s32 cpu_sr = 0;

	ENTER_CRITICAL(cpu_sr);
	USBC_DisableWakeIrq(usbd_bsp_hdle);
	USBC_DisableVbusChange(usbd_bsp_hdle);
	USBC_DisableIdChange(usbd_bsp_hdle);
	USBC_DisableDpDmChange(usbd_bsp_hdle);
	EXIT_CRITICAL(cpu_sr);
}

/*
*******************************************************************************
*                     clear_usb_wakeup_detect_flag
*
* Description:
*    void
*
* Parameters:
*    void
*
* Return value:
*    void
*
* note:
*    void
*
*******************************************************************************
*/
void clear_usb_wakeup_detect_flag(void)
{
	s32 cpu_sr = 0;

	ENTER_CRITICAL(cpu_sr);
	USBC_IsVbusChange(usbd_bsp_hdle);
	USBC_IsIdChange(usbd_bsp_hdle);
	USBC_IsDpDmChange(usbd_bsp_hdle);
	EXIT_CRITICAL(cpu_sr);
}

/*
*******************************************************************************
*                     hardware_init
*
* Description:
*    void
*
* Parameters:
*    void
*
* Return value:
*    void
*
* note:
*    void
*
*******************************************************************************
*/
s32 hardware_init(void)
{
	usb_board_info_t *board_info = &board_info_glabol;

	USB_OS_MEMSET(board_info, 0, sizeof(usb_board_info_t));

//	board_info->chip = esKSRV_GetVersion(EPDK_VER_CHIP);
//	board_info->pid  = esKSRV_GetVersion(EPDK_VER_PID);
//	board_info->sid  = esKSRV_GetVersion(EPDK_VER_SID);

	usb_wakeup_change_detect_disable();
	clear_usb_wakeup_detect_flag();
	USBC_ForceId(usbd_bsp_hdle, USBC_ID_TYPE_DEVICE);
	USBC_ForceVbusValid(usbd_bsp_hdle, USBC_VBUS_TYPE_HIGH);

	return EPDK_OK;
}

/*
*******************************************************************************
*                     hardware_exit
*
* Description:
*    void
*
* Parameters:
*    void
*
* Return value:
*    void
*
* note:
*    void
*
*******************************************************************************
*/
s32 hardware_exit(void)
{
	usb_board_info_t *board_info = &board_info_glabol;

	usb_wakeup_change_detect_enable();
	USBC_ForceId(usbd_bsp_hdle, USBC_ID_TYPE_DISABLE);
	USBC_ForceVbusValid(usbd_bsp_hdle, USBC_VBUS_TYPE_DISABLE);

	USB_OS_MEMSET(board_info, 0, sizeof(usb_board_info_t));

	return EPDK_OK;
}

/*
***********************************************************************
*U盘控制器驱动向外注册接口
*
*************************************************************************
*/
s32 __udc_init(void)
{
	s32 ret = 0;
	bsp_usbc_t usbc;
	__u32 i = 0;


	usbd_bsp_hdle  = NULL;
	usbd_port_no   = 0;

	//--<0>--open usb bsp, port0
	ret = usbd_get_usbd_port();
	if(ret < 0){
		DMSG_PANIC("ERR: invaild usb port no (%d)\n", ret);
		return -1;
	}
	usbd_port_no = ret;
	DMSG_INFO("usb device port is %d\n", usbd_port_no);

	eLIBs_memset(&usbc, 0, sizeof(bsp_usbc_t));
	for(i = 0; i < USBC_MAX_CTL_NUM; i++){
		usbc.usbc_info[i].num = i;

		switch(i){
			case 0:
				usbc.usbc_info[i].base = (__u32)esMEMS_GetIoVAByPA(USBC0_BASE, 0xffc);
			break;

			case 1:
				usbc.usbc_info[i].base = (__u32)esMEMS_GetIoVAByPA(USBC1_BASE, 0xffc);
			break;

			case 2:
				usbc.usbc_info[i].base = (__u32)esMEMS_GetIoVAByPA(USBC2_BASE, 0xffc);
			break;

			default:
				__wrn("ERR: unkown cnt(%d)\n", i);
				usbc.usbc_info[i].base = 0;
		}


	}
	usbc.sram_base = (__u32)esMEMS_GetIoVAByPA(0x01c00000, 0xfc);
	if (1)
	{
		__s32 ret = 0;
		ret = esCFG_GetKeyValue("usb_para", "usbd_func", &usbd_func, 1);
		if (ret != 0)
		{					
			usbd_func = 0;
		} 
	}

	USBC_init(&usbc);
	usbd_bsp_hdle = USBC_open_otg(usbd_port_no);
	if(usbd_bsp_hdle == NULL){
		DMSG_PANIC("ERR: usbd_udc_probe: USBC_open_otg failed\n");
		return -1;
	}




	//--<1>-- open usb clock
	if(open_usb_clock(usbd_port_no) != 0){
		DMSG_PANIC("ERR: open_usbd_clock failed\n");
		return -1;
	}

	if(hardware_init() != EPDK_OK){
		DMSG_PANIC("ERR: hardware_init failed\n");
		goto ERR0;
	}

	//--<2>--usbd buffer manager init
	if(usbd_buffer_manager_init() != 0){
		DMSG_PANIC("ERR: usbd buffer manager init failed\n");
		goto ERR1;
	}

	//--<3>--usb device control
	if(usbd_udc_probe() != 0){
		DMSG_PANIC("ERR: usbd_udc_probe failed\n");
		goto ERR2;
	}

	return 0;

ERR2:
	usbd_buffer_manager_exit();
ERR1:
	hardware_exit();
ERR0:
	close_usb_clock(usbd_port_no);

	return -1;
}

/*
***********************************************************************
*U盘控制器驱动向外注销接口
*
*************************************************************************
*/
s32 __udc_exit(void)
{
	s32 ret = 0;

	//--<1>--close usb device
	if(usbd_udc_remove() != 0){
		DMSG_PANIC("ERR: usbd_udc_remove failed\n");
		ret = -1;
	}

	//--<2>--usbd buffer manager init
	if(usbd_buffer_manager_exit() != 0){
		DMSG_PANIC("ERR: usbd buffer manager exit failed\n");
		ret = -1;
	}

	//--<3>--close usb clock
	if(close_usb_clock(usbd_port_no) != 0){
		DMSG_PANIC("ERR: close_usbd_clock failed\n");
		ret = -1;
	}

	hardware_exit();

	//--<4>--close usb bsp
	if(USBC_close_otg(usbd_bsp_hdle) != EPDK_OK){
		DMSG_PANIC("ERR: USBC_close_otg failed\n");
		ret = -1;
	}

	usbd_bsp_hdle = NULL;

	return ret;
}


