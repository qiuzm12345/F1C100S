#include <string.h>
#include "usbd_to_usbm.h"
#include "usb_slave_cdc.h"
#include "get_udisk_info.h"

#define DRIVER_VENDOR_ID            0x0525
#define DRIVER_PRODUCT_ID           0xA4A7

#define DRIVER_MANUFACTURER        "AllWinner Developer"         /* 厂商信息     */
#define DRIVER_PRODUCT             "Cdc Device"   /* 产品信息     */
#define DRIVER_VERSION             "20080411"              /* 产品序列号   */
#define USB_DEVICE_STRING_NUMBER                   6
#define USB_DEVICE_STRING_MAX_SERIAL_STRING_LEN    128

__packed struct cdc_IAD_Descriptor {
    u8  bLength ;//              0x08        //描述符大小
    u8  bDescriptorType;//          0x0B        //IAD描述符类型
    u8  bFirstInterface;//        0x00        //起始接口
    u8  bInterfaceCount;//        0x02        //接口数
    u8  bFunctionClass;//        0x0E        //类型代码
    u8  bFunctionSubClass;//        0x03        //子类型代码
    u8  bFunctionProtocol;//      0x00        //协议代码
    u8  iFunction;//        0x04        //描述字符串索引
};

__packed struct cdc_header_functional_descriptor {
	u8  bFunctionLength;
	u8  bDescriptorType;
	u8  bDescriptorSubType;
	u16  bcdCDC;
};

__packed struct cdc_ctrl_management_descriptor {
	u8  bFunctionLength;
	u8  bDescriptorType;
	u8  bDescriptorSubType;
	u8  bmCapabilities;
};

__packed struct cdc_union_functional_descriptor {
	u8  bFunctionLength;
	u8  bDescriptorType;
	u8  bDescriptorSubType;
	u8  bControlInterface;
	u8  bSubordinateInterface[1];
};

__packed struct cdc_call_functional_descriptor {
	u8  bFunctionLength;
	u8  bDescriptorType;
	u8  bDescriptorSubType;
	u8  bmCapabilities;
	u8  bDataInterface;
};

__packed struct cdc_line_coding_descriptor {
	u32  dwDTERate;
	u8  bCharFormat;
	u8  bParityType;
	u8  bDataBits;
};

#ifndef offsetof
#define offsetof(type, member) ((long) &((type *) 0)->member)
#endif

/*
#define hid_container_of(ptr, type, member) ({                      \
const typeof( ((type *)0)->member ) *__mptr = (ptr);    \
(type *)( (char *)__mptr - offsetof(type,member) );})
*/

#define cdc_container_of(ptr, type, member)     (type *)( (char *)ptr - offsetof(type,member) )

//#define hid_container_of(ptr, type, member) 	(type *)(ptr)
#define cdc_list_entry(ptr, type, member) \
    cdc_container_of(ptr, type, member)
#define cdc_list_first_entry(ptr, type, member) \
    cdc_list_entry((ptr)->next, type, member)
	
static int cdc_device_ok = 0;
static int cdc_device_open_status = 0;
static __usbcdc_drv_t usbcdcdrv;
static char longname[]     = DRIVER_PRODUCT;
static char manufacturer[] = DRIVER_MANUFACTURER;
static char serial[]       = DRIVER_VERSION;
static reg_udisk_info_t cdc_info;
static struct usb_string cdc_strings[USB_DEVICE_STRING_NUMBER];
static struct f_cdc the_cdc;
static struct usb_gadget_strings cdc_stringtab =
{
    0x0409,     // en-us
    cdc_strings,
};

static struct usb_device_descriptor cdc_device_desc =
{
    sizeof(struct usb_device_descriptor),
    USB_DT_DEVICE,

    0x0200,
    USB_CLASS_PER_INTERFACE,
    0,
    0,

    64,
    //The next three values can be overridden by module parameters
    DRIVER_VENDOR_ID,       //idVendor
    DRIVER_PRODUCT_ID,      //idProduct
    0,//0xffff,                 //bcdDevice

    STRING_MANUFACTURER,    //iManufacturer
    STRING_PRODUCT,         //iProduct
    STRING_SERIAL,          //iSerialNumber
    1                       //bNumConfigurations
};

static struct usb_config_descriptor usb_other_config_desc = {
	USB_DT_CONFIG_SIZE,
	USB_DT_OTHER_SPEED_CONFIG,
	0x43, /* FIXME */
	2,
	1,
	0,
	0xc0,
	0xFA /* 200mA */
};
static struct cdc_IAD_Descriptor cdc_iad_desc ={
    0x08,
    0x0b,//          0x0B        //IAD描述符类型
    0x00,//        0x00        //起始接口
    0x02,//        0x02        //接口数
    0x02,//        0x0E        //类型代码
    0x02,//        0x03        //子类型代码
    0x01,//      0x00        //协议代码
    0x00 //        0x04        //描述字符串索引
};

static struct usb_interface_descriptor usb_interface_desc = {
	USB_DT_INTERFACE_SIZE,
	USB_DT_INTERFACE,
	0x0,
	0x0,
	1,
	USB_CLASS_COMM, /* HID class */
	0x02, /* SCSI Transparent Subclass */
	0x01, 
	STRING_CTRL_INTERFACE
};

static struct cdc_header_functional_descriptor cdc_header_desc = {
	0x05,
	0x24,
	0x00,
	0x0110
};



static struct cdc_ctrl_management_descriptor cdc_ctrl_desc = {
	0x04,
	0x24,
	0x02,
	0x02
};

static struct cdc_union_functional_descriptor cdc_union_desc = {
	0x05,
	0x24,
	0x06,
	0x00,
	{0x01},
};

static struct cdc_call_functional_descriptor cdc_call_desc = {
	0x05,
	0x24,
	0x01,
	0x00,
	0x01
};

static struct usb_endpoint_descriptor usb_ctrl_endpoint_in = {//not used this ep,just for enum
	USB_DT_ENDPOINT_SIZE,
	USB_DT_ENDPOINT,
	0x3 | USB_DIR_IN,
	USB_ENDPOINT_XFER_INT,
	0x0010, /* 8 Bytes */
	10
};

static struct usb_interface_descriptor cdc_interface_desc = {
	USB_DT_INTERFACE_SIZE,
	USB_DT_INTERFACE,
	0x1,
	0x0,
	2,
	USB_CLASS_CDC_DATA,
	0x00,
	0x00, 
	STRING_INTERFACE
};


static struct usb_endpoint_descriptor cdc_hs_endpoint_out = {
	USB_DT_ENDPOINT_SIZE,
	USB_DT_ENDPOINT,
	USB_DIR_OUT,
	USB_ENDPOINT_XFER_BULK,
	0x200,
	0
};

static struct usb_endpoint_descriptor cdc_hs_endpoint_in = {
	USB_DT_ENDPOINT_SIZE,
	USB_DT_ENDPOINT,
	USB_DIR_IN,
	USB_ENDPOINT_XFER_BULK,
	0x200,
//	0x40,
	0
};

static struct usb_qualifier_descriptor cdc_devQualifyDesc = {
	sizeof cdc_devQualifyDesc,
	USB_DT_DEVICE_QUALIFIER,
	0x0200,
	0xff,
	0x00,
	0xff,
	0x40,
	0x01,
	0x00
};
static struct cdc_line_coding_descriptor cdc_line_coding= {
	115200,
	0,
	0,
	8
};

static const struct usb_descriptor_header *cdc_hs_function[] =
{
	(struct usb_descriptor_header *) &cdc_iad_desc,
    (struct usb_descriptor_header *) &usb_interface_desc,
	(struct usb_descriptor_header *) &cdc_header_desc,
	(struct usb_descriptor_header *) &cdc_ctrl_desc,
	(struct usb_descriptor_header *) &cdc_union_desc,
	(struct usb_descriptor_header *) &cdc_call_desc,
	(struct usb_descriptor_header *) &usb_ctrl_endpoint_in,
	(struct usb_descriptor_header *) &cdc_interface_desc,
    (struct usb_descriptor_header *) &cdc_hs_endpoint_out,
    (struct usb_descriptor_header *) &cdc_hs_endpoint_in,
    NULL,
};

/* 向app发送PlugIn消息 */
static void CdcSendPlugIn2App(void)
{
    __epos_kmsg_t   *msg = NULL;
    /* msg must alloc memory by balloc function     */
    msg = (__epos_kmsg_t *)esMEMS_Balloc(sizeof(__epos_kmsg_t));

    if (!msg)
    {
        __err("balloc fail!");
        return;
    }

    msg->target       = KMSG_TGT_BROADCST;
    msg->message      = KMSG_VAL_DEV_PLUGIN;
    msg->prio         = KMSG_PRIO_LOW;
    msg->l.para       = KMSG_VAL_DEV_USBD;
    DMSG_INFO("ERR: send plugin msg to app");
    esKSRV_SendMsgEx((void *)msg);
}

/* 向app发送PlugOut消息 */
static void  CdcSendPlugOut2App(void)
{
    __epos_kmsg_t         *msg = NULL;
    /* msg must alloc memory by balloc function     */
    msg = (__epos_kmsg_t *)esMEMS_Balloc(sizeof(__epos_kmsg_t));

    if (!msg)
    {
        __err("balloc fail!");
        return;
    }

    msg->target       = KMSG_TGT_BROADCST;
    msg->message      = KMSG_VAL_DEV_PLUGOUT;
    msg->prio         = KMSG_PRIO_LOW;
    msg->l.para       = KMSG_VAL_DEV_USBD;
    DMSG_INFO("ERR: send plugout msg to app");
    esKSRV_SendMsgEx((void *)msg);
}
static void Cdc_ep0_complete(struct usb_ep *ep, struct usb_request *req)
{
    struct f_cdc    *cdc = (struct f_cdc *)ep->driver_data;

	USB_CDC_DEBUG("here\n");
    if (req->status || req->actual != req->length)
    {
        USB_CDC_DEBUG("ERR: transfer failed, status(%d), want(%d), real(%d)\n", req->status, req->actual, req->length);
    }

    if (req->status == -ECONNRESET)         // Request was cancelled
    {
        usb_ep_fifo_flush(ep);
    }

    if (req->status == 0 && req->context)
    {
        ((cdc_routine_t)(req->context))(cdc);
    }
}

static void cdc_unbind(struct usb_gadget *gadget)
{
	__u8 error = 0;
    int Index = 0;
    struct f_cdc *cdc = &the_cdc;

	USB_CDC_DEBUG("here");
    /* disable/free request and end point */
	if (cdc->ep0req) {
	    usb_ep_dequeue(cdc->ep0, cdc->ep0req);
	}
	if (cdc->ep0req && cdc->ep0req->buf && cdc->ep0req->dma) {
    	usb_ep_free_buffer(cdc->ep0, cdc->ep0req->buf, (void *)(cdc->ep0req->dma), CDC_EP0_BUFSIZE);
	}
	if (cdc->ep0req) {
    	usb_ep_free_request(cdc->ep0, cdc->ep0req);		
		cdc->ep0req = NULL;
	}

    usb_ep_disable(cdc->in_ep);
	for (Index = 0; Index < CDC_IN_REQ_COUNT; Index++)
    {
    	if (cdc->in_req[Index].usb_req != NULL) {
        	usb_ep_dequeue(cdc->in_ep, cdc->in_req[Index].usb_req);
		}
		if (cdc->in_req[Index].buf != NULL) {
        	usb_ep_free_buffer(cdc->in_ep, cdc->in_req[Index].buf, (void *)(cdc->in_req[Index].dma), USB_CDC_SEND_MAX_BUFF_LEN);
			cdc->in_req[Index].buf = NULL;
			if (cdc->in_req[Index].usb_req) {
				cdc->in_req[Index].usb_req->buf = NULL;
			}
		}
		if (cdc->in_req[Index].usb_req != NULL) {
        	usb_ep_free_request(cdc->in_ep, cdc->in_req[Index].usb_req);
			cdc->in_req[Index].usb_req = NULL;
		}
    }

	esKRNL_SemPend(cdc->write_lock, 0, &error);
	while(!list_empty(&cdc->free_in_req))
	{
		struct f_cdc_req *req = NULL;
		USB_CDC_DEBUG("!list_empty(&cdc->completed_out_req)\n");

		req = cdc_list_first_entry(&cdc->free_in_req, struct f_cdc_req, list);
		list_del(&req->list);
	}
	esKRNL_SemPost(cdc->write_lock);
	
    usb_ep_disable(cdc->out_ep);
    for (Index = 0; Index < CDC_OUT_REQ_COUNT; Index++)
    {
    	if (cdc->out_req[Index].usb_req != NULL) {
        	usb_ep_dequeue(cdc->out_ep, cdc->out_req[Index].usb_req);
		}
		if (cdc->out_req[Index].buf != NULL) {
        	usb_ep_free_buffer(cdc->out_ep, cdc->out_req[Index].buf, (void *)(cdc->out_req[Index].dma), USB_CDC_RECV_MAX_BUFF_LEN);
			cdc->out_req[Index].buf = NULL;
			if (cdc->out_req[Index].usb_req) {
				cdc->out_req[Index].usb_req->buf = NULL;
			}			
		}
		if (cdc->out_req[Index].usb_req != NULL) {
        	usb_ep_free_request(cdc->out_ep, cdc->out_req[Index].usb_req);
			cdc->out_req[Index].usb_req = NULL;
		}
    }

	esKRNL_SemPend(cdc->read_lock, 0, &error);
	while(!list_empty(&cdc->completed_out_req))
	{
		struct f_cdc_req *req = NULL;
		USB_CDC_DEBUG("!list_empty(&cdc->completed_out_req)\n");

		req = cdc_list_first_entry(&cdc->completed_out_req, struct f_cdc_req, list);
		list_del(&req->list);
	}
	esKRNL_SemPost(cdc->read_lock);

	esKRNL_SemDel(the_cdc.read_lock, OS_DEL_ALWAYS, &error);
	esKRNL_SemDel(the_cdc.write_lock, OS_DEL_ALWAYS, &error);	
}
static void cdc_disconnect(struct usb_gadget *gadget)
{
	USB_CDC_DEBUG("here");
	return;
}
static void cdc_suspend(struct usb_gadget *gadget)
{
	USB_CDC_DEBUG("here");
	return;
}

static void cdc_resume(struct usb_gadget *gadget)
{
	USB_CDC_DEBUG("here");
	return;
}
static int cdc_bind(struct usb_gadget *gadget)
{
    int status = 0, Index = 0;
    struct usb_ep       *ep;
    struct f_cdc       *cdc = &the_cdc;
    struct usb_request  *req = NULL;

	USB_CDC_DEBUG("here");
    cdc->gadget = gadget;
    cdc->ep0 = gadget->ep0;
    cdc->ep0->driver_data = &the_cdc;

    //--<5>--清除与ep 匹配的驱动
    usb_ep_autoconfig_reset(gadget);
    status = -ENODEV;

	/* allocate instance-specific endpoints */
    ep = usb_ep_autoconfig(gadget, &cdc_hs_endpoint_in);
    if (!ep)
    {
        USB_CDC_DEBUG("usb_ep_autoconfig Fail\n");
        goto autoconf_fail;
    }
    ep->driver_data = cdc;
    cdc->in_ep = ep;
	
	ep = usb_ep_autoconfig(gadget, &cdc_hs_endpoint_out);
    if (!ep)
    {
        USB_CDC_DEBUG("usb_ep_autoconfig Fail\n");
        goto autoconf_fail;
    }
    ep->driver_data = cdc;
    cdc->out_ep = ep;
	
    /* preallocate request and buffer */
    status = -ENOMEM;
    cdc->ep0req = req = usb_ep_alloc_request(cdc->ep0, 0);
    if (!req)
    {
        USB_CDC_DEBUG("usb_ep_alloc_request fail\n");
        goto fail;
    }

    req->buf = usb_ep_alloc_buffer(cdc->ep0, CDC_EP0_BUFSIZE, &req->dma, 0);
    if (!req->buf)
    {
        USB_CDC_DEBUG("usb_ep_alloc_buffer fail\n");
        goto fail;
    }
    req->complete = Cdc_ep0_complete;
	
	USB_OS_MEMSET(cdc->in_req, 0x00, CDC_IN_REQ_COUNT*sizeof(struct f_cdc_req));
	for (Index = 0; Index < CDC_IN_REQ_COUNT; Index++) {
		cdc->in_req[Index].buf = usb_ep_alloc_buffer(cdc->in_ep, USB_CDC_SEND_MAX_BUFF_LEN, &cdc->in_req[Index].dma, 0);
		USB_OS_MEMSET(cdc->in_req[Index].buf, 0x00, USB_CDC_SEND_MAX_BUFF_LEN);
		cdc->in_req[Index].usb_req = NULL;
		cdc->in_req[Index].pos = 0;
	}
	INIT_LIST_HEAD(&cdc->free_in_req);

	USB_OS_MEMSET(cdc->out_req, 0x00, CDC_OUT_REQ_COUNT*sizeof(struct f_cdc_req));
	for (Index = 0; Index < CDC_OUT_REQ_COUNT; Index++) {
		cdc->out_req[Index].buf = usb_ep_alloc_buffer(cdc->out_ep, USB_CDC_RECV_MAX_BUFF_LEN, &cdc->out_req[Index].dma, 0);
		USB_OS_MEMSET(cdc->out_req[Index].buf, 0x00, USB_CDC_RECV_MAX_BUFF_LEN);
		cdc->out_req[Index].usb_req = NULL;
		cdc->out_req[Index].pos = 0;
	}
	INIT_LIST_HEAD(&cdc->completed_out_req);
    cdc->read_lock = esKRNL_SemCreate(1);
    cdc->write_lock = esKRNL_SemCreate(1);	
    USB_CDC_DEBUG("bind end\n");
    return 0;
autoconf_fail:
    status = -ENOTSUPP;
    return status;
fail:
    //ERROR(f->config->cdev, "cdc_bind FAILED\n");
    cdc_unbind(gadget);
    return status;
}
static int cdc_class_setup(struct usb_gadget *gadget, const struct usb_ctrlrequest *ctrl)
{
    struct usb_request  *req = the_cdc.ep0req;
    int status = 0;
	__u16 length = 0;

    USB_CDC_DEBUG("%s crtl_request : bRequestType:0x%x bRequest:0x%x "
              "Value:0x%x, wIndex:0x%x, wLength:0x%x\n", ctrl->bRequestType, ctrl->bRequest, ctrl->wValue, ctrl->wIndex, ctrl->wLength);
    switch (ctrl->bRequest)
    {
		case CDC_GET_LINE_CODING:
			length = min(sizeof(cdc_line_coding), ctrl->wLength);
			USB_OS_MEMCPY(req->buf, (void *)(&cdc_line_coding), length);
			status = length;
			goto done;
		case CDC_SET_CONTROL_LINE_STATE:
			USB_CDC_DEBUG("CDC_SET_CONTROL_LINE_STATE\n");
			status = ctrl->wLength;
			goto done;
		case CDC_SET_LINE_CODING:
			USB_CDC_DEBUG("CDC_SET_LINE_CODING\n");
			status = ctrl->wLength;
			goto done;
		default:
			eLIBs_printf("cdc class not brequest: 0x%x\n", ctrl->bRequest);
			goto stall;
    }

stall:
    return -EOPNOTSUPP;

done:
    return status;
}
static int cdc_populate_config_buf(struct usb_gadget *gadget, u8 *buf, u8 type, unsigned index)
{
    int                 len;

	USB_CDC_DEBUG("here\n");
    if (index > 0)
    {
		USB_CDC_DEBUG("index:%d\n", index);
        return -EINVAL;
    }
    len = usb_gadget_config_buf(&usb_other_config_desc, buf, CDC_EP0_BUFSIZE, cdc_hs_function);
    ((struct usb_config_descriptor *) buf)->bDescriptorType = type;
	USB_CDC_DEBUG("len:%d\n", len);
    return len;
}
static void cdc_out_complete(struct usb_ep *ep, struct usb_request *finish_usb_req)
{
    u8 err = 0;
    struct f_cdc *cdc = (struct f_cdc *)ep->driver_data;
	struct f_cdc_req	*req = NULL;

	USB_CDC_DEBUG("%d\n", finish_usb_req->index);
//	eLIBs_printf("%s %d %d\n", __func__, __LINE__, finish_usb_req->index);
    if (finish_usb_req->status && finish_usb_req->status != -ECONNRESET)
    {
        eLIBs_printf("ERR: in transfer failed, status(%d), want(%d), real(%d)", finish_usb_req->status, finish_usb_req->length, finish_usb_req->actual);
    }

    if (finish_usb_req->status == -ECONNRESET)         // Request was cancelled
    {
		eLIBs_printf("finish_usb_req->status  %d\n", finish_usb_req->status);	
        usb_ep_fifo_flush(ep);    
	}	
	req = &cdc->out_req[finish_usb_req->index];
	INIT_LIST_HEAD(&req->list);
    esKRNL_SemPend(cdc->read_lock, 0, &err);
    list_add_tail(&req->list, &cdc->completed_out_req);
    esKRNL_SemPost(cdc->read_lock);
}

static void cdc_in_complete(struct usb_ep *ep, struct usb_request *finish_usb_req)
{
    u8 err = 0;
    struct f_cdc *cdc = (struct f_cdc *)ep->driver_data;
	struct f_cdc_req	*req = NULL;

	USB_CDC_DEBUG("index:%d\n", finish_usb_req->index);	
    if ((finish_usb_req->status && finish_usb_req->status != -ECONNRESET) || finish_usb_req->actual != finish_usb_req->length)
    {
        USB_CDC_DEBUG("ERR: in transfer failed, status(%d), want(%d), real(%d)", finish_usb_req->status, finish_usb_req->length, finish_usb_req->actual);
    }

    if (finish_usb_req->status == -ECONNRESET)         // Request was cancelled
    {
        usb_ep_fifo_flush(ep);    
	}
	req = &cdc->in_req[finish_usb_req->index];
	INIT_LIST_HEAD(&req->list);
    esKRNL_SemPend(cdc->write_lock, 0, &err);
    list_add_tail(&req->list, &cdc->free_in_req);
    esKRNL_SemPost(cdc->write_lock);	
}
static int cdc_alloc_request(struct f_cdc *cdc, struct usb_ep *ep, struct usb_request **preq)
{
    *preq = usb_ep_alloc_request(ep, 0);

    if (*preq)
    {
        return 0;
    }

    return -ENOMEM;
}

static int cdc_enable_endpoint(struct f_cdc *cdc, struct usb_ep *ep, const struct usb_endpoint_descriptor *d)
{
    int rc;
    ep->driver_data = cdc;
    rc = usb_ep_enable(ep, d);

    if (rc)
    {
        USB_CDC_DEBUG("PANIC : can't enable %s, result %d", ep->name, rc);
    }

    return rc;
}
static int cdc_ep0_queue(void)
{
    int rc;
    rc = usb_ep_queue(the_cdc.ep0, the_cdc.ep0req);
    if (rc != 0 && rc != -ESHUTDOWN)
    {
        USB_CDC_DEBUG("PANIC : error in submission: %s --> %d", the_cdc.ep0->name, rc);
    }
    return rc;
}

static int cdc_do_set_interface(struct f_cdc *cdc, int altsetting)
{
    int rc = 0, i = 0;
	u8 err = 0;
reset:
    for (i = 0; i < CDC_IN_REQ_COUNT; i++)
	{
		if (cdc->in_req[i].usb_req != NULL)
		{
			usb_ep_free_request(cdc->in_ep, cdc->in_req[i].usb_req);
			cdc->in_req[i].usb_req = NULL;
		}
	}

    for (i = 0; i < CDC_OUT_REQ_COUNT; i++)
	{
		if (cdc->out_req[i].usb_req != NULL)
		{
			usb_ep_free_request(cdc->out_ep, cdc->out_req[i].usb_req);
			cdc->out_req[i].usb_req = NULL;
		}
	}
	
    /* Disable the endpoints */
    if (cdc->cdc_out_enabled)
    {
        usb_ep_disable(cdc->out_ep);
        cdc->cdc_out_enabled = 0;
    }

    if (cdc->cdc_in_enabled)
    {
        usb_ep_disable(cdc->in_ep);
        cdc->cdc_in_enabled = 0;
    }

    if (altsetting < 0 || rc != 0)
    {
		eLIBs_printf("%s %d %s altsetting:%d rc:%d\n", __FILE__, __LINE__, __func__, altsetting, rc);
        return rc;
    }

    //ep使能，申请request
    if ((rc = cdc_enable_endpoint(cdc, cdc->in_ep, &cdc_hs_endpoint_in)) != 0)
    {
		eLIBs_printf("%s %d %s\n", __FILE__, __LINE__, __func__);	
        goto reset;
    }
    cdc->cdc_in_enabled = 1;
	INIT_LIST_HEAD(&cdc->free_in_req);
    for (i = 0; i < CDC_IN_REQ_COUNT; i++)
    {
	    if ((rc = cdc_alloc_request(cdc, cdc->in_ep, &cdc->in_req[i].usb_req)) != 0)
	    {
			eLIBs_printf("%s %d %s\n", __FILE__, __LINE__, __func__);	
	        goto reset;
	    }
		cdc->in_req[i].usb_req->index = i;
		cdc->in_req[i].usb_req->buf = cdc->in_req[i].buf;
		cdc->in_req[i].usb_req->complete = cdc_in_complete;
		cdc->in_req[i].usb_req->dma = cdc->in_req[i].dma;
		cdc->in_req[i].usb_req->length = 0;
		cdc->in_req[i].usb_req->actual = 0;
		INIT_LIST_HEAD(&cdc->in_req[i].list);
		esKRNL_SemPend(cdc->write_lock, 0, &err);
		list_add_tail(&cdc->in_req[i].list, &cdc->free_in_req);
		esKRNL_SemPost(cdc->write_lock);
    }
	
    if ((rc = cdc_enable_endpoint(cdc, cdc->out_ep, &cdc_hs_endpoint_out)) != 0)
    {
		eLIBs_printf("%s %d %s\n", __FILE__, __LINE__, __func__);	
        goto reset;
    }
    cdc->cdc_out_enabled = 1;
	INIT_LIST_HEAD(&cdc->completed_out_req);
    for (i = 0; i < CDC_OUT_REQ_COUNT; i++)
    {
        if ((rc = cdc_alloc_request(cdc, cdc->out_ep, &cdc->out_req[i].usb_req)) != 0)
        {
			eLIBs_printf("%s %d %s\n", __FILE__, __LINE__, __func__);	
            goto reset;
        }
		cdc->out_req[i].usb_req->index = i;
		cdc->out_req[i].usb_req->buf = cdc->out_req[i].buf;
        cdc->out_req[i].usb_req->complete = cdc_out_complete;
        cdc->out_req[i].usb_req->dma = cdc->out_req[i].dma;
        cdc->out_req[i].usb_req->length = cdc_hs_endpoint_out.wMaxPacketSize;
        cdc->out_req[i].usb_req->actual = 0;
		INIT_LIST_HEAD(&cdc->out_req[i].list);
    }
    return rc;
}

static int cdc_do_set_config(struct f_cdc *cdc, u8 new_config)
{
    int rc = 0;
    //--<1>--Disable interface
    USB_CDC_DEBUG("new_config:%d\n",  new_config);	
    the_cdc.config = new_config;
    USB_CDC_DEBUG("new_config:%d\n",  new_config);	
    if ((rc = cdc_do_set_interface(&the_cdc, 0)) != 0)
    {
        the_cdc.config = 0;    // Reset on errors
    }
    USB_CDC_DEBUG("new_config:%d\n",  new_config);	
    return rc;
}

static s32  cdc_do_get_status(const struct usb_ctrlrequest *ctrl, u8 *buff)
{
    s32  len = -1;

    if ((ctrl == NULL) || (buff == NULL))
    {
        USB_CDC_DEBUG("hid_do_get_status: input == NULL");
        return len;
    }

    switch (ctrl->bRequestType & USB_RECIP_MASK)
    {
        case  USBD_GET_STATUS_DEVICE:
            if (ctrl->wIndex != 0x00)
            {
                USB_CDC_DEBUG("hid_do_get_status: USBD_GET_STATUS_DEVICE wIndex is error, 0x%x", ctrl->wIndex);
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
            USB_CDC_DEBUG("hid_do_get_status: unkown bRequestType 0x%x", ctrl->bRequestType);
            return len;
    }

    return len;
}

static int cdc_standard_setup_req(struct f_cdc *cdc, const struct usb_ctrlrequest *ctrl)
{
    struct usb_request  *req = the_cdc.ep0req;
    int value = -EOPNOTSUPP;
    u16 w_index = le16_to_cpu(ctrl->wIndex);
    u16 w_value = le16_to_cpu(ctrl->wValue);
    u16 w_length = le16_to_cpu(ctrl->wLength);
    /* Usually this just stores reply data in the pre-allocated ep0 buffer,
     * but config change events will also reconfigure hardware. */
    USB_CDC_DEBUG("ctrl->bRequest:0x%x\n", ctrl->bRequest);
    switch (ctrl->bRequest)
    {
        case USB_REQ_GET_STATUS:
            //--<1>--请求的方向必须是设备到主机
            if (test_bit(ctrl->bRequestType, 7) == 0)
            {
                USB_CDC_DEBUG("USB_REQ_GET_STATUS: data is not device to host, bRequestType = 0x%x",
                          ctrl->bRequestType);
                break;
            }

            //--<2>--响应请求
            value = cdc_do_get_status(ctrl, (u8 *)(req->buf));
            break;

        case USB_REQ_GET_DESCRIPTOR:
            USB_CDC_DEBUG("w_value >> 8:0x%x\n", w_value >> 8);
            if (ctrl->bRequestType != (USB_DIR_IN | USB_TYPE_STANDARD | USB_RECIP_DEVICE) &&
                ctrl->bRequestType != (USB_DIR_IN | USB_TYPE_STANDARD | USB_RECIP_INTERFACE))
            {
                eLIBs_printf("w_value >> 8:0x%x not support\n", w_value >> 8);
                break;
            }

            USB_CDC_DEBUG("w_value >> 8:0x%x\n", w_value >> 8);
            switch (w_value >> 8)
            {
                case USB_DT_DEVICE:
					USB_CDC_DEBUG("USB_DT_DEVICE\n");
                    value = sizeof(cdc_device_desc);
                    USB_OS_MEMCPY(req->buf, (void *)(&cdc_device_desc), value);
					USB_CDC_DEBUG("USB_DT_DEVICE break\n");
                    break;
                case USB_DT_CONFIG:
                    value = cdc_populate_config_buf(the_cdc.gadget, req->buf, w_value >> 8, w_value & 0xff);
					USB_CDC_DEBUG("here\n");
                    break;

                case USB_DT_STRING:         /* wIndex == language code */
                    value = usb_gadget_get_string(&cdc_stringtab, w_value & 0xff, req->buf);
                    break;
				case USB_DT_DEVICE_QUALIFIER:
					USB_OS_MEMCPY(req->buf, (void*)&cdc_devQualifyDesc, min(sizeof(cdc_devQualifyDesc), ctrl->wLength));
					value = min(sizeof(cdc_devQualifyDesc), ctrl->wLength);
					break;
				case USB_DT_OTHER_SPEED_CONFIG:
					if(ctrl->wLength == usb_other_config_desc.bLength){
						USB_OS_MEMCPY(req->buf, (void*)&usb_other_config_desc, ctrl->wLength);
					}
					value = ctrl->wLength;
//					else if(ctrl->wLength == usb_other_config_desc.wTotalLength){
//						USB_OS_MEMCPY(req->buf, (void*)g_other_config_desc, ctrl->wLength);
//					}
					break;					
                default:
                    USB_CDC_DEBUG("w_value >> 8:%d not support\n", w_value >> 8);
                    break;
            }

            break; //USB_REQ_GET_DESCRIPTOR

        //--set config-- One config, two speeds
        case USB_REQ_SET_CONFIGURATION:
            USB_CDC_DEBUG("ctrl->bRequestType :0x%x\n", ctrl->bRequestType);
            if (ctrl->bRequestType != (USB_DIR_OUT | USB_TYPE_STANDARD | USB_RECIP_DEVICE))
            {
                break;
            }

            USB_CDC_DEBUG("w_value :0x%x\n", w_value);
            if (w_value == CDC_CONFIG_VALUE || w_value == 0)
            {
                the_cdc.new_config = w_value;
                cdc_do_set_config(&the_cdc, the_cdc.new_config);
                value = CDC_DELAYED_STATUS;
            }
			cdc_device_ok = 1;
			usbm_sendcmd(DEV_IOC_USR_HWSC_USB_CDC_START, 0, NULL);			
            break;

        //--get config--
        case USB_REQ_GET_CONFIGURATION:
            if (ctrl->bRequestType != (USB_DIR_IN | USB_TYPE_STANDARD | USB_RECIP_DEVICE))
            {
                break;
            }

            *(u8 *) req->buf = the_cdc.config;
            value = 1;
            break;

        case USB_REQ_SET_INTERFACE:
            USB_CDC_DEBUG("USB_REQ_SET_INTERFACE the_cdc.config:%d w_index:%d\n", the_cdc.config, w_index);
            if (ctrl->bRequestType != (USB_DIR_OUT | USB_TYPE_STANDARD | USB_RECIP_INTERFACE))
            {
                break;
            }

            if (the_cdc.config && w_index == 0)
            {
                /* Raise an exception to wipe out previous transaction
                     * state (queued bufs, etc) and install the new
                     * interface altsetting. */
                // raise_exception(fsg, FSG_STATE_INTERFACE_CHANGE);
                value = CDC_DELAYED_STATUS;
            }

            break;

        case USB_REQ_GET_INTERFACE:
            USB_CDC_DEBUG("USB_REQ_GET_INTERFACE\n");
            if (ctrl->bRequestType != (USB_DIR_IN | USB_TYPE_STANDARD |
                                       USB_RECIP_INTERFACE))
            {
                break;
            }

            if (!the_cdc.config)
            {
                break;
            }

            if (w_index != 0)
            {
                value = -EDOM;
                break;
            }

            *(u8 *) req->buf = 0;
            value = 1;
            break;

        default:
            eLIBs_printf("the setup request %d is not support.\n", ctrl->bRequest);
    }
	USB_CDC_DEBUG("here\n");
    return value;
}

static int cdc_setup(struct usb_gadget *gadget, const struct usb_ctrlrequest *ctrl)
{
    int         rc;
    int         w_length = le16_to_cpu(ctrl->wLength);

    USB_CDC_DEBUG("crtl_request : bRequestType:0x%x bRequest:0x%x wIndex:0x%x wValue:0x%x w_length:%d\n", ctrl->bRequestType, ctrl->bRequest, ctrl->wIndex, ctrl->wValue, w_length);
    the_cdc.ep0req->context = NULL;
    the_cdc.ep0req->length = 0;
    ++the_cdc.ep0_req_tag;     // Record arrival of a new request

    if ((ctrl->bRequestType & USB_TYPE_MASK) == USB_TYPE_CLASS)
    {
        rc = cdc_class_setup(gadget, ctrl);
    }
    else
    {
        rc = cdc_standard_setup_req(&the_cdc, ctrl);
    }

    /* Respond with data/status or defer until later? */
    //响应数据/ 状态阶段
	USB_CDC_DEBUG("rc:%d\n", rc);
    if (rc >= 0 && rc != CDC_DELAYED_STATUS)
    {
        rc = USB_MIN(rc, w_length);
        the_cdc.ep0req->length = rc;
        the_cdc.ep0req->zero = rc < w_length;
        the_cdc.ep0req_name = (ctrl->bRequestType & USB_DIR_IN ? "ep0-in" : "ep0-out");
		USB_CDC_DEBUG("here\n");
        rc = cdc_ep0_queue();
        if (rc != 0)
        {
            USB_CDC_DEBUG("PANIC: fsg_setup: ep0_queue failed (%d)", rc);
        }
    }
    USB_CDC_DEBUG("rc:%d\n", rc);
    /* Device either stalls (rc < 0) or reports success */
    return rc;
}

static struct usb_func_driver cdc_driver =
{
    "cdc Interface",
    USB_SPEED_HIGH,
    cdc_bind,
    cdc_unbind,
    cdc_setup,
    cdc_disconnect,
    cdc_suspend,
    cdc_resume,
};

__hdle UsbCdc_Dev_MOpen(void *open_arg, __u32 mode)
{
    int i = 0, rc = 0;
    struct f_cdc *cdc = &the_cdc;

	USB_CDC_DEBUG("%s start\n", __func__);
    if (!cdc_device_ok)
    {
        USB_CDC_DEBUG("usb cdc not ok\n");
        return (__hdle)0;
    }
	if (cdc_device_open_status)
	{
        USB_CDC_DEBUG("usb cdc opened\n");
        return (__hdle)0;
	}
    for (i = 0; i < CDC_OUT_REQ_COUNT; i++)
    {
        struct usb_request *req = cdc->out_req[i].usb_req;
        rc = usb_ep_queue(cdc->out_ep, req);
        if (rc != 0 && rc != -ESHUTDOWN)
        {
            USB_CDC_DEBUG("%s %d fail \n", cdc->out_ep->name, rc);
            return (__hdle)0;
        }
    }
	cdc_device_open_status = 1;
	USB_CDC_DEBUG("%s end\n", __func__);
    return (__hdle)&the_cdc;
}

__s32 UsbCdc_Dev_MClose(__hdle cdc_hdle)
{
    int Index = 0;
    struct f_cdc *cdc = &the_cdc;
	u8 err = 0;

    USB_CDC_DEBUG("here");
    for (Index = 0; Index < CDC_IN_REQ_COUNT; Index++)
    {
        usb_ep_dequeue(cdc->in_ep, cdc->in_req[Index].usb_req);
    }

	for (Index = 0; Index < CDC_OUT_REQ_COUNT; Index++)
    {
        usb_ep_dequeue(cdc->out_ep, cdc->out_req[Index].usb_req);
    }

	esKRNL_SemPend(cdc->read_lock, 0, &err);
	while(!list_empty(&cdc->completed_out_req))
	{
		struct f_cdc_req *req = NULL;
		USB_CDC_DEBUG("!list_empty(&cdc->completed_out_req)\n");

		req = cdc_list_first_entry(&cdc->completed_out_req, struct f_cdc_req, list);
		list_del(&req->list);
	}
	esKRNL_SemPost(cdc->read_lock);
	cdc_device_open_status = 0;
    return EPDK_OK;
}

__u32 UsbCdc_Dev_MRead(void *pdata, __u32 size, __u32 count, __hdle cdc_hdle)
{
    u8 err = 0;
    int ret = 0, actual_count = 0;
    struct f_cdc *cdc = &the_cdc;
    struct f_cdc_req *req = NULL;
    struct usb_request *usb_req = NULL;

	if (cdc_device_ok == 0) {
        USB_CDC_DEBUG("hid_device not ok\n");
        return 0;
	}
    if (pdata == NULL || count * size == 0)
    {
        USB_CDC_DEBUG("param error\n");
        return 0;
    }

	USB_CDC_DEBUG("count:%d\n", count);
    esKRNL_SemPend(cdc->read_lock, 0, &err);
    if (!list_empty(&cdc->completed_out_req))
    {
		req = cdc_list_first_entry(&cdc->completed_out_req, struct f_cdc_req, list);		
        esKRNL_SemPost(cdc->read_lock);
        usb_req = req->usb_req;

        USB_CDC_DEBUG("actual:%x\n", usb_req->actual);
        USB_CDC_DEBUG("pos:%x\n", req->pos);
        actual_count = USB_MIN(count*size, usb_req->actual - req->pos);
        USB_CDC_DEBUG("actual_count:%d\n", actual_count);
        USB_OS_MEMCPY(pdata, (void *)((__u32 *)(usb_req->buf) + req->pos), actual_count);
        req->pos += actual_count;

        if (req->pos == usb_req->actual)
        {
            esKRNL_SemPend(cdc->read_lock, 0, &err);
			req->pos = 0;
            list_del(&req->list);
            esKRNL_SemPost(cdc->read_lock);
            ret = usb_ep_queue(cdc->out_ep, usb_req);
            if (ret < 0)
            {
				eLIBs_printf("%s %d error %d ret:%d\n", __func__, __LINE__, usb_req->index, ret);
                return ret;
            }
        } else {
			eLIBs_printf("%s %d count:%d pos:%d actual:%d\n", __func__, __LINE__, size*count, req->pos, usb_req->actual);			
		}
		USB_CDC_DEBUG("actual_count:%d\n", actual_count);
        return actual_count;
    }
    else
    {
        USB_CDC_DEBUG("empty completed_out_req\n");
        esKRNL_SemPost(cdc->read_lock);
		USB_CDC_DEBUG("actual_count:%d\n", actual_count);
        return actual_count;
    }
}
__u32 UsbCdc_Dev_MWrite(const void *pdata, __u32 size, __u32 n, __hdle cdc_hdle)
{
    int ret = 0;
	__u8 err = 0;
	__u32 send_len = size*n;
    struct f_cdc *cdc = &the_cdc;
    struct f_cdc_req *req = NULL;
    struct usb_request *usb_req = NULL;

	if (cdc_device_ok == 0) {
        USB_CDC_DEBUG("hid_device not ok\n");
        return 0;
	}
	if (send_len == 0)
	{
        USB_CDC_DEBUG("send len is zero\n");
        return 0;
	}
retry:	
    esKRNL_SemPend(cdc->write_lock, 0, &err);
    if (!list_empty(&cdc->free_in_req))
    {
		req = cdc_list_first_entry(&cdc->free_in_req, struct f_cdc_req, list);		
        usb_req = req->usb_req;		
		list_del(&req->list);
        esKRNL_SemPost(cdc->write_lock);
		if (send_len > USB_CDC_SEND_MAX_BUFF_LEN)
		{
			usb_req->length = USB_CDC_SEND_MAX_BUFF_LEN;
			send_len -= USB_CDC_SEND_MAX_BUFF_LEN;
		} 
		else
		{
			usb_req->length = send_len;
			send_len = 0;
		}
		USB_OS_MEMSET(usb_req->buf, 0x00, USB_CDC_SEND_MAX_BUFF_LEN);
		USB_OS_MEMCPY(usb_req->buf, pdata, usb_req->length);
	    ret = usb_ep_queue(the_cdc.in_ep, usb_req);
	    if (ret < 0)
	    {
			eLIBs_printf("%s %d usb_ep_queue some error\n", __func__, __LINE__);
	        return ret;
	    }
		if (send_len != 0)
		{
			goto retry;
		}
	}
	else 
	{
//		eLIBs_printf("%s %d %s wait free req\n", __FILE__, __LINE__, __func__);
        esKRNL_SemPost(cdc->write_lock);
		esKRNL_TimeDly(1);
		goto retry;
	}
    return 0;
}
__s32 UsbCdc_Dev_MIoctrl(__hdle  cdc_hdle, __u32 cmd, __s32 aux, void *pbuffer)
{
    USB_CDC_DEBUG("here");
    return 0;
}

__dev_devop_t usbdcdc_dev_ops =
{
    UsbCdc_Dev_MOpen,
    UsbCdc_Dev_MClose,
    UsbCdc_Dev_MRead,
    UsbCdc_Dev_MWrite,
    UsbCdc_Dev_MIoctrl
};
static void cdc_usb_string_free(struct usb_string *str)
{
    if (str)
    {
        if (str[0].s)
        {
            USB_OS_FREE(str[0].s);
            str[0].s = NULL;
        }

        if (str[1].s)
        {
            USB_OS_FREE(str[1].s);
            str[1].s = NULL;
        }

        if (str[2].s)
        {
            USB_OS_FREE(str[2].s);
            str[2].s = NULL;
        }
    }

    return;
}

static __s32 cdc_usb_string_alloc(struct usb_string *str)
{
    USB_OS_MEMSET(str, 0, (sizeof(struct usb_string) * USB_DEVICE_STRING_NUMBER));

    //-------------------------------------------------------
    //
    //    初始化
    //
    //-------------------------------------------------------

    /* USB Manufacturer */
    str[0].s = (char *)USB_OS_MALLOC(USB_DEVICE_STRING_MAX_SERIAL_STRING_LEN);
    if (str[0].s == NULL)
    {
        USB_CDC_DEBUG("ERR: alloc str[0].s failed");
        goto failed_0;
    }

    USB_OS_MEMSET(str[0].s, 0, USB_DEVICE_STRING_MAX_SERIAL_STRING_LEN);
    str[0].id = STRING_MANUFACTURER;

    if (cdc_info.Manufacturer[0])
    {
        USB_OS_STRCPY(str[0].s, (const char *)cdc_info.Manufacturer);
    }
    else
    {
        USB_CDC_DEBUG("wrn: get Manufacturer from reg failed\n");
        USB_OS_STRCPY(str[0].s, manufacturer);
    }

    /* USB Product */
    str[1].s = (char *)USB_OS_MALLOC(USB_DEVICE_STRING_MAX_SERIAL_STRING_LEN);

    if (str[1].s == NULL)
    {
        USB_CDC_DEBUG("ERR: alloc str[1].s failed\n");
        goto failed_1;
    }

    USB_OS_MEMSET(str[1].s, 0, USB_DEVICE_STRING_MAX_SERIAL_STRING_LEN);
    str[1].id = STRING_PRODUCT;

    if (cdc_info.Product[0])
    {
        USB_OS_STRCPY(str[1].s, (const char *)cdc_info.Product);
    }
    else
    {
        USB_CDC_DEBUG("wrn: get Product from reg failed\n");
        USB_OS_STRCPY(str[1].s, longname);
    }

    /* USB Serial */
    str[2].s = (char *)USB_OS_MALLOC(USB_DEVICE_STRING_MAX_SERIAL_STRING_LEN);

    if (str[2].s == NULL)
    {
        USB_CDC_DEBUG("ERR: alloc str[2].s failed\n");
        goto failed_2;
    }

    USB_OS_MEMSET(str[2].s, 0, USB_DEVICE_STRING_MAX_SERIAL_STRING_LEN);
    str[2].id = STRING_SERIAL;

    if (cdc_info.Serial[0])
    {
        /* 只截取前面的 12 个字符串 */
        USB_OS_MEMCPY(str[2].s, cdc_info.Serial, 12);
    }
    else
    {
        USB_CDC_DEBUG("wrn: get Serial from reg failed\n");
        USB_OS_STRCPY(str[2].s, serial);
    }

    /* 修正 Serial , 加上随机数 */
    {
        __target_para_t target;
        USB_OS_MEMSET(&target, 0, sizeof(__target_para_t));
        esKSRV_GetTargetPara(&target);

        if (target.debugenable != EPDK_TRUE)
        {
            //USB_OS_STRCAT(str[2].s, "-");
            USB_OS_STRCAT(str[2].s, (const char *)cdc_info.udisk_serial);
        }
    }
    USB_CDC_DEBUG("USB Manufacturer = %s\n", str[0].s);
    USB_CDC_DEBUG("USB Product      = %s\n", str[1].s);
    USB_CDC_DEBUG("USB Serial       = %s\n", str[2].s);
    str[3].id = STRING_CONFIG;
    str[3].s  = "Self-powered";
    str[4].id = STRING_INTERFACE;
    str[4].s  = "Cdc Interface";	
    str[5].id = STRING_CTRL_INTERFACE;
    str[5].s  = "Cdc Control Interface";
    return 0;
failed_2:
    USB_OS_FREE(str[1].s);
failed_1:
    USB_OS_FREE(str[0].s);
failed_0:
    return -1;
}
void cdc_callback(u32  state)
{
    eLIBs_printf("%s %d %s\n", __FILE__, __LINE__, __func__);
    usbm_sendcmd(DEV_IOC_USR_HWSC_USB_CDC_REMOVE, 0, NULL);
}

static int cdc_init(void)
{
    int rc = 0;
    /* 打开hwsc设备 */
	USB_CDC_DEBUG("%s start\n", __func__);
    USB_OS_MEMSET(&the_cdc, 0x00, sizeof(struct f_cdc));
    init_usbm_op();

    get_usbd_info_init();
    get_udisk_info(&cdc_info);
    if (cdc_usb_string_alloc(cdc_strings) != 0)
    {
        USB_CDC_DEBUG("ERR: msc_usb_string_alloc failed");
        rc = -ENOMEM;
        return rc;
    }

    //向gadget注册功能驱动
    if ((rc = usb_gadget_register_func_driver(&cdc_driver)) != 0)
    {
		eLIBs_printf("%s %d %s\n", __FILE__, __LINE__, __func__);
        return rc;
    }

    usbcdcdrv.hReg = esDEV_DevReg("usbd", "cdc", &usbdcdc_dev_ops, (void *)0);
	if (!usbcdcdrv.hReg) {
		__err("esDEV_DevReg HID usbhid fail\n");
	}
    CdcSendPlugIn2App();
	USB_CDC_DEBUG("%s end\n", __func__);
    return 0;
}

s32 func_cdc_init(void)
{
    s32 ret = 0;

	USB_CDC_DEBUG("%s start\n", __func__);
	eLIBs_memset(&the_cdc, 0x00, sizeof(the_cdc));
    if (cdc_init() != 0)
    {
        USB_CDC_DEBUG("ERR: msc_init failed");
    }

	USB_CDC_DEBUG("%s end\n", __func__);
    return ret;
}

s32 func_cdc_exit(void)
{
    s32 ret = 0;

    CdcSendPlugOut2App();
    cdc_device_ok = 0;
	
	while (cdc_device_open_status) {
		eLIBs_printf("the device has been open, not close,can not exit\n");
		esKRNL_TimeDly(3);		  
	}
	if (usbcdcdrv.hReg)
	{
		ret = esDEV_DevUnreg(usbcdcdrv.hReg);
	    if (ret < 0)
	    {
	        __err("esDEV_DevUnreg fail!\n");
	    }
    	usbcdcdrv.hReg = NULL;
	}
    ret = usb_gadget_unregister_func_driver(&cdc_driver);
    if (ret < 0)
    {
        __err("usb_gadget_unregister_func_driver fail!\n");
    }
	cdc_usb_string_free(cdc_strings);
	get_usbd_info_exit();
	exit_usbm_op();
	USB_OS_MEMSET(&the_cdc, 0x00, sizeof(struct f_cdc));
    return ret;
}
s32 cdc_ioctrl(__s32 cmd, __s32 aux, void *pbuffer)
{
    return 0;
}

