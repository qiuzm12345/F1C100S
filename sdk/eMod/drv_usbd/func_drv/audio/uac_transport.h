/*
*************************************************************************************
*                         			      Melis
*					         USB Audio class function driver
*
*				        (c) Copyright 2006-2011, All winners Co,Ld.
*							       All Rights Reserved
*
* File Name 	: uac_transport.h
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

#ifndef  __UAC_TRANSPORT_H__
#define  __UAC_TRANSPORT_H__

s32 uac_transfer(struct uac_dev *uac, struct usb_ep *ep, struct usb_request *req);

#endif   //__UAC_TRANSPORT_H__

