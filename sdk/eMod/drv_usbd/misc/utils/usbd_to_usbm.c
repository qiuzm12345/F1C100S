/*
********************************************************************************************************************
*                                              usb device
*
*                              (c) Copyright 2007-2009, javen.China
*										All	Rights Reserved
*
* File Name 	: usbd_to_usbm.c
*
* Author 		: javen
*
* Version 		: 1.0
*
* Date 			: 2009.05.27
*
* Description 	: usbd和usb_monitor的交互窗口
*
* History 		:
*
********************************************************************************************************************
*/
#include  "usb_config.h"
#include  "usbd_to_usbm.h"

static ES_FILE *usbm_hdle = NULL;

/*
*********************************************************************
*                     init_usbm_op
*
* Description:
*    打开usb_monitor设备
* Arguments:
*    void
* Returns:
*    x_ok 	:   success
*    x_fail :   fail
* note:
*    无
*
*********************************************************************
*/
s32 init_usbm_op(void)
{
	if(usbm_hdle)
	{
		return 0;
	}

	usbm_hdle = eLIBs_fopen("b:\\HWSC\\hwsc", "rb+");
	if(usbm_hdle == NULL){
		DMSG_PANIC("ERR: init_usbm_op: eLIBs_fopen failed\n");
		return -1;
	}

	return 0;
}

/*
*********************************************************************
*                     exit_usbm_op
*
* Description:
*    关闭usb_monitor设备
* Arguments:
*    void
* Returns:
*    x_ok 	:   success
*    x_fail :   fail
* note:
*    无
*
*********************************************************************
*/
s32 exit_usbm_op(void)
{
	s32 ret = 0;

	if(usbm_hdle == NULL){
		DMSG_PANIC("ERR: exit_usbm_op, usbm_hdle == NULL\n");
		return -1;
	}

	ret = eLIBs_fclose(usbm_hdle);
	if(ret == EPDK_FAIL){
		DMSG_PANIC("ERR: exit_usbm_op: eLIBs_fclose failed\n");
		return -1;
	}

	usbm_hdle = NULL;

	return 0;
}

/*
*********************************************************************
*                     usbm_sendcmd
*
* Description:
*    给usb_monitor发送命令
* Arguments:
*    cmd  : input. command
* Returns:
*    x_ok 	:   success
*    x_fail :   fail
* note:
*    无
*
*********************************************************************
*/
s32 usbm_sendcmd(__u32 Cmd, __s32 Aux, void *pBuffer)
{
	s32 ret = 0;

	if(usbm_hdle == NULL){
		DMSG_PANIC("ERR: usbm_sendcmd, usbm_hdle == NULL\n");
		return -1;
	}

	ret = eLIBs_fioctrl(usbm_hdle, Cmd, 0, pBuffer);
	if(ret == EPDK_FAIL){
		DMSG_PANIC("ERR: usbm_sendcmd: execute cmd(0x%x) failed\n", Cmd);
		return -1;
	}

	return 0;
}


