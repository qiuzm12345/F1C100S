/*
*************************************************************************************
*                         			      Melis
*					         USB Audio class function driver
*
*				        (c) Copyright 2006-2011, All winners Co,Ld.
*							       All Rights Reserved
*
* File Name 	: uac_config.c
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
#include "u_audio.h"
#include "uac_spec.h"


