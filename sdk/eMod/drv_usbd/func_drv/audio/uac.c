/*
*************************************************************************************
*                         			      Melis
*					         USB Audio class function driver
*
*				        (c) Copyright 2006-2011, All winners Co,Ld.
*							       All Rights Reserved
*
* File Name 	: uac.c
*
* Author 		: javen
*
* Description 	: USB Audio class function driver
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

#include "uac_spec.h"
#include "uac_i.h"
#include "uac_transport.h"
#include "uac_protocol.h"
#include "usbd_to_usbm.h"


#include "uac.h"

#include "uac_config.c"

//-----------------------------------------------------------------------------
//  宏定义
//-----------------------------------------------------------------------------

#define  UAC_DRIVER_NAME		"USB Audio Class Function Driver"


#define  UAC_VENDOR_ID	 		0x1F3A  /* 厂商ID */
#define  UAC_PRODUCT_ID	 		0x1200  /* 产品ID */

#define  UAC_MANUFACTURER		"USB Developer"  		/* 厂商信息 	*/
#define  UAC_PRODUCT			"USB Audio Device"  	/* 产品信息 	*/
#define  UAC_VERSION			"20080411"  			/* 产品序列号 	*/

//There is only one configuration.
#define	UAC_CONFIG_VALUE		    1

#define UAC_AC_INTERFACE	        0
#define UAC_AS_INTERFACE	        1
#define UAC_AS_INTERFACES_NUM	    1

#define UAC_STRING_MANUFACTURER     1
#define UAC_STRING_PRODUCT          2
#define UAC_STRING_SERIAL           3
#define UAC_STRING_CONFIG           4
#define UAC_STRING_INTERFACE        5


//-----------------------------------------------------------------------------
//  数据结构 & 全局变量
//-----------------------------------------------------------------------------

#define UAC_FORMAT_TYPE_I_DISCRETE_DESC_SIZE(n)	(8 + (n * 3))
__packed struct uac_format_type_i_discrete_descriptor{
	__u8  bLength;
	__u8  bDescriptorType;
	__u8  bDescriptorSubtype;
	__u8  bFormatType;
	__u8  bNrChannels;
	__u8  bSubframeSize;
	__u8  bBitResolution;
	__u8  bSamFreqType;
	__u8  tSamFreq[1][3];
};

/* USB descriptor */
struct usb_device_descriptor uac_device_desc = {
	sizeof(struct usb_device_descriptor),   //bLength
	USB_DT_DEVICE,                  //bDescriptorType

    0x100,                          //bcdUSB
    USB_CLASS_PER_INTERFACE,        //bDeviceClass
	0,                              //bDeviceSubClass
	0,                              //bDeviceProtocol
	64,                             //bMaxPacketSize0

	UAC_VENDOR_ID,                  //idVendor
	UAC_PRODUCT_ID,                 //idProduct
	0x100,                          //bcdDevice

	UAC_STRING_MANUFACTURER,        //iManufacturer
	UAC_STRING_PRODUCT,             //iProduct
	UAC_STRING_SERIAL,              //iSerialNumber

	1						        //bNumConfigurations
};

struct usb_config_descriptor uac_config_desc = {
	sizeof(struct usb_config_descriptor),
	USB_DT_CONFIG,
							//wTotalLength computed by usb_gadget_config_buf()
	0,						//modified later
	2,	                    //bNumInterfaces
	UAC_CONFIG_VALUE,	    //bConfigurationValue
	UAC_STRING_CONFIG,	    //iConfiguration
	USB_CONFIG_ATT_ONE,		//bmAttributes, bus_power
	250,					//bMaxPower
};

static char uac_manufacturer[] = UAC_MANUFACTURER;
static char uac_product[]      = UAC_PRODUCT;
static char uac_serial[]       = UAC_VERSION;

/* string IDs are assigned dynamically */

struct usb_string uac_strings_dev[] = {
	{UAC_STRING_MANUFACTURER,	uac_manufacturer},
	{UAC_STRING_PRODUCT,	    uac_product},
	{UAC_STRING_SERIAL,		    uac_serial},
	{UAC_STRING_CONFIG,		    "Self-powered"},
	{UAC_STRING_INTERFACE,	    "USB Audio Class"},
	{0,0}
};

struct usb_gadget_strings uac_stringtab_dev = {
	0x0409,	/* en-us */
	uac_strings_dev,
};

struct usb_gadget_strings *uac_strings[] = {
	&uac_stringtab_dev,
	NULL,
};

/*
 * Audio Control
 */

/* B.3.1  Standard AC Interface Descriptor */
static struct usb_interface_descriptor ac_interface_desc = {
	USB_DT_INTERFACE_SIZE,          //bLength
	USB_DT_INTERFACE,               //bDescriptorType

    UAC_AC_INTERFACE,               //bInterfaceNumber
    0,                              //bAlternateSetting
	0,                              //bNumEndpoints
	USB_CLASS_AUDIO,                //bInterfaceClass
	USB_SUBCLASS_AUDIOCONTROL,      //bInterfaceSubClass

	0,                              //bInterfaceProtocol
	0                               //iInterface
};

DECLARE_UAC_AC_HEADER_DESCRIPTOR(1);

#define UAC_DT_AC_HEADER_LENGTH	UAC_DT_AC_HEADER_SIZE(UAC_AS_INTERFACES_NUM)

/* 1 input terminal, 1 output terminal and 1 feature unit */
#define UAC_DT_TOTAL_LENGTH (UAC_DT_AC_HEADER_LENGTH + UAC_DT_INPUT_TERMINAL_SIZE \
	+ UAC_DT_OUTPUT_TERMINAL_SIZE + UAC_DT_FEATURE_UNIT_SIZE(UAC_FEATURE_UNIT_CHANNEL_NUM))

/* B.3.2  Class-Specific AC Interface Descriptor */
static struct uac1_ac_header_descriptor_1 ac_header_desc = {
	UAC_DT_AC_HEADER_LENGTH,            //bLength
	USB_DT_CS_INTERFACE,                //bDescriptorType
	UAC_HEADER,                         //bDescriptorSubtype
	0x0100,                             //bcdADC
	UAC_DT_TOTAL_LENGTH,                //wTotalLength
	UAC_AS_INTERFACES_NUM,              //bInCollection
    UAC_AS_INTERFACE                    //baInterfaceNr
};

/* Input Terminal */
#define INPUT_TERMINAL_ID	1
static struct uac_input_terminal_descriptor input_terminal_desc = {
	UAC_DT_INPUT_TERMINAL_SIZE,     //bLength
	USB_DT_CS_INTERFACE,            //bDescriptorType
	UAC_INPUT_TERMINAL,             //bDescriptorSubtype
	INPUT_TERMINAL_ID,              //bTerminalID
	UAC_TERMINAL_STREAMING,         //wTerminalType
	0,                              //bAssocTerminal
	0,                              //bNrChannels
	0x3,                            //wChannelConfig
	0,                              //iChannelNames
	0                               //iTerminal
};

/* Feature Unit */
//DECLARE_UAC_FEATURE_UNIT_DESCRIPTOR(0);

#define FEATURE_UNIT_ID		2
static struct uac_feature_unit_descriptor feature_unit_desc = {
	UAC_DT_FEATURE_UNIT_SIZE(UAC_FEATURE_UNIT_CHANNEL_NUM),    //bLength
	USB_DT_CS_INTERFACE,            //bDescriptorType
	UAC_FEATURE_UNIT,               //bDescriptorSubtype
	FEATURE_UNIT_ID,                //bUnitID
	INPUT_TERMINAL_ID,              //bSourceID
	UAC_FEATURE_UNIT_CONTROL_SZIE,  //bControlSize
	(UAC_FU_MUTE | UAC_FU_VOLUME),  //bmaControls
	0,
	0                               //iFeature
};

/* Output Terminal */
#define OUTPUT_TERMINAL_ID	3
static struct uac1_output_terminal_descriptor output_terminal_desc = {
	UAC_DT_OUTPUT_TERMINAL_SIZE,    //bLength
	USB_DT_CS_INTERFACE,            //bDescriptorType
	UAC_OUTPUT_TERMINAL,            //bDescriptorSubtype
	OUTPUT_TERMINAL_ID,             //bTerminalID
	UAC_OUTPUT_TERMINAL_SPEAKER,    //wTerminalType
	0,                              //bAssocTerminal
	FEATURE_UNIT_ID,                //bSourceID
	0,                              //iTerminal
};

/*
 * Audio Streaming
 */

/* B.4.1  Standard AS Interface Descriptor */
static struct usb_interface_descriptor as_interface_alt_0_desc = {
	USB_DT_INTERFACE_SIZE,          //bLength
	USB_DT_INTERFACE,               //bDescriptorType
	UAC_AS_INTERFACE,               //bInterfaceNumber
	0,                              //bAlternateSetting
	0,                              //bNumEndpoints
	USB_CLASS_AUDIO,                //bInterfaceClass
	USB_SUBCLASS_AUDIOSTREAMING,    //bInterfaceSubClass
	0,                              //bInterfaceProtocol
	0                               //iInterface
};

static struct usb_interface_descriptor as_interface_alt_1_desc = {
	USB_DT_INTERFACE_SIZE,          //bLength
	USB_DT_INTERFACE,               //bDescriptorType
	UAC_AS_INTERFACE,               //bInterfaceNumber
	1,                              //bAlternateSetting
	1,                              //bNumEndpoints
	USB_CLASS_AUDIO,                //bInterfaceClass
	USB_SUBCLASS_AUDIOSTREAMING,    //bInterfaceSubClass
	0,                              //bInterfaceProtocol
	0                               //iInterface
};

/* B.4.2  Class-Specific AS Interface Descriptor */
static struct uac1_as_header_descriptor as_header_desc = {
	UAC_DT_AS_HEADER_SIZE,  //bLength
	USB_DT_CS_INTERFACE,    //bDescriptorType
	UAC_AS_GENERAL,         //bDescriptorSubtype
	INPUT_TERMINAL_ID,      //bTerminalLink
	1,                      //bDelay
	UAC_FORMAT_TYPE_I_PCM,  //wFormatTag
};


//DECLARE_UAC_FORMAT_TYPE_I_DISCRETE_DESC(U_AUDIO_RATE_RANG);
static struct uac_format_type_i_discrete_descriptor as_type_i_desc = {
    UAC_FORMAT_TYPE_I_DISCRETE_DESC_SIZE(1),    //bLength
    USB_DT_CS_INTERFACE,    //bDescriptorType
    UAC_FORMAT_TYPE,        //bDescriptorSubtype
    UAC_FORMAT_TYPE_I,      //bFormatType
    0,                      //bNrChannels
    2,                      //bSubframeSize
    16,                     //bBitResolution
    1,                      //bSamFreqType
//    {0, 0, 0},            //tSamFreq
};

/* Standard ISO OUT Endpoint Descriptor */
static struct usb_endpoint_descriptor as_out_ep_desc = {
    USB_DT_ENDPOINT_AUDIO_SIZE,                             //bLength
    USB_DT_ENDPOINT,                                        //bDescriptorType
    USB_DIR_OUT,                                            //bEndpointAddress
    USB_ENDPOINT_SYNC_ADAPTIVE | USB_ENDPOINT_XFER_ISOC,    //bmAttributes
    UAC_ISO_EP_BUFSIZE,                                     //wMaxPacketSize
    4,                                                      //bInterval
    0,                                                      //bRefresh
    0                                                       //bSynchAddress
};

/* Class-specific AS ISO OUT Endpoint Descriptor */
static struct uac_iso_endpoint_descriptor as_iso_out_desc = {
    UAC_ISO_ENDPOINT_DESC_SIZE,     //bLength
    USB_DT_CS_ENDPOINT,             //bDescriptorType
    UAC_EP_GENERAL,                 //bDescriptorSubtype
    1,                              //bmAttributes
    2,                              //bLockDelayUnits
    512,                            //wLockDelay
};

static struct usb_descriptor_header *uac_desc[] = {
	(struct usb_descriptor_header *)&ac_interface_desc,
	(struct usb_descriptor_header *)&ac_header_desc,

	(struct usb_descriptor_header *)&input_terminal_desc,
	(struct usb_descriptor_header *)&output_terminal_desc,
	(struct usb_descriptor_header *)&feature_unit_desc,

	(struct usb_descriptor_header *)&as_interface_alt_0_desc,
	(struct usb_descriptor_header *)&as_interface_alt_1_desc,
	(struct usb_descriptor_header *)&as_header_desc,

	(struct usb_descriptor_header *)&as_type_i_desc,

	(struct usb_descriptor_header *)&as_out_ep_desc,
	(struct usb_descriptor_header *)&as_iso_out_desc,
	NULL,
};


static char g_uac_driver_name[] = UAC_DRIVER_NAME;
static struct usb_func_driver g_uac_driver;

struct uac_dev *g_uac_dev = NULL;

//-----------------------------------------------------------------------------
//  函数预定义
//-----------------------------------------------------------------------------

static s32 uac_sleep_thread(struct uac_dev * uac);
static s32 uac_wakeup_thread(struct uac_dev * uac);
static void uac_ep0_routine(struct uac_dev * uac);

/*
*******************************************************************************
*                     uac_control_command_in_process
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
static int uac_control_command_in_process(struct uac_dev *uac)
{
    return uac->ctrl_bitflags;
}

/*
*******************************************************************************
*                     uac_raise_control_command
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
static void uac_raise_control_command(struct uac_dev *uac)
{
    uac_wakeup_thread(uac);
}

/*
*******************************************************************************
*                     uac_set_control_command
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
static void uac_set_control_command(struct uac_dev *uac, u32 bitflags)
{
    __cpu_sr cpu_sr = 0;

    USB_OS_ENTER_CRITICAL(cpu_sr);
    set_bit(uac->ctrl_bitflags, bitflags);
    USB_OS_CPU_SR_Restore(cpu_sr);

    return;
}

/*
*******************************************************************************
*                     uac_clear_control_command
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
static void uac_clear_control_command(struct uac_dev *uac, u32 bitflags)
{
    __cpu_sr cpu_sr = 0;

    USB_OS_ENTER_CRITICAL(cpu_sr);
    clear_bit(uac->ctrl_bitflags, bitflags);
    USB_OS_CPU_SR_Restore(cpu_sr);

    return;
}

/*
*******************************************************************************
*                     uac_process_control_command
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
static int uac_process_control_command(struct uac_dev *uac)
{
    if(test_bit(uac->ctrl_bitflags, UAC_CTRL_BITFLAGS_MUTE_SET)){
        u_audio_set_mute(&uac->audio, uac->audio.control.mute_unprocess);
        uac->audio.control.mute_unprocess = 0;
        uac_clear_control_command(uac, UAC_CTRL_BITFLAGS_MUTE_SET);
    }

    if(test_bit(uac->ctrl_bitflags, UAC_CTRL_BITFLAGS_VOLUME_SET_CUR)){
        u_audio_set_volume(&uac->audio, uac->audio.control.volume_unprocess);
        uac->audio.control.volume_unprocess = 0;
        uac_clear_control_command(uac, UAC_CTRL_BITFLAGS_VOLUME_SET_CUR);
    }

    if(test_bit(uac->ctrl_bitflags, UAC_CTRL_BITFLAGS_SAMFREQ_SET_CUR)){
        u_audio_set_sampling_frequency(&uac->audio, uac->audio.control.sampling_frequency_unprocess);
        uac->audio.control.sampling_frequency_unprocess = 0;
        uac_clear_control_command(uac, UAC_CTRL_BITFLAGS_SAMFREQ_SET_CUR);
    }

    return 0;
}

/*
*******************************************************************************
*                     build_descriptor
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
s32 build_descriptor(struct uac_dev *uac)
{
	int rate = 0;

    /* device */
	uac_device_desc.bMaxPacketSize0 = uac->ep0->maxpacket;
	uac_device_desc.bcdUSB      = cpu_to_le16(0x100);
	uac_device_desc.idVendor    = cpu_to_le16(UAC_VENDOR_ID);
	uac_device_desc.idProduct   = cpu_to_le16(UAC_PRODUCT_ID);
	uac_device_desc.bcdDevice   = cpu_to_le16(0x100);

	/* interface */

	ac_header_desc.bcdADC       = cpu_to_le16(0x0100);
	ac_header_desc.wTotalLength = cpu_to_le16(UAC_DT_TOTAL_LENGTH);

	as_out_ep_desc.wMaxPacketSize = cpu_to_le16(UAC_ISO_EP_BUFSIZE);

	//as_iso_out_desc.wLockDelay  = 1;

	/* Set channel numbers */
	input_terminal_desc.bNrChannels = u_audio_get_play_channels(&uac->audio);

    /* Audio ep descriptor */
	as_type_i_desc.bNrChannels = u_audio_get_play_channels(&uac->audio);

	rate = u_audio_get_play_rate(&uac->audio);
	USB_OS_MEMCPY((void *)as_type_i_desc.tSamFreq[0], (void *)&rate, 3);

	return 0;
}

/*
*******************************************************************************
*                     populate_config_buf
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
int uac_populate_config_buf(struct usb_gadget *gadget,
                                    u8 *buf,
                                    u8 type,
                                    unsigned index)
{
	int	 len;
	struct usb_descriptor_header **function;

	if (index > 0) {
	    DMSG_PANIC("ERR: index must be zero\n");
		return -EINVAL;
	}

	function = uac_desc;

	len = usb_gadget_config_buf(&uac_config_desc,
	                            buf,
	                            UAC_EP0_BUFSIZE,
	                            (const struct usb_descriptor_header **)function);
	((struct usb_config_descriptor *) buf)->bDescriptorType = type;

	return len;
}

/*
*******************************************************************************
*                     __uac_set_intf_req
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
int __uac_set_intf_req(struct uac_dev *uac, const struct usb_ctrlrequest *ctrl)
{
    struct usb_request  *req = uac->ep0req;
    u8 *buffer = (u8 *)req->buf;

	u8  id      = ((le16_to_cpu(ctrl->wIndex) >> 8) & 0xFF);
	u16 len     = le16_to_cpu(ctrl->wLength);
	u16 w_value = le16_to_cpu(ctrl->wValue);
	u8  con_sel = (w_value >> 8) & 0xFF;    /* control selector */
	u8  cmd     = ctrl->bRequest; //(ctrl->bRequest & 0x0F);
	int value   = -EOPNOTSUPP;

	DMSG_UAC_DEBUG("uac_set_intf_req: bRequest 0x%x, w_value 0x%04x, len %d, entity %d\n",
			  ctrl->bRequest, w_value, len, id);

    switch(id){
        case FEATURE_UNIT_ID:
            switch(con_sel){
                case UAC_FU_MUTE:
                    if(cmd == UAC_SET_CUR){
                        uac->audio.control.mute_unprocess = buffer[0];
                        uac_set_control_command(uac, UAC_CTRL_BITFLAGS_MUTE_SET);
                        uac_raise_control_command(uac);
                        value = 0;
                    }
                break;

                case UAC_FU_VOLUME:
                    switch(cmd){
                        case UAC_SET_CUR:
                            /* 这里只支持整型，不支持浮点数，因此过滤到低于 1db 的数值 */
                            uac->audio.control.volume_unprocess = (u32)buffer[1];
                            uac_set_control_command(uac, UAC_CTRL_BITFLAGS_VOLUME_SET_CUR);
                            uac_raise_control_command(uac);
                            value = 0;
                        break;

                        case UAC_SET_MIN:
                        case UAC_SET_MAX:
                        case UAC_SET_RES:
                        case UAC_SET_MEM:
                            DMSG_PANIC("wrn: not support set interface UAC_FU_VOLUME cmd(%d)\n", cmd);
                        break;

                        default:
                            DMSG_PANIC("err: unkown set interface UAC_FU_VOLUME command(%d)\n", cmd);
                    }
                break;

                case UAC_FU_BASS:
                case UAC_FU_MID:
                case UAC_FU_TREBLE:
                case UAC_FU_GRAPHIC_EQUALIZER:
                case UAC_FU_AUTOMATIC_GAIN:
                case UAC_FU_DELAY:
                case UAC_FU_BASS_BOOST:
                case UAC_FU_LOUDNESS:
                    DMSG_PANIC("wrn: not support set interface FEATURE_UNIT_ID con_sel(%d)\n", con_sel);
                break;

                default:
                    DMSG_PANIC("err: unkown set interface FEATURE_UNIT_ID con_sel(%d)\n", con_sel);
            }
        break;

        case OUTPUT_TERMINAL_ID:
        case INPUT_TERMINAL_ID:
            DMSG_PANIC("wrn: not support set interface id(%d)\n", id);
        break;

        default:
            DMSG_PANIC("err: unkown set interface id(%d)\n", id);
    }

	if(value == -EOPNOTSUPP){
		DMSG_PANIC("PANIC : unknown class-specific control req "
			"%02x.%02x v%04x i%04x l%u\n",
			ctrl->bRequestType, ctrl->bRequest,
			le16_to_cpu(ctrl->wValue), ctrl->wIndex, ctrl->wLength);
	}

    return value;
}

/*
*******************************************************************************
*                     uac_set_intf_req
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
int uac_set_intf_req(struct uac_dev *uac, const struct usb_ctrlrequest *ctrl)
{
	int value   = -EOPNOTSUPP;

    USB_OS_MEMCPY(&uac->ctrl_req, ctrl, sizeof(struct usb_ctrlrequest));
    uac->ep0req->context = (void *)uac_ep0_routine;
    value = (int)ctrl->wLength;

    return value;
}

/*
*******************************************************************************
*                     uac_get_intf_req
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
int uac_get_intf_req(struct uac_dev *uac, const struct usb_ctrlrequest *ctrl)
{
    struct usb_request  *req = uac->ep0req;
    u8 *buffer = (u8 *)req->buf;

	u8  id      = ((le16_to_cpu(ctrl->wIndex) >> 8) & 0xFF);
	u16 len     = le16_to_cpu(ctrl->wLength);
	u16 w_value = le16_to_cpu(ctrl->wValue);
	u8  con_sel = (w_value >> 8) & 0xFF;    /* control selector */
	u8  cmd     = ctrl->bRequest; //(ctrl->bRequest & 0x0F);
	int value   = -EOPNOTSUPP;

	DMSG_UAC_DEBUG("uac_get_intf_req: bRequest 0x%x, w_value 0x%04x, len %d, entity %d\n",
			  ctrl->bRequest, w_value, len, id);

    switch(id){
        case FEATURE_UNIT_ID:
            switch(con_sel){
                case UAC_FU_MUTE:
                    if(cmd == UAC_GET_CUR){
                        buffer[0] = uac->audio.control.mute_current;
                        value = 1;
                    }
                break;

                case UAC_FU_VOLUME:
                    switch(cmd){
                        case UAC_GET_CUR:
                            buffer[0] = (uac->audio.control.volume_current >> 8) & 0xff;
                            buffer[1] = uac->audio.control.volume_current & 0xff;

                            value = 2;
                        break;

                        case UAC_GET_MIN:
                            buffer[0] = (uac->audio.control.volume_min >> 8) & 0xff;
                            buffer[1] = uac->audio.control.volume_min & 0xff;

                            value = 2;
                        break;

                        case UAC_GET_MAX:
                            buffer[0] = (uac->audio.control.volume_max >> 8) & 0xff;
                            buffer[1] = uac->audio.control.volume_max & 0xff;

                            value = 2;
                        break;

                        case UAC_GET_RES:
                            buffer[0] = (uac->audio.control.volume_resolution  >> 8) & 0xff;
                            buffer[1] = uac->audio.control.volume_resolution & 0xff;

                            value = 2;
                        break;

                        case UAC_GET_MEM:
                            DMSG_PANIC("wrn: not support get interface UAC_FU_VOLUME cmd(%d)\n", cmd);
                        break;

                        default:
                            DMSG_PANIC("err: unkown get interface UAC_FU_VOLUME command(%d)\n", cmd);
                    }
                break;

                case UAC_FU_BASS:
                case UAC_FU_MID:
                case UAC_FU_TREBLE:
                case UAC_FU_GRAPHIC_EQUALIZER:
                case UAC_FU_AUTOMATIC_GAIN:
                case UAC_FU_DELAY:
                case UAC_FU_BASS_BOOST:
                case UAC_FU_LOUDNESS:
                    DMSG_PANIC("wrn: not support get interface FEATURE_UNIT_ID con_sel(%d)\n", con_sel);
                break;

                default:
                    DMSG_PANIC("err: unkown get interface FEATURE_UNIT_ID con_sel(%d)\n", con_sel);
            }
        break;

        case OUTPUT_TERMINAL_ID:
        case INPUT_TERMINAL_ID:
            DMSG_PANIC("wrn: not support get interface id(%d)\n", id);
        break;

        default:
            DMSG_PANIC("err: unkown get interface id(%d)\n", id);
    }

	if(value == -EOPNOTSUPP){
		DMSG_PANIC("PANIC : unknown class-specific control req "
			"%02x.%02x v%04x i%04x l%u\n",
			ctrl->bRequestType, ctrl->bRequest,
			le16_to_cpu(ctrl->wValue), ctrl->wIndex, ctrl->wLength);
	}

    return value;
}

/*
*******************************************************************************
*                     __uac_set_endpoint_req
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
int __uac_set_endpoint_req(struct uac_dev *uac, const struct usb_ctrlrequest *ctrl)
{
    struct usb_request  *req = uac->ep0req;
    u8 *buffer = (u8 *)req->buf;

	u16 ep          = le16_to_cpu(ctrl->wIndex);
	u16 len         = le16_to_cpu(ctrl->wLength);
	u16 w_value     = le16_to_cpu(ctrl->wValue);
	int value       = -EOPNOTSUPP;

	DMSG_UAC_DEBUG("uac_set_endpoint_req: bRequest 0x%x, w_value 0x%04x, len %d, endpoint %d\n",
			   ctrl->bRequest, w_value, len, ep);

	switch (ctrl->bRequest) {
    	case UAC_SET_CUR:
    		uac->audio.control.sampling_frequency_unprocess = (u32)buffer[0] | ((u32)buffer[1] << 8) | ((u32)buffer[2] << 16);
            uac_set_control_command(uac, UAC_CTRL_BITFLAGS_SAMFREQ_SET_CUR);
            uac_raise_control_command(uac);
    		value = 0;
		break;

    	default:
    	    DMSG_PANIC("err: uac_set_endpoint_req, unkown request(%d)\n", ctrl->bRequest);
	}

	if(value == -EOPNOTSUPP){
		DMSG_PANIC("PANIC : unknown class-specific control req "
			"%02x.%02x v%04x i%04x l%u\n",
			ctrl->bRequestType, ctrl->bRequest,
			le16_to_cpu(ctrl->wValue), ctrl->wIndex, ctrl->wLength);
	}

	return value;
}

/*
*******************************************************************************
*                     uac_set_endpoint_req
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
int uac_set_endpoint_req(struct uac_dev *uac, const struct usb_ctrlrequest *ctrl)
{
	int value   = -EOPNOTSUPP;

    USB_OS_MEMCPY(&uac->ctrl_req, ctrl, sizeof(struct usb_ctrlrequest));
    uac->ep0req->context = (void *)uac_ep0_routine;
    value = (int)ctrl->wLength;

    return value;
}

/*
*******************************************************************************
*                     uac_get_endpoint_req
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
int uac_get_endpoint_req(struct uac_dev *uac, const struct usb_ctrlrequest *ctrl)
{
    struct usb_request  *req = uac->ep0req;
    u8 *buffer = (u8 *)req->buf;

	u16 ep          = le16_to_cpu(ctrl->wIndex);
	u16 len         = le16_to_cpu(ctrl->wLength);
	u16 w_value     = le16_to_cpu(ctrl->wValue);
	u32 SampleFreq  = 0;
	int value       = -EOPNOTSUPP;

	DMSG_UAC_DEBUG("uac_get_endpoint_req: bRequest 0x%x, w_value 0x%04x, len %d, endpoint %d\n",
			   ctrl->bRequest, w_value, len, ep);

	switch (ctrl->bRequest) {
    	case UAC_GET_CUR:
    		SampleFreq = uac->audio.control.sampling_frequency_current;

    		buffer[0] = SampleFreq & 0xff;
    		buffer[1] = (SampleFreq >> 8) & 0xff;
    		buffer[2] = (SampleFreq >> 16) & 0xff;
		    value = 3;
		break;

    	case UAC_GET_MIN:
    		SampleFreq = uac->audio.control.sampling_frequency_min;

    		buffer[0] = SampleFreq & 0xff;
    		buffer[1] = (SampleFreq >> 8) & 0xff;
    		buffer[2] = (SampleFreq >> 16) & 0xff;
		    value = 3;
		break;

    	case UAC_GET_MAX:
    		SampleFreq = uac->audio.control.sampling_frequency_max;

    		buffer[0] = SampleFreq & 0xff;
    		buffer[1] = (SampleFreq >> 8) & 0xff;
    		buffer[2] = (SampleFreq >> 16) & 0xff;
		    value = 3;
		break;

    	case UAC_GET_RES:
        	SampleFreq = uac->audio.control.sampling_frequency_resolution;

    		buffer[0] = SampleFreq & 0xff;
    		buffer[1] = (SampleFreq >> 8) & 0xff;
    		buffer[2] = (SampleFreq >> 16) & 0xff;

		    value = 3;
		break;

    	default:
    	    DMSG_PANIC("err: uac_get_endpoint_req, unkown request(%d)\n", ctrl->bRequest);
	}

	if(value == -EOPNOTSUPP){
		DMSG_PANIC("PANIC : unknown class-specific control req "
			"%02x.%02x v%04x i%04x l%u\n",
			ctrl->bRequestType, ctrl->bRequest,
			le16_to_cpu(ctrl->wValue), ctrl->wIndex, ctrl->wLength);
	}

	return 0;
}


/*
*******************************************************************************
*                     ep0_complete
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
static void uac_ep0_complete(struct usb_ep *ep, struct usb_request *req)
{
    struct uac_dev *dev = (struct uac_dev *) ep->driver_data;;

	if(req->status){
		DMSG_PANIC("ERR: ep0 transfer failed, status(%d), want(%d), real(%d)\n",
		           req->status, req->length, req->actual);
	}

	if(req->status == -ECONNRESET){		// Request was cancelled
		usb_ep_fifo_flush(ep);
	}

    /* 后处理 */
	if(req->status == 0 && req->context){
		((uac_routine_t)(req->context))(dev);
	}

    return ;
}

/*
*******************************************************************************
*                     uac_ep0_routine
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
static void uac_ep0_routine(struct uac_dev * uac)
{
	const struct usb_ctrlrequest *ctrl = &uac->ctrl_req;

    DMSG_UAC_DEBUG("uac_ep0_routine\n");

	switch (ctrl->bRequestType) {
    	case USB_DIR_OUT | USB_TYPE_CLASS | USB_RECIP_INTERFACE:
    		__uac_set_intf_req(uac, ctrl);
    	break;


    	case USB_DIR_OUT | USB_TYPE_CLASS | USB_RECIP_ENDPOINT:
    		__uac_set_endpoint_req(uac, ctrl);
    	break;
	}

    return ;
}

/*
*******************************************************************************
*                     iso_out_complete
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
static void uac_iso_out_complete(struct usb_ep *ep, struct usb_request *req)
{
    struct uac_dev *uac = (struct uac_dev *) ep->driver_data;
    __cpu_sr cpu_sr = 0;

    DMSG_UAC_DEBUG("uac_iso_out_complete: (%d, %d, %d)\n", req->length, req->actual, req->status);

	if(req->status){
		DMSG_PANIC("ERR: transfer failed, status(%d), want(%d), real(%d)\n",
		           req->status, req->length, req->actual);

		USB_OS_ENTER_CRITICAL(cpu_sr);
		uac->iso_out_req_invalid = 1;
		USB_OS_CPU_SR_Restore(cpu_sr);
	}

	if(req->status == -ECONNRESET){		// Request was cancelled
		usb_ep_fifo_flush(ep);
	}

	USB_OS_ENTER_CRITICAL(cpu_sr);
	uac->iso_out_req_busy = 0;
	uac->iso_out_req_invalid = 0;
	USB_OS_CPU_SR_Restore(cpu_sr);

    ((uac_routine_t)(req->context))(uac);

    return;
}

/*
*******************************************************************************
*                     uac_iso_out_routine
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
static void uac_iso_out_routine(struct uac_dev * uac)
{
    DMSG_UAC_DEBUG("uac_iso_out_routine\n");

    uac_wakeup_thread(uac);
}

#if 0
/*
*******************************************************************************
*                     iso_out_complete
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
static void uac_int_in_complete(struct usb_ep *ep, struct usb_request *req)
{
    struct uac_dev *uac = (struct uac_dev *) ep->driver_data;
    __cpu_sr cpu_sr = 0;

	if (req->status || req->actual != req->length){
		DMSG_PANIC("ERR: transfer failed, status(%d), want(%d), real(%d)\n",
		           req->status, req->actual, req->length);
	}

	if (req->status == -ECONNRESET){		// Request was cancelled
		usb_ep_fifo_flush(ep);
	}

	USB_OS_ENTER_CRITICAL(cpu_sr);
	uac->int_in_req_busy = 0;
	USB_OS_CPU_SR_Restore(cpu_sr);

    ((uac_routine_t)(req->context))(uac);

    return;
}

/*
*******************************************************************************
*                     uac_int_out_routine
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
static void uac_int_out_routine(struct uac_dev * uac)
{
    DMSG_UAC_DEBUG("uac_int_out_routine\n");

    uac_wakeup_thread(uac);
}
#endif

/*
*******************************************************************************
*                     uac_start_transfer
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
static s32 uac_start_transfer(struct uac_dev *uac,
                               struct usb_ep *ep,
                               struct usb_request *req,
                               u32 wait)
{
    s32 ret = 0;

	DMSG_UAC_DEBUG("uac_start_transfer: ep(%s), req(%d, %d, %d)\n",
	           ep->name, req->status, req->length, req->actual);

    ret = uac_transfer(uac, ep, req);
    if(ret != 0){
        DMSG_PANIC("err: uac_transfer failed\n");
        ret = -1;
        goto end;
    }

    if(wait){
       ret = uac_sleep_thread(uac);
        if(ret != 0){
            DMSG_PANIC("err: uac_sleep_thread failed\n");
            ret = -1;
            goto end;
        }
    }

end:
    return ret;
}

/*
*******************************************************************************
*                     uac_stop_transfer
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
static s32 uac_stop_transfer(struct uac_dev *uac,
                               struct usb_ep *ep,
                               struct usb_request *req)
{
    usb_ep_dequeue(ep, req);

    return 0;
}

/*
*******************************************************************************
*                     uac_set_halt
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
static int uac_set_halt(struct uac_dev *uac, struct usb_ep *ep, u32 *halt)
{
    //const char *name = NULL;

    //name = ep->name;
    //DMSG_INFO("%s set halt\n", name);

	DMSG_INFO("%s set halt\n", ep->name);

    *halt = 1;

    return usb_ep_set_halt(ep);
}

/*
*******************************************************************************
*                     uac_clear_halt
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
static int uac_clear_halt(struct uac_dev *uac, struct usb_ep *ep, u32 *halt)
{
    //const char *name = NULL;

    //name = ep->name;
    //DMSG_INFO("%s clear halt\n", name);
	DMSG_INFO("%s clear halt\n", ep->name);


    *halt = 0;

    return usb_ep_clear_halt(ep);
}

/*
*******************************************************************************
*                     uac_do_set_interface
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
static int uac_enable_endpoint(struct uac_dev *uac,
                                struct usb_ep *ep,
		                        const struct usb_endpoint_descriptor *d)
{
	int	ret = 0;

	ep->driver_data = uac;
	ret = usb_ep_enable(ep, d);
	if (ret){
		DMSG_PANIC("err: can't enable %s, result %d\n", ep->name, ret);
	}

	return ret;
}

/*
*******************************************************************************
*                     uac_do_set_interface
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
static int uac_do_set_interface(struct uac_dev *uac, int interface, int altsetting)
{
	int	ret = 0;
	const struct usb_endpoint_descriptor *d = NULL;
	int running = 0;
    __cpu_sr cpu_sr = 0;

    DMSG_INFO("UAC: set interface(%d, %d)\n", interface, altsetting);

    /* 修正当前的接口编号 */
    USB_OS_ENTER_CRITICAL(cpu_sr);
    uac->running = 0;
    uac->cur_interface  = interface;
    uac->cur_altsetting = altsetting;
    USB_OS_CPU_SR_Restore(cpu_sr);

reset:

    if(interface == UAC_AS_INTERFACE && altsetting == 1){
    	/* Disable the endpoints */
    	if(uac->iso_out_enabled){
    		usb_ep_disable(uac->iso_out);
    		uac->iso_out_enabled = 0;
    	}

    	if(uac->int_in_enabled){
    		usb_ep_disable(uac->int_in);
    		uac->int_in_enabled = 0;
    	}

        //设置接口运行状态为非运行状态
    	if(altsetting < 0 || ret != 0){
    	    DMSG_PANIC("err: error altsetting(%d)\n", altsetting);
    		return ret;
        }

        /* iso ep */
    	d = &as_out_ep_desc;
    	if ((ret = uac_enable_endpoint(uac, uac->iso_out, d)) != 0){
    	    DMSG_PANIC("err: uac_enable_endpoint failed\n");
    		goto reset;
    	}
    	uac->iso_out_enabled = 1;

        running = 1;
    }else{
        DMSG_WRN("wrn: the interface need not config\n");
    }

    /* wakeup thread */
    if(running){
    	uac->running = 1;
    	uac_wakeup_thread(uac);
	}

	return ret;
}

/*
*******************************************************************************
*                     uac_do_set_config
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
static int uac_do_set_config(struct uac_dev *uac, u8 new_config)
{
	int	ret = 0;

    /* Disable interface */
	if(uac->config != 0){
		uac->config = 0;
		ret = uac_do_set_interface(uac, -1, -1);
	}

    /* Enable interface */
	if (new_config != 0) {
		uac->config = new_config;

        /* 默认情况下, 设置接口0 */
        ret = uac_do_set_interface(uac, 0, 0);
		if(ret != 0){
			uac->config = 0;	// Reset on errors
	    }
	}

	DMSG_INFO("UAC: set configuration(%d)\n", new_config);

	return ret;
}

/*
*******************************************************************************
*                     uac_raise_exception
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
static void uac_raise_exception(struct uac_dev *uac, enum uac_state new_state)
{
    __cpu_sr cpu_sr = 0;

    DMSG_UAC_DEBUG("raise_exception, old %d, new %d\n", uac->state, new_state);

    USB_OS_ENTER_CRITICAL(cpu_sr);
    if(uac->state <= new_state){
        uac->exception_req_tag = uac->ep0_req_tag;
        uac->state = new_state;
		uac->exception_happen_flag = 1;
    }
    USB_OS_CPU_SR_Restore(cpu_sr);

    if(!uac->running){
        uac_wakeup_thread(uac);
    }

    return;
}

/*
*******************************************************************************
*                     uac_exception_in_progress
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
static int inline uac_exception_in_progress(struct uac_dev *uac)
{
    int ret = 0;

    ret = (uac->state > UAC_STATE_IDLE);
    if(ret){
        DMSG_UAC_DEBUG("exception in progress, state = %d\n", uac->state);
    }

	return ret;
}

/*
*******************************************************************************
*                     uac_handle_exception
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
static void uac_handle_exception(struct uac_dev *uac)
{
    enum uac_state  old_state = UAC_STATE_IDLE;
    u8              new_config = 0;
    unsigned int    exception_req_tag = 0;
    int             ret = 0;
    __cpu_sr        cpu_sr = 0;

    DMSG_UAC_DEBUG("INFO: uac exception happen, state = %d\n", uac->state);

    /* 清除例外发生标志 */
	if(uac->exception_happen_flag != 0){
        USB_OS_ENTER_CRITICAL(cpu_sr);
		uac->exception_happen_flag = 0;
        USB_OS_CPU_SR_Restore(cpu_sr);
	}else{
		DMSG_PANIC("err: enter exception_handle,but exception_happen_flag == 0\n");
	}

	/* Cancel all the pending transfers */
	if(uac->iso_out_req_busy){
	    usb_ep_dequeue(uac->iso_out, uac->iso_out_req);
	}

	/* Clear out the controller's fifos */
	if (uac->iso_out_enabled){
		usb_ep_fifo_flush(uac->iso_out);
	}

	/* Reset the I/O buffer states and the exception.  Then invoke the handler. */
	USB_OS_ENTER_CRITICAL(cpu_sr);
    exception_req_tag = uac->exception_req_tag;
    new_config = (u8)uac->new_config;
	old_state = uac->state;
    uac->state = UAC_STATE_IDLE;
	USB_OS_CPU_SR_Restore(cpu_sr);

	/* Carry out any extra actions required for the exception */
	switch (old_state) {
    	case UAC_STATE_RESET:
			/* In case we were forced against our will to halt a
			 * bulk endpoint, clear the halt now.  (The SuperH UDC
			 * requires this.) */

		    if (uac->ep0_halt) {
				uac_clear_halt(uac, uac->ep0, &uac->ep0_halt);
			}

			if (uac->iso_out_halt) {
				uac_clear_halt(uac, uac->iso_out, &uac->iso_out_halt);
			}
        break;

        case UAC_STATE_INTERFACE_CHANGE:
            ret = uac_do_set_interface(uac, uac->cur_interface, uac->cur_altsetting);
			if (uac->ep0_req_tag != exception_req_tag){
			    DMSG_PANIC("wrn: uac->ep0_req_tag != exception_req_tag\n");
				break;
			}

			if (ret != 0){	//STALL on errors
				uac_set_halt(uac, uac->ep0, &uac->ep0_halt);
			}else{		    //Complete the status stage
			    /* udc 自动发送 status stage */
				//uac_start_transfer(uac, uac->ep0, uac->ep0req, 0);
			}
        break;

		case UAC_STATE_CONFIG_CHANGE:
            ret = uac_do_set_config(uac, new_config);
            if ((u8)uac->ep0_req_tag != (u8)exception_req_tag){
			    DMSG_PANIC("wrn: uac->ep0_req_tag != exception_req_tag\n");
                break;
            }

            if(ret != 0){  // STALL on errors
                uac_set_halt(uac, uac->ep0, &uac->ep0_halt);
            }else{  // Complete the status stage
			    /* udc 自动发送 status stage */
                //uac_start_transfer(uac, uac->ep0, uac->ep0req, 0);
            }
		break;

		case UAC_STATE_DISCONNECT:
			uac_do_set_config(uac, 0);		// Unconfigured state
		break;

		case UAC_STATE_EXIT:
		case UAC_STATE_TERMINATED:
			uac_do_set_config(uac, 0);			// Free resources

			USB_OS_ENTER_CRITICAL(cpu_sr);
			uac->state = UAC_STATE_TERMINATED;	// Stop the thread
			USB_OS_CPU_SR_Restore(cpu_sr);
		break;

        default:
			DMSG_PANIC("ERR: unkown fsg state(%d1)\n", old_state);
    }

    return;
}

/*
*******************************************************************************
*                     uac_audio_play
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
static s32 uac_audio_play(struct uac_dev * uac)
{
    s32 ret = 0;
    __cpu_sr cpu_sr = 0;

    if(uac->iso_out_enabled){
        /* get data from host */
    	USB_OS_ENTER_CRITICAL(cpu_sr);
        uac->iso_out_req_busy = 1;
     	USB_OS_CPU_SR_Restore(cpu_sr);

        /* get data from pc */
        uac->iso_out_req->length = uac->iso_out->maxpacket;

        ret = uac_start_transfer(uac, uac->iso_out, uac->iso_out_req, 1);
        if(ret != 0){
            DMSG_PANIC("err: uac_start_transfer failed\n");
            return -1;
        }

        /* wait for thread enter sleep */
        if(1){
            int cnt = 0;
            int timeout = 100;

            while(uac->iso_out_req_busy && (timeout > cnt)){
                DMSG_INFO("cnt=%d\n", cnt);

                uac_sleep_thread(uac);
                cnt++;
            }
        }

        /* send data to audio */
        if((uac->iso_out_req_busy == 0) && (uac->iso_out_req_invalid == 0)){
            u_audio_play(&uac->audio, uac->iso_out_req->buf, uac->iso_out_req->actual);
        }else{
            DMSG_PANIC("err: iso data is invalid\n");
        }
    }else{
        DMSG_PANIC("err: ep iso_out is not enabled\n");
    }

    return 0;
}

/*
*******************************************************************************
*                     uac_sleep_thread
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
static s32 uac_sleep_thread(struct uac_dev * uac)
{
    return UsbThreadSleep(uac->thread_event);
}

/*
*******************************************************************************
*                     uac_wakeup_thread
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
static s32 uac_wakeup_thread(struct uac_dev * uac)
{
    return UsbThreadWakeUp(uac->thread_event);
}

/*
*******************************************************************************
*                     uac_main_thread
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
static void uac_main_thread(void *p_arg)
{
    struct uac_dev * uac = g_uac_dev;
    __cpu_sr cpu_sr = 0;

    /* 通知 uac_bind，线程创建完毕 */
    USB_OS_SemPost(uac->thread_notifier);

    while(uac->state != UAC_STATE_TERMINATED){
        if(uac->thread_stop){
            uac->state = UAC_STATE_TERMINATED;
			DMSG_INFO("usb audio driver thread exit\n");
			break;
        }

        /* 处理异常事件 */
		if(uac->exception_happen_flag || uac_exception_in_progress(uac)){
        	USB_OS_ENTER_CRITICAL(cpu_sr);
            uac_handle_exception(uac);
    		USB_OS_CPU_SR_Restore(cpu_sr);
            continue;
        }

        /* do control command */
        if(uac_control_command_in_process(uac)){
            uac_process_control_command(uac);
            continue;
        }

        /* wait for audio steaming interface config by host */
        if(!uac->running){
            DMSG_INFO("uac is not run, main thread enter sleep\n");

            uac_sleep_thread(uac);

            DMSG_INFO("main threadis wake up, uac is running\n");

            continue;
        }

        /* sent audio status to host */

        /* sent data to audio */
        uac_audio_play(uac);
    }

	if (usb_atomic_test_and_clear_bit(UAC_ATOMAIC_BITFLAGS_REGISTERED, &uac->atomic_bitflags)) {
		usb_gadget_unregister_func_driver(&g_uac_driver);
	}

    USB_OS_SemPost(uac->thread_notifier);

    /* 检测线程退出 */
    while(1){
    	if(USB_OS_esKRNL_TaskDelReq(OS_PRIO_SELF) == OS_TASK_DEL_REQ){
    		USB_OS_THREAD_DELETE(OS_PRIO_SELF);
    	}

    	USB_OS_esKRNL_TimeDly(1);
    }
}

/*
*******************************************************************************
*                     uac_do_get_status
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
static s32 uac_do_get_status(const struct usb_ctrlrequest *ctrl, u8 * buff)
{
    s32  len = -1;

	if((ctrl == NULL)|| (buff == NULL)){
		DMSG_PANIC("do_get_status: input == NULL\n");
		return len;
	}

    switch(ctrl->bRequestType){
		case  USBD_GET_STATUS_DEVICE:
			if(ctrl->wIndex != 0x00){
				DMSG_PANIC("do_get_status: USBD_GET_STATUS_DEVICE wIndex is error, 0x%x\n", ctrl->wIndex);
				return len;
			}

			//获得设备的信息
			buff[0] = 0x01;    //禁止远程唤醒，自供电
			buff[1] = 0x00;    //保留

			len = 2;
		break;

		case  USBD_GET_STATUS_INTERFACE:
			buff[0] = 0x00;    //保留
			buff[1] = 0x00;    //保留

			len = 2;
		break;

		case  USBD_GET_STATUS_ENDPOINT:
		    //获得ep 的 状态
			buff[0] = 0x01;    //端点的状态为正常
			buff[1] = 0x00;    //保留

			len = 2;
		break;

		default:
			DMSG_PANIC("do_get_status: unkown bRequestType 0x%x\n", ctrl->bRequestType);
			return len;
	}

    return len;
}

/*
*******************************************************************************
*                     uac_class_setup_req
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
static int uac_class_setup_req(struct uac_dev *uac, const struct usb_ctrlrequest *ctrl)
{
	int value = -EOPNOTSUPP;
	u16 w_index = le16_to_cpu(ctrl->wIndex);
	u16	w_value = le16_to_cpu(ctrl->wValue);
	u16	w_length = le16_to_cpu(ctrl->wLength);

	switch (ctrl->bRequestType) {
    	case USB_DIR_OUT | USB_TYPE_CLASS | USB_RECIP_INTERFACE:
    		value = uac_set_intf_req(uac, ctrl);
    	break;

    	case USB_DIR_IN | USB_TYPE_CLASS | USB_RECIP_INTERFACE:
    		value = uac_get_intf_req(uac, ctrl);
    	break;

    	case USB_DIR_OUT | USB_TYPE_CLASS | USB_RECIP_ENDPOINT:
    		value = uac_set_endpoint_req(uac, ctrl);
    	break;

    	case USB_DIR_IN | USB_TYPE_CLASS | USB_RECIP_ENDPOINT:
    		value = uac_get_endpoint_req(uac, ctrl);
    	break;

    	default:
    		DMSG_PANIC("uac_class_setup_req: invalid control req%02x.%02x v%04x i%04x l%d\n",
    			      ctrl->bRequestType, ctrl->bRequest, w_value, w_index, w_length);
	}

    return value;
}

/*
*******************************************************************************
*                     uac_standard_setup_req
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
static int uac_standard_setup_req(struct uac_dev *uac, const struct usb_ctrlrequest *ctrl)
{
	struct usb_request *req = uac->ep0req;
    __cpu_sr cpu_sr = 0;

	int value = -EOPNOTSUPP;
	u16	w_index = le16_to_cpu(ctrl->wIndex);
	u16	w_length = le16_to_cpu(ctrl->wLength);
	u16	w_value = le16_to_cpu(ctrl->wValue);

	switch (ctrl->bRequest) {
		case USB_REQ_GET_STATUS:
			//--<1>--请求的方向必须是设备到主机
			if(test_bit(ctrl->bRequestType, 7) == 0){
				DMSG_PANIC("USB_REQ_GET_STATUS: data is not device to host, bRequestType = 0x%x\n",
							ctrl->bRequestType);
				break;
			}

			//--<2>--响应请求
			value = uac_do_get_status(ctrl, (u8 *)(req->buf));
		break;

		case USB_REQ_GET_DESCRIPTOR:
			if (ctrl->bRequestType != (USB_DIR_IN | USB_TYPE_STANDARD | USB_RECIP_DEVICE))
				break;

			switch (w_value >> 8) {
				case USB_DT_DEVICE:
					value = sizeof(uac_device_desc);
					USB_OS_MEMCPY(req->buf,(void *)( &uac_device_desc), value);
				break;

#ifdef CONFIG_USB_GADGET_DUALSPEED
				case USB_DT_DEVICE_QUALIFIER:
					DMSG_PANIC("err: not support USB_DT_DEVICE_QUALIFIER\n");
				break;

				case USB_DT_OTHER_SPEED_CONFIG:
					if (!uac->gadget->is_dualspeed){
						break;
					}

					goto get_config;
#endif

				case USB_DT_CONFIG:
#ifdef CONFIG_USB_GADGET_DUALSPEED
					get_config:
#endif
						value = uac_populate_config_buf(uac->gadget,
									      			req->buf,
									      			w_value >> 8,
									            	w_value & 0xff);
				break;

				case USB_DT_STRING:			/* wIndex == language code */
		    		value = usb_gadget_get_string(&uac_stringtab_dev, w_value & 0xff, req->buf);
				break;
			}
		break; //USB_REQ_GET_DESCRIPTOR

		case USB_REQ_SET_CONFIGURATION:
			if (ctrl->bRequestType != (USB_DIR_OUT | USB_TYPE_STANDARD | USB_RECIP_DEVICE)){
			    DMSG_PANIC("err: the config is not belong to device\n");
				break;
            }

			if (w_value == UAC_CONFIG_VALUE || w_value == 0) {
				uac->new_config = w_value;
				uac_raise_exception(uac, UAC_STATE_CONFIG_CHANGE);
				uac_handle_exception(uac);
				value = UAC_DELAYED_STATUS;
			}
		break;

		case USB_REQ_GET_CONFIGURATION:
			if (ctrl->bRequestType != (USB_DIR_IN | USB_TYPE_STANDARD | USB_RECIP_DEVICE)){
			    DMSG_PANIC("err: the config is not belong to device\n");
				break;
            }

			*(u8 *) req->buf = uac->config;
			value = 1;
		break;

		case USB_REQ_SET_INTERFACE:
			if (ctrl->bRequestType != (USB_DIR_OUT| USB_TYPE_STANDARD | USB_RECIP_INTERFACE)){
			    DMSG_PANIC("err: the config is not belong to interface\n");
				break;
			}

			if (uac->config) {
    			/* Raise an exception to wipe out previous transaction
    			 * state (queued bufs, etc) and install the new
    			 * interface altsetting. */

                USB_OS_ENTER_CRITICAL(cpu_sr);
                uac->cur_interface  = w_index;
                uac->cur_altsetting = w_value;
                USB_OS_CPU_SR_Restore(cpu_sr);

				uac_raise_exception(uac, UAC_STATE_INTERFACE_CHANGE);
				uac_handle_exception(uac);
				value = UAC_DELAYED_STATUS;
			}
		break;

		case USB_REQ_GET_INTERFACE:
			if (ctrl->bRequestType != (USB_DIR_IN | USB_TYPE_STANDARD | USB_RECIP_INTERFACE)){
			    DMSG_PANIC("err: the config is not belong to interface\n");
				break;
            }

			if(!uac->config){
			    DMSG_PANIC("err: usb is not config\n");
				break;
            }

			*(u8 *) req->buf = (u8)uac->cur_altsetting;
			value = 1;
		break;

		default:
		     DMSG_PANIC("the setup request %d is not support.\n", ctrl->bRequest);
    }

    return value;
}

/*
*******************************************************************************
*                     uac_setup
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
static int uac_setup(struct usb_gadget *gadget, const struct usb_ctrlrequest *ctrl)
{
	struct uac_dev *uac = get_func_driver(gadget);
	s32 ret = 0;
	int w_length = le16_to_cpu(ctrl->wLength);

	++uac->ep0_req_tag;		// Record arrival of a new request
    uac->ep0req->context = NULL;
	uac->ep0req->length = 0;

    if ((ctrl->bRequestType & USB_TYPE_MASK) == USB_TYPE_CLASS){
        ret = uac_class_setup_req(uac, ctrl);
    }else{
        ret = uac_standard_setup_req(uac, ctrl);
    }

	/* Respond with data/status or defer until later? */
	if (ret>= 0 && ret != UAC_DELAYED_STATUS) {
		ret = USB_MIN(ret, w_length);

		uac->ep0req->length = ret;
		uac->ep0req->zero = ret < w_length;
		uac->ep0req_name = (ctrl->bRequestType & USB_DIR_IN ? "ep0-in" : "ep0-out");
		ret = uac_start_transfer(uac, uac->ep0, uac->ep0req, 0);
		if(ret != 0){
			DMSG_PANIC("err: uac_setup: ep0_queue failed (%d)\n", ret);
		}
	}

    return ret;
}

/*
*******************************************************************************
*                     uac_bind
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
static int uac_bind(struct usb_gadget *gadget)
{
    struct uac_dev *uac = g_uac_dev;
    int ret = 0;
	__u8 err  = 0;

    uac->gadget = gadget;
    set_func_driver(gadget, uac);

    //--------------------------------
    //   ep
    //--------------------------------
    usb_ep_autoconfig_reset(gadget);

    /* ep0 */
    uac->ep0 = gadget->ep0;
    uac->ep0->driver_data = uac;

    /* iso ep */
	uac->iso_out = usb_ep_autoconfig(gadget, &as_out_ep_desc);
	if (uac->iso_out == NULL){
		DMSG_PANIC("err: config iso ep failed\n");
		ret = -1;
		goto err1;
	}
	uac->iso_out->driver_data = uac;

    /* int ep */

    /* config ep descriptor */
    build_descriptor(uac);

    //--------------------------------
    //   req
    //--------------------------------

    /* ep0 */
	uac->ep0req = usb_ep_alloc_request(uac->ep0, 0);
	if (uac->ep0req == NULL){
	    DMSG_PANIC("err: alloc ep0 request failed\n");
		ret = -2;
		goto err2;
	}
	USB_OS_MEMSET(uac->ep0req, 0, sizeof(struct usb_request));

    uac->ep0req->buf = usb_ep_alloc_buffer(uac->ep0, UAC_EP0_BUFSIZE, &uac->ep0req->dma, 0);
    if (uac->ep0req == NULL){
	    DMSG_PANIC("err: alloc ep0 request buffer failed\n");
		ret = -3;
		goto err3;
	}
	USB_OS_MEMSET(uac->ep0req->buf, 0, UAC_EP0_BUFSIZE);

	uac->ep0req->complete = uac_ep0_complete;
	uac->ep0req->context = (void *)uac_ep0_routine;

#if 1
    /* iso ep */
	uac->iso_out_req = usb_ep_alloc_request(uac->iso_out, 0);
	if (uac->iso_out_req == NULL){
	    DMSG_PANIC("err: alloc iso ep request failed\n");
		ret = -4;
		goto err4;
	}
	USB_OS_MEMSET(uac->iso_out_req, 0, sizeof(struct usb_request));

    uac->iso_out_req->buf = usb_ep_alloc_buffer(uac->iso_out, UAC_TRABSFER_BUFFER_SIZE, &uac->iso_out_req->dma, 0);
    if (uac->iso_out_req == NULL){
	    DMSG_PANIC("err: alloc ep0 request buffer failed\n");
		ret = -5;
		goto err5;
	}
	USB_OS_MEMSET(uac->iso_out_req->buf, 0, UAC_TRABSFER_BUFFER_SIZE);

    uac->iso_out_req->dma       = 0;
	uac->iso_out_req->complete  = uac_iso_out_complete;
	uac->iso_out_req->context   = (void *)uac_iso_out_routine;
#endif

    //--------------------------------
    //   mai thread
    //--------------------------------
    uac->thread_id = USB_OS_THREAD_CREATE((__pTHD_t)uac_main_thread, uac, 0x20000, MSC_MAIN_THREAD_PID_PRIO_LEVEL);
	if(uac->thread_id == OS_NO_ERR){
		DMSG_PANIC("PANIC : can not create main thread,err code = %d\n", uac->thread_id);
		ret = -6;
		goto err6;
	}

    /* 等待线程创建 */
	USB_OS_SemPend(uac->thread_notifier, 0, &err);

    return 0;

err6:
    if(uac->iso_out_req->buf){
    	usb_ep_free_buffer(uac->iso_out,
                           uac->iso_out_req->buf,
                           (void *)uac->iso_out_req->dma,
                           UAC_TRABSFER_BUFFER_SIZE);

     	uac->iso_out_req->buf = NULL;
    }

err5:
    if(uac->iso_out_req){
        usb_ep_free_request(uac->iso_out, uac->iso_out_req);
        uac->iso_out_req = NULL;
    }

err4:
    if(uac->ep0req->buf){
        usb_ep_free_buffer(uac->ep0, uac->ep0req->buf, &uac->ep0req->dma, UAC_EP0_BUFSIZE);
        uac->ep0req->buf = NULL;
    }

err3:
    if(uac->ep0req){
        usb_ep_free_request(uac->ep0, uac->ep0req);
        uac->ep0req = NULL;
    }

err2:
    uac->iso_out = NULL;

err1:

    return ret;
}

/*
*******************************************************************************
*                     uac_unbind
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
static void uac_unbind(struct usb_gadget *gadget)
{
    struct uac_dev *uac = g_uac_dev;
    __cpu_sr cpu_sr = 0;

	usb_atomic_clear_bit(UAC_ATOMAIC_BITFLAGS_REGISTERED, &uac->atomic_bitflags);

    /* killer thread */
	if(uac->state != UAC_STATE_TERMINATED){
		USB_OS_ENTER_CRITICAL(cpu_sr);
		uac->thread_stop = 1;
		USB_OS_CPU_SR_Restore(cpu_sr);
    }

    while(uac->state != UAC_STATE_TERMINATED){
        uac_stop_transfer(uac, uac->ep0, uac->ep0req);
        uac_stop_transfer(uac, uac->iso_out, uac->iso_out_req);

        uac_wakeup_thread(uac);

        USB_OS_esKRNL_TimeDly(5);
    }

    while(USB_OS_esKRNL_TaskDelReq(uac->thread_id) != OS_TASK_NOT_EXIST){
		USB_OS_esKRNL_TimeDly(1);
	}

    /* free request */
	if(uac->iso_out_req){
	    if(uac->iso_out_req->buf){
	        usb_ep_free_buffer(uac->iso_out,
	                           uac->iso_out_req->buf,
	                           (void *)uac->iso_out_req->dma,
	                           UAC_TRABSFER_BUFFER_SIZE);

 	        uac->iso_out_req->buf = NULL;
       }

		usb_ep_free_request(uac->iso_out, uac->iso_out_req);
		uac->iso_out_req = NULL;
	}

	if(uac->int_in_req){
	    if(uac->int_in_req->buf){
	        usb_ep_free_buffer(uac->int_in,
	                           uac->int_in_req->buf,
	                           (void *)uac->int_in_req->dma,
	                           UAC_TRABSFER_BUFFER_SIZE);

	        uac->int_in_req->buf = NULL;
        }

		usb_ep_free_request(uac->int_in, uac->int_in_req);
		uac->int_in_req = NULL;
	}

	/* Disable the endpoints */
	if(uac->iso_out_enabled){
		usb_ep_disable(uac->iso_out);
		uac->iso_out_enabled = 0;
	}

	if(uac->int_in_enabled){
		usb_ep_disable(uac->int_in);
		uac->int_in_enabled = 0;
	}

    set_func_driver(gadget, NULL);

    return;
}

/*
*******************************************************************************
*                     uac_disconnect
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
static void uac_disconnect(struct usb_gadget *gadget)
{
	struct uac_dev *uac = get_func_driver(gadget);

    DMSG_UAC_DEBUG("uac_disconnect\n");


	uac_raise_exception(uac, UAC_STATE_DISCONNECT);

	return;
}

/*
*******************************************************************************
*                     uac_suspend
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
static void uac_suspend(struct usb_gadget *gadget)
{
	DMSG_PANIC("err: uac_suspend not support\n");
}

/*
*******************************************************************************
*                     uac_resume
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
static void uac_resume(struct usb_gadget *gadget)
{
	DMSG_PANIC("err : uac_resume not support\n");
}

/*
*******************************************************************************
*                     uac_create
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
static struct uac_dev * uac_alloc(void)
{
    struct uac_dev *uac = NULL;
	unsigned char err = 0;

    /* alloc uac */
    uac = (struct uac_dev *)USB_OS_MALLOC(sizeof(struct uac_dev));
    if(uac == NULL){
        DMSG_PANIC("err: malloc failed\n");
        goto err1;
    }

	USB_OS_MEMSET(uac, 0, sizeof(struct uac_dev));

    uac->thread_event = USB_OS_SemCreate(0);
	if(uac->thread_event == NULL){
		DMSG_PANIC("err: USB_OS_SemCreate fail\n");
		goto err2;
	}

	uac->thread_notifier = USB_OS_SemCreate(0);
	if(uac->thread_notifier == NULL){
		DMSG_PANIC("err: USB_OS_SemCreate fail\n");
		goto err3;
	}

	return uac;

err3:
    if(uac->thread_event){
        USB_OS_SemDel(uac->thread_event, USB_OS_SEMI_DEL_ALWAYS, &err);
        uac->thread_event = NULL;
    }

err2:
    USB_OS_FREE(uac);

err1:

    return NULL;
}

/*
*******************************************************************************
*                     uac_destroy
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
static s32 uac_free(struct uac_dev *uac)
{
	unsigned char err = 0;

    if(uac){
        if(uac->thread_event){
            USB_OS_SemDel(uac->thread_event, USB_OS_SEMI_DEL_ALWAYS, &err);
            uac->thread_event = NULL;
        }

        if(uac->thread_notifier){
            USB_OS_SemDel(uac->thread_notifier, USB_OS_SEMI_DEL_ALWAYS, &err);
            uac->thread_notifier = NULL;
        }
    }

    return 0;
}

/*
*******************************************************************************
*                     uac_init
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
s32 uac_init(void)
{
    s32 ret = 0;

    /* 打开hwsc设备 */
    init_usbm_op();

    /* create uac_dev */
    g_uac_dev = uac_alloc();
    if(g_uac_dev == NULL){
        DMSG_PANIC("err: uac_create failed\n");
        goto err1;
    }

    ret = u_audio_init(&g_uac_dev->audio);
    if(ret != 0){
        DMSG_PANIC("err: u_audio_init failed\n");
        goto err2;
    }

    /* initilize uac_driver */
    USB_OS_MEMSET(&g_uac_driver, 0, sizeof(struct usb_func_driver));

	g_uac_driver.speed		= USB_SPEED_FULL;
	g_uac_driver.func_name	= (char *) g_uac_driver_name;
	g_uac_driver.bind	    = uac_bind;
	g_uac_driver.unbind		= uac_unbind;
	g_uac_driver.disconnect	= uac_disconnect;
	g_uac_driver.setup		= uac_setup;
	g_uac_driver.suspend    = uac_suspend;
	g_uac_driver.resume		= uac_resume;

    ret = usb_gadget_register_func_driver(&g_uac_driver);
	if(ret != 0){
        DMSG_PANIC("err: usb_gadget_register_func_driver failed\n");
		goto err3;
	}

	usb_atomic_set_bit(UAC_ATOMAIC_BITFLAGS_REGISTERED, &g_uac_dev->atomic_bitflags);
    
    {
        __s32 status;

        status = 1;
        usbm_sendcmd(DEV_IOC_USR_HWSC_USB_AUDIO_START, 0, NULL);
        usbm_sendcmd(DEV_IOC_USR_HWSC_SET_USB_AUDIO_WORK_STATUS ,0, &status);
    }
    
	return 0;

err3:
    u_audio_exit(&g_uac_dev->audio);

err2:
    uac_free(g_uac_dev);

err1:

    return ret;
}

/*
*******************************************************************************
*                     uac_exit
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
s32 uac_exit(void)
{
    u8 err = 0;
    s32 ret = -1;

	/* Unregister the driver if the thread hasn't already done so */
	if (usb_atomic_test_and_clear_bit(UAC_ATOMAIC_BITFLAGS_REGISTERED, &g_uac_dev->atomic_bitflags)){
        usb_gadget_unregister_func_driver(&g_uac_driver);

        ret = 0;
    }

    /* wait for thread killed */
    USB_OS_SemPend(g_uac_dev->thread_notifier, 0, &err);

    u_audio_exit(&g_uac_dev->audio);

    uac_free(g_uac_dev);

    g_uac_dev = NULL;

    {
        __s32 status;

        status = 0;
        usbm_sendcmd(DEV_IOC_USR_HWSC_SET_USB_AUDIO_WORK_STATUS ,0, &status);
    }

    /* 关闭hwsc设备 */
	exit_usbm_op();

    return ret;
}

/*
*******************************************************************************
*                     uac_ioctrl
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
s32 uac_ioctrl(__s32 cmd, __s32 aux, void *pbuffer)
{
    return 0;
}


