/*
*************************************************************************************
*                         			      Melis
*					         USB Audio class function driver
*
*				        (c) Copyright 2006-2011, All winners Co,Ld.
*							       All Rights Reserved
*
* File Name 	: uac_i.h
*
* Author 		: javen
*
* Description 	:
*
* History 		:
*      <author>    		<time>       	<version >    		<desc>
*       javen     	  2011-10-25           1.0          create this file
*
*************************************************************************************
*/
#ifndef  __UAC_I_H__
#define  __UAC_I_H__

#include "u_audio.h"

#define  UAC_EP0_BUFSIZE        256
#define  UAC_ISO_EP_BUFSIZE     192
#define  UAC_INT_EP_BUFSIZE     8

#define  UAC_TRABSFER_BUFFER_SIZE   (16 * 1024)

#define  UAC_DELAYED_STATUS  (UAC_EP0_BUFSIZE + 999) // An impossibly large value

//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------
struct uac_dev;
typedef void (*uac_routine_t)(struct uac_dev *);

enum uac_state {
    UAC_STATE_IDLE = 0,
    UAC_STATE_RESET,
    UAC_STATE_INTERFACE_CHANGE,
    UAC_STATE_CONFIG_CHANGE,
    UAC_STATE_DISCONNECT,
    UAC_STATE_EXIT,
    UAC_STATE_TERMINATED,
};

#define UAC_ATOMAIC_BITFLAGS_REGISTERED		    0
#define UAC_ATOMAIC_BITFLAGS_CLEAR_BULK_HALTS	1
#define UAC_ATOMAIC_BITFLAGS_SUSPENDED		    2

/* uac ctrl bitflags */
#define UAC_CTRL_BITFLAGS_MUTE_SET          0

#define UAC_CTRL_BITFLAGS_VOLUME_SET_CUR    1
#define UAC_CTRL_BITFLAGS_VOLUME_SET_MAX    2
#define UAC_CTRL_BITFLAGS_VOLUME_SET_MIN    3
#define UAC_CTRL_BITFLAGS_VOLUME_SET_RES    4
#define UAC_CTRL_BITFLAGS_VOLUME_SET_MEM    5

#define UAC_CTRL_BITFLAGS_SAMFREQ_SET_CUR   6
#define UAC_CTRL_BITFLAGS_SAMFREQ_SET_MAX   7
#define UAC_CTRL_BITFLAGS_SAMFREQ_SET_MIN   8
#define UAC_CTRL_BITFLAGS_SAMFREQ_SET_RES   9
#define UAC_CTRL_BITFLAGS_SAMFREQ_SET_MEM   10

struct uac_dev{
	const char *name;
	struct usb_gadget *gadget;

	struct usb_device_descriptor *device_descriptor;

	/* ep0 */
	struct usb_ep *ep0;
	struct usb_request *ep0req;
	volatile int ep0req_busy;
	u32 ep0_halt;

	volatile unsigned int ep0_req_tag;
	const char *ep0req_name;

	struct usb_ctrlrequest ctrl_req;
	u32 ctrl_bitflags;          /* 控制命令 */

	/* iso ep */
	struct usb_ep       *iso_out;
    struct usb_request  *iso_out_req;
	volatile int iso_out_req_busy;
	u32 iso_out_enabled;
	u32 iso_out_halt;
	u32 iso_out_req_invalid;

    /* int ep */
    struct usb_ep       *int_in;
    struct usb_request  *int_in_req;
	volatile int int_in_req_busy;
	u32 int_in_enabled;
	u32 int_in_halt;

    enum uac_state  state;

    u8 new_config;
    u8 cur_interface;                   /* 当前的接口编号 */
    u8 cur_altsetting;                  /* 当前的备用接口编号 */
	u8 exception_happen_flag;  			//flag. exception happen
    unsigned int exception_req_tag;

    unsigned int running;
    unsigned int config;
    unsigned int short_packet_received;
	unsigned int atomic_bitflags;

	u32 thread_id;
	USB_OS_KERNEL_EVENT * thread_event;		/* 只是用来控制thread的sleep/wakeup */
	USB_OS_KERNEL_EVENT * thread_notifier;	/* 用于thread和insmod/rmmod间的同步 */
	u8 thread_stop;                     /* flag. stop thread */

	struct u_audio audio;
};


#endif   //__UAC_I_H__

