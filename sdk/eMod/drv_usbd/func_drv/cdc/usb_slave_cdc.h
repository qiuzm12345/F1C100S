#ifndef __USB_SLAVE_CDC_H__
#define __USB_SLAVE_CDC_H__
#include "epdk.h"
#include "usb_base_types.h"
#include "usb_config.h"
#include "usb_list.h"
#include "usb_ch9.h"
#include "udc_platform_os.h"
#include "usb_slave_interface.h"
#include "usbd_udc.h"

#define USB_CDC_RECV_MAX_BUFF_LEN    (512)
#define USB_CDC_SEND_MAX_BUFF_LEN    (16*1024)
#define STRING_MANUFACTURER  1
#define STRING_PRODUCT       2
#define STRING_SERIAL        3
#define STRING_CONFIG        4
#define STRING_INTERFACE     5
#define STRING_CTRL_INTERFACE     6

#define CDC_CONFIG_VALUE        (1)
#define CDC_EP0_BUFSIZE         (512)
#define CDC_DELAYED_STATUS  (CDC_EP0_BUFSIZE + 999) // An impossibly large value

#define CDC_SET_LINE_CODING             0x20
#define CDC_GET_LINE_CODING             0x21
#define CDC_SET_CONTROL_LINE_STATE      0x22
#if 0
#define USB_CDC_DEBUG(...)  eLIBs_printf("%s %d :", __func__, __LINE__);\
    eLIBs_printf(__VA_ARGS__)
#else
#define USB_CDC_DEBUG(...)
#endif

enum {
	CDC_IN_REQ_0 = 0,
	CDC_IN_REQ_1,
	CDC_IN_REQ_2,
	CDC_IN_REQ_3,
	CDC_IN_REQ_4,
	CDC_IN_REQ_5,
	CDC_IN_REQ_COUNT
};
enum {
	CDC_OUT_REQ_0 = 0,
	CDC_OUT_REQ_1,
	CDC_OUT_REQ_2,
	CDC_OUT_REQ_3,
	CDC_OUT_REQ_4,
	CDC_OUT_REQ_5,
	CDC_OUT_REQ_6,
	CDC_OUT_REQ_7,
	CDC_OUT_REQ_8,
	CDC_OUT_REQ_9,
	CDC_OUT_REQ_10,
	CDC_OUT_REQ_11,
	CDC_OUT_REQ_12,
	CDC_OUT_REQ_13,
	CDC_OUT_REQ_14,
	CDC_OUT_REQ_15,
	CDC_OUT_REQ_COUNT
};

typedef struct __cdc_DRV
{
    __u8            mid;
    __u8            used;
    __hdle          hReg;
} __usbcdc_drv_t;

struct f_cdc_req
{
    u32             	dma;                                //dma首地址
    void 				*buf;
    unsigned int        pos;	
    struct usb_request  *usb_req;
    struct list_head    list;
};

struct f_cdc
{
    struct usb_gadget *gadget;
    struct usb_ep *ep0;
    struct usb_request *ep0req;         //ep0请求
    volatile unsigned int ep0_req_tag;  //ctrl cmd 累计
    const char *ep0req_name;            //ep0的字符串名

    /* configuration */
    unsigned char           bInterfaceSubClass;
    unsigned char           bInterfaceProtocol;
    u8 config, new_config;              //设备请求命令信息, wValue
    int                     minor;

    /* recv report */
	/* out */
    __krnl_event_t 			*read_lock;
    struct list_head        completed_out_req;
    struct usb_ep           *out_ep;
    struct f_cdc_req  		out_req[CDC_OUT_REQ_COUNT];         //ep0请求
    int             		cdc_out_enabled;

	/* in */
	__krnl_event_t 			*write_lock;
    struct list_head        free_in_req;
    struct usb_ep           *in_ep;
    struct f_cdc_req  		in_req[CDC_IN_REQ_COUNT];         //ep0请求
    int             		cdc_in_enabled;
};
typedef void (*cdc_routine_t)(struct f_cdc *);
s32 func_cdc_init(void);
s32 func_cdc_exit(void);
void cdc_callback(u32  state);
s32 cdc_ioctrl(__s32 cmd, __s32 aux, void *pbuffer);
#endif

