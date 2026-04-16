/*===============================================================================================*
*
*                                            Aone project ---- update subsystem
*
*                             Copyright(C), 2006-2009, SoftWinners Microelectronic Co., Ltd.
*											       All Rights Reserved
*
* File Name : 	session_i.h
*				
* Author 	:  
*				holigun(glhuang)
* Version 	: 
*				v1.0
* Date 		: 
*				2009.02.26
* Desc		: 
*				
* History 	:
* [Author]		[version]		[time]             [description]
*
* holi			1.0				2009.02.26         create this file
*
*================================================================================================
*/
#ifndef	_SESSION_I_H_
#define	_SESSION_I_H_

#include "update_basetypes.h"
#include  "session.h"

struct domain_info
{
	u8 active_domain_nr;		//实际上的active的domain数目
	u8 support_domain_nr;			//实际上的support的domain数目
	u16	active_domain[GET_INFO_MAX_ACTIVE_DOMAIN];
	u16 supportd_domain[GET_INFO_MAX_SUPPORT_DOMAIN];
};


#endif	//_SESSION_I_H_
