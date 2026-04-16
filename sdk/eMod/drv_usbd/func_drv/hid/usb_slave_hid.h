#ifndef __USB_SLAVE_HID_H__
#define __USB_SLAVE_HID_H__
#include "epdk.h"
#include "usb_base_types.h"
#include "usb_config.h"
#include "usb_list.h"
#include "usb_ch9.h"
#include "udc_platform_os.h"
#include "usb_slave_interface.h"
#include "do_update_cmd.h"
#include "usbd_udc.h"
#include "HidSpec.h"

#define HID_EP0_BUFSIZE         (64)
#define HID_CONFIG_VALUE        (1)
#define HID_DELAYED_STATUS  (HID_EP0_BUFSIZE + 999) // An impossibly large value
#define USB_HID_RECV_MAX_BUFF_LEN    (512)
//#define USB_HID_RECV_MAX_BUFF_LEN    (1024)
#define USB_HID_SEND_MAX_BUFF_LEN    (16*1024)

#define STRING_MANUFACTURER  1
#define STRING_PRODUCT       2
#define STRING_SERIAL        3
#define STRING_CONFIG        4
#define STRING_INTERFACE     5


enum {
	HID_IN_REQ_0 = 0,
	HID_IN_REQ_1,
	HID_IN_REQ_2,
	HID_IN_REQ_3,
	HID_IN_REQ_COUNT
};
enum {
	HID_OUT_REQ_0 = 0,
	HID_OUT_REQ_1,
	HID_OUT_REQ_2,
	HID_OUT_REQ_3,
	HID_OUT_REQ_4,
	HID_OUT_REQ_5,
	HID_OUT_REQ_6,
	HID_OUT_REQ_7,
	HID_OUT_REQ_8,
	HID_OUT_REQ_9,
	HID_OUT_REQ_10, 
	HID_OUT_REQ_11, 
	HID_OUT_REQ_COUNT
};



#if 0
#define USB_DEBUG(...)  eLIBs_printf("%s %d %s:", __FILE__, __LINE__, __func__);\
    eLIBs_printf(__VA_ARGS__)
#else
#define USB_DEBUG(...)
#endif
struct f_hidg_req
{
    u32             	dma;                                //dma首地址
    void 				*buf;
    unsigned int        pos;	
    struct usb_request  *usb_req;
    struct list_head    list;
};

struct f_hidg
{
    struct usb_gadget *gadget;
    struct usb_ep *ep0;
    struct usb_request *ep0req;         //ep0请求
    volatile unsigned int ep0_req_tag;  //ctrl cmd 累计
    const char *ep0req_name;            //ep0的字符串名

    /* configuration */
    unsigned char           bInterfaceSubClass;
    unsigned char           bInterfaceProtocol;
    unsigned short          report_desc_length;
    char                    *report_desc;
    unsigned short          report_length;
    u8 config, new_config;              //设备请求命令信息, wValue
    int                     minor;

    /* recv report */
	/* out */
    __krnl_event_t 			*read_lock;
    struct list_head        completed_out_req;
    struct usb_ep           *out_ep;
    struct f_hidg_req  		out_req[HID_OUT_REQ_COUNT];         //ep0请求
    int             		hid_out_enabled;

	/* in */
	__krnl_event_t 			*write_lock;
    struct list_head        free_in_req;
    struct usb_ep           *in_ep;
    struct f_hidg_req  		in_req[HID_IN_REQ_COUNT];         //ep0请求
    int             		hid_in_enabled;
};
struct hidg_func_descriptor
{
    unsigned char       subclass;
    unsigned char       protocol;
    unsigned short      report_length;
    unsigned short      report_desc_length;
    unsigned char       report_desc[512];
};
typedef struct __hid_DRV
{
    __u8            mid;
    __u8            used;
    __hdle          hReg;
} __usbhid_drv_t;
typedef void (*hid_routine_t)(struct f_hidg *);
s32 func_hid_init(void);
s32 func_hid_exit(void);
void hid_callback(u32  state);
s32 hid_ioctrl(__s32 cmd, __s32 aux, void *pbuffer);
#endif
