/*
********************************************************************************************************************
*                                                 usb_monitor
*
*				                 (c) Copyright 2006-2010, All winners Co,Ld.
*							                  All Rights Reserved
*
* File Name 	: usb_hw_scan.c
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

#include    "usb_msg_center.h"
#include    "usb_hw_scan.h"
#include    "usb_hw_scan_private.h"
#include    "monitor_i.h"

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
usb_hw_scan_info_t  *hw_scan_info_global = NULL;
usb_monitor_sys_t   *hw_usb_monitor_sys = NULL;
u8 usb_cattle = 0; //usb 火牛
u32 forbid_wakeup_detect = 0;   //禁止usb唤醒
u32 UsbMon_bsp_hdle0 		= NULL;
u32 vbus_state_old = 0;
u32 id_state_old = 0;

extern u32 usb_mon_port_no;

static u32 peripheral_connect = 0;  /* flag. 外设连接标志               */
static u32 host_scan_delay = 0;     /* USB host加载延时  */
static u32 host_delay = 0;			/* USB host延时标志*/
static u32 host_delay_flag = 0;		/* USB host延时标志*/

u32 host_trying = 0;         /* flag. USB host正在尝试识别外设   */
u32 device_trying = 0;       /* flag. device正在尝试连接电脑     */

static u32 HW_INSMOD_USBD_DELAY = 3;
static u32 HW_INSMOD_HOST_DELAY = 3;
static u32 HW_INSMOD_HOST_SCAN_DELAY = 3;



//根据不同板型选择不同的do_usb_state
void (*__usb_hw_scan) (usb_hw_scan_info_t *);

extern usb_monitor_info_t  *usb_monitor_info_global;
extern u8   is_stop_usb_monitor;

/*
*******************************************************************************
*                     hcd_port_power_supply_by_pio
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
static s32 __switch_dpdm(usb_hw_scan_info_t *hw_scan_info, u32 is_on)
{
	s32 Ret = 0;
	__hdle pin_hdle = (__hdle)hw_scan_info->hw_scan_sys.switch_dpdm_pin_hdle;
	__u32 pin_value = 0;    /* pin 值 */

	USB_DMSG_1("__switch_dpdm, %d\n", is_on);

	if(!pin_hdle)
	{
		return EPDK_FAIL;
	}

	pin_value = (is_on == 0 ? 0 : 1);
	Ret = esPINS_WritePinData(pin_hdle, pin_value, 0);
	if(Ret != EPDK_OK){
		__wrn("ERR: power esPINS_PioPinsDataOps failed\n");
		return EPDK_FAIL;
	}

	return EPDK_OK;
}

s32 hw_scan_switch_dpdm(u32 is_on)
{
	s32 ret;

	ret = __switch_dpdm(hw_scan_info_global, is_on);

	return ret;
}

/*
*******************************************************************************
*                     set_forbid_host_mode
*
* Description:
*    设置禁用host
* Parameters:
*    无
* Return value:
*    无
* note:
*
*******************************************************************************
*/
void set_forbid_host_mode(void)
{
	s32 cpu_sr = 0;

	ENTER_CRITICAL(cpu_sr);
	hw_scan_info_global->forbid_host_mode = 1;
	EXIT_CRITICAL(cpu_sr);

	USB_DMSG_1("USB_MONITOR: set_forbid_host_mode\n");

	return;
}

/*
*******************************************************************************
*                     clear_forbid_host_mode
*
* Description:
*    取消禁用host
* Parameters:
*    无
* Return value:
*    无
* note:
*
*******************************************************************************
*/
void clear_forbid_host_mode(void)
{
	s32 cpu_sr = 0;

	ENTER_CRITICAL(cpu_sr);
	hw_scan_info_global->forbid_host_mode = 0;
	EXIT_CRITICAL(cpu_sr);

	USB_DMSG_1("USB_MONITOR: clear_forbid_host_mode\n");

	return;
}

/*
*******************************************************************************
*                     set_forbid_device_mode
*
* Description:
*    设置禁用device
* Parameters:
*    无
* Return value:
*    无
* note:
*
*******************************************************************************
*/
void set_forbid_device_mode_ex(void)
{
	s32 cpu_sr = 0;

	ENTER_CRITICAL(cpu_sr);
	hw_scan_info_global->forbid_device_mode = 1;
	EXIT_CRITICAL(cpu_sr);

	USB_DMSG_1("USB_MONITOR: set_forbid_device_mode\n");

	return;
}

/*
*******************************************************************************
*                     clear_forbid_device_mode
*
* Description:
*    取消禁用device
* Parameters:
*    无
* Return value:
*    无
* note:
*
*******************************************************************************
*/
void clear_forbid_device_mode_ex(void)
{
	s32 cpu_sr = 0;

	ENTER_CRITICAL(cpu_sr);
	hw_scan_info_global->forbid_device_mode = 0;
	EXIT_CRITICAL(cpu_sr);

	USB_DMSG_1("USB_MONITOR: clear_forbid_device_mode\n");

	return;
}

/*
*******************************************************************************
*                     is_forbid_device_mode
*
* Description:
*    查询device是否被禁用
* Parameters:
*    void
* Return value:
*    X_TRUE	  :  TRUE
*    X_FALSE  :  FALSE
* note:
*
*******************************************************************************
*/
static s32 is_forbid_device_mode(void)
{
	if(hw_scan_info_global->forbid_device_mode == 1){
		return X_TRUE;
	}else{
		return X_FALSE;
	}
}

/*
*******************************************************************************
*                     is_forbid_host_mode
*
* Description:
*    查询host是否被禁用
* Parameters:
*    void
* Return value:
*    X_TRUE	  :  TRUE
*    X_FALSE  :  FALSE
* note:
*
*******************************************************************************
*/
static s32 is_forbid_host_mode(void)
{
	if(hw_scan_info_global->forbid_host_mode == 1){
		return X_TRUE;
	}else{
		return X_FALSE;
	}
}

static void hw_insmod_host(void)
{
	set_usb_msg_center_msg(USB_MSG_CENTER_HW_INSMOD_USBH);
}

static void hw_rmmod_host(void)
{
	set_usb_msg_center_msg(USB_MSG_CENTER_HW_RMMOD_USBH);
}

static void hw_insmod_device(void)
{
    __s32 ret = 0;
    __s32 usbd_func = 0;
    ret = esCFG_GetKeyValue("usb_para", "usbd_func", &usbd_func, 1);
    if (ret < 0 || usbd_func == 0)
    {
		set_usb_msg_center_msg(USB_MSG_CENTER_HW_INSMOD_USBD);
    }
    else if (usbd_func == 1)
    {
        set_usb_msg_center_msg(USB_MSG_CENTER_HW_INSMOD_USB_HID);
    }
	else if (usbd_func == 2)
    {
        set_usb_msg_center_msg(USB_MSG_CENTER_HW_INSMOD_USB_CDC);
    }
}

static void hw_rmmod_device(void)
{
	set_usb_msg_center_msg(USB_MSG_CENTER_HW_RMMOD_USBD);
}

static void hw_rmmod_usb_audio_device(void)
{
	set_usb_msg_center_msg(USB_MSG_CENTER_HW_RMMOD_USB_AUDIO);
}
static void hw_rmmod_usb_hid_device(void)
{
    set_usb_msg_center_msg(USB_MSG_CENTER_HW_RMMOD_USB_HID);
}
static void hw_rmmod_usb_cdc_device(void)
{
    set_usb_msg_center_msg(USB_MSG_CENTER_HW_RMMOD_USB_CDC);
}


/*
*********************************************************************
*                     invalid_do_usb_state
* Description:
*    不做任何处理，主要是为了防止monitor跑飞
* Parameters:
*    usb_monitor_ctrl： USB MONITOER 的所有信息
* Return value:
*    无
* Note:
*********************************************************************
*/
static void  invalid_usb_hw_scan(usb_hw_scan_info_t *hw_scan_info)
{
	__err("ERR: unkown board, usb_monitor can't work!\n");
}

/* 不进行usb hardware scan */
static void  null_hw_scan(usb_hw_scan_info_t *hw_scan_info)
{
	//__inf("ERR: unkown board, usb_monitor can't work!\n");
}

/*
*********************************************************************
*                     PIODataIn_debounce
*
* Description:
* 	过滤PIO的毛刺
* 	取10次，如果10次相同，则认为无抖动，取任意一次的值返回
* 	如果10次有一次不相同，则本次读取无效
*
* Arguments:
*    phdle  :  input.
*    value  :  output.  读回来的PIO的值
*
* Returns:
*    返回是否有变化
*
* note:
*    无
*
*********************************************************************
*/
static __u32 PIODataIn_debounce(__hdle phdle, __u32 *value, __u32 mask)
{
	__u32 retry  = 0;
	__u32 time   = 10;
	__u32 temp1  = 0;
	__u32 cnt    = 0;
	__u32 change = 0;	/* 是否有抖动? */

	/* 取 10 次PIO的状态，如果10次的值都一样，说明本次读操作有效，
	   否则，认为本次读操作失败。
	*/
	if(phdle){
		retry = time;
		while(retry--){
			temp1 = esPINS_ReadPinData(phdle, 0);
			if(temp1){
				cnt++;
			}
		}

		/* 10 次都为0，或者都为1 */
		if((cnt == time)||(cnt == 0)){
			change = 0;
		}
		else{
			change = 1;
		}
	}else{
		change = 1;
	}

	if(!change){
		*value = temp1;
	}

	USB_DMSG_1("phdle = %x, cnt = %x, change= %d, temp1 = %x\n", phdle, cnt, change, temp1);

	return change;
}

/*
*********************************************************************
*                     is_A_or_B_device
*
* Description:
*    判断USB处于host模式还是device模式
* Arguments:
*    void
* Returns:
*    USB_DEVICE_MODE: 设备
*    USB_HOST_MODE:   主机
* note:
*    无
*
*********************************************************************
*/
static int is_A_or_B_device(void)
{
	usb_board_info_t  *board_info 	= &(hw_usb_monitor_sys->board_info);
	usb_hw_scan_sys_t *hw_scan_sys 	= &(hw_scan_info_global->hw_scan_sys);
	usb_id_estate_t id = USB_DEVICE_MODE;  //默认为device
	u32 temp = 0;
	board_usb_port_t *usb_port = NULL;

	usb_port = &(board_info->usb_port.port[usb_mon_port_no]);

	USB_DMSG_3("old_id_state = %d\n",hw_scan_sys->old_id_state);

	/* 如果PIO无毛刺就取本次读取的值，否则使用旧值 */
	if((usb_port->detect_type == USB_DETECT_TYPE_VBUS_ID)||(usb_port->detect_type == USB_DETECT_TYPE_ID_DP_DM)){
		if(hw_scan_sys->usb_id_pin_hdle){
			if(PIODataIn_debounce(hw_scan_sys->usb_id_pin_hdle, &temp, (1 << usb_port->id.gpio_set.port_num)) == 0){
				if(temp){
					id = USB_DEVICE_MODE;  //device
				}else{
					id = USB_HOST_MODE;    //host
				}

				hw_scan_sys->old_id_state = id;
			}else{ /* debounce失败就取旧值 */
				id = hw_scan_sys->old_id_state;
			}
		}
	}

	USB_DMSG_3("id = %d, old_id_state = %d\n", id, hw_scan_sys->old_id_state);

	return id;
}

/*
*********************************************************************
*                     is_vbus_valid
*
* Description:
*    判断vbus是否有效
* Arguments:
*    void
* Returns:
*    USB_VBUS_VALID   :   vbus有效
*    USB_VBUS_INVALID :   vbus无效
* note:
*    无
*
*********************************************************************
*/

static int __is_vbus_valid(void)
{
	usb_board_info_t  *board_info 	= &(hw_usb_monitor_sys->board_info);
	usb_hw_scan_sys_t *hw_scan_sys 	= &(hw_scan_info_global->hw_scan_sys);
	vbus_estate_t vbus = USB_VBUS_VALID;  //默认为vbus valid
	u32 temp = 0;
	board_usb_port_t *usb_port = NULL;

	USB_DMSG_3("old_detvbus_state = %d\n",hw_scan_sys->old_detvbus_state);

	usb_port = &(board_info->usb_port.port[usb_mon_port_no]);

	hw_scan_sys->last_detvbus_state = hw_scan_sys->old_detvbus_state;

	if(hw_scan_sys->usb_vbus_pin_hdle)
	{
		if(PIODataIn_debounce(hw_scan_sys->usb_vbus_pin_hdle, &temp, (1 << usb_port->det_vbus.gpio_set.port_num)) == 0)
		{
			if(temp)
			{
				vbus = USB_VBUS_VALID;
			}
			else
			{
				vbus = USB_VBUS_INVALID;
			}

			hw_scan_sys->old_detvbus_state = vbus;
		}else{
			vbus = hw_scan_sys->old_detvbus_state;
		}
	}
	else
	{
		USB_DMSG_3("hw_scan_sys->usb_vbus_pin_hdle = NULL\n");
	}

//	USB_DMSG_3("vbus = %d, old_detvbus_state = %d\n", vbus, hw_scan_sys->old_detvbus_state);

	return vbus;
}

/*
*******************************************************************************
*                     get_dp_dm_status
*
* Description:
*    判断dp，dm的状态
* Parameters:
*    无
* Return value:
*    返回dp，dm的值
* note:
*    bit7: dp,   bit6: dm
*******************************************************************************
*/
u32  __get_dp_dm_status(void)
{
	u32 ret = 0;
	s32 cpu_sr = 0;

	ENTER_CRITICAL(cpu_sr);
	USBC_ForceVbusValid(UsbMon_bsp_hdle0, USBC_VBUS_TYPE_LOW);
	EXIT_CRITICAL(cpu_sr);

	esKRNL_TimeDly(1); //一般10个for循环

	ENTER_CRITICAL(cpu_sr);
	ret = USBC_GetStatus_DpDm(UsbMon_bsp_hdle0);
	USBC_ForceVbusValid(UsbMon_bsp_hdle0, USBC_VBUS_TYPE_DISABLE);
	EXIT_CRITICAL(cpu_sr);

	return ret;
}

/*
*******************************************************************************
*                     get_dp_dm_status_normal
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
static u32 get_dp_dm_status_normal(void)
{
	u32 ret = 0;
	u32 ret0 = 0;
	u32 ret1 = 0;
	u32 ret2 = 0;
	s32 cpu_sr = 0;
	__u32 i;

	ENTER_CRITICAL(cpu_sr);
	ret0 = USBC_GetStatus_DpDm(UsbMon_bsp_hdle0);
	for(i=0; i<1000; i++);
	ret1 = USBC_GetStatus_DpDm(UsbMon_bsp_hdle0);
	for(i=0; i<1000; i++);
	ret2 = USBC_GetStatus_DpDm(UsbMon_bsp_hdle0);
	for(i=0; i<1000; i++);

	//连续读3次是为了避开电平的瞬间变化
	//解决无pin检测下usb连接时拷贝卡数据断开的问题, modify by Bayden 12.02.03
	if((ret0 == ret1) && (ret0 == ret2)){
		ret = ret0;
		if(0x3 == ret && get_usb_drv_status() == USB_DEVICE_DRV)
		{
			__wrn("dpdm=0x11, usb disconnect...\n");
		}
	}else if(get_usb_drv_status() == USB_DEVICE_DRV){
		if(ret2 != 0x3){
			ret = ret2;
			__wrn("ERR: dp/dm status is continuous(0x11)\n");
		}else{
			ret = 0x2;
		}
	}else{
		ret = ret2;
	}
	EXIT_CRITICAL(cpu_sr);

	return ret;
}

/*
*******************************************************************************
*                     get_dp_dm_status
*
* Description:
*    判断dp，dm的状态
* Parameters:
*    无
* Return value:
*    返回dp，dm的值
* note:
*    bit7: dp,   bit6: dm
*******************************************************************************
*/
static u32  get_dp_dm_status(void)
{
	return get_dp_dm_status_normal();
}

/*
*******************************************************************************
*                     usb_wakeup_change_detect_enable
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
static void usb_wakeup_change_detect_enable(void)
{
	s32  cpu_sr = 0;

	ENTER_CRITICAL(cpu_sr);
	USBC_EnableWakeIrq(UsbMon_bsp_hdle0);
	USBC_EnableVbusChange(UsbMon_bsp_hdle0);
	USBC_EnableIdChange(UsbMon_bsp_hdle0);
	USBC_EnableDpDmChange(UsbMon_bsp_hdle0);
	EXIT_CRITICAL(cpu_sr);
}

/*
*******************************************************************************
*                     usb_wakeup_change_detect_disable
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
static void usb_wakeup_change_detect_disable(void)
{
	s32  cpu_sr = 0;

	ENTER_CRITICAL(cpu_sr);
	USBC_DisableWakeIrq(UsbMon_bsp_hdle0);
	USBC_DisableVbusChange(UsbMon_bsp_hdle0);
	USBC_DisableIdChange(UsbMon_bsp_hdle0);
	USBC_DisableDpDmChange(UsbMon_bsp_hdle0);
	EXIT_CRITICAL(cpu_sr);
}

/*
*******************************************************************************
*                     usb_wakeup_detect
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
u32 usb_wakeup_detect(void)
{
	usb_board_info_t  *board_info 	= &(hw_usb_monitor_sys->board_info);
	usb_hw_scan_sys_t *hw_scan_sys 	= &(hw_scan_info_global->hw_scan_sys);
	board_usb_port_t *usb_port = NULL;
	u32 temp = 0;
	u32 vbus = 0, id = 0, dpdm = 0;
	s32 cpu_sr = 0;

	ENTER_CRITICAL(cpu_sr);
	//vbus 	= USBC_IsVbusChange(UsbMon_bsp_hdle0);
	//id 	= USBC_IsIdChange(UsbMon_bsp_hdle0);
	dpdm 	= USBC_IsDpDmChange(UsbMon_bsp_hdle0);
	EXIT_CRITICAL(cpu_sr);

	/* 如果这次的vbus/id和上次不一样，则说明有变化 */
	usb_port = &(board_info->usb_port.port[usb_mon_port_no]);
	if(usb_port->detect_type == USB_DETECT_TYPE_VBUS_ID){
		if(hw_scan_sys->usb_vbus_pin_hdle){
			temp = esPINS_ReadPinData(hw_scan_sys->usb_vbus_pin_hdle, 0);
			if(temp == vbus_state_old){
				vbus = 0;
			}else{
				vbus = 1;
			}

			vbus_state_old = temp;
		}else{ /* 没有vbus pin,则认为vbus一直有变化 */
			vbus = 1;
		}

		if(hw_scan_sys->usb_id_pin_hdle){
			temp = esPINS_ReadPinData(hw_scan_sys->usb_id_pin_hdle, 0);
			if(temp == id_state_old){
				id = 0;
			}else{
				id = 1;
			}

			id_state_old = temp;
		}else{ /* 没有id pin,则认为id一直有变化 */
			id = 1;
		}
	}else if(usb_port->detect_type == USB_DETECT_TYPE_ID_DP_DM) {
		vbus = 0;
		id = is_A_or_B_device();
		dpdm = get_dp_dm_status();
		USB_DMSG_3("%d,dpdm = 0x%x\n",__LINE__,dpdm);
	}
	else
	{
		vbus = 0;
		id = 0;
	}

	/* 如果只做Host, 就认为id一直有变化, monitor也不用进入standby模式 */
	if((usb_port->port_type == USB_PORT_TYPE_HOST)
		&& (usb_port->detect_type == USB_DETECT_TYPE_DP_DM)){
		id = 1;
	}

	 /* 如果只做为分时检测, monitor也不用进入standby模式 */
	if(usb_port->detect_type == USB_DETECT_TYPE_SWITCH_DPDM
		||usb_port->detect_type == USB_DETECT_TYPE_BALD){
		id = 1;
	}

	USB_DMSG_1("usb_wakeup_detect: %d, %d, %d\n", vbus, id, dpdm);

	return (vbus | id | dpdm);
}

/*
*******************************************************************************
*                     clear_usb_wakeup_detect_flag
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
void clear_usb_wakeup_detect_flag(void)
{
	s32  cpu_sr = 0;

	ENTER_CRITICAL(cpu_sr);
	USBC_IsVbusChange(UsbMon_bsp_hdle0);
	USBC_IsIdChange(UsbMon_bsp_hdle0);
	USBC_IsDpDmChange(UsbMon_bsp_hdle0);
	EXIT_CRITICAL(cpu_sr);
}

/*
*********************************************************************
*                     open_usb_clock
*
* Description:
*    打开USB模块工作所需的资源，包括usb_sie，usb_phy
* Arguments:
*    void
*
* Returns:
*    x_ok 	:   success
*    x_fail :   fail
* note:
*    无
*
*********************************************************************
*/
s32 open_usb_clock(void)
{
	s32 ret = 0, i;
	usb_hw_scan_sys_t *hw_scan_sys = &(hw_scan_info_global->hw_scan_sys);

	__wrn("----------------open_usb_clock begin...\n");
	if(host_trying){
		__wrn("host is trying, need not open clock\n");
		return 0;
	}

	__wrn("-------------test...\n");

	//--<1>--开usb sie时钟
	hw_scan_sys->clock_ahb = esCLK_OpenMclk(CSP_CCM_MOD_CLK_AHB_USB);
	if(hw_scan_sys->clock_ahb == NULL){
		__wrn("usb_monitor: open usb AHB clock failed\n");
		return X_FAIL;
	}

	ret = esCLK_MclkOnOff(hw_scan_sys->clock_ahb, CLK_ON);
	if(ret != EPDK_OK){
		__wrn("usb_monitor: on usb AHB clock failed\n");
		return X_FAIL;
	}

	//--<2>--开usb phy时钟
	hw_scan_sys->clock_phy = esCLK_OpenMclk(CSP_CCM_MOD_CLK_USB_PHY);
	if(hw_scan_sys->clock_phy == NULL){
		__wrn("ERR: close_usb_clock_mode: open usb PHY clock failed\n");
		return X_FAIL;
	}

	esCLK_MclkReset(hw_scan_sys->clock_phy, 1);

	for(i=0; i<1000; i++);

	ret = esCLK_MclkOnOff(hw_scan_sys->clock_phy, CLK_ON);
	if(ret != EPDK_OK){
		__wrn("ERR: close_usb_clock_mode: on usb PHY clock failed\n");
		return X_FAIL;
	}

	USB_DMSG_1("USB_MONITOR: open_usb_clock1\n");

	esCLK_MclkReset(hw_scan_sys->clock_phy, 0);
	//延时30ms
	esKRNL_TimeDly(3);

	USBC_PHY_SetCommonConfig();
	USBC_PHY_SetPrivateConfig(UsbMon_bsp_hdle0);

	__wrn("----------------USB_MONITOR: open_usb_clock2\n");

	return X_OK;
}

/*
*********************************************************************
*                     close_usb_clock_mode
*
* Description:
*    假关电源。只是释放电源管理控制权，没有真正的关电源.
* Arguments:
*    void
*
* Returns:
*    x_ok 	:   success
*    x_fail :   fail
* note:
*    无
*
*********************************************************************
*/
s32  close_usb_clock_mode(void)
{
	s32  ret = 0;
	usb_hw_scan_sys_t *hw_scan_sys = &(hw_scan_info_global->hw_scan_sys);

	__wrn("------------close_usb_clock_mode begin\n");
	//--<1>--关usb sie时钟,只是释放句柄
	ret = esCLK_CloseMclk(hw_scan_sys->clock_ahb);
	if(ret != EPDK_OK){
		__wrn("ERR: close_usb_clock_mode: close usbd AHB clock failed\n");
		return X_FAIL;
	}

	//--<2>--关usb phy时钟,只是释放句柄
	ret = esCLK_CloseMclk(hw_scan_sys->clock_phy);
	if(ret != EPDK_OK){
		__wrn("ERR: close_usb_clock_mode: close usbd PHY clock failed\n");
		return X_FAIL;
	}

	__wrn("------------------close_usb_clock_mode end");

	return X_OK;
}

/*
*********************************************************************
*                     realy_close_usb_clock
*
* Description:
*    关闭USB模块工作所需的资源，包括usb_clock，usb_phy
* Arguments:
*    void
*
* Returns:
*    x_ok 	:   success
*    x_fail :   fail
* note:
*    无
*
*********************************************************************
*/
s32  realy_close_usb_clock(void)
{
	usb_hw_scan_sys_t *hw_scan_sys = &(hw_scan_info_global->hw_scan_sys);
	s32  ret = 0;

	__wrn("---------------realy_close_usb_clock begin..\n");
	if(host_trying){
		__wrn("host is trying, need not close clock\n");
		return 0;
	}

	__wrn("-------test..\n");

	//--<1>--关usb sie时钟,释放句柄
	ret = esCLK_MclkOnOff(hw_scan_sys->clock_ahb, CLK_OFF);
	if(ret != EPDK_OK){
		__wrn("ERR: realy_close_usb_clock: off usb AHB clock failed\n");
		return X_FAIL;
	}

	ret = esCLK_CloseMclk(hw_scan_sys->clock_ahb);
	if(ret != EPDK_OK){
		__wrn("ERR: realy_close_usb_clock: close usbd AHB clock failed\n");
		return X_FAIL;
	}

	//--<2>--关usb phy时钟,只是释放句柄
	ret = esCLK_MclkOnOff(hw_scan_sys->clock_phy, CLK_OFF);
	if(ret != EPDK_OK){
		__wrn("ERR: realy_close_usb_clock: off usb AHB clock failed\n");
		return X_FAIL;
	}

	ret = esCLK_CloseMclk(hw_scan_sys->clock_phy);
	if(ret != EPDK_OK){
		__wrn("ERR: realy_close_usb_clock: close usbd PHY clock failed\n");
		return X_FAIL;
	}

	USB_DMSG_1("USB_MONITOR: realy_close_usb_clock1\n");

	//--<3>--
	USBC_ForceVbusValid(UsbMon_bsp_hdle0, USBC_VBUS_TYPE_LOW);
	esKRNL_TimeDly(1); //一般10个for循环
	USBC_ForceVbusValid(UsbMon_bsp_hdle0, USBC_VBUS_TYPE_DISABLE);

	__wrn("---------------USB_MONITOR: realy_close_usb_clock2\n");

	return X_OK;
}

static int is_vbus_valid(void)
{
	return __is_vbus_valid();
}

/*
*******************************************************************************
*                     hw_check_host
*
* Description:
*    查询是否满足host驱动加载条件
* Parameters:
*    void
* Return value:
*    X_TRUE  : ture
*    X_FALSE : flase
* note:
*
*******************************************************************************
*/
s32 hw_check_host(void)
{
	return X_TRUE;
}

/*
*******************************************************************************
*                     hw_check_device
*
* Description:
*    查询是否满足device驱动加载条件
* Parameters:
*    void
* Return value:
*    X_TRUE  : ture
*    X_FALSE : flase
* note:
*
*******************************************************************************
*/
s32 hw_check_device(void)
{
#if 1
	//--<1>--dp=0,dm=0表示Usb线插入PC
	if(get_dp_dm_status() == 0 && is_vbus_valid() == USB_VBUS_VALID){
		return X_TRUE;
	}else{
		return X_FALSE;
	}
#else
	return X_TRUE;
#endif
}


/*
*******************************************************************************
*                     do_vbus0_id0
*
* Description:
*    host模式vbus无效时，根据当前USB驱动的状态做相应的动作。
* Parameters:
*    hw_scan_info 	:  input.  hw_scan模块的所有信息
*    vbus_id_state	:  input.  vbus和id信息
* Return value:
*    x_ok  	:  success
*    x_fail :  fail
* note:
*
*******************************************************************************
*/
static s32 do_vbus0_id0(usb_hw_scan_info_t *hw_scan_info, u32 vbus_id_state)
{
	usb_drv_state_t usb_drv = USB_DRV_IDLE;

	//在usb_hw_scan里面清掉, 在usb_msg_center里面设置
	forbid_wakeup_detect = 0;

	//--<1>--获得当前是哪个USB驱动在运行
	usb_drv = get_usb_drv_status();

	//--<2>--清理hw_scan_info无效信息
	hw_scan_info->usbd_insmod_delay = 0;

	//--<3>--根据当前驱动的信息，做出相应的处理
	switch(usb_drv){
		case  USB_DRV_IDLE:
			//--<3-1-1>--清理设备禁用消息
			clear_forbid_device_mode();

			/* 驱动正在卸载, 就直接退出, 知道驱动卸载完毕 */
			if(UsbMon_IsDrvWork()){
				forbid_wakeup_detect = 1;
				__wrn("[usbm hwsc]: usb drv is working, can not to insmod other drv \n");
				break;
			}

			//--<3-1-2>--加载host驱动
			if(is_forbid_host_mode() == X_FALSE){
				USB_DMSG_2("do_vbus0_id0: usb_drv=idle, hw_insmod_host\n");
				hw_insmod_host();
			}else{
				USB_DMSG_2("do_vbus0_id0: usb_drv=idle, forbid_host_mode\n");
			}
		break;

		case  USB_HOST_DRV:
			//--<3-2-1>--清理设备禁用消息
			clear_forbid_device_mode();

			//--<3-2-2>--查询是否卸载host驱动
			if(is_forbid_host_mode() == X_TRUE){
				USB_DMSG_2("do_vbus0_id0: usb_drv=host, hw_rmmod_host\n");
				hw_rmmod_host();
			}
		break;

		case  USB_DEVICE_DRV:
			//--<3-3-1>--清理设备禁用消息
			clear_forbid_host_mode();
			clear_forbid_device_mode();

			//--<3-3-2>--卸载device驱动
			USB_DMSG_2("do_vbus0_id0: usb_drv=device, hw_rmmod_device\n");
			hw_rmmod_device();
		break;

		case  USB_AUDIO_DRV:
			//--<3-3-1>--清理设备禁用消息
			clear_forbid_host_mode();
			clear_forbid_device_mode();

			//--<3-3-2>--卸载device驱动
			USB_DMSG_2("do_vbus0_id0: usb_drv=usb audio, hw_rmmod_usb_audio_device\n");
			hw_rmmod_usb_audio_device();
		break;
        case  USB_HID_DRV:
            //--<3-3-1>--清理设备禁用消息
            clear_forbid_host_mode();
            clear_forbid_device_mode();
            //--<3-3-2>--卸载device驱动
            USB_DMSG_2("do_vbus0_id0: usb_drv=usb audio, hw_rmmod_usb_hid_device");
            hw_rmmod_usb_hid_device();
            break;
        case  USB_CDC_DRV:
            //--<3-3-1>--清理设备禁用消息
            clear_forbid_host_mode();
            clear_forbid_device_mode();
            //--<3-3-2>--卸载device驱动
            USB_DMSG_2("do_vbus0_id0: usb_drv=usb audio, hw_rmmod_usb_cdc_device");
            hw_rmmod_usb_cdc_device();
            break;
		default:
			__wrn("ERR: do_vbus0_id0: unkown usb_drv(0x%x)", usb_drv);
			//--<3-4-1>--容错处理
			clear_forbid_host_mode();
			clear_forbid_device_mode();
	}

	return  X_OK;
}

/*
*******************************************************************************
*                     do_vbus0_id1
*
* Description:
*    device模式vbus无效时，根据当前USB驱动的状态做相应的动作。
* Parameters:
*    hw_scan_info 	:  input.  hw_scan模块的所有信息
*    vbus_id_state	:  input.  vbus和id信息
* Return value:
*    x_ok  	:  success
*    x_fail :  fail
* note:
*
*******************************************************************************
*/
static s32 do_vbus0_id1(usb_hw_scan_info_t *hw_scan_info, u32 vbus_id_state)
{
	usb_drv_state_t usb_drv = USB_DRV_IDLE;

	forbid_wakeup_detect = 0;

	//--<1>--获得当前是哪个USB驱动在运行
	usb_drv = get_usb_drv_status();

	//--<2>--清理hw_scan_info无效信息
	hw_scan_info->usbd_insmod_delay = 0;

	//--<3>--根据当前驱动的信息，做出相应的处理
	switch(usb_drv){
		case  USB_DRV_IDLE:
			//--<3-1-1>--清理设备禁用消息
			clear_forbid_host_mode();
			clear_forbid_device_mode();

			/* 驱动正在卸载, 就直接退出, 知道驱动卸载完毕 */
			if(UsbMon_IsDrvWork()){
				forbid_wakeup_detect = 1;
				__wrn("[usbm hwsc]: usb drv is working, can not to insmod other drv \n");
				break;
			}
		break;

		case  USB_HOST_DRV:
			//--<3-2-1>--清理设备禁用消息
			clear_forbid_host_mode();
			clear_forbid_device_mode();

			//--<3-2-2>--卸载host驱动
			USB_DMSG_2("do_vbus0_id1: usb_drv=host, hw_rmmod_host\n");
			hw_rmmod_host();
		break;

		case  USB_DEVICE_DRV:
			//--<3-3-1>--清理设备禁用消息
			clear_forbid_host_mode();
			clear_forbid_device_mode();

			//--<3-3-2>--卸载device驱动
			USB_DMSG_2("do_vbus0_id1: usb_drv=device, hw_rmmod_device\n");
			hw_rmmod_device();
		break;

		case  USB_AUDIO_DRV:
			//--<3-3-1>--清理设备禁用消息
			clear_forbid_host_mode();
			clear_forbid_device_mode();

			//--<3-3-2>--卸载device驱动
			USB_DMSG_2("do_vbus0_id1: usb_drv=usb audio, hw_rmmod_usb_audio_device\n");
			hw_rmmod_usb_audio_device();
		break;
        case  USB_HID_DRV:
            //--<3-3-1>--清理设备禁用消息
            clear_forbid_host_mode();
            clear_forbid_device_mode();
            //--<3-3-2>--卸载device驱动
            USB_DMSG_2("do_vbus0_id1: usb_drv=usb audio, hw_rmmod_usb_hid_device");
            hw_rmmod_usb_hid_device();
            break;
		case  USB_CDC_DRV:
			//--<3-3-1>--清理设备禁用消息
			clear_forbid_host_mode();
			clear_forbid_device_mode();
			//--<3-3-2>--卸载device驱动
			USB_DMSG_2("do_vbus0_id1: usb_drv=usb audio, hw_rmmod_usb_cdc_device");
			hw_rmmod_usb_cdc_device();
			break;

		default:
			__wrn("ERR: do_vbus0_id1: unkown usb_drv(0x%x)", usb_drv);
			//--<3-4-1>--容错处理
			clear_forbid_host_mode();
			clear_forbid_device_mode();
	}

	return  X_OK;
}

/*
*******************************************************************************
*                     do_vbus1_id0
*
* Description:
*    host模式vbus有效时，根据当前USB驱动的状态做相应的动作。
* Parameters:
*    hw_scan_info 	:  input.  hw_scan模块的所有信息
*    vbus_id_state	:  input.  vbus和id信息
* Return value:
*    x_ok  	:  success
*    x_fail :  fail
* note:
*
*******************************************************************************
*/
static s32 do_vbus1_id0(usb_hw_scan_info_t *hw_scan_info, u32 vbus_id_state)
{
	usb_drv_state_t usb_drv = USB_DRV_IDLE;

	forbid_wakeup_detect = 0;

	//--<1>--获得当前是哪个USB驱动在运行
	usb_drv = get_usb_drv_status();

	//--<2>--清理hw_scan_info无效信息
	hw_scan_info->usbd_insmod_delay = 0;

	//--<3>--根据当前驱动的信息，做出相应的处理
	switch(usb_drv){
		case  USB_DRV_IDLE:
			//--<3-1-1>--清理设备禁用消息
			clear_forbid_device_mode();

			/* 驱动正在卸载, 就直接退出, 知道驱动卸载完毕 */
			if(UsbMon_IsDrvWork()){
				forbid_wakeup_detect = 1;
				__wrn("[usbm hwsc]: usb drv is working, can not to insmod other drv \n");
				break;
			}

			//--<3-1-2>--加载host驱动
			if(is_forbid_host_mode() == X_FALSE){
				USB_DMSG_2("do_vbus1_id0: usb_drv=idle, hw_insmod_host\n");
				hw_insmod_host();
			}else{
				USB_DMSG_2("do_vbus1_id0: usb_drv=idle, forbid_host_mode\n");
			}
		break;

		case  USB_HOST_DRV:
			//--<3-2-1>--清理设备禁用消息
			clear_forbid_device_mode();

			//--<3-2-2>--查询是否卸载host驱动
			if(is_forbid_host_mode() == X_TRUE){
				USB_DMSG_2("do_vbus1_id0: usb_drv=host, hw_rmmod_host\n");
				hw_rmmod_host();
			}
		break;

		case  USB_DEVICE_DRV:
			//--<3-3-1>--清理设备禁用消息
			clear_forbid_host_mode();
			clear_forbid_device_mode();

			//--<3-3-2>--卸载device驱动
			USB_DMSG_2("do_vbus1_id0: usb_drv=device, hw_rmmod_device\n");
			hw_rmmod_device();
		break;

		case  USB_AUDIO_DRV:
			//--<3-3-1>--清理设备禁用消息
			clear_forbid_host_mode();
			clear_forbid_device_mode();

			//--<3-3-2>--卸载device驱动
			USB_DMSG_2("do_vbus1_id0: usb_drv=usb audio, hw_rmmod_usb_audio_device\n");
			hw_rmmod_usb_audio_device();
		break;
        case  USB_HID_DRV:
            //--<3-3-1>--清理设备禁用消息
            clear_forbid_host_mode();
            clear_forbid_device_mode();
            //--<3-3-2>--卸载device驱动
            USB_DMSG_2("do_vbus1_id0: usb_drv=usb audio, hw_rmmod_usb_hid_device");
            hw_rmmod_usb_hid_device();
            break;
		case  USB_CDC_DRV:
			//--<3-3-1>--清理设备禁用消息
			clear_forbid_host_mode();
			clear_forbid_device_mode();
			//--<3-3-2>--卸载device驱动
			USB_DMSG_2("do_vbus1_id0: usb_drv=usb audio, hw_rmmod_usb_cdc_device");
			hw_rmmod_usb_cdc_device();
			break;

		default:
			__wrn("ERR: do_vbus1_id0: unkown usb_drv(0x%x)", usb_drv);
			//--<3-4-1>--容错处理
			clear_forbid_host_mode();
			clear_forbid_device_mode();
	}

	return  X_OK;
}

/*
*******************************************************************************
*                     do_vbus1_id1
*
* Description:
*    device模式vbus有效时，根据当前USB驱动的状态做相应的动作。
* Parameters:
*    hw_scan_info 	:  input.  hw_scan模块的所有信息
*    vbus_id_state	:  input.  vbus和id信息
* Return value:
*    x_ok  	:  success
*    x_fail :  fail
* note:
*
*******************************************************************************
*/
static s32 do_vbus1_id1(usb_hw_scan_info_t *hw_scan_info, u32 vbus_id_state)
{
	usb_drv_state_t usb_drv = USB_DRV_IDLE;

	//--<1>--获得当前是哪个USB驱动在运行
	usb_drv = get_usb_drv_status();

	forbid_wakeup_detect = 0;

	//--<2>--清理hw_scan_info无效信息

	//--<3>--根据当前驱动的信息，做出相应的处理
	switch(usb_drv){
		case  USB_DRV_IDLE:
			//--<3-1-1>--清理设备禁用消息
			clear_forbid_host_mode();

			/* 驱动正在卸载, 就直接退出, 知道驱动卸载完毕 */
			if(UsbMon_IsDrvWork()){
				forbid_wakeup_detect = 1;
				__wrn("[usbm hwsc]: usb drv is working, can not to insmod other drv \n");
				break;
			}

			//--<3-1-2>--加载device驱动
			if(is_forbid_device_mode() == X_FALSE && get_dp_dm_status() == 0x00
				&& 0 == is_stop_usb_monitor){
				//--<3-1-3>--过滤硬件扫描的过程中的一些中间状态
				if(hw_scan_info->usbd_insmod_delay < HW_INSMOD_USBD_DELAY){
					forbid_wakeup_detect = 1;
					hw_scan_info->usbd_insmod_delay++;
					USB_DMSG_2("do_vbus1_id1: usbd_insmod_delay = %d\n", hw_scan_info->usbd_insmod_delay);
					break;
				}

				hw_scan_info->usbd_insmod_delay = 0;
				forbid_wakeup_detect = 0;

				hw_insmod_device();
			}else{
				USB_DMSG_2("do_vbus1_id1: usb_drv=idle, forbid_device_mode\n");
			}
		break;

		case  USB_HOST_DRV:
			//--<3-2-1>--清理设备禁用消息
			clear_forbid_host_mode();
			clear_forbid_device_mode();

			//--<3-2-2>--卸载host驱动
			USB_DMSG_2("do_vbus1_id1: usb_drv=host, hw_rmmod_host\n");
			hw_rmmod_host();
		break;

		case  USB_DEVICE_DRV:
			//--<3-3-1>--清理设备禁用消息
			clear_forbid_host_mode();

			//--<3-2-2>--查询是否卸载host驱动
			if(is_forbid_device_mode() == X_TRUE){
				USB_DMSG_2("do_vbus1_id1: usb_drv=device, hw_rmmod_device\n");
				hw_rmmod_device();
			}
		break;

		default:
			__wrn("ERR: do_vbus1_id1: unkown usb_drv(0x%x)", usb_drv);
			//--<3-4-1>--容错处理
			clear_forbid_host_mode();
			clear_forbid_device_mode();
	}

	return  X_OK;
}

/*
*********************************************************************
*                     get_vbus_id_state
* Description:
*    获得当前vbus, id状态
* Parameters:
*    void
* Return value:
*    返回当前vbus, id状态.
* note:
*    bit31~2: reserved, bit1: vbus, bit0: id
*********************************************************************
*/
static u32  get_vbus_id_state(void)
{
	u32  state = 0;

	//--<1>--get vbus
	if(__is_vbus_valid() == USB_VBUS_VALID){
		set_bit(state, 1);
	}

	//--<2>--get id
	if(is_A_or_B_device() == USB_DEVICE_MODE){
		set_bit(state, 0);
	}

	return state;
}

/*
*********************************************************************
*                     vbus_id_hw_scan
* Description:
*    vbus/id方案的硬件扫描
* Parameters:
*    hw_scan_info 	:  input.  hw_scan模块的所有信息
* Return value:
*    x_ok  	:  success
*    x_fail :  fail
* note:
*
*********************************************************************
*/
static void vbus_id_hw_scan(usb_hw_scan_info_t *hw_scan_info)
{
	u32  vbus_id_state = 0;

	//--<1>--get vbus & id
	vbus_id_state = get_vbus_id_state();

	USB_DMSG_1("vbus_id_state = 0x%x\n", vbus_id_state);
	USB_DMSG_1("hw_usb_drv = %d\n", get_usb_drv_status());
	USB_DMSG_1("get_dp_dm_status: dpdm = %d\n", get_dp_dm_status());
	USB_DMSG_1("forbid_device_mode = 0x%x\n", hw_scan_info->forbid_device_mode);
	USB_DMSG_1("forbid_host_mode = 0x%x\n", hw_scan_info->forbid_host_mode);

	//--<2>--根据vbus_id的变化做相应的处理
	switch(vbus_id_state){
		case  0x00:
			do_vbus0_id0(hw_scan_info, vbus_id_state);
		break;

		case  0x01:
			do_vbus0_id1(hw_scan_info, vbus_id_state);
		break;

		case  0x02:
			do_vbus1_id0(hw_scan_info, vbus_id_state);
		break;

		case  0x03:
			do_vbus1_id1(hw_scan_info, vbus_id_state);
		break;

		default:
			__wrn("ERR: vbus_id_hw_scan: unkown vbus_id_state(0x%x)\n", vbus_id_state);
	}

	return ;
}

/*
*******************************************************************************
*                     do_dp0_dm0
*
* Description:
*    dp=0, dm=0时，根据当前USB驱动的状态做相应的动作。
* Parameters:
*    hw_scan_info 	:  input.  hw_scan模块的所有信息
*    dp_dm_state	:  input.  dp和dm信息
* Return value:
*    x_ok  	:  success
*    x_fail :  fail
* note:
*
*******************************************************************************
*/
static s32 do_dp0_dm0(usb_hw_scan_info_t *hw_scan_info, u32 dp_dm_state)
{
	usb_drv_state_t usb_drv = USB_DRV_IDLE;

	usb_cattle = 0;

	//--<1>--获得当前是哪个USB驱动在运行
	usb_drv = get_usb_drv_status();

	//--<2>--清理hw_scan_info无效信息

	//--<3>--根据当前驱动的信息，做出相应的处理
	switch(usb_drv){
		case  USB_DRV_IDLE:
			//--<3-1-1>--清理设备禁用消息

			USB_DMSG_2("forbid_device_mode=%d\n", hw_scan_info_global->forbid_device_mode);
			USB_DMSG_2("is_vbus_valid=%d\n", is_vbus_valid());
			USB_DMSG_2("__get_dp_dm_status=%d\n", __get_dp_dm_status());
			USB_DMSG_2("usbd_insmod_delay=%d\n", hw_scan_info->usbd_insmod_delay);

			if(UsbMon_IsDrvWork()){
				forbid_wakeup_detect = 1;
				__wrn("[usbm hwsc]: usb drv is working, can not to insmod other drv \n");
				break;
			}

			if(get_dp_dm_status() != 0x00){
				usb_cattle = 1;
			}

			//--<3-1-2>--加载device驱动
			if(is_forbid_device_mode() == X_FALSE
				&& is_vbus_valid() == USB_VBUS_VALID
				&& get_dp_dm_status() == 0x00
				&& 0 == is_stop_usb_monitor){

				//--<3-1-3>--过滤硬件扫描的过程中的一些中间状态
				if(hw_scan_info->usbd_insmod_delay < HW_INSMOD_USBD_DELAY){
					hw_scan_info->usbd_insmod_delay++;
					forbid_wakeup_detect = 1;
					break;
				}

				hw_scan_info->usbd_insmod_delay = 0;
				forbid_wakeup_detect = 0;

				//--<3-1-3>--加载device驱动
				hw_insmod_device();
			}else{
				 forbid_wakeup_detect = 0;

				 USB_DMSG_2("do_dp0_dm0: usb_drv=idle, is_forbid_device_mode\n");
			}
		break;

		case  USB_HOST_DRV:
			forbid_wakeup_detect = 1;

			//--<3-2-1>--清理设备禁用消息
			clear_forbid_device_mode();

			//--<3-2-2>--查询是否卸载host驱动
			if(is_forbid_host_mode() == X_TRUE){
				hw_rmmod_host();
			}
		break;

		case  USB_DEVICE_DRV:
			//--<3-3-1>--清理设备禁用消息
			clear_forbid_host_mode();

			//--<3-3-2>--查询是否卸载device驱动
			if(is_forbid_device_mode() == X_TRUE){
				hw_rmmod_device();
			}
		break;

		default:
			__wrn("ERR: do_vbus0_id0: unkown usb_drv(0x%x)", usb_drv);
			//--<3-4-1>--容错处理
			clear_forbid_host_mode();
			clear_forbid_device_mode();
	}

	return  X_OK;
}

/*
*******************************************************************************
*                     do_dp0_dm1
*
* Description:
*    dp=0, dm=1时，根据当前USB驱动的状态做相应的动作。
* Parameters:
*    hw_scan_info 	:  input.  hw_scan模块的所有信息
*    dp_dm_state	:  input.  dp和dm信息
* Return value:
*    x_ok  	:  success
*    x_fail :  fail
* note:
*
*******************************************************************************
*/
static s32 do_dp0_dm1(usb_hw_scan_info_t *hw_scan_info, u32 dp_dm_state)
{
	usb_drv_state_t usb_drv = USB_DRV_IDLE;

	forbid_wakeup_detect = 0;

	//--<1>--获得当前是哪个USB驱动在运行
	usb_drv = get_usb_drv_status();

	//--<2>--清理hw_scan_info无效信息
	hw_scan_info->usbd_insmod_delay = 0;

	//--<3>--根据当前驱动的信息，做出相应的处理
	switch(usb_drv){
		case  USB_DRV_IDLE:
			//usb 火牛插入
			usb_cattle = 1;
		break;

		case  USB_HOST_DRV:
			usb_cattle = 0;

			//--<3-2-1>--清理设备禁用消息
			clear_forbid_device_mode();

			//--<3-2-2>--查询是否卸载host驱动
			if(is_forbid_host_mode() == X_TRUE){
				hw_rmmod_host();
			}
		break;

		case  USB_DEVICE_DRV:
			usb_cattle = 0;

			//--<3-3-1>--清理设备禁用消息
			clear_forbid_host_mode();

			//--<3-3-2>--查询是否卸载device驱动
			if(is_forbid_device_mode() == X_TRUE){
				hw_rmmod_device();
			}
		break;

		default:
			__wrn("ERR: do_dp0_dm1: unkown usb_drv(0x%x)", usb_drv);
			//--<3-4-1>--容错处理
			clear_forbid_host_mode();
			clear_forbid_device_mode();
	}

	return  X_OK;
}

/*
*******************************************************************************
*                     do_dp1_dm0
*
* Description:
*    dp=1, dm=0时，根据当前USB驱动的状态做相应的动作。
* Parameters:
*    hw_scan_info 	:  input.  hw_scan模块的所有信息
*    dp_dm_state	:  input.  dp和dm信息
* Return value:
*    x_ok  	:  success
*    x_fail :  fail
* note:
*
*******************************************************************************
*/
static s32 do_dp1_dm0(usb_hw_scan_info_t *hw_scan_info, u32 dp_dm_state)
{
	usb_drv_state_t usb_drv = USB_DRV_IDLE;

	forbid_wakeup_detect = 0;

	//--<1>--获得当前是哪个USB驱动在运行
	usb_drv = get_usb_drv_status();

	//--<2>--清理hw_scan_info无效信息
	hw_scan_info->usbd_insmod_delay = 0;

	//--<3>--根据当前驱动的信息，做出相应的处理
	switch(usb_drv){
		case  USB_DRV_IDLE:
			//usb 火牛插入
			usb_cattle = 1;
		break;

		case  USB_HOST_DRV:
			usb_cattle = 0;

			//--<3-2-1>--清理设备禁用消息
			clear_forbid_device_mode();

			//--<3-2-2>--查询是否卸载host驱动
			if(is_forbid_host_mode() == X_TRUE){
				hw_rmmod_host();
			}
		break;

		case  USB_DEVICE_DRV:
			usb_cattle = 0;

			//--<3-3-1>--清理设备禁用消息
			clear_forbid_host_mode();

			//--<3-3-2>--查询是否卸载device驱动
			if(is_forbid_device_mode() == X_TRUE){
				hw_rmmod_device();
			}
		break;

		default:
			__wrn("ERR: do_dp1_dm0: unkown usb_drv(0x%x)", usb_drv);
			//--<3-4-1>--容错处理
			clear_forbid_host_mode();
			clear_forbid_device_mode();
	}

	return  X_OK;
}

/*
*******************************************************************************
*                     do_dp1_dm1
*
* Description:
*    dp=1, dm=1时，根据当前USB驱动的状态做相应的动作。
* Parameters:
*    hw_scan_info 	:  input.  hw_scan模块的所有信息
*    dp_dm_state	:  input.  dp和dm信息
* Return value:
*    x_ok  	:  success
*    x_fail :  fail
* note:
*
*******************************************************************************
*/
static s32 do_dp1_dm1(usb_hw_scan_info_t *hw_scan_info, u32 dp_dm_state)
{
	usb_drv_state_t usb_drv = USB_DRV_IDLE;

	forbid_wakeup_detect = 0;

	//--<1>--获得当前是哪个USB驱动在运行
	usb_drv = get_usb_drv_status();

	//--<2>--清理hw_scan_info无效信息
	hw_scan_info->usbd_insmod_delay = 0;

	//--<3>--根据当前驱动的信息，做出相应的处理
	switch(usb_drv){
		case  USB_DRV_IDLE:
			//--<3-1-1>--清理设备禁用消息
			clear_forbid_host_mode();
			clear_forbid_device_mode();

			usb_cattle = 1;

		break;

		case  USB_HOST_DRV:
			//--<3-2-1>--清理设备禁用消息
			clear_forbid_host_mode();
			clear_forbid_device_mode();

			//--<3-2-2>--卸载host驱动
			hw_rmmod_host();
		break;

		case  USB_DEVICE_DRV:
			//--<3-3-1>--清理设备禁用消息
			clear_forbid_host_mode();
			clear_forbid_device_mode();

			//--<3-3-2>--卸载device驱动
			hw_rmmod_device();
		break;

		default:
			__wrn("ERR: do_dp1_dm1: unkown usb_drv(0x%x)", usb_drv);
			//--<3-4-1>--容错处理
			clear_forbid_host_mode();
			clear_forbid_device_mode();
	}

	return  X_OK;
}

/*
*********************************************************************
*                     dp_dm_hw_scan
* Description:
*    dp/dm方案的硬件扫描
* Parameters:
*    hw_scan_info 	:  input.  hw_scan模块的所有信息
* Return value:
*    x_ok  	:  success
*    x_fail :  fail
* note:
*
*********************************************************************
*/
static void id_dp_dm_hw_scan(usb_hw_scan_info_t *hw_scan_info)
{
	u32  usb_mode,dp_dm_state = 0;

	//--<1>--get id & dpdm
	usb_mode = is_A_or_B_device();
	dp_dm_state = get_dp_dm_status();

	USB_DMSG_1("usb_mode=%d:%s,dp_dm_state = 0x%x\n", usb_mode,usb_mode ? "device":"host",dp_dm_state);
	USB_DMSG_1("usb_cattle = %d\n", usb_cattle);
	USB_DMSG_1("forbid_device_mode = 0x%x\n", hw_scan_info->forbid_device_mode);
	USB_DMSG_1("forbid_host_mode = 0x%x\n", hw_scan_info->forbid_host_mode);
	USB_DMSG_1("usbd_suspend=%d\n",usb_monitor_info_global->msg_center_info.usb_monitor_msg.usbd_suspend);

	//--<2>--根据usb_mode的变化做相应的处理
	switch(usb_mode){
		case  USB_DEVICE_MODE:
			switch(dp_dm_state){
				case 0x00:
					USB_DMSG_1("%s,%d\n",__FUNCTION__,__LINE__);
					do_vbus1_id1(hw_scan_info,0x11);
				break;
				case 0x03:
					USB_DMSG_1("%s,%d\n",__FUNCTION__,__LINE__);
					//拔线后
					do_vbus0_id1(hw_scan_info,0x01);
				break;
				case 0x01:
				case 0x02:
				break;
			}
		break;
		case  USB_HOST_MODE:
			USB_DMSG_1("%s,%d,do_vbus0_id0.\n",__FUNCTION__,__LINE__);
			do_vbus0_id0(hw_scan_info, 0x00);
		break;
	}

	return ;
}


/*
*********************************************************************
*                     dp_dm_hw_scan
* Description:
*    dp/dm方案的硬件扫描
* Parameters:
*    hw_scan_info 	:  input.  hw_scan模块的所有信息
* Return value:
*    x_ok  	:  success
*    x_fail :  fail
* note:
*
*********************************************************************
*/
static void dp_dm_hw_scan(usb_hw_scan_info_t *hw_scan_info)
{
	u32  dp_dm_state = 0;

	//--<1>--get vbus & id
	dp_dm_state = get_dp_dm_status();

	USB_DMSG_1("dp_dm_state = 0x%x\n", dp_dm_state);
	USB_DMSG_1("usb_cattle = %d\n", usb_cattle);
	USB_DMSG_1("forbid_device_mode = 0x%x\n", hw_scan_info->forbid_device_mode);
	USB_DMSG_1("forbid_host_mode = 0x%x\n", hw_scan_info->forbid_host_mode);

	//--<2>--根据vbus_id的变化做相应的处理
	switch(dp_dm_state){
		case  0x00:
			do_dp0_dm0(hw_scan_info, dp_dm_state);
		break;

		case  0x01:
			do_dp0_dm1(hw_scan_info, dp_dm_state);
		break;

		case  0x02:
			do_dp1_dm0(hw_scan_info, dp_dm_state);
		break;

		case  0x03:
			do_dp1_dm1(hw_scan_info, dp_dm_state);
		break;

		default:
			__wrn("ERR: dp_dm_hw_scan: unkown dp_dm_state(0x%x)\n", dp_dm_state);
	}

	return ;
}

/*
*******************************************************************************
*                     hcd_port_power_supply_by_p1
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
static s32 port_power_supply_by_p1(usb_hw_scan_info_t *hw_scan_info, u32 pin, u32 is_on)
{
	s32 Ret = 0;
	ES_FILE *pfile = (ES_FILE *)hw_scan_info->hw_scan_sys.drv_vbus_pin_hdle;

	USB_DMSG_1("hcd power on by p1, %d\n", is_on);
	if(is_on){
		Ret = eLIBs_fioctrl(pfile, DRV_POWER_CMD_PWREPT_SET, pin, (void *)(POWER_EPT_GATE_ON | POWER_EPT_MOS_P));
		if(Ret == EPDK_FAIL){
			__wrn("ERR:  power eLIBs_fioctrl failed\n");
			return EPDK_FAIL;
		}
	}else{
		Ret = eLIBs_fioctrl(pfile, DRV_POWER_CMD_PWREPT_SET, pin, (void *)(POWER_EPT_GATE_ON | POWER_EPT_MOS_N));
		if(Ret == EPDK_FAIL){
			__wrn("ERR:  power eLIBs_fioctrl failed\n");
			return EPDK_FAIL;
		}
	}

	return EPDK_OK;
}
static __s32 port_power_supply_by_exio(u32 pin, u32 is_on)
{
	ES_FILE *extern_io_hdle = NULL;
	__s32 ret = EPDK_FAIL;

	//__log("pin:%d is_on:%d\n", pin, is_on);
	extern_io_hdle	= eLIBs_fopen("b:\\BUS\\EXTIO", "rb+");
	if(extern_io_hdle)
	{
		if (is_on)
		{
			ret = eLIBs_fioctrl(extern_io_hdle, DRV_EXTIO_CMD_SET_PIN, pin, NULL);
		}
		else
		{
			ret = eLIBs_fioctrl(extern_io_hdle, DRV_EXTIO_CMD_CLEAR_PIN, pin, NULL);
		}
		eLIBs_fclose(extern_io_hdle);
		if(EPDK_OK == ret)
		{
			//__log("set exio succ\n");
		}
		else
		{
			__log("set exio fail\n");
		}
	}
	else
	{
		__log("b:\\BUS\\EXTIO: request open exio fail\n");
	}
	return EPDK_OK;
}

/*
*******************************************************************************
*                     hcd_port_power_supply_by_pio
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
static __s32 port_power_supply_by_pio(usb_hw_scan_info_t *hw_scan_info, u32 is_on)
{
	s32 Ret = 0;
	__hdle pin_hdle = (__hdle)hw_scan_info->hw_scan_sys.drv_vbus_pin_hdle;
	__u32 pin_value = 0;    /* pin 值 */

	USB_DMSG_1("hcd power on by pio, %d\n", is_on);

	pin_value = (is_on == 0 ? 0 : 1);
	Ret = esPINS_WritePinData(pin_hdle, pin_value, 0);
	if(Ret != EPDK_OK){
		__wrn("ERR: power esPINS_PioPinsDataOps failed\n");
		return EPDK_FAIL;
	}

	return EPDK_OK;
}

/*
*******************************************************************************
*                     __port_power_supply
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
static void port_power_supply(usb_hw_scan_info_t *hw_scan_info, u32 is_on)
{
	usb_board_info_t *board_info = &(hw_usb_monitor_sys->board_info);
	board_usb_port_t *usb_port = &(board_info->usb_port.port[usb_mon_port_no]);

	switch(usb_port->drv_vbus.group_type){
		case GROUP_TYPE_PIO:
			port_power_supply_by_pio(hw_scan_info, is_on);
		break;

		case GROUP_TYPE_P1:
			port_power_supply_by_p1(hw_scan_info, usb_port->drv_vbus.ex_pin_no, is_on);
		break;
		
		case GROUP_TYPE_EXIO:
			port_power_supply_by_exio(usb_port->drv_vbus.ex_pin_no, is_on);
			break;
		default:
			__wrn("ERR: unkown group_type(%x)\n", usb_port->drv_vbus.group_type);
			return ;
	}

	return;
}

/*
*******************************************************************************
*                     __port_power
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
void port_power(usb_hw_scan_info_t *hw_scan_info, u32 is_on)
{
	__cpu_sr cpu_sr = 0;

	port_power_supply(hw_scan_info, is_on);

	ENTER_CRITICAL(cpu_sr);
	if(is_on){
		USBC_Host_StartSession(UsbMon_bsp_hdle0);
		USBC_ForceVbusValid(UsbMon_bsp_hdle0, USBC_VBUS_TYPE_HIGH);
		USB_DMSG_1("INFO : USB VBus power ON\n");
	}else{
		USBC_Host_EndSession(UsbMon_bsp_hdle0);
		USBC_ForceVbusValid(UsbMon_bsp_hdle0, USBC_VBUS_TYPE_DISABLE);
		USB_DMSG_1("INFO : USB VBus power OFF\n");
	}
	EXIT_CRITICAL(cpu_sr);

	/* delay */
	{
		u32 cnt = 10000;
		while(cnt--);
	}

	return;
}

/*
*******************************************************************************
*                     host_controller_init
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
static s32 host_controller_init(usb_hw_scan_info_t *hw_scan_info)
{
	__u32 Pin_Dir_in = 1;    /* pin 的方向: 输出 */
	usb_board_info_t *board_info = NULL;
	board_usb_port_t *usb_port = NULL;
	usb_hw_scan_sys_t *hw_scan_sys = NULL;

	board_info = &(hw_usb_monitor_sys->board_info);
	usb_port   = &(board_info->usb_port.port[usb_mon_port_no]);
	hw_scan_sys = &(hw_scan_info_global->hw_scan_sys);

	/* open usb clock */

	/* disable wakeup interruput */
	usb_wakeup_change_detect_disable();
	clear_usb_wakeup_detect_flag();

	/* force id/vbus */
	USBC_ForceId(UsbMon_bsp_hdle0, USBC_ID_TYPE_HOST);

	/* set usb phy */
	usb_phy_new_tp_write(UsbMon_bsp_hdle0, 0x2a, 3, 2);
	usb_phy_new_tp_write(UsbMon_bsp_hdle0, 0x20, 0x1e, 5);

	/* drv vbus */
	switch(usb_port->drv_vbus.group_type){
		case GROUP_TYPE_PIO:
			hw_scan_sys->drv_vbus_pin_hdle = (__hdle)esPINS_PinGrpReq(&usb_port->drv_vbus.gpio_set, 1);
			if(hw_scan_sys->drv_vbus_pin_hdle == NULL){
				__wrn("ERR: esPINS_PIOReq failed\n");
				return -1;
			}

			esPINS_SetPinIO((__hdle)hw_scan_sys->drv_vbus_pin_hdle, Pin_Dir_in, 0);
			esPINS_SetPinPull((__hdle)hw_scan_sys->drv_vbus_pin_hdle, 0, 0);
		break;

		case GROUP_TYPE_P1:
			hw_scan_sys->drv_vbus_pin_hdle = (__hdle)eLIBs_fopen("b:\\HID\\POWER", "r+");
			if(hw_scan_sys->drv_vbus_pin_hdle == NULL){
				__wrn("ERR: eLIBs_fopen p1 failed\n");
				return -1;
			}
		break;
		case GROUP_TYPE_EXIO:
			return 0;
		default:
			__log("ERR: unkown group_type(%x)\n", usb_port->drv_vbus.group_type);
			return -1;
	}

	return 0;
}


/*
*******************************************************************************
*                     host_controller_exit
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
static s32 host_controller_exit(usb_hw_scan_info_t *hw_scan_info)
{
	__s32 ret = 0;
	usb_board_info_t *board_info = NULL;
	board_usb_port_t *usb_port = NULL;
	usb_hw_scan_sys_t *hw_scan_sys = NULL;

	board_info = &(hw_usb_monitor_sys->board_info);
	usb_port   = &(board_info->usb_port.port[usb_mon_port_no]);
	hw_scan_sys = &(hw_scan_info_global->hw_scan_sys);

	/* open usb clock */

	/* enable wakeup interruput */
	usb_wakeup_change_detect_enable();

	/* force id/vbus */
	//__wrn("fource device...\n");
	USBC_ForceId(UsbMon_bsp_hdle0, USBC_ID_TYPE_DEVICE);

  /* drv vbus */
	if(hw_scan_sys->drv_vbus_pin_hdle == NULL){
		__wrn("ERR: drv_vbus_pin_hdle is NULL\n");
		return -1;
	}

	if(hw_scan_sys->drv_vbus_pin_hdle){
		switch(usb_port->drv_vbus.group_type){
			case GROUP_TYPE_PIO:
			{
				__hdle pin_hdle = (__hdle)hw_scan_sys->drv_vbus_pin_hdle;

				ret = esPINS_PinGrpRel(pin_hdle , 0);
				if(ret != EPDK_OK){
					__wrn("ERR : free id hdle failed\n");
					return -1;
				}
			}
			break;

			case GROUP_TYPE_P1:
			{
				ES_FILE *pfile = (ES_FILE *)hw_scan_sys->drv_vbus_pin_hdle;

				ret = eLIBs_fclose(pfile);
				if(ret == EPDK_FAIL){
					__wrn("ERR: eLIBs_fclose failed\n");
					return -1;
				}
			}
			break;

			default:
				__wrn("ERR: unkown group_type(%x)\n", usb_port->drv_vbus.group_type);
				return -1;
		}
	}

	return 0;
}

s32 host_detect_init(usb_hw_scan_info_t *hw_scan_info)
{
	extern s32 host_start(usb_hw_scan_info_t *hw_scan_info);

	host_controller_init(hw_scan_info);

	host_start(hw_scan_info);

	return 0;
}

s32 host_detect_exit(usb_hw_scan_info_t *hw_scan_info)
{
	extern s32 host_stop(usb_hw_scan_info_t *hw_scan_info);

	host_controller_exit(hw_scan_info);

	host_stop(hw_scan_info);

	return 0;
}


/*
*******************************************************************************
*                     enable_usb_irq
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
static void enable_usb_irq(void)
{
	esINT_EnableINT(INTC_IRQNO_USB0);
}

/*
*******************************************************************************
*                     disable_usb_irq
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
static void disable_usb_irq(void)
{
	esINT_DisableINT(INTC_IRQNO_USB0);
}

/*
*******************************************************************************
*                     host_start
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
static s32 host_start(usb_hw_scan_info_t *hw_scan_info)
{
	/* disable all irq */
	USBC_INT_DisableEpAll(UsbMon_bsp_hdle0, USBC_EP_TYPE_TX);
	USBC_INT_DisableEpAll(UsbMon_bsp_hdle0, USBC_EP_TYPE_RX);
	USBC_INT_DisableUsbMiscAll(UsbMon_bsp_hdle0);

	/* enable misc irq */
	USBC_INT_EnableUsbMiscUint(UsbMon_bsp_hdle0, USBC_INTUSB_SUSPEND);
	USBC_INT_EnableUsbMiscUint(UsbMon_bsp_hdle0, USBC_INTUSB_RESUME);
	USBC_INT_EnableUsbMiscUint(UsbMon_bsp_hdle0, USBC_INTUSB_RESET);
	USBC_INT_EnableUsbMiscUint(UsbMon_bsp_hdle0, USBC_INTUSB_SOF);
	USBC_INT_EnableUsbMiscUint(UsbMon_bsp_hdle0, USBC_INTUSB_CONNECT);
	USBC_INT_EnableUsbMiscUint(UsbMon_bsp_hdle0, USBC_INTUSB_DISCONNECT);
	USBC_INT_EnableUsbMiscUint(UsbMon_bsp_hdle0, USBC_INTUSB_SESSION_REQ);
	USBC_INT_EnableUsbMiscUint(UsbMon_bsp_hdle0, USBC_INTUSB_VBUS_ERROR);

	/* set usb power on */
	port_power(hw_scan_info, 1);

	host_trying = 1;

	return 0;
}

/*
*******************************************************************************
*                     host_stop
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
static s32 host_stop(usb_hw_scan_info_t *hw_scan_info)
{
	/* disable irq */
	USBC_INT_DisableEpAll(UsbMon_bsp_hdle0, USBC_EP_TYPE_TX);
	USBC_INT_DisableEpAll(UsbMon_bsp_hdle0, USBC_EP_TYPE_RX);
	USBC_INT_DisableUsbMiscAll(UsbMon_bsp_hdle0);

	/* set usb power off */
	port_power(hw_scan_info, 0);

	host_trying = 0;

	return 0;
}

/*
*******************************************************************************
*                     host_irq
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
static __s32 host_irq(void * arg)
{
	u32 int_pendding_misc   = 0;
	__cpu_sr cup_sr 	    = 0;

	ENTER_CRITICAL(cup_sr);
	int_pendding_misc = USBC_INT_MiscPending(UsbMon_bsp_hdle0);
	EXIT_CRITICAL(cup_sr);

	USB_DMSG_1("[monitor irq]: misc irq = 0x%x\n", int_pendding_misc);

	if(int_pendding_misc & USBC_INTUSB_CONNECT){
		USB_DMSG_1("[monitor]: USB Connect\n");
		int_pendding_misc &= ~USBC_INTUSB_CONNECT;

		peripheral_connect = 1;
	}

	if(int_pendding_misc & USBC_INTUSB_DISCONNECT){
		USB_DMSG_1("[monitor]: USB Disconnect\n");
		int_pendding_misc &= ~USBC_INTUSB_DISCONNECT;

		peripheral_connect = 0;
	}

	if(int_pendding_misc & USBC_INTUSB_VBUS_ERROR){
		USB_DMSG_1("[monitor]: USB vbus error\n");
		int_pendding_misc &= ~USBC_INTUSB_VBUS_ERROR;
	}

	if(int_pendding_misc & USBC_INTUSB_SESSION_REQ){
		USB_DMSG_1("[monitor]: USB session request\n");
		int_pendding_misc &= ~USBC_INTUSB_SESSION_REQ;
	}

	if(int_pendding_misc & USBC_INTUSB_RESET){
		USB_DMSG_1("[monitor]: USB bable\n");
		int_pendding_misc &= ~USBC_INTUSB_RESET;
	}

	USBC_INT_ClearMiscPendingAll(UsbMon_bsp_hdle0);
	USBC_INT_ClearEpPendingAll(UsbMon_bsp_hdle0, USBC_EP_TYPE_TX);
	USBC_INT_ClearEpPendingAll(UsbMon_bsp_hdle0, USBC_EP_TYPE_RX);

	return EPDK_TRUE;
}

extern void sendmsg_usbd_not_connected(void);

/*
*******************************************************************************
*                     bald_host_scan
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
static s32 bald_host_scan(usb_hw_scan_info_t *hw_scan_info)
{
	__s32 dpdm;
	usb_drv_state_t usb_drv = USB_DRV_IDLE;
	s32 ret = 0;
	s32 status = USB_SCAN_STATUS_DRV_NULL;

	USB_DMSG_1("host_scan: usb_drv=%d, host_trying=%d, peripheral_connect=%d, host_scan_delay=%d\n",
			   usb_drv, host_trying, peripheral_connect, host_scan_delay);
	//__inf("h %d\n", host_scan_delay);

	if(hw_usb_monitor_sys->board_info.usb_port.port[usb_mon_port_no].port_type == USB_PORT_TYPE_DEVICE){
		return USB_SCAN_STATUS_DRV_NULL;
	}

	if(host_delay_flag && (host_delay < HW_INSMOD_HOST_DELAY)){
		host_delay ++ ;
		return USB_SCAN_STATUS_DRV_NULL;
	}

	dpdm = get_dp_dm_status();
	__wrn("get_dp_dm_status, dpdm=%d...\n", dpdm);
	if(dpdm != 0x00)//not connect
	{
		__wrn("get_dp_dm_status() == 0x03\n");
		sendmsg_usbd_not_connected();
	}

	host_delay = 0;
	host_delay_flag = 0;

	usb_drv = get_usb_drv_status();

	/* 如果dp/dm=3时，去掉device禁用限制 */
	if(usb_drv == USB_DRV_IDLE && (is_forbid_device_mode() == X_TRUE)){
		if(get_dp_dm_status() == 0x00){
			//USB_DMSG_1("device is forbid and connect to pc, can not try host\n");
			//return USB_SCAN_STATUS_DRV_NULL;
		}else if(get_dp_dm_status() == 0x03){
			clear_forbid_device_mode();
		}
	}

	if(device_trying){
		USB_DMSG_1("device is trying, can not try host\n");
		return USB_SCAN_STATUS_DRV_NULL;
	}

	usb_cattle = 0;

	if(usb_drv == USB_DRV_IDLE){

		if(UsbMon_IsDrvWork()){
			forbid_wakeup_detect = 1;
			__wrn("[usbm hwsc]: usb drv is working, can not to insmod other drv \n");
			return USB_SCAN_STATUS_DRV_WORKING;
		}

		/* 原则上主机是不允许被禁用的 */
		if(is_forbid_host_mode() == X_TRUE){
			forbid_wakeup_detect = 0;
			USB_DMSG_1("bald_host_scan: usb_drv=idle, is_forbid_host_mode\n");
			return USB_SCAN_STATUS_HOST_FORBID;
		}


		/* enable hcd */
		if(host_trying == 0){
			forbid_wakeup_detect = 1;

			/* 初始化Host控制器 */
			ret = host_controller_init(hw_scan_info);
			if(ret != 0){
				__wrn("[usbm hwsc]: host_controller_init failed\n");
				goto err1;
			}

			/* 注册USB中断服务程序 */
			ret = esINT_InsISR(INTC_IRQNO_USB0, (__pISR_t)host_irq, NULL);
			if(ret != EPDK_OK){
				__wrn("ERR: reg isr fail\n");
				goto err2;
			}

			/* host start to work */
			ret = host_start(hw_scan_info);
			if(ret != EPDK_OK){
				__wrn("ERR: host_start failed\n");
				goto err3;
			}

			enable_usb_irq();
		}

		/* delay for host scan */
		if(!peripheral_connect && host_scan_delay < HW_INSMOD_HOST_SCAN_DELAY){
			USB_DMSG_1("host_scan_delay = %d\n", host_scan_delay);

			//print_all_usb_reg(esMEMS_GetIoVAByPA(USBC0_BASE, 0xffc), 0, 5, "host_scan_delay");

			forbid_wakeup_detect = 1;
			host_scan_delay ++;
			return USB_SCAN_STATUS_HOST_INSMOD_DELAY;
		}

		host_scan_delay = 0;
		forbid_wakeup_detect = 0;


		/* disable hcd */
		disable_usb_irq();



		host_stop(hw_scan_info);


		esINT_UniISR(INTC_IRQNO_USB0, (__pISR_t)host_irq);



		host_controller_exit(hw_scan_info);



		if(peripheral_connect){
			USB_DMSG_1("usb_drv=host, hw_rmmod_host\n");
			hw_insmod_host();
			status = USB_SCAN_STATUS_HOST_INSMOD;
			peripheral_connect = 0;
		}else{

			host_delay_flag = 1;
		}
	}


	return status;

err3:
	esINT_UniISR(INTC_IRQNO_USB0, (__pISR_t)host_irq);

err2:
	host_controller_exit(hw_scan_info);

err1:
	forbid_wakeup_detect = 0;

	return status;
}

/*
*******************************************************************************
*                     bald_device_scan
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
static s32 bald_device_scan(usb_hw_scan_info_t *hw_scan_info)
{
	usb_drv_state_t usb_drv = USB_DRV_IDLE;
	u32 dp_dm_state = 0;
	s32 status = USB_SCAN_STATUS_DRV_NULL;

	if(hw_usb_monitor_sys->board_info.usb_port.port[usb_mon_port_no].port_type == USB_PORT_TYPE_HOST){
		return USB_SCAN_STATUS_DRV_NULL;
	}

	if(host_trying){
		USB_DMSG_1("host is trying, can not try device\n");
		return USB_SCAN_STATUS_DRV_NULL;
	}

	clear_forbid_host_mode();

	dp_dm_state = get_dp_dm_status();
	usb_drv = get_usb_drv_status();

	if(get_dp_dm_status() == 0x03)	//Gong_160914
	{
		clear_forbid_device_mode();
	}

	host_scan_delay = 0;
	peripheral_connect = 0;

	USB_DMSG_1("dev_scan: usb_drv = %d, dp/dm = %d, device_trying = %d\n",
			   usb_drv, dp_dm_state, device_trying);

	switch(usb_drv){
		case USB_DRV_IDLE:
			if(UsbMon_IsDrvWork()){
				forbid_wakeup_detect = 1;
				__wrn("[usbm hwsc]: usb drv is working, can not to insmod other drv \n");
				return USB_SCAN_STATUS_DRV_WORKING;
			}

			if(dp_dm_state == 0x00){
				if(is_forbid_device_mode() == X_TRUE){
					forbid_wakeup_detect = 0;
					USB_DMSG_1("bald_device_scan: usb_drv=idle, is_forbid_device_mode\n");
					return USB_SCAN_STATUS_DEVICE_FORBID;
				}

				if(is_stop_usb_monitor){
					forbid_wakeup_detect = 0;
					USB_DMSG_1("not allow usb,monitor trying to stop...\n");
					return USB_SCAN_STATUS_DEVICE_FORBID;
				}

				/* delay for device scan */
				if(hw_scan_info->usbd_insmod_delay < HW_INSMOD_USBD_DELAY){
					USB_DMSG_1("bald_device_scan: usbd_insmod_delay = %d\n", hw_scan_info->usbd_insmod_delay);

					device_trying = 1;
					hw_scan_info->usbd_insmod_delay++;
					forbid_wakeup_detect = 1;
					return USB_SCAN_STATUS_DEVICE_INSMOD_DELAY;
				}

				hw_scan_info->usbd_insmod_delay = 0;
				forbid_wakeup_detect = 0;
				device_trying = 0;

				hw_insmod_device();
				host_delay_flag = 0;
				status = USB_SCAN_STATUS_DEVICE_INSMOD;
			}else{
				usb_cattle = 1;
				forbid_wakeup_detect = 0;
				device_trying = 0;
				hw_scan_info->usbd_insmod_delay = 0;
			}
		break;

		case USB_DEVICE_DRV:
			if(dp_dm_state == 0x03){
				clear_forbid_host_mode();
				clear_forbid_device_mode();

				hw_rmmod_device();
			}
		break;
        case USB_HID_DRV:
            if (dp_dm_state == 0x03)
            {
                clear_forbid_host_mode();
                clear_forbid_device_mode();
                hw_rmmod_usb_hid_device();
            }
            break;
        case USB_CDC_DRV:
            if (dp_dm_state == 0x03)
            {
                clear_forbid_host_mode();
                clear_forbid_device_mode();
                hw_rmmod_usb_cdc_device();
            }
            break;
		case USB_HOST_DRV:
		break;

		default:
			__wrn("ERR: unkown usb_drv(%d)\n", usb_drv);
	}

	return status;
}

/*
*******************************************************************************
*                     bald_null_scan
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
extern int usbd_exist;
static void bald_null_scan(usb_hw_scan_info_t *hw_scan_info)
{
	s32 ret = 1;
	if(usbd_exist == 0)
	{
		ret = bald_host_scan(hw_scan_info);
		if(ret != USB_SCAN_STATUS_DRV_NULL){
			USB_DMSG_1("bald_host_scan successful, %d\n", ret);
			return;
		}

	}


	ret = bald_device_scan(hw_scan_info);
	if(ret != USB_SCAN_STATUS_DRV_NULL){
		USB_DMSG_1("bald_device_scan successful, %d\n", ret);
		return;
	}

	return;
}

//如果vbus为高并且device处于禁用模式，则允许加载usb audio
u32 hw_scan_is_allow_app_insmod_usb_audio(void)
{
	usb_board_info_t  *board_info = NULL;
//	usb_hw_scan_sys_t *hw_scan_sys = NULL;
	board_usb_port_t *usb_port = NULL;

	board_info 	= &(hw_usb_monitor_sys->board_info);
//	hw_scan_sys = &(hw_scan_info_global->hw_scan_sys);
	usb_port 	= &(board_info->usb_port.port[usb_mon_port_no]);

	if(USB_DETECT_TYPE_DP_DM != usb_port->detect_type)
	{
		if(USB_VBUS_VALID != __is_vbus_valid())
		{
			return X_FALSE;
		}
	}

	//if(X_FALSE == is_forbid_device_mode())
	//{
	//    return X_FALSE;
	//}

	return X_TRUE;
}

void usb_hw_scan_notify_standby(void)
{
	__here__;
	if(1 == host_trying)
	{
		host_scan_delay = HW_INSMOD_HOST_SCAN_DELAY;
	}

	{//notify stop device
		usb_monitor_info_t  *usb_monitor_info = usb_monitor_info_global;

		__wrn("usb_monitor_info->first_insmod_delay=%d\n", usb_monitor_info->first_insmod_delay);
		if(usb_monitor_info->first_insmod_delay > 0)
		{
			usb_monitor_info->first_insmod_delay = 0x10000;
		}
		__wrn("usb_monitor_info->first_insmod_delay=%d\n", usb_monitor_info->first_insmod_delay);
	}

}

void usb_hw_scan_end_host_scan(void)
{
	usb_board_info_t  *board_info = NULL;
//	usb_hw_scan_sys_t *hw_scan_sys = NULL;
	board_usb_port_t *usb_port = NULL;

	board_info 	= &(hw_usb_monitor_sys->board_info);
//	hw_scan_sys = &(hw_scan_info_global->hw_scan_sys);
	usb_port 	= &(board_info->usb_port.port[usb_mon_port_no]);

	if(USB_DETECT_TYPE_SWITCH_DPDM == usb_port->detect_type)
	{
		if(1 == host_trying)
		{
			extern s32 switch_dpdm_host_scan(usb_hw_scan_info_t *hw_scan_info);
			host_scan_delay = HW_INSMOD_HOST_SCAN_DELAY;
			switch_dpdm_host_scan(hw_scan_info_global);
		}
	}
}

void usb_hw_scan_end_device_scan(void)
{
	usb_board_info_t  *board_info = NULL;
//	usb_hw_scan_sys_t *hw_scan_sys = NULL;
	board_usb_port_t *usb_port = NULL;
	usb_hw_scan_info_t  *hw_scan_info = NULL;

	board_info 	= &(hw_usb_monitor_sys->board_info);
//	hw_scan_sys = &(hw_scan_info_global->hw_scan_sys);
	usb_port 	= &(board_info->usb_port.port[usb_mon_port_no]);
	hw_scan_info = hw_scan_info_global;

	if(USB_DETECT_TYPE_SWITCH_DPDM == usb_port->detect_type)
	{
		if(1 == device_trying)
		{
			hw_scan_info->usbd_insmod_delay = 0;
			forbid_wakeup_detect = 0;
			device_trying = 0;
		}
	}
}

/*
*******************************************************************************
*                     switch_dpdm_host_scan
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
static s32 switch_dpdm_host_scan(usb_hw_scan_info_t *hw_scan_info)
{
	usb_drv_state_t usb_drv = USB_DRV_IDLE;
	s32 ret = 0;
	s32 status = USB_SCAN_STATUS_DRV_NULL;

	USB_DMSG_1("host_scan: usb_drv=%d, host_trying=%d, peripheral_connect=%d, host_scan_delay=%d, host_delay=%d\n",
			   usb_drv, host_trying, peripheral_connect, host_scan_delay,host_delay);
	if(hw_usb_monitor_sys->board_info.usb_port.port[usb_mon_port_no].port_type == USB_PORT_TYPE_DEVICE){
		return USB_SCAN_STATUS_DRV_NULL;
	}

	if(host_delay_flag && (host_delay < HW_INSMOD_HOST_DELAY)){
		host_delay ++ ;
		return USB_SCAN_STATUS_DRV_NULL;
	}
	host_delay = 0;
	host_delay_flag = 0;

	usb_drv = get_usb_drv_status();

	if(device_trying){
			USB_DMSG_1("device is trying, can not try host\n");
			return USB_SCAN_STATUS_DRV_NULL;
		}



	/* 如果dp/dm=3时，去掉device禁用限制 */
//    if(usb_drv == USB_DRV_IDLE && (is_forbid_device_mode() == X_TRUE)){
 //       if(get_dp_dm_status() == 0x00){
 //           USB_DMSG_1("device is forbid and connect to pc, can not try host\n");
 //           return USB_SCAN_STATUS_DRV_NULL;
 //       }else if(get_dp_dm_status() == 0x03){
 //       	__msg("clear_forbid_device_mode...\n");
 //           clear_forbid_device_mode();
 //       }
 //   }

	usb_cattle = 0;

	if(usb_drv == USB_DRV_IDLE){
		if(UsbMon_IsDrvWork()){
			forbid_wakeup_detect = 1;
			__wrn("[usbm hwsc]: usb drv is working, can not to insmod other drv \n");
			return USB_SCAN_STATUS_DRV_WORKING;
		}

		/* 原则上主机是不允许被禁用的 */
		if(is_forbid_host_mode() == X_TRUE){
			forbid_wakeup_detect = 0;
			USB_DMSG_1("switch_dpdm_host_scan: usb_drv=idle, is_forbid_host_mode\n");
			return USB_SCAN_STATUS_HOST_FORBID;
		}

		/* enable hcd */
		if(host_trying == 0){

			USB_DMSG_1("begin try host...\n");
			__switch_dpdm(hw_scan_info, 1);

			forbid_wakeup_detect = 1;

			/* 初始化Host控制器 */
			ret = host_controller_init(hw_scan_info);
			if(ret != 0){
				__wrn("[usbm hwsc]: host_controller_init failed\n");
				goto err1;
			}

			/* 注册USB中断服务程序 */
			ret = esINT_InsISR(INTC_IRQNO_USB0, (__pISR_t)host_irq, NULL);
			if(ret != EPDK_OK){
				__wrn("ERR: reg isr fail\n");
				goto err2;
			}

			/* host start to work */
			ret = host_start(hw_scan_info);
			if(ret != EPDK_OK){
				__wrn("ERR: host_start failed\n");
				goto err3;
			}

			enable_usb_irq();
		}

		/* delay for host scan */
		if(!peripheral_connect && host_scan_delay < HW_INSMOD_HOST_SCAN_DELAY){
			USB_DMSG_1("host_scan_delay = %d\n", host_scan_delay);

			//print_all_usb_reg(esMEMS_GetIoVAByPA(USBC0_BASE, 0xffc), 0, 5, "host_scan_delay");

			forbid_wakeup_detect = 1;
			host_scan_delay ++;
			return USB_SCAN_STATUS_HOST_INSMOD_DELAY;
		}

		host_scan_delay = 0;
		forbid_wakeup_detect = 0;
		//__msg("@L%d(%s)\n", __LINE__, __FILE__);
		__dump_reg();
		//__msg("@L%d(%s)\n", __LINE__, __FILE__);
		/* disable hcd */
		disable_usb_irq();
		host_stop(hw_scan_info);
		esINT_UniISR(INTC_IRQNO_USB0, (__pISR_t)host_irq);
		host_controller_exit(hw_scan_info);
		//__msg("@L%d(%s)\n", __LINE__, __FILE__);
		__dump_reg();
	   // __msg("@L%d(%s)\n", __LINE__, __FILE__);
		if(peripheral_connect){
			USB_DMSG_1("usb_drv=host, hw_insmod_host\n");
			set_forbid_device_mode();
			hw_insmod_host();
			status = USB_SCAN_STATUS_HOST_INSMOD;
			peripheral_connect = 0;
		}else{
			USB_DMSG_1("host try fail...\n");
			host_delay_flag = 1;
		}
	}

	return status;

err3:
	esINT_UniISR(INTC_IRQNO_USB0, (__pISR_t)host_irq);

err2:
	host_controller_exit(hw_scan_info);

err1:
	forbid_wakeup_detect = 0;

	return status;
}

/*
*******************************************************************************
*                     switch_dpdm_device_scan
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
static s32 switch_dpdm_device_scan(usb_hw_scan_info_t *hw_scan_info)
{
	usb_drv_state_t usb_drv = USB_DRV_IDLE;
	s32 status = USB_SCAN_STATUS_DRV_NULL;
	usb_hw_scan_sys_t *hw_scan_sys 	= &(hw_scan_info_global->hw_scan_sys);

	if(hw_usb_monitor_sys->board_info.usb_port.port[usb_mon_port_no].port_type == USB_PORT_TYPE_HOST){
		return USB_SCAN_STATUS_DRV_NULL;
	}

	if(host_trying){
		USB_DMSG_1("host is trying, can not try device\n");
		return USB_SCAN_STATUS_DRV_NULL;
	}

	clear_forbid_host_mode();

	usb_drv = get_usb_drv_status();

	host_scan_delay = 0;
	peripheral_connect = 0;

	USB_DMSG_1("dev_scan: usb_drv = %d, device_trying = %d, usbd_insmod_delay = %d\n",
			   usb_drv,  device_trying, hw_scan_info->usbd_insmod_delay);

	switch(usb_drv){
		case USB_DRV_IDLE:
			if(UsbMon_IsDrvWork()){
				forbid_wakeup_detect = 1;
				__wrn("[usbm hwsc]: usb drv is working, can not to insmod other drv \n");
				return USB_SCAN_STATUS_DRV_WORKING;
			}

			if(USB_VBUS_VALID ==  hw_scan_sys->old_detvbus_state){
				if(is_forbid_device_mode() == X_TRUE){
					forbid_wakeup_detect = 0;
					USB_DMSG_1("switch_dpdm_device_scan: usb_drv=idle, is_forbid_device_mode\n");
					return USB_SCAN_STATUS_DEVICE_FORBID;
				}

				if(is_stop_usb_monitor){
					forbid_wakeup_detect = 0;
					USB_DMSG_1("not allow usb,monitor trying to stop...\n");
					return USB_SCAN_STATUS_DEVICE_FORBID;
				}

				/* delay for device scan */
				if(hw_scan_info->usbd_insmod_delay < HW_INSMOD_USBD_DELAY){
					USB_DMSG_1("switch_dpdm_device_scan: usbd_insmod_delay = %d\n", hw_scan_info->usbd_insmod_delay);

					device_trying = 1;
					hw_scan_info->usbd_insmod_delay++;
					forbid_wakeup_detect = 1;
					return USB_SCAN_STATUS_DEVICE_INSMOD_DELAY;
				}

				hw_scan_info->usbd_insmod_delay = 0;
				forbid_wakeup_detect = 0;
				device_trying = 0;

				 __switch_dpdm(hw_scan_info, 0);
				hw_insmod_device();
				host_delay_flag = 0;
				status = USB_SCAN_STATUS_DEVICE_INSMOD;
			}else{
				usb_cattle = 1;
				forbid_wakeup_detect = 0;
				device_trying = 0;
				hw_scan_info->usbd_insmod_delay = 0;
			}
		break;

		case USB_DEVICE_DRV:
			if(USB_VBUS_INVALID == hw_scan_sys->last_detvbus_state){
				clear_forbid_host_mode();
				//USB_DMSG_1("clear_forbid_device_mode...\n");
				//clear_forbid_device_mode();

				hw_rmmod_device();
			}
		break;

		case USB_HOST_DRV:
		break;

		default:
			__wrn("ERR: unkown usb_drv(%d)\n", usb_drv);
	}

	return status;
}

/*
*******************************************************************************
*                     switch_dpdm_audio_device_scan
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
static s32 switch_dpdm_audio_device_scan(usb_hw_scan_info_t *hw_scan_info)
{
	usb_drv_state_t usb_drv = USB_DRV_IDLE;
	s32 status = USB_SCAN_STATUS_DRV_NULL;
	usb_hw_scan_sys_t *hw_scan_sys 	= &(hw_scan_info_global->hw_scan_sys);

//	if(hw_usb_monitor_sys->board_info.usb_port.port[usb_mon_port_no].port_type == USB_PORT_TYPE_HOST){
//		return USB_SCAN_STATUS_DRV_NULL;
//	}

	if(host_trying){
		USB_DMSG_1("host is trying, can not try device\n");
		return USB_SCAN_STATUS_DRV_NULL;
	}

	clear_forbid_host_mode();

	usb_drv = get_usb_drv_status();

	host_scan_delay = 0;
	peripheral_connect = 0;

	USB_DMSG_1("dev_scan: usb_drv = %d, device_trying = %d, usbd_insmod_delay = %d\n",
			   usb_drv,  device_trying, hw_scan_info->usbd_insmod_delay);

	switch(usb_drv){
		case USB_DRV_IDLE:
			//will not run here
			__err("never run here...\n");
		break;

		case USB_DEVICE_DRV:
			//will not run here
			__err("never run here...\n");
		break;

		case USB_HOST_DRV:
			//will not run here
			__err("never run here...\n");
		break;

		case USB_AUDIO_DRV:
			if(USB_VBUS_INVALID == hw_scan_sys->last_detvbus_state){
				clear_forbid_host_mode();
				USB_DMSG_1("clear_forbid_device_mode...\n");
				clear_forbid_device_mode();

				hw_rmmod_usb_audio_device();
			}
		break;
        case  USB_HID_DRV:
            if (USB_VBUS_INVALID == hw_scan_sys->last_detvbus_state)
            {
                clear_forbid_host_mode();
                USB_DMSG_1("clear_forbid_device_mode...");
                clear_forbid_device_mode();
                hw_rmmod_usb_hid_device();
            }
            break;
		default:
			__wrn("ERR: unkown usb_drv(%d)\n", usb_drv);
	}

	return status;
}


/*
*******************************************************************************
*                     switch_dpdm_null_scan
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
static void switch_dpdm_null_scan(usb_hw_scan_info_t *hw_scan_info)
{
	s32 ret = 1;

	ret = switch_dpdm_host_scan(hw_scan_info);
	if(ret != USB_SCAN_STATUS_DRV_NULL){
		USB_DMSG_1("switch_dpdm_host_scan successful, %d\n", ret);
		return;
	}

	ret = switch_dpdm_device_scan(hw_scan_info);
	if(ret != USB_SCAN_STATUS_DRV_NULL){
		USB_DMSG_1("switch_dpdm_device_scan successful, %d\n", ret);
		return;
	}

	return;
}

/*
*******************************************************************************
*                     switch_dpdm_hw_scan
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
static void switch_dpdm_hw_scan(usb_hw_scan_info_t *hw_scan_info)
{
	usb_drv_state_t usb_drv = USB_DRV_IDLE;
	usb_hw_scan_sys_t *hw_scan_sys 	= &(hw_scan_info_global->hw_scan_sys);

	usb_drv = get_usb_drv_status();
	__is_vbus_valid();//update vubs state

	USB_DMSG_1("switch_dpdm_hw_scan: usb_drv = %d, dev_forbid = %d, host_forbid = %d, forbid_wakeup_detect = %d\n",
			   usb_drv, is_forbid_device_mode(), is_forbid_host_mode(), forbid_wakeup_detect);

	USB_DMSG_1(" hw_scan_sys->last_detvbus_state = %d, hw_scan_sys->old_detvbus_state=%d\n",  hw_scan_sys->last_detvbus_state,  hw_scan_sys->old_detvbus_state);

	if(USB_VBUS_VALID ==  hw_scan_sys->old_detvbus_state
		&& USB_VBUS_INVALID == hw_scan_sys->last_detvbus_state)
	{
		USB_DMSG_1("clear_forbid_device_mode...\n");
		clear_forbid_device_mode();

		if(USB_DRV_IDLE == usb_drv)
		{
			__s32 cnt;

			cnt = (__s32)HW_INSMOD_HOST_SCAN_DELAY-9*100/DEVMONITOR_TIME_PERIOD-5;

			if(cnt < 0)
			{
				host_scan_delay = HW_INSMOD_HOST_SCAN_DELAY;
			}
			else
			{
				host_scan_delay = cnt;
			}
		}
	}
	else if(USB_VBUS_INVALID ==  hw_scan_sys->old_detvbus_state
		&& USB_VBUS_VALID == hw_scan_sys->last_detvbus_state)
	{
		USB_DMSG_1("set_forbid_device_mode...\n");
		set_forbid_device_mode();
	}

	switch(usb_drv){
		case USB_DRV_IDLE:
			switch_dpdm_null_scan(hw_scan_info);
		break;

		case USB_DEVICE_DRV:
			clear_forbid_host_mode();
			switch_dpdm_device_scan(hw_scan_info);
		break;

		case USB_HOST_DRV:
			//__msg("clear_forbid_device_mode...\n");
			//clear_forbid_device_mode();
			//switch_dpdm_host_scan(hw_scan_info);
		break;

		case USB_AUDIO_DRV:
			switch_dpdm_audio_device_scan(hw_scan_info);
		break;
        case USB_HID_DRV:
            switch_dpdm_audio_device_scan(hw_scan_info);
            break;

		default:
			__wrn("ERR: unkown usb_drv(%d)\n", usb_drv);
	}

	return;
}

/*
*******************************************************************************
*                     bald_hw_scan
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
static void bald_hw_scan(usb_hw_scan_info_t *hw_scan_info)
{
	usb_drv_state_t usb_drv = USB_DRV_IDLE;

	usb_drv = get_usb_drv_status();

	USB_DMSG_1("bald_hw_scan: usb_drv = %d, dev_forbid = %d, host_forbid = %d\n",
			   usb_drv, is_forbid_device_mode(), is_forbid_host_mode());

	USB_DMSG_1("bald_hw_scan: forbid_wakeup_detect = %d\n",
			   forbid_wakeup_detect);

	switch(usb_drv){
		case USB_DRV_IDLE:
			bald_null_scan(hw_scan_info);
		break;

		case USB_DEVICE_DRV:
			clear_forbid_host_mode();
			bald_device_scan(hw_scan_info);
		break;

		case USB_HOST_DRV:
			clear_forbid_device_mode();
			//bald_host_scan(hw_scan_info);
		break;

		default:
			__wrn("ERR: unkown usb_drv(%d)\n", usb_drv);
	}

	return;
}

/*
*******************************************************************************
*                     usb_hw_scan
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
void usb_hw_scan(usb_hw_scan_info_t *hw_scan_info)
{
	__usb_hw_scan(hw_scan_info);
}

/*
*******************************************************************************
*                     usb_hw_scan_init
*
* Description:
*    根据方案信息初始化USB硬件和查询USB的变化
* Parameters:
*    hw_scan_info 	 :  input.  hw_scan总的数据结构
*    usb_monitor_sys :  input.  usb_monitor用到的系统资源
* Return value:
*    x_ok  	:  success
*    x_fail :  fail
* note:
*
*******************************************************************************
*/
s32 usb_hw_scan_init(usb_hw_scan_info_t *hw_scan_info, usb_monitor_sys_t *usb_monitor_sys)
{
	usb_board_info_t  *board_info = NULL;
	usb_hw_scan_sys_t *hw_scan_sys = NULL;
	board_usb_port_t *usb_port = NULL;
	bsp_usbc_t usbc;
	__u32 i = 0;

	//--<1>--init
	hw_scan_info_global 	= hw_scan_info;
	hw_usb_monitor_sys  	= usb_monitor_sys;
	usb_cattle 				= 0;
	forbid_wakeup_detect 	= 0;

	/* 初始化USBC_init的参数 */
	eLIBs_memset(&usbc, 0, sizeof(bsp_usbc_t));
	for(i = 0; i < USBC_MAX_CTL_NUM; i++){
		usbc.usbc_info[i].num = i;

		switch(i){
			case 0:
				usbc.usbc_info[i].base = (__u32)esMEMS_GetIoVAByPA(USBC0_BASE, 0xffc);
			break;

			case 1:
				usbc.usbc_info[i].base = (__u32)esMEMS_GetIoVAByPA(USBC1_BASE, 0xffc);
			break;

			case 2:
				usbc.usbc_info[i].base = (__u32)esMEMS_GetIoVAByPA(USBC2_BASE, 0xffc);
			break;

			default:
				__wrn("ERR: unkown cnt(%d)\n", i);
				usbc.usbc_info[i].base = 0;
		}
	}
	usbc.sram_base = (__u32)esMEMS_GetIoVAByPA(0x01c00000, 0xfc);

	USBC_init(&usbc);
	UsbMon_bsp_hdle0 = USBC_open_otg(usb_mon_port_no);
	if(UsbMon_bsp_hdle0 == NULL){
		__wrn("ERR: usb_hw_scan_init: open usb bsp failed\n");
		return X_FAIL;
	}

	board_info 	= &(hw_usb_monitor_sys->board_info);
	hw_scan_sys = &(hw_scan_info_global->hw_scan_sys);
	usb_port 	= &(board_info->usb_port.port[usb_mon_port_no]);

	hw_scan_sys->old_detvbus_state = USB_VBUS_INVALID;
	hw_scan_sys->old_id_state      = USB_DEVICE_MODE;

	usb_wakeup_change_detect_enable();

	//--<2>--init hardware
	//dp/dm pull up enable, avalid select UTMI_VBUS
	USBC_SetWakeUp_Default(UsbMon_bsp_hdle0);
	USBC_EnableDpDmPullUp(UsbMon_bsp_hdle0);
	USBC_A_valid_InputSelect(UsbMon_bsp_hdle0, USBC_A_VALID_SOURCE_UTMI_VBUS);

	USBC_PHY_SetCommonConfig();
	USBC_PHY_SetPrivateConfig(UsbMon_bsp_hdle0);

	//--<3>--usb_hw_scan
	USBC_EnableIdPullUp(UsbMon_bsp_hdle0);

	USB_DMSG_1("usb_port->port_type = %d, usb_port->detect_type = %d\n",
		  usb_port->port_type, usb_port->detect_type);

	switch(usb_port->scan_delay){
		case 0:
		{
			HW_INSMOD_HOST_SCAN_DELAY = 3*100/DEVMONITOR_TIME_PERIOD;
		}
		break;

		case 1:
		{
			HW_INSMOD_HOST_SCAN_DELAY = 6*100/DEVMONITOR_TIME_PERIOD;
		}
		break;

		case 2:
		{
			HW_INSMOD_HOST_SCAN_DELAY = 9*100/DEVMONITOR_TIME_PERIOD;
		}
		break;

		case 3:
		{
			HW_INSMOD_HOST_SCAN_DELAY = 15*100/DEVMONITOR_TIME_PERIOD;
		}
		break;

		case 4:
		{
			HW_INSMOD_HOST_SCAN_DELAY = 20*100/DEVMONITOR_TIME_PERIOD;
		}
		break;

		case 5:
		{
			HW_INSMOD_HOST_SCAN_DELAY = 25*100/DEVMONITOR_TIME_PERIOD;
		}
		break;

		case 6:
		{
			HW_INSMOD_HOST_SCAN_DELAY = 30*100/DEVMONITOR_TIME_PERIOD;
		}
		break;

		case 7:
		{
			HW_INSMOD_HOST_SCAN_DELAY = 60*100/DEVMONITOR_TIME_PERIOD;
		}
		break;

		default:
			HW_INSMOD_HOST_SCAN_DELAY = 3*100/DEVMONITOR_TIME_PERIOD;
			__wrn("ERR: unkown scan_delay(%x)\n", usb_port->scan_delay);
	}

	switch(usb_port->port_type){
		case USB_PORT_TYPE_OTG:
			switch(usb_port->detect_type){
				case USB_DETECT_TYPE_VBUS_ID:
				{
					__u32 need_pull_pio = 1;

					if(usb_port->id.valid == 0 || usb_port->det_vbus.valid == 0){
						__err("ERR: usb detect type is id/vbus, but id/bus pin is invalid\n");
						return X_FAIL;
					}

					/* 如果id和vbus的pin相同, 就不需要拉pio了 */
					if(usb_port->id.gpio_set.port_num == usb_port->det_vbus.gpio_set.port_num){
						need_pull_pio = 0;
					}

					//id
					switch(usb_port->id.group_type){
						case GROUP_TYPE_PIO:
						{
							hw_scan_sys->usb_id_pin_hdle = esPINS_PinGrpReq(&usb_port->id.gpio_set, 1);
							if(hw_scan_sys->usb_id_pin_hdle == NULL){
								__wrn("ERR : get id hdle failed\n");
								return X_FAIL;
							}

							esPINS_SetPinIO(hw_scan_sys->usb_id_pin_hdle, 0, 0);

							if(hw_scan_sys->usb_id_pin_hdle && need_pull_pio){
								esPINS_SetPinPull(hw_scan_sys->usb_id_pin_hdle, 1, 0);
							}
						}
						break;

						case GROUP_TYPE_P1:
							hw_scan_sys->usb_id_pin_hdle = (__hdle)eLIBs_fopen("b:\\HID\\POWER", "r+");;
							if(hw_scan_sys->usb_id_pin_hdle == NULL){
								__wrn("ERR : get vbus hdle failed\n");
								return X_FAIL;
							}
						break;

						default:
							__wrn("ERR: unkown id group_type(%x)\n", usb_port->id.group_type);
							return -1;
					}

					//vbus
					switch(usb_port->det_vbus.group_type){
						case GROUP_TYPE_PIO:
						{
							hw_scan_sys->usb_vbus_pin_hdle = esPINS_PinGrpReq(&usb_port->det_vbus.gpio_set, 1);
							if(hw_scan_sys->usb_vbus_pin_hdle == NULL){
								__wrn("ERR : get vbus hdle failed\n");
								return X_FAIL;
							}

							esPINS_SetPinIO(hw_scan_sys->usb_vbus_pin_hdle, 0, 0);

							if(hw_scan_sys->usb_vbus_pin_hdle && need_pull_pio){
								esPINS_SetPinPull(hw_scan_sys->usb_vbus_pin_hdle, 1, 0);
							}
						}
						break;

						case GROUP_TYPE_P1:
							hw_scan_sys->usb_vbus_pin_hdle = (__hdle)eLIBs_fopen("b:\\HID\\POWER", "r+");;
							if(hw_scan_sys->usb_vbus_pin_hdle == NULL){
								__wrn("ERR : get vbus hdle failed\n");
								return X_FAIL;
							}
						break;

						default:
							__wrn("ERR: unkown vbus group_type(%x)\n", usb_port->det_vbus.group_type);
							return -1;
					}

					__usb_hw_scan = vbus_id_hw_scan;
				}
				break;

				case USB_DETECT_TYPE_DP_DM:
					__usb_hw_scan = dp_dm_hw_scan;
				break;

				case USB_DETECT_TYPE_ID_DP_DM:
				{

					__u32 need_pull_pio = 1;

					if(usb_port->id.valid == 0 ){
						__err("ERR: usb detect type is id, but id pin is invalid\n");
						return X_FAIL;
					}

					//id
					switch(usb_port->id.group_type){
						case GROUP_TYPE_PIO:
						{
							hw_scan_sys->usb_id_pin_hdle = esPINS_PinGrpReq(&usb_port->id.gpio_set, 1);
							if(hw_scan_sys->usb_id_pin_hdle == NULL){
								__wrn("ERR : get id hdle failed\n");
								return X_FAIL;
							}

							esPINS_SetPinIO(hw_scan_sys->usb_id_pin_hdle, 0, 0);

							if(hw_scan_sys->usb_id_pin_hdle && need_pull_pio){
								esPINS_SetPinPull(hw_scan_sys->usb_id_pin_hdle, 1, 0);
							}
						}
						break;

						case GROUP_TYPE_P1:
							hw_scan_sys->usb_id_pin_hdle = (__hdle)eLIBs_fopen("b:\\HID\\POWER", "r+");;
							if(hw_scan_sys->usb_id_pin_hdle == NULL){
								__wrn("ERR : get id hdle failed\n");
								return X_FAIL;
							}
						break;

						default:
							__wrn("ERR: unkown id group_type(%x)\n", usb_port->id.group_type);
							return -1;
					}
					__usb_hw_scan = id_dp_dm_hw_scan;

				}
				break;

				case USB_DETECT_TYPE_BALD:
				{
					__usb_hw_scan = bald_hw_scan;
				}
				break;

				case USB_DETECT_TYPE_SWITCH_DPDM:
				{
					__usb_hw_scan = switch_dpdm_hw_scan;

					//vbus
					if(GROUP_TYPE_PIO == usb_port->det_vbus.group_type
						&&usb_port->det_vbus.gpio_set.port)
					{
						hw_scan_sys->usb_vbus_pin_hdle = esPINS_PinGrpReq(&usb_port->det_vbus.gpio_set, 1);
					}
					else
					{
						hw_scan_sys->usb_vbus_pin_hdle = NULL;
					}

					//__msg("hw_scan_sys->usb_vbus_pin_hdle=%x\n", hw_scan_sys->usb_vbus_pin_hdle);
					if(hw_scan_sys->usb_vbus_pin_hdle == NULL){
						__wrn("ERR : get vbus hdle failed\n");
						//return X_FAIL;
					}

					if(hw_scan_sys->usb_vbus_pin_hdle)
					{
						esPINS_SetPinIO(hw_scan_sys->usb_vbus_pin_hdle, 0, 0);
						esPINS_SetPinPull(hw_scan_sys->usb_vbus_pin_hdle, 1, 0);
					}

					if(GROUP_TYPE_PIO == usb_port->switch_dpdm.group_type
						&&usb_port->switch_dpdm.gpio_set.port)
					{
						hw_scan_sys->switch_dpdm_pin_hdle = esPINS_PinGrpReq(&usb_port->switch_dpdm.gpio_set, 1);
					}
					else
					{
						hw_scan_sys->switch_dpdm_pin_hdle = NULL;
					}
					__msg("hw_scan_sys->switch_dpdm_pin_hdle=%x\n", hw_scan_sys->switch_dpdm_pin_hdle);
					if(hw_scan_sys->switch_dpdm_pin_hdle == NULL){
						__wrn("ERR : get switch_dpdm hdle failed\n");
						//return X_FAIL;
					}

					if(hw_scan_sys->switch_dpdm_pin_hdle)
					{
						esPINS_SetPinIO(hw_scan_sys->switch_dpdm_pin_hdle, 1, 0);
						esPINS_SetPinPull(hw_scan_sys->switch_dpdm_pin_hdle, 1, 0);
						esPINS_WritePinData(hw_scan_sys->switch_dpdm_pin_hdle, 0, 0);
					}
				}
				break;

				default:
					__wrn("ERR: unkown detect_type(%x)\n", usb_port->detect_type);
					__usb_hw_scan = invalid_usb_hw_scan;
			}
		break;

		case USB_PORT_TYPE_HOST:  /* host only */
			__wrn("usb monitor do not use hardware scan\n");
			if(usb_port->detect_type == USB_DETECT_TYPE_BALD)
			{
				__usb_hw_scan = bald_hw_scan;
			}
			else if(usb_port->detect_type == USB_DETECT_TYPE_SWITCH_DPDM)
			{
				__usb_hw_scan = switch_dpdm_hw_scan;
			}
			else
			{
				__usb_hw_scan = null_hw_scan;
			}
		break;

		case USB_PORT_TYPE_DEVICE:  /* device only */
			__usb_hw_scan = dp_dm_hw_scan;
		break;

		default:
			__wrn("ERR: unkown port_type(%x)\n", usb_port->port_type);
			__usb_hw_scan = invalid_usb_hw_scan;
	}

	return X_OK;
}

/*
*******************************************************************************
*                     usb_hw_scan_exit
*
* Description:
*    根据方案信息初始化USB硬件和查询USB的变化
* Parameters:
*    hw_scan_info 	 :  input.  hw_scan总的数据结构
*    usb_monitor_sys :  input.  usb_monitor用到的系统资源
* Return value:
*    x_ok  	:  success
*    x_fail :  fail
* note:
*
*******************************************************************************
*/
s32 usb_hw_scan_exit(usb_hw_scan_info_t *hw_scan_info, usb_monitor_sys_t *usb_monitor_sys)
{
	usb_board_info_t  *board_info = NULL;
	usb_hw_scan_sys_t *hw_scan_sys = NULL;
	s32 ret = 0;
	board_usb_port_t *usb_port = NULL;

	board_info  = &(usb_monitor_sys->board_info);
	hw_scan_sys = &(hw_scan_info->hw_scan_sys);
	usb_port 	= &(board_info->usb_port.port[usb_mon_port_no]);

	__err("will not run here...");
	//--<1>--free pio
	USBC_DisableIdPullUp(UsbMon_bsp_hdle0);
	switch(usb_port->port_type){
		case USB_PORT_TYPE_OTG:
			switch(usb_port->detect_type){
				case USB_DETECT_TYPE_VBUS_ID:
				{
					//id
					if(hw_scan_sys->usb_id_pin_hdle){
						switch(usb_port->id.group_type){

							case GROUP_TYPE_PIO:
							{
								__hdle pin_hdle = (__hdle)hw_scan_sys->usb_id_pin_hdle;

								ret = esPINS_PinGrpRel(pin_hdle , 0);
								if(ret < 0){
									__wrn("ERR : free id hdle failed\n");
									return -1;
								}
							}
							break;

							case GROUP_TYPE_P1:
							{
								ES_FILE *pfile = (ES_FILE *)hw_scan_sys->usb_id_pin_hdle;

								ret = eLIBs_fclose(pfile);
								if(ret == EPDK_FAIL){
									__wrn("ERR: eLIBs_fclose failed\n");
									return -1;
								}
							}
							break;

							default:
								__wrn("ERR: unkown id group_type(%x)\n", usb_port->id.group_type);
								return -1;
						}
					}

					//vbus
					if(hw_scan_sys->usb_vbus_pin_hdle){
						switch(usb_port->det_vbus.group_type){
							case GROUP_TYPE_PIO:
							{
								__hdle pin_hdle = (__hdle)hw_scan_sys->usb_vbus_pin_hdle;

								ret = esPINS_PinGrpRel(pin_hdle , 0);
								if(ret < 0){
									__wrn("ERR : free id hdle failed\n");
									return -1;
								}
							}
							break;

							case GROUP_TYPE_P1:
							{
								ES_FILE *pfile = (ES_FILE *)hw_scan_sys->usb_vbus_pin_hdle;

								ret = eLIBs_fclose(pfile);
								if(ret == EPDK_FAIL){
									__wrn("ERR: eLIBs_fclose failed\n");
									return -1;
								}
							}
							break;

							default:
								__wrn("ERR: unkown vbus group_type(%x)\n", usb_port->det_vbus.group_type);
								return -1;
						}
					}
				}
				break;

				case USB_DETECT_TYPE_DP_DM:
					//nothing to do
				break;

				default:
					__wrn("ERR: unkown detect_type(%x)\n", usb_port->detect_type);
			}
		break;

		case USB_PORT_TYPE_HOST:  /* host only */
			//nothing to do
		break;

		case USB_PORT_TYPE_DEVICE:  /* device only */
			//nothing to do
		break;

		default:
			__wrn("ERR: unkown port_type(%x)\n", usb_port->port_type);
	}

	usb_wakeup_change_detect_disable();
	USBC_SetWakeUp_Default(UsbMon_bsp_hdle0);

	//--<2>--free source
	hw_scan_info_global 	= NULL;
	hw_usb_monitor_sys  	= NULL;
	usb_cattle 				= 0;
	forbid_wakeup_detect 	= 0;

	//--<3>--close bsp
	USBC_close_otg(UsbMon_bsp_hdle0);

	return X_OK;
}







