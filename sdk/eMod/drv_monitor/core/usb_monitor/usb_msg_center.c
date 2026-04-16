/*
********************************************************************************************************************
*                                              usb_monitor
*
*                              (c) Copyright 2007-2009, javen.China
*										All	Rights Reserved
*
* File Name 	: usb_msg_center.c
*
* Author 		: javen
*
* Version 		: 1.0
*
* Date 			: 2009.05.27
*
* Description 	:
*
* History 		:
*
********************************************************************************************************************
*/

#include    "usb_monitor_private.h"
#include    "usb_hw_scan.h"
#include    "usb_msg_center.h"
#include    "usb_monitor.h"
#include    "usb_msg_center_private.h"

#define	CSP_INT_PHY_ADDR_BASE	0xf1c20400

typedef struct _intc_private_regs
{
	volatile __u32  vctr;
	volatile __u32  vtblbaddr;
	volatile __u32  pendclr0;
	volatile __u32  pendclr1;
	volatile __u32  cfg;
	volatile __u32  enable0;
	volatile __u32  enable1;
	volatile __u32  mask0;
	volatile __u32  mask1;
	volatile __u32  response0;
	volatile __u32  response1;
	volatile __u32  ff0;
	volatile __u32  ff1;
	volatile __u32  prio0;
	volatile __u32  prio1;
	volatile __u32  prio2;
	volatile __u32  prio3;

}_intc_private_regs_t;

static void __dump_reg(void)
{
#if 0
	__s32 i;
	__s32 n;
	_intc_private_regs_t* p;
	__msg("@L%d(%s)\n", __LINE__, __FILE__);
	n= sizeof(_intc_private_regs_t)/sizeof(__u32);
	for(i = 0 ; i < n ; i++)
	{
		__msg("addr=0x%x, val=0x%x\n", i*4+CSP_INT_PHY_ADDR_BASE,  *(volatile __u32*)(CSP_INT_PHY_ADDR_BASE+i*4));
	}
	__msg("@L%d(%s)\n", __LINE__, __FILE__);
#else	
	return ;
#endif
}



//----------------------------------------------------------
// 全局变量区
//----------------------------------------------------------
usb_msg_center_info_t  *msg_center_info_global = NULL;
usb_monitor_sys_t      *msg_usb_monitor_sys = NULL;
u32 usb_msg_center_msg = 0;   //usb_monitor内部消息,供hw_scan使用
extern u32 forbid_wakeup_detect;
u8 wakeup_detect_delay = 0;
u8 device_mode_insmod_host = 0;      //device模式下加载host
__u32 Flag_pwm_mode = 0;		/* 设置电源模式的次数 */

//----sd---------------
extern int usbd_exist;
extern int sdmmc_exist;
extern char* pl[];
extern u32 usb_mon_port_no;
extern usb_hw_scan_info_t  *hw_scan_info_global;
extern usb_monitor_sys_t   *hw_usb_monitor_sys;
extern int g_internal_card_exist;


void usb_print_msg(usb_monitor_msg_t  *usb_monitor_msg)
{
	USB_DMSG_1("\n--------------msg--------------\n");

	USB_DMSG_1("usb_msg_center_msg = %d\n", usb_msg_center_msg);
	USB_DMSG_1("app_insmod_usbh = %d\n", usb_monitor_msg->app_insmod_usbh);
	USB_DMSG_1("app_rmmod_usbh  = %d\n", usb_monitor_msg->app_rmmod_usbh);
	USB_DMSG_1("app_insmod_usbd = %d\n", usb_monitor_msg->app_insmod_usbd);
	USB_DMSG_1("app_rmmod_usbd  = %d\n", usb_monitor_msg->app_rmmod_usbd);
	USB_DMSG_1("app_insmod_usb_audio = %d\n", usb_monitor_msg->app_insmod_usb_audio);
	USB_DMSG_1("app_rmmod_usb_audio  = %d\n", usb_monitor_msg->app_rmmod_usb_audio);

	USB_DMSG_1("tv_insmod_usbh  = %d\n", usb_monitor_msg->tv_insmod_usbh);
	USB_DMSG_1("tv_rmmod_usbh   = %d\n", usb_monitor_msg->tv_rmmod_usbh);

	USB_DMSG_1("hw_insmod_usbh  = %d\n", usb_monitor_msg->hw_insmod_usbh);
	USB_DMSG_1("hw_rmmod_usbh   = %d\n", usb_monitor_msg->hw_rmmod_usbh);
	USB_DMSG_1("hw_insmod_usbd  = %d\n", usb_monitor_msg->hw_insmod_usbd);
	USB_DMSG_1("hw_rmmod_usbd   = %d\n", usb_monitor_msg->hw_rmmod_usbd);

	USB_DMSG_1("usbd_suspend    = %d\n", usb_monitor_msg->usbd_suspend);
	USB_DMSG_1("usbd_reset      = %d\n", usb_monitor_msg->usbd_reset);
	USB_DMSG_1("usbh_disconnect = %d\n", usb_monitor_msg->usbh_disconnect);

	USB_DMSG_1("--------------end--------------\n\n");
}


/*
*********************************************************************
*                     get_usb_drv_status
*
* Description:
*    获得当前的usb驱动状态
* Arguments:
*    void
* Returns:
*    返回当前正在运行的驱动
* note:
*    无
*
*********************************************************************
*/
usb_drv_state_t get_usb_drv_status(void)
{
	return msg_center_info_global->usb_drv;
}

u32 UsbMon_IsDrvWork(void)
{
	return msg_center_info_global->is_drv_insmod;
}

/*
*********************************************************************
*                     set_usb_drv_status
*
* Description:
*    设置usb驱动状态
* Arguments:
*    msg_center_info  :   input.  msg_center模块的所有信息
*    usb_drv_state	  :	  input.  usb驱动的状态
* Returns:
*    void
* note:
*    无
*
*********************************************************************
*/
void set_usb_drv_status(usb_msg_center_info_t *msg_center_info, usb_drv_state_t usb_drv_state)
{
	s32 cpu_sr = 0;

	ENTER_CRITICAL(cpu_sr);
	msg_center_info->usb_drv = usb_drv_state;
	EXIT_CRITICAL(cpu_sr);

//    __inf("set_usb_drv_status: usb_drv=%d\n", msg_center_info->usb_drv);

	return;
}

/*
**********************************************************************************************************************
*                                               save_monitormsg
*
* Description:
*
* Arguments  :
*
* Returns    :
*
* Notes      :
*
**********************************************************************************************************************
*/
void set_usb_msg_center_msg(u8 bit)
{
	s32 cpu_sr = 0;

	ENTER_CRITICAL(cpu_sr);
	set_bit(usb_msg_center_msg, bit);
	EXIT_CRITICAL(cpu_sr);

	return;
}

/*
**********************************************************************************************************************
*                       get_usb_monitormsg
*
* Description:
*     获得当前所有的usb_monitor消息
* Arguments  :
*
* Returns    :
*
* Notes      :
*
**********************************************************************************************************************
*/
u32 get_usb_msg_center_msg(u8 bit)
{
	u32  ret = 0;
	s32  cpu_sr = 0;

	ENTER_CRITICAL(cpu_sr);
	ret = test_bit(usb_msg_center_msg, bit);
	clear_bit(usb_msg_center_msg, bit);
	EXIT_CRITICAL(cpu_sr);

	return ret;
}

/*
**********************************************************************************************************************
*                       clear_usb_msg_center_msg
*
* Description:
*     获得当前所有的usb_monitor消息
*
* Arguments  :
*
* Returns    :
*
* Notes      :
*
**********************************************************************************************************************
*/
u32 clear_usb_msg_center_msg(void)
{
	u32  ret = 0;
	s32  cpu_sr = 0;

	ENTER_CRITICAL(cpu_sr);
	usb_msg_center_msg = 0;
	EXIT_CRITICAL(cpu_sr);

	return ret;
}

/*
*********************************************************************
*                     get_usb_drv_status
*
* Description:
*    获得当前的usb_monitor的消息
* Arguments:
*    usb_monitor_msg : input.  usb_monitor的消息
* Returns:
*    void
* note:
*    无
*
*********************************************************************
*/
static void get_usb_monitor_msg(usb_msg_center_info_t  *msg_center_info)
{
	usb_monitor_msg_t  *usb_monitor_msg = NULL;

	if(msg_center_info == NULL){
		__wrn("ERR: get_usb_monitor_msg: input == NULL\n");
		return ;
	}

	usb_monitor_msg = &(msg_center_info->usb_monitor_msg);

	//--<1>--get msg
	//usbd
	if(get_usb_monitormsg(USB_MONITOR_USBD_SUSPEND)){
		usb_monitor_msg->usbd_suspend = 1;

		//--<1-1>--收到suspend消息后，必须等到判断是否有reset
		msg_center_info->is_skip = 1;
		msg_center_info->usbd_suspend_delay = 0;
	}

	if(get_usb_monitormsg(USB_MONITOR_USBD_RESET)){
		usb_monitor_msg->usbd_reset = 1;

		//--<1-2>--收到reset消息后，清空suspend的相关信息
		msg_center_info->is_skip = 0;
		msg_center_info->usbd_suspend_delay = 0;
		usb_monitor_msg->usbd_suspend = 0;
		usb_monitor_msg->usbd_reset = 0;
	}

	if(get_usb_monitormsg(USB_MONITOR_USBD_REMOVE)){
		usb_monitor_msg->hw_rmmod_usbd = 1;

		//--<1-2>--收到reset消息后，清空suspend的相关信息
		msg_center_info->is_skip = 0;
		msg_center_info->usbd_suspend_delay = 0;
		usb_monitor_msg->usbd_suspend = 0;
		usb_monitor_msg->usbd_reset = 0;
	}

	if(get_usb_monitormsg(USB_MONITOR_USB_AUDIO_REMOVE)){
		usb_monitor_msg->hw_rmmod_usb_audio = 1;

		//--<1-2>--收到reset消息后，清空suspend的相关信息
		msg_center_info->is_skip = 0;
		msg_center_info->usbd_suspend_delay = 0;
		usb_monitor_msg->usbd_suspend = 0;
		usb_monitor_msg->usbd_reset = 0;
	}
	
	if (get_usb_monitormsg(USB_MONITOR_USB_HID_REMOVE)){
		usb_monitor_msg->hw_rmmod_usb_hid = 1;
		//--<1-2>--收到reset消息后，清空suspend的相关信息
		msg_center_info->is_skip = 0;
		msg_center_info->usbd_suspend_delay = 0;
		usb_monitor_msg->usbd_suspend = 0;
		usb_monitor_msg->usbd_reset = 0;
	}
	if (get_usb_monitormsg(USB_MONITOR_USB_CDC_REMOVE)){
		//__log("%s %d %s\n", __FILE__, __LINE__, __func__);
		usb_monitor_msg->hw_rmmod_usb_cdc = 1;
		//--<1-2>--收到reset消息后，清空suspend的相关信息
		msg_center_info->is_skip = 0;
		msg_center_info->usbd_suspend_delay = 0;
		usb_monitor_msg->usbd_suspend = 0;
		usb_monitor_msg->usbd_reset = 0;
	}

	//usbh
	if(get_usb_monitormsg(USB_MONITOR_USBH_REMOVE)){
		__msg("USB_MONITOR_USBH_REMOVE\n");
		if(!__get_usb_monitormsg(USB_MONITOR_USBH_CONNECT)){
			__here__;
			usb_monitor_msg->usbh_disconnect = 1;
		}
	}

	if(get_usb_monitormsg(USB_MONITOR_USBH_DISCONNECT)){
		__msg("USB_MONITOR_USBH_DISCONNECT\n");
		usb_monitor_msg->usbh_disconnect = 1;
	}

	if(get_usb_monitormsg(USB_MONITOR_USBH_CONNECT)){
		usb_monitor_msg->usbh_connect = 1;

		//usbh_connect目前还不支持
		usb_monitor_msg->usbh_connect = 0;
	}

	//app
	if(get_usb_monitormsg(USB_MONITOR_APP_INSMOD_USBH)){
		usb_monitor_msg->app_insmod_usbh = 1;
	}

	if(get_usb_monitormsg(USB_MONITOR_APP_RMMOD_USBH)){
		usb_monitor_msg->app_rmmod_usbh = 1;
	}

	if(get_usb_monitormsg(USB_MONITOR_APP_INSMOD_USBD)){
		usb_monitor_msg->app_insmod_usbd = 1;
	}

	if(get_usb_monitormsg(USB_MONITOR_APP_RMMOD_USBD)){
		usb_monitor_msg->app_rmmod_usbd = 1;
	}

	if(get_usb_monitormsg(USB_MONITOR_APP_INSMOD_USB_AUDIO)){
		usb_monitor_msg->app_insmod_usb_audio = 1;
	}

	if(get_usb_monitormsg(USB_MONITOR_APP_RMMOD_USB_AUDIO)){
		usb_monitor_msg->app_rmmod_usb_audio = 1;
	}

    if (get_usb_monitormsg(USB_MONITOR_APP_INSMOD_USB_HID)){
        usb_monitor_msg->app_insmod_usb_hid = 1;
    }
    if (get_usb_monitormsg(USB_MONITOR_APP_RMMOD_USB_HID)){
        usb_monitor_msg->app_rmmod_usb_hid = 1;
    }
    if (get_usb_monitormsg(USB_MONITOR_APP_RMMOD_USB_CDC)){
        usb_monitor_msg->app_rmmod_usb_cdc = 1;
    }
	if (get_usb_monitormsg(USB_MONITOR_APP_INSMOD_USB_CDC)){
        usb_monitor_msg->app_insmod_usb_cdc = 1;
    }
	//tv
	if(get_usb_monitormsg(USB_MONITOR_TV_INSMOD_USBH)){
		usb_monitor_msg->tv_insmod_usbh = 1;

		__wrn("get_usb_monitormsg(USB_MONITOR_TV_INSMOD_USBH)\n");
		//--<>--此时已经进入TV模式了
		msg_center_info->tv_mode = 1;
	}

	if(get_usb_monitormsg(USB_MONITOR_TV_RMMOD_USBH)){
		usb_monitor_msg->tv_rmmod_usbh = 1;

		//--<>--此时已经退出TV模式了
		msg_center_info->tv_mode = 0;
	}

	//hw_scan
	if(get_usb_msg_center_msg(USB_MSG_CENTER_HW_INSMOD_USBH)){
		usb_monitor_msg->hw_insmod_usbh = 1;
	}

	if(get_usb_msg_center_msg(USB_MSG_CENTER_HW_RMMOD_USBH)){
		usb_monitor_msg->hw_rmmod_usbh = 1;
	}

	if(get_usb_msg_center_msg(USB_MSG_CENTER_HW_INSMOD_USBD)){
		usb_monitor_msg->hw_insmod_usbd = 1;
		__wrn("usb_monitor_msg->hw_insmod_usbd = 1...\n");
	}

	if(get_usb_msg_center_msg(USB_MSG_CENTER_HW_RMMOD_USBD)){
		usb_monitor_msg->hw_rmmod_usbd = 1;

		//--<>--此时suspend和reset消息变为无效消息
		usb_monitor_msg->usbd_suspend = 0;
		usb_monitor_msg->usbd_reset = 0;
		msg_center_info->is_skip = 0;
		msg_center_info->usbd_suspend_delay = 0;
	}

	if(get_usb_msg_center_msg(USB_MSG_CENTER_HW_INSMOD_USB_AUDIO)){
		usb_monitor_msg->hw_insmod_usb_audio= 1;
	}

	if(get_usb_msg_center_msg(USB_MSG_CENTER_HW_RMMOD_USB_AUDIO)){
		usb_monitor_msg->hw_rmmod_usb_audio= 1;
	}

    if (get_usb_msg_center_msg(USB_MSG_CENTER_HW_INSMOD_USB_HID)){
        usb_monitor_msg->hw_insmod_usb_hid = 1;
    }
    if (get_usb_msg_center_msg(USB_MSG_CENTER_HW_RMMOD_USB_HID)){
        usb_monitor_msg->hw_rmmod_usb_hid = 1;
        usb_monitor_msg->usbd_suspend = 0;
        usb_monitor_msg->usbd_reset = 0;
        msg_center_info->is_skip = 0;
        msg_center_info->usbd_suspend_delay = 0;
    }
    if (get_usb_msg_center_msg(USB_MSG_CENTER_HW_INSMOD_USB_CDC)){
        usb_monitor_msg->hw_insmod_usb_cdc = 1;
    }
    if (get_usb_msg_center_msg(USB_MSG_CENTER_HW_RMMOD_USB_CDC)){
		//__log("%s %d %s\n", __FILE__, __LINE__, __func__);
        usb_monitor_msg->hw_rmmod_usb_cdc = 1;
        usb_monitor_msg->usbd_suspend = 0;
        usb_monitor_msg->usbd_reset = 0;
        msg_center_info->is_skip = 0;
        msg_center_info->usbd_suspend_delay = 0;
    }
	clear_usb_monitormsg();
	clear_usb_msg_center_msg();

	//--<2>--check msg
	//suspend消息的有效期在4个周期以内
	if(usb_monitor_msg->usbd_suspend && (msg_center_info->usbd_suspend_delay < USB_MONITOR_USBD_SUSPEND_DELAY)){
		msg_center_info->usbd_suspend_delay++;
	}

	if(msg_center_info->usbd_suspend_delay >= USB_MONITOR_USBD_SUSPEND_DELAY){
		msg_center_info->is_skip = 0;
		msg_center_info->usbd_suspend_delay = 0;

		//usbd_suspend中断消息在这里清理，会造成消息丢失
		//usb_monitor_msg->usbd_suspend = 0;
	}
}

/*
*********************************************************************
*                     is_tv_mode
*
* Description:
*    当前是否在TV模式下
* Arguments:
*    void
* Returns:
*    0 : 否
*   >0 : 是
* note:
*
*********************************************************************
*/
s32 is_tv_mode(void)
{
	__wrn("msg_center_info_global->tv_mode=%d\n", msg_center_info_global->tv_mode);
	return msg_center_info_global->tv_mode;
}

/*
*********************************************************************
*                     is_usbh_disconnect_valid
*
* Description:
*    usbh_disconnect消息是否有效
* Arguments:
*    void
* Returns:
*    0 : 否
*   >0 : 是
* note:
*    大红板,pmp176和tvd176不需要判断，目前只有dp/dm方案才需要
*********************************************************************
*/
s32 is_usbh_disconnect_valid()
{
	usb_board_info_t  *board_info = &(msg_usb_monitor_sys->board_info);
	s32 ret = X_FALSE;

	if(board_info->usb_port.port[0].detect_type == USB_DETECT_TYPE_BALD
		|| board_info->usb_port.port[0].detect_type == USB_DETECT_TYPE_SWITCH_DPDM){
		ret = X_TRUE;
	}

	return ret;
}
#if 0
static void sendmsg_usbd_plug_inout(usb_msg_center_info_t  *msg_center_info,__u32 message)
{
	__epos_kmsg_t        * msg = NULL;

	//如果已经发出plugin消息，则不处理
	if((msg_center_info->usb_hotplug_device_msg == 1)&&(message == KMSG_VAL_DEV_PLUGIN))
	{
		return;
	}
	if((msg_center_info->usb_hotplug_device_msg == 0)&&(message == KMSG_VAL_DEV_PLUGOUT))
	{
		return;
	}

	//将usb_hotplug_device_msg根据实际情况置位
	msg_center_info->usb_hotplug_device_msg = (message == KMSG_VAL_DEV_PLUGIN) ? 1 : 0;

	/* msg must alloc memory by balloc function     */
	msg = (__epos_kmsg_t *)esMEMS_Balloc(sizeof(__epos_kmsg_t));
	if(!msg)
	{
		__err("balloc fail!\n");
	}

	msg->target       = KMSG_TGT_BROADCST;
	msg->message      = message;
	msg->prio         = KMSG_PRIO_HIGH;
	msg->l.para       = KMSG_VAL_DEV_USBD;

	esKSRV_SendMsgEx((void *)msg);

	return ;
}
#endif

static void sendmsg_usbh_plugin(void)
{
	__epos_kmsg_t        * msg = NULL;

	/* msg must alloc memory by balloc function     */
	msg = (__epos_kmsg_t *)esMEMS_Balloc(sizeof(__epos_kmsg_t));
	if(!msg)
	{
		__err("balloc fail!\n");
	}

	msg->target       = KMSG_TGT_BROADCST;
	msg->message      = KMSG_VAL_DEV_PLUGIN;
	msg->prio         = KMSG_PRIO_HIGH;
	msg->l.para       = KMSG_VAL_DEV_USBH;

	eLIBs_printf("monitor send msg to epos, KMSG_VAL_DEV_PLUGIN...\n");
	esKSRV_SendMsgEx((void *)msg);

	return ;
}

static void sendmsg_usbh_plugout(void)
{
	__epos_kmsg_t        * msg = NULL;

	/* msg must alloc memory by balloc function     */
	msg = (__epos_kmsg_t *)esMEMS_Balloc(sizeof(__epos_kmsg_t));
	if(!msg)
	{
		__err("balloc fail!\n");
	}

	msg->target       = KMSG_TGT_BROADCST;
	msg->message      = KMSG_VAL_DEV_PLUGOUT;
	msg->prio         = KMSG_PRIO_HIGH;
	msg->l.para       = KMSG_VAL_DEV_USBH;

	eLIBs_printf("monitor send msg to epos, KMSG_VAL_DEV_USBH...\n");

	esKSRV_SendMsgEx((void *)msg);

	return ;
}

/*
********************************************************************************
*                     insmod_usb_audio_drv
* Description:
*    加载device驱动。向hotplug发plugin消息，向应用程序发KMSG_VAL_DEV_PLUGIN消息，
* 向sd_monitor发usbd_exist消息。
* Arguments:
*    msg_center_info	:   input.  msg_center模块的所有信息
* Return value:
*    无
* note:
*    无
*********************************************************************************
*/
static void insmod_usb_audio_drv(usb_msg_center_info_t *msg_center_info, usb_monitor_sys_t *usb_monitor_sys, u32 app_mode)
{
	msg_center_info->is_drv_insmod = 1;
	msg_center_info->usb_audio_hotplug_device_msg = 1;
	msg_center_info->is_drv_first_insmod = 1;

 //   usb_wakeup_change_detect_disable();
 //   clear_usb_wakeup_detect_flag();
//    __msg("@L%d(%s)\n", __LINE__, __FILE__);

	__dump_reg();
//    __msg("@L%d(%s)\n", __LINE__, __FILE__);
	//假关时钟必须在驱动加载前
	if(msg_center_info->is_clock_open){
		close_usb_clock_mode();
	}
//    __msg("@L%d(%s)\n", __LINE__, __FILE__);

	__dump_reg();
	esPWM_RequestPwmMode(SYS_PWM_MODE_USBD);
	__dump_reg();
//    __msg("@L%d(%s)\n", __LINE__, __FILE__);

	/*
	****************************************
	* 通知hotplug，usb device已经连接上了
	****************************************
	*/
	__inf("\n\ninsmod usbd_msc.drv %s\n\n", (app_mode ? "app" : "usb hardware"));
#if 0
	{
		__epos_kmsg_t        * msg = NULL;

		/* msg must alloc memory by balloc function     */
		msg = (__epos_kmsg_t *)esMEMS_Balloc(sizeof(__epos_kmsg_t));
		if(!msg)
		{
			__err("balloc fail!\n");
		}

		msg->target       = KMSG_TGT_BROADCST;
		msg->message      = KMSG_VAL_DEV_PLUGIN;
		msg->prio         = KMSG_PRIO_HIGH;
		msg->l.para       = KMSG_VAL_DEV_USBD;

		esKSRV_SendMsgEx((void *)msg);
	}
#endif

	hw_scan_switch_dpdm(0);
 //   __msg("@L%d(%s)\n", __LINE__, __FILE__);
	__dump_reg();
	esDEV_Plugin("\\drv\\usbd_msc.drv", DEV_IOC_USR_USBD_AUX_UAC, NULL, 0);
	__dump_reg();
//    __msg("@L%d(%s)\n", __LINE__, __FILE__);
	//esDEV_Plugin("\\drv\\usbd_msc.drv", 0, "e:\\", 0);

	return ;
}

/*
********************************************************************************
*                     rmmod_usb_audio_drv
* Description:
*    卸载device驱动。向hotplug发plugout消息，向应用程序发KMSG_VAL_DEV_PLUGOUT消息，
* 向sd_monitor发usbd_ not_exist消息。
* Arguments:
*    msg_center_info	:   input.  msg_center模块的所有信息
* Return value:
*    无
* note:
*    无
*********************************************************************************
*/
static void rmmod_usb_audio_drv(usb_msg_center_info_t *msg_center_info, usb_monitor_sys_t *usb_monitor_sys, u32 app_mode)
{
//    msg_center_info->is_drv_insmod = 0;
	msg_center_info->usb_audio_hotplug_device_msg = 0;
	msg_center_info->is_drv_first_insmod = 0;

//	usb_wakeup_change_detect_enable();

	/*
	****************************************
	*通知hotplug，usb device已经断开
	****************************************
	*/
	__inf("\n\nrmmod usbd_msc.drv %s\n\n", (app_mode ? "app" : "usb hardware"));

	if(0 == app_mode){
		__epos_kmsg_t        * msg = NULL;
		/* msg must alloc memory by balloc function     */
		msg = (__epos_kmsg_t *)esMEMS_Balloc(sizeof(__epos_kmsg_t));
		if(!msg)
		{
			__err("balloc fail!\n");
		}
		msg->target       = KMSG_TGT_BROADCST;
		msg->message      = KMSG_VAL_DEV_PLUGOUT;
		msg->prio         = KMSG_PRIO_HIGH;
		msg->l.para       = KMSG_VAL_DEV_USBD;
		esKSRV_SendMsgEx((void *)msg);
	}


	esDEV_Plugout("\\drv\\usbd_msc.drv", DEV_IOC_USR_USBD_AUX_UAC);
	//esDEV_Plugout("\\drv\\usbd_msc.drv", 0);

	esPWM_ReleasePwmMode(SYS_PWM_MODE_USBD);

	//hw_scan_switch_dpdm(1);

	return ;
}
static void insmod_usb_cdc_drv(usb_msg_center_info_t *msg_center_info, usb_monitor_sys_t *usb_monitor_sys, u32 app_mode)
{
    msg_center_info->is_drv_insmod = 1;
    msg_center_info->usb_cdc_hotplug_device_msg = 1;
    msg_center_info->is_drv_first_insmod = 1;
    //usb_wakeup_change_detect_disable();
    //clear_usb_wakeup_detect_flag();
    __dump_reg();

    //假关时钟必须在驱动加载前
    if (msg_center_info->is_clock_open)
    {
        close_usb_clock_mode();
    }

    __dump_reg();
    esPWM_RequestPwmMode(SYS_PWM_MODE_USBD);
    __dump_reg();
    /*
    ****************************************
    * 通知hotplug，usb device已经连接上了
    ****************************************
    */
    __inf("insmod usbd_msc.drv %s", (app_mode ? "app" : "usb hardware"));
    hw_scan_switch_dpdm(0);
    __dump_reg();
    esDEV_Plugin("\\drv\\usbd_msc.drv", DEV_IOC_USR_USBD_AUX_CDC, NULL, 0);
    __dump_reg();
    //esDEV_Plugin("\\drv\\usbd_msc.drv", 0, "e:\\", 0);
    return ;
}
static void rmmod_usb_cdc_drv(usb_msg_center_info_t *msg_center_info, usb_monitor_sys_t *usb_monitor_sys, u32 app_mode)
{
    //msg_center_info->is_drv_insmod = 0;
    msg_center_info->usb_cdc_hotplug_device_msg = 0;
    msg_center_info->is_drv_first_insmod = 0;
    //usb_wakeup_change_detect_enable();
    /*
    ****************************************
    *通知hotplug，usb device已经断开
    ****************************************
    */
    //eLIBs_printf("rmmod usbd_msc.drv %s", (app_mode ? "app" : "usb hardware"));

    if (0 == app_mode)
    {
        __epos_kmsg_t         *msg = NULL;
        /* msg must alloc memory by balloc function     */
        msg = (__epos_kmsg_t *)esMEMS_Balloc(sizeof(__epos_kmsg_t));

        if (!msg)
        {
            __err("balloc fail!");
        }

        msg->target       = KMSG_TGT_BROADCST;
        msg->message      = KMSG_VAL_DEV_PLUGOUT;
        msg->prio         = KMSG_PRIO_HIGH;
        msg->l.para       = KMSG_VAL_DEV_USBD;
        esKSRV_SendMsgEx((void *)msg);
    }

    esDEV_Plugout("\\drv\\usbd_msc.drv", DEV_IOC_USR_USBD_AUX_CDC);
    //esDEV_Plugout("\\drv\\usbd_msc.drv", 0);
    esPWM_ReleasePwmMode(SYS_PWM_MODE_USBD);
    //hw_scan_switch_dpdm(1);
    return ;
}

/*
********************************************************************************
*                     insmod_usb_hid_drv
* Description:
*    加载device驱动。向hotplug发plugin消息，向应用程序发KMSG_VAL_DEV_PLUGIN消息，
* 向sd_monitor发usbd_exist消息。
* Arguments:
*    msg_center_info    :   input.  msg_center模块的所有信息
* Return value:
*    无
* note:
*    无
*********************************************************************************
*/
static void insmod_usb_hid_drv(usb_msg_center_info_t *msg_center_info, usb_monitor_sys_t *usb_monitor_sys, u32 app_mode)
{
    msg_center_info->is_drv_insmod = 1;
    msg_center_info->usb_hid_hotplug_device_msg = 1;
    msg_center_info->is_drv_first_insmod = 1;
    //usb_wakeup_change_detect_disable();
    //clear_usb_wakeup_detect_flag();
    __dump_reg();

    //假关时钟必须在驱动加载前
    if (msg_center_info->is_clock_open)
    {
        close_usb_clock_mode();
    }

    __dump_reg();
    esPWM_RequestPwmMode(SYS_PWM_MODE_USBD);
    __dump_reg();
    /*
    ****************************************
    * 通知hotplug，usb device已经连接上了
    ****************************************
    */
    __inf("insmod usbd_msc.drv %s", (app_mode ? "app" : "usb hardware"));
    hw_scan_switch_dpdm(0);
    __dump_reg();
    esDEV_Plugin("\\drv\\usbd_msc.drv", DEV_IOC_USR_USBD_AUX_HID, NULL, 0);
    __dump_reg();
    //esDEV_Plugin("\\drv\\usbd_msc.drv", 0, "e:\\", 0);
    return ;
}
/*
********************************************************************************
*                     rmmod_usb_hid_drv
* Description:
*    卸载device驱动。向hotplug发plugout消息，向应用程序发KMSG_VAL_DEV_PLUGOUT消息，
* 向sd_monitor发usbd_ not_exist消息。
* Arguments:
*    msg_center_info    :   input.  msg_center模块的所有信息
* Return value:
*    无
* note:
*    无
*********************************************************************************
*/
static void rmmod_usb_hid_drv(usb_msg_center_info_t *msg_center_info, usb_monitor_sys_t *usb_monitor_sys, u32 app_mode)
{
    //msg_center_info->is_drv_insmod = 0;
    msg_center_info->usb_hid_hotplug_device_msg = 0;
    msg_center_info->is_drv_first_insmod = 0;
    //usb_wakeup_change_detect_enable();
    /*
    ****************************************
    *通知hotplug，usb device已经断开
    ****************************************
    */
    //eLIBs_printf("rmmod usbd_msc.drv %s", (app_mode ? "app" : "usb hardware"));

    if (0 == app_mode)
    {
        __epos_kmsg_t         *msg = NULL;
        /* msg must alloc memory by balloc function     */
        msg = (__epos_kmsg_t *)esMEMS_Balloc(sizeof(__epos_kmsg_t));

        if (!msg)
        {
            __err("balloc fail!");
        }

        msg->target       = KMSG_TGT_BROADCST;
        msg->message      = KMSG_VAL_DEV_PLUGOUT;
        msg->prio         = KMSG_PRIO_HIGH;
        msg->l.para       = KMSG_VAL_DEV_USBD;
        esKSRV_SendMsgEx((void *)msg);
    }

    esDEV_Plugout("\\drv\\usbd_msc.drv", DEV_IOC_USR_USBD_AUX_HID);
    //esDEV_Plugout("\\drv\\usbd_msc.drv", 0);
    esPWM_ReleasePwmMode(SYS_PWM_MODE_USBD);
    //hw_scan_switch_dpdm(1);
    return ;
}

/*
********************************************************************************
*                     insmod_usbd_drv
* Description:
*    加载device驱动。向hotplug发plugin消息，向应用程序发KMSG_VAL_DEV_PLUGIN消息，
* 向sd_monitor发usbd_exist消息。
* Arguments:
*    msg_center_info	:   input.  msg_center模块的所有信息
* Return value:
*    无
* note:
*    无
*********************************************************************************
*/
static __s32 insmod_usbd_drv(usb_msg_center_info_t *msg_center_info, usb_monitor_sys_t *usb_monitor_sys, u32 app_mode)
{
	__ksrv_add_para ksrv_add_data={0};
#if EPDK_LOAD_FROM_SD
#if EPDK_USE_ONLY_ONE_SD
	char* pdisk0 = "SDMMC-DISK:0";
	char* pdisk1 = "SDMMC-DISK:1";
#endif	
#endif	
	char* pdisk;

	if(msg_center_info->is_drv_insmod == 1)
	{
		return EPDK_FAIL;
	}
	//eLIBs_printf("begin insmod_usbd_drv...\n");

	esKSRV_GetAddPara(&ksrv_add_data);
#if EPDK_LOAD_FROM_SD
#if EPDK_USE_ONLY_ONE_SD
		if(0==ksrv_add_data.boot_card_num)
		{
			pdisk = pdisk0;
		}
		else
		{
			pdisk = pdisk1;
		}
		#else
		if(0==ksrv_add_data.boot_card_num)
		{
			pdisk = pdisk1;
		}
		else
		{
			pdisk = pdisk0;
		}
#endif
#else
		pdisk = "SDMMC-DISK";
#endif

	msg_center_info->is_drv_insmod = 1;
	msg_center_info->usb_hotplug_device_msg = 1;
	msg_center_info->is_drv_first_insmod = 1;

 //   usb_wakeup_change_detect_disable();
 //   clear_usb_wakeup_detect_flag();

	//假关时钟必须在驱动加载前
	if(msg_center_info->is_clock_open){
		close_usb_clock_mode();
	}

	esPWM_RequestPwmMode(SYS_PWM_MODE_USBD);

	/*
	****************************************
	* 通知hotplug，usb device已经连接上了
	****************************************
	*/
	__inf("\n\ninsmod usbd_msc.drv %s\n\n", (app_mode ? "app" : "usb hardware"));
#if 0
	{
		__epos_kmsg_t        * msg = NULL;

		/* msg must alloc memory by balloc function     */
		msg = (__epos_kmsg_t *)esMEMS_Balloc(sizeof(__epos_kmsg_t));
		if(!msg)
		{
			__err("balloc fail!\n");
		}

		msg->target       = KMSG_TGT_BROADCST;
		msg->message      = KMSG_VAL_DEV_PLUGIN;
		msg->prio         = KMSG_PRIO_HIGH;
		msg->l.para       = KMSG_VAL_DEV_USBD;

		esKSRV_SendMsgEx((void *)msg);
	}
#endif
	if(usb_monitor_sys->target == 0)
	{
		#if EPDK_SPI_READY
		esDEV_Plugin("\\drv\\usbd_msc.drv", 0, "d:\\", 0);
		esDEV_Plugin("\\drv\\usbd_msc.drv", 1, "e:\\", 0);
		#else
		//esDEV_Plugin("\\drv\\usbd_msc.drv", 0, "d:\\", 0);
		#endif
#if 1
		if(sdmmc_exist || 1 == EPDK_LOAD_FROM_SD)
		{
			char   pn[MAX_PART_NAME_LEN];
			int    i;
			for(i=0;i<10;i++)
			{
				if(eLIBs_GetPTName(pl[i], pn)!=EPDK_OK)
					continue;

				__wrn("disk:%s, name:%s\n", pl[i], pn);
#if 0//
				if (!eLIBs_strcmp(pn, "SDMMC-DISK:00") ||
					!eLIBs_strcmp(pn, "SDMMC-DISK:10"))
#else
				if (!eLIBs_strncmp(pn, pdisk,eLIBs_strlen(pdisk)))
#endif
				{
					#if EPDK_SPI_READY
					esDEV_Plugin("\\drv\\usbd_msc.drv", 2+i, pl[i], 0);
					#else
					esDEV_Plugin("\\drv\\usbd_msc.drv", 2+i, pl[i], 0);
					#endif
				}
			}
		}
#endif
	}
	else
	{
		#if EPDK_SPI_READY
		esDEV_Plugin("\\drv\\usbd_msc.drv", 0, "e:\\", 0);
		#else
		//esDEV_Plugin("\\drv\\usbd_msc.drv", 0, "d:\\", 0);
		#endif
#if 1
		if(sdmmc_exist || 1 == EPDK_LOAD_FROM_SD)
		{
			char   pn[MAX_PART_NAME_LEN];
			int    i;

			for(i=0;i<4;i++)
			{
				if(eLIBs_GetPTName(pl[i], pn)!=EPDK_OK)
					continue;

				__wrn("disk:%s, name:%s\n", pl[i], pn);
#if 0//
				if (!eLIBs_strcmp(pn, "SDMMC-DISK:00") ||
					!eLIBs_strcmp(pn, "SDMMC-DISK:10"))
#else
				if (!eLIBs_strncmp(pn, pdisk,eLIBs_strlen(pdisk)))
#endif
				{
					__wrn("disk:%s, name:%s\n", pl[i], pn);
					#if EPDK_SPI_READY
					esDEV_Plugin("\\drv\\usbd_msc.drv", 1+i, pl[i], 0);
					#else
					esDEV_Plugin("\\drv\\usbd_msc.drv", 1+i, pl[i], 0);
					#endif
				}
			}
		}
#endif
	}

	usbd_exist = 1;

	__wrn("end insmod_usbd_drv...\n");

	return EPDK_OK;
}

/*
********************************************************************************
*                     rmmod_usbd_drv
* Description:
*    卸载device驱动。向hotplug发plugout消息，向应用程序发KMSG_VAL_DEV_PLUGOUT消息，
* 向sd_monitor发usbd_ not_exist消息。
* Arguments:
*    msg_center_info	:   input.  msg_center模块的所有信息
* Return value:
*    无
* note:
*    无
*********************************************************************************
*/
static void rmmod_usbd_drv(usb_msg_center_info_t *msg_center_info, usb_monitor_sys_t *usb_monitor_sys, u32 app_mode)
{
	__wrn("begin rmmod_usbd_drv...\n");

//    msg_center_info->is_drv_insmod = 0;
	msg_center_info->usb_hotplug_device_msg = 0;
	msg_center_info->is_drv_first_insmod = 0;

//	usb_wakeup_change_detect_enable();

	/*
	****************************************
	*通知hotplug，usb device已经断开
	****************************************
	*/
	__inf("\n\nrmmod usbd_msc.drv %s\n\n", (app_mode ? "app" : "usb hardware"));
	{
		__s32 i;

		for(i = 0 ; i < 10 ; i++)
		{
			esDEV_Plugout("\\drv\\usbd_msc.drv", i);
		}
	}

#if 0
	{
		__epos_kmsg_t        * msg = NULL;
		/* msg must alloc memory by balloc function     */
		msg = (__epos_kmsg_t *)esMEMS_Balloc(sizeof(__epos_kmsg_t));
		if(!msg)
		{
			__err("balloc fail!\n");
		}
		msg->target       = KMSG_TGT_BROADCST;
		msg->message      = KMSG_VAL_DEV_PLUGOUT;
		msg->prio         = KMSG_PRIO_HIGH;
		msg->l.para       = KMSG_VAL_DEV_USBD;
		esKSRV_SendMsgEx((void *)msg);
	}
#endif

	usbd_exist = 0;

	esPWM_ReleasePwmMode(SYS_PWM_MODE_USBD);

	__wrn("end rmmod_usbd_drv...\n");
	return ;
}

/*
********************************************************************************
*                     insmod_usbh_drv
* Description:
*    加载host驱动。向hotplug发plugin消息，向应用程序发KMSG_VAL_DEV_PLUGIN消息。
* Arguments:
*    msg_center_info	:   input.  msg_center模块的所有信息
* Return value:
*    无
* note:
*    无
*********************************************************************************
*/
static void insmod_usbh_drv(usb_msg_center_info_t *msg_center_info, usb_monitor_sys_t *usb_monitor_sys, u32 app_mode)
{
	__wrn("begin insmod_usbh_drv...\n");
	msg_center_info->is_drv_insmod = 1;
	msg_center_info->usb_hotplug_host_msg = 1;
	msg_center_info->is_drv_first_insmod = 1;

 //   usb_wakeup_change_detect_disable();
 //   clear_usb_wakeup_detect_flag();

	if(Flag_pwm_mode == 0){
		esPWM_RequestPwmMode(SYS_PWM_MODE_USBH);
		Flag_pwm_mode++;
	}

	//假关时钟必须在驱动加载前
	if(msg_center_info->is_clock_open){
		close_usb_clock_mode();
	}

	/*
	****************************************
	* 通知hotplug，usb host已经连接上了
	****************************************
	*/

	sendmsg_usbh_plugin();

	__inf("\n\ninsmod usb_host0.drv %s\n\n", (app_mode ? "app" : "usb hardware"));
   // hw_scan_switch_dpdm(1);
	esDEV_Plugin("\\drv\\usb_host0.drv", 0, 0, 0);

	__wrn("end insmod_usbh_drv...\n");
	return ;
}

/*
********************************************************************************
*                     rmmod_usbh_drv
* Description:
*    卸载host驱动。向hotplug发plugout消息，向应用程序发KMSG_VAL_DEV_PLUGOUT消息。
* Arguments:
*    msg_center_info	:   input.  msg_center模块的所有信息
* Return value:
*    无
* note:
*    无
*********************************************************************************
*/
static void rmmod_usbh_drv(usb_msg_center_info_t *msg_center_info, usb_monitor_sys_t *usb_monitor_sys, u32 app_mode)
{
	__wrn("begin rmmod_usbh_drv...\n");

//    msg_center_info->is_drv_insmod = 0;
	msg_center_info->usb_hotplug_host_msg = 0;
	msg_center_info->is_drv_first_insmod = 0;

//	usb_wakeup_change_detect_enable();

	/*
	****************************************
	*通知hotplug，usb host已经断开
	****************************************
	*/

	sendmsg_usbh_plugout();

	__inf("\n\nrmmod usb_host0.drv %s\n\n", (app_mode ? "app" : "usb hardware"));
	esDEV_Plugout("\\drv\\usb_host0.drv", 0);

	Flag_pwm_mode--;
	if(Flag_pwm_mode == 0){
		esPWM_ReleasePwmMode(SYS_PWM_MODE_USBH);
	}

	__wrn("end rmmod_usbh_drv...\n");

	return;
}

/*
********************************************************************************
*                     do_usb_drv_idle
* Description:
*    usb_drv=idle时，处理接收到的消息和向其他模块发送消息。
* Arguments:
*    msg_center_info  :   input.  msg_center模块的所有信息
*    usb_drv		  :	  input.  当前usb驱动的状态
* Return value:
*    x_ok	:   success
*    x_fail	:   fail
* note:
*    一次只能处理一种有效消息
*********************************************************************************
*/
static s32 do_usb_drv_idle(usb_msg_center_info_t  *msg_center_info,
						   usb_drv_state_t  usb_drv)
{
	usb_board_info_t  *board_info = NULL;
	//usb_hw_scan_sys_t *hw_scan_sys = NULL;
	board_usb_port_t *usb_port = NULL;

	usb_monitor_msg_t  *usb_monitor_msg = &(msg_center_info_global->usb_monitor_msg);
	usb_monitor_sys_t *usb_monitor_sys = msg_usb_monitor_sys;

	board_info 	= &(usb_monitor_sys->board_info);
	//hw_scan_sys = &(hw_scan_info_global->hw_scan_sys);
	usb_port 	= &(board_info->usb_port.port[usb_mon_port_no]);


	//USB_DMSG_1("\n\n-----------------do_usb_drv_idle---------------------\n");

	//--<0>--check input
	if(msg_center_info == NULL){
		__wrn("ERR: do_usb_drv_idle: input == NULL\n");
		return X_FAIL;
	}

	//--<1>--清理禁用usb设备标志
	//这里没有要清除的

	//--<2>--处理消息

	//--<2-0>--tv_insmod_usbh优先处理
	if(usb_monitor_msg->tv_insmod_usbh){

		USB_DMSG_1("\n\n-----------------tv_insmod_usbh---------------------\n");

		//--<2-0-0>--判断此消息是否有效
		if(usb_monitor_msg->tv_rmmod_usbh){
			usb_monitor_msg->tv_insmod_usbh = 0;
			usb_monitor_msg->tv_rmmod_usbh = 0;

			goto drv_idle_end;
		}

		//--<2-0-1>--清除禁用host标志, 禁用device
		__wrn("clear_forbid_host_mode...\n");
		clear_forbid_host_mode();
		set_forbid_device_mode();

		//--<2-0-2>--无条件加载host
		if(msg_center_info->is_drv_insmod == 0){
			insmod_usbh_drv(msg_center_info, usb_monitor_sys, 1);
			set_usb_drv_status(msg_center_info, USB_HOST_DRV);

			//--<>--消息消费掉了就清空
			usb_monitor_msg->tv_insmod_usbh = 0;
		}

		//--<2-0-3>--满足加载要求就退出，一次只响应一种消息
		goto drv_idle_end;
	}

	//--<2-1>--app_insmod_usbh
	if(usb_monitor_msg->app_insmod_usbh){

		USB_DMSG_1("\n\n-----------------app_insmod_usbh---------------------\n");

		//--<2-1-0>--判断此消息是否有效
		if(usb_monitor_msg->app_rmmod_usbh){
			usb_monitor_msg->app_insmod_usbh = 0;
			usb_monitor_msg->app_rmmod_usbh = 0;

			goto drv_idle_end;
		}

		//--<2-1-1>--清除禁用host标志
		__wrn("clear_forbid_host_mode...\n");
		clear_forbid_host_mode();

		//--<2-1-2>--查询是否满足host驱动加载条件
		if(hw_check_host() == X_TRUE){
			if(msg_center_info->is_drv_insmod == 0){
				insmod_usbh_drv(msg_center_info, usb_monitor_sys, 1);
				set_usb_drv_status(msg_center_info, USB_HOST_DRV);

				//--<2-1-3>--消息消费掉了就清空
				usb_monitor_msg->app_insmod_usbh = 0;
			}

			//--<2-1-4>--满足加载要求就退出
			goto drv_idle_end;
		}

		//--<2-1-5>--无效消息。不满足加载条件
		usb_monitor_msg->app_insmod_usbh = 0;
	}

	//--<2-2>--app_insmod_usbd
	if(usb_monitor_msg->app_insmod_usbd){

		USB_DMSG_1("\n\n-----------------app_insmod_usbd---------------------\n");

		//--<2-2-0>--判断此消息是否有效
		if(usb_monitor_msg->app_rmmod_usbd){
			usb_monitor_msg->app_insmod_usbd = 0;
			usb_monitor_msg->app_rmmod_usbd = 0;

			goto drv_idle_end;
		}

		//--<2-2-1>--清除禁用device标志
		//--<2>--清理禁用usb设备标志
		if(USB_DETECT_TYPE_SWITCH_DPDM != usb_port->detect_type)//switch dpdm 模式下靠vbus清理usb设备标志
		{
			clear_forbid_device_mode();
		}

		//--<2-2-2>--TV模式下不允许加载device
		if(is_tv_mode() == 0){
			//--<2-2-3>--查询是否满足device驱动加载条件
			if(hw_check_device() == X_TRUE){
				if(msg_center_info->is_drv_insmod == 0){
					//if((test_usbd_support_mode((s32)USBD_UDISK))
					//    &&(!test_usbd_support_mode((s32)USBD_UVC))
					//    && (!test_usbd_support_mode((s32)USBD_CHARGE)))
					{
						insmod_usbd_drv(msg_center_info, usb_monitor_sys, 1);
						set_usb_drv_status(msg_center_info, USB_DEVICE_DRV);
					}

					//--<2-2-4>--消息消费掉了就清空
					usb_monitor_msg->app_insmod_usbd = 0;
				}

				//--<2-2-5>--满足加载要求就退出
				goto drv_idle_end;
			}
		}

		//--<2-2-6>--无效消息。不满足加载条件
		usb_monitor_msg->app_insmod_usbd = 0;
	}

	//--<2-3>--hw_insmod_usbd
	__wrn("usb_monitor_msg->hw_insmod_usbd=%d\n", usb_monitor_msg->hw_insmod_usbd);
	if(usb_monitor_msg->hw_insmod_usbd){

		__wrn("-----------------hw_insmod_usbd---------------------\n");

		//--<2-3-0>--判断此消息是否有效
		__wrn("usb_monitor_msg->hw_rmmod_usbd=%d\n", usb_monitor_msg->hw_rmmod_usbd);
		if(usb_monitor_msg->hw_rmmod_usbd){
			usb_monitor_msg->hw_insmod_usbd = 0;
			usb_monitor_msg->hw_rmmod_usbd = 0;

			goto drv_idle_end;
		}

		//--<2-3-1>--TV模式下不允许加载device

		if(is_tv_mode() == 0){
			__wrn("is_tv_mode() == 0\n");
			__wrn("msg_center_info->is_drv_insmod=%d\n", msg_center_info->is_drv_insmod);
			if(hw_check_device() == X_TRUE)
			{
				if(msg_center_info->is_drv_insmod == 0){
					//if((test_usbd_support_mode((s32)USBD_UDISK))
					//		  &&(!test_usbd_support_mode((s32)USBD_UVC))
					//		  && (!test_usbd_support_mode((s32)USBD_CHARGE)))
					{
	//					  __wrn
						insmod_usbd_drv(msg_center_info, usb_monitor_sys, 0);
						set_usb_drv_status(msg_center_info, USB_DEVICE_DRV);
					}

					//--<2-2-4>--消息消费掉了就清空
					usb_monitor_msg->hw_insmod_usbd = 0;
				}
			}

			//--<2-3-3>--满足加载要求就退出
			goto drv_idle_end;
		}

		//--<2-3-4>--无效消息。不满足加载条件
		usb_monitor_msg->app_insmod_usbd = 0;
	}
	
	if (usb_monitor_msg->hw_insmod_usb_hid){
		__wrn("-----------------hw_insmod_usbd---------------------");
		//--<2-3-0>--判断此消息是否有效
		eLIBs_printf("usb_monitor_msg->hw_rmmod_usbd=%d\n", usb_monitor_msg->hw_rmmod_usbd);

		if (usb_monitor_msg->hw_rmmod_usb_hid){
			usb_monitor_msg->hw_insmod_usb_hid = 0;
			usb_monitor_msg->hw_rmmod_usb_hid = 0;
			goto drv_idle_end;
		}

		//--<2-3-1>--TV模式下不允许加载device

		if (is_tv_mode() == 0){
			__wrn("msg_center_info->is_drv_insmod=%d\n", msg_center_info->is_drv_insmod);

			if (hw_check_device() == X_TRUE){
				if (msg_center_info->is_drv_insmod == 0){
					insmod_usb_hid_drv(msg_center_info, usb_monitor_sys, 0);
					set_usb_drv_status(msg_center_info, USB_HID_DRV);
					//--<2-2-4>--消息消费掉了就清空
					usb_monitor_msg->hw_insmod_usb_hid = 0;
				}
			}

			//--<2-3-3>--满足加载要求就退出
			goto drv_idle_end;
		}

		//--<2-3-4>--无效消息。不满足加载条件
		usb_monitor_msg->app_insmod_usbd = 0;
	}
	
	if (usb_monitor_msg->hw_insmod_usb_cdc){
		__wrn("-----------------hw_insmod_usbd---------------------");
		//--<2-3-0>--判断此消息是否有效
		eLIBs_printf("usb_monitor_msg->hw_rmmod_usbd=%d\n", usb_monitor_msg->hw_rmmod_usbd);

		if (usb_monitor_msg->hw_rmmod_usb_cdc){
			usb_monitor_msg->hw_insmod_usb_cdc = 0;
			usb_monitor_msg->hw_rmmod_usb_cdc = 0;
			goto drv_idle_end;
		}

		//--<2-3-1>--TV模式下不允许加载device

		if (is_tv_mode() == 0){
			__wrn("msg_center_info->is_drv_insmod=%d\n", msg_center_info->is_drv_insmod);

			if (hw_check_device() == X_TRUE){
				if (msg_center_info->is_drv_insmod == 0){
					insmod_usb_cdc_drv(msg_center_info, usb_monitor_sys, 0);
					set_usb_drv_status(msg_center_info, USB_CDC_DRV);
					//--<2-2-4>--消息消费掉了就清空
					usb_monitor_msg->hw_insmod_usb_cdc = 0;
				}
			}

			//--<2-3-3>--满足加载要求就退出
			goto drv_idle_end;
		}

		//--<2-3-4>--无效消息。不满足加载条件
		usb_monitor_msg->app_insmod_usbd = 0;
	}

	//--<2-4>--hw_insmod_usbh
	if(usb_monitor_msg->hw_insmod_usbh){

		USB_DMSG_1("\n\n-----------------hw_insmod_usbh---------------------\n");

		//--<2-4-0>--判断此消息是否有效
		if(usb_monitor_msg->hw_rmmod_usbh){
			usb_monitor_msg->hw_insmod_usbh = 0;
			usb_monitor_msg->hw_rmmod_usbh = 0;

			goto drv_idle_end;
		}

		//--<2-4-1>--加载host
		if(msg_center_info->is_drv_insmod == 0){
			insmod_usbh_drv(msg_center_info, usb_monitor_sys, 0);
			set_usb_drv_status(msg_center_info, USB_HOST_DRV);

			//--<2-2-4>--消息消费掉了就清空
			usb_monitor_msg->hw_insmod_usbh = 0;
		}

		//--<2-4-2>--驱动加载成功就清空消息池
		goto drv_idle_end;
	}

	//--<2-2>--app_insmod_usb_audio
	if(usb_monitor_msg->app_insmod_usb_audio){

		USB_DMSG_1("\n\n-----------------app_insmod_usb_audio---------------------\n");

		//--<2-2-0>--判断此消息是否有效
		if(usb_monitor_msg->app_rmmod_usb_audio){
			usb_monitor_msg->app_insmod_usb_audio = 0;
			usb_monitor_msg->app_rmmod_usb_audio = 0;

			goto drv_idle_end;
		}

		//--<2-2-2>--
		if(1){
			//--<2-2-3>--查询是否满足usb audio驱动加载条件
			if(UsbMon_IsAllowAppInsmodUsbAudio() == X_TRUE){
				if(msg_center_info->is_drv_insmod == 0){
					extern void usb_hw_scan_end_host_scan(void);
					extern void usb_hw_scan_end_device_scan(void);
					//设置禁用device标志
					set_forbid_device_mode();

					__msg("@L%d(%s)\n", __LINE__, __FILE__);

					__dump_reg();
					__msg("@L%d(%s)\n", __LINE__, __FILE__);
					//end host scan(bald\switch dpdm)
					usb_hw_scan_end_host_scan();
					usb_hw_scan_end_device_scan();

					insmod_usb_audio_drv(msg_center_info, usb_monitor_sys, 1);
					set_usb_drv_status(msg_center_info, USB_AUDIO_DRV);

					//--<2-2-4>--消息消费掉了就清空
					usb_monitor_msg->app_insmod_usb_audio = 0;
				}

				//--<2-2-5>--满足加载要求就退出
				goto drv_idle_end;
			}
		}

		//--<2-2-6>--无效消息。不满足加载条件
		usb_monitor_msg->app_insmod_usb_audio = 0;
	}
	
	if (usb_monitor_msg->app_insmod_usb_cdc){
		USB_DMSG_1("-----------------app_insmod_usb_hid---------------------");

		//--<2-2-0>--判断此消息是否有效
		if (usb_monitor_msg->app_rmmod_usb_cdc){
			usb_monitor_msg->app_insmod_usb_cdc = 0;
			usb_monitor_msg->app_rmmod_usb_cdc = 0;
			goto drv_idle_end;
		}

		//--<2-2-2>--
		if (1){
			//--<2-2-3>--查询是否满足usb audio驱动加载条件
			if (msg_center_info->is_drv_insmod == 0){
				extern void usb_hw_scan_end_host_scan(void);
				extern void usb_hw_scan_end_device_scan(void);
				//设置禁用device标志
				set_forbid_device_mode();
				__msg("@L%d(%s)", __LINE__, __FILE__);
				__dump_reg();
				__msg("@L%d(%s)", __LINE__, __FILE__);
				//end host scan(bald\switch dpdm)
				usb_hw_scan_end_host_scan();
				usb_hw_scan_end_device_scan();
				insmod_usb_cdc_drv(msg_center_info, usb_monitor_sys, 1);
				set_usb_drv_status(msg_center_info, USB_CDC_DRV);
				//--<2-2-4>--消息消费掉了就清空
				usb_monitor_msg->app_insmod_usb_cdc = 0;
				goto drv_idle_end;
			}
			//--<2-2-5>--满足加载要求就退出
		}
		//--<2-2-6>--无效消息。不满足加载条件
		usb_monitor_msg->app_insmod_usb_cdc = 0;
	}

	if (usb_monitor_msg->app_insmod_usb_hid){
		USB_DMSG_1("-----------------app_insmod_usb_hid---------------------");

		//--<2-2-0>--判断此消息是否有效
		if (usb_monitor_msg->app_rmmod_usb_hid){
			usb_monitor_msg->app_insmod_usb_hid = 0;
			usb_monitor_msg->app_rmmod_usb_hid = 0;
			goto drv_idle_end;
		}

		//--<2-2-2>--
		if (1){
			//--<2-2-3>--查询是否满足usb audio驱动加载条件
			if (msg_center_info->is_drv_insmod == 0){
				extern void usb_hw_scan_end_host_scan(void);
				extern void usb_hw_scan_end_device_scan(void);
				//设置禁用device标志
				set_forbid_device_mode();
				__msg("@L%d(%s)", __LINE__, __FILE__);
				__dump_reg();
				__msg("@L%d(%s)", __LINE__, __FILE__);
				//end host scan(bald\switch dpdm)
				usb_hw_scan_end_host_scan();
				usb_hw_scan_end_device_scan();
				insmod_usb_hid_drv(msg_center_info, usb_monitor_sys, 1);
				set_usb_drv_status(msg_center_info, USB_HID_DRV);
				//--<2-2-4>--消息消费掉了就清空
				usb_monitor_msg->app_insmod_usb_hid = 0;
				goto drv_idle_end;
			}
			//--<2-2-5>--满足加载要求就退出
		}
		//--<2-2-6>--无效消息。不满足加载条件
		usb_monitor_msg->app_insmod_usb_hid = 0;
	}

	//--<2-5>--app_drv_null
	if(usb_monitor_msg->app_drv_null){

		USB_DMSG_1("\n\n-----------------app_drv_null---------------------\n");

		set_forbid_device_mode();
		__wrn("set_forbid_host_mode...\n");
		set_forbid_host_mode();

		usb_monitor_msg->app_drv_null = 0;
	}

drv_idle_end:
	//--<3>--清空消息池, 全部清除
{
	u8  msg_res1 = 0;
	u8  msg_res2 = 0;
	u8  msg_res3 = 0;
	u8  msg_res4 = 0;
	u8  msg_res5 = 0;
	u8  msg_res6 = 0;

	msg_res1 = usb_monitor_msg->tv_insmod_usbh;
	msg_res2 = usb_monitor_msg->app_insmod_usbh;
	msg_res3 = usb_monitor_msg->app_insmod_usbd;
	msg_res4 = usb_monitor_msg->hw_insmod_usbd;
	msg_res5 = usb_monitor_msg->hw_insmod_usbh;
	msg_res6 = usb_monitor_msg->app_insmod_usb_audio;
	eLIBs_memset(usb_monitor_msg, 0, sizeof(usb_monitor_msg_t));
	usb_monitor_msg->tv_insmod_usbh  = msg_res1;
	usb_monitor_msg->app_insmod_usbh = msg_res2;
	usb_monitor_msg->app_insmod_usbd = msg_res3;
	usb_monitor_msg->hw_insmod_usbd  = msg_res4;
	usb_monitor_msg->hw_insmod_usbh  = msg_res5;
	usb_monitor_msg->app_insmod_usb_audio = msg_res6;

}
	return X_OK;
}

/*
********************************************************************************
*                     do_usb_drv_host
* Description:
*    usb_drv= host时，处理接收到的消息和向其他模块发送消息。
* Arguments:
*    msg_center_info  :   input.  msg_center模块的所有信息
*    usb_drv		  :	  input.  当前usb驱动的状态
* Return value:
*    x_ok	:   success
*    x_fail	:   fail
* note:
*    一次只能处理一种有效消息
*********************************************************************************
*/
static s32 do_usb_drv_host(usb_msg_center_info_t  *msg_center_info,
						   usb_drv_state_t  usb_drv)
{
	usb_board_info_t  *board_info = NULL;
	//usb_hw_scan_sys_t *hw_scan_sys = NULL;
	board_usb_port_t *usb_port = NULL;

	usb_monitor_msg_t  *usb_monitor_msg = &(msg_center_info_global->usb_monitor_msg);
	usb_monitor_sys_t *usb_monitor_sys = msg_usb_monitor_sys;

	board_info 	= &(usb_monitor_sys->board_info);
	//hw_scan_sys = &(hw_scan_info_global->hw_scan_sys);
	usb_port 	= &(board_info->usb_port.port[usb_mon_port_no]);

	//__here__;

	//--<1>--check input
	if(msg_center_info == NULL){
		__wrn("ERR: do_usb_drv_host: input == NULL\n");
		return X_FAIL;
	}

	//--<2>--清理禁用usb设备标志
	//__here__;
	if(USB_DETECT_TYPE_SWITCH_DPDM != usb_port->detect_type)//switch dpdm 模式下靠vbus清理usb设备标志
	{
		//__here__;
		clear_forbid_device_mode();
	}

	//--<3>--处理消息

	//--<3-1>--tv_rmmod_usbh优先处理
	if(usb_monitor_msg->tv_rmmod_usbh){
		//--<3-1-0>--判断此消息是否有效
		if(usb_monitor_msg->tv_insmod_usbh){
			usb_monitor_msg->tv_rmmod_usbh = 0;
			usb_monitor_msg->tv_insmod_usbh = 0;

			goto drv_host_end;
		}

		//--<3-1-1>--卸载host
		if(msg_center_info->usb_hotplug_host_msg){
			rmmod_usbh_drv(msg_center_info, usb_monitor_sys, 1);
			set_usb_drv_status(msg_center_info, USB_DRV_IDLE);

			//--<3-1-2>--host模式下, 禁用host
			__wrn("set_forbid_host_mode...\n");
			set_forbid_host_mode();

			if(USB_DETECT_TYPE_SWITCH_DPDM == usb_port->detect_type)//switch dpdm 模式下卸载host后清理usb设备标志
			{
				set_forbid_device_mode();
			}

			usb_monitor_msg->tv_rmmod_usbh = 0;
		}else{
			__wrn("ERR: do_usb_drv_host: tv_rmmod_usbh, usbh.drv is not exist\n");
			usb_monitor_msg->tv_rmmod_usbh = 0;
		}

		//--<3-1-3>--驱动卸载成功就清空消息池
		goto drv_host_end;
	}

	//--<3-2>--app_rmmod_usbh
	if(usb_monitor_msg->app_rmmod_usbh){
		//--<3-2-0>--判断此消息是否有效
		if(usb_monitor_msg->app_insmod_usbh){
			usb_monitor_msg->app_insmod_usbh = 0;
			usb_monitor_msg->app_rmmod_usbh = 0;

			goto drv_host_end;
		}

		//--<3-2-1>--卸载host
		if(msg_center_info->usb_hotplug_host_msg){
			__msg("rmmod usbh by app cmd\n");
			rmmod_usbh_drv(msg_center_info, usb_monitor_sys, 1);
			set_usb_drv_status(msg_center_info, USB_DRV_IDLE);

			//--<3-2-2>--host模式下, 禁用host
			__wrn("set_forbid_host_mode...\n");
			set_forbid_host_mode();

			if(USB_DETECT_TYPE_SWITCH_DPDM == usb_port->detect_type)//switch dpdm 模式下卸载host后设置usb设备标志
			{
				set_forbid_device_mode();
			}

			usb_monitor_msg->app_rmmod_usbh = 0;
		}else{
			__wrn("ERR: do_usb_drv_host: app_rmmod_usbh, usbh.drv is not exist\n");
			usb_monitor_msg->app_rmmod_usbh = 0;
		}

		//--<3-2-3>--驱动卸载成功就清空消息池
		goto drv_host_end;
	}

//	__here__;
	//--<3-3>--hw_rmmod_usbh
	if(usb_monitor_msg->hw_rmmod_usbh){
		//--<3-3-0>--判断此消息是否有效
		if(usb_monitor_msg->hw_insmod_usbh){
			usb_monitor_msg->hw_insmod_usbh = 0;
			usb_monitor_msg->hw_rmmod_usbh = 0;

			goto drv_host_end;
		}

		//--<3-3-1>--卸载host
		//__here__;
		if(msg_center_info->usb_hotplug_host_msg){
			__msg("rmmod usbh by hardware scan cmd\n");
			rmmod_usbh_drv(msg_center_info, usb_monitor_sys, 0);
			set_usb_drv_status(msg_center_info, USB_DRV_IDLE);

			usb_monitor_msg->hw_rmmod_usbh = 0;
			//__here__;
			if(USB_DETECT_TYPE_SWITCH_DPDM == usb_port->detect_type)//switch dpdm 模式下卸载host后设置usb设备标志
			{
				//__here__;
				set_forbid_device_mode();
			}
		}else{
			__wrn("ERR: do_usb_drv_host: hw_rmmod_usbh, usbh.drv is not exist\n");
			usb_monitor_msg->hw_rmmod_usbh = 0;
		}

		//--<3-3-2>--驱动卸载成功就清空消息池
		goto drv_host_end;
	}

	//__here__;
	//--<3-4>--usbh_disconnect
	if(usb_monitor_msg->usbh_disconnect){
		__here__;
		//--<3-4-1>--usbh_disconnect消息是否有效
		if(is_usbh_disconnect_valid() == X_TRUE){
			//--<3-4-2>--tv模式下不允许卸载host
			if(!is_tv_mode()){
				//--<3-4-3>--卸载host
				//sendmsg_usbh_plugout();
				__msg("rmmod usbh by usbh_disconnect\n");
				rmmod_usbh_drv(msg_center_info, usb_monitor_sys, 1);
				set_usb_drv_status(msg_center_info, USB_DRV_IDLE);

				//--<3-4-4>--host模式下, 禁用host
				//set_forbid_host_mode();

				if(USB_DETECT_TYPE_SWITCH_DPDM == usb_port->detect_type)//switch dpdm 模式下卸载host后设置usb设备标志
				{
					__here__;
					set_forbid_device_mode();
				}

				//--<3-4-5>--驱动卸载成功就清空消息池
				goto drv_host_end;
			}
		}
	}

/*
	//--<3-5>--app_insmod_usbd
	if(usb_monitor_msg->app_insmod_usbd){
		//--<3-5-0>--判断此消息是否有效
		if(usb_monitor_msg->app_rmmod_usbd){
			usb_monitor_msg->app_insmod_usbd = 0;
			usb_monitor_msg->app_rmmod_usbd = 0;

			goto drv_host_end;
		}

		//--<3-5-1>--清理禁用usb设备标志, 清除禁用device标志
		clear_forbid_device_mode();

		//--<3-5-2>--卸载host
		if(msg_center_info->usb_hotplug_host_msg){
			rmmod_usbh_drv(msg_center_info, usb_monitor_sys, 1);
			set_usb_drv_status(msg_center_info, USB_DRV_IDLE);

			//--<3-5-3>--host模式下, 禁用host
			set_forbid_host_mode();
		}else{
			__wrn("ERR: do_usb_drv_host: app_insmod_usbd, usbh.drv is not exist\n");
		}

		//--<3-5-4>--驱动卸载成功就清空消息池
		goto drv_host_end;

	}
*/

	//--<2-2>--app_insmod_usb_audio
	if(usb_monitor_msg->app_insmod_usb_audio){

		USB_DMSG_1("\n\n-----------------app_insmod_usb_audio---------------------\n");

		//--<2-2-0>--判断此消息是否有效
		if(usb_monitor_msg->app_rmmod_usb_audio){
			usb_monitor_msg->app_insmod_usb_audio = 0;
			usb_monitor_msg->app_rmmod_usb_audio = 0;

			goto drv_host_end;
		}

		//--<2-2-1>--设置禁用device标志
		set_forbid_device_mode();

		//set_forbid_host_mode();

		//卸载host
		if(msg_center_info->usb_hotplug_host_msg){
			rmmod_usbh_drv(msg_center_info, usb_monitor_sys, 1);
			set_usb_drv_status(msg_center_info, USB_DRV_IDLE);
		}

		//--<2-2-2>--
		if(1){
			//--<2-2-3>--查询是否满足usb audio驱动加载条件
			if(UsbMon_IsAllowAppInsmodUsbAudio() == X_TRUE){
				if(1){//msg_center_info->is_drv_insmod == 0){
					extern void usb_hw_scan_end_host_scan(void);
					extern void usb_hw_scan_end_device_scan(void);

					//end host scan(bald\switch dpdm)
					usb_hw_scan_end_host_scan();
					usb_hw_scan_end_device_scan();

					insmod_usb_audio_drv(msg_center_info, usb_monitor_sys, 1);
					set_usb_drv_status(msg_center_info, USB_AUDIO_DRV);
					set_forbid_device_mode();

					//--<2-2-4>--消息消费掉了就清空
					usb_monitor_msg->app_insmod_usb_audio = 0;
				}

				//--<2-2-5>--满足加载要求就退出
				goto drv_host_end;
			}
		}

		//--<2-2-6>--无效消息。不满足加载条件
		usb_monitor_msg->app_insmod_usb_audio = 0;
	}

	//--<3-6>--app_drv_null
	if(usb_monitor_msg->app_drv_null){
		//--<3-6-1>--先卸载驱动
		if(msg_center_info->usb_hotplug_host_msg){
			rmmod_usbh_drv(msg_center_info, usb_monitor_sys, 0);
			set_usb_drv_status(msg_center_info, USB_DRV_IDLE);
		}

		//--<3-6-2>--host模式下, 禁用host和device
		__wrn("set_forbid_host_mode...\n");
		set_forbid_host_mode();
		set_forbid_device_mode();

		usb_monitor_msg->app_drv_null = 0;

		//--<3-6-3>--驱动卸载成功就清空消息池
		goto drv_host_end;
	}

drv_host_end:
	//--<3>--清空消息池, 保留usbh_connect
{
	 u8  msg_res = 0;

	 //先整体清除，后还原有用信息
	 msg_res = usb_monitor_msg->usbh_connect;
	 eLIBs_memset(usb_monitor_msg, 0, sizeof(usb_monitor_msg_t));
	 usb_monitor_msg->usbh_connect = msg_res;
}

	return X_OK;
}


/*
********************************************************************************
*                     do_usb_drv_device
* Description:
*    usb_drv= device时，处理接收到的消息和向其他模块发送消息。
* Arguments:
*    msg_center_info  :   input.  msg_center模块的所有信息
*    usb_drv		  :	  input.  当前usb驱动的状态
* Return value:
*    x_ok	:   success
*    x_fail	:   fail
* note:
*
*********************************************************************************
*/
static s32 do_usb_drv_device(usb_msg_center_info_t  *msg_center_info,
							 usb_drv_state_t  usb_drv)
{
	usb_monitor_msg_t  *usb_monitor_msg = &(msg_center_info_global->usb_monitor_msg);
	usb_monitor_sys_t *usb_monitor_sys = msg_usb_monitor_sys;

	//--<1>--check input
	if(msg_center_info == NULL){
		__wrn("ERR: do_usb_drv_device: input == NULL\n");
		return X_FAIL;
	}

	//--<2>--清理禁用usb设备标志
	__wrn("clear_forbid_host_mode...\n");
	clear_forbid_host_mode();

	//--<3>--处理消息

	//--<3-1>--hw_rmmod_usbd
	if(usb_monitor_msg->hw_rmmod_usbd){
		//--<3-1-0>--判断此消息是否有效
		if(usb_monitor_msg->hw_insmod_usbd){
			usb_monitor_msg->hw_insmod_usbd = 0;
			usb_monitor_msg->hw_rmmod_usbd = 0;

			goto drv_device_end;
		}

		//--<3-1-1>--卸载device
		if(msg_center_info->usb_hotplug_device_msg){
			__msg("rmmod usbd by hardware scan\n");
			rmmod_usbd_drv(msg_center_info, usb_monitor_sys, 0);
			set_usb_drv_status(msg_center_info, USB_DRV_IDLE);

			usb_monitor_msg->hw_rmmod_usbd = 0;
		}else{
			__wrn("ERR: do_usb_drv_device: hw_rmmod_usbd, device drv is not exist\n");
			usb_monitor_msg->hw_rmmod_usbd = 0;
		}

		//--<3-1-2>--驱动卸载成功就清空消息池
		goto drv_device_end;
	}

	//--<3-2>--usbd_suspend
	if(usb_monitor_msg->usbd_suspend){
		//--<3-2-1>--有usbd_suspend消息，但是没有usbd_reset消息，就卸载驱动
		if(usb_monitor_msg->usbd_reset == 0){
			//--<3-1-1>--卸载device
			__msg("rmmod usbd by usbd_suspend\n");
			rmmod_usbd_drv(msg_center_info, usb_monitor_sys, 0);
			set_usb_drv_status(msg_center_info, USB_DRV_IDLE);

			//--<3-2-2>--device模式下, 禁用device
			set_forbid_device_mode();

			//--<3-2-3>--驱动卸载成功就清空消息池
			goto drv_device_end;
		}
	}

	//--<3-3>--app_rmmod_usbd
	if(usb_monitor_msg->app_rmmod_usbd){
		//--<3-3-0>--判断此消息是否有效
		if(usb_monitor_msg->app_insmod_usbd){
			usb_monitor_msg->app_insmod_usbd = 0;
			usb_monitor_msg->app_rmmod_usbd = 0;

			goto drv_device_end;
		}

		//--<3-3-1>--卸载device
		if(msg_center_info->usb_hotplug_device_msg){
			__msg("rmmod usbd by app_rmmod_usbd\n");
			rmmod_usbd_drv(msg_center_info, usb_monitor_sys, 1);
			set_usb_drv_status(msg_center_info, USB_DRV_IDLE);

			usb_monitor_msg->app_rmmod_usbd = 0;
		}else{
			__wrn("ERR: do_usb_drv_device: app_rmmod_usbd, device drv is not exist\n");
			usb_monitor_msg->app_rmmod_usbd = 0;
		}

		//--<3-3-2>--device模式下, 禁用device
		set_forbid_device_mode();

		//--<3-3-3>--驱动卸载成功就清空消息池
		goto drv_device_end;
	}

	//--<3-4>--tv_insmod_usbh
	if(usb_monitor_msg->tv_insmod_usbh){
		//--<3-3-0>--判断此消息是否有效
		if(usb_monitor_msg->tv_rmmod_usbh){
			usb_monitor_msg->tv_insmod_usbh = 0;
			usb_monitor_msg->tv_rmmod_usbh = 0;

			goto drv_device_end;
		}

		//--<3-4-1>--卸载device
		if(msg_center_info->usb_hotplug_device_msg){
			rmmod_usbd_drv(msg_center_info, usb_monitor_sys, 1);
			set_usb_drv_status(msg_center_info, USB_DRV_IDLE);
		}else{
			__wrn("ERR: do_usb_drv_device: tv_insmod_usbh, device drv is not exist\n");
		}

		device_mode_insmod_host = 1;

		//--<3-4-2>--device模式下, 禁用device
		set_forbid_device_mode();

		//--<3-4-3>--驱动卸载成功就清空消息池
		goto drv_device_end;
	}

	//--<3-5>--app_insmod_usbh
	if(usb_monitor_msg->app_insmod_usbh){
		//--<3-3-0>--判断此消息是否有效
		if(usb_monitor_msg->app_rmmod_usbh){
			usb_monitor_msg->app_insmod_usbh = 0;
			usb_monitor_msg->app_rmmod_usbh = 0;

			goto drv_device_end;
		}

		//--<3-5-1>--卸载device
		if(msg_center_info->usb_hotplug_device_msg){
			__msg("rmmod usbd by app_insmod_usbh\n");
			rmmod_usbd_drv(msg_center_info, usb_monitor_sys, 1);
			set_usb_drv_status(msg_center_info, USB_DRV_IDLE);
		}else{
			__wrn("ERR: do_usb_drv_device: app_insmod_usbh, device drv is not exist\n");
		}

		device_mode_insmod_host = 1;

		//--<3-5-2>--device模式下, 禁用device
		set_forbid_device_mode();

		//--<3-5-3>--驱动卸载成功就清空消息池
		goto drv_device_end;
	}

	//--<3-6>--app_drv_null
	if(usb_monitor_msg->app_drv_null){
		//--<3-6-1>--先卸载驱动
		if(msg_center_info->usb_hotplug_device_msg){
			rmmod_usbd_drv(msg_center_info, usb_monitor_sys, 1);
			set_usb_drv_status(msg_center_info, USB_DRV_IDLE);
		}

		//--<3-6-2>--host模式下, 禁用host和device
		__wrn("set_forbid_host_mode...\n");
		set_forbid_host_mode();
		set_forbid_device_mode();

		usb_monitor_msg->app_drv_null = 0;

		//--<3-6-3>--驱动卸载成功就清空消息池
		goto drv_device_end;
	}

drv_device_end:
	//--<3>--清空消息池, 保留app_insmod_usbh, tv_insmod_usbh
{
	u8  msg_res1 = 0;
	u8  msg_res2 = 0;

	msg_res1 = usb_monitor_msg->tv_insmod_usbh;
	msg_res2 = usb_monitor_msg->app_insmod_usbh;
	eLIBs_memset(usb_monitor_msg, 0, sizeof(usb_monitor_msg_t));
	usb_monitor_msg->tv_insmod_usbh  = msg_res1;
	usb_monitor_msg->app_insmod_usbh = msg_res2;
}

	return X_OK;
}
 static s32 do_usb_drv_usb_cdc(usb_msg_center_info_t  *msg_center_info,
							   usb_drv_state_t	usb_drv)
 {
	 usb_monitor_msg_t	*usb_monitor_msg = &(msg_center_info_global->usb_monitor_msg);
	 usb_monitor_sys_t *usb_monitor_sys = msg_usb_monitor_sys;
 
	 //--<1>--check input
	 if (msg_center_info == NULL)
	 {
		 __wrn("ERR: do_usb_drv_device: input == NULL");
		 return X_FAIL;
	 }
 
	 //--<2>--清理禁用usb设备标志
	 __wrn("clear_forbid_host_mode...");
	 clear_forbid_host_mode();
 
	 //--<3>--处理消息
 
	 //--<3-3>--app_rmmod_usbd
	 if (usb_monitor_msg->app_rmmod_usb_cdc)
	 {
		 //--<3-3-0>--判断此消息是否有效
		 if (usb_monitor_msg->app_insmod_usb_cdc)
		 {
			 usb_monitor_msg->app_insmod_usb_cdc = 0;
			 usb_monitor_msg->app_rmmod_usb_cdc = 0;
			 goto drv_cdc_end;
		 }
 
		 //--<3-3-1>--卸载usb audio drv
		 if (msg_center_info->usb_cdc_hotplug_device_msg)
		 {
		 	//__log("%s %d %s\n", __FILE__, __LINE__, __func__);
			 __msg("rmmod usb audio by app_rmmod_usb_audio");
			 rmmod_usb_cdc_drv(msg_center_info, usb_monitor_sys, 1);
			 set_usb_drv_status(msg_center_info, USB_DRV_IDLE);
			 usb_monitor_msg->app_rmmod_usb_cdc = 0;
		 }
		 else
		 {
			 usb_monitor_msg->app_rmmod_usb_cdc = 0;
		 }
 
		 //--<3-3-3>--驱动卸载成功就清空消息池
		 goto drv_cdc_end;
	 }
 
	 //--<3-3>--hw_rmmod_usb_hid
	 if (usb_monitor_msg->hw_rmmod_usb_cdc)
	 {
		 //--<3-3-0>--判断此消息是否有效
		 if (usb_monitor_msg->hw_insmod_usb_cdc)
		 {
			 usb_monitor_msg->hw_insmod_usb_cdc = 0;
			 usb_monitor_msg->hw_rmmod_usb_cdc = 0;
			 goto drv_cdc_end;
		 }
 
		 //--<3-3-1>--卸载usb hid drv
		 if (msg_center_info->usb_cdc_hotplug_device_msg)
		 {
			 //__log("%s %d %s\n", __FILE__, __LINE__, __func__);
			 __msg("rmmod usb audio by hw_rmmod_usb_hid");
			 rmmod_usb_cdc_drv(msg_center_info, usb_monitor_sys, 0);
			 set_usb_drv_status(msg_center_info, USB_DRV_IDLE);
			 usb_monitor_msg->hw_rmmod_usb_cdc = 0;
		 }
		 else
		 {
			 usb_monitor_msg->hw_rmmod_usb_cdc = 0;
		 }
 
		 //--<3-3-3>--驱动卸载成功就清空消息池
		 goto drv_cdc_end;
	 }
 
	 //--<3-6>--app_drv_null
	 if (usb_monitor_msg->app_drv_null)
	 {
		 //--<3-6-1>--先卸载驱动
		 if (msg_center_info->usb_hotplug_device_msg)
		 {
			 //__log("%s %d %s\n", __FILE__, __LINE__, __func__);
			 rmmod_usb_cdc_drv(msg_center_info, usb_monitor_sys, 1);
			 set_usb_drv_status(msg_center_info, USB_DRV_IDLE);
		 }
 
		 //--<3-6-2>--host模式下, 禁用host和device
		 __wrn("set_forbid_host_mode...");
		 set_forbid_host_mode();
		 set_forbid_device_mode();
		 usb_monitor_msg->app_drv_null = 0;
		 //--<3-6-3>--驱动卸载成功就清空消息池
		 goto drv_cdc_end;
	 }
 
 drv_cdc_end:
	 //--<3>--清空消息池, 保留app_insmod_usbh, tv_insmod_usbh
	 {
		 u8  msg_res1 = 0;
		 u8  msg_res2 = 0;
		 msg_res1 = usb_monitor_msg->tv_insmod_usbh;
		 msg_res2 = usb_monitor_msg->app_insmod_usbh;
		 eLIBs_memset(usb_monitor_msg, 0, sizeof(usb_monitor_msg_t));
		 usb_monitor_msg->tv_insmod_usbh  = msg_res1;
		 usb_monitor_msg->app_insmod_usbh = msg_res2;
	 }
	 return X_OK;
 }

 /*
 ********************************************************************************
 *					   do_usb_drv_usb_hid
 * Description:
 *	  usb_drv= device时，处理接收到的消息和向其他模块发送消息。
 * Arguments:
 *	  msg_center_info  :   input.  msg_center模块的所有信息
 *	  usb_drv		   :   input.  当前usb驱动的状态
 * Return value:
 *	  x_ok	 :	 success
 *	  x_fail :	 fail
 * note:
 *
 *********************************************************************************
 */
 static s32 do_usb_drv_usb_hid(usb_msg_center_info_t  *msg_center_info,
							   usb_drv_state_t	usb_drv)
 {
	 usb_monitor_msg_t	*usb_monitor_msg = &(msg_center_info_global->usb_monitor_msg);
	 usb_monitor_sys_t *usb_monitor_sys = msg_usb_monitor_sys;
 
	 //--<1>--check input
	 if (msg_center_info == NULL)
	 {
		 __wrn("ERR: do_usb_drv_device: input == NULL");
		 return X_FAIL;
	 }
 
	 //--<2>--清理禁用usb设备标志
	 __wrn("clear_forbid_host_mode...");
	 clear_forbid_host_mode();
 
	 //--<3>--处理消息
 
	 //--<3-3>--app_rmmod_usbd
	 if (usb_monitor_msg->app_rmmod_usb_hid)
	 {
		 //--<3-3-0>--判断此消息是否有效
		 if (usb_monitor_msg->app_insmod_usb_hid)
		 {
			 usb_monitor_msg->app_insmod_usb_hid = 0;
			 usb_monitor_msg->app_rmmod_usb_hid = 0;
			 goto drv_hid_end;
		 }
 
		 //--<3-3-1>--卸载usb audio drv
		 if (msg_center_info->usb_hid_hotplug_device_msg)
		 {
			 __msg("rmmod usb audio by app_rmmod_usb_audio");
			 rmmod_usb_hid_drv(msg_center_info, usb_monitor_sys, 1);
			 set_usb_drv_status(msg_center_info, USB_DRV_IDLE);
			 usb_monitor_msg->app_rmmod_usb_hid = 0;
		 }
		 else
		 {
			 usb_monitor_msg->app_rmmod_usb_hid = 0;
		 }
 
		 //--<3-3-3>--驱动卸载成功就清空消息池
		 goto drv_hid_end;
	 }
 
	 //--<3-3>--hw_rmmod_usb_hid
	 if (usb_monitor_msg->hw_rmmod_usb_hid)
	 {
		 //--<3-3-0>--判断此消息是否有效
		 if (usb_monitor_msg->hw_insmod_usb_hid)
		 {
			 usb_monitor_msg->hw_insmod_usb_hid = 0;
			 usb_monitor_msg->hw_rmmod_usb_hid = 0;
			 goto drv_hid_end;
		 }
 
		 //--<3-3-1>--卸载usb hid drv
		 if (msg_center_info->usb_hid_hotplug_device_msg)
		 {
			 __msg("rmmod usb audio by hw_rmmod_usb_hid");
			 rmmod_usb_hid_drv(msg_center_info, usb_monitor_sys, 0);
			 set_usb_drv_status(msg_center_info, USB_DRV_IDLE);
			 usb_monitor_msg->hw_rmmod_usb_hid = 0;
		 }
		 else
		 {
			 usb_monitor_msg->hw_rmmod_usb_hid = 0;
		 }
 
		 //--<3-3-3>--驱动卸载成功就清空消息池
		 goto drv_hid_end;
	 }
 
	 //--<3-6>--app_drv_null
	 if (usb_monitor_msg->app_drv_null)
	 {
		 //--<3-6-1>--先卸载驱动
		 if (msg_center_info->usb_hotplug_device_msg)
		 {
			 rmmod_usb_hid_drv(msg_center_info, usb_monitor_sys, 1);
			 set_usb_drv_status(msg_center_info, USB_DRV_IDLE);
		 }
 
		 //--<3-6-2>--host模式下, 禁用host和device
		 __wrn("set_forbid_host_mode...");
		 set_forbid_host_mode();
		 set_forbid_device_mode();
		 usb_monitor_msg->app_drv_null = 0;
		 //--<3-6-3>--驱动卸载成功就清空消息池
		 goto drv_hid_end;
	 }
 
 drv_hid_end:
	 //--<3>--清空消息池, 保留app_insmod_usbh, tv_insmod_usbh
	 {
		 u8  msg_res1 = 0;
		 u8  msg_res2 = 0;
		 msg_res1 = usb_monitor_msg->tv_insmod_usbh;
		 msg_res2 = usb_monitor_msg->app_insmod_usbh;
		 eLIBs_memset(usb_monitor_msg, 0, sizeof(usb_monitor_msg_t));
		 usb_monitor_msg->tv_insmod_usbh  = msg_res1;
		 usb_monitor_msg->app_insmod_usbh = msg_res2;
	 }
	 return X_OK;
 }

/*
********************************************************************************
*                     do_usb_drv_usb_audio
* Description:
*    usb_drv= device时，处理接收到的消息和向其他模块发送消息。
* Arguments:
*    msg_center_info  :   input.  msg_center模块的所有信息
*    usb_drv		  :	  input.  当前usb驱动的状态
* Return value:
*    x_ok	:   success
*    x_fail	:   fail
* note:
*
*********************************************************************************
*/
static s32 do_usb_drv_usb_audio(usb_msg_center_info_t  *msg_center_info,
							 usb_drv_state_t  usb_drv)
{
	usb_monitor_msg_t  *usb_monitor_msg = &(msg_center_info_global->usb_monitor_msg);
	usb_monitor_sys_t *usb_monitor_sys = msg_usb_monitor_sys;

	//--<1>--check input
	if(msg_center_info == NULL){
		__wrn("ERR: do_usb_drv_device: input == NULL\n");
		return X_FAIL;
	}

	//--<2>--清理禁用usb设备标志
	__wrn("clear_forbid_host_mode...\n");
	clear_forbid_host_mode();

	//--<3>--处理消息

	//--<3-3>--app_rmmod_usbd
	if(usb_monitor_msg->app_rmmod_usb_audio){
		//--<3-3-0>--判断此消息是否有效
		if(usb_monitor_msg->app_insmod_usb_audio){
			usb_monitor_msg->app_insmod_usb_audio = 0;
			usb_monitor_msg->app_rmmod_usb_audio = 0;

			goto drv_audio_end;
		}

		//--<3-3-1>--卸载usb audio drv
		if(msg_center_info->usb_audio_hotplug_device_msg){
			__msg("rmmod usb audio by app_rmmod_usb_audio\n");
			rmmod_usb_audio_drv(msg_center_info, usb_monitor_sys, 1);
			set_usb_drv_status(msg_center_info, USB_DRV_IDLE);

			usb_monitor_msg->app_rmmod_usb_audio = 0;
		}else{
			usb_monitor_msg->app_rmmod_usb_audio = 0;
		}

		//--<3-3-3>--驱动卸载成功就清空消息池
		goto drv_audio_end;
	}

	//--<3-3>--hw_rmmod_usb_audio
	if(usb_monitor_msg->hw_rmmod_usb_audio){
		//--<3-3-0>--判断此消息是否有效
		if(usb_monitor_msg->hw_insmod_usb_audio){
			usb_monitor_msg->hw_insmod_usb_audio = 0;
			usb_monitor_msg->hw_rmmod_usb_audio = 0;

			goto drv_audio_end;
		}

		//--<3-3-1>--卸载usb audio drv
		if(msg_center_info->usb_audio_hotplug_device_msg){
			__msg("rmmod usb audio by hw_rmmod_usb_audio\n");
			rmmod_usb_audio_drv(msg_center_info, usb_monitor_sys, 0);
			set_usb_drv_status(msg_center_info, USB_DRV_IDLE);

			usb_monitor_msg->hw_rmmod_usb_audio = 0;
		}else{
			usb_monitor_msg->hw_rmmod_usb_audio = 0;
		}

		//--<3-3-3>--驱动卸载成功就清空消息池
		goto drv_audio_end;
	}

	//--<3-6>--app_drv_null
	if(usb_monitor_msg->app_drv_null){
		//--<3-6-1>--先卸载驱动
		if(msg_center_info->usb_hotplug_device_msg){
			rmmod_usb_audio_drv(msg_center_info, usb_monitor_sys, 1);
			set_usb_drv_status(msg_center_info, USB_DRV_IDLE);
		}

		//--<3-6-2>--host模式下, 禁用host和device
		__wrn("set_forbid_host_mode...\n");
		set_forbid_host_mode();
		set_forbid_device_mode();

		usb_monitor_msg->app_drv_null = 0;

		//--<3-6-3>--驱动卸载成功就清空消息池
		goto drv_audio_end;
	}

drv_audio_end:
	//--<3>--清空消息池, 保留app_insmod_usbh, tv_insmod_usbh
{
	u8  msg_res1 = 0;
	u8  msg_res2 = 0;

	msg_res1 = usb_monitor_msg->tv_insmod_usbh;
	msg_res2 = usb_monitor_msg->app_insmod_usbh;
	eLIBs_memset(usb_monitor_msg, 0, sizeof(usb_monitor_msg_t));
	usb_monitor_msg->tv_insmod_usbh  = msg_res1;
	usb_monitor_msg->app_insmod_usbh = msg_res2;
}

	return X_OK;
}

u32 UsbMon_IsAllowAppInsmodUsbAudio(void)
{

	//查询hw scan是否允许加载usb audio
	if(X_FALSE == hw_scan_is_allow_app_insmod_usb_audio())
	{
		return X_FALSE;
	}

	{
		usb_drv_state_t drv_sta;

		drv_sta = get_usb_drv_status();
		if(USB_DEVICE_DRV == drv_sta)
		{
			return X_FALSE;
		}
	}

	return X_TRUE;
}


/*
********************************************************************************
*                     usb_msg_center
* Description:
*    usb_monitor消息处理
* Arguments:
*    msg_center_info  :   input.  msg_center模块的所有信息
* Return value:
*    void
* note:
*
*********************************************************************************
*/
void usb_msg_center(usb_msg_center_info_t  *msg_center_info)
{
	usb_drv_state_t  usb_drv_state = USB_DRV_IDLE;
	usb_board_info_t *board_info = NULL;
	board_usb_port_t *usb_port = NULL;

	//--<1>--check input
	if(msg_center_info == NULL){
		__wrn("ERR: usb_msg_center: input == NULL\n");
		return ;
	}

	//--<2>--get usb_monitor msg
	get_usb_monitor_msg(msg_center_info);

#if(USB_MONITOR_DEBUG_LEVEL != 0)
	//usb_print_msg(&(msg_center_info->usb_monitor_msg));
#endif

	//跳出消息中心的标志被置起，就退出
	if(msg_center_info->is_skip){
		USB_DMSG_2("INFO: usb_monitor: msg_center skip\n");
		return ;
	}

	//--<3>--获得当前usb驱动信息
	usb_drv_state = get_usb_drv_status();

	//USB_DMSG_1("usb_msg_center: usb_drv_state = %d\n", usb_drv_state);

	//--<4>--根据当前usb驱动信息，处理收到的消息
	switch(usb_drv_state){
		case  USB_DRV_IDLE:
			do_usb_drv_idle(msg_center_info, usb_drv_state);
		break;

		case  USB_HOST_DRV:
			do_usb_drv_host(msg_center_info, usb_drv_state);
		break;

		case  USB_DEVICE_DRV:
			do_usb_drv_device(msg_center_info, usb_drv_state);
		break;

		case  USB_AUDIO_DRV:
			do_usb_drv_usb_audio(msg_center_info, usb_drv_state);
		break;
        case  USB_HID_DRV:
            do_usb_drv_usb_hid(msg_center_info, usb_drv_state);
            break;
		case  USB_CDC_DRV:
			do_usb_drv_usb_cdc(msg_center_info, usb_drv_state);
			break;

		default:
			__wrn("ERR: usb_msg_center: unkown usb_drv_state(0x%x)", usb_drv_state);
			//--<4-1>--恢复默认设置
			set_usb_drv_status(msg_center_info, USB_DRV_IDLE);
			eLIBs_memset(msg_center_info, 0, sizeof(usb_msg_center_info_t));
	}

	//USB_DMSG_1("usb_msg_center2: usb_drv_state = %d, forbid_wakeup_detect=%d\n", get_usb_drv_status(), forbid_wakeup_detect);

	//时钟被开启后的第一次检测中,如果没有驱动被加载就开始dpdm检测
	//这里会影响usbd的加载, 因为拔线后由suspend卸载驱动, 此时会进入禁用device模式
	//下次插线USB得到唤醒后, 仍然进不了device。
	//检测到可以sleep后,不立即进入sleep,而是在下一个timer里进入sleep
	//如果是分时检测就不进休眠，因为在检测Host时，进
	board_info = &(hw_usb_monitor_sys->board_info);
	usb_port	= &(board_info->usb_port.port[usb_mon_port_no]);

	//modify by bayden. 无pin检测情况下如果进入sleep，则会无法检测到host。
	if(usb_port->detect_type != USB_DETECT_TYPE_BALD&&usb_port->detect_type != USB_DETECT_TYPE_SWITCH_DPDM){

		if(get_usb_drv_status() == USB_DRV_IDLE && !forbid_wakeup_detect && !(msg_center_info->is_drv_insmod)){
			if(wakeup_detect_delay < 3){
				wakeup_detect_delay++;
			}else{
				msg_center_info->start_wakeup_detect = 1;
				wakeup_detect_delay = 0;
				USB_DMSG_1("usb monitor enter sleep\n");
			}
		}
	}


	//USB_DMSG_2("usb_msg_center3: wakeup_detect_delay=%d, start_wakeup_detect = %d\n",
	//			wakeup_detect_delay, msg_center_info->start_wakeup_detect);

	return ;
}

/*
********************************************************************************
*                     usb_msg_center_init
* Description:
*    根据方案信息初始化USB消息管理模块
* Arguments:
*    msg_center_info :  input.  msg_center总的数据结构
*    usb_monitor_sys :  input.  usb_monitor用到的系统资源
* Return value:
*    void
* note:
*
*********************************************************************************
*/
s32 usb_msg_center_init(usb_msg_center_info_t  *msg_center_info, usb_monitor_sys_t *usb_monitor_sys)
{
	//--<0>--check input
	if(msg_center_info == NULL || usb_monitor_sys == NULL){
		__wrn("ERR: usb_msg_center_init: input == NULL\n");
		return X_FAIL;
	}

	//--<1>--init
	msg_center_info_global = msg_center_info;
	msg_usb_monitor_sys = usb_monitor_sys;
	usb_msg_center_msg = 0;
	wakeup_detect_delay = 0;
	Flag_pwm_mode = 0;

	return X_OK;
}

/*
********************************************************************************
*                     usb_msg_center_exit
* Description:
*    根据方案信息初始化USB消息管理模块
* Arguments:
*    msg_center_info :  input.  msg_center总的数据结构
*    usb_monitor_sys :  input.  usb_monitor用到的系统资源
* Return value:
*    void
* note:
*
*********************************************************************************
*/
s32 usb_msg_center_exit(usb_msg_center_info_t  *msg_center_info, usb_monitor_sys_t *usb_monitor_sys)
{
	//--<0>--check input
	if(msg_center_info == NULL || usb_monitor_sys == NULL){
		__wrn("ERR: usb_msg_center_exit: input == NULL\n");
		return X_FAIL;
	}

	//--<1>--free
	msg_center_info_global = NULL;
	msg_usb_monitor_sys = NULL;
	Flag_pwm_mode = 0;

	return X_OK;
}

/*
*******************************************************************************
*                     insmod_host_driver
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
void insmod_host_driver(__u32 usbc_no, __u32 app_mode)
{
	if(Flag_pwm_mode == 0){
		esPWM_RequestPwmMode(SYS_PWM_MODE_USBH);
		Flag_pwm_mode++;
	}

	__inf("\n\ninsmod usb_host%d.drv %s\n\n", usbc_no, (app_mode ? "app" : "usb hardware"));

	if(usbc_no == 1){
		esKSRV_SendMsg(KMSG_USR_SYSTEM_USBH1_PLUGIN, KMSG_PRIO_HIGH);
		esDEV_Plugin("\\drv\\usb_host1.drv", 1, NULL, 0);
	}else if(usbc_no == 2){
		esKSRV_SendMsg(KMSG_USR_SYSTEM_USBH2_PLUGIN, KMSG_PRIO_HIGH);
		esDEV_Plugin("\\drv\\usb_host2.drv", 2, NULL, 0);
	}

	return ;
}

/*
*******************************************************************************
*                     rmmod_host_driver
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

void rmmod_host_driver(__u32 usbc_no, __u32 app_mode)
{
	__inf("\n\nrmmod usb_host%d.drv %s\n\n", usbc_no, (app_mode ? "app" : "usb hardware"));

	if(usbc_no == 1){
		esKSRV_SendMsg(KMSG_USR_SYSTEM_USBH1_PLUGOUT, KMSG_PRIO_HIGH);
		esDEV_Plugout("\\drv\\usb_host1.drv", 0);
	}else if(usbc_no == 2){
		esKSRV_SendMsg(KMSG_USR_SYSTEM_USBH2_PLUGOUT, KMSG_PRIO_HIGH);
		esDEV_Plugout("\\drv\\usb_host2.drv", 0);
	}

	Flag_pwm_mode--;
	if(Flag_pwm_mode == 0){
		esPWM_ReleasePwmMode(SYS_PWM_MODE_USBH);
	}

	return;
}




