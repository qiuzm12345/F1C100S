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
*******************************************************************************
*                                            Aone project ---- usb peripheral module
*
* File Name :
*
* Author : javen
*
* Version : 1.0
*
* Date : 2008.03.xx
*
* Description : file storage
*
* History :
*    2008.8.20   加入了对ramdisk 的操作
*    2008.12.19  改进了verify命令的响应，使得格式化速度变快
*
********************************************************************************************************************
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include  "usbd_to_usbm.h"
#include  "usbd_msc_para.h"
#include  "usbd_dev.h"
#include  "usb_slave_msc.h"
//#include    "llp_ll_proto.h"
#include  "session.h"
#include  "get_udisk_info.h"
#ifdef USBD_VIRTUAL_ONE_DISK_LUN
#include  "fat_virtual_disk.h"
#endif
//-------------------------------------------------------
//
//    USB 默认 接口配置信息
//
//-------------------------------------------------------
#define  DRIVER_VENDOR_ID	 		0x1F3A  /* 厂商ID */
#define  DRIVER_PRODUCT_ID	 		0x1000  /* 产品ID */

#define  DRIVER_MANUFACTURER		"USB Developer"  		/* 厂商信息 	*/
#define  DRIVER_PRODUCT				"Mass Storage Device"  	/* 产品信息 	*/
#define  DRIVER_VERSION				"20080411"  			/* 产品序列号 	*/

//-------------------------------------------------------
//
//    USB 默认 设备配置信息
//
//-------------------------------------------------------
#define  USB_DEVICE_VENDOR_INFORMATION		"USB 2.0"
#define  USB_DEVICE_PRODUCT_INFORMATION		"USB Flash Driver"
#define  USB_DEVICE_PRODUCT_REVISION		"1.00"

//线程结束
u8   main_thread_id 		= 0;  //主线程的id
u32  main_thread_exit 		= 0;  //主线程结束标志
u8   is_main_thread_sleep 	= 0;  //主线程是否第一次睡眠
u8   is_media_change        = 0;  //媒体介质是否发生了变化
u8   start_mount_part       = 0;  //开始挂载盘符标志
u8   IsSendPlugin           = 0;  //是否向应用程序发送了USBD_PLGUIN消息
struct lun   curlun_back;   //备份当前lun
reg_udisk_info_t  udisk_info;
#ifdef USBD_VIRTUAL_ONE_DISK_LUN
__hdle virtual_disk_hReg = NULL;
#endif
/*-------------------------------------------------------------------*/
/*-------------------------------------------------------------------*/

static struct mod_data_struct  mod_data;
struct msc_slave_dev		   *the_fsg = NULL;
static struct usb_func_driver  fsg_driver;

udisk_status_t udisk_state;   //U盘所处的状态,读写等

#ifdef    USBD_UPDATE_MODE
u8   update_first_run = 1;    //update命令第一次到来
#endif

#ifdef    USBD_PARTITION_MANAGER
partition_manager_t  part_manager;  //分区管理
u8   part_thread_id = 0;            //分区管理线程的id
u8   first_part_have_mount = 0;     //分区第一次被打开标志
#endif

#define MAX_LUNS	8    //支持的最大逻辑单元个数


/*----描述符---------------------------------------------------------------*/
/*-------------------------------------------------------------------*/

//设备描述符
static struct usb_device_descriptor device_desc = {
	sizeof (struct usb_device_descriptor),
	USB_DT_DEVICE,

	0x0200,
	USB_CLASS_PER_INTERFACE,
	0,
	0,

	8,
	//The next three values can be overridden by module parameters
	DRIVER_VENDOR_ID,		//idVendor
	DRIVER_PRODUCT_ID,		//idProduct
	0xffff,					//bcdDevice

	STRING_MANUFACTURER,	//iManufacturer
	STRING_PRODUCT,			//iProduct
	STRING_SERIAL,			//iSerialNumber
	1						//bNumConfigurations
};

//配置描述符
static struct usb_config_descriptor config_desc = {
	sizeof(struct usb_config_descriptor),
	USB_DT_CONFIG,
							//wTotalLength computed by usb_gadget_config_buf()
	0,						//modified later
	1,						//bNumInterfaces
	CONFIG_VALUE,			//bConfigurationValue
	STRING_CONFIG,			//iConfiguration
	USB_CONFIG_ATT_ONE,		//bmAttributes, bus_power
	250,					//bMaxPower
};

//otg描述符
static struct usb_otg_descriptor otg_desc = {
	sizeof(struct usb_otg_descriptor),	//bLength
	USB_DT_OTG,							//bDescriptorType
	USB_OTG_SRP,						//bmAttributes
};

//接口描述符
static struct usb_interface_descriptor intf_desc = {
	sizeof (struct usb_interface_descriptor),
	USB_DT_INTERFACE,

	0,
	0,

	2,							// bNumEndpoints
	USB_CLASS_MASS_STORAGE,	    //bInterfaceClass
	USB_SC_SCSI,				//bInterfaceSubClass
	USB_PR_BULK,					//bInterfaceProtocol
	STRING_INTERFACE			//iInterface
};

//端点描述符
//Three full-speed endpoint descriptors: bulk-in, bulk-out,
static struct usb_endpoint_descriptor fs_bulk_in_desc = {
	USB_DT_ENDPOINT_SIZE,
	USB_DT_ENDPOINT,

	USB_DIR_IN,
	USB_ENDPOINT_XFER_BULK,

	0x40,							//wMaxPacketSize		//modify when auto config
	2
};

static struct usb_endpoint_descriptor fs_bulk_out_desc = {
	USB_DT_ENDPOINT_SIZE,
	USB_DT_ENDPOINT,

	USB_DIR_OUT,
	USB_ENDPOINT_XFER_BULK,
	0x40,							//wMaxPacketSize		//modify when auto config
	2
};


static const struct usb_descriptor_header *fs_function[] = {
	(struct usb_descriptor_header *) &otg_desc,
	(struct usb_descriptor_header *) &intf_desc,
	(struct usb_descriptor_header *) &fs_bulk_in_desc,
	(struct usb_descriptor_header *) &fs_bulk_out_desc,
//	(struct usb_descriptor_header *) &fs_intr_in_desc,
	NULL,
	NULL,
};
#define FS_FUNCTION_PRE_EP_ENTRIES	2


#ifdef	CONFIG_USB_GADGET_DUALSPEED

static struct usb_qualifier_descriptor dev_qualifier = {
	sizeof dev_qualifier,		//bLength
	USB_DT_DEVICE_QUALIFIER,	//bDescriptorType

	0x0200,						//bcdUSB
	USB_CLASS_PER_INTERFACE,	//bDeviceClass
	0,							//bDeviceSubClass, modified later
	0,							//bDeviceProtocol, modified later

	0,							//bMaxPacketSize0
	1,							//bNumConfigurations
	0							//bRESERVED
};

static struct usb_endpoint_descriptor hs_bulk_in_desc = {
	USB_DT_ENDPOINT_SIZE,
	USB_DT_ENDPOINT,

	0,//modified later
	USB_ENDPOINT_XFER_BULK,
	512,

	01
};

static struct usb_endpoint_descriptor hs_bulk_out_desc = {
	USB_DT_ENDPOINT_SIZE,
	USB_DT_ENDPOINT,

	0,
	USB_ENDPOINT_XFER_BULK,
	512,

	1
};


static const struct usb_descriptor_header *hs_function[] = {
	(struct usb_descriptor_header *) &otg_desc,
	(struct usb_descriptor_header *) &intf_desc,
	(struct usb_descriptor_header *) &hs_bulk_in_desc,
	(struct usb_descriptor_header *) &hs_bulk_out_desc,
	NULL,
	NULL,
};
#define HS_FUNCTION_PRE_EP_ENTRIES	2

/* Maxpacket and other transfer characteristics vary by speed. */
#define ep_desc(g,fs,hs)	(((g)->speed==USB_SPEED_HIGH) ? (hs) : (fs))

#else

#define ep_desc(g,fs,hs)	(fs)

#endif	//CONFIG_USB_GADGET_DUALSPEED


static char longname[]     = DRIVER_PRODUCT;
static char manufacturer[] = DRIVER_MANUFACTURER;
static char serial[]       = DRIVER_VERSION;

/* Static strings, in UTF-8 (for simplicity we use only ASCII characters) */
/*
static struct usb_string strings[6] = {
	{STRING_MANUFACTURER,	manufacturer},
	{STRING_PRODUCT,	    longname},
	{STRING_SERIAL,		    serial},
	{STRING_CONFIG,		    "Self-powered"},
	{STRING_INTERFACE,	    "Mass Storage"},
	{0,0}
};
*/
#define  USB_DEVICE_STRING_NUMBER					6
#define  USB_DEVICE_STRING_MAX_SERIAL_STRING_LEN	128
static struct usb_string strings[USB_DEVICE_STRING_NUMBER];

static struct usb_gadget_strings stringtab = {
	0x0409,		// en-us
	strings,
};


/*-------------------------------------------------------------------*/
/*-------------------------------------------------------------------*/

/* 向app发送PlugIn消息 */
static void SendPlugIn2App(void)
{
	__epos_kmsg_t  * msg = NULL;

	/* msg must alloc memory by balloc function     */
	msg = (__epos_kmsg_t *)esMEMS_Balloc(sizeof(__epos_kmsg_t));
	if(!msg)
	{
		__err("balloc fail!\n");
		return;
	}

	msg->target       = KMSG_TGT_BROADCST;
	msg->message      = KMSG_VAL_DEV_PLUGIN;
	msg->prio         = KMSG_PRIO_LOW;
	msg->l.para       = KMSG_VAL_DEV_USBD;

	DMSG_INFO("ERR: send plugin msg to app\n");

	esKSRV_SendMsgEx((void *)msg);
}

/* 向app发送PlugOut消息 */
static void SendPlugOut2App(void)
{
	__epos_kmsg_t        * msg = NULL;
	/* msg must alloc memory by balloc function     */
	msg = (__epos_kmsg_t *)esMEMS_Balloc(sizeof(__epos_kmsg_t));
	if(!msg)
	{
		__err("balloc fail!\n");
		return;
	}

	msg->target       = KMSG_TGT_BROADCST;
	msg->message      = KMSG_VAL_DEV_PLUGOUT;
	msg->prio         = KMSG_PRIO_LOW;
	msg->l.para       = KMSG_VAL_DEV_USBD;

	DMSG_INFO("ERR: send plugout msg to app\n");

	esKSRV_SendMsgEx((void *)msg);
}



static int inline exception_in_progress(struct msc_slave_dev *fsg)
{
	return (fsg->state > FSG_STATE_IDLE);
}

/*
*******************************************************************************
*                     set_bulk_out_req_length
*
* Description:
*    设置bulk out请求的数据长度。
*
* Parameters:
*    fsg    :  fsg
*    bh     ： 请求数据的首地址
*    length :  缓冲区长度
*
* Return value:
*    无
*
* note:
*    无
*
*******************************************************************************
*/
//Make bulk-out requests be divisible by the maxpacket size
static void inline set_bulk_out_req_length(struct msc_slave_dev *fsg,
		struct fsg_buffhd *bh, unsigned int length)
{
	bh->bulk_out_intended_length = length;
	bh->outreq->length = length;
}

/*
*******************************************************************************
*                     fsg_set_halt
*
* Description:
*    set_halt
*
* Parameters:
*    fsg    :  fsg
*
* Return value:
*    返回set_halt的结果
*
* note:
*    无
*
*******************************************************************************
*/
static int fsg_set_halt(struct msc_slave_dev *fsg, struct usb_ep *ep)
{
	return usb_ep_set_halt(ep);
}


//统一管理大小端
static u16 inline get_be16(u8 *buf)
{
	return ((u16) buf[0] << 8) | ((u16) buf[1]);
}

static u32 inline get_be32(u8 *buf)
{
	return ((u32) buf[0] << 24) | ((u32) buf[1] << 16) |
			((u32) buf[2] << 8) | ((u32) buf[3]);
}

static void inline put_be16(u8 *buf, u16 val)
{
	buf[0] = val >> 8;
	buf[1] = val;
}

static void inline put_be32(u8 *buf, u32 val)
{
	buf[0] = val >> 24;
	buf[1] = val >> 16;
	buf[2] = val >> 8;
	buf[3] = val & 0xff;
}

u32 is_msc_buffer_invalid(struct msc_slave_dev *fsg)
{
	u32 i = 0;
	struct fsg_buffhd *bh = NULL;

	//dequeue all req and clear buffer state
	for (i = 0; i < NUM_BUFFERS; ++i) {
		bh = &fsg->buffhds[i];

//		DMSG_INFO("is_msc_buffer_invalid: bh->invalid = %d, bh->state = %d\n", bh->invalid, bh->state);
//		DMSG_INFO("is_msc_buffer_invalid: bh->inreq_busy = %d, bh->outreq_busy = %d\n", bh->inreq_busy, bh->outreq_busy);

		if(bh->invalid){
			return 1;
		}
	}

	return 0;
}

void clear_msc_buffer_state(struct msc_slave_dev *fsg)
{
	u32 i = 0;
	struct fsg_buffhd *bh = NULL;

	//dequeue all req and clear buffer state
	for (i = 0; i < NUM_BUFFERS; ++i) {
		bh = &fsg->buffhds[i];

//		DMSG_INFO("clear_msc_buffer_state: bh->invalid = %d, bh->state = %d\n", bh->invalid, bh->state);
//		DMSG_INFO("clear_msc_buffer_state: bh->inreq_busy = %d, bh->outreq_busy = %d\n", bh->inreq_busy, bh->outreq_busy);

		//clear buffer
		USB_OS_ENTER_CRITICAL(bh->bh_lock);
		bh->invalid = 0;
		bh->state   = BUF_STATE_EMPTY;
		USB_OS_CPU_SR_Restore(bh->bh_lock);
	}

	return;
}

/*
*******************************************************************************
*                     populate_config_buf
*
* Description:
*    填充配置描述符到buff中
*
* Parameters:
*    gadget :  usb 设备控制器
*    buf    :  需要填充的buff
*    type   :  描述符类型
*    index  :  偏移量
*
* Return value:
*    返回填充buff的大小
*
* note:
*    无
*
*******************************************************************************
*/
static int populate_config_buf(struct usb_gadget *gadget,
		u8 *buf, u8 type, unsigned index)
{
#ifdef CONFIG_USB_GADGET_DUALSPEED
	//enum usb_device_speed			speed = gadget->speed;
	int		speed = gadget->speed;
#endif
	int					len;
	const struct usb_descriptor_header	**function;

	if (index > 0)
		return -EINVAL;

#ifdef CONFIG_USB_GADGET_DUALSPEED
	if (type == USB_DT_OTHER_SPEED_CONFIG)
		speed = (USB_SPEED_FULL + USB_SPEED_HIGH) - speed;
	if (speed == USB_SPEED_HIGH)
		function = hs_function;
	else
#endif
		function = fs_function;

	//if not support otg ,skip otg desc
	if (!gadget->is_otg)
		function++;

	len = usb_gadget_config_buf(&config_desc, buf, EP0_BUFSIZE, function);
	((struct usb_config_descriptor *) buf)->bDescriptorType = type;
	return len;
}


static void fsg_disconnect(struct usb_gadget *gadget)
{
	struct msc_slave_dev		*fsg = get_func_driver(gadget);

	raise_exception(fsg, FSG_STATE_DISCONNECT);
}


/*
***********************************************
*ep0请求处理
*
***********************************************
*/
static int ep0_queue(struct msc_slave_dev *fsg)
{
	int	rc;

	rc = usb_ep_queue(fsg->ep0, fsg->ep0req);
	if (rc != 0 && rc != -ESHUTDOWN) {
		DMSG_PANIC( "PANIC : error in submission: %s --> %d\n",fsg->ep0->name, rc);
	}
	return rc;
}


/*
********************************************************************
*   ep0请求完成后的回调函数
*
********************************************************************
*/
static void ep0_complete(struct usb_ep *ep, struct usb_request *req)
{
	struct msc_slave_dev	*fsg = (struct msc_slave_dev *) ep->driver_data;

	if (req->status || req->actual != req->length){
		DMSG_PANIC("ERR: transfer failed, status(%d), want(%d), real(%d)\n", req->status, req->actual, req->length);
	}

	if (req->status == -ECONNRESET){		// Request was cancelled
		usb_ep_fifo_flush(ep);
	}

	if (req->status == 0 && req->context){
		((fsg_routine_t) (req->context))(fsg);
	}
}

/*
********************************************************************
*   ep_in请求完成后的回调函数
*
********************************************************************
*/
static void bulk_in_complete(struct usb_ep *ep, struct usb_request *req)
{
	struct msc_slave_dev *fsg = (struct msc_slave_dev *) ep->driver_data;
	struct fsg_buffhd *bh = (struct fsg_buffhd *) req->context;

	if ((req->status && req->status != -ECONNRESET) || req->actual != req->length){
		DMSG_PANIC("ERR: in transfer failed, status(%d), want(%d), real(%d)\n", req->status, req->length, req->actual);

		USB_OS_ENTER_CRITICAL(fsg->lock);
		bh->invalid = 1;
		USB_OS_CPU_SR_Restore(fsg->lock);
	}

	if (req->status == -ECONNRESET){		// Request was cancelled
		usb_ep_fifo_flush(ep);
	}

	//数据送完了，bh状态为空
	USB_OS_ENTER_CRITICAL(fsg->lock);
	bh->inreq_busy = 0;
	bh->state = BUF_STATE_EMPTY;
	USB_OS_CPU_SR_Restore(fsg->lock);

   //唤醒线程，告诉其调用者，数据送完了
	wakeup_thread(fsg);
}

/*
********************************************************************
*   ep_out请求完成后的回调函数
*
********************************************************************
*/
static void bulk_out_complete(struct usb_ep *ep, struct usb_request *req)
{
	struct msc_slave_dev		*fsg = (struct msc_slave_dev *) ep->driver_data;
	struct fsg_buffhd	*bh = (struct fsg_buffhd *) req->context;

	if ((req->status && req->status != -ECONNRESET) || req->actual != bh->bulk_out_intended_length){
		DMSG_PANIC("ERR: out transfer failed, status(%d), want(%d), real(%d)\n", req->status, req->length, req->actual);

		USB_OS_ENTER_CRITICAL(fsg->lock);
		bh->invalid = 1;
		USB_OS_CPU_SR_Restore(fsg->lock);
	}

	// Request was cancelled
	if (req->status == -ECONNRESET){
		usb_ep_fifo_flush(ep);
	}

	/* Hold the lock while we update the request and buffer states */
	//数据接收完毕，bh状态为满
	USB_OS_ENTER_CRITICAL(fsg->lock);
	bh->outreq_busy = 0;
	bh->state = BUF_STATE_FULL;
	USB_OS_CPU_SR_Restore(fsg->lock);

	//唤醒线程，告诉其调用者，数据接收完毕
	wakeup_thread(fsg);
}

s32  do_get_status(const struct usb_ctrlrequest *ctrl, u8 * buff)
{
	s32  len = -1;

	if((ctrl == NULL)|| (buff == NULL)){
		DMSG_PANIC("do_get_status: input == NULL\n");
		return len;
	}

	switch(ctrl->bRequestType){
		case  USBD_GET_STATUS_DEVICE:
			if(ctrl->wIndex != 0x00){
				DMSG_PANIC("do_get_status: USBD_GET_STATUS_DEVICE wIndex is error, 0x%x\n", ctrl->wIndex);
				return len;
			}

			//获得设备的信息
			buff[0] = 0x01;    //禁止远程唤醒，自供电
			buff[1] = 0x00;    //保留

			len = 2;
		break;

		case  USBD_GET_STATUS_INTERFACE:
			buff[0] = 0x00;    //保留
			buff[1] = 0x00;    //保留

			len = 2;
		break;

		case  USBD_GET_STATUS_ENDPOINT:
			//获得ep 的 状态
			buff[0] = 0x01;    //端点的状态为正常
			buff[1] = 0x00;    //保留

			len = 2;
		break;

		default:
			DMSG_PANIC("do_get_status: unkown bRequestType 0x%x\n", ctrl->bRequestType);
			return len;
	}

	return len;
}

/*
*********************************************************************
*                     class_setup_req
*
* Description:
*    msc 子类setup 事务处理。根据主机发送的req包，做相应的处理
*
* Parameters:
*    fsg  : usb 设备
*    ctrl : 控制传输请求
*
* Return value:
*    0  :  成功
*    !0 :  失败
*
* note:
*    无
*
*********************************************************************
*/
static int class_setup_req(struct msc_slave_dev *fsg,
		const struct usb_ctrlrequest *ctrl)
{
	struct usb_request *req = fsg->ep0req;
	int value = -EOPNOTSUPP;
	u16	w_index = le16_to_cpu(ctrl->wIndex);
	u16	w_length = le16_to_cpu(ctrl->wLength);

	if (!fsg->config){
		DMSG_PANIC("PANIC : fsg->config == NULL\n");
		return value;
	}
	/* Handle Bulk-only class-specific requests */
	if (transport_is_bbb()) {
		switch (ctrl->bRequest) {
			  //复位
			case USB_BULK_RESET_REQUEST:
				if (ctrl->bRequestType != (USB_DIR_OUT |
					USB_TYPE_CLASS | USB_RECIP_INTERFACE))
					break;

				if (w_index != 0) {
					value = -EDOM;
					break;
				}

				/* Raise an exception to stop the current operation
				* and reinitialize our state. */
				raise_exception(fsg, FSG_STATE_RESET);
				value = DELAYED_STATUS;
			break;

			//获得最大逻辑单元号
			case USB_BULK_GET_MAX_LUN_REQUEST:
				if (ctrl->bRequestType != (USB_DIR_IN |
					USB_TYPE_CLASS | USB_RECIP_INTERFACE))
					break;

				if (w_index != 0) {
					value = -EDOM;
					break;
				}

				*(u8 *) req->buf = fsg->nluns - 1;
				value = 1;
			break;
		}
	}


	if (value == -EOPNOTSUPP)
		DMSG_PANIC("PANIC : unknown class-specific control req "
			"%02x.%02x v%04x i%04x l%u\n",
			ctrl->bRequestType, ctrl->bRequest,
			le16_to_cpu(ctrl->wValue), w_index, w_length);

	return value;
}

/*
*********************************************************************
*                     standard_setup_req
*
* Description:
*    USB 标准setup 事务处理。根据主机发送的req包，做相应的处理
*
* Parameters:
*    fsg  : usb 设备
*    ctrl : 控制传输请求
*
* Return value:
*    返回setup的大小
*
* note:
*    无
*
*********************************************************************
*/
static int standard_setup_req(struct msc_slave_dev *fsg,
							  const struct usb_ctrlrequest *ctrl)
{
	struct usb_request	*req = fsg->ep0req;
	int	value = -EOPNOTSUPP;
	u16	w_index = le16_to_cpu(ctrl->wIndex);
	u16	w_value = le16_to_cpu(ctrl->wValue);

	/* Usually this just stores reply data in the pre-allocated ep0 buffer,
	 * but config change events will also reconfigure hardware. */
	switch (ctrl->bRequest) {
		case USB_REQ_GET_STATUS:
			//--<1>--请求的方向必须是设备到主机
			if(test_bit(ctrl->bRequestType, 7) == 0){
				DMSG_PANIC("USB_REQ_GET_STATUS: data is not device to host, bRequestType = 0x%x\n",
							ctrl->bRequestType);
				break;
			}

			//--<2>--响应请求
			value = do_get_status(ctrl, (u8 *)(req->buf));
		break;

		case USB_REQ_GET_DESCRIPTOR:
			if (ctrl->bRequestType != (USB_DIR_IN | USB_TYPE_STANDARD | USB_RECIP_DEVICE))
				break;

			switch (w_value >> 8) {
				case USB_DT_DEVICE:
					value = sizeof(device_desc);
					USB_OS_MEMCPY(req->buf,(void *)( &device_desc), value);
				break;

#ifdef CONFIG_USB_GADGET_DUALSPEED
				case USB_DT_DEVICE_QUALIFIER:
					if (!fsg->gadget->is_dualspeed){
						break;
					}

					value = sizeof dev_qualifier;
					USB_OS_MEMCPY(req->buf, (void *)(&dev_qualifier), value);
				break;

				case USB_DT_OTHER_SPEED_CONFIG:
					if (!fsg->gadget->is_dualspeed){
						break;
					}

					goto get_config;
#endif

				case USB_DT_CONFIG:
#ifdef CONFIG_USB_GADGET_DUALSPEED
					get_config:
#endif
						value = populate_config_buf(fsg->gadget,
													req->buf,
													w_value >> 8,
													w_value & 0xff);
				break;

				case USB_DT_STRING:			/* wIndex == language code */
					value = usb_gadget_get_string(&stringtab, w_value & 0xff, req->buf);
				break;
			}
		break; //USB_REQ_GET_DESCRIPTOR

		//--set config-- One config, two speeds
		case USB_REQ_SET_CONFIGURATION:
			if (ctrl->bRequestType != (USB_DIR_OUT | USB_TYPE_STANDARD |
					USB_RECIP_DEVICE))
				break;

			if (w_value == CONFIG_VALUE || w_value == 0) {
				fsg->new_config = w_value;
				fsg->state = FSG_STATE_CONFIG_CHANGE;
				fsg->exception_happen_flag = 1;
				handle_exception(fsg);
				do_set_config(fsg, fsg->new_config);
				value = DELAYED_STATUS;
			}
		break;

		//--get config--
		case USB_REQ_GET_CONFIGURATION:
			if (ctrl->bRequestType != (USB_DIR_IN | USB_TYPE_STANDARD | USB_RECIP_DEVICE))
				break;

			*(u8 *) req->buf = fsg->config;
			value = 1;
		break;

		case USB_REQ_SET_INTERFACE:
			if (ctrl->bRequestType != (USB_DIR_OUT| USB_TYPE_STANDARD | USB_RECIP_INTERFACE))
				break;

			if (fsg->config && w_index == 0) {
			/* Raise an exception to wipe out previous transaction
			 * state (queued bufs, etc) and install the new
			 * interface altsetting. */
				raise_exception(fsg, FSG_STATE_INTERFACE_CHANGE);
				value = DELAYED_STATUS;
			}
		break;

		case USB_REQ_GET_INTERFACE:
			if (ctrl->bRequestType != (USB_DIR_IN | USB_TYPE_STANDARD |
					USB_RECIP_INTERFACE))
				break;

			if (!fsg->config)
				break;

			if (w_index != 0) {
				value = -EDOM;
				break;
			}

			*(u8 *) req->buf = 0;
			value = 1;
		break;

		default:
			 DMSG_PANIC("the setup request %d is not support.\n", ctrl->bRequest);
	}

	return value;
}

/*
*********************************************************************
*                     fsg_setup
*
* Description:
*    setup 事务处理
*
* Parameters:
*    gadget  : usb 设备
*    ctrl    : 控制传输请求
*
* Return value:
*    1  :  成功
*    !1 :  失败
*
* note:
*    无
*
*********************************************************************
*/
static int fsg_setup(struct usb_gadget *gadget,const struct usb_ctrlrequest *ctrl)
{
	struct msc_slave_dev		*fsg = get_func_driver(gadget);
	int			rc;
	int			w_length = le16_to_cpu(ctrl->wLength);

	DMSG_DEDUG("fsg_setup: bRequest = %x\n", ctrl->bRequest);

	//此时通知APP小机已经进入U盘模式, 并且开始try盘
	if(!start_mount_part){
		DMSG_INFO("usbd: start_mount_part\n");
		start_mount_part = 1;
		part_callback(USB_PART_MOUNT);
	}

	++fsg->ep0_req_tag;		// Record arrival of a new request
	fsg->ep0req->context = NULL;
	fsg->ep0req->length = 0;

	//子类请求和标准请求处理
	if ((ctrl->bRequestType & USB_TYPE_MASK) == USB_TYPE_CLASS){
		rc = class_setup_req(fsg, ctrl);
	}else{
		rc = standard_setup_req(fsg, ctrl);
	}

	/* Respond with data/status or defer until later? */
	//响应数据/ 状态阶段
	if (rc >= 0 && rc != DELAYED_STATUS) {
		rc = USB_MIN(rc, w_length);
		fsg->ep0req->length = rc;
		fsg->ep0req->zero = rc < w_length;
		fsg->ep0req_name = (ctrl->bRequestType & USB_DIR_IN ? "ep0-in" : "ep0-out");
		rc = ep0_queue(fsg);
		if(rc != 0){
			DMSG_PANIC("PANIC: fsg_setup: ep0_queue failed (%d)\n", rc);
		}
	}

	/* Device either stalls (rc < 0) or reports success */
	return rc;
}

/*
*********************************************************************
*                     start_transfer
*
* Description:
*    传输数据。把要发送的数据放入ep请求队列中
*
* Parameters:
*    fsg     :  usb 设备驱动
*    ep      :  入队的ep
*    req     :  等待入队请求
*    pbusy   :
*    state   :  buffer 的状态
*
* Return value:
*    无
*
* note:
*    req请求被发送出去以后，bh->state应该置为BUF_STATE_BUSY，防止其他人使用
*
*********************************************************************
*/
static void start_transfer(struct msc_slave_dev *fsg,
						   struct usb_ep *ep,
						   struct usb_request *req,
						   volatile int *pbusy,
						   volatile enum fsg_buffer_state *state)
{
	int	rc;
	u32  my_cpsr = 0;
	struct fsg_buffhd *bh = (struct fsg_buffhd *) req->context;

	//数据阶段，bh不可用
	USB_OS_ENTER_CRITICAL(my_cpsr);
	*pbusy = 1;
	*state = BUF_STATE_BUSY;
	bh->invalid = 0;
	USB_OS_CPU_SR_Restore(my_cpsr);

	//数据下发
	rc = usb_ep_queue(ep, req);
	if (rc != 0) {
		USB_OS_ENTER_CRITICAL(my_cpsr);
		*pbusy = 0;
		*state = BUF_STATE_EMPTY;
		USB_OS_CPU_SR_Restore(my_cpsr);

		if (rc != -ESHUTDOWN && !(rc == -EOPNOTSUPP && req->length == 0)){
			DMSG_PANIC("PANIC : error in submission: %s --> %d\n",ep->name, rc);
		}
	}
}

/*
*********************************************************************
*                     do_read
*
* Description:
*    read 请求处理函数
*
* Parameters:
*    fsg  :  usb 设备驱动
*
* Return value:
*    无
*
* note:
*    无
*
*********************************************************************
*/
static int do_read(struct msc_slave_dev *fsg)
{
	struct lun  *curlun = fsg->curlun;  //当前的lun
	struct fsg_buffhd  *bh = NULL;              //data buffer
	USB_OS_LONG_LONG   file_offset = 0, file_offset_tmp = 0;	//file 内的offset，读的起始地址
	USB_OS_LONG_LONG   nread = 0;	//实际读到的数据长度
	int	 rc = 0;
	u32	 amount_left = 0;        //剩余长度
	unsigned int  amount = 0;    //每次读操作的长度
	u32	 lba = 0;                //逻辑块地址
	u32  buff_len = (mod_data.buflen >> 9);

	//get LBA
	//根据read命令的类型，来获得相应的LBA
	//lba的高位存放在cmnd[]的低位中
	if (fsg->cmnd[0] == SC_READ_6){
		lba = (fsg->cmnd[1] << 16) | get_be16(&fsg->cmnd[2]);
	}else {
		lba = get_be32(&fsg->cmnd[2]);

		//cmnd[1]的4~3为分别为DPO和FUA
		if ((fsg->cmnd[1] & ~0x18) != 0) {
			curlun->sense_data = SS_INVALID_FIELD_IN_CDB;

			return -EINVAL;
		}
	}

	//超出了最大逻辑块号
	if (curlun->num_sectors && (lba >= curlun->num_sectors)) {
		curlun->sense_data = SS_LOGICAL_BLOCK_ADDRESS_OUT_OF_RANGE;
		DMSG_PANIC("PANIC : do_read : lba too big = 0x%x > 0x%x\n",lba,curlun->num_sectors);

		return -EINVAL;
	}

	//read的起始地址
	file_offset = lba;

	amount_left = fsg->data_size_from_cmnd;
	if (amount_left == 0){
		DMSG_PANIC("ERR: do_read : data len from cmd = 0x%x == 0 \n",amount_left);
		return -EIO;		// No default reply
	}

	/* Carry out the file reads */
	for (;;) {
		//剩余长度和buff大小， 文件可提供的读的大小
		amount = USB_MIN((unsigned int) amount_left, buff_len);
		amount = USB_MIN((USB_OS_LONG_LONG) amount, curlun->num_sectors - file_offset);

		//bh可用
		bh = fsg->next_buffhd_to_fill;
		if (bh == NULL) {
			DMSG_PANIC("bh == NULL\n");
			return -1;
		}
		while (bh->state != BUF_STATE_EMPTY) {
			if ((rc = sleep_thread(fsg)) != 0){
				return rc;
			}
		}

		//遇到了文件的尾部，就发送0包
		if (amount <= 0) {
			//媒体介质不存在的时候curlun->num_sectors=0，这里会改变
			//curlun->sense_data的状态，使得pc不断的发送检测命令
			//当pc再次发送read_capacity的时候curlun->sense_data的状态
			//回到SS_MEDIUM_NOT_PRESENT
			if(curlun->num_sectors != 0){
				curlun->sense_data = SS_LOGICAL_BLOCK_ADDRESS_OUT_OF_RANGE;
			}

			curlun->sense_data_info = file_offset;

			USB_OS_ENTER_CRITICAL(bh->bh_lock);
			if(bh->invalid){
				bh->invalid = 0;
			}

			bh->inreq->length = 0;
			bh->state = BUF_STATE_FULL;
			USB_OS_CPU_SR_Restore(bh->bh_lock);

			break;
		}

		//reset 发生了，buff无效
		if(bh->invalid){
			DMSG_PANIC("ERR: read cmd: buffer invalid\n");

			curlun->sense_data_info = file_offset;
			curlun->sense_data = SS_RESET_DATA_PHASE_ERR;

			USB_OS_ENTER_CRITICAL(bh->bh_lock);
			bh->invalid		  = 0;
			bh->state 		  = BUF_STATE_EMPTY;
			USB_OS_CPU_SR_Restore(bh->bh_lock);

			return -ECONNRESET;
		}

		//读数据
		file_offset_tmp = file_offset;
#ifdef	USBD_VIRTUAL_ONE_DISK_LUN
		if (eLIBs_strcmp(curlun->name, USBD_VIRTUAL_DISK_NAME) == 0)
		{
			nread = USB_OS_VIRTUAL_READ(bh->buf , file_offset_tmp, amount, curlun->filp);
		}
		else
#endif
		{
			nread = USB_OS_READ(bh->buf , file_offset_tmp, amount, curlun->filp);
		}
		if (nread < 0) {
			__log("PANIC : error in file read count = %d < 0\n",(int) nread);
			nread = 0;
		} else if (nread < amount) {
			__log("PANIC : partial file read count = %d,real want = %d\n",
					(int) nread, amount);
		}

		file_offset  += nread;
		amount_left  -= nread;
		fsg->residue -= nread << 9;
		fsg->usb_amount_left -= nread << 9;
		bh->inreq->length = nread << 9;

		USB_OS_ENTER_CRITICAL(bh->bh_lock);
		bh->state = BUF_STATE_FULL;
		USB_OS_CPU_SR_Restore(bh->bh_lock);
#ifdef USBD_VIRTUAL_ONE_DISK_LUN
		{
			__u8 error;
			USB_OS_SemPend(fsg->thread_sleep, 2, &error);
		}
#endif
		//读到的数据少于要求的数据
		if (nread < amount) {
			curlun->sense_data = SS_UNRECOVERED_READ_ERROR;
			curlun->sense_data_info = file_offset;

			DMSG_PANIC("ERR : realy read(%d) != want(%d)\n", (int) nread, amount);

			break;
		}

		//所有数据读完了
		if (amount_left == 0){
			break;		// No more left to read
		}

		//等待数据做完
		bh->inreq->zero = 0;
		start_transfer(fsg, fsg->bulk_in, bh->inreq,
					   &bh->inreq_busy, &bh->state);
		fsg->next_buffhd_to_fill = bh->next;
	}

	return -EIO;		// No default reply
}

/*
*********************************************************************
*                     do_write
*
* Description:
*    write 请求处理函数
*
* Parameters:
*    fsg  :  usb 设备驱动
*
* Return value:
*    无
*
* note:
*    无
*
*********************************************************************
*/
static int do_write(struct msc_slave_dev *fsg)
{
	struct lun *curlun = fsg->curlun;
	struct fsg_buffhd *bh = NULL;
	USB_OS_LONG_LONG usb_offset = 0, file_offset = 0, file_offset_tmp = 0; //写的起始地址
	USB_OS_LONG_LONG nwritten = 0;   //实际写的长度
	unsigned int amount = 0;         //每次写的长度
	int	get_some_more = 0;           //usb接收数据标志
	u32	amount_left_to_req = 0, amount_left_to_write = 0; //剩余的长度
	u32	lba = 0;            //写的起始扇区
	int	rc = 0;
	u32  buff_len = mod_data.buflen >> 9;

	if (curlun->ro) {
		curlun->sense_data = SS_WRITE_PROTECTED;
		return -EINVAL;
	}

	//get LBA
	if (fsg->cmnd[0] == SC_WRITE_6){
		lba = (fsg->cmnd[1] << 16) | get_be16(&fsg->cmnd[2]);
	}else {
		lba = get_be32(&fsg->cmnd[2]);

		//cmnd[1]的4~3为分别为DPO和FUA
		if ((fsg->cmnd[1] & ~0x18) != 0) {
			curlun->sense_data = SS_INVALID_FIELD_IN_CDB;
			return -EINVAL;
		}
	}


	if (curlun->num_sectors && (lba >= curlun->num_sectors)){
		curlun->sense_data = SS_LOGICAL_BLOCK_ADDRESS_OUT_OF_RANGE;
		DMSG_PANIC("PANIC : write :lba too big = 0x%x > 0x%x\n",lba,curlun->num_sectors);
		return -EINVAL;
	}

	/* Carry out the file writes */
	get_some_more = 1;
	file_offset = usb_offset = lba;
	amount_left_to_write = fsg->data_size_from_cmnd;
	amount_left_to_req = amount_left_to_write;

	while (amount_left_to_write > 0) {
		//reset 发生了，buff无效
		//这里是把所有的数据收完, 再去写nand。如果在准备写nand的时候去判断时间上就晚了
		if(is_msc_buffer_invalid(fsg)){
			curlun->sense_data 		= SS_RESET_DATA_PHASE_ERR;
			curlun->sense_data_info = file_offset;

			return -ECONNRESET;
		}

		//接收USB数据
		bh = fsg->next_buffhd_to_fill;
		if (bh == NULL) {
			DMSG_PANIC("bh == NULL\n");
			return -1;
		}
		if (bh->state == BUF_STATE_EMPTY && get_some_more) {
			amount = USB_MIN(amount_left_to_req, buff_len);
			amount = USB_MIN((USB_OS_LONG_LONG) amount, curlun->num_sectors-usb_offset);

			if (amount == 0) {
				get_some_more = 0;
				curlun->sense_data = SS_LOGICAL_BLOCK_ADDRESS_OUT_OF_RANGE;
				curlun->sense_data_info = usb_offset;
				continue;
			}

			//Get the next buffer
			usb_offset 				+= amount;
			amount_left_to_req 		-= amount;
			if (amount_left_to_req == 0){
				get_some_more = 0;
			}

			/* amount is always divisible by 512, hence by
			 * the bulk-out maxpacket size */
			fsg->usb_amount_left 			-= amount << 9;
			bh->bulk_out_intended_length 	= amount << 9;
			bh->outreq->length 				= amount << 9;

			start_transfer(fsg, fsg->bulk_out, bh->outreq, &bh->outreq_busy, &bh->state);
			fsg->next_buffhd_to_fill = bh->next;

			continue;
		}

		bh = fsg->next_buffhd_to_drain;
		if (bh->state == BUF_STATE_EMPTY && !get_some_more){
			DMSG_PANIC("ERR: do_write: want some more, but the buffer is empty\n");
			break;			// We stopped early
		}if (bh->state == BUF_STATE_FULL) {
			USB_OS_ENTER_CRITICAL(bh->bh_lock);
			fsg->next_buffhd_to_drain = bh->next;
			bh->state = BUF_STATE_EMPTY;
			USB_OS_CPU_SR_Restore(bh->bh_lock);

			/* Did something go wrong with the transfer? */
			if (bh->outreq->status != 0) {
				DMSG_PANIC("ERR: write cmd: req is not valid, status = %d\n", bh->outreq->status);
				curlun->sense_data = SS_COMMUNICATION_FAILURE;
				curlun->sense_data_info = file_offset;

				break;
			}

			//reset 发生了，buff无效
			if(bh->invalid){
				DMSG_PANIC("ERR: write cmd: buffer invalid, length = %d, actual = %d\n", bh->outreq->length, bh->outreq->actual);

				USB_OS_ENTER_CRITICAL(bh->bh_lock);
				bh->invalid	= 0;
				USB_OS_CPU_SR_Restore(bh->bh_lock);

				curlun->sense_data 		= SS_RESET_DATA_PHASE_ERR;
				curlun->sense_data_info = file_offset;

				return -ECONNRESET;
			}

			/* Did the host decide to stop early? */
			if (bh->outreq->actual != bh->outreq->length) {
				fsg->short_packet_received = 1;
				DMSG_PANIC("PANIC : write : length = %d !, actual = %d\n",bh->outreq->length, bh->outreq->actual);
				break;
			}

			amount = bh->outreq->actual >> 9;
			if ((curlun->num_sectors - file_offset) < amount) {
				DMSG_PANIC("PANIC : write 0x%x ; 0x%x beyond end 0x%x\n",
					amount, (unsigned long long) file_offset,
					(unsigned long long) curlun->num_sectors);

				amount = curlun->num_sectors- file_offset;
			}

			//write to fs
			file_offset_tmp = file_offset;
#ifdef	USBD_VIRTUAL_ONE_DISK_LUN
			if (eLIBs_strcmp(curlun->name, USBD_VIRTUAL_DISK_NAME) == 0)
			{
				nwritten = USB_OS_VIRTUAL_WRITE(bh->buf , file_offset_tmp, amount, curlun->filp);
			}
			else
#endif			
			nwritten =  USB_OS_WRITE(bh->buf, file_offset_tmp, amount ,curlun->filp);
			if (nwritten < 0) {
				__log("PANIC : error in file write: %d < 0 \n", (int) nwritten);
				nwritten = 0;
			} else if (nwritten < amount) {
				__log("PANIC : partial file write: real = %d,want = %d\n", (int) nwritten, amount);
			}

			file_offset			 += nwritten;
			amount_left_to_write -= nwritten;
			fsg->residue 		 -= nwritten << 9;

			/* If an error occurred, report it and its position */
			if (nwritten < amount) {
				curlun->sense_data = SS_WRITE_ERROR;
				curlun->sense_data_info = file_offset;
				DMSG_PANIC("PANIC : write : want = %d != real = %d\n",amount ,nwritten);
				break;
			}

			continue;
		}

		//如果USB数据没有接收完，就等待
		if ((rc = sleep_thread(fsg)) != 0){
			return rc;
		}
	}

	return -EIO;		// No default reply
}

/*
*********************************************************************
*                     do_verify
*
* Description:
*    verify 请求处理函数
*
* Parameters:
*    fsg  :  usb 设备驱动
*
* Return value:
*    0  :  成功
*    !0 :  失败
*
* note:
*    无
*
* history:
*    以前的verify命令的响应是去读nand的每一个扇区，看扇区是否损坏。
*    由于USB看见的是nand的逻辑扇区，这些扇区没有坏块，所以没有必要
* 去验证扇区的好坏，而改为验证扇区的个数是否正确。
*
*********************************************************************
*/
static int do_verify(struct msc_slave_dev *fsg)
{
	struct lun  *curlun = fsg->curlun;
	u32  lba;
	u32	 verification_length;

	//--<1>--get lba
	lba = get_be32(&fsg->cmnd[2]);
	if (lba >= curlun->num_sectors) {
		curlun->sense_data = SS_LOGICAL_BLOCK_ADDRESS_OUT_OF_RANGE;
		return -EINVAL;
	}

	/* We allow DPO (Disable Page Out = don't save data in the
	 * cache) but we don't implement it. */
	//--<2>--check
	if ((fsg->cmnd[1] & ~0x10) != 0) {
		curlun->sense_data = SS_INVALID_FIELD_IN_CDB;
		return -EINVAL;
	}

	//--<3>--get length
	verification_length = get_be16(&fsg->cmnd[7]);
	if (verification_length == 0)
		return -EIO;		// No default reply

	//--<4>--verify sectors must not more than max sectors
	//verify的扇区个数为curlun->num_sectors，所以这里不能等于
	if((lba + verification_length) > curlun->num_sectors){
		curlun->sense_data = SS_LOGICAL_BLOCK_ADDRESS_OUT_OF_RANGE;
		DMSG_PANIC("ERR: lba=%x, len=%x\n", lba, verification_length);
		DMSG_PANIC("ERR: max=%x\n", curlun->num_sectors);
		return -EINVAL;
	}

	return 0;
}

/*
*********************************************************************
*                     do_inquiry
*
* Description:
*    inquiry 请求处理函数
*
* Parameters:
*    fsg  :  usb 设备驱动
*    bh   :  存放处理结果的缓冲区
*
* Return value:
*    返回inquiry命令的长度
*
* note:
*    无
*
*********************************************************************
*/
static int do_inquiry(struct msc_slave_dev *fsg, struct fsg_buffhd *bh)
{
	u8	*buf 	  = (u8 *) bh->buf;
	char VendorInformation[32]={0};
	char ProductIdentification[32]={0};
	char ProductRevision[32]={0};

	if(udisk_info.VendorInformation[0] == NULL){
		USB_OS_MEMCPY(VendorInformation,
					  USB_DEVICE_VENDOR_INFORMATION,
					  sizeof(USB_DEVICE_VENDOR_INFORMATION));
	}
	else if(0 == USB_OS_STRCMP("null", (const char *)udisk_info.VendorInformation))
	{
	  USB_OS_MEMSET((VendorInformation),
					  0,
					  sizeof(VendorInformation));
	}
	else
	{
		USB_OS_MEMCPY(VendorInformation,
					  udisk_info.VendorInformation,
					  sizeof(udisk_info.VendorInformation));
	}

	if(udisk_info.ProductIdentification[0] == NULL){
		USB_OS_MEMCPY(ProductIdentification,
					  USB_DEVICE_PRODUCT_INFORMATION,
					  sizeof(USB_DEVICE_PRODUCT_INFORMATION));
	}
	else if(0 == USB_OS_STRCMP("null", (const char *)udisk_info.ProductIdentification))
	{
	  USB_OS_MEMSET((ProductIdentification),
					  0,
					  sizeof(ProductIdentification));
	}
	else
	{
		USB_OS_MEMCPY(ProductIdentification,
					  udisk_info.ProductIdentification,
					  sizeof(udisk_info.ProductIdentification));
	}

	if(udisk_info.ProductRevision[0] == NULL){
		USB_OS_MEMCPY(ProductRevision,
					  USB_DEVICE_PRODUCT_REVISION,
					  sizeof(USB_DEVICE_PRODUCT_REVISION));
	}
	else if(0 == USB_OS_STRCMP("null", (const char *)udisk_info.ProductRevision))
	{
	  USB_OS_MEMSET((ProductRevision),
					  0,
					  sizeof(ProductRevision));
	}
	else
	{
		USB_OS_MEMCPY(ProductRevision,
					  udisk_info.ProductRevision,
					  sizeof(udisk_info.ProductRevision));
	}

	if (!fsg->curlun) {			// Unsupported LUNs are okay
		fsg->bad_lun_okay = 1;
		USB_OS_MEMSET(buf, 0, 36);
		buf[0] = 0x7f;			// Unsupported, no device-type
		return 36;
	}

	USB_OS_MEMSET(buf, 0, 36);	// Non-removable, direct-access device
	if (mod_data.removable){
		buf[1] = 0x80;   //第7位为可移动位
	}

	buf[2] = 2;		// ANSI SCSI level 2，设备支持scsi2
	buf[3] = 2;		// SCSI-2 INQUIRY data format
	buf[4] = 31;	// Additional length
					// No special options
	//vendor    8byte
	USB_OS_MEMCPY((buf + 8), VendorInformation, 8);

	//product   16byte
	USB_OS_MEMCPY((buf + 16), ProductIdentification, 16);

	//revision  4byte
	USB_OS_MEMCPY((buf + 32), ProductRevision, 4);

	__wrn("Device vendor   = %s\n", VendorInformation);
	__wrn("Device product  = %s\n", ProductIdentification);
	__wrn("Device revision = %s\n", ProductRevision);

	return 36;
}

/*
*********************************************************************
*                     do_request_sense
*
* Description:
*    request_sense 请求处理函数
*
* Parameters:
*    fsg  :  usb 设备驱动
*    bh   :  存放处理结果的缓冲区
*
* Return value:
*    返回request_sense命令的长度
*
* note:
*    无
*
*********************************************************************
*/
static int do_request_sense(struct msc_slave_dev *fsg, struct fsg_buffhd *bh)
{
	struct lun	*curlun = fsg->curlun;
	u8		*buf = (u8 *) bh->buf;
	u32		sd, sdinfo;

	if (!curlun) {		// Unsupported LUNs are okay
		fsg->bad_lun_okay = 1;
		sd = SS_LOGICAL_UNIT_NOT_SUPPORTED;
		sdinfo = 0;
	} else {
		sd = curlun->sense_data;
		sdinfo = curlun->sense_data_info;
		curlun->sense_data = SS_NO_SENSE;
		curlun->sense_data_info = 0;
	}

	USB_OS_MEMSET(buf, 0, 18);
	buf[0] = 0x80 | 0x70;			// Valid, current error
	buf[2] = SK(sd);                //检测键
	put_be32(&buf[3], sdinfo);		// Sense information
	buf[7] = 18 - 8;			    // Additional sense length
	buf[12] = ASC(sd);              //检测码
	buf[13] = ASCQ(sd);

	return 18;
}

/*
*********************************************************************
*                     do_read_capacity
*
* Description:
*    read_capacity 请求处理函数
*
* Parameters:
*    fsg  :  usb 设备驱动
*    bh   :  存放处理结果的缓冲区
*
* Return value:
*    返回read_capacity命令的长度
*
* note:
*    无
*
*********************************************************************
*/
static int do_read_capacity(struct msc_slave_dev *fsg, struct fsg_buffhd *bh)
{
	struct lun	*curlun = fsg->curlun;
	u32  lba = get_be32(&fsg->cmnd[2]);
	int	 pmi = fsg->cmnd[8];
	u8	 *buf = (u8 *) bh->buf;

	//Check the PMI and LBA fields
	if (pmi > 1 || (pmi == 0 && lba != 0)) {
		curlun->sense_data = SS_INVALID_FIELD_IN_CDB;
		DMSG_PANIC("PANIC : Read Capacity : some fields should be zero!\n");
		return -EINVAL;
	}
	if(curlun->num_sectors){
		put_be32(&buf[0], curlun->num_sectors - 1);	// Max logical block
		put_be32(&buf[4], curlun->sector_size);		// Block length
		return 8;
	}else{
		USB_OS_MEMSET(buf, 0, 12);

		USB_OS_ENTER_CRITICAL(bh->bh_lock);
		bh->inreq->length = 0;
		USB_OS_CPU_SR_Restore(bh->bh_lock);

		return 0;
	}
}

/*
*********************************************************************
*                     do_mode_sense
*
* Description:
*    mode_sense 请求处理函数
*
* Parameters:
*    fsg  :  usb 设备驱动
*    bh   :  存放处理结果的缓冲区
*
* Return value:
*    返回mode_sense命令的长度
*
* note:
*    无
*
*********************************************************************
*/
static int do_mode_sense(struct msc_slave_dev *fsg, struct fsg_buffhd *bh)
{
	struct lun	*curlun = fsg->curlun;
	int	mscmnd = fsg->cmnd[0];
	u8	*buf = (u8 *) bh->buf;
	u8	*buf0 = buf;
	int	pc = 0;          //PCF页控制字段
	int page_code = 0;   //页代码
	int	changeable_values = 0, all_pages = 0;
	int	valid_page = 0;
	int	len = 0, limit = 0;

	//解析mode sense的第1字节，DBD禁止块描述符
	//当该位被置1时，在这页之前不发送块描述符。
	if ((fsg->cmnd[1] & ~0x08) != 0) {		// Mask away DBD
		curlun->sense_data = SS_INVALID_FIELD_IN_CDB;
		DMSG_PANIC("PANIC : Mode Sense : cmd error!\n");
		return -EINVAL;
	}

	//解析mode sense的第2字节，PCF页控制字段
	//00b：当前值, 01b：可变值, 10b：缺省值, 11b：保存值
	pc = fsg->cmnd[2] >> 6;
	page_code = fsg->cmnd[2] & 0x3f;
	if (pc == 3) {
		curlun->sense_data = SS_SAVING_PARAMETERS_NOT_SUPPORTED;
		DMSG_PANIC("PANIC : Mode Sense : cmd not supprt now!\n");
		return -EINVAL;
	}

	changeable_values = (pc == 1);
	all_pages = (page_code == 0x3f);

	//模式参数头标的位 0~1: 数据长度 2:介质类型  3:设备特定  4~5: 保留
	//6~7: 块描述符长度
	USB_OS_MEMSET(buf, 0, 8);

	//是否写保护，带缓冲区
	if (mscmnd == SC_MODE_SENSE_6) {
		buf[2] = (curlun->ro ? 0x80 : 0x00);		// WP, DPOFUA
		buf += 4;
		limit = 255;
		len = fsg->cmnd[4];
	} else {	// SC_MODE_SENSE_10
		buf[3] = (curlun->ro ? 0x80 : 0x00);		// WP, DPOFUA
		buf += 8;
		limit = mod_data.buflen;		// Should really be mod_data.buflen
		len = (fsg->cmnd[7] << 8) | fsg->cmnd[8];
	}

	USB_OS_MEMSET(buf , 0, (len - (buf - buf0)));

	//目前只支持0x3f和0x08页
	if(all_pages != 1 && page_code != 0x08){

		return len;
	}

	//处理0x3f和0x08页
	if (page_code == 0x08 || all_pages) {
		valid_page = 1;
		buf[0] = 0x08;		// Page code
		buf[1] = 10;		// Page length
		USB_OS_MEMSET(buf+2, 0, 10);	// None of the fields are changeable

		if (!changeable_values) {
			buf[2] = 0x04;	// Write cache enable,
							// Read cache not disabled
							// No cache retention priorities
			put_be16(&buf[4], 0xffff);  // Don't disable prefetch
										// Minimum prefetch = 0
			put_be16(&buf[8], 0xffff);  // Maximum prefetch
			put_be16(&buf[10], 0xffff); // Maximum prefetch ceiling
		}

		buf += 12;
	}

	/* Check that a valid page was requested and the mode data length
	 * isn't too long. */
	if (!valid_page || len > limit) {
		DMSG_PANIC("PANIC : Mode Sense : invalid field ,valid_page = %d , len = %d ,limit = %d\n",
					valid_page,len,limit);
		curlun->sense_data = SS_INVALID_FIELD_IN_CDB;
		return -EINVAL;
	}

	/*  Store the mode data length */
	if (mscmnd == SC_MODE_SENSE_6)
		buf0[0] = len - 1;
	else
		put_be16(buf0, len - 2);

	return len;
}

/*
*********************************************************************
*                         do_start_stop
*
* Description:
*    start_stop 请求处理函数
*
* Parameters:
*    fsg  :  usb 设备驱动
*
* Return value:
*    0  :  成功
*    !0 :  失败
*
* note:
*    无
*
*********************************************************************
*/
static int do_start_stop(struct msc_slave_dev *fsg)
{
	struct lun	*curlun = fsg->curlun;
	int		loej, start;

	if (!mod_data.removable) {
		curlun->sense_data = SS_INVALID_COMMAND;
		DMSG_PANIC("PANIC : Start Stop : this lun.removable == 0,so can not accept this cmd!\n");
		return -EINVAL;
	}

	//immediately目前不支持
	// int immed = fsg->cmnd[1] & 0x01;
	loej = fsg->cmnd[4] & 0x02;
	start = fsg->cmnd[4] & 0x01; //start 标志位

	//bit1，只有Immed有效
	//bit4，只有LoEj, Start有效，u盘里power condition默认为START_VALID(0h)
	if ((fsg->cmnd[1] & ~0x01) != 0 ||		// Mask away Immed
			(fsg->cmnd[4] & ~0x03) != 0) {	// Mask LoEj, Start
		curlun->sense_data = SS_INVALID_FIELD_IN_CDB;
		DMSG_PANIC("mask Immed, LoEj, Start failed\n");
		return -EINVAL;
	}

	//start=0,loej=1时，才能移走介质
	//此时USB仍然工作，只是介质没有了，不能进行读写等操作
	if (!start) {
		/* Are we allowed to unload the media? */
		if (curlun->prevent_medium_removal) {
			curlun->sense_data = SS_MEDIUM_REMOVAL_PREVENTED;
			return -EINVAL;
		}
		if (loej) {		// Simulate an unload/eject
			//close_backing_file(curlun);
			part_callback(USB_PART_SUSPEND);	//Gong_160914，解决win7上弹出盘符后机器上无法返回菜单界面的问题

			//这个地方如果把sense_data改为SS_MEDIUM_NOT_PRESENT
			//send_status()会报告命令执行失败，因此改在check_command实现

			//curlun->sense_data = SS_MEDIUM_NOT_PRESENT;
		}
	} else {
		if (!backing_file_is_open(curlun)) {
			/*
			******************************
			*不支持
			******************************
			*/
		}
	}

	return 0;
}

/*
*********************************************************************
*                     do_start_stop
*
* Description:
*    prevent_allow 请求处理函数
*
* Parameters:
*    fsg  :  usb 设备驱动
*
* Return value:
*    0  :  成功
*    !0 :  失败
*
* note:
*    无
*
*********************************************************************
*/
static int do_prevent_allow(struct msc_slave_dev *fsg)
{
	struct lun	*curlun = fsg->curlun;
	int		prevent;

	if (!mod_data.removable) {
		curlun->sense_data = SS_INVALID_COMMAND;
		DMSG_PANIC("PANIC : Prevent Allow : this lun.removable == 0,so can not accept this cmd!\n");
		return -EINVAL;
	}

	//目前只支持prevent = 00b
	prevent = fsg->cmnd[4] & 0x01;
	if ((fsg->cmnd[4] & ~0x01) != 0) {		// Mask away Prevent
		curlun->sense_data = SS_INVALID_FIELD_IN_CDB;
		return -EINVAL;
	}

	curlun->prevent_medium_removal = prevent;
	return 0;
}

/*
*********************************************************************
*                     do_read_format_capacities
*
* Description:
*    read_format_capacities 请求处理函数
*
* Parameters:
*    fsg  :  usb 设备驱动
*    bh   :  存放处理结果的缓冲区
*
* Return value:
*    返回read_format_capacities命令的长度
*
* note:
*    无
*
*********************************************************************
*/
static int do_read_format_capacities(struct msc_slave_dev *fsg, struct fsg_buffhd *bh)
{
	struct lun	*curlun = fsg->curlun;
	u8		*buf = (u8 *) bh->buf;

	if(curlun->num_sectors){
		buf[0] = buf[1] = buf[2] = 0;
		buf[3] = 8;		// Only the Current/Maximum Capacity Descriptor
		buf += 4;

		put_be32(&buf[0], curlun->num_sectors);		// Number of blocks
		put_be32(&buf[4], 512);				// Block length
		buf[4] = 0x02;					// Current capacity

		return 12;
	}else{
		USB_OS_MEMSET(buf, 0, 12);

		USB_OS_ENTER_CRITICAL(bh->bh_lock);
		bh->inreq->length = 0;
		USB_OS_CPU_SR_Restore(bh->bh_lock);

		return 0;
	}
}

/*
*********************************************************************
*                     do_mode_select
*
* Description:
*    mode_select 请求处理函数
*
* Parameters:
*    fsg  :  usb 设备驱动
*    bh   :  存放处理结果的缓冲区
*
* Return value:
*
*
* note:
*    无
*
*********************************************************************
*/
static int do_mode_select(struct msc_slave_dev *fsg, struct fsg_buffhd *bh)
{
	struct lun	*curlun = fsg->curlun;

	/* We don't support MODE SELECT */
	curlun->sense_data = SS_INVALID_COMMAND;

	return -EINVAL;
}

#ifdef    USBD_UPDATE_MODE
s32  print_update_cmd(update_command_t  *update_cmd)
{
	DMSG_INFO("\n");
	DMSG_INFO("------------------------------------------------------\n");
	DMSG_INFO("update_cmd->main_cmd     = 0x%x\n", update_cmd->main_cmd);
	DMSG_INFO("update_cmd->sub_cmd      = 0x%x\n", update_cmd->sub_cmd);
	DMSG_INFO("update_cmd->version      = 0x%x\n", update_cmd->version);
	DMSG_INFO("update_cmd->reserved_1   = 0x%x\n", update_cmd->reserved_1);
	DMSG_INFO("update_cmd->magic        = 0x%x\n", update_cmd->magic);
	DMSG_INFO("update_cmd->data_len     = 0x%x\n", update_cmd->data_len);
	DMSG_INFO("------------------------------------------------------\n");
	DMSG_INFO("\n");

	return 0;
}

/*
*********************************************************************
*                     check_update_cmd
*
* Description:
*    检查update命令
*
* Parameters:
*    fsg  :  usb 设备驱动
*
* Return value:
*    返回成功或失败
*
* note:
*    无
*
*********************************************************************
*/
static int check_update_cmd(struct msc_slave_dev *fsg)
{
	update_command_t  *update_cmd = NULL;

	//--<1>--get update_cmd
	update_cmd = (update_command_t  *)fsg->cmnd;

	//--<2>--check sub_cmd
	if((update_cmd->sub_cmd != USBD_UPDATE_READ)
		&&(update_cmd->sub_cmd != USBD_UPDATE_WRITE)){
		fsg->phase_error = 1;
		DMSG_PANIC("ERR: check_update_cmd: sun cmd(%x) invalid\n", update_cmd->sub_cmd);
		return -1;
	}

	//--<3>--check magic
	if(update_cmd->magic != USBD_UPDATE_MAGIC){
		fsg->phase_error = 1;
		DMSG_PANIC("ERR: check_update_cmd: magic(%x) error\n", update_cmd->magic);
		return -1;
	}

	//--<4>--check data_len
	if(/*(update_cmd->data_len == 0) ||*/ (update_cmd->data_len > (32 * 1024))){
		fsg->phase_error = 1;
		DMSG_PANIC("ERR: check_update_cmd: data_len is zero\n", mod_data.buflen);
		return -1;
	}

	//--<5>--check data_direction
	if(fsg->data_dir == DATA_DIR_TO_HOST){
		if(update_cmd->sub_cmd != USBD_UPDATE_READ){
			fsg->phase_error = 1;
			DMSG_PANIC("ERR: check_update_cmd: data transmit direction is error\n");
			DMSG_PANIC("ERR: data direction is DATA_DIR_TO_HOST, but update_cmd is not read\n");
			return -1;
		}
	}else if(fsg->data_dir == DATA_DIR_FROM_HOST){
		if(update_cmd->sub_cmd != USBD_UPDATE_WRITE){
			fsg->phase_error = 1;
			DMSG_PANIC("ERR: check_update_cmd: data transmit direction is error\n");
			DMSG_PANIC("ERR: data direction is DATA_DIR_FROM_HOST, but update_cmd is not write\n");
			return -1;
		}
	}else{
		fsg->phase_error = 1;
		DMSG_PANIC("ERR: check_update_cmd: data transmit direction is error\n");
		DMSG_PANIC("ERR: data direction is unknown\n");
		return -1;
	}

	//--<6>--初始化fsg
	fsg->data_size_from_cmnd = update_cmd->data_len;
	fsg->data_size = update_cmd->data_len;
	fsg->residue = update_cmd->data_len;
	fsg->usb_amount_left = update_cmd->data_len;

	//print_update_cmd(update_cmd);

	return 0;
}

/*
*********************************************************************
*                     do_update_read
*
* Description:
*    处理update读命令
*
* Parameters:
*    fsg  :  usb 设备驱动
*
* Return value:
*    返回成功或失败
*
* note:
*    无
*
*********************************************************************
*/
static int do_update_read(struct msc_slave_dev *fsg)
{
	struct fsg_buffhd  *bh = NULL;
	u32  left_len = 0;     //剩余长度
	u32  this_len = 0;     //本次待传输的长度
	u32  actual_len = 0;   //本次实际传输的长度
	u32  offset_len = 0;   //本次数据操作在update_req_buff中的偏移长度
	u32  ret = 0;

	update_command_t  *update_cmd = (update_command_t  *)fsg->cmnd;

	//fsg->data_size_from_cmnd = update_cmd->data_len;
	//fsg->residue = update_cmd->data_len;
	left_len = update_cmd->data_len;
	offset_len = 0;
	while(1){
		//--<1>--获得本次传输的长度
		this_len = USB_MIN(left_len, mod_data.buflen);

		//--<2>--获得可用的bh
		bh = fsg->next_buffhd_to_fill;		
		if (bh == NULL) {
			DMSG_PANIC("bh == NULL\n");
			return -1;
		}
		while (bh->state != BUF_STATE_EMPTY) {
			ret = sleep_thread(fsg);
			if (ret != 0){
				fsg->phase_error = 1;
				return ret;
			}
		}

		//--<3>--本次传输长度为0，就发送零包
		if (this_len <= 0) {
			USB_OS_ENTER_CRITICAL(bh->bh_lock);
			bh->inreq->length = 0;
			bh->state = BUF_STATE_FULL;
			USB_OS_CPU_SR_Restore(bh->bh_lock);

			fsg->phase_error = 1;

			break;
		}

		//--<4>--从updata处获得数据
		actual_len = llp_read(bh->buf, offset_len, this_len, (u32 *)&update_cmd->data_len);
		if(actual_len == 0){
			DMSG_PANIC("ERR: do_update_read: update_read failed\n");
		}else if(actual_len < this_len){
			DMSG_PANIC("ERR: do_update_read: want_read=%d, real_read=%d\n", this_len, actual_len);
		}

		//--<5>--处理本次的数据长度
		left_len 				-= actual_len;
		offset_len 				+= actual_len;
		fsg->residue 			-= actual_len;
		fsg->usb_amount_left	-= actual_len;
		bh->inreq->length 		= actual_len;

		USB_OS_ENTER_CRITICAL(bh->bh_lock);
		bh->state = BUF_STATE_FULL;
		USB_OS_CPU_SR_Restore(bh->bh_lock);

		//--<6>--读到的数据少于要求的数据
		if (actual_len < this_len) {
			//DMSG_PANIC("ERR: do_update_read: want_read=%d, real_read=%d\n", this_len, actual_len);

			break;
		}

		//--<7>--所有数据读完了, 最后一笔数据给finish_reply做
		if(left_len == 0){
			break;
		}

		//--<8>--等待UDC把数据做完
		bh->inreq->zero = 0;
		start_transfer(fsg, fsg->bulk_in, bh->inreq,
					   &bh->inreq_busy, &bh->state);
		fsg->next_buffhd_to_fill = bh->next;
	}

	return -EIO;
}

/*
*********************************************************************
*                     do_update_write
*
* Description:
*    处理update写命令
*
* Parameters:
*    fsg  :  usb 设备驱动
*
* Return value:
*    返回成功或失败
*
* note:
*    无
*
*********************************************************************
*/
static int do_update_write(struct msc_slave_dev *fsg)
{
	struct fsg_buffhd  *bh = NULL;
	u32  this_len = 0;               //本次待传输的长度
	u32  actual_len = 0;             //本次实际传输的长度
	int	 get_some_more = 0;          //是否还有数据要接收
	u32  amount_left_to_req = 0;     //req 剩余的长度
	u32  amount_left_to_write = 0;   //write 剩余的长度
	u32  offset_len = 0;   //本次数据操作在update_req_buff中的偏移长度

	u32  ret = 0;

	update_command_t  *update_cmd = (update_command_t  *)fsg->cmnd;


	get_some_more = 1;
	//fsg->data_size_from_cmnd = update_cmd->data_len;
	//fsg->residue = update_cmd->data_len;
	amount_left_to_req = update_cmd->data_len;
	amount_left_to_write = update_cmd->data_len;
	while(amount_left_to_write > 0){
		//--<1>--接收USB数据
		bh = fsg->next_buffhd_to_fill;
		if (bh == NULL) {
			DMSG_PANIC("bh == NULL\n");
			return -1;
		}
		if (bh->state == BUF_STATE_EMPTY && get_some_more){
			//--<1-1>--获得本次传输的长度
			this_len = USB_MIN(amount_left_to_req, mod_data.buflen);

			if (this_len == 0) {
				get_some_more = 0;

				continue;
			}

			//--<1-2>--计算剩余USB接收长度
			fsg->usb_amount_left -= this_len;
			amount_left_to_req -= this_len;
			if (amount_left_to_req == 0){
				get_some_more = 0;
			}

			bh->bulk_out_intended_length = this_len;
			bh->outreq->length = this_len;

			//--<1-3>--从UDC处获得数据
			start_transfer(fsg, fsg->bulk_out, bh->outreq,
					&bh->outreq_busy, &bh->state);
			fsg->next_buffhd_to_fill = bh->next;
			continue;
		}

		//--<2>--向update写数据
		bh = fsg->next_buffhd_to_drain;
		if (bh->state == BUF_STATE_EMPTY && !get_some_more){
			break;
		}

		if (bh->state == BUF_STATE_FULL) {
			USB_OS_ENTER_CRITICAL(bh->bh_lock);
			fsg->next_buffhd_to_drain = bh->next;
			bh->state = BUF_STATE_EMPTY;
			USB_OS_CPU_SR_Restore(bh->bh_lock);

			//--<2-1>--执行结果异常，就退出，不向update写数据
			if (bh->outreq->status != 0) {
				break;
			}

			//--<2-2>--获得本次写的数据长度,并且向update写数据
			this_len = bh->outreq->actual;
			actual_len = llp_write(bh->buf, offset_len, this_len, (u32 *)&update_cmd->data_len);
			if(actual_len == 0){
				DMSG_PANIC("ERR: domain_write actual_len is zero\n");
			}else if(actual_len < this_len){
				DMSG_PANIC("ERR: do_update_write: want %d, but real write %d\n", this_len, actual_len);
			}

			//--<2-3>--计算剩余写的长度
			amount_left_to_write -= actual_len;
			offset_len += actual_len;
			fsg->residue -= actual_len;

			//--<2-4>--写数据错误就退出
			if(actual_len < this_len){
				//DMSG_PANIC("ERR: do_update_write: want %d, but real write %d\n", this_len, actual_len);
				break;
			}

			//--<2-5>--实际从USB处接收的数据小于期望长度，就认为接收到了短包
			if (bh->outreq->actual != bh->outreq->length) {
				fsg->short_packet_received = 1;
				break;
			}
			continue;
		}

		//--<3>--如果USB数据没有接收完，就等待
		if ((ret = sleep_thread(fsg)) != 0){
			return ret;
		}
	}

	return -EIO;
}

/*
*********************************************************************
*                     do_update
*
* Description:
*    处理update命令
*
* Parameters:
*    fsg  :  usb 设备驱动
*
* Return value:
*    返回成功或失败
*
* note:
*    无
*
*********************************************************************
*/
static int do_update(struct msc_slave_dev *fsg)
{
	update_command_t  *update_cmd = (update_command_t  *)fsg->cmnd;
	s32  ret = 0;

	switch(update_cmd->sub_cmd){
		case USBD_UPDATE_READ:
			ret = do_update_read(fsg);
		break;

		case USBD_UPDATE_WRITE:
			ret = do_update_write(fsg);
		break;

		default:
			DMSG_PANIC("ERR: do_update: sun cmd(%x) invalid\n", update_cmd->sub_cmd);

			ret = -1;
	}


	return ret;
}
#endif

static int halt_bulk_in_endpoint(struct msc_slave_dev *fsg)
{
	int	rc;

	rc = fsg_set_halt(fsg, fsg->bulk_in);
	if (rc != 0){
		DMSG_PANIC("PANIC : halt bulk in ep fail,maybe need retry,now not support!\n");
	}
	return rc;
}

/*
*********************************************************************
*   零包处理
*
*********************************************************************
*/
static int pad_with_zeros(struct msc_slave_dev *fsg)
{
	struct fsg_buffhd	*bh = fsg->next_buffhd_to_fill;
	u32	nkeep = 0;
	u32	nsend;
	int	rc;
	
	if (bh == NULL) {
		DMSG_PANIC("bh == NULL\n");
		return -1;
	}
	nkeep = bh->inreq->length;

	DMSG_INFO("info: pad_with_zeros\n");

	USB_OS_ENTER_CRITICAL(bh->bh_lock);
	bh->state = BUF_STATE_EMPTY;		// For the first iteration
	USB_OS_CPU_SR_Restore(bh->bh_lock);

	fsg->usb_amount_left = nkeep + fsg->residue;
	while (fsg->usb_amount_left > 0) {
		if (bh == NULL) {
			DMSG_PANIC("bh == NULL\n");
			return -1;
		}
		while (bh->state != BUF_STATE_EMPTY) {
			if ((rc = sleep_thread(fsg)) != 0)
				return rc;
		}

		nsend = USB_MIN(fsg->usb_amount_left, (u32) mod_data.buflen);
		USB_OS_MEMSET(bh->buf + nkeep, 0, nsend - nkeep);
		bh->inreq->length = nsend;
		bh->inreq->zero = 0;

		start_transfer(fsg, fsg->bulk_in, bh->inreq,
				&bh->inreq_busy, &bh->state);

		bh = fsg->next_buffhd_to_fill = bh->next;
		fsg->usb_amount_left -= nsend;
		fsg->residue		 -= nsend;
		nkeep 				 = 0;
	}

	return 0;
}

/*
*********************************************************************
*   丢弃无效的数据
*
*********************************************************************
*/
static int throw_away_data(struct msc_slave_dev *fsg)
{
	struct fsg_buffhd	*bh;
	u32			amount;
	int			rc;

	while ((bh = fsg->next_buffhd_to_drain)->state != BUF_STATE_EMPTY ||
			fsg->usb_amount_left > 0) {

		DMSG_TEST("throw_away_data: fsg->usb_amount_left = %d, fsg->cmnd_size = %d, fsg->cbbuf_cmnd_size = %d\n",
						  fsg->usb_amount_left, fsg->cmnd_size, fsg->cbbuf_cmnd_size);
		DMSG_TEST("throw_away_data: fsg->data_size = %d, fsg->data_size_from_cmnd = %d, fsg->residue = %d\n", fsg->data_size, fsg->data_size_from_cmnd, fsg->residue);
		DMSG_TEST("throw_away_data: fsg->state = %d, fsg->short_packet_received = %d\n", fsg->state, fsg->short_packet_received);

		/* Throw away the data in a filled buffer */
		if (bh->state == BUF_STATE_FULL){
			USB_OS_ENTER_CRITICAL(bh->bh_lock);
			bh->state = BUF_STATE_EMPTY;
			USB_OS_CPU_SR_Restore(bh->bh_lock);

			fsg->next_buffhd_to_drain = bh->next;

			/* A short packet or an error ends everything */
			if (bh->outreq->actual != bh->outreq->length || bh->outreq->status != 0) {
				DMSG_PANIC("ERR: throw_away_data: req done error. actual = %d, length = %d, status = %d\n",
						   bh->outreq->actual, bh->outreq->length, bh->outreq->status);
				raise_exception(fsg, FSG_STATE_ABORT_BULK_OUT);
				return -EINTR;
			}

			if (fsg->usb_amount_left == 0 && fsg->residue != 0) {
				DMSG_PANIC("ERR: throw_away_data: data not done. usb_amount_left = %d, residue = %d\n", fsg->usb_amount_left, fsg->residue);
				raise_exception(fsg, FSG_STATE_ABORT_BULK_OUT);
				return -EINTR;
			}

			continue;
		}

		/* Try to submit another request if we need one */
		bh = fsg->next_buffhd_to_fill;
		if (bh == NULL) {
			DMSG_PANIC("bh == NULL\n");
			return -1;
		}
		if (bh->state == BUF_STATE_EMPTY && fsg->usb_amount_left > 0) {
			amount = USB_MIN(fsg->usb_amount_left, (u32) mod_data.buflen);

			/* amount is always divisible by 512, hence by
			 * the bulk-out maxpacket size */
			bh->outreq->length = bh->bulk_out_intended_length = amount;

			DMSG_TEST("throw_away_data: length = %d\n", bh->outreq->length);

			start_transfer(fsg, fsg->bulk_out, bh->outreq, &bh->outreq_busy, &bh->state);

			fsg->next_buffhd_to_fill = bh->next;
			fsg->usb_amount_left -= amount;
			fsg->residue		 -= amount;

			continue;
		}

		/* Otherwise wait for something to happen */
		if ((rc = sleep_thread(fsg)) != 0)
			return rc;
	}

	return 0;
}

/*
**************************************************************
*                                  finish_reply
*
*描述:
*      scsi命令后处理
*
*参数:
*         fsg                  : usb 设备
*
*返回值:
*         0   : 成功
*         !0 : 失败
*
*说明
*
*
**************************************************************
*/
static int finish_reply(struct msc_slave_dev *fsg)
{
	struct fsg_buffhd	*bh = fsg->next_buffhd_to_fill;
	int  rc = 0;

	if (bh == NULL) {
		DMSG_PANIC("bh == NULL\n");
		return -1;
	}

	switch (fsg->data_dir) {
	case DATA_DIR_NONE:
	break;			// Nothing to send

	/* If we don't know whether the host wants to read or write,
	 * this must be CB or CBI with an unknown command.  We mustn't
	 * try to send or receive any data.  So stall both bulk pipes
	 * if we can and wait for a reset. */
	case DATA_DIR_UNKNOWN:
		//没有指明传输方向，而且允许stal，就halt ep
		if (mod_data.can_stall) {
			fsg_set_halt(fsg, fsg->bulk_out);
			rc = halt_bulk_in_endpoint(fsg);
		}
	break;

	/* All but the last buffer of data must have already been sent */
	//发送最后一个包
	case DATA_DIR_TO_HOST:
		if (fsg->data_size == 0){ //cbw要求传输的长度
			;		// Nothing to send
		}else if (fsg->residue == 0) {
		//最后一个包在这里发的
		/* If there's no residue, simply send the last buffer */
			bh->inreq->zero = 0;
			start_transfer(fsg, fsg->bulk_in, bh->inreq,
					&bh->inreq_busy, &bh->state);
			fsg->next_buffhd_to_fill = bh->next;
		}else {
		/* For Bulk-only, if we're allowed to stall then send the
		 * short packet and halt the bulk-in endpoint.  If we can't
		 * stall, pad out the remaining data with 0's. */
			if (mod_data.can_stall) {
				bh->inreq->zero = 1;
				start_transfer(fsg, fsg->bulk_in, bh->inreq,
						&bh->inreq_busy, &bh->state);
				fsg->next_buffhd_to_fill = bh->next;
				rc = halt_bulk_in_endpoint(fsg);
			} else{
				rc = pad_with_zeros(fsg);
			}
		}
	break;

	/* We have processed all we want from the data the host has sent.
	 * There may still be outstanding bulk-out requests. */
	case DATA_DIR_FROM_HOST:
		if (fsg->residue == 0){
			;		// Nothing to receive
		/* Did the host stop sending unexpectedly early? */
		}else if (fsg->short_packet_received) {
			raise_exception(fsg, FSG_STATE_ABORT_BULK_OUT);
			rc = -EINTR;
		}else{
			/* host发送过来的数据没有全部收完, 并且ep没有stall,
			   就把剩余数据收回来丢掉, 在csw阶段告诉host错误 */
			rc = throw_away_data(fsg);
		}
		break;
	}

	return rc;
}

/*
*********************************************************************
*                     send_status
*
* Description:
*    发送状态
*
* Parameters:
*    fsg  :  usb 设备驱动
*
* Return value:
*    0   : 成功
*    !0  : 失败
*
* note:
*    无
*
*********************************************************************
*/
static int send_status(struct msc_slave_dev *fsg)
{
	struct lun		*curlun = fsg->curlun;
	struct fsg_buffhd	*bh;
	int	 rc;
	u8	 status = USB_STATUS_PASS;
	u32  sd;    //sense data

	/* 使用buffer之前没有必要检测invalid, 及时出现invalid
	   sense_data也可以把这次出错汇报给主机 */
	bh = fsg->next_buffhd_to_fill;
	if (bh == NULL) {
		DMSG_PANIC("bh == NULL\n");
		return -1;
	}
	while (bh->state != BUF_STATE_EMPTY) {
		if(bh->invalid){
			DMSG_PANIC("ERR: send CSW, buffer is not invalid\n");
			raise_exception(fsg, FSG_STATE_HALFBUTTOM);
			return -1;
		}

		if ((rc = sleep_thread(fsg)) != 0){
			return rc;
		}
	}

	//sense data
	if (curlun) {
		sd = curlun->sense_data;
	}else if (fsg->bad_lun_okay)
		sd = SS_NO_SENSE;
	else
		sd = SS_LOGICAL_UNIT_NOT_SUPPORTED;

	//根据dev 的状态和sense data ，来判断命令的执行结果
	if (fsg->phase_error) {
		status = USB_STATUS_PHASE_ERROR;
		sd = SS_INVALID_COMMAND;
	} else if (sd != SS_NO_SENSE){
		status = USB_STATUS_FAIL;
	}

	//如果bulk_only,  bulk 命令状态封包处理
	if (transport_is_bbb()) {
		struct bulk_cs_wrap	*csw = (struct bulk_cs_wrap *) bh->buf;

		/* Store and send the Bulk-only CSW */
		csw->Signature = (USB_BULK_CS_SIG);
		csw->Tag = fsg->tag;
		csw->Residue = (fsg->residue);
		csw->Status = status;

		bh->inreq->length = USB_BULK_CS_WRAP_LEN; //CSW 的长度为13
		bh->inreq->zero = 0;  //状态阶段，无数据

		start_transfer(fsg, fsg->bulk_in, bh->inreq,
				&bh->inreq_busy, &bh->state);
	} else {
		DMSG_PANIC("PANIC : send status : transport not support now!");
	}

	fsg->next_buffhd_to_fill = bh->next;

	return 0;
}

/*
**************************************************************
*                                  check_command
*
*描述:
*    检查命令的合法性，检查数据长度和方向是否符合规定
*
*参数:
*    fsg           : usb 设备
*    cmnd_size     : 命令长度
*    data_dir      : 数据传输方向
*    mask          :
*    needs_medium  :
*    name          : 命令名称
*
*返回值:
*    0   : 成功
*    !0  : 失败
*
*说明
*
**************************************************************
*/
static int check_command(struct msc_slave_dev *fsg, int cmnd_size,
		enum data_direction data_dir, unsigned int mask,
		int needs_medium, const char *name)
{
	int  i;
	int  lun = fsg->cmnd[1] >> 5;
	struct lun  *curlun;

	DMSG_DEDUG("ck: (%x,%x,%x)\n", fsg->cmnd[0], get_be32(&fsg->cmnd[2]), get_be16(&fsg->cmnd[7]));

	//--<1>--check 协议
	if (protocol_is_scsi()){
		if (fsg->cmnd[0] == SC_INQUIRY){
			//windowns中格式前后，SC_INQUIRY命令格式不一样
			cmnd_size = fsg->cmnd_size;
		}
	}else if (mod_data.protocol_type == USB_SC_RBC) {
		if (fsg->cmnd_size == 12){
			cmnd_size = 12;
		}
	} else{
		cmnd_size = 12;
	}

	//--<2>--check data direction and size
	if (fsg->data_size_from_cmnd == 0)
		data_dir = DATA_DIR_NONE;
	if (fsg->data_dir == DATA_DIR_UNKNOWN) {	// CB or CBI
		fsg->data_dir = data_dir;
		fsg->data_size = fsg->data_size_from_cmnd;
	} else {	// Bulk-only
		if (fsg->data_size < fsg->data_size_from_cmnd) {
			fsg->data_size_from_cmnd = fsg->data_size;
			fsg->phase_error = 1;
		}
	}

	fsg->residue = fsg->usb_amount_left = fsg->data_size;

	/* Conflicting data directions is a phase error */
	if (fsg->data_dir != data_dir && fsg->data_size_from_cmnd > 0) {
		fsg->phase_error = 1;
		DMSG_PANIC("PANIC : check_command() : dir error\n");
		return -EINVAL;
	}

	/* Verify the length of the command itself */
	if (cmnd_size != fsg->cmnd_size) {
		/* Special case workaround: MS-Windows issues REQUEST SENSE
		 * with cbw->Length == 12 (it should be 6). */
		if (fsg->cmnd[0] == SC_REQUEST_SENSE && fsg->cmnd_size == 12)
			cmnd_size = fsg->cmnd_size;
		else {
			fsg->phase_error = 1;
			DMSG_PANIC("PANIC : check_command() : cmd len\n");
			DMSG_PANIC("cmnd_size = %x, fsg->cmnd_size = %x\n", cmnd_size, fsg->cmnd_size);
			return -EINVAL;
		}
	}

	//--<3>--check lun
	if (transport_is_bbb()) {

	} else{
		fsg->lun = lun;		// Use LUN from the command
	}

	/* Check the LUN */
	if ((int )(fsg->lun) >= 0 && fsg->lun < fsg->nluns) {
		fsg->curlun = curlun = &fsg->luns[fsg->lun];
		if (fsg->cmnd[0] != SC_REQUEST_SENSE) {
			curlun->sense_data = SS_NO_SENSE;
			curlun->sense_data_info = 0;
		}
	} else {
		fsg->curlun = curlun = NULL;
		fsg->bad_lun_okay = 0;

		/* INQUIRY and REQUEST SENSE commands are explicitly allowed
		 * to use unsupported LUNs; all others may not. */
		if (fsg->cmnd[0] != SC_INQUIRY &&
			fsg->cmnd[0] != SC_REQUEST_SENSE) {

			DMSG_PANIC("PANIC : check_command() : unsupported LUN %d\n", fsg->lun);
			return -EINVAL;
		}
	}

	//--<3-1>--check lun sense data
	if (curlun && curlun->unit_attention_data != SS_NO_SENSE
		&& fsg->cmnd[0] != SC_INQUIRY
		&& fsg->cmnd[0] != SC_REQUEST_SENSE) {
		curlun->sense_data =SS_NO_SENSE ;
		curlun->unit_attention_data = SS_NO_SENSE;
		//do_interface以后unit_attention_data会被改为SS_RESET_OCCURRED
		//除了SC_INQUIRY和SC_REQUEST_SENSE命令，其他命令执行前都
		//应该清除unit_attention_data

		//return -EINVAL;
	}

	//--<3-2>--去掉lun 号，check cmnd 的其它位
	//vista的inquiry中fsg->cmnd[1]中的bit0被置成了0，因此这里
	//把inquiry 过滤掉
	fsg->cmnd[1] &= 0x1f;			// Mask away the LUN
#if 0
	for (i = 1; i < cmnd_size; ++i) {
		if (fsg->cmnd[i] && !(mask & (1 << i))) {
			if (curlun)
				curlun->sense_data = SS_INVALID_FIELD_IN_CDB;
			DMSG_PANIC("PANIC : check_command() : mask error\n");
			DMSG_PANIC("fsg->cmnd[%d]=%x, mask=%d\n", i, fsg->cmnd[i], mask);
			return -EINVAL;
		}
	}
#else
	for (i = 1; i < cmnd_size; ++i) {
		if(fsg->cmnd[0] != SC_INQUIRY && curlun){
			if (fsg->cmnd[i] && !(mask & (1 << i))) {
				if (curlun){
					curlun->sense_data = SS_INVALID_FIELD_IN_CDB;
				}

				DMSG_PANIC("PANIC : check_command() : mask error\n");
				DMSG_PANIC("fsg->cmnd[%d]=%x, mask=%d\n", i, fsg->cmnd[i], mask);
				return -EINVAL;
			}
		}
	}
#endif

	//check 介质是否存在
	if (curlun && needs_medium && (!backing_file_is_open(curlun) 
#ifdef	USBD_VIRTUAL_ONE_DISK_LUN		
		&& eLIBs_strcmp(curlun->name, USBD_VIRTUAL_DISK_NAME) != 0
#endif		
		)) {
		curlun->sense_data = SS_MEDIUM_NOT_PRESENT;
		//u盘弹出后，curlun==NULL，但是USB继续工作，因此直接返回

		//return -EINVAL;
	}
	if(curlun && is_media_change && (((curlun_back.filp != NULL) && (curlun_back.filp == curlun->filp)) 
#ifdef	USBD_VIRTUAL_ONE_DISK_LUN		
		|| eLIBs_strcmp(curlun->name, USBD_VIRTUAL_DISK_NAME) == 0
#endif		
		)){
		
		is_media_change    = 0;
		curlun->sense_data = SS_NOT_READY_TO_READY_TRANSITION;
		DMSG_INFO("is_media_change = %d, sense_data = 0x%x\n", is_media_change, curlun->sense_data);
	}

	return 0;
}

/*
*********************************************************************
*                     do_scsi_command
*
* Description:
*    响应scsi 命令。
*
* Parameters:
*    fsg         :  usb 设备驱动
*
* Return value:
*
*
* note:
*    无
*
*********************************************************************
*/
static int do_scsi_command(struct msc_slave_dev *fsg)
{
	struct fsg_buffhd	*bh;
	int			rc;
	int			reply = -EINVAL;  //命令返回的数据长度
	int			i;
	static char		unknown[16] = "unknown cmd";

	/* Wait for the next buffer to become available for data or status */
	bh = fsg->next_buffhd_to_drain = fsg->next_buffhd_to_fill;
	if (bh == NULL) {
		DMSG_PANIC("bh == NULL\n");
		return -1;
	}
	while (bh->state != BUF_STATE_EMPTY) {
		if ((rc = sleep_thread(fsg)) != 0){
			return rc;
		}
	}
	fsg->phase_error = 0;
	fsg->short_packet_received = 0;

	if((fsg->cmnd[0] == SC_READ_6) || (fsg->cmnd[0] == SC_READ_10)
		|| (fsg->cmnd[0] == SC_READ_12) || (fsg->cmnd[0] == SC_VERIFY)){
		set_udisk_status(UDISK_STATUS_READ);
	}else if((fsg->cmnd[0] == SC_WRITE_6) || (fsg->cmnd[0] == SC_WRITE_10)
			 || (fsg->cmnd[0] == SC_WRITE_12)){
		set_udisk_status(UDISK_STATUS_WRITE);
	}else{
		set_udisk_status(UDISK_STATUS_CONNECT);
	}

	//Gong_160919
	if( bh->inreq == NULL )
	{
		//__log("bh->inreq == NULL\n");
		return -1;
	}
	//响应命令请求
	switch (fsg->cmnd[0]) {
		case SC_READ_6:
			fsg->data_size_from_cmnd = fsg->cmnd[4];  //数据长度
			if ((reply = check_command(fsg, 6, DATA_DIR_TO_HOST,
					(7<<1) | (1<<4), 1,
					"READ(6)")) == 0){
				reply = do_read(fsg);
			}
		break;

		case SC_READ_10:
			fsg->data_size_from_cmnd = get_be16(&fsg->cmnd[7]);
			if ((reply = check_command(fsg, 10, DATA_DIR_TO_HOST,
				(1<<1) | (0xf<<2) | (3<<7), 1, "READ(10)")) == 0){
				reply = do_read(fsg);
			}
		break;

		case SC_READ_12:
			fsg->data_size_from_cmnd = get_be32(&fsg->cmnd[6]);
			if ((reply = check_command(fsg, 12, DATA_DIR_TO_HOST,
					(1<<1) | (0xf<<2) | (0xf<<6), 1,
					"READ(12)")) == 0){
				reply = do_read(fsg);
			}
		break;

		case SC_WRITE_6:
			i = fsg->cmnd[4];
			fsg->data_size_from_cmnd = (i == 0 ? 256 : i);
			if ((reply = check_command(fsg, 6, DATA_DIR_FROM_HOST,
					(7<<1) | (1<<4), 1,
					"WRITE(6)")) == 0)
				reply = do_write(fsg);
		break;

		case SC_WRITE_10:
			fsg->data_size_from_cmnd = get_be16(&fsg->cmnd[7]);
			if ((reply = check_command(fsg, 10, DATA_DIR_FROM_HOST,
					(1<<1) | (0xf<<2) | (3<<7), 1,
					"WRITE(10)")) == 0)
				reply = do_write(fsg);
		break;

		case SC_WRITE_12:
			fsg->data_size_from_cmnd = get_be32(&fsg->cmnd[6]);
			if ((reply = check_command(fsg, 12, DATA_DIR_FROM_HOST,
					(1<<1) | (0xf<<2) | (0xf<<6), 1,
					"WRITE(12)")) == 0)
				reply = do_write(fsg);
		break;

		case SC_INQUIRY:
			fsg->data_size_from_cmnd = fsg->cmnd[4];
			if ((reply = check_command(fsg, 6, DATA_DIR_TO_HOST,
					(1<<4), 0,
					"INQUIRY")) == 0){
				reply = do_inquiry(fsg, bh);
			}else{
				DMSG_PANIC("PANIC : INQUIRY : not pass check_command ,ret = %d\n",reply);
			}
		break;

		case SC_MODE_SELECT_6:
			fsg->data_size_from_cmnd = fsg->cmnd[4];
			if ((reply = check_command(fsg, 6, DATA_DIR_FROM_HOST,
					(1<<1) | (1<<4), 0,
					"MODE SELECT(6)")) == 0)
				reply = do_mode_select(fsg, bh);
		break;

		case SC_MODE_SELECT_10:
			fsg->data_size_from_cmnd = get_be16(&fsg->cmnd[7]);
			if ((reply = check_command(fsg, 10, DATA_DIR_FROM_HOST,
					(1<<1) | (3<<7), 0,
					"MODE SELECT(10)")) == 0)
				reply = do_mode_select(fsg, bh);
		break;

		case SC_MODE_SENSE_6:
			fsg->data_size_from_cmnd = fsg->cmnd[4];
			if ((reply = check_command(fsg, 6, DATA_DIR_TO_HOST,
					(1<<1) | (1<<2) | (1<<4), 0,
					"MODE SENSE(6)")) == 0){
				reply = do_mode_sense(fsg, bh);
			}else{
				DMSG_PANIC("PANIC : MODE_SENSE : not pass check_command ,ret = %d\n",reply);
			}
		break;

		case SC_MODE_SENSE_10:
			fsg->data_size_from_cmnd = get_be16(&fsg->cmnd[7]);
			if ((reply = check_command(fsg, 10, DATA_DIR_TO_HOST,
					(1<<1) | (1<<2) | (3<<7), 0,
					"MODE SENSE(10)")) == 0)
				reply = do_mode_sense(fsg, bh);
			break;

		case SC_PREVENT_ALLOW_MEDIUM_REMOVAL:
			fsg->data_size_from_cmnd = 0;
			if ((reply = check_command(fsg, 6, DATA_DIR_NONE,
					(1<<4), 0,
					"PREVENT-ALLOW MEDIUM REMOVAL")) == 0)
				reply = do_prevent_allow(fsg);
		break;

		case SC_READ_CAPACITY:
			fsg->data_size_from_cmnd = 8;

			if ((reply = check_command(fsg, 10, DATA_DIR_TO_HOST,
					(0xf<<2) | (1<<8), 1,"READ CAPACITY")) == 0){
					reply = do_read_capacity(fsg, bh);
			}
		break;

		case SC_READ_FORMAT_CAPACITIES:
			fsg->data_size_from_cmnd = get_be16(&fsg->cmnd[7]);
			if ((reply = check_command(fsg, 10, DATA_DIR_TO_HOST,
					(3<<7), 1,"READ FORMAT CAPACITIES")) == 0){
					reply = do_read_format_capacities(fsg, bh);
			}else{
				int i = 0;
				DMSG_PANIC("PANIC : READ FORMAT CAPACITIES : not pass check_command ,ret = %d\n",reply);
				i = 0;
				while(i < 12){
					DMSG_PANIC("%x    %x    %x    %x\n",fsg->cmnd[i + 0],fsg->cmnd[i + 1],fsg->cmnd[i + 2],fsg->cmnd[i + 3]);
					i += 4;
				};
			}
		break;

		case SC_REQUEST_SENSE:
			fsg->data_size_from_cmnd = fsg->cmnd[4];
			if ((reply = check_command(fsg, 6, DATA_DIR_TO_HOST,
					(1<<4), 0,
					"REQUEST SENSE")) == 0)
				reply = do_request_sense(fsg, bh);
		break;

		case SC_START_STOP_UNIT:
			fsg->data_size_from_cmnd = 0;
			if ((reply = check_command(fsg, 6, DATA_DIR_NONE,
					(1<<1) | (1<<4), 0,
					"START-STOP UNIT")) == 0)
				reply = do_start_stop(fsg);
		break;

		case SC_SYNCHRONIZE_CACHE:
			fsg->data_size_from_cmnd = 0;
			if ((reply = check_command(fsg, 10, DATA_DIR_NONE,
					(0xf<<2) | (3<<7), 1,
					"SYNCHRONIZE CACHE")) == 0)
				/*
				*******************************
				* 目前不支持
				*******************************
				*/
		break;

		case SC_TEST_UNIT_READY:
			fsg->data_size_from_cmnd = 0;
			reply = check_command(fsg, 6, DATA_DIR_NONE,
					0, 1,
					"TEST UNIT READY");

		break;

		/* Although optional, this command is used by MS-Windows.  We
		 * support a minimal version: BytChk must be 0. */
		case SC_VERIFY:
			fsg->data_size_from_cmnd = 0;
			if ((reply = check_command(fsg, 10, DATA_DIR_NONE,
					(1<<1) | (0xf<<2) | (3<<7), 1,
					"VERIFY")) == 0)
					reply = do_verify(fsg);
					reply = 0;
		break;

#ifdef    USBD_UPDATE_MODE
		case SC_UPDATE:
			//--<1>--update第一次开始时，通知u盘的其他使用者，加载update_session

			if(update_first_run){
				update_first_run = 0;

				//--<1-1>--通知u盘的其他使用者，U盘已经不允许使用

				//--<1-2>--卸载分区
				close_all_backing_files(fsg);

				/*
				//--<1-3>--加载update模块
				reply = session_init();
				if(reply != 0){
					break;
				}
				*/
			}


			//--<2>--检查update命令,执行命令
			fsg->data_size_from_cmnd = 0;
			if((reply = check_update_cmd(fsg)) == 0){
				reply = do_update(fsg);
			}
		break;
#endif

		/* Some mandatory commands that we recognize but don't implement.
		 * They don't mean much in this setting.  It's left as an exercise
		 * for anyone interested to implement RESERVE and RELEASE in terms
		 * of Posix locks. */
		case SC_FORMAT_UNIT:
		case SC_RELEASE:
		case SC_RESERVE:
		case SC_SEND_DIAGNOSTIC:
			// Fall through

		default:
			fsg->data_size_from_cmnd = 0;
			if ((reply = check_command(fsg, fsg->cmnd_size,
					DATA_DIR_UNKNOWN, 0xff, 0, unknown)) == 0) {
				fsg->curlun->sense_data = SS_INVALID_COMMAND;
				reply = -EINVAL;
			}
		break;
	}

	if(reply == -ECONNRESET){
		DMSG_PANIC("ERR: reset during do scsi command\n");
		raise_exception(fsg, FSG_STATE_HALFBUTTOM);
		return -1;
	}

	/* Set up the single reply buffer for finish_reply() */
	//判断cmd 执行的结果
	if (reply == -EINVAL)
		reply = 0;		// Error reply length
	if (reply >= 0 && fsg->data_dir == DATA_DIR_TO_HOST) {
		reply = USB_MIN((u32) reply, fsg->data_size_from_cmnd);

		USB_OS_ENTER_CRITICAL(bh->bh_lock);
		bh->inreq->length = reply;
		bh->state = BUF_STATE_FULL;
		USB_OS_CPU_SR_Restore(bh->bh_lock);

		fsg->residue -= reply;
	}	// Otherwise it's already set

	return 0;
}

/*
*********************************************************************
*   初始化ep
*
*********************************************************************
*/
static int enable_endpoint(struct msc_slave_dev *fsg, struct usb_ep *ep,
		const struct usb_endpoint_descriptor *d)
{
	int	rc;

	ep->driver_data = fsg;
	rc = usb_ep_enable(ep, d);
	if (rc){
		DMSG_PANIC("PANIC : can't enable %s, result %d\n", ep->name, rc);
	}
	return rc;
}

/*
*********************************************************************
*   初始化req
*
*********************************************************************
*/
static int alloc_request(struct msc_slave_dev *fsg, struct usb_ep *ep,
		struct usb_request **preq)
{
	*preq = usb_ep_alloc_request(ep, 0);
	if (*preq){
		return 0;
	}

	return -ENOMEM;
}


/*
*********************************************************************
*                     do_set_interface
*
* Description:
*    配置接口
*
* Parameters:
*    fsg         :  usb 设备驱动
*    altsetting  :  备用接口描述符编号
*
* Return value:
*
*
* note:
*    无
*
*********************************************************************
*/
static int do_set_interface(struct msc_slave_dev *fsg, int altsetting)
{
	int	rc = 0;
	int	i;
	const struct usb_endpoint_descriptor	*d;

reset:
	//interface reset，释放申请的request和禁能ep
	for (i = 0; i < NUM_BUFFERS; ++i) {
		struct fsg_buffhd *bh = &fsg->buffhds[i];

		if (bh->inreq) {
			usb_ep_free_request(fsg->bulk_in, bh->inreq);
			bh->inreq = NULL;
		}
		if (bh->outreq) {
			usb_ep_free_request(fsg->bulk_out, bh->outreq);
			bh->outreq = NULL;
		}
	}

	/* Disable the endpoints */
	if (fsg->bulk_in_enabled) {
		usb_ep_disable(fsg->bulk_in);
		fsg->bulk_in_enabled = 0;
	}
	if (fsg->bulk_out_enabled) {
		usb_ep_disable(fsg->bulk_out);
		fsg->bulk_out_enabled = 0;
	}

	//设置接口运行状态为非运行状态
	fsg->running = 0;
	if (altsetting < 0 || rc != 0)
		return rc;

	//ep使能，申请request
	d = ep_desc(fsg->gadget, &fs_bulk_in_desc, &hs_bulk_in_desc);
	if ((rc = enable_endpoint(fsg, fsg->bulk_in, d)) != 0){
		goto reset;
	}
	fsg->bulk_in_enabled = 1;

	d = ep_desc(fsg->gadget, &fs_bulk_out_desc, &hs_bulk_out_desc);
	if ((rc = enable_endpoint(fsg, fsg->bulk_out, d)) != 0){
		goto reset;
	}
	fsg->bulk_out_enabled = 1;
	fsg->bulk_out_maxpacket = le16_to_cpu(d->wMaxPacketSize);

	/* Allocate the requests */
	for (i = 0; i < NUM_BUFFERS; ++i) {
		struct fsg_buffhd	*bh = &fsg->buffhds[i];

		if ((rc = alloc_request(fsg, fsg->bulk_in, &bh->inreq)) != 0)
			goto reset;
		if ((rc = alloc_request(fsg, fsg->bulk_out, &bh->outreq)) != 0)
			goto reset;

		bh->inreq->buf = bh->buf;
		bh->inreq->dma = bh->dma;
		bh->inreq->context = bh;
		bh->inreq->complete = bulk_in_complete;

		bh->outreq->buf = bh->buf;
		bh->outreq->dma = bh->dma;
		bh->outreq->context = bh;
		bh->outreq->complete = bulk_out_complete;
	}

	//主线程工作在msc(CDW-DATA-CSW)状态阶段
	fsg->running = 1;
	for (i = 0; i < fsg->nluns; ++i){
		fsg->luns[i].unit_attention_data = SS_RESET_OCCURRED;
	}

	//主线程刚创建的时候去唤醒
	if(is_main_thread_sleep){
		wakeup_thread(fsg);   //对应msc_main_thread中的sleep_thread
	}

	return rc;
}

/*
*********************************************************************
*                     do_set_config
*
* Description:
*    set config
*
* Parameters:
*    fsg_        :  usb 设备驱动
*    new_config  :  命令信息，ctrl->wValue
*
* Return value:
*
*
* note:
*    无
*
*********************************************************************
*/
static int do_set_config(struct msc_slave_dev*fsg, u8 new_config)
{
	int	rc = 0;

	set_udisk_status(UDISK_STATUS_INSERT);

	//--<1>--Disable interface
	if (fsg->config != 0) {
		fsg->config = 0;
		rc = do_set_interface(fsg, -1);
	}

	//--<2>--Enable interface
	if (new_config != 0) {
		fsg->config = new_config;

		if ((rc = do_set_interface(fsg, 0)) != 0)
			fsg->config = 0;	// Reset on errors
	}

	set_udisk_status(UDISK_STATUS_CONNECT);

	DMSG_INFO("MSG: set configuration\n");

	return rc;
}

/*
*********************************************************************
*                     received_cbw
*
* Description:
*    获得CBW
*
* Parameters:
*    fsg_ :  usb 设备驱动
*    bh   :  存放CBW的缓冲区
*
* Return value:
*    0  :  成功
*    !0 :  失败
*
* note:
*    无
*
*********************************************************************
*/
static int received_cbw(struct msc_slave_dev *fsg, struct fsg_buffhd *bh)
{
	struct usb_request	*req = bh->outreq;
	struct bulk_cb_wrap	*cbw = (struct bulk_cb_wrap *) req->buf;

	/* Was this a real packet? */
	if (req->status || bh->invalid){
		DMSG_PANIC("received_cbw: cbw is invalid, req(%x), bh(%d)\n", req->status, bh->invalid);

		USB_OS_ENTER_CRITICAL(bh->bh_lock);
		bh->invalid = 0;
		USB_OS_CPU_SR_Restore(bh->bh_lock);

		return -EINVAL;
	}

	//--<2>--check cbw_len and cbw_Signature
	//cbw_len必须为31，cbw_Signature必须为0x43425355
	if (req->actual != USB_BULK_CB_WRAP_LEN
		|| cbw->Signature != (USB_BULK_CB_SIG)) {
			DMSG_PANIC("PANIC : invalid CBW: len = %u value =  0x%x\n",
					   req->actual,
					   (cbw->Signature));

		/* The Bulk-only spec says we MUST stall the bulk pipes!
		 * If we want to avoid stalls, set a flag so that we will
		 * clear the endpoint halts at the next reset. */
		if (!mod_data.can_stall){
			usb_atomic_set_bit(MSC_ATOMAIC_BITFLAGS_CLEAR_BULK_HALTS, &(fsg->atomic_bitflags));
		}

		//使bulk_out、bulk_in等ep halt
		fsg_set_halt(fsg, fsg->bulk_out);
		halt_bulk_in_endpoint(fsg);
		return -EINVAL;
	}

	//判断CBW 内容是否有意义
	//如果逻辑单元号不在设备所支持的范围内，数据传输方向
	//无效，命令长度不在规定范围内
	//就视为此CBW 内容无效
	if (cbw->Lun >= MAX_LUNS || cbw->Flags & ~USB_BULK_IN_FLAG ||
		cbw->Length < 6 || cbw->Length > MAX_COMMAND_SIZE) {

		DMSG_PANIC("PANIC : non-meaningful CBW: lun = %u, flags = 0x%x"
					"cmdlen %u\n", cbw->Lun, cbw->Flags, cbw->Length);

		/* We can do anything we want here, so let's stall the
		 * bulk pipes if we are allowed to. */
		if (mod_data.can_stall) {
			fsg_set_halt(fsg, fsg->bulk_out);
			halt_bulk_in_endpoint(fsg);
		}

		return -EINVAL;
	}

	/* Save the command for later */
	fsg->cmnd_size = cbw->Length;
	USB_OS_MEMCPY((void *)fsg->cmnd, (void *)cbw->CDB, fsg->cmnd_size);

	//--<5>--获得数据传输方向
	if (cbw->Flags & USB_BULK_IN_FLAG){
		fsg->data_dir = DATA_DIR_TO_HOST;
	}else{
		fsg->data_dir = DATA_DIR_FROM_HOST;
	}

	//--<6>--获得cbw中数据传输长度
	fsg->data_size = (cbw->DataTransferLength); //获得长度
	if (fsg->data_size == 0){
		fsg->data_dir = DATA_DIR_NONE;
	}

	fsg->lun = cbw->Lun;  //逻辑单元号
	fsg->tag = cbw->Tag;  //命令块标签

	return 0;
}

/*
*********************************************************************
*                     get_next_command
*
* Description:
*    获得下一个命令
*
* Parameters:
*    fsg_ :  usb 设备驱动
*
* Return value:
*    0  :  成功
*    !0 :  失败
*
* note:
*    无
*
*********************************************************************
*/
static int get_next_command(struct msc_slave_dev *fsg)
{
	struct fsg_buffhd *bh = NULL;
	int	rc = 0;

	__here__
	//目前只支持bulk_only
	if (transport_is_bbb()){
		bh = fsg->next_buffhd_to_fill;
		if (bh == NULL) {
			DMSG_PANIC("bh == NULL\n");
			return -1;
		}

		/* 如果buffer一进来就invalid, 会在received_cbw函数里面处理 */
		__here__
		while (bh->state != BUF_STATE_EMPTY){
			if ((rc = sleep_thread(fsg)) != 0){
				return rc;
			}
			__here__
			if(bh->invalid){
				DMSG_PANIC("ERR: get cbw 1, buffer is not invalid\n");
				raise_exception(fsg, FSG_STATE_HALFBUTTOM);
				return -1;
			}
		}
		__here__
		//设置准备接收的数据长度
		set_bulk_out_req_length(fsg, bh, USB_BULK_CB_WRAP_LEN);
		__here__
		//发送接收请求
		start_transfer(fsg, fsg->bulk_out, bh->outreq,
				&bh->outreq_busy, &bh->state);
		__here__
		//等到buffer被接收完毕，此时就可以获得comand
		while (bh->state != BUF_STATE_FULL){
			if(bh->invalid){
				DMSG_PANIC("ERR: get cbw 2, buffer is not invalid\n");
				raise_exception(fsg, FSG_STATE_HALFBUTTOM);
				return -1;
			}

			if ((rc = sleep_thread(fsg)) != 0){
				return rc;
			}
		}
		__here__
		//从buffer 中获得CBW
		rc = received_cbw(fsg, bh);
		__here__
		//get command 完毕以后，就设置buffer state 为BUF_STATE_EMPTY
		USB_OS_ENTER_CRITICAL(bh->bh_lock);
		bh->state = BUF_STATE_EMPTY;
		USB_OS_CPU_SR_Restore(bh->bh_lock);

		/* cbw是传输的开头, 无论解析cbw是否成功都可以清除bh->invalid */
		clear_msc_buffer_state(fsg);
	} else {		// USB_PR_CB or USB_PR_CBI
		DMSG_PANIC("PANIC : CB or CBI transport now support now\n");
		return -EOPNOTSUPP;
	}
	__here__
	return rc;
}

/*
*********************************************************************
*                     raise_exception
*
* Description:
*    记录例外，设置driver的状态
*
* Parameters:
*    fsg_      :  usb 设备驱动
*    new_state :  msc 的状态
*
* Return value:
*    无
*
* note:
*    无
*
*********************************************************************
*/
static void raise_exception(struct msc_slave_dev *fsg, enum fsg_state new_state)
{
	u32	lock = 0;

	//高级exception会覆盖低级的
	USB_OS_ENTER_CRITICAL(lock);
	if (fsg->state <= new_state) {
		fsg->exception_req_tag = fsg->ep0_req_tag;
		fsg->state = new_state;
		fsg->exception_happen_flag = 1;	//flag the exception
	}
	USB_OS_CPU_SR_Restore(lock);
}

/*
*********************************************************************
*                     handle_exception
*
* Description:
*    driver状态处理
*
* Parameters:
*    fsg_      :  usb 设备驱动
*    new_state :  msc 的状态
*
* Return value:
*    无
*
* note:
*    无
*
*********************************************************************
*/
static void handle_exception(struct msc_slave_dev *fsg)
{
	int i;
	struct fsg_buffhd *bh;
	enum fsg_state old_state;
	struct lun *curlun;
	unsigned int exception_req_tag;
	int rc;

	DMSG_INFO("INFO: exception happen, state = %x\n", fsg->state);

	//清除例外发生标志
	if(fsg->exception_happen_flag != 0){
		USB_OS_ENTER_CRITICAL(fsg->lock);
		fsg->exception_happen_flag = 0;
		USB_OS_CPU_SR_Restore(fsg->lock);
	}else{
		DMSG_PANIC("PANIC : enter exception_handle,but exception_happen_flag == 0\n");
	}

	/* Cancel all the pending transfers */
	for (i = 0; i < NUM_BUFFERS; ++i) {
		bh = &fsg->buffhds[i];
		if (bh->inreq_busy){
			usb_ep_dequeue(fsg->bulk_in, bh->inreq);
		}

		if (bh->outreq_busy){
			usb_ep_dequeue(fsg->bulk_out, bh->outreq);
		}
	}

	//Clear out the controller's fifos
	if (fsg->bulk_in_enabled){
		usb_ep_fifo_flush(fsg->bulk_in);
	}
	if (fsg->bulk_out_enabled){
		usb_ep_fifo_flush(fsg->bulk_out);
	}

	/* Reset the I/O buffer states and pointers, the SCSI
	 * state, and the exception.  Then invoke the handler. */
	USB_OS_ENTER_CRITICAL(fsg->lock);

	/* Reset the I/O buffer states and pointers */
	for (i = 0; i < NUM_BUFFERS; ++i) {
		bh = &fsg->buffhds[i];
		bh->state = BUF_STATE_EMPTY;
	}
	fsg->next_buffhd_to_fill = fsg->next_buffhd_to_drain = &fsg->buffhds[0];

	exception_req_tag = fsg->exception_req_tag;
	old_state = fsg->state;

	if (old_state == FSG_STATE_ABORT_BULK_OUT)
		fsg->state = FSG_STATE_STATUS_PHASE;
	else {
		for (i = 0; i < fsg->nluns; ++i) {
			curlun 							= &fsg->luns[i];
			curlun->prevent_medium_removal 	= 0;
			curlun->sense_data 				= SS_NO_SENSE;
			curlun->unit_attention_data 	= SS_NO_SENSE;
			curlun->sense_data_info 		= 0;
		}

		fsg->state = FSG_STATE_IDLE;
	}
	USB_OS_CPU_SR_Restore(fsg->lock);

	/* Carry out any extra actions required for the exception */
	switch (old_state) {
		default:
			DMSG_PANIC("ERR: unkown fsg state(%d1)\n", old_state);
		break;

		case FSG_STATE_HALFBUTTOM:
			DMSG_PANIC("ERR: something wrong is happen, must halfbuttom dispose\n");

			//清除所有buffer的状态
			clear_msc_buffer_state(fsg);

			USB_OS_ENTER_CRITICAL(fsg->lock);
			fsg->state = FSG_STATE_IDLE;
			USB_OS_CPU_SR_Restore(fsg->lock);
		break;

		case FSG_STATE_ABORT_BULK_OUT:
		//如果产生了异常bulk_out 中断，就向主机报告状态
			send_status(fsg);

			USB_OS_ENTER_CRITICAL(fsg->lock);
			if (fsg->state == FSG_STATE_STATUS_PHASE)
				fsg->state = FSG_STATE_IDLE;
			USB_OS_CPU_SR_Restore(fsg->lock);
		break;

		case FSG_STATE_RESET:
			//发生reset，就清fsg->atomic_bitflags 的BULK_HALTS，并且ep set_halt
			/* In case we were forced against our will to halt a
			 * bulk endpoint, clear the halt now.  (The SuperH UDC
			 * requires this.) */
			if (usb_atomic_test_and_clear_bit(MSC_ATOMAIC_BITFLAGS_CLEAR_BULK_HALTS,
					&fsg->atomic_bitflags)) {
				usb_ep_clear_halt(fsg->bulk_in);
				usb_ep_clear_halt(fsg->bulk_out);
			}

			if (transport_is_bbb()) {
				if (fsg->ep0_req_tag == exception_req_tag){
					ep0_queue(fsg);	// Complete the status stage
				}
			}
		break;

		case FSG_STATE_INTERFACE_CHANGE:
			rc = do_set_interface(fsg, 0);
			if (fsg->ep0_req_tag != exception_req_tag){
				break;
			}

			if (rc != 0){	//STALL on errors
				fsg_set_halt(fsg, fsg->ep0);
			}else{		    //Complete the status stage
				ep0_queue(fsg);
			}
		break;

		case FSG_STATE_CONFIG_CHANGE:

		break;

		case FSG_STATE_DISCONNECT:
			do_set_config(fsg, 0);		// Unconfigured state
		break;

		case FSG_STATE_EXIT:
		case FSG_STATE_TERMINATED:
			do_set_config(fsg, 0);			// Free resources
			USB_OS_ENTER_CRITICAL(fsg->lock);
			fsg->state = FSG_STATE_TERMINATED;	// Stop the thread
			USB_OS_CPU_SR_Restore(fsg->lock);
		break;
	}

	return;
}

//限制:	只能在thread环境中使用,isr中是禁止的
static int sleep_thread(struct msc_slave_dev *fsg)
{
	u8 	ret = 0;

	USB_OS_SemPend(fsg->thread_event, 0, &ret);
	if(ret != USB_OS_NO_ERR){
		DMSG_PANIC("PANIC : sleep_thread() : ret = %d\n",ret);
		return -1;
	}

	return (ret ? -EINTR : 0);
}

static void wakeup_thread(struct msc_slave_dev *fsg)
{
	OS_SEM_DATA sem_data;
	u8   ret = 0;

	//--<1>--获得信号量的计数
	ret = USB_OS_SemQuery(fsg->thread_event, &sem_data);
	if(ret != OS_NO_ERR){
		DMSG_PANIC("PANIC : wakeup_thread() : ret = %d\n",ret);
		return ;
	}

	//--<2>--OSCnt == 0，才能加1
	if(sem_data.OSCnt == 0){
		USB_OS_SemPost(fsg->thread_event);
	}
}

static void _set_fsg_state(struct msc_slave_dev *fsg ,enum fsg_state	state)
{
	USB_OS_ENTER_CRITICAL(fsg->lock);
	if (!exception_in_progress(fsg)){
		fsg->state = state;
	}
	USB_OS_CPU_SR_Restore(fsg->lock);
}

/*
**************************************************************
*    msc主线程。
*
**************************************************************
*/
void msc_main_thread(void *fsg_)
{
	struct msc_slave_dev *fsg = (struct msc_slave_dev *) fsg_;
	u8 ret = 0;
	int ret_cmd = 0;

	/* --<1>--注册成功后，主线程才正真开始工作 */
	USB_OS_SemPend(fsg->thread_notifier,0,&ret);

	/* 线程睡眠直到set_config之后, 此时bulk传输到来 */
	if (!fsg->running) {
		is_main_thread_sleep = 1;
		sleep_thread(fsg);
		is_main_thread_sleep = 0;
	}

	//--<2> The main loop
	while (fsg->state != FSG_STATE_TERMINATED) {
		DMSG_DEDUG("\n\nmq\n");
		//__msg("3\n");

		//--<2-0>--退出循环，结束线程
		if(main_thread_exit == 1){
			DMSG_INFO("main thread exit\n");
			fsg->state = FSG_STATE_TERMINATED;
			break;
		}

		DMSG_DEDUG("me\n");

		//--<2-1>--热插拔检测
		if(fsg->exception_happen_flag != 0){
			handle_exception(fsg);
			continue;
		}

		//--<2-2>--等待控制传输完成

		DMSG_DEDUG("mg\n");

		//--<2-3>--获得下一个命令
		ret_cmd = get_next_command(fsg);
		if( ret_cmd == -1 )
		{
			DMSG_PANIC("ERR: get cbw time out %d !\n", ret_cmd);
			part_callback(USB_PART_SUSPEND);
		}
		else if (ret_cmd){
			DMSG_PANIC("ERR: get cbw failed %d\n", ret_cmd);

			/* 为了解决多次reset增加了bh->invalid, 这里为了保证和以前兼容,
			   主要出错就必须清理bh->invalid */
			clear_msc_buffer_state(fsg);

			continue;
		}

		DMSG_DEDUG("md\n");

		//--<2-4>--数据阶段
		_set_fsg_state(fsg, FSG_STATE_DATA_PHASE);
		//Gong_160919
		if (do_scsi_command(fsg) || finish_reply(fsg)){
			DMSG_PANIC("ERR: do scsi command failed\n");
			esKRNL_TimeDly(100);
			clear_msc_buffer_state(fsg);
			main_thread_exit = 1;
			continue;
		}

		DMSG_DEDUG("ms\n");

		//--<2-5>--状态阶段
		_set_fsg_state(fsg, FSG_STATE_STATUS_PHASE);
		if (send_status(fsg)){
			DMSG_PANIC("ERR: send csw failed\n");
			clear_msc_buffer_state(fsg);
			continue;
		}

		//--<2-6>--数据阶段和状态阶段处理完了，变为空闲状态
		_set_fsg_state(fsg, FSG_STATE_IDLE);
	}

	//--<3>--如果msc_cleanup没有卸载fsg_driver，就在此卸载
	if (usb_atomic_test_and_clear_bit(MSC_ATOMAIC_BITFLAGS_REGISTERED, &fsg->atomic_bitflags)) {
		usb_gadget_unregister_func_driver(&fsg_driver);
		close_all_backing_files(fsg);
	}

	//--<4>--通知msc_cleanup
	USB_OS_SemPost(fsg->thread_notifier);

	//--<5>--杀死线程
	while(USB_OS_esKRNL_TaskDelReq(OS_PRIO_SELF) != OS_TASK_NOT_EXIST) {
//			DMSG_INFO("usbd: main thread exit\n");
		USB_OS_THREAD_DELETE(OS_PRIO_SELF);
		//给线程一点时间删除
		USB_OS_esKRNL_TimeDly(1);
	}
}

/*
********************************************************
*   关闭所有分区
*
********************************************************
*/
static void close_all_backing_files(struct msc_slave_dev *fsg)
{
	int	i;

	for (i = 0; i < fsg->nluns; ++i){
		if((&fsg->luns[i])->filp != NULL){
			close_backing_file(&fsg->luns[i]);
		}
	}

	return ;
}

#ifdef  USBD_PARTITION_MANAGER
/*
*************************************************************
* 备份已经打开的分区
*************************************************************
*/
s32  save_partition(partition_manager_t *part, char *name, s32 type)
{
	if(type > (PRESENT_LUN_NUM - 1)){
		DMSG_PANIC("ERR: type(%d) > PRESENT_LUN_NUM(%d)\n", name, type);
		return -1;
	}

	if(part->partition[type].used == 0){
		USB_OS_MEMCPY(part->partition[type].name, name, USB_OS_STRLEN(name));
		part->partition[type].type = type;
		part->partition[type].used = 1;

		part->current_part_num += 1;

		return 0;
	}else{
		DMSG_PANIC("ERR: save_partition name=\"%s\", type=%d failed\n", name, type);
		return -1;
	}
}

/*
*********************************************************************
*
*
* Description:
*
*
* Parameters:
*
*
*
* Return value:
*
*
* note:
*
*
*********************************************************************
*/
s32  save_not_mount_part(partition_manager_t *part, char *name, s32 type)
{
	if(type > (PRESENT_LUN_NUM - 1)){
		DMSG_PANIC("ERR: type(%d) > PRESENT_LUN_NUM(%d)\n", name, type);
		return -1;
	}

	if(part->not_mnt_part[type].used == 0){
		USB_OS_MEMCPY(part->not_mnt_part[type].name, name, USB_OS_STRLEN(name));
		part->not_mnt_part[type].type = type;
		part->not_mnt_part[type].used = 1;

		part->had_not_mount_num += 1;

		return 0;
	}else{
		DMSG_PANIC("ERR: save_partition name=\"%s\", type=%d failed\n", name, type);
		return -1;
	}
}

/*
*************************************************************
* 释放已经备份的分区
*************************************************************
*/
s32  free_partition(partition_manager_t *part, s32 type)
{
	//--<1>--从分区数组中删除
	if(part->partition[type].used == 1){
		USB_OS_MEMSET((void *)&(part->partition[type]), 0, sizeof(back_partition_t));

		if(part->current_part_num > 0){
			part->current_part_num -= 1;
		}
	}else{
		DMSG_PANIC("ERR: free_partition type=%d failed\n", type);
		return -1;
	}

	//--<2>--从没有挂载的分区数组中删除
	if(part->not_mnt_part[type].used == 1){
		USB_OS_MEMSET((void *)&(part->not_mnt_part[type]), 0, sizeof(back_partition_t));

		if(part->had_not_mount_num> 0){
			part->had_not_mount_num -= 1;
		}
	}

	return 0;
}

static s32 open_partition(struct msc_slave_dev *fsg, char *part_name, s32 type)
{
	struct lun *curlun = NULL;
	int  ret = 0;

	if((part_name == NULL) || (type >= mod_data.nluns) || (type < 0)){
		DMSG_PANIC("ERR: open_partition input error\n");
		return -1;
	}

	curlun = &fsg->luns[type];
	if(curlun && (curlun->registered == 0)){
		ret = open_backing_file(curlun, part_name);
		if(ret == 0){ //打开成功
			USB_OS_ENTER_CRITICAL(fsg->lock);
			is_media_change = 1;
			USB_OS_MEMCPY(&curlun_back, curlun, sizeof(struct lun));
			USB_OS_CPU_SR_Restore(fsg->lock);
		}else{
			DMSG_PANIC("ERR: open \"%s\" failed\n", part_name);
		}
	}else{
		DMSG_PANIC("ERR: type(%d) is already mount, \"%s\"\n", type, curlun->name);
	}

	return ret;
}


s32 is_partition_valid(partition_manager_t *part, s32 type)
{
	return part->partition[type].used;
}

/*
*********************************************************************
*
*
* Description:
*
*
* Parameters:
*
*
*
* Return value:
*
*
* note:
*
*
*********************************************************************
*/
s32  free_all_partition(partition_manager_t *part)
{
	int  i = 0;

	for(i = 0; i < PRESENT_LUN_NUM; i++){
		free_partition(part, i);
	}

	return 0;
}

/*
********************************************************
*   打开所有分区，主要提供给udc使用
*
********************************************************
*/
s32  open_all_partition(partition_manager_t *part, struct msc_slave_dev  *fsg)
{
	struct lun   *curlun;
	int  ret;
	int  i = 0;

	for(i = 0; i < PRESENT_LUN_NUM; i++){
		if(part->partition[i].used){
			if((part->partition[i].type >= 0)
				&&(part->partition[i].type < mod_data.nluns)
				&& ((&fsg->luns[part->partition[i].type])->registered == 0)){
				curlun = &fsg->luns[part->partition[i].type];
				ret = open_backing_file(curlun, part->partition[i].name);
				if(ret == 0){ //打开成功
					USB_OS_ENTER_CRITICAL(fsg->lock);
					is_media_change = 1;
					USB_OS_MEMCPY(&curlun_back, curlun, sizeof(struct lun));
					part->partition[i].is_open = 1;
					USB_OS_CPU_SR_Restore(fsg->lock);

					//curlun->sense_data = SS_NO_SENSE;   //媒体存在
				}
			}else{
				DMSG_PANIC("ERR: partiton=\"%s\" type=%d had already open\n",
						   part->partition[i].name, part->partition[i].type);
				return -1;
			}
		}
	}

	 return 0;
}

/*
********************************************************
*   关闭所有分区，主要提供给udc使用
*
********************************************************
*/
s32 close_all_partition(partition_manager_t *part, struct msc_slave_dev  *fsg)
{
	int	 i = 0;
	s32  ret = 0;

	for (i = 0; i < fsg->nluns; ++i){
		if((&fsg->luns[i])->filp != NULL){
			ret = close_backing_file(&fsg->luns[i]);
			if(ret == 0){  //关闭成功
				(&fsg->luns[i])->sense_data = SS_MEDIUM_NOT_PRESENT; //媒体不存在
				part->partition[i].is_open = 0;
			}
		}
	}

	return 0;
}

//限制:	只能在thread环境中使用,isr中是禁止的
static int part_sleep_thread(partition_manager_t *part)
{
	u8 	ret = 0;

	USB_OS_SemPend(part->part_thd, 0, &ret);
	if(ret != USB_OS_NO_ERR){
		DMSG_PANIC("PANIC : sleep_thread() : ret = %d\n",ret);
		return -1;
	}

	return (ret ? -EINTR : 0);
}

static void part_wakeup_thread(partition_manager_t *part)
{
	USB_OS_SemPost(part->part_thd);
}

void  part_callback(u32  state)
{
	u32  csr = 0;
	partition_manager_t *part = &part_manager;

	USB_OS_ENTER_CRITICAL(csr);
	part->usb_state = state;
	USB_OS_CPU_SR_Restore(csr);

	part_wakeup_thread(part);
}

/*
*********************************************************************
*
*
* Description:
*
*
* Parameters:
*
*
*
* Return value:
*
*
* note:
*
*
*********************************************************************
*/
s32  usbd_mount_part(partition_manager_t *part, struct msc_slave_dev  *fsg)
{
	struct lun   *curlun = NULL;
	int  		 ret;
	int  		 i = 0;
	u32 		 is_mount = 0;

	//--<1>--挂载分区
	for(i = 0; i < PRESENT_LUN_NUM; i++){
		if(part->not_mnt_part[i].used){  //d:盘就不用try
			if((part->not_mnt_part[i].type>= 0)&&(part->not_mnt_part[i].type < mod_data.nluns)
				&& ((&fsg->luns[part->not_mnt_part[i].type])->registered == 0)){
				curlun = &fsg->luns[part->not_mnt_part[i].type];
				ret = open_backing_file(curlun, part->not_mnt_part[i].name);
				if(ret == 0){ //打开成功
					USB_OS_ENTER_CRITICAL(fsg->lock);
					is_media_change = 1;
					USB_OS_MEMCPY(&curlun_back, curlun, sizeof(struct lun));
					USB_OS_CPU_SR_Restore(fsg->lock);

					//curlun->sense_data = SS_NO_SENSE;   //媒体存在

					//--<1-1>--在分区数组里面更新此分区的信息
					part->partition[i].is_open = 1;

					//--<1-2>--更新分区管理信息
					if(part->had_not_mount_num > 0){
						part->had_not_mount_num -= 1;
					}

					//--<1-3>--在没有挂载成功的分区数组里面删除此分区的信息
					USB_OS_MEMSET((void *)&(part->not_mnt_part[i]), 0, sizeof(back_partition_t));

					//--<1-4>--更新flag
					is_mount = 1;
				}
			}else{
				DMSG_PANIC("ERR: partiton=\"%s\" type=%d had already open\n",
						   part->not_mnt_part[i].name, part->not_mnt_part[i].type);
				return -1;
			}
		}
	}

	//--<2>--有分区挂载成功
	if(is_mount == 1){
		return 0;
	}

	return -1;
}

/*
*********************************************************************
*
*
* Description:
*
*
* Parameters:
*
*
*
* Return value:
*
*
* note:
*
*
*********************************************************************
*/
void part_manager_thd(void)
{
	struct msc_slave_dev *fsg = the_fsg;
	partition_manager_t *part = &part_manager;
	s32 ret = 0;

	while(1){
		DMSG_TEST("part_manager_thd: part->usb_state = %d\n", part->usb_state);

		//--<1>--杀死线程
		if(USB_OS_esKRNL_TaskDelReq(OS_PRIO_SELF) == OS_TASK_DEL_REQ){
//			DMSG_INFO("usbd: part thread exit\n");
			USB_OS_THREAD_DELETE(OS_PRIO_SELF);
		}

		//--<3>--
		switch(part->usb_state){
			case   USB_PART_IDLE:
				part_sleep_thread(part);
			break;

			case   USB_PART_RESET:
				//--<3-1>--向monitor发reset消息
				DMSG_PANIC("WRN: send reset msg to usb_monitor\n");
				usbm_sendcmd(DEV_IOC_USR_HWSC_USBD_RESET, 0, NULL);

				//--<3-3>--置usb_state的状态
				USB_OS_ENTER_CRITICAL(fsg->lock);
				part->usb_state = USB_PART_IDLE;
				part->is_close = 0;
				USB_OS_CPU_SR_Restore(fsg->lock);

				//--<3-4>--线程睡眠
				part_sleep_thread(part);
			break;

			case   USB_PART_SUSPEND:
				//--<3-2>--向monitor发消息
				DMSG_PANIC("WRN: send suspend msg to usb_monitor\n");
				usbm_sendcmd(DEV_IOC_USR_HWSC_USBD_SUSPEND, 0, NULL);

				USB_OS_ENTER_CRITICAL(fsg->lock);
				part->usb_state = USB_PART_IDLE;
				part->is_close = 0;
				USB_OS_CPU_SR_Restore(fsg->lock);

				part_sleep_thread(part);
			break;

			case   USB_PART_EXIT:
				//退出线程
			break;

			case   USB_PART_MOUNT:
				if(start_mount_part){
					if(!IsSendPlugin){
						usbm_sendcmd(DEV_IOC_USR_HWSC_USBD_START, 0, NULL);
						__inf("usbd: IsSendPlugin\n");
						SendPlugIn2App();
						IsSendPlugin = 1;
					}

					//--<2>--try mount
					if(part->had_not_mount_num){
						ret = usbd_mount_part(part, fsg);
						if(ret == 0){//加载成功
							//第一次有分区挂载
							if(first_part_have_mount == 0){
								//usbd_start_work();
								first_part_have_mount = 1;
							}
						}
					}

					if(part->had_not_mount_num == 0){
						USB_OS_ENTER_CRITICAL(fsg->lock);
						part->usb_state = USB_PART_IDLE;
						USB_OS_CPU_SR_Restore(fsg->lock);
					}

					//给线程一点时间删除,
					//给应用程序一点退出时间， 防止因为线程优先级高而挡住了apps的退出
					USB_OS_esKRNL_TimeDly(50);
				}else{
					__inf("not allow start_mount_part\n");
					part->usb_state = USB_PART_IDLE;
				}
			break;

			default:
				DMSG_PANIC("part->usb_state=%x is invalid\n", part->usb_state);
				part->usb_state = USB_PART_IDLE;
		}
	}
}

#endif

/*
********************************************************
*   获得当前U盘的状态
********************************************************
*/
udisk_status_t get_udisk_status(void)
{
	return udisk_state;
}

/*
********************************************************
*   设置当前U盘的状态
********************************************************
*/
void set_udisk_status(udisk_status_t udisk_status)
{
	s32 cpu_sr = 0;

	USB_OS_ENTER_CRITICAL(cpu_sr);
	udisk_state = udisk_status;
	USB_OS_CPU_SR_Restore(cpu_sr);
}

/*
********************************************************
*   接收外部传送进来的参数
*
********************************************************
*/
static int  check_parameters(struct msc_slave_dev *fsg)
{
	/* Store the default values */
	mod_data.transport_type = USB_PR_BULK;
	mod_data.transport_name = "Bulk-only";
#if 1
	mod_data.removable	= 1;
	mod_data.protocol_type = USB_SC_SCSI;
	mod_data.protocol_name = "Transparent SCSI";
#else
	mod_data.removable	= 1;
	mod_data.protocol_type = USB_SC_8070;
	mod_data.protocol_name = "8070i";
#endif

	return 0;
}


/*
*********************************************************************
*                     msc_usb_string_alloc
*
* Description:
*    构造 USB String
*
* Parameters:
*    void
*
* Return value:
*    return valid usb_string
*
* note:
*
*
*********************************************************************
*/
static __s32 msc_usb_string_alloc(struct usb_string *str)
{
	USB_OS_MEMSET(str, 0, (sizeof(struct usb_string) * USB_DEVICE_STRING_NUMBER));

	//-------------------------------------------------------
	//
	//    初始化
	//
	//-------------------------------------------------------

	/* 初始化 USB ID */
	if(udisk_info.VID != 0){ //VID 不允许为 0
		mod_data.vendor  = udisk_info.VID ;
		mod_data.product = udisk_info.PID ;
	}

	/* USB Manufacturer */
	str[0].s = (char *)USB_OS_MALLOC(USB_DEVICE_STRING_MAX_SERIAL_STRING_LEN);
	if(str[0].s == NULL){
		DMSG_PANIC("ERR: alloc str[0].s failed\n");
		goto failed_0;
	}
	USB_OS_MEMSET(str[0].s, 0, USB_DEVICE_STRING_MAX_SERIAL_STRING_LEN);

	str[0].id = STRING_MANUFACTURER;
	if(udisk_info.Manufacturer[0]){
		USB_OS_STRCPY(str[0].s, (const char *)udisk_info.Manufacturer);
	}else{
		DMSG_PANIC("wrn: get Manufacturer from reg failed\n");
		USB_OS_STRCPY(str[0].s, manufacturer);
	}

	/* USB Product */
	str[1].s = (char *)USB_OS_MALLOC(USB_DEVICE_STRING_MAX_SERIAL_STRING_LEN);
	if(str[1].s == NULL){
		DMSG_PANIC("ERR: alloc str[1].s failed\n");
		goto failed_1;
	}
	USB_OS_MEMSET(str[1].s, 0, USB_DEVICE_STRING_MAX_SERIAL_STRING_LEN);

	str[1].id = STRING_PRODUCT;
	if(udisk_info.Product[0]){
		USB_OS_STRCPY(str[1].s, (const char *)udisk_info.Product);
	}else{
		DMSG_PANIC("wrn: get Product from reg failed\n");
		USB_OS_STRCPY(str[1].s, longname);
	}

	/* USB Serial */
	str[2].s = (char *)USB_OS_MALLOC(USB_DEVICE_STRING_MAX_SERIAL_STRING_LEN);
	if(str[2].s == NULL){
		DMSG_PANIC("ERR: alloc str[2].s failed\n");
		goto failed_2;
	}
	USB_OS_MEMSET(str[2].s, 0, USB_DEVICE_STRING_MAX_SERIAL_STRING_LEN);

	str[2].id = STRING_SERIAL;
	if(udisk_info.Serial[0]){
		/* 只截取前面的 12 个字符串 */
		USB_OS_MEMCPY(str[2].s, udisk_info.Serial, 12);
	}else{
		DMSG_PANIC("wrn: get Serial from reg failed\n");
		USB_OS_STRCPY(str[2].s, serial);
	}

	/* 修正 Serial , 加上随机数 */
{
	__target_para_t target;

	USB_OS_MEMSET(&target, 0, sizeof(__target_para_t));
	esKSRV_GetTargetPara(&target);
	if(target.debugenable != EPDK_TRUE){
		//USB_OS_STRCAT(str[2].s, "-");
		USB_OS_STRCAT(str[2].s, (const char *)udisk_info.udisk_serial);
	}
}

	DMSG_INFO("USB VID          = %x\n", mod_data.vendor);
	DMSG_INFO("USB PID          = %x\n", mod_data.product);
	DMSG_INFO("USB Manufacturer = %s\n", str[0].s);
	DMSG_INFO("USB Product      = %s\n", str[1].s);
	DMSG_INFO("USB Serial       = %s\n", str[2].s);

	str[3].id = STRING_CONFIG;
	str[3].s  = "Self-powered";

	str[4].id = STRING_INTERFACE;
	str[4].s  = "Mass Storage";

	return 0;

failed_2:
	USB_OS_FREE(str[1].s);

failed_1:
	USB_OS_FREE(str[0].s);

failed_0:

	return -1;
}


/*
*********************************************************************
*                     msc_usb_string_free
*
* Description:
*    构造 USB String
*
* Parameters:
*    void
*
* Return value:
*    return valid usb_string
*
* note:
*
*
*********************************************************************
*/
static void msc_usb_string_free(struct usb_string *str)
{
	if(str){
		if(str[0].s){
			USB_OS_FREE(str[0].s);
			str[0].s = NULL;
		}

		if(str[1].s){
			USB_OS_FREE(str[1].s);
			str[1].s = NULL;
		}

		if(str[2].s){
			USB_OS_FREE(str[2].s);
			str[2].s = NULL;
		}
	}

	return;
}

/*
*********************************************************************
*                     msc_unbind
*
* Description:
*    msc 反绑定。释放msc 的所有资源
*
* Parameters:
*    gadget :  与usb 设备控制器绑定的msc 驱动
*
* Return value:
*    无
*
* note:
*    在gadget 注销msc 时调用
*
*********************************************************************
*/
static void msc_unbind(struct usb_gadget *gadget)
{
	struct msc_slave_dev *fsg = (struct msc_slave_dev *)get_func_driver(gadget);
	struct usb_request	*req = fsg->ep0req;
	struct fsg_buffhd *bh;
	u8   ret = 0;
	int  i;

	usb_atomic_clear_bit(MSC_ATOMAIC_BITFLAGS_REGISTERED, &fsg->atomic_bitflags);

	//--<1>--结束工作线程
	if (fsg->state != FSG_STATE_TERMINATED) {
		USB_OS_ENTER_CRITICAL(fsg->lock);
		main_thread_exit = 1;
		//fsg->state = FSG_STATE_TERMINATED;
		USB_OS_CPU_SR_Restore(fsg->lock);

		//--<1-1>--主线程在等控制传输而睡眠
		if(is_main_thread_sleep){
			wakeup_thread(fsg);
		}

		//--<1-2>--删除ep的所有请求，并且唤醒线程，直到线程退出
		while(fsg->state != FSG_STATE_TERMINATED){

			//--<1-2-1>--dequeue all req
			for (i = 0; i < NUM_BUFFERS; ++i) {
				struct fsg_buffhd *bh = &fsg->buffhds[i];

				if (bh->inreq_busy){
					usb_ep_dequeue(fsg->bulk_in, bh->inreq);
				}

				if (bh->outreq_busy){
					usb_ep_dequeue(fsg->bulk_out, bh->outreq);
				}
			}

			USB_OS_esKRNL_TimeDly(1);
		}

		//--<1-3>--杀死主线程
		while(USB_OS_esKRNL_TaskDelReq(main_thread_id) != OS_TASK_NOT_EXIST){
			USB_OS_esKRNL_TimeDly(1);
		}
	}

	//--<1-4>--杀死分区管理线程
#ifdef  USBD_PARTITION_MANAGER
	part_callback(USB_PART_EXIT);
	while(USB_OS_esKRNL_TaskDelReq(part_thread_id) != OS_TASK_NOT_EXIST){
		USB_OS_esKRNL_TimeDly(1);
	}

	USB_OS_SemDel(part_manager.part_thd, USB_OS_SEMI_DEL_ALWAYS, &ret);
#endif

	//--<2>--释放非ep0的req
	for (i = 0; i < NUM_BUFFERS; ++i){
		bh = &fsg->buffhds[i];

		if (bh->inreq) {
			usb_ep_free_request(fsg->bulk_in, bh->inreq);
			bh->inreq = NULL;
		}
		if (bh->outreq) {
			usb_ep_free_request(fsg->bulk_out, bh->outreq);
			bh->outreq = NULL;
		}
	}

	//--<3>--释放非ep0的data buffers
	for (i = 0; i < NUM_BUFFERS; ++i) {
		bh = &fsg->buffhds[i];

		if (bh->buf){
			usb_ep_free_buffer(fsg->bulk_in, bh->buf,
							   (void *)(bh->dma), mod_data.buflen);
		}
	}

	//--<4>--释放ep0 的request 和 buffer
	if (req) {
		if (req->buf){
			usb_ep_free_buffer(fsg->ep0, req->buf,
					(void *)(req->dma), EP0_BUFSIZE);
		}

		usb_ep_free_request(fsg->ep0, req);
	}

	//--<5>--移除与gadget 匹配的msc 驱动
	set_func_driver(gadget, NULL);
}


/*
*********************************************************************
*                     msc_bind
*
* Description:
*    msc 子类setup 事务处理。根据主机发送的req包，做相应的处理
*
* Parameters:
*    gadget :  msc 驱动需要绑定的usb 设备控制器
*
* Return value:
*    0:   成功
*    !0:  失败
*
* note:
*    在msc 向gadget 注册时调用
*
*********************************************************************
*/
static int  msc_bind(struct usb_gadget *gadget)
{
	struct msc_slave_dev  *fsg = the_fsg;
	int rc;
	int			i;
	struct lun		*curlun;
	struct usb_ep		*ep;
	struct usb_request	*req;

	fsg->gadget = gadget;
	set_func_driver(gadget, (void*)fsg);
	fsg->ep0 = gadget->ep0;
	fsg->ep0->driver_data = fsg;

	//--<1>--传递外部参数
	rc = check_parameters(fsg);
	if (rc != 0){
		DMSG_PANIC("ERR: check_parameters failed\n");
		goto out;
	}

	//--<2>-- 获得lun 的个数
	i = mod_data.nluns;
	if (i == 0){
		i = USB_MAX(mod_data.nluns, 1);
	}

	if (i > MAX_LUNS) {
		DMSG_PANIC( "PANIC : invalid number of LUNs: %d\n", i);
		rc = -EINVAL;
		goto out;
	}

	//--<3>--为luns 分配内存资源
	fsg->nluns = i;
	fsg->luns = USB_OS_MALLOC(i * sizeof(struct lun));
	if (!fsg->luns) {
		rc = -ENOMEM;
		goto out;
	}

	USB_OS_MEMSET(fsg->luns, 0, i * sizeof(struct lun));

	//--<4>--给PC汇报空的盘符
	for (i = 0; i < fsg->nluns; ++i) {
		curlun = &fsg->luns[i];
		curlun->sense_data = SS_MEDIUM_NOT_PRESENT;
	}

	//--<5>--清除与ep 匹配的驱动
	usb_ep_autoconfig_reset(gadget);

	//--<6>--通过desc 找到匹配的ep，并且匹配驱动
	ep = usb_ep_autoconfig(gadget, &fs_bulk_in_desc);
	if (!ep){
		DMSG_PANIC("PANIC : config fail--1\n");
		goto autoconf_fail;
	}
	ep->driver_data = fsg;
	fsg->bulk_in = ep;

	ep = usb_ep_autoconfig(gadget, &fs_bulk_out_desc);
	if (!ep){
		DMSG_PANIC("PANIC : config fail--2\n");
		goto autoconf_fail;
	}

	ep->driver_data = fsg;
	fsg->bulk_out = ep;

	//--<7>--配置设备、接口、端点描述符
	device_desc.bMaxPacketSize0 = fsg->ep0->maxpacket;
	device_desc.idVendor = cpu_to_le16(mod_data.vendor);
	device_desc.idProduct = cpu_to_le16(mod_data.product);
	device_desc.bcdDevice = cpu_to_le16(mod_data.release);

	i = (transport_is_cbi() ? 3 : 2);	// Number of endpoints
	intf_desc.bNumEndpoints = i;
	intf_desc.bInterfaceSubClass = mod_data.protocol_type;
	intf_desc.bInterfaceProtocol = mod_data.transport_type;
	fs_function[i + FS_FUNCTION_PRE_EP_ENTRIES] = NULL;

#ifdef CONFIG_USB_GADGET_DUALSPEED
	hs_function[i + HS_FUNCTION_PRE_EP_ENTRIES] = NULL;
	dev_qualifier.bMaxPacketSize0 = fsg->ep0->maxpacket;
	hs_bulk_in_desc.bEndpointAddress = fs_bulk_in_desc.bEndpointAddress;
	hs_bulk_out_desc.bEndpointAddress = fs_bulk_out_desc.bEndpointAddress;
#endif

	if (gadget->is_otg) {
		otg_desc.bmAttributes |= USB_OTG_HNP,
		config_desc.bmAttributes |= USB_CONFIG_ATT_WAKEUP;
	}

	rc = -ENOMEM;

	//--<8>--为ep0 分配request  和buffer
	fsg->ep0req = req = usb_ep_alloc_request(fsg->ep0, 0);
	if (!req){
		goto out;
	}

	req->buf = usb_ep_alloc_buffer(fsg->ep0, EP0_BUFSIZE,
			&req->dma, 0);
	if (!req->buf){
		goto out;
	}

	//--<9>--request 完成以后的回调函数
	req->complete = ep0_complete;

	//--<10>--为bluk ep 分配buffer
	for (i = 0; i < NUM_BUFFERS; ++i) {
		struct fsg_buffhd *bh = &fsg->buffhds[i];

		bh->buf = usb_ep_alloc_buffer(fsg->bulk_in, mod_data.buflen, &bh->dma, 0);
		if (!bh->buf){
			DMSG_PANIC("PANIC : malloc buff fail\n");
			goto out;
		}

		bh->next = bh + 1;
		bh->invalid = 0;
	}
	fsg->buffhds[NUM_BUFFERS - 1].next = &fsg->buffhds[0];

	//--<11>--创建主线程
	{
		u8 pid = 0;
		pid = USB_OS_THREAD_CREATE((__pTHD_t)msc_main_thread, the_fsg, 0x4000, MSC_MAIN_THREAD_PID_PRIO_LEVEL);
		if(pid == OS_NO_ERR){
			DMSG_PANIC("PANIC : can not create main thread,err code = %d\n",pid);
			rc = pid;
			goto out;
		}

		main_thread_id = pid;

#ifdef  USBD_PARTITION_MANAGER
		part_thread_id = USB_OS_THREAD_CREATE((__pTHD_t)part_manager_thd, NULL, 0x800, MSC_PART_THREAD_PID_PRIO_LEVEL);
		if(part_thread_id == OS_NO_ERR){
			DMSG_PANIC("PANIC : can not create part thread,err code = %d\n",pid);
			rc = part_thread_id;
			goto out;
		}
#endif
	}

	return 0;

autoconf_fail:
	DMSG_PANIC( "PANIC : unable to autoconfigure all endpoints\n");
	USB_OS_FREE(fsg->luns);
	rc = -ENOTSUPP;

out:
	fsg->state = FSG_STATE_TERMINATED;	// The thread is dead
	msc_unbind(gadget);
	close_all_backing_files(fsg);
	USB_OS_FREE(fsg->luns);

	return rc;
}

static void msc_suspend(struct usb_gadget *gadget)
{
	DMSG_PANIC("PANIC : %s not support now\n","msc_suspend()");
}

static void msc_resume(struct usb_gadget *gadget)
{
	DMSG_PANIC("PANIC : %s not support now\n","msc_resume()");
}

/*
********************************************************
*   初始化struct_usb_func_driver
*
********************************************************
*/
static void _init_struct_usb_func_driver(void)
{
	USB_OS_MEMSET(&fsg_driver, 0, sizeof(struct usb_func_driver));
#ifdef CONFIG_USB_GADGET_DUALSPEED
	fsg_driver.speed		= USB_SPEED_HIGH;
#else
	fsg_driver.speed		= USB_SPEED_FULL;
#endif

	fsg_driver.func_name	= (char *) longname;
	fsg_driver.bind			= msc_bind;
	fsg_driver.unbind		= msc_unbind;
	fsg_driver.disconnect	= fsg_disconnect;
	fsg_driver.setup		= fsg_setup;
	fsg_driver.suspend		= msc_suspend;
	fsg_driver.resume		= msc_resume;
}

/*
********************************************************
*   初始化struct_mod_data
*
********************************************************
*/
static void _init_struct_mod_data(void)
{
	USB_OS_MEMSET(&mod_data,0,sizeof(struct mod_data_struct));
	mod_data.transport_parm	= "BBB";
	mod_data.protocol_parm	= "SCSI";
	mod_data.removable		= 0;
	mod_data.can_stall		= 1;
	mod_data.vendor			= DRIVER_VENDOR_ID;
	mod_data.product		= DRIVER_PRODUCT_ID;
	mod_data.release		= 0x2;
	mod_data.buflen			= USB_MAX_BUFF_LEN;

#ifdef USBD_TEST_ONE_LUN
	mod_data.nluns          = PRESENT_LUN_NUM;
#else
	{
		__target_para_t target;
		 __s32 ret;
		int val;
		int internal_card_exist = 0;

		ret = esCFG_GetKeyValue("monitor_para", "internal_card", &val, 1);
		if(EPDK_OK != ret)
		{
			val = 0;
		}

		if(1 == val)
		{
			internal_card_exist = 1;
		}
		else
		{
			internal_card_exist = 0;
		}

		#if EPDK_LOAD_FROM_SD
		internal_card_exist = 1;
		#endif

		esKSRV_GetTargetPara(&target);
		if(target.debugenable == EPDK_TRUE){
			if((udisk_info.mode == UDISK_MODE_MOUNT_EXTERN_DISK)
				|| (udisk_info.mode == UDISK_MODE_MOUNT_LOCAL_DISK)){
				mod_data.nluns = 3;
			}else{
				mod_data.nluns = 4;
			}
		}else if(target.debugenable == EPDK_FALSE){
			if(1 == internal_card_exist)
			{
				if((udisk_info.mode == UDISK_MODE_MOUNT_EXTERN_DISK)){
					mod_data.nluns = 2;
				}
				else if(udisk_info.mode == UDISK_MODE_MOUNT_LOCAL_DISK)
				{
					mod_data.nluns = 1;
				}else{
					mod_data.nluns = 3;
				}
			}
			else
			{
				__wrn("test1\n");
				if((udisk_info.mode == UDISK_MODE_MOUNT_EXTERN_DISK)
					|| (udisk_info.mode == UDISK_MODE_MOUNT_LOCAL_DISK)){
					mod_data.nluns = 1;
					__wrn("test2\n");
				}else{
					mod_data.nluns = 2;
					__wrn("test3\n");
				}
			}
		}
		else{
			mod_data.nluns = 0;
			//DMSG_PANIC("esKSRV_GetVersion: unkown version %d\n", version);
		}
	}

	if(mod_data.nluns > PRESENT_LUN_NUM){
		mod_data.nluns = 0;
		DMSG_PANIC("ERR: nluns(%d) must less than %d\n", mod_data.nluns, PRESENT_LUN_NUM);
	}

	DMSG_INFO("lun numbers is %d\n", mod_data.nluns);
#endif
#ifdef USBD_VIRTUAL_ONE_DISK_LUN
	mod_data.nluns = 1;
#endif
}

static void _init_structs(void)
{
	_init_struct_usb_func_driver();
	_init_struct_mod_data();
}

/*
*******************************************************
* msc初始化
*
*******************************************************
*/
static int  fsg_alloc(void)
{
	struct msc_slave_dev *fsg = NULL;
	__s32 ret = 0;
	unsigned char err = 0;

	fsg = USB_OS_MALLOC(sizeof(struct msc_slave_dev));
	if (!fsg){
		DMSG_PANIC("PANIC : malloc msc_slave_dev fail\n");
		ret = -ENOMEM;
		goto ERR;
	}

	USB_OS_MEMSET(fsg, 0, sizeof(struct msc_slave_dev));

	fsg->thread_event = USB_OS_SemCreate(0);
	if(fsg->thread_event == NULL){
		DMSG_PANIC("PANIC : USB_OS_SemCreate fail\n");
		ret = -ENOMEM;
		goto ERR;
	}

	fsg->thread_notifier = USB_OS_SemCreate(0);
	if(fsg->thread_notifier == NULL){
		DMSG_PANIC("PANIC : USB_OS_SemCreate fail\n");
		ret = -ENOMEM;
		goto ERR;
	}
#ifdef USBD_VIRTUAL_ONE_DISK_LUN
	fsg->thread_sleep = USB_OS_SemCreate(0);
	if(fsg->thread_sleep == NULL){
		DMSG_PANIC("PANIC : USB_OS_SemCreate fail\n");
		ret = -ENOMEM;
		goto ERR;
	}
#endif

	the_fsg 				= fsg;
	main_thread_id 			= 0;
	part_thread_id 			= 0;
	main_thread_exit 		= 0;
	is_main_thread_sleep 	= 0;
#ifdef  USBD_UPDATE_MODE
	update_first_run 		= 1;
#endif
	IsSendPlugin            = 0;
	start_mount_part        = 0;

	is_media_change 		= 0;
	USB_OS_MEMSET(&curlun_back, 0, sizeof(struct lun));

	//---------------------------------------
	// 构造USB string
	//---------------------------------------
	if(msc_usb_string_alloc(strings) != 0){
		DMSG_PANIC("ERR: msc_usb_string_alloc failed\n");
		ret = -ENOMEM;
		goto ERR;
	}

#ifdef    USBD_PARTITION_MANAGER
	USB_OS_MEMSET(&part_manager, 0, sizeof(part_manager));

	USB_OS_ENTER_CRITICAL(fsg->lock);
	part_manager.usb_state = USB_PART_IDLE;
	USB_OS_CPU_SR_Restore(fsg->lock);

	part_manager.part_thd = USB_OS_SemCreate(0);
	if(part_manager.part_thd == NULL){
		DMSG_PANIC("PANIC : USB_OS_SemCreate fail\n");
		ret = -ENOMEM;
		goto ERR;
	}
#endif

	return 0;

ERR:
	if(fsg){
		if(fsg->thread_event){
			USB_OS_SemDel(fsg->thread_event, USB_OS_SEMI_DEL_ALWAYS, &err);
			fsg->thread_event = NULL;
		}

		if(fsg->thread_notifier){
			USB_OS_SemDel(fsg->thread_notifier, USB_OS_SEMI_DEL_ALWAYS, &err);
			fsg->thread_notifier = NULL;
		}

		USB_OS_FREE(fsg);
		fsg = NULL;
	}

	msc_usb_string_free(strings);

	return ret;
}

/*
*******************************************************
* msc资源释放
*
*******************************************************
*/
static void fsg_free(struct msc_slave_dev *fsg)
{
	unsigned char err = 0;

	msc_usb_string_free(strings);

	if(fsg->luns){
		USB_OS_FREE(fsg->luns);
		fsg->luns = NULL;
	}

	USB_OS_SemDel(fsg->thread_event, USB_OS_SEMI_DEL_ALWAYS, &err);
	USB_OS_SemDel(fsg->thread_notifier, USB_OS_SEMI_DEL_ALWAYS, &err);

	USB_OS_FREE(fsg);

	fsg = NULL;
}

/*
*******************************************************
* msc注册
*
*******************************************************
*/
static int  msc_init(void)
{
	int	rc;
	struct msc_slave_dev	*fsg;

	_init_structs();

	if ((rc = fsg_alloc()) != 0){
		return rc;
	}
	fsg = the_fsg;

	//向gadget注册功能驱动
	if ((rc = usb_gadget_register_func_driver(&fsg_driver)) != 0) {
		fsg_free(fsg);
		return rc;
	}
	usb_atomic_set_bit(MSC_ATOMAIC_BITFLAGS_REGISTERED, &fsg->atomic_bitflags);

	//Tell the thread to start working
	USB_OS_SemPost(fsg->thread_notifier);

	return 0;
}

/*
*************************************************************
* msc注销
*judge the thread had unregister the function driver or not,
*if not unregister it.
*************************************************************
*/
static s32  msc_cleanup(void)
{
	struct msc_slave_dev	*fsg = the_fsg;
	u8  ret = 0;

	/* Unregister the driver iff the thread hasn't already done so */
	if (usb_atomic_test_and_clear_bit(MSC_ATOMAIC_BITFLAGS_REGISTERED, &fsg->atomic_bitflags)){
		usb_gadget_unregister_func_driver(&fsg_driver);

		// Wait for the thread to finish up
		USB_OS_SemPend(fsg->thread_notifier, 0,&ret);
		close_all_backing_files(fsg);
		fsg_free(fsg);

		return 0;
	}

	// Wait for the thread to finish up
	USB_OS_SemPend(fsg->thread_notifier, 0,&ret);
	close_all_backing_files(fsg);
	fsg_free(fsg);

	return -1;
}

s32 func_msc_open(void)
{
	return 0;
}

s32 func_msc_close(void)
{
	return 0;
}

s32 func_msc_read(void)
{
	return 0;
}

s32 func_msc_write(void)
{
	return 0;
}

/*
*********************************************************************
*                     func_msc_ioctl
*
* Description:
*    控制函数
*
* Parameters:
*    cmd		命令号
*    aux		命令参数
*    pbuffer	需要交换的数据buffer地址
*
* Return value:
*    0:  成功
*   !0:  失败
*
* note:
*    在gadget 注销msc 时调用
*
*    aux = 0, d:\\, 本地盘
*    aux = 1, e:\\, 本地盘
*    aux = 2, f:\\, 外部盘
*
*********************************************************************
*/
s32 func_msc_ioctl(__s32 cmd, __s32 aux, void *pbuffer)
{
	struct msc_slave_dev  *fsg = the_fsg;
	struct lun   *curlun = NULL;
	char *buff = (char *)pbuffer;
	int  ret = 0;

	//内部调试，不挂任何分区
#ifdef    USBD_TEST_EMPTY_LUN
	return 0;
#endif

#ifdef  USBD_TEST_ONE_LUN
	if(aux != 1){
		return 0;
	}else{
		aux = 0;
	}
#endif

	if(udisk_info.mode == UDISK_MODE_MOUNT_EXTERN_DISK){ /* 只挂载外部盘 */
		if(aux == 0){
			DMSG_INFO("USBD: special mode, only mount extern disk, (aux = %d)\n", aux);
			return 0;
		}else{
			aux = 0;
		}
	}else if(udisk_info.mode == UDISK_MODE_MOUNT_LOCAL_DISK){
		if(aux > 1){  /* 只挂载本地盘 */
			DMSG_INFO("USBD: special mode, only mount local disk, (aux = %d)\n", aux);
			return 0;
		}
	}

	switch (cmd)
	{
		case DRV_CMD_PLUGIN:
			{
#ifdef MEDIA_USE_APPLAYER_SEND_DATA
				{
					extern __dev_devop_t  virtual_disk_dev_op;
					extern dev_virtual_disk_t virtual_disk;
					memset(&virtual_disk, 0x00, sizeof(virtual_disk));
					virtual_disk_hReg = esDEV_DevReg(DEV_CLASS_USBD, USBD_VIRTUAL_DISK_NAME, &virtual_disk_dev_op, &virtual_disk);
				}
#endif
				if((aux >= 0)&&(aux < mod_data.nluns) && ((&fsg->luns[aux])->registered == 0))
				{
					//保存lun信息
					save_partition(&part_manager, buff, aux);

					//保存分区信息到没有被打开的分区管理数组里面
					{
						__target_para_t target;

						USB_OS_MEMSET(&target, 0, sizeof(__target_para_t));
						esKSRV_GetTargetPara(&target);
						if(target.debugenable == EPDK_TRUE){
							if(aux != 0){   //d盘不挂载
								save_not_mount_part(&part_manager, buff, aux);
								part_callback(USB_PART_MOUNT); //加载卡
							}else{
								//挂载d盘
								open_partition(fsg, buff, aux);

								//挂载Z盘
								save_partition(&part_manager, "E:\\", (mod_data.nluns - 1));
								open_partition(fsg, "E:\\", (mod_data.nluns - 1));
							}

							//try盘也算加载成功，直接返回成功
							return 0;
						}else if(target.debugenable == EPDK_FALSE){
							save_not_mount_part(&part_manager, buff, aux);
							part_callback(USB_PART_MOUNT);  //加载卡

							//try盘也算加载成功，直接返回成功
							return 0;
						}else{
							DMSG_PANIC("ERR: unkown target.debugenable\n");
						}
					}
				}

				if((aux < 0) || (aux >= mod_data.nluns)){
					DMSG_PANIC("usbd DRV_CMD_PLUGIN aux(%x) error, aux must between 0~%d\n",
							   aux, mod_data.nluns);
				}else{
					DMSG_PANIC("usbd DRV_CMD_PLUGIN, device %s had already open\n", buff);
				}

				return -1;
			}

		case DRV_CMD_PLUGOUT:
			{
#ifdef MEDIA_USE_APPLAYER_SEND_DATA
				{
					if (virtual_disk_hReg)
					{
						ret = esDEV_DevUnreg(virtual_disk_hReg);
					    if (ret < 0)
					    {
					        __err("esDEV_DevUnreg fail!\n");
					    }
				    	virtual_disk_hReg = NULL;
					}
				}
#endif				
				//在u盘弹出的时候，lun已经关闭了
				if((&fsg->luns[aux])->registered == 0){
					if(is_partition_valid(&part_manager, aux)){
						DMSG_INFO("INFO: partition(%d) is kick out by pc\n", aux);
						return 0;
					}else{
						DMSG_PANIC("WRN: partition(%d) is not open\n", aux);
					   return -1;
					}
				}

				if((aux >= 0)&&(aux < mod_data.nluns)){
					curlun = &fsg->luns[aux];
					ret = close_backing_file(curlun);
					if(ret == 0){
						curlun->sense_data = SS_MEDIUM_NOT_PRESENT; //媒体不存在
						//真正的释放了分区，才去处理分区管理
						#ifdef  USBD_PARTITION_MANAGER
							free_partition(&part_manager, aux);
						#endif
						break;
					}
				}

				if((aux < 0)&&(aux >= mod_data.nluns)){
					DMSG_PANIC("usbd DRV_CMD_PLUGOUT aux(%x) error, aux must between 0~%d\n",
							   aux, (mod_data.nluns - 1));
				}

				return -1;
			}

		default:
			break;
	}

	return 0;
}

s32 func_msc_init(void)
{
	s32 ret = 0;

	/* 向app发送PlugIn消息 */
	//SendPlugIn2App();

	set_udisk_status(UDISK_STATUS_INSERT);

	/* 打开hwsc设备 */
	init_usbm_op();

	get_usbd_info_init();
	USB_OS_MEMSET(&udisk_info, 0, sizeof(reg_udisk_info_t));
	get_udisk_info(&udisk_info);

	/* 注册U盘设备 */
	if(usbd_udisk_init() != EPDK_OK){
		DMSG_PANIC("ERR: usbd_udisk_init failed\n");
		ret = -1;
		goto ERR0;
	}

	if(msc_init() != 0){
		DMSG_PANIC("ERR: msc_init failed\n");
		goto ERR1;
	}

#ifdef    USBD_UPDATE_MODE
	//--<1-3>--加载update模块
	llp_init();
	if(session_init() != 0){
		DMSG_PANIC("ERR: session_init failed\n");
		ret = -1;
		goto ERR2;
	}
#endif
#ifdef USBD_VIRTUAL_ONE_DISK_LUN
	{
		fat_virtual_disk_init();
		save_partition(&part_manager, USBD_VIRTUAL_DISK_NAME, mod_data.nluns - 1);
		save_not_mount_part(&part_manager, USBD_VIRTUAL_DISK_NAME, mod_data.nluns - 1);
	} 	
#endif
	return 0;

ERR2:
#ifdef    USBD_UPDATE_MODE
	llp_exit();
	session_exit();
#endif
	msc_cleanup();
ERR1:
	usbd_udisk_exit();
ERR0:
	exit_usbm_op();
	get_usbd_info_exit();

	return ret;
}

s32 func_msc_exit(void)
{
	set_udisk_status(UDISK_STATUS_REMOVE);
#ifdef USBD_VIRTUAL_ONE_DISK_LUN
	{
		fat_virtual_disk_deinit();
	}	
#endif
#ifdef    USBD_UPDATE_MODE
	//--<1>--卸载update模块
	session_exit();
#endif

	/* 注销U盘设备 */
	usbd_udisk_exit();

	/* 关闭hwsc设备 */

	get_usbd_info_exit();

	if(msc_cleanup() != 0){
		DMSG_PANIC("ERR: msc_cleanup failed\n");

		return -1;
	}

	/* 向app发送PlugOut消息 */
	if(IsSendPlugin){
		SendPlugOut2App();
		IsSendPlugin = 0;
	}

	exit_usbm_op();
	return 0;
}

