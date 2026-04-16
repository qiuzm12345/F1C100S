/*
*********************************************************************************************************
*											        eMOD
*						                    the Easy Module System
*                                               drv_key sub-system
*
*						        (c) Copyright 2006-2007, Steven.ZGJ China
*											All	Rights Reserved
*
* File   : drv_key.h
* Version: V1.0
* By     : steven.zgj
*********************************************************************************************************
*/
#ifndef _DRV_EXTIO_H_
#define _DRV_EXTIO_H_

#include "typedef.h"
#include "cfgs.h"

typedef enum __DRV_EXTIO_CMD
{
	DRV_EXTIO_CMD_READ_PIN       = 0,
	DRV_EXTIO_CMD_SET_PIN,
	DRV_EXTIO_CMD_CLEAR_PIN,

}__drv_extio_cmd_t;

#endif
