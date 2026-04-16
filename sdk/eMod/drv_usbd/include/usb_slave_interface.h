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
*                             Copyright(C), 2006-2008, SoftWinners Co., Ltd.
*											       All Rights Reserved
*
* File Name : 	usb_slave_interface.h
*
* Author : 		javen & HoLi
*
* Version : 	1.0
*
* Date :    	2008.11.24
*
* Description : file storage
*
* History :
*
*
********************************************************************************************************************
*/
#ifndef	__UDC_COMMON_H__
#define	__UDC_COMMON_H__

struct usb_ep;
struct usb_request;

typedef		void (*usb_request_complete)(struct usb_ep *ep, struct usb_request *req) ;

//端点操作请求
struct usb_request
{
	void *buf;		        		//buff的虚拟地址
	u32  length;					//期望长度	//buff的长度
	u32  dma;			    		//buff的物理地址
	u32  no_use_dma;			    		//是否使用dma

	u8 no_interrupt;
	u8 zero;
	u8 short_not_ok;
	u32 index;

	usb_request_complete complete;	//req执行完毕后的callback

	void *context;				//记录了buff的属主, 即fsg_buffhd
	s32 status;					//req执行的结果
	u32 actual;					//实际已经传输的

	struct list_head *wrapper;	//req在list中的属主
	void         *iso_header;
};

struct usb_ep ;

typedef	s32 (*usb_ep_ops_enable) (struct usb_ep *ep, const  struct usb_endpoint_descriptor *desc);
typedef	s32 (*usb_ep_ops_disable) (struct usb_ep *ep);

typedef	struct usb_request *(*usb_ep_ops_alloc_request) (struct usb_ep *ep,u32 gfp_flags);
typedef	void (*usb_ep_ops_free_request) (struct usb_ep *ep, struct usb_request *req);

typedef	void *(*usb_ep_ops_alloc_buffer) (struct usb_ep *ep, unsigned bytes,void *dma, u32 gfp_flags);
typedef	void (*usb_ep_ops_free_buffer) (struct usb_ep *ep, void *buf, void * dma, u32 bytes);

typedef	s32 (*usb_ep_ops_queue) (struct usb_ep *ep, struct usb_request *req);
typedef	s32 (*usb_ep_ops_dequeue) (struct usb_ep *ep, struct usb_request *req);

typedef	s32 (*usb_ep_ops_set_halt) (struct usb_ep *ep, int value);
typedef	s32 (*usb_ep_ops_fifo_status) (struct usb_ep *ep);
typedef	void (*usb_ep_ops_fifo_flush) (struct usb_ep *ep);

struct usb_ep_ops
{
	usb_ep_ops_enable	enable;
	usb_ep_ops_disable	disable;

	usb_ep_ops_alloc_request 	alloc_request;
	usb_ep_ops_free_request 	free_request ;

	usb_ep_ops_alloc_buffer	alloc_buffer;
	usb_ep_ops_free_buffer		free_buffer;

	usb_ep_ops_queue			queue;
	usb_ep_ops_dequeue		dequeue;
	usb_ep_ops_set_halt		set_halt;
	usb_ep_ops_fifo_status		fifo_status;
	usb_ep_ops_fifo_flush		fifo_flush;
};

struct usb_ep
{
	void			*driver_data;		//制向func driver的总结构

	const  char 		*name;
	struct usb_ep_ops	*ops;
	unsigned int		maxpacket;
	void * usb_ep_extend;			//扩展部分
};

static USB_INLINE int usb_ep_enable (struct usb_ep *ep, const struct usb_endpoint_descriptor *desc)
{
	return ep->ops->enable (ep, desc);
}

static inline int usb_ep_disable (struct usb_ep *ep)
{
	return ep->ops->disable (ep);
}

static inline struct usb_request *
usb_ep_alloc_request (struct usb_ep *ep, unsigned int flags)
{
	return ep->ops->alloc_request (ep, flags);
}

static inline void usb_ep_free_request (struct usb_ep *ep, struct usb_request *req)
{
	ep->ops->free_request (ep, req);
}

static inline void *usb_ep_alloc_buffer (struct usb_ep *ep, unsigned len, void *dma,
	unsigned int type)
{
	return ep->ops->alloc_buffer (ep, len, dma, type);
}

static inline void
usb_ep_free_buffer (struct usb_ep *ep, void *buf, void * dma, u32 bytes)
{
	ep->ops->free_buffer (ep, buf, dma,bytes);
}

static inline int usb_ep_queue (struct usb_ep *ep, struct usb_request *req)
{
	return ep->ops->queue (ep, req);
}

static inline int usb_ep_dequeue (struct usb_ep *ep, struct usb_request *req)
{
	return ep->ops->dequeue (ep, req);
}

static inline int usb_ep_set_halt (struct usb_ep *ep)
{
	return ep->ops->set_halt (ep, 1);
}

static inline int usb_ep_clear_halt (struct usb_ep *ep)
{
	return ep->ops->set_halt (ep, 0);
}

static inline int usb_ep_fifo_status (struct usb_ep *ep)
{
	if (ep->ops->fifo_status)
		return ep->ops->fifo_status (ep);
	else
		return -EOPNOTSUPP;
}

static inline void usb_ep_fifo_flush (struct usb_ep *ep)
{
	if (ep->ops->fifo_flush)
		ep->ops->fifo_flush (ep);
}


/*-------------------------------------------------------------------------*/

struct usb_gadget;


typedef	int	(*usb_gadget_ops_get_frame)(struct usb_gadget *);
typedef	int	(*usb_gadget_ops_wakeup)(struct usb_gadget *);
typedef	int	(*usb_gadget_ops_set_selfpowered) (struct usb_gadget *, s32 is_selfpowered);
typedef	int	(*usb_gadget_ops_vbus_session) (struct usb_gadget *, s32 is_active);
typedef	int	(*usb_gadget_ops_vbus_draw) (struct usb_gadget *, s32 mA);
typedef	int	(*usb_gadget_ops_pullup) (struct usb_gadget *, s32 is_on);
typedef	int	(*usb_gadget_ops_ioctl)(struct usb_gadget *,u32  code, u32 param);

struct usb_gadget_ops
{

	usb_gadget_ops_get_frame 		get_frame ;
	usb_gadget_ops_wakeup 		wakeup ;
	usb_gadget_ops_set_selfpowered set_selfpowered ;
	usb_gadget_ops_vbus_session 	vbus_session ;
	usb_gadget_ops_vbus_draw 	vbus_draw ;
	usb_gadget_ops_pullup 			pullup ;
	usb_gadget_ops_ioctl 			ioctl ;
};

/*
***********************
controler的公共抽象
***********************
*/
struct usb_gadget
{
	//readonly to gadget driver
	struct usb_gadget_ops  *ops;     //操作函数
	struct usb_ep          *ep0;     //ep 0
	struct list_head       *ep_list; //非ep0的list
	enum  usb_device_speed  speed;   // init when first ctrl irq
	u8  is_dualspeed;                //是否支持双速

	//for support OTG
	u8  is_otg;                      //是否支持otg
	u8  is_a_peripheral;             //是否为peripheral模式
	u8  b_hnp_enable;                //otg协议的一个变量，
	u8  a_hnp_support;					//otg协议的一个变量，
	u8  a_alt_hnp_support;				//otg协议的一个变量，

	char  *name;						//驱动的名字

	void  *func_driver;					//指向功能驱动
	void  *usb_gadget_extend;			//实际驱动的扩展
};

static USB_INLINE void set_func_driver (struct usb_gadget *gadget, void *func_driver)
{
	gadget->func_driver = func_driver;
}

static USB_INLINE void *get_func_driver (struct usb_gadget *gadget)
{
	return gadget->func_driver;
}


/*
************************************************
功能驱动为udc提供的callback，
由func dirver提供，被controller driver调用
************************************************
*/
struct usb_func_driver
{
	char			*func_name;		//func driver name
	enum usb_device_speed	speed;
	int				(*bind)(struct usb_gadget *);
	void			(*unbind)(struct usb_gadget *);
	int				(*setup)(struct usb_gadget *,
					const struct usb_ctrlrequest *);
	void			(*disconnect)(struct usb_gadget *);
	void			(*suspend)(struct usb_gadget *);
	void			(*resume)(struct usb_gadget *);
};


int usb_gadget_register_func_driver (struct usb_func_driver *func_driver);
int usb_gadget_unregister_func_driver (struct usb_func_driver *driver);

struct usb_string {
	u8   id;
	char *s;
};

struct usb_gadget_strings {
	u16					language;	/* 0x0409 for en-us */
	struct usb_string	*strings;
};

int usb_gadget_get_string (struct usb_gadget_strings *table, int id, u8 *buf);
int usb_descriptor_fillbuf(void *, unsigned, const struct usb_descriptor_header **);

/* build config descriptor from single descriptor vector */
int usb_gadget_config_buf(const struct usb_config_descriptor *config,
						  void *buf, unsigned buflen,
						  const struct usb_descriptor_header **desc);

struct usb_ep * usb_ep_autoconfig (struct usb_gadget *gadget, struct usb_endpoint_descriptor *desc);
void  usb_ep_autoconfig_reset (struct usb_gadget *gadget);

#endif


