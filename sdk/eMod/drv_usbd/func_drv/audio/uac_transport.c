/*
*************************************************************************************
*                         			      Melis
*					         USB Audio class function driver
*
*				        (c) Copyright 2006-2011, All winners Co,Ld.
*							       All Rights Reserved
*
* File Name 	: uac_transport.c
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

#include "epdk.h"

#include "usb_base_types.h"
#include "usb_config.h"
#include "usb_list.h"
#include "usb_ch9.h"
#include "udc_platform_os.h"
#include "usb_slave_interface.h"

#include "uac_i.h"
#include "uac_transport.h"

/*
*******************************************************************************
*                     start_transfer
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
s32 uac_transfer(struct uac_dev *uac, struct usb_ep *ep, struct usb_request *req)
{
    s32 ret = 0;

	req->no_interrupt = 1;

    ret = usb_ep_queue(ep, req);
    if(ret != 0 && ret != -ESHUTDOWN){
        DMSG_PANIC("err: error in submission: %s --> %d\n", ep->name, ret);
        return ret;
    }

    return 0;
}


