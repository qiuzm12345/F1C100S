/*
********************************************************************************************************************
*                                              usb device
*
*                              (c) Copyright 2007-2009, javen.China
*										All	Rights Reserved
*
* File Name 	: get_udisk_info.c
*
* Author 		: javen
*
* Version 		: 1.0
*
* Date 			: 2009.07.02
*
* Description 	: 从注册表中获取U盘设备信息
*
* History 		:
*
********************************************************************************************************************
*/

#include  "usb_base_types.h"
#include  "epdk.h"
#include "udc_platform_os.h"
#include  "get_udisk_info.h"

#define  USB_DEVICE_STRING_RAMDON_SEED				0x0FFFFFFF


reg_udisk_info_t reg_udisk_info;
__hdle  usb_reg_h_node = NULL;

static void print_udisk_info(reg_udisk_info_t  *udisk_info)
{
	DMSG_INFO("-----------------reg udisk info--------------------\n");
	DMSG_INFO("VID                   = %x\n",  udisk_info->VID);
	DMSG_INFO("PID                   = %x \n", udisk_info->PID);
	DMSG_INFO("Manufacturer          = %s\n", udisk_info->Manufacturer);
	DMSG_INFO("Product               = %s\n", udisk_info->Product);
	DMSG_INFO("Serial                = %s\n", udisk_info->Serial);

	DMSG_INFO("VendorInformation     = %s\n", udisk_info->VendorInformation);
	DMSG_INFO("ProductIdentification = %s\n", udisk_info->ProductIdentification);
	DMSG_INFO("ProductRevision       = %s\n", udisk_info->ProductRevision);

	DMSG_INFO("mode                  = %d\n", udisk_info->mode);
	DMSG_INFO("udisk_serial          = %s\n", udisk_info->udisk_serial);
	DMSG_INFO("---------------------------------------------------\n");
}

/*
*******************************************************************************
*                     cut_str_hex
* Description:
*     删除字符串前面的 0x 或者 0X
*
* Parameters:
*
* Return value:
*
* note:
*
*******************************************************************************
*/
static __u32 is_have_str_hex(char *src_str)
{
	if(src_str == NULL){
		DMSG_PANIC("ERR: input error\n");
		return 0;
	}

	if(src_str[0] == '0'){
		if(src_str[1] == 'x' || src_str[1] == 'X'){
			return 1;
		}
	}

	return 0;
}


/*
*******************************************************************************
*                     udisk_parse
* Description:
*
* Parameters:
*
* Return value:
*
* note:
*
*******************************************************************************
*/
s32 udisk_parse(__hdle h_node, reg_udisk_info_t  *udisk_info)
{
	char key_value[32];
	char *temp_str = NULL;

	if(h_node == NULL || udisk_info == NULL){
		__wrn("ERR: udisk_parse input == NULL\n");
		return EPDK_FAIL;
	}

	//-------------------------------------------------------
	//
	//    USB 接口配置信息
	//
	//-------------------------------------------------------

	/* USB VID */
	eLIBs_memset(key_value, 0, 32);
	if(eLIBs_RegGetKeyValue(h_node, SET_UDISK_INFO, KEY_USB_VID, key_value) == EPDK_OK){
		if(is_have_str_hex(key_value)){
			temp_str = &key_value[2];
		}else{
			temp_str = key_value;
		}

		udisk_info->VID = eLIBs_strtol(temp_str, NULL, 16);
	}else{
		__wrn("wrn: eLIBs_RegGetKeyValue \"%s\" failed\n", KEY_USB_VID);
	}

	/* USB PID */
	eLIBs_memset(key_value, 0, 32);
	if(eLIBs_RegGetKeyValue(h_node, SET_UDISK_INFO, KEY_USB_PID, key_value) == EPDK_OK){
		if(is_have_str_hex(key_value)){
			temp_str = &key_value[2];
		}else{
			temp_str = key_value;
		}

		udisk_info->PID = eLIBs_strtol(temp_str, NULL, 16);
	}else{
		__wrn("wrn: eLIBs_RegGetKeyValue \"%s\" failed\n", KEY_USB_PID);
	}

	/* USB Manufacturer */
	eLIBs_memset(key_value, 0, 32);
	if(eLIBs_RegGetKeyValue(h_node, SET_UDISK_INFO, KEY_USB_MANUFACTURER, key_value) == EPDK_OK){
		eLIBs_memcpy(udisk_info->Manufacturer, key_value, 32);
	}else{
		__wrn("wrn: eLIBs_RegGetKeyValue \"%s\" failed\n", KEY_USB_MANUFACTURER);
	}

	/* USB Product */
	eLIBs_memset(key_value, 0, 32);
	if(eLIBs_RegGetKeyValue(h_node, SET_UDISK_INFO, KEY_USB_PRODUCT, key_value) == EPDK_OK){
		eLIBs_memcpy(udisk_info->Product, key_value, 32);
	}else{
		__wrn("wrn: eLIBs_RegGetKeyValue \"%s\" failed\n", KEY_USB_PRODUCT);
	}

	//USB Serial
	eLIBs_memset(key_value, 0, 32);
	if(eLIBs_RegGetKeyValue(h_node, SET_UDISK_INFO, KEY_USB_SERIAL, key_value) == EPDK_OK){
		eLIBs_memcpy(udisk_info->Serial, key_value, 32);
	}else{
		__wrn("wrn: eLIBs_RegGetKeyValue \"%s\" failed\n", KEY_USB_SERIAL);
	}

	//-------------------------------------------------------
	//
	//    USB 设备配置信息
	//
	//-------------------------------------------------------
	//vendor
	eLIBs_memset(key_value, 0, 32);
	if(eLIBs_RegGetKeyValue(h_node, SET_UDISK_INFO, KEY_VENDOR, key_value) == EPDK_OK){
		eLIBs_memcpy(udisk_info->VendorInformation, key_value, 8);
	}else{
		__wrn("wrn: eLIBs_RegGetKeyValue \"%s\" failed\n", KEY_VENDOR);
	}

	//product
	eLIBs_memset(key_value, 0, 32);
	if(eLIBs_RegGetKeyValue(h_node, SET_UDISK_INFO, KEY_PRODUCT, key_value) == EPDK_OK){
		eLIBs_memcpy(udisk_info->ProductIdentification, key_value, 16);
	}else{
		__wrn("wrn: eLIBs_RegGetKeyValue \"%s\" failed\n", KEY_PRODUCT);
	}

	//revision
	eLIBs_memset(key_value, 0, 32);
	if(eLIBs_RegGetKeyValue(h_node, SET_UDISK_INFO, KEY_REVISION, key_value) == EPDK_OK){
		eLIBs_memcpy(udisk_info->ProductRevision, key_value, 4);
	}else{
		__wrn("wrn: eLIBs_RegGetKeyValue \"%s\" failed\n", KEY_REVISION);
	}

	//-------------------------------------------------------
	//
	//    其它
	//
	//-------------------------------------------------------

	//mode
	eLIBs_memset(key_value, 0, 32);
	if(eLIBs_RegGetKeyValue(h_node, SET_UDISK_INFO, KEY_MODE, key_value) == EPDK_OK){
		udisk_info->mode = eLIBs_strtol(key_value, NULL, 10);
	}else{
		__wrn("wrn: eLIBs_RegGetKeyValue \"%s\" failed\n", KEY_MODE);
	}

	//修正后的 USB Serial
	eLIBs_memset(key_value, 0, 32);
	if(eLIBs_RegGetKeyValue(h_node, SET_UDISK_INFO, KEY_USB_UDISK_SERIAL, key_value) == EPDK_OK){
		eLIBs_memcpy(udisk_info->udisk_serial, key_value, 32);
	}else{
		__wrn("wrn: eLIBs_RegGetKeyValue \"%s\" failed\n", KEY_USB_UDISK_SERIAL);
	}

	print_udisk_info(udisk_info);

	return EPDK_OK;
}

/*
*******************************************************************************
*                     get_udisk_info
* Description:
*
* Parameters:
*
* Return value:
*
* note:
*
*******************************************************************************
*/
s32 get_udisk_info(reg_udisk_info_t  *udisk_info)
{
	if(udisk_info == NULL){
		__wrn("ERR: get_udisk_info input == NULL\n");
		return EPDK_FAIL;
	}

	eLIBs_memcpy(udisk_info, &reg_udisk_info, sizeof(reg_udisk_info_t));

	return EPDK_OK;
}
#if 0
/*
*******************************************************************************
*                     reg_save_udisk_serial
* Description:
*     把U盘的序列号保存到注册表中
*
* Parameters:
*
*
* Return value:
*
*
* note:
*
*
*******************************************************************************
*/
static __s32 reg_save_udisk_serial(void)
{
	__u32 ramdom = 0;
	char p_temp[32];
	__s32 ret = 0;

	USB_OS_MEMSET(p_temp, 0, sizeof(p_temp));

	/* 获得随机字符串 */
	ramdom = USB_OS_eLIBs_ramdom(USB_DEVICE_STRING_RAMDON_SEED);

	USB_OS_MEMSET(p_temp, 0, 32);
	USB_OS_eLIBs_uint2str_dec(ramdom, p_temp);
	DMSG_INFO("ramdom = %s\n", p_temp);

	ret = eLIBs_RegCreateKey(usb_reg_h_node, SET_UDISK_INFO, KEY_USB_UDISK_SERIAL, p_temp);
	if(ret != EPDK_OK){
		__wrn("ERR: reg_save_udisk_serial failed\n");
		return -1;
	}

	return 0;
}

/*
*******************************************************************************
*                     reg_is_udisk_serial_exist
*
* Description:
*     查询注册表中是否已经存在U盘的序列号了。
*
* Parameters:
*
*
* Return value:
*
*
* note:
*
*
*******************************************************************************
*/
static __s32 reg_is_udisk_serial_exist(void)
{
	char key_value[32];

	/* 是否可以获得serial的值? */
	if(eLIBs_RegGetKeyValue(usb_reg_h_node, SET_UDISK_INFO, KEY_USB_UDISK_SERIAL, key_value) == EPDK_FAIL){
		__wrn("ERR: eLIBs_RegGetKeyValue USBD_REG_KEY_SERIAL failed\n");
		return 0;
	}

	return 1;
}
#endif


/*
*******************************************************************************
*                     get_usbd_info_init
* Description:
*
* Parameters:
*
* Return value:
*
* note:
*
*******************************************************************************
*/
s32 get_usbd_info_init(void)
{
	int val;
	char str[32];
	reg_udisk_info_t  *udisk_info = &reg_udisk_info;

	eLIBs_memset(udisk_info, 0, sizeof(reg_udisk_info_t));

	if(EPDK_OK == esCFG_GetKeyValue("usb_para", "mode", &val, 1))
	{
		udisk_info->mode = val;
	}

	if(EPDK_OK == esCFG_GetKeyValue("usb_para", "pid", &val, 1))
	{
		udisk_info->PID = val;
	}

	if(EPDK_OK == esCFG_GetKeyValue("usb_para", "vid", &val, 1))
	{
		udisk_info->VID = val;
	}

	eLIBs_memset(str, 0, sizeof(str));
	if(EPDK_OK == esCFG_GetKeyValue("usb_para", "vendor", (int*)str, sizeof(str)/sizeof(int)))
	{
		eLIBs_strncpy((char *)udisk_info->VendorInformation, str, sizeof(str));
	}

	eLIBs_memset(str, 0, sizeof(str));
	if(EPDK_OK == esCFG_GetKeyValue("usb_para", "product", (int*)str, sizeof(str)/sizeof(int)))
	{
		eLIBs_strncpy((char *)udisk_info->ProductIdentification, str, sizeof(str));
	}

	eLIBs_memset(str, 0, sizeof(str));
	if(EPDK_OK == esCFG_GetKeyValue("usb_para", "USB_Manufacturer", (int*)str, sizeof(str)/sizeof(int)))
	{
		eLIBs_strncpy((char *)udisk_info->Manufacturer, str, sizeof(str));
	}

	eLIBs_memset(str, 0, sizeof(str));
	if(EPDK_OK == esCFG_GetKeyValue("usb_para", "USB_Product", (int*)str, sizeof(str)/sizeof(int)))
	{
		eLIBs_strncpy((char *)udisk_info->Product, str, sizeof(str));
	}

	return EPDK_OK;
}

/*
*******************************************************************************
*                     get_usbd_info_exit
* Description:
*
* Parameters:
*
* Return value:
*
* note:
*
*******************************************************************************
*/
s32 get_usbd_info_exit(void)
{

	eLIBs_memset(&reg_udisk_info, 0, sizeof(reg_udisk_info_t));

	return EPDK_OK;
}


