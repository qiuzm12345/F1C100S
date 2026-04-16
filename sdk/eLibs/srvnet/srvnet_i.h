/*
********************************************************************************
*                                srvnet for http
*
*                (c) Copyright 2011-2015, All winners Co,Ld.
*                        All Right Reserved
*
* FileName		:  srvnet.h
*
* Author		:  Kingvan  <kingvan@allwinnertech.com>
*
* Date			:  2015/06/01
*
* History:
*		<time> 			<author>	 <version >		<desc>
*	   2015/06/01		Kingvan			1.0			build this file
*
********************************************************************************
*/
#include "epdk.h"


//#define SRVNET_INF_DEBUG	__log
#define SRVNET_INF_DEBUG(...)	//__log
#define SRVNET_ERR_DEBUG		__log

#define realloc(ptr, size)	esMEMS_Realloc(0, ptr, size)
#define calloc(cnt, size)   esMEMS_Calloc(0, cnt, size)
#define malloc(size)		esMEMS_Malloc(0, size)
#define free(ptr)			esMEMS_Mfree(0, ptr)


