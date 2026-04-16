#include <string.h>
#include "usbd_to_usbm.h"
#include "usb_slave_hid.h"
#include "get_udisk_info.h"

//#define  DRIVER_VENDOR_ID           0x15a2  /* 厂商ID */
//#define  DRIVER_PRODUCT_ID          0x0878  /* 产品ID */
#define DRIVER_VENDOR_ID            0x1F3A
#define DRIVER_PRODUCT_ID           0xEFA8

#define DRIVER_MANUFACTURER        "AllWinner Developer"         /* 厂商信息     */
#define DRIVER_PRODUCT             "HID Device"   /* 产品信息     */
#define DRIVER_VERSION             "20080411"              /* 产品序列号   */
#define USB_DEVICE_STRING_NUMBER                   6
#define USB_DEVICE_STRING_MAX_SERIAL_STRING_LEN    128
#ifndef offsetof
#define offsetof(type, member) ((long) &((type *) 0)->member)
#endif

/*
#define hid_container_of(ptr, type, member) ({                      \
const typeof( ((type *)0)->member ) *__mptr = (ptr);    \
(type *)( (char *)__mptr - offsetof(type,member) );})
*/

#define hid_container_of(ptr, type, member)     (type *)( (char *)ptr - offsetof(type,member) )

//#define hid_container_of(ptr, type, member) 	(type *)(ptr)
#define hid_list_entry(ptr, type, member) \
    hid_container_of(ptr, type, member)
#define hid_list_first_entry(ptr, type, member) \
    hid_list_entry((ptr)->next, type, member)
	
static int hid_device_ok = 0;
static int hid_device_open_status = 0;
static struct f_hidg the_hidg;
static __usbhid_drv_t           usbhiddrv;
static char longname[]     = DRIVER_PRODUCT;
static char manufacturer[] = DRIVER_MANUFACTURER;
static char serial[]       = DRIVER_VERSION;
static reg_udisk_info_t  Hid_info;
static struct usb_string hid_strings[USB_DEVICE_STRING_NUMBER];
static struct usb_gadget_strings hid_stringtab =
{
    0x0409,     // en-us
    hid_strings,
};

static struct hidg_func_descriptor ghid1_sound =
{
    0, /* No subclass */
    0, /* none */
    USB_HID_RECV_MAX_BUFF_LEN,
    28,
    {
        0x06, 0X01, 0Xff,   // Usage Page (Vendor-Defined 1)
        0x09, 0X01, // Usage (Vendor-Defined 1)
        0xa1, 0X01, // Collection (Application)
        0x85, 0x07, //Report ID (7)
        0x09, 0X01,   // Usage (Vendor-Defined 1)
        0x15, 0X00,   // Logical Minimum (0)
        0x26, 0xff, 0x00, // Logical Maximum (255)
#if USB_HID_RECV_MAX_BUFF_LEN == 1024        
        0x96, 0xff, 0x03, // Report Count (1023)
#else      
		0x96, 0xff, 0x01, // Report Count (511)
#endif        
        0x75, 0x08,   //  Report Size (8)
        0x81, 0x02,   //  Input (Data,Var,Abs,NWrp,Lin,Pref,NNul,Bit)
        0x09, 0X01,   // Usage (Vendor-Defined 1)
        0x91, 0X02,   //  Output (Data,Var,Abs,NWrp,Lin,Pref,NNul,NVol,Bit)
        0xc0        // END_COLLECTION
    }
};
/*-------------------------------------------------------------------------*/
/*                           Static descriptors                            */
//设备描述符
static struct usb_device_descriptor hid_device_desc =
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
//配置描述符
static struct usb_config_descriptor config_desc =
{
    sizeof(struct usb_config_descriptor),
    USB_DT_CONFIG,
    //wTotalLength computed by usb_gadget_config_buf()
    0,                      //modified later
    1,                      //bNumInterfaces
    HID_CONFIG_VALUE,           //bConfigurationValue
    STRING_CONFIG,          //iConfiguration
    USB_CONFIG_ATT_ONE,     //bmAttributes, bus_power
    250,                    //bMaxPower
};

//otg描述符
static struct usb_otg_descriptor otg_desc =
{
    sizeof(struct usb_otg_descriptor),  //bLength
    USB_DT_OTG,                         //bDescriptorType
    USB_OTG_SRP,                        //bmAttributes
};

static struct usb_interface_descriptor hidg_interface_desc =
{
    sizeof(struct usb_interface_descriptor),
    USB_DT_INTERFACE,
    0,
    0,
    2,
    USB_CLASS_HID,
	0,
	0,
	0,
    /* .bInterfaceSubClass  = DYNAMIC */
    /* .bInterfaceProtocol  = DYNAMIC */
    /* .iInterface      = DYNAMIC */
};

static usbHidDescriptor_t hidg_desc =
{
    sizeof(usbHidDescriptor_t),
    USB_HID_DT_HID,
    0x0111,
    0x00,
    0x1,
    {0},
    /*.desc[0].bDescriptorType  = DYNAMIC */
    /*.desc[0].wDescriptorLenght    = DYNAMIC */
};

/* High-Speed Support */

static struct usb_endpoint_descriptor hidg_hs_in_ep_desc =
{
    USB_DT_ENDPOINT_SIZE,
    USB_DT_ENDPOINT,
    USB_DIR_IN,
    USB_ENDPOINT_XFER_INT,
	0,
    /*.wMaxPacketSize   = DYNAMIC */
    0x1, /* FIXME: Add this field in the
                      * HID gadget configuration?
                      * (struct hidg_func_descriptor)
                      */
     0,
     0,
};

static struct usb_endpoint_descriptor hidg_hs_out_ep_desc =
{
    USB_DT_ENDPOINT_SIZE,
    USB_DT_ENDPOINT,
    USB_DIR_OUT,
    USB_ENDPOINT_XFER_INT,
    /*.wMaxPacketSize   = DYNAMIC */
	0,
	0x1, /* FIXME: Add this field in the
					   * HID gadget configuration?
					   * (struct hidg_func_descriptor)
					   */
    0,
    0,
};

static const struct usb_descriptor_header *hid_hs_function[] =
{
    (struct usb_descriptor_header *) &otg_desc,
    (struct usb_descriptor_header *) &hidg_interface_desc,
    (struct usb_descriptor_header *) &hidg_desc,
    (struct usb_descriptor_header *) &hidg_hs_in_ep_desc,
    (struct usb_descriptor_header *) &hidg_hs_out_ep_desc,
    NULL,
};

/* Full-Speed Support */

static struct usb_endpoint_descriptor hidg_fs_in_ep_desc =
{
    USB_DT_ENDPOINT_SIZE,
    USB_DT_ENDPOINT,
    USB_DIR_IN,
    USB_ENDPOINT_XFER_INT,
    0,
    /*.wMaxPacketSize   = DYNAMIC */
    0x1, /* FIXME: Add this field in the
                       * HID gadget configuration?
                       * (struct hidg_func_descriptor)
                       */
	0,
	0,

};

static struct usb_endpoint_descriptor hidg_fs_out_ep_desc =
{
    USB_DT_ENDPOINT_SIZE,
    USB_DT_ENDPOINT,
    USB_DIR_OUT,
    USB_ENDPOINT_XFER_INT,
    /*.wMaxPacketSize   = DYNAMIC */
	0,
    0x1, /* FIXME: Add this field in the
                       * HID gadget configuration?
                       * (struct hidg_func_descriptor)
                       */
	0,
	0,

};

static const struct usb_descriptor_header *hid_fs_function[] =
{
    (struct usb_descriptor_header *) &otg_desc,
    (struct usb_descriptor_header *) &hidg_interface_desc,
    (struct usb_descriptor_header *) &hidg_desc,
    (struct usb_descriptor_header *) &hidg_fs_in_ep_desc,
    (struct usb_descriptor_header *) &hidg_fs_out_ep_desc,
    NULL,
};
#ifdef  CONFIG_USB_GADGET_DUALSPEED
static struct usb_qualifier_descriptor dev_qualifier =
{
    sizeof dev_qualifier,       //bLength
    USB_DT_DEVICE_QUALIFIER,    //bDescriptorType

    0x0200,                     //bcdUSB
    USB_CLASS_PER_INTERFACE,    //bDeviceClass
    0,                          //bDeviceSubClass, modified later
    0,                          //bDeviceProtocol, modified later

    0,                          //bMaxPacketSize0
    1,                          //bNumConfigurations
    0                           //bRESERVED
};
#define HS_FUNCTION_PRE_EP_ENTRIES  2
/* Maxpacket and other transfer characteristics vary by speed. */
#define ep_desc(g,fs,hs)    (((g)->speed==USB_SPEED_HIGH) ? (hs) : (fs))
#else
#define ep_desc(g,fs,hs)    (fs)
#endif  //CONFIG_USB_GADGET_DUALSPEED

/* 向app发送PlugIn消息 */
static void HidSendPlugIn2App(void)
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
static void HidSendPlugOut2App(void)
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

/*
********************************************************************
*   ep_in请求完成后的回调函数
*
********************************************************************
*/
static void hid_set_report_complete(struct usb_ep *ep, struct usb_request *finish_usb_req)
{
    u8 err = 0;
    struct f_hidg *hidg = (struct f_hidg *)ep->driver_data;
	struct f_hidg_req	*req = NULL;

//	eLIBs_printf("%s %d %s index:%d, buf:0x%x\n", __FILE__, __LINE__, __func__, finish_usb_req->index, finish_usb_req->buf);	
    if ((finish_usb_req->status && finish_usb_req->status != -ECONNRESET) || finish_usb_req->actual != finish_usb_req->length)
    {
        USB_DEBUG("ERR: in transfer failed, status(%d), want(%d), real(%d)", finish_usb_req->status, finish_usb_req->length, finish_usb_req->actual);
    }

    if (finish_usb_req->status == -ECONNRESET)         // Request was cancelled
    {
        usb_ep_fifo_flush(ep);    
	}	
	req = &hidg->out_req[finish_usb_req->index];
	INIT_LIST_HEAD(&req->list);
    esKRNL_SemPend(hidg->read_lock, 0, &err);
    list_add_tail(&req->list, &hidg->completed_out_req);
    esKRNL_SemPost(hidg->read_lock);
//	eLIBs_printf("%s %d %s index:%d, buf:0x%x\n", __FILE__, __LINE__, __func__, finish_usb_req->index, finish_usb_req->buf);	
}

/*
********************************************************************
*   ep_in请求完成后的回调函数
*
********************************************************************
*/
static void hid_in_complete(struct usb_ep *ep, struct usb_request *finish_usb_req)
{
    u8 err = 0;
    struct f_hidg *hidg = (struct f_hidg *)ep->driver_data;
	struct f_hidg_req	*req = NULL;

//	eLIBs_printf("%s %d %s index:%d, buf:0x%x\n", __FILE__, __LINE__, __func__, finish_usb_req->index, finish_usb_req->buf);	
    if ((finish_usb_req->status && finish_usb_req->status != -ECONNRESET) || finish_usb_req->actual != finish_usb_req->length)
    {
        USB_DEBUG("ERR: in transfer failed, status(%d), want(%d), real(%d)", finish_usb_req->status, finish_usb_req->length, finish_usb_req->actual);
    }

    if (finish_usb_req->status == -ECONNRESET)         // Request was cancelled
    {
        usb_ep_fifo_flush(ep);    
	}
	req = &hidg->in_req[finish_usb_req->index];
	INIT_LIST_HEAD(&req->list);
    esKRNL_SemPend(hidg->write_lock, 0, &err);
    list_add_tail(&req->list, &hidg->free_in_req);
    esKRNL_SemPost(hidg->write_lock);	
//	eLIBs_printf("%s %d %s index:%d, buf:0x%x\n", __FILE__, __LINE__, __func__, finish_usb_req->index, finish_usb_req->buf);	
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
static void hid_usb_string_free(struct usb_string *str)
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

/*
*********************************************************************
*                     hid_usb_string_alloc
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
static __s32 hid_usb_string_alloc(struct usb_string *str)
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
        USB_DEBUG("ERR: alloc str[0].s failed");
        goto failed_0;
    }

    USB_OS_MEMSET(str[0].s, 0, USB_DEVICE_STRING_MAX_SERIAL_STRING_LEN);
    str[0].id = STRING_MANUFACTURER;

    if (Hid_info.Manufacturer[0])
    {
        USB_OS_STRCPY(str[0].s, (const char *)Hid_info.Manufacturer);
    }
    else
    {
        USB_DEBUG("wrn: get Manufacturer from reg failed\n");
        USB_OS_STRCPY(str[0].s, manufacturer);
    }

    /* USB Product */
    str[1].s = (char *)USB_OS_MALLOC(USB_DEVICE_STRING_MAX_SERIAL_STRING_LEN);

    if (str[1].s == NULL)
    {
        USB_DEBUG("ERR: alloc str[1].s failed\n");
        goto failed_1;
    }

    USB_OS_MEMSET(str[1].s, 0, USB_DEVICE_STRING_MAX_SERIAL_STRING_LEN);
    str[1].id = STRING_PRODUCT;

    if (Hid_info.Product[0])
    {
        USB_OS_STRCPY(str[1].s, (const char *)Hid_info.Product);
    }
    else
    {
        USB_DEBUG("wrn: get Product from reg failed\n");
        USB_OS_STRCPY(str[1].s, longname);
    }

    /* USB Serial */
    str[2].s = (char *)USB_OS_MALLOC(USB_DEVICE_STRING_MAX_SERIAL_STRING_LEN);

    if (str[2].s == NULL)
    {
        USB_DEBUG("ERR: alloc str[2].s failed\n");
        goto failed_2;
    }

    USB_OS_MEMSET(str[2].s, 0, USB_DEVICE_STRING_MAX_SERIAL_STRING_LEN);
    str[2].id = STRING_SERIAL;

    if (Hid_info.Serial[0])
    {
        /* 只截取前面的 12 个字符串 */
        USB_OS_MEMCPY(str[2].s, Hid_info.Serial, 12);
    }
    else
    {
        USB_DEBUG("wrn: get Serial from reg failed\n");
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
            USB_OS_STRCAT(str[2].s, (const char *)Hid_info.udisk_serial);
        }
    }
    USB_DEBUG("USB Manufacturer = %s\n", str[0].s);
    USB_DEBUG("USB Product      = %s\n", str[1].s);
    USB_DEBUG("USB Serial       = %s\n", str[2].s);
    str[3].id = STRING_CONFIG;
    str[3].s  = "Self-powered";
    str[4].id = STRING_INTERFACE;
    str[4].s  = "Human Interface Device";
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
*   初始化req
*
*********************************************************************
*/
static int hid_alloc_request(struct f_hidg *hidg, struct usb_ep *ep,
                             struct usb_request **preq)
{
    *preq = usb_ep_alloc_request(ep, 0);

    if (*preq)
    {
        return 0;
    }

    return -ENOMEM;
}

/*
*********************************************************************
*   初始化ep
*
*********************************************************************
*/
static int hid_enable_endpoint(struct f_hidg *hidg, struct usb_ep *ep,
                               const struct usb_endpoint_descriptor *d)
{
    int rc;
    ep->driver_data = hidg;
    rc = usb_ep_enable(ep, d);

    if (rc)
    {
        USB_DEBUG("PANIC : can't enable %s, result %d", ep->name, rc);
    }

    return rc;
}

/*
*********************************************************************
*                     hid_do_set_interface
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
static int hid_do_set_interface(struct f_hidg *hidg, int altsetting)
{
    int rc = 0, i = 0;
    const struct usb_endpoint_descriptor *d;
reset:
    for (i = 0; i < HID_IN_REQ_COUNT; i++)
	{
		if (hidg->in_req[i].usb_req != NULL)
		{
			usb_ep_free_request(hidg->in_ep, hidg->in_req[i].usb_req);
			hidg->in_req[i].usb_req = NULL;
		}
	}

    for (i = 0; i < HID_OUT_REQ_COUNT; i++)
	{
		if (hidg->out_req[i].usb_req != NULL)
		{
			usb_ep_free_request(hidg->out_ep, hidg->out_req[i].usb_req);
			hidg->out_req[i].usb_req = NULL;
		}
	}
	
    /* Disable the endpoints */
    if (hidg->hid_out_enabled)
    {
        usb_ep_disable(hidg->out_ep);
        hidg->hid_out_enabled = 0;
    }

    if (hidg->hid_in_enabled)
    {
        usb_ep_disable(hidg->in_ep);
        hidg->hid_in_enabled = 0;
    }

    if (altsetting < 0 || rc != 0)
    {
		eLIBs_printf("%s %d %s altsetting:%d rc:%d\n", __FILE__, __LINE__, __func__, altsetting, rc);
        return rc;
    }

    //ep使能，申请request
    d = ep_desc(hidg->gadget, &hidg_fs_in_ep_desc, &hidg_hs_in_ep_desc);
    if ((rc = hid_enable_endpoint(hidg, hidg->in_ep, d)) != 0)
    {
		eLIBs_printf("%s %d %s\n", __FILE__, __LINE__, __func__);	
        goto reset;
    }
    hidg->hid_in_enabled = 1;
	INIT_LIST_HEAD(&hidg->free_in_req);
    for (i = 0; i < HID_IN_REQ_COUNT; i++)
    {
	    if ((rc = hid_alloc_request(hidg, hidg->in_ep, &hidg->in_req[i].usb_req)) != 0)
	    {
			eLIBs_printf("%s %d %s\n", __FILE__, __LINE__, __func__);	
	        goto reset;
	    }
		hidg->in_req[i].usb_req->index = i;
		hidg->in_req[i].usb_req->buf = hidg->in_req[i].buf;
		hidg->in_req[i].usb_req->complete = hid_in_complete;
		hidg->in_req[i].usb_req->dma = hidg->in_req[i].dma;
		hidg->in_req[i].usb_req->length = 0;
		hidg->in_req[i].usb_req->actual = 0;
		INIT_LIST_HEAD(&hidg->in_req[i].list);
		list_add_tail(&hidg->in_req[i].list, &hidg->free_in_req);
    }
	
    d = ep_desc(hidg->gadget, &hidg_fs_out_ep_desc, &hidg_hs_out_ep_desc);
    if ((rc = hid_enable_endpoint(hidg, hidg->out_ep, d)) != 0)
    {
		eLIBs_printf("%s %d %s\n", __FILE__, __LINE__, __func__);	
        goto reset;
    }
    hidg->hid_out_enabled = 1;
	INIT_LIST_HEAD(&hidg->completed_out_req);
    for (i = 0; i < HID_OUT_REQ_COUNT; i++)
    {
        if ((rc = hid_alloc_request(hidg, hidg->out_ep, &hidg->out_req[i].usb_req)) != 0)
        {
			eLIBs_printf("%s %d %s\n", __FILE__, __LINE__, __func__);	
            goto reset;
        }
		hidg->out_req[i].usb_req->index = i;
		hidg->out_req[i].usb_req->buf = hidg->out_req[i].buf;
        hidg->out_req[i].usb_req->complete = hid_set_report_complete;
        hidg->out_req[i].usb_req->dma = hidg->out_req[i].dma;
        hidg->out_req[i].usb_req->length = hidg->report_length;
        hidg->out_req[i].usb_req->actual = 0;
		INIT_LIST_HEAD(&hidg->out_req[i].list);
    }
    return rc;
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
static int hid_populate_config_buf(struct usb_gadget *gadget,
                                   u8 *buf, u8 type, unsigned index)
{
#ifdef CONFIG_USB_GADGET_DUALSPEED
    //enum usb_device_speed         speed = gadget->speed;
    int     speed = gadget->speed;
#endif
    int                 len;
    const struct usb_descriptor_header  **function;

    if (index > 0)
    {
        return -EINVAL;
    }

#ifdef CONFIG_USB_GADGET_DUALSPEED
    if (type == USB_DT_OTHER_SPEED_CONFIG)
    {
        speed = (USB_SPEED_FULL + USB_SPEED_HIGH) - speed;
    }

    if (speed == USB_SPEED_HIGH)
    {
        function = hid_hs_function;
    }
    else
#endif
    {
        function = hid_fs_function;
    }

    //if not support otg ,skip otg desc
    if (!gadget->is_otg)
    {
        function++;
    }

    len = usb_gadget_config_buf(&config_desc, buf, HID_EP0_BUFSIZE, function);
    ((struct usb_config_descriptor *) buf)->bDescriptorType = type;
    return len;
}

/*
***********************************************
*ep0请求处理
*
***********************************************
*/
static int hid_ep0_queue(void)
{
    int rc;
    rc = usb_ep_queue(the_hidg.ep0, the_hidg.ep0req);
    if (rc != 0 && rc != -ESHUTDOWN)
    {
        USB_DEBUG("PANIC : error in submission: %s --> %d", the_hidg.ep0->name, rc);
    }
    return rc;
}

/*
********************************************************************
*   ep0请求完成后的回调函数
*
********************************************************************
*/
static void hid_ep0_complete(struct usb_ep *ep, struct usb_request *req)
{
    struct f_hidg    *hidg = (struct f_hidg *)ep->driver_data;

    if (req->status || req->actual != req->length)
    {
        USB_DEBUG("ERR: transfer failed, status(%d), want(%d), real(%d)\n", req->status, req->actual, req->length);
    }

    if (req->status == -ECONNRESET)         // Request was cancelled
    {
        usb_ep_fifo_flush(ep);
    }

    if (req->status == 0 && req->context)
    {
        ((hid_routine_t)(req->context))(hidg);
    }
}
static void hidg_unbind(struct usb_gadget *gadget)
{
	__u8 error = 0;
    int Index = 0;
    struct f_hidg *hidg = &the_hidg;

    /* disable/free request and end point */
	if (hidg->ep0req) {
	    usb_ep_dequeue(hidg->ep0, hidg->ep0req);
	}
	if (hidg->ep0req && hidg->ep0req->buf && hidg->ep0req->dma) {
    	usb_ep_free_buffer(hidg->ep0, hidg->ep0req->buf, (void *)(hidg->ep0req->dma), HID_EP0_BUFSIZE);
	}
	if (hidg->ep0req) {
    	usb_ep_free_request(hidg->ep0, hidg->ep0req);		
		hidg->ep0req = NULL;
	}

    usb_ep_disable(hidg->in_ep);
	for (Index = 0; Index < HID_IN_REQ_COUNT; Index++)
    {
    	if (hidg->in_req[Index].usb_req != NULL) {
        	usb_ep_dequeue(hidg->in_ep, hidg->in_req[Index].usb_req);
		}
		if (hidg->in_req[Index].buf != NULL) {
        	usb_ep_free_buffer(hidg->in_ep, hidg->in_req[Index].buf, (void *)(hidg->in_req[Index].dma), USB_HID_SEND_MAX_BUFF_LEN);
			hidg->in_req[Index].buf = NULL;
			if (hidg->in_req[Index].usb_req) {
				hidg->in_req[Index].usb_req->buf = NULL;
			}
		}
		if (hidg->in_req[Index].usb_req != NULL) {
        	usb_ep_free_request(hidg->in_ep, hidg->in_req[Index].usb_req);
			hidg->in_req[Index].usb_req = NULL;
		}
    }

    usb_ep_disable(hidg->out_ep);
    for (Index = 0; Index < HID_OUT_REQ_COUNT; Index++)
    {
    	if (hidg->out_req[Index].usb_req != NULL) {
        	usb_ep_dequeue(hidg->out_ep, hidg->out_req[Index].usb_req);
		}
		if (hidg->out_req[Index].buf != NULL) {
        	usb_ep_free_buffer(hidg->out_ep, hidg->out_req[Index].buf, (void *)(hidg->out_req[Index].dma), USB_HID_RECV_MAX_BUFF_LEN);
			hidg->out_req[Index].buf = NULL;
			if (hidg->out_req[Index].usb_req) {
				hidg->out_req[Index].usb_req->buf = NULL;
			}			
		}
		if (hidg->out_req[Index].usb_req != NULL) {
        	usb_ep_free_request(hidg->out_ep, hidg->out_req[Index].usb_req);
			hidg->out_req[Index].usb_req = NULL;
		}
    }
    USB_OS_FREE(hidg->report_desc);
	esKRNL_SemDel(the_hidg.read_lock, OS_DEL_ALWAYS, &error);
	esKRNL_SemDel(the_hidg.write_lock, OS_DEL_ALWAYS, &error);	
}
static void hidg_disconnect(struct usb_gadget *gadget)
{
    eLIBs_printf("%s %d %s\n", __FILE__, __LINE__, __func__);
	return;
}
static void hidg_suspend(struct usb_gadget *gadget)
{
    eLIBs_printf("%s %d %s\n", __FILE__, __LINE__, __func__);
	return;
}

static void hidg_resume(struct usb_gadget *gadget)
{
    eLIBs_printf("%s %d %s\n", __FILE__, __LINE__, __func__);
	return;
}
static int hidg_bind(struct usb_gadget *gadget)
{
    int status = 0, Index = 0;
    struct usb_ep       *ep;
    struct f_hidg       *hidg = &the_hidg;
    struct usb_request  *req = NULL;
    hidg_interface_desc.bInterfaceNumber = status;

    hidg->gadget = gadget;
    hidg->ep0 = gadget->ep0;
    hidg->ep0->driver_data = hidg;

    //--<5>--清除与ep 匹配的驱动
    usb_ep_autoconfig_reset(gadget);
    status = -ENODEV;
    /* allocate instance-specific endpoints */
    ep = usb_ep_autoconfig(gadget, &hidg_fs_in_ep_desc);
    if (!ep)
    {
        USB_DEBUG("usb_ep_autoconfig Fail\n");
        goto autoconf_fail;
    }
    ep->driver_data = hidg;
    hidg->in_ep = ep;
    USB_DEBUG("in ep_name:%s\n", ep->name);

    ep = usb_ep_autoconfig(gadget, &hidg_fs_out_ep_desc);
    if (!ep)
    {
        USB_DEBUG("usb_ep_autoconfig Fail\n");
        goto autoconf_fail;
    }
    ep->driver_data = hidg;
    hidg->out_ep = ep;
    USB_DEBUG("out ep_name:%s\n", ep->name);

    /* preallocate request and buffer */
    status = -ENOMEM;
    hidg->ep0req = req = usb_ep_alloc_request(hidg->ep0, 0);
    if (!req)
    {
        USB_DEBUG("usb_ep_alloc_request fail\n");
        goto fail;
    }

    req->buf = usb_ep_alloc_buffer(hidg->ep0, HID_EP0_BUFSIZE,
                                   &req->dma, 0);
    if (!req->buf)
    {
        USB_DEBUG("usb_ep_alloc_buffer fail\n");
        goto fail;
    }
    req->complete = hid_ep0_complete;

    hidg->bInterfaceSubClass = ghid1_sound.subclass;
    hidg->bInterfaceProtocol = ghid1_sound.protocol;
    hidg->report_length = ghid1_sound.report_length;
    hidg->report_desc_length = ghid1_sound.report_desc_length;
    hidg->report_desc = USB_OS_MALLOC(ghid1_sound.report_desc_length * sizeof(char));
	if (hidg->report_desc == NULL) {
		__err("%s %d %s USB_OS_MALLOC hidg->report_desc fail \n", __FILE__, __LINE__, __func__);
	}
    USB_OS_MEMSET(hidg->report_desc, 0x00, ghid1_sound.report_desc_length * sizeof(char));
    USB_OS_MEMCPY(hidg->report_desc, ghid1_sound.report_desc, ghid1_sound.report_desc_length);
    /* set descriptor dynamic values */
    hidg_interface_desc.bInterfaceSubClass = hidg->bInterfaceSubClass;
    hidg_interface_desc.bInterfaceProtocol = hidg->bInterfaceProtocol;
#if USB_HID_RECV_MAX_BUFF_LEN == 1024
    hidg_hs_in_ep_desc.wMaxPacketSize = 0x1000 | cpu_to_le16(hidg->report_length);
    hidg_fs_in_ep_desc.wMaxPacketSize = cpu_to_le16(hidg->report_length);

    hidg_hs_out_ep_desc.wMaxPacketSize = 0x1000 | cpu_to_le16(hidg->report_length);
    hidg_fs_out_ep_desc.wMaxPacketSize = cpu_to_le16(hidg->report_length);
#else
	hidg_hs_in_ep_desc.wMaxPacketSize = cpu_to_le16(hidg->report_length);
	hidg_fs_in_ep_desc.wMaxPacketSize = cpu_to_le16(hidg->report_length);

	hidg_hs_out_ep_desc.wMaxPacketSize = cpu_to_le16(hidg->report_length);
	hidg_fs_out_ep_desc.wMaxPacketSize = cpu_to_le16(hidg->report_length);
#endif
    hidg_desc.desc[0].bDescriptorType = USB_HID_DT_REPORT;
    hidg_desc.desc[0].wDescriptorLength = cpu_to_le16(hidg->report_desc_length);

    hidg_hs_in_ep_desc.bEndpointAddress = hidg_fs_in_ep_desc.bEndpointAddress;
    hidg_hs_out_ep_desc.bEndpointAddress = hidg_fs_out_ep_desc.bEndpointAddress;
	
	USB_OS_MEMSET(hidg->in_req, 0x00, HID_IN_REQ_COUNT*sizeof(struct f_hidg_req));
	for (Index = 0; Index < HID_IN_REQ_COUNT; Index++) {
		hidg->in_req[Index].buf = usb_ep_alloc_buffer(hidg->in_ep, USB_HID_SEND_MAX_BUFF_LEN, &hidg->in_req[Index].dma, 0);
		USB_OS_MEMSET(hidg->in_req[Index].buf, 0x00, USB_HID_SEND_MAX_BUFF_LEN);
		hidg->in_req[Index].usb_req = NULL;
		hidg->in_req[Index].pos = 0;
	}
	
	USB_OS_MEMSET(hidg->out_req, 0x00, HID_OUT_REQ_COUNT*sizeof(struct f_hidg_req));
	for (Index = 0; Index < HID_OUT_REQ_COUNT; Index++) {
		hidg->out_req[Index].buf = usb_ep_alloc_buffer(hidg->out_ep, USB_HID_RECV_MAX_BUFF_LEN, &hidg->out_req[Index].dma, 0);
		USB_OS_MEMSET(hidg->out_req[Index].buf, 0x00, USB_HID_RECV_MAX_BUFF_LEN);
		hidg->out_req[Index].usb_req = NULL;
		hidg->out_req[Index].pos = 0;
	}
    the_hidg.read_lock = esKRNL_SemCreate(1);
    the_hidg.write_lock = esKRNL_SemCreate(1);	
    USB_DEBUG("bind end\n");
    return 0;
autoconf_fail:
    status = -ENOTSUPP;
    return status;
fail:
    //ERROR(f->config->cdev, "hidg_bind FAILED\n");
    hidg_unbind(gadget);
    return status;
}
static int hidg_class_setup(struct usb_gadget *gadget, const struct usb_ctrlrequest *ctrl)
{
    struct f_hidg           *hidg = &the_hidg;
    //struct usb_request        *req  = cdev->req;
    int status = 0;
    __u16 length = 0;

    length  = ctrl->wLength;
    USB_DEBUG("hid_setup crtl_request : bRequestType:0x%x bRequest:0x%x "
              "Value:0x%x, wIndex:0x%x, wLength:0x%x\n", ctrl->bRequestType, ctrl->bRequest, ctrl->wValue, ctrl->wIndex, ctrl->wLength);
    switch ((ctrl->bRequestType << 8) | ctrl->bRequest)
    {
        case ((USB_DIR_IN | USB_TYPE_CLASS | USB_RECIP_INTERFACE) << 8 | USB_HID_HID_REQ_GET_REPORT):
            eLIBs_printf("get_report\n");

            /* send an empty report */
            length = USB_MIN(length, hidg->report_length);
            USB_OS_MEMSET(hidg->ep0req->buf, 0x0, length);
            goto done;

        case ((USB_DIR_IN | USB_TYPE_CLASS | USB_RECIP_INTERFACE) << 8 | USB_HID_REQ_GET_PROTOCOL):
            USB_DEBUG("class get_protocol\n");
            goto stall;
        case ((USB_DIR_OUT | USB_TYPE_CLASS | USB_RECIP_INTERFACE) << 8 | USB_HID_REQ_SET_REPORT):
            USB_DEBUG("class set_report | wLenght=%d\n", ctrl->wLength);
			goto stall;
        case ((USB_DIR_OUT | USB_TYPE_CLASS | USB_RECIP_INTERFACE) << 8 | USB_HID_REQ_SET_PROTOCOL):
            USB_DEBUG("class set_protocol\n");
            goto stall;
		case ((USB_DIR_OUT | USB_TYPE_CLASS | USB_RECIP_INTERFACE) << 8 | USB_HID_REQ_SET_IDLE):
			USB_DEBUG("class set_idle\n");
			goto done;
//		case ((USB_DIR_OUT | USB_TYPE_VENDOR | USB_RECIP_INTERFACE) << 8 | USB_HID_REQ_SET_IDLE):
//			eLIBs_printf("vendor set_idle\n");
//			goto done;			
//		case ((USB_DIR_OUT | USB_TYPE_VENDOR | USB_RECIP_INTERFACE) << 8 | USB_HID_REQ_SET_REPORT):
//            eLIBs_printf("vendor set_report | wLenght=%d\n", ctrl->wLength);
//			goto done;
			
        default:
            eLIBs_printf("Unknown request 0x%x\n", ctrl->bRequest);
            goto stall;
    }

stall:
    return -EOPNOTSUPP;

done:
    return status;
}
/*
*********************************************************************
*                     hid_do_set_config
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
static int hid_do_set_config(struct f_hidg *hidg, u8 new_config)
{
    int rc = 0;
    //--<1>--Disable interface
    USB_DEBUG("new_config:%d\n",  new_config);	
    the_hidg.config = new_config;
    USB_DEBUG("new_config:%d\n",  new_config);	
    if ((rc = hid_do_set_interface(&the_hidg, 0)) != 0)
    {
        the_hidg.config = 0;    // Reset on errors
    }
    USB_DEBUG("new_config:%d\n",  new_config);	
    return rc;
}

static s32  hid_do_get_status(const struct usb_ctrlrequest *ctrl, u8 *buff)
{
    s32  len = -1;

    if ((ctrl == NULL) || (buff == NULL))
    {
        USB_DEBUG("hid_do_get_status: input == NULL");
        return len;
    }

    switch (ctrl->bRequestType & USB_RECIP_MASK)
    {
        case  USBD_GET_STATUS_DEVICE:
            if (ctrl->wIndex != 0x00)
            {
                USB_DEBUG("hid_do_get_status: USBD_GET_STATUS_DEVICE wIndex is error, 0x%x", ctrl->wIndex);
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
            USB_DEBUG("hid_do_get_status: unkown bRequestType 0x%x", ctrl->bRequestType);
            return len;
    }

    return len;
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
static int hid_standard_setup_req(struct f_hidg *hidg,
                                  const struct usb_ctrlrequest *ctrl)
{
    struct usb_request  *req = the_hidg.ep0req;
    int value = -EOPNOTSUPP;
    u16 w_index = le16_to_cpu(ctrl->wIndex);
    u16 w_value = le16_to_cpu(ctrl->wValue);
    u16 w_length = le16_to_cpu(ctrl->wLength);
    /* Usually this just stores reply data in the pre-allocated ep0 buffer,
     * but config change events will also reconfigure hardware. */
    USB_DEBUG("ctrl->bRequest:0x%x\n", ctrl->bRequest);
    switch (ctrl->bRequest)
    {
        case USB_REQ_GET_STATUS:
            //--<1>--请求的方向必须是设备到主机
            if (test_bit(ctrl->bRequestType, 7) == 0)
            {
                USB_DEBUG("USB_REQ_GET_STATUS: data is not device to host, bRequestType = 0x%x",
                          ctrl->bRequestType);
                break;
            }

            //--<2>--响应请求
            value = hid_do_get_status(ctrl, (u8 *)(req->buf));
            break;

        case USB_REQ_GET_DESCRIPTOR:
            USB_DEBUG("w_value >> 8:0x%x\n", w_value >> 8);
            if (ctrl->bRequestType != (USB_DIR_IN | USB_TYPE_STANDARD | USB_RECIP_DEVICE) &&
                ctrl->bRequestType != (USB_DIR_IN | USB_TYPE_STANDARD | USB_RECIP_INTERFACE))
            {
                USB_DEBUG("w_value >> 8:0x%x not support\n", w_value >> 8);
                break;
            }

            USB_DEBUG("w_value >> 8:0x%x\n", w_value >> 8);
            switch (w_value >> 8)
            {
                case USB_HID_DT_HID:
                    USB_DEBUG("USB_REQ_GET_DESCRIPTOR: HID\n");
                    value = USB_MIN(w_length, hidg_desc.bLength);
                    req->zero = 0;
                    USB_OS_MEMCPY(req->buf, &hidg_desc, hidg_desc.bLength);
                    break;

                case USB_HID_DT_REPORT:
                    USB_DEBUG("USB_REQ_GET_DESCRIPTOR: REPORT\n");
                    value = USB_MIN(w_length, hidg->report_desc_length);
                    USB_OS_MEMCPY(req->buf, hidg->report_desc, value);
                    hid_device_ok = 1;
                    usbm_sendcmd(DEV_IOC_USR_HWSC_USB_HID_START, 0, NULL);
                    break;
                case USB_DT_DEVICE:
					USB_DEBUG("USB_DT_DEVICE\n");
                    value = sizeof(hid_device_desc);
                    USB_OS_MEMCPY(req->buf, (void *)(&hid_device_desc), value);
					USB_DEBUG("USB_DT_DEVICE break\n");
                    break;
#ifdef CONFIG_USB_GADGET_DUALSPEED
                case USB_DT_DEVICE_QUALIFIER:
                    if (!the_hidg.gadget->is_dualspeed)
                    {
                        break;
                    }

                    value = sizeof(struct usb_qualifier_descriptor);
                    USB_OS_MEMCPY(req->buf, (void *)(&dev_qualifier), value);
					USB_DEBUG("USB_DT_DEVICE break\n");
                    break;

                case USB_DT_OTHER_SPEED_CONFIG:
                    if (!the_hidg.gadget->is_dualspeed)
                    {
                        break;
                    }

                    goto get_config;
#endif

                case USB_DT_CONFIG:
#ifdef CONFIG_USB_GADGET_DUALSPEED
get_config:
#endif
                    value = hid_populate_config_buf(the_hidg.gadget, req->buf, w_value >> 8, w_value & 0xff);
                    break;

                case USB_DT_STRING:         /* wIndex == language code */
                    value = usb_gadget_get_string(&hid_stringtab, w_value & 0xff, req->buf);
                    break;
                default:
                    USB_DEBUG("w_value >> 8:%d not support\n", w_value >> 8);
                    break;
            }

            break; //USB_REQ_GET_DESCRIPTOR

        //--set config-- One config, two speeds
        case USB_REQ_SET_CONFIGURATION:
            USB_DEBUG("ctrl->bRequestType :0x%x\n", ctrl->bRequestType);
            if (ctrl->bRequestType != (USB_DIR_OUT | USB_TYPE_STANDARD |
                                       USB_RECIP_DEVICE))
            {
                break;
            }

            USB_DEBUG("w_value :0x%x\n", w_value);
            if (w_value == HID_CONFIG_VALUE || w_value == 0)
            {
                the_hidg.new_config = w_value;
                hid_do_set_config(&the_hidg, the_hidg.new_config);
                value = HID_DELAYED_STATUS;
            }
            break;

        //--get config--
        case USB_REQ_GET_CONFIGURATION:
            if (ctrl->bRequestType != (USB_DIR_IN | USB_TYPE_STANDARD | USB_RECIP_DEVICE))
            {
                break;
            }

            *(u8 *) req->buf = the_hidg.config;
            value = 1;
            break;

        case USB_REQ_SET_INTERFACE:
            USB_DEBUG("USB_REQ_SET_INTERFACE the_hidg.config:%d w_index:%d\n", the_hidg.config, w_index);
            if (ctrl->bRequestType != (USB_DIR_OUT | USB_TYPE_STANDARD | USB_RECIP_INTERFACE))
            {
                break;
            }

            if (the_hidg.config && w_index == 0)
            {
                /* Raise an exception to wipe out previous transaction
                     * state (queued bufs, etc) and install the new
                     * interface altsetting. */
                // raise_exception(fsg, FSG_STATE_INTERFACE_CHANGE);
                value = HID_DELAYED_STATUS;
            }

            break;

        case USB_REQ_GET_INTERFACE:
            USB_DEBUG("USB_REQ_GET_INTERFACE\n");
            if (ctrl->bRequestType != (USB_DIR_IN | USB_TYPE_STANDARD |
                                       USB_RECIP_INTERFACE))
            {
                break;
            }

            if (!the_hidg.config)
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
            USB_DEBUG("the setup request %d is not support.\n", ctrl->bRequest);
    }
    return value;
}

static int hid_setup(struct usb_gadget *gadget, const struct usb_ctrlrequest *ctrl)
{
    int         rc;
    int         w_length = le16_to_cpu(ctrl->wLength);

    USB_DEBUG("hid_setup crtl_request : bRequestType:0x%x bRequest:0x%x w_length:%d\n", ctrl->bRequestType, ctrl->bRequest, w_length);
    the_hidg.ep0req->context = NULL;
    the_hidg.ep0req->length = 0;
    ++the_hidg.ep0_req_tag;     // Record arrival of a new request

    if ((ctrl->bRequestType & USB_TYPE_MASK) == USB_TYPE_CLASS)
    {
        rc = hidg_class_setup(gadget, ctrl);
    }
    else
    {
        rc = hid_standard_setup_req(&the_hidg, ctrl);
    }

    /* Respond with data/status or defer until later? */
    //响应数据/ 状态阶段
    if (rc >= 0 && rc != HID_DELAYED_STATUS)
    {
        rc = USB_MIN(rc, w_length);
        the_hidg.ep0req->length = rc;
        the_hidg.ep0req->zero = rc < w_length;
        the_hidg.ep0req_name = (ctrl->bRequestType & USB_DIR_IN ? "ep0-in" : "ep0-out");
        rc = hid_ep0_queue();

        if (rc != 0)
        {
            USB_DEBUG("PANIC: fsg_setup: ep0_queue failed (%d)", rc);
        }
    }

    /* Device either stalls (rc < 0) or reports success */
    return rc;
}
static struct usb_func_driver hidg_driver =
{
    "HID Interface",
    USB_SPEED_HIGH,
    hidg_bind,
    hidg_unbind,
    hid_setup,
    hidg_disconnect,
    hidg_suspend,
    hidg_resume,
};

__hdle UsbHid_Dev_MOpen(void *open_arg, __u32 mode)
{
    int i = 0, rc = 0;
    struct f_hidg *hidg = &the_hidg;

	eLIBs_printf("%s start\n", __func__);
    if (!hid_device_ok)
    {
        USB_DEBUG("usb hid not ok\n");
        return (__hdle)0;
    }

    for (i = 0; i < HID_OUT_REQ_COUNT; i++)
    {
        struct usb_request *req = hidg->out_req[i].usb_req;
        rc = usb_ep_queue(hidg->out_ep, req);
        if (rc != 0 && rc != -ESHUTDOWN)
        {
            USB_DEBUG("%s %d fail \n", hidg->out_ep->name, rc);
            return (__hdle)0;
        }
    }
	hid_device_open_status = 1;
	eLIBs_printf("%s end\n", __func__);
    return (__hdle)&the_hidg;
}

__s32 UsbHid_Dev_MClose(__hdle hidg_hdle)
{
    int Index = 0;
    struct f_hidg *hidg = &the_hidg;
	
	eLIBs_printf("%s start\n", __func__);
    for (Index = 0; Index < HID_IN_REQ_COUNT; Index++)
    {
        usb_ep_dequeue(hidg->in_ep, hidg->in_req[Index].usb_req);
    }

	for (Index = 0; Index < HID_OUT_REQ_COUNT; Index++)
    {
        usb_ep_dequeue(hidg->out_ep, hidg->out_req[Index].usb_req);
    }
	hid_device_open_status = 0;
    return EPDK_OK;
}

__u32 UsbHid_Dev_MRead(void *pdata, __u32 size, __u32 count, __hdle hidg_hdle)
{
    u8 err = 0;
    int ret = 0, actual_count = 0;
    struct f_hidg *hidg = &the_hidg;
    struct f_hidg_req *req = NULL;
    struct usb_request *usb_req = NULL;

	if (hid_device_ok == 0) {
        USB_DEBUG("hid_device not ok\n");
        return 0;
	}
    if (pdata == NULL || count * size == 0)
    {
        USB_DEBUG("param error\n");
        return 0;
    }

	USB_DEBUG("count:%d\n", count);
    esKRNL_SemPend(hidg->read_lock, 0, &err);
    if (!list_empty(&hidg->completed_out_req))
    {
		req = hid_list_first_entry(&hidg->completed_out_req, struct f_hidg_req, list);		
        esKRNL_SemPost(hidg->read_lock);
        usb_req = req->usb_req;

        USB_DEBUG("actual:%x\n", usb_req->actual);
        USB_DEBUG("pos:%x\n", req->pos);
        actual_count = USB_MIN(count*size, usb_req->actual - req->pos);
        USB_DEBUG("actual_count:%d\n", actual_count);
        USB_OS_MEMCPY(pdata, (void *)((__u32 *)(usb_req->buf) + req->pos), actual_count);
        req->pos += actual_count;

        if (req->pos == usb_req->actual)
        {
            esKRNL_SemPend(hidg->read_lock, 0, &err);
			req->pos = 0;
            list_del(&req->list);
            esKRNL_SemPost(hidg->read_lock);
            usb_req->length = hidg->report_length;
            ret = usb_ep_queue(hidg->out_ep, usb_req);
            if (ret < 0)
            {
                return ret;
            }
        }
		USB_DEBUG("actual_count:%d\n", actual_count);
        return actual_count;
    }
    else
    {
        USB_DEBUG("empty completed_out_req\n");
        esKRNL_SemPost(hidg->read_lock);
		USB_DEBUG("actual_count:%d\n", actual_count);
        return actual_count;
    }
}
__u32 UsbHid_Dev_MWrite(const void *pdata, __u32 size, __u32 n, __hdle hidg_hdle)
{
    int ret = 0;
	__u8 err = 0;
	__u32 send_len = size*n;
    struct f_hidg *hidg = &the_hidg;
    struct f_hidg_req *req = NULL;
    struct usb_request *usb_req = NULL;

	if (hid_device_ok == 0) {
        USB_DEBUG("hid_device not ok\n");
        return 0;
	}
	if (send_len == 0)
	{
        USB_DEBUG("send len is zero\n");
        return 0;
	}
retry:	
    esKRNL_SemPend(hidg->write_lock, 0, &err);
    if (!list_empty(&hidg->free_in_req))
    {
		req = hid_list_first_entry(&hidg->free_in_req, struct f_hidg_req, list);		
        usb_req = req->usb_req;		
		list_del(&req->list);
        esKRNL_SemPost(hidg->write_lock);
		if (send_len > USB_HID_SEND_MAX_BUFF_LEN)
		{
			usb_req->length = USB_HID_SEND_MAX_BUFF_LEN;
			send_len -= USB_HID_SEND_MAX_BUFF_LEN;
		} 
		else
		{
			usb_req->length = send_len;
			send_len = 0;
		}
		USB_OS_MEMSET(usb_req->buf, 0x00, USB_HID_SEND_MAX_BUFF_LEN);
		USB_OS_MEMCPY(usb_req->buf, pdata, usb_req->length);
	    ret = usb_ep_queue(the_hidg.in_ep, usb_req);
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
        esKRNL_SemPost(hidg->write_lock);
		esKRNL_TimeDly(1);
		goto retry;
	}
    return 0;
}
__s32 UsbHid_Dev_MIoctrl(__hdle  hidg_hdle, __u32 cmd, __s32 aux, void *pbuffer)
{
    eLIBs_printf("%s %d %s\n", __FILE__, __LINE__, __func__);
    return 0;
}

void hid_callback(u32  state)
{
    eLIBs_printf("%s %d %s\n", __FILE__, __LINE__, __func__);
    usbm_sendcmd(DEV_IOC_USR_HWSC_USB_HID_REMOVE, 0, NULL);
}

__dev_devop_t usbhid_dev_ops =
{
    UsbHid_Dev_MOpen,
    UsbHid_Dev_MClose,
    UsbHid_Dev_MRead,
    UsbHid_Dev_MWrite,
    UsbHid_Dev_MIoctrl
};

static int hid_init(void)
{
    int rc = 0;
    /* 打开hwsc设备 */
	USB_DEBUG("%s start\n", __func__);
    USB_OS_MEMSET(&the_hidg, 0x00, sizeof(struct f_hidg));
    init_usbm_op();

    get_usbd_info_init();
    get_udisk_info(&Hid_info);
    if (hid_usb_string_alloc(hid_strings) != 0)
    {
        USB_DEBUG("ERR: msc_usb_string_alloc failed");
        rc = -ENOMEM;
        return rc;
    }

    //向gadget注册功能驱动
    if ((rc = usb_gadget_register_func_driver(&hidg_driver)) != 0)
    {
		eLIBs_printf("%s %d %s\n", __FILE__, __LINE__, __func__);
        return rc;
    }

    usbhiddrv.hReg = esDEV_DevReg("HID", "usbhid", &usbhid_dev_ops, (void *)0);
	if (!usbhiddrv.hReg) {
		__err("esDEV_DevReg HID usbhid fail\n");
	}
    HidSendPlugIn2App();
	USB_DEBUG("%s end\n", __func__);
    return 0;
}

s32 func_hid_init(void)
{
    s32 ret = 0;

	USB_DEBUG("%s start\n", __func__);
    if (hid_init() != 0)
    {
        USB_DEBUG("ERR: msc_init failed");
    }

	USB_DEBUG("%s end\n", __func__);
    return ret;
}

s32 func_hid_exit(void)
{
    s32 ret = 0;

    HidSendPlugOut2App();
    hid_device_ok = 0;
	
	while (hid_device_open_status) {
		eLIBs_printf("the device has been open, not close,can not exit\n");
		esKRNL_TimeDly(3);		  
	}
	if (usbhiddrv.hReg)
	{
		ret = esDEV_DevUnreg(usbhiddrv.hReg);
	    if (ret < 0)
	    {
	        __err("esDEV_DevUnreg fail!\n");
	    }
    	usbhiddrv.hReg = NULL;
	}
    ret = usb_gadget_unregister_func_driver(&hidg_driver);
    if (ret < 0)
    {
        __err("usb_gadget_unregister_func_driver fail!\n");
    }
	hid_usb_string_free(hid_strings);
	get_usbd_info_exit();
	exit_usbm_op();
	USB_OS_MEMSET(&the_hidg, 0x00, sizeof(struct f_hidg));
    return ret;
}
s32 hid_ioctrl(__s32 cmd, __s32 aux, void *pbuffer)
{
    return 0;
}

