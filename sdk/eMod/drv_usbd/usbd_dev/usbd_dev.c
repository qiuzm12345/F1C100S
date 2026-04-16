/*
********************************************************************************************************************
*                                              usbd udisk
*
*                              (c) Copyright 2007-2009, javen.China
*										All	Rights Reserved
*
* File Name 	: usbd_dev.c
*
* Author 		: javen
*
* Version 		: 1.0
*
* Date 			: 2009.06.02
*
* Description 	:
*
* History 		:
*
********************************************************************************************************************
*/
#include  "usb_config.h"
#include  "usbd_msc_para.h"
#include  "usbd_dev.h"

udisk_dev_t udisk_device;

/*
*********************************************************************
*                     check_usbd_dev_para
*
* Description:
*    打开usb_monitor 设备
* Arguments:
*    usbd_device  :  input.  待检查的设备句柄
*    usbd_dev     :  input.  USBD总的数据结构
* Returns:
*    放回成功或失败
* note:
*    无
*
*********************************************************************
*/
s32 check_usbd_udisk_dev_para(udisk_sub_dev_t *udisk_sub_dev, udisk_dev_t *udisk_dev)
{
	u32 i = 0;

	//--<1>--check input
	if(udisk_sub_dev == NULL || udisk_dev == NULL){
		DMSG_PANIC("ERR: check_udisk_dev_para: input == NULL\n");
		return EPDK_FALSE;
	}

	//--<2>--find aim
	for(i = 0; i < USBD_UDISK_MAX_OPEN_CNT; i++){
		if(udisk_sub_dev == &(udisk_dev->udisk_sub_dev[i])){
			return EPDK_TRUE;
		}
	}

	return EPDK_FALSE;
}

/*
*********************************************************************
*                     usbd_udisk_open
*
* Description:
*    打开 udisk 设备
* Arguments:
*    open_arg  :  udisk 设备使用的参数
*    mode      :  打开模式
* Returns:
*    返回打开的设备句柄
* note:
*    无
*
*********************************************************************
*/
__hdle usbd_udisk_open(void * open_arg ,__u32 mode)
{
	udisk_dev_t *udisk_dev = &udisk_device;
	u32 i = 0;

	for(i = 0; i < USBD_UDISK_MAX_OPEN_CNT; i++){
		if(udisk_dev->udisk_sub_dev[i].used == 0){
			udisk_dev->udisk_sub_dev[i].used = 1;
			udisk_dev->cnt++;

			return (__hdle)&(udisk_dev->udisk_sub_dev[i]);
		}
	}

	DMSG_PANIC("ERR: usbd_open: over usb udisk max open times(%d)\n", USBD_UDISK_MAX_OPEN_CNT);

	return NULL;
}

/*
*********************************************************************
*                     usbd_udisk_close
*
* Description:
*    关闭 udisk 设备
* Arguments:
*    hDev  :  申请的设备句柄
* Returns:
*    EPDK_OK 	:   success
*    EPDK_FAIL  :   fail
* note:
*    无
*
*********************************************************************
*/
__s32 usbd_udisk_close (__hdle hDev)
{
	udisk_dev_t *udisk_dev = &udisk_device;
	udisk_sub_dev_t *udisk_sub_dev = (udisk_sub_dev_t *)hDev;

	if(udisk_dev == NULL || udisk_sub_dev == NULL){
		DMSG_PANIC("ERR: usbd_udisk_close: input == NULL\n");
		return EPDK_FAIL;
	}

	if(check_usbd_udisk_dev_para(udisk_sub_dev, udisk_dev) == EPDK_TRUE){
		if(udisk_sub_dev->used){
			udisk_sub_dev->used = 0;
			return EPDK_OK;
		}
	}

	DMSG_PANIC("ERR: usbd_udisk_close: udisk device is not open\n");

	return EPDK_FAIL;
}

/*
*********************************************************************
*                     usbd_udisk_write
*
* Description:
*    写 udisk 设备
* Arguments:
*      pBuffer：要写的缓冲区
*      blk：       扇区号
*      n：          块数
*      hDev：   文件句柄
* Returns:
*    x_ok 	:   success
*    x_fail :   fail
* note:
*    无
*
*********************************************************************
*/
__u32 usbd_udisk_write(const void * pBuffer, __u32 blk, __u32 n, __hdle hDev)
{
	DMSG_PANIC("ERR: usbd_udisk_write is not support\n");

	return 0;
}

/*
*********************************************************************
*                     usbd_udisk_read
*
* Description:
*    读 udisk 设备
* Arguments:
*      pBuffer：要写的缓冲区
*      blk：       扇区号
*      n：          块数
*      hDev：   文件句柄
* Returns:
*    x_ok 	:   success
*    x_fail :   fail
* note:
*    无
*
*********************************************************************
*/
__u32 usbd_udisk_read(void * pBuffer, __u32 blk, __u32 n, __hdle hDev)
{
	DMSG_PANIC("ERR: usbd_udisk_read is not support\n");

	return 0;
}

/*
****************************************************************************************************
*
*                                          usbd_udisk_ioctrl
*描述:
*      向设备发控制命令
*参数:
*      hDev：    文件句柄
*      Cmd：     命令
*      Aux：      可选参数
*      pBuffer：数据缓冲区
*
*返回值:
*    EPDK_OK 	:   success
*    EPDK_FAIL  :   fail
*
****************************************************************************************************
*/
__s32 usbd_udisk_ioctrl(__hdle hDev, __u32 Cmd, __s32 Aux, void *pBuffer)
{
	udisk_dev_t *udisk_dev = &udisk_device;
	udisk_sub_dev_t *udisk_sub_dev = (udisk_sub_dev_t *)hDev;

	if(udisk_dev == NULL || udisk_sub_dev == NULL){
		DMSG_PANIC("ERR: usbd_udisk_ioctrl: input == NULL\n");
		return EPDK_FAIL;
	}

//    DMSG_INFO("usbd_udisk_ioctrl: cmd = 0x%x\n", Cmd);

	switch(Cmd){
		case USBD_UDISK_CMD_GET_STATUS:
			{
				udisk_info_t *udisk_info = NULL;

				if(pBuffer == NULL){
					DMSG_PANIC("ERR: usbd_udisk_ioctrl: GET_STATUS, input == NULL\n");
					return EPDK_FAIL;
				}

				udisk_info = (udisk_info_t *)pBuffer;

				udisk_info->udisk_status = get_udisk_status();

//				DMSG_INFO("UDISK: udisk_status = 0x%x\n", udisk_info->udisk_status);
			}
		break;

		default:
			DMSG_PANIC("ERR: usbd_udisk_ioctrl: unkown cmd(0x%x)\n", Cmd);
			return EPDK_FAIL;
	}

	return EPDK_OK;
}

static __dev_devop_t usbd_udisk_op = {
	usbd_udisk_open,
	usbd_udisk_close,
	usbd_udisk_read,
	usbd_udisk_write,
	usbd_udisk_ioctrl
};

/*
*********************************************************************
*                     usbd_udisk_init
*
* Description:
*    udisk 设备初始化
* Arguments:
*    void
* Returns:
*    EPDK_OK 	:   success
*    EPDK_FAIL  :   fail
* note:
*    无
*
*********************************************************************
*/
__s32 usbd_udisk_init(void)
{
	udisk_dev_t *udisk_dev = &udisk_device;

	//--<1>--初始化环境变量
	eLIBs_memset(udisk_dev, 0, sizeof(udisk_dev_t));

	//--<2>--向系统注册设备
	udisk_dev->reghandle = esDEV_DevReg(DEV_CLASS_USBD, USBD_UDISK_DEVICE_NAME, &usbd_udisk_op, NULL);
	if(udisk_dev->reghandle == NULL){
		DMSG_PANIC("ERR: usbd_udisk_init: esDEV_DevReg, failed\n");
		return EPDK_FAIL;
	}

	return EPDK_OK;
}

/*
*********************************************************************
*                     usbd_udisk_exit
*
* Description:
*    向系统申请注销 usbd_udisk 设备
* Arguments:
*    void
* Returns:
*    EPDK_OK 	:   success
*    EPDK_FAIL  :   fail
* note:
*    无
*
*********************************************************************
*/
__s32 usbd_udisk_exit(void)
{
	udisk_dev_t *udisk_dev = &udisk_device;

	if(udisk_dev == NULL){
		DMSG_PANIC("ERR: usbd_udisk_exit, input == NULL\n");
		return EPDK_FAIL;
	}

	return esDEV_DevUnreg(udisk_dev->reghandle);
}






