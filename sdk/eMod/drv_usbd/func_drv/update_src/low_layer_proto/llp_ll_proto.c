/*===============================================================================================*
*
*                                            Aone project ---- update subsystem
*
*                             Copyright(C), 2006-2009, SoftWinners Microelectronic Co., Ltd.
*											       All Rights Reserved
*
* File Name : 
*				llp_ll_proto.c
* Author 	:  
*				holigun(glhuang)
* Version 	: 
*				v1.0
* Date 		: 
*				2009.02.25
* Desc		: 
*				
* History 	:
* [Author]		[version]		[time]             [description]
*
* holi			1.0				2009.02.25         create this file
*	
*================================================================================================
*/
#include "update_basetypes.h"
#include "llp_ll_proto.h"


/*
*************************************************************************************************
*                                               FUNCTION
*
* Description: 
*				link layer trans
* Arguments  : 
*				
* Returns    : 
*
* Notes      : 
*
*************************************************************************************************
*/
s32 llp_start_trans(struct usbd_req  * req)
{
	return usbd_req_queue(req);
}

/*
*************************************************************************************************
*                                               FUNCTION
*
* Description: 
*				send data
* Arguments  : 
*				
* Returns    : 
*
* Notes      : 
*
*************************************************************************************************
*/
s32 llp_stop_trans(struct usbd_req  * req)
{
	return usbd_req_dequeue (req);
}

