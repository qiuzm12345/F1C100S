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
**********************************************************************************************************************
*									               USB Device Driver
*
* File        :  usbd_udc.h
* Version     :  V1.0
* By          :  javen & holi
* Data        :  2008-08-25
* description :  abstract of usb device controller
* histoy      :  none
**********************************************************************************************************************
*/
#ifndef	__USBD_UDC__H__
#define	__USBD_UDC__H__

#define	USBD_UDC_MAX_EP_NR	 4

#define FEL_EP_CTRL_INDEX			0x00
#define FEL_EP_BULK_IN_INDEX		0x01
#define FEL_EP_BULK_OUT_INDEX		0x02



#define	USBD_EP_CTL_FIFO_SIZE_64    64
#define	USBD_EP_CTL_FIFO_SIZE_8		8

#define	USBD_EP_BULK_FIFO_SIZE		0x200//512	//ep bulk
#define INT_HS_PACKET_SIZE      1024

struct usbd_int_pendding_regs{
	volatile int reg_int_pendding_tx ;
	volatile int reg_int_pendding_rx ;
	volatile int reg_int_pendding_misc ;
};

typedef struct env_s{
	struct usbd_int_pendding_regs int_pendding_regs;
}env_t;

struct usb_dma{
	__hdle  dma_num;
	u8   dma_working;
	u32  dma_bytes;
	u16  irq_mode;
};

struct usbd_ep {
	struct list_head	*	queue;		   //指向usb_request
	struct usb_gadget		*gadget;
	struct usbd_udc		*dev;
	const struct usb_endpoint_descriptor *desc;
	struct usb_ep		*	ep_father;	   //指向其父

	u32  fifo_size;
	u8   bEndpointAddress;
	u8   bmAttributes;
	u8   ep_index;		        //在ep select的时候有用
								//在dis/en中断时候有用，
								//其实就是ep addr==bEndpointAddress
	struct usb_dma dma;
};



enum ep0_state {
		EP0_IDLE,
		EP0_IN_DATA_PHASE,
		EP0_OUT_DATA_PHASE,
		EP0_END_XFER,
		EP0_STALL
};

static const char ep0name [] = "ep0";

static const char *const ep_name[] = {
	ep0name,
	"ep1-bulk", "ep2-bulk", "ep3-iso", "ep4-int",
};
#define USBD_ENDPOINTS    	ARRAY_SIZE(ep_name)

#define ARRAY_SIZE(x) 		(sizeof(x) / sizeof((x)[0]))
#define USBDX_ENDPOINTS   	ARRAY_SIZE(ep_name)

/* usbd控制器的抽象 */
struct usbd_udc
{

	u32  lock;
	u32  address;

	struct usb_ep			ep[USBD_ENDPOINTS];
	struct usbd_ep 			extend_ep[USBD_ENDPOINTS];

	struct usb_gadget	 	*gadget;		//point the father
	struct usb_func_driver	*driver;

	u16	devstatus;
	int	ep0state;
	u8	got_irq ;
	u8	req_std ;
	u8	req_config ;
	u8	req_pending ;
};

/* 板级信息 */
typedef struct tag_usb_board_info{
	u32  chip;
	u32  pid;
	u32  sid;
	u32  bid;
}usb_board_info_t;

s32 __udc_init(void);
s32 __udc_exit(void);

s32  usbd_start_work(void);
s32  usbd_stop_work(void);



#endif   //__USBD_UDC__H__

