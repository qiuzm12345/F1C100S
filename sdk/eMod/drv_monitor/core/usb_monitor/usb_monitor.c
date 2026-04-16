/*
********************************************************************************************************************
*                                              usb_monitor
*
*                              (c) Copyright 2007-2009, javen.China
*										All	Rights Reserved
*
* File Name 	: usb_monitor.c
*
* Author 		: javen
*
* Version 		: 1.0
*
* Date 			: 2009.05.27
*
* Description 	:
*
* History 		: hotplug的timer周期为200ms。
*
********************************************************************************************************************
*/

#include    "usb_monitor_private.h"
#include    "usb_monitor.h"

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

#if 0
static void __dump_reg(void)
{
#if 0
	__s32 i;
	__s32 n;
	_intc_private_regs_t* p;

	eLIBs_printf("@L%d(%s)\n", __LINE__, __FILE__);
	n= sizeof(_intc_private_regs_t)/sizeof(__u32);
	for(i = 0 ; i < n ; i++)
	{
		eLIBs_printf("addr=0x%x, val=0x%x\n", i*4+CSP_INT_PHY_ADDR_BASE,  *(volatile __u32*)(CSP_INT_PHY_ADDR_BASE+i*4));
	}
	eLIBs_printf("@L%d(%s)\n", __LINE__, __FILE__);
#else	
	return ;
#endif
}
#endif

//----------------------------------------------------------
// 全局变量区
//----------------------------------------------------------
usb_monitor_info_t  *usb_monitor_info_global = NULL;
u32  monitormsg = 0;         //usb_monitor消息
u32  usbd_info = 0;          //获得当前usbd的信息
usbm_usbh_insmod_t  HostInsmod = USBH_INSMOD_FAIL;         //host的加载情况
u32  usbh_msc_dev_reg = 0;
u8   usb_monitor_is_work = 0;
u8   is_stop_usb_monitor = 0;
u8   msg_wakeup_usb = 0;
u8   is_app_install_host = 0;               //是否有app命令来加载host
u32  UsbMon_IsUsbhWork = 0;
u32  UsbMon_IsUsbAudioWork = 0;

static __u32 host1_work_status = 0;  /* 控制器1的工作状态 */
static __u32 host2_work_status = 0;  /* 控制器1的工作状态 */

extern u8 usb_cattle;
extern u8 device_mode_insmod_host;
u32 usb_mon_port_no = 0;
__s32 flag_speed = 0;                /* host 加载速度 */

extern u32 host_trying ;         /* flag. USB host正在尝试识别外设   */
extern u32 device_trying ;       /* flag. device正在尝试连接电脑     */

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
void set_usb_monitormsg(u8 bit)
{
	s32 cpu_sr = 0;

	__inf("set_bit: %d\n", bit);


	ENTER_CRITICAL(cpu_sr);
	msg_wakeup_usb = 1;

	if((bit == USB_MONITOR_APP_INSMOD_USBH) || (bit == USB_MONITOR_TV_INSMOD_USBH)){
		HostInsmod = USBH_INSMOD_BUSY;
		is_app_install_host = 1;
	}

	if(bit == USB_MONITOR_USBD_RESET){
		if(usb_monitor_info_global->msg_center_info.usb_monitor_msg.usbd_suspend){
			usb_monitor_info_global->msg_center_info.usb_monitor_msg.usbd_suspend = 0;
			goto End;
		}else if(test_bit(monitormsg, USB_MONITOR_USBD_SUSPEND)){
			clear_bit(monitormsg, USB_MONITOR_USBD_SUSPEND);
			goto End;
		}
	}

	set_bit(monitormsg, bit);

End:
	EXIT_CRITICAL(cpu_sr);

	return;
}

void add_usbd_support_mode(__s32 Aux)
{
	__wrn("add_usbd_support_mode test\n");
	__wrn("usb_monitor_info_global->msg_center_info.tv_mode=%d\n", usb_monitor_info_global->msg_center_info.tv_mode);
	__wrn("%s,Aux=%d,0x%x\n",__FUNCTION__,Aux,(usb_monitor_info_global->msg_center_info.usbd_support_mode));
	usb_atomic_set_bit(Aux,(u32 *)&(usb_monitor_info_global->msg_center_info.usbd_support_mode));
	__wrn("%s,Aux=%d,0x%x\n",__FUNCTION__,Aux,(usb_monitor_info_global->msg_center_info.usbd_support_mode));
	__wrn("usb_monitor_info_global->msg_center_info.tv_mode=%d\n", usb_monitor_info_global->msg_center_info.tv_mode);
}

int test_usbd_support_mode(__s32 Aux)
{
	//__wrn("%s,Aux=%d,udisk_support_mode=0x%x\n",__FUNCTION__,Aux,usb_monitor_info_global->msg_center_info.usbd_support_mode);
	return  usb_atomic_test_bit(Aux,(u32*)&(usb_monitor_info_global->msg_center_info.usbd_support_mode));
}

/*
**********************************************************************************************************************
*                       __get_usb_monitormsg
*
* Description:
*     获得当前所有的usb_monitor消息，并且清空。
* Arguments  :
*
* Returns    :
*
* Notes      :
*
**********************************************************************************************************************
*/
u32 __get_usb_monitormsg(u8 bit)
{
	u32  ret = 0;
	s32  cpu_sr = 0;

	ENTER_CRITICAL(cpu_sr);
	msg_wakeup_usb = 0;
	ret = test_bit(monitormsg, bit);
	EXIT_CRITICAL(cpu_sr);

	return ret;
}

/*
**********************************************************************************************************************
*                       get_usb_monitormsg
*
* Description:
*     获得当前所有的usb_monitor消息，并且清空。
* Arguments  :
*
* Returns    :
*
* Notes      :
*
**********************************************************************************************************************
*/
u32 get_usb_monitormsg(u8 bit)
{
	u32  ret = 0;
	s32  cpu_sr = 0;

	ENTER_CRITICAL(cpu_sr);
	msg_wakeup_usb = 0;
	ret = test_bit(monitormsg, bit);
	clear_bit(monitormsg, bit);
	EXIT_CRITICAL(cpu_sr);

	return ret;
}

u32 clear_usb_monitormsg(void)
{
	s32  cpu_sr = 0;

	ENTER_CRITICAL(cpu_sr);
	monitormsg = 0;
	EXIT_CRITICAL(cpu_sr);

	return 0;
}

/*
**********************************************************************************************************************
*                                               GetUsbStatus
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
u32 GetUsbStatus(void)
{
	return usbd_info;
}

/*
**********************************************************************************************************************
*                                               GetHostInsmod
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
u32 GetHostInsmod(void)
{
	return (u32)HostInsmod;
}

void set_usbh_msc_dev_reg(u32 msg)
{
	s32 cpu_sr = 0;

	ENTER_CRITICAL(cpu_sr);
	msg_wakeup_usb = 1;
	usbh_msc_dev_reg = msg;
	EXIT_CRITICAL(cpu_sr);

	return;
}

s32 get_usbh_msc_dev_reg(void)
{
	msg_wakeup_usb = 0;
	return usbh_msc_dev_reg;
}

void set_UsbMon_IsUsbhWork(u32 msg)
{
	s32 cpu_sr = 0;

	ENTER_CRITICAL(cpu_sr);
	msg_wakeup_usb = 1;
	UsbMon_IsUsbhWork = msg;
	EXIT_CRITICAL(cpu_sr);

	return;
}

u32 get_UsbMon_IsUsbhWork(void)
{
//    msg_wakeup_usb = 0;
	return UsbMon_IsUsbhWork;
}

void set_UsbMon_IsUsbAudioWork(u32 msg)
{
	s32 cpu_sr = 0;

	ENTER_CRITICAL(cpu_sr);
	msg_wakeup_usb = 1;
	UsbMon_IsUsbAudioWork = msg;
	EXIT_CRITICAL(cpu_sr);

	return;
}

u32 get_UsbMon_IsUsbAudioWork(void)
{
//    msg_wakeup_usb = 0;
	return UsbMon_IsUsbAudioWork;
}


/* 停止usb_monitor */
s32 stop_usb_monitor(void)
{
	//set_forbid_device_mode();//bayden

	//usb monitor没有工作的时候，就可以停止
	__wrn("usb_monitor_is_work=%d\n", usb_monitor_is_work);
	if(!usb_monitor_is_work){
		is_stop_usb_monitor = 1;
		usb_wakeup_detect();
		return EPDK_OK;
	}else{
		usb_hw_scan_notify_standby();
		return EPDK_FAIL;
	}
}

s32 start_usb_monitor(void)
{
	is_stop_usb_monitor = 0;

	return EPDK_OK;
}

/* 获得USB充电的来源 */
u32 get_usb_charge_source(void)
{
	return usb_cattle;
}

u32 UsbMonGetCurrentPort(void)
{
	return usb_mon_port_no;
}

u32 UsbMon_IsNeedAppInsmodUsbh(void)
{
	return EPDK_FALSE;
}

void insmod_host_driver_cmd(__u32 usbc_no)
{
	insmod_host_driver(usbc_no, 1);
}

void rmmod_host_driver_cmd(__u32 usbc_no)
{
	rmmod_host_driver(usbc_no, 1);
}

/*
*******************************************************************************
*                     SetHostWorkStatus
*
* Description:
*    设置 Host Driver 的工作状态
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
void SetHostWorkStatus(__u32 usbc_no, __u32 msg)
{
	s32 cpu_sr = 0;

	ENTER_CRITICAL(cpu_sr);
	msg_wakeup_usb = 1;
	if(usbc_no == 1){
		host1_work_status = msg;
	}else if(usbc_no == 2){
		host2_work_status = msg;
	}
	EXIT_CRITICAL(cpu_sr);

	return;
}

/*
*******************************************************************************
*                     FunctionName
*
* Description:
*    查询 Host Driver 的工作状态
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
__u32 GetHostWorkStatus(__u32 usbc_no)
{
//    msg_wakeup_usb = 0;
	if(usbc_no == 1){
		return host1_work_status;
	}else if(usbc_no == 2){
		return host2_work_status;
	}else{
		return 0;
	}
}


/*
*******************************************************************************
*                     usb_status_check
*
* Description:
*    根据这次状态和当前状态，做相应的处理
*
* Parameters:
*    usb_monitor_info： USB MONITOER 的所有信息
*
* Return value:
*    void
*
* note:
*    void
*
*******************************************************************************
*/
void  usb_status_check(usb_monitor_info_t  *usb_monitor_info)
{
	//--<1>--开USB时钟
	if(open_usb_clock() == X_OK){
		usb_monitor_info->msg_center_info.is_clock_open = 1;

		//is_drv_insmod本应该在rmmod里面清理，但是这个时候driver
		//没有卸载完成，这里清理能够保证驱动被完全卸载。
		usb_monitor_info->msg_center_info.is_drv_insmod = 0;

		//在device模式下加载host,卸载device成功后,进入host模式之前,为USBH_INSMOD_BUSY
{
		s32 cpu_sr = 0;

//		__inf("device_mode_insmod_host = %d\n", device_mode_insmod_host);

		ENTER_CRITICAL(cpu_sr);
		if(device_mode_insmod_host || is_app_install_host){
			device_mode_insmod_host = 0;
			is_app_install_host = 0;
			HostInsmod = USBH_INSMOD_BUSY;
		}else{
			HostInsmod = USBH_INSMOD_FAIL;
		}
		EXIT_CRITICAL(cpu_sr);

//		__inf("HostInsmod2 = %d\n", HostInsmod);
}
	}

	//--<2>--硬件检测
	usb_hw_scan(&(usb_monitor_info->hw_scan_info));

	//--<3>--消息处理
	usb_msg_center(&(usb_monitor_info->msg_center_info));

	//--<4>--关闭USB时钟，未加载就真关
	if(usb_monitor_info->msg_center_info.is_clock_open){
		if(usb_monitor_info->msg_center_info.is_drv_insmod == 0){
			realy_close_usb_clock();
		}

		usb_monitor_info->msg_center_info.is_clock_open = 0;
	}

	return ;
}


void sendmsg_usbd_not_connected(void)
{
	__epos_kmsg_t        * msg = NULL;

	//return ;//112358暂时不用

	/* msg must alloc memory by balloc function     */
	msg = (__epos_kmsg_t *)esMEMS_Balloc(sizeof(__epos_kmsg_t));
	//eLIBs_printf("esMEMS_Balloc, __epos_kmsg_t\n");
	if(!msg)
	{
		__err("balloc fail!\n");
	}

	__wrn("*****************sendmsg_usbd_not_connected***********\n");

	msg->target       = KMSG_TGT_BROADCST;
	msg->message      = KMSG_VAL_USBD_CONNECT;
	msg->prio         = KMSG_PRIO_LOW;
	msg->l.para       = KMSG_USR_SYSTEM_USBD_NOT_CONNECT;

	esKSRV_SendMsgEx((void *)msg);

	return ;
}


/*
*******************************************************************************
*                     usb_state_check
*
* Description:
*    usb_monitor总入口, usb驱动第一次加载后延时10个周期，等待usb驱动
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
void __usb_monitor(void)
{
	usb_monitor_info_t  *usb_monitor_info = usb_monitor_info_global;
	board_usb_port_t *usb_port = NULL;

	USB_DMSG_1("is_drv_first_insmod = %d, first_insmod_delay = %d\n",
			   usb_monitor_info->msg_center_info.is_drv_first_insmod,
			   usb_monitor_info->first_insmod_delay);

	if(usb_monitor_info->msg_center_info.is_drv_first_insmod == 0){
		usb_status_check(usb_monitor_info);
	}else{  //延时，此期间不去检测硬件变化，确保usb驱动加载完成
		usb_port = &(usb_monitor_info->usb_monitor_sys.board_info.usb_port.port[usb_mon_port_no]);
		if(usb_port->detect_type == USB_DETECT_TYPE_BALD
			|| usb_port->detect_type == USB_DETECT_TYPE_SWITCH_DPDM){
			if(usb_monitor_info->msg_center_info.usb_hotplug_device_msg){
				/* delay for insmod usb device driver */
				usb_monitor_info->first_insmod_delay++;

				__wrn("usb_monitor_info->first_insmod_delay=%d\n", usb_monitor_info->first_insmod_delay);

				if(__get_usb_monitormsg(USB_MONITOR_USBD_START)){
					/* 和PC通信成功, 那么就退出等待 */
					usb_monitor_info->msg_center_info.is_drv_first_insmod = 0;
					usb_monitor_info->first_insmod_delay = 0;
					__wrn("recevied usbd start msg...\n");
				}else if(usb_monitor_info->first_insmod_delay > USB_MONITOR_FIRST_INSMOD_DRV_DELAY){
					/* 等待U盘识别超时，卸载Host驱动 */

					//sendmsg_usbd_not_connected();

					__wrn("wrn: wait for device connect failed\n");
					set_usb_monitormsg(USB_MONITOR_USBD_REMOVE);

					usb_monitor_info->msg_center_info.is_drv_first_insmod = 0;
					usb_monitor_info->first_insmod_delay = 0;
				}
			}else if(usb_monitor_info->msg_center_info.usb_audio_hotplug_device_msg){
				/* delay for insmod usb device driver */
				usb_monitor_info->first_insmod_delay++;

				if(__get_usb_monitormsg(USB_MONITOR_USB_AUDIO_START)){
					/* 和PC通信成功, 那么就退出等待 */
					usb_monitor_info->msg_center_info.is_drv_first_insmod = 0;
					usb_monitor_info->first_insmod_delay = 0;
				}else if(usb_monitor_info->first_insmod_delay > USB_MONITOR_FIRST_INSMOD_DRV_DELAY){
					/* 等待U盘识别超时，卸载Host驱动 */

					__inf("wrn: wait for device connect failed\n");
					set_usb_monitormsg(USB_MONITOR_USB_AUDIO_REMOVE);

					usb_monitor_info->msg_center_info.is_drv_first_insmod = 0;
					usb_monitor_info->first_insmod_delay = 0;
				}
			}else if (usb_monitor_info->msg_center_info.usb_hid_hotplug_device_msg){
                /* delay for insmod usb device driver */
                usb_monitor_info->first_insmod_delay++;

                if (__get_usb_monitormsg(USB_MONITOR_USB_HID_START))
                {
                    /* 和PC通信成功, 那么就退出等待 */
                    usb_monitor_info->msg_center_info.is_drv_first_insmod = 0;
                    usb_monitor_info->first_insmod_delay = 0;
                }
                else if (usb_monitor_info->first_insmod_delay > USB_MONITOR_FIRST_INSMOD_DRV_DELAY)
                {
                    __inf("wrn: wait for device connect failed");
                    set_usb_monitormsg(USB_MONITOR_USB_HID_REMOVE);
                    usb_monitor_info->msg_center_info.is_drv_first_insmod = 0;
                    usb_monitor_info->first_insmod_delay = 0;
                }
            }else if (usb_monitor_info->msg_center_info.usb_cdc_hotplug_device_msg){
                /* delay for insmod usb device driver */
                usb_monitor_info->first_insmod_delay++;

                if (__get_usb_monitormsg(USB_MONITOR_USB_CDC_START))
                {
                    /* 和PC通信成功, 那么就退出等待 */
                    usb_monitor_info->msg_center_info.is_drv_first_insmod = 0;
                    usb_monitor_info->first_insmod_delay = 0;
                }
                else if (usb_monitor_info->first_insmod_delay > USB_MONITOR_FIRST_INSMOD_DRV_DELAY)
                {
                    __inf("wrn: wait for device connect failed");
                    set_usb_monitormsg(USB_MONITOR_USB_CDC_REMOVE);
                    usb_monitor_info->msg_center_info.is_drv_first_insmod = 0;
                    usb_monitor_info->first_insmod_delay = 0;
                }
            }else if(usb_monitor_info->msg_center_info.usb_hotplug_host_msg){  /* 等待U盘被识别 */
				usb_monitor_info->first_insmod_delay++;

				if(__get_usb_monitormsg(USB_MONITOR_USBH_CONNECT)){
					/* U盘被识别, 那么就退出等待 */
					usb_monitor_info->msg_center_info.is_drv_first_insmod = 0;
					usb_monitor_info->first_insmod_delay = 0;
				}else if(usb_monitor_info->first_insmod_delay > USB_MONITOR_HOST_CONNECT_DELAY){
					/* 等待U盘识别超时，卸载Host驱动 */

					__inf("wrn: wait for host connect failed\n");
					set_usb_monitormsg(USB_MONITOR_USBH_REMOVE);

					usb_monitor_info->msg_center_info.is_drv_first_insmod = 0;
					usb_monitor_info->first_insmod_delay = 0;
				}
			}else{
					usb_monitor_info->first_insmod_delay++;

					__wrn("usb_monitor_info->first_insmod_delay=%d\n", usb_monitor_info->first_insmod_delay);

					if(usb_monitor_info->first_insmod_delay > USB_MONITOR_FIRST_INSMOD_DRV_DELAY){
						usb_monitor_info->msg_center_info.is_drv_first_insmod = 0;
						usb_monitor_info->first_insmod_delay = 0;
					}
				}
		}else{
			usb_monitor_info->first_insmod_delay++;
			if(usb_monitor_info->first_insmod_delay > USB_MONITOR_FIRST_INSMOD_DRV_DELAY){
				usb_monitor_info->msg_center_info.is_drv_first_insmod = 0;
				usb_monitor_info->first_insmod_delay = 0;
			}
		}
	}

	return ;
}

/*
*******************************************************************************
*                     usb_monitor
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
void usb_monitor(void)
{
	USB_DMSG_1("\n\n-----------------monitor start---------------------\n");

	USB_DMSG_3("usb_monitor: HostInsmod = %d, monitormsg = %x\n", HostInsmod, monitormsg);
	USB_DMSG_3("UsbMon_IsUsbhWork = %d, usbh_msc_dev_reg = %d\n", UsbMon_IsUsbhWork, usbh_msc_dev_reg);

	if(is_stop_usb_monitor){
		USB_DMSG_1("stop usb monitor\n");
		return;
	}

	USB_DMSG_2("msg_wakeup_usb = %d, start_wakeup_detect = %d\n",
		  msg_wakeup_usb, usb_monitor_info_global->msg_center_info.start_wakeup_detect);

	usb_monitor_is_work = 1;
	__wrn("usb_monitor_is_work=%d\n", usb_monitor_is_work);

	//如果来了外部命令，就唤醒USB
	if(msg_wakeup_usb){
		usb_monitor_info_global->msg_center_info.start_wakeup_detect = 0;
	}

	//驱动没有被加载就用dpdm探测
	if(usb_monitor_info_global->msg_center_info.start_wakeup_detect){
		//dp/dm或者id有变化了, 就去例行检查
		if(usb_wakeup_detect()){
			USB_DMSG_3("usb wakeup\n");
			usb_monitor_info_global->msg_center_info.start_wakeup_detect = 0;
			__usb_monitor();
		}else{
			//什么都不做
		}
	}else{//驱动没加载了就用开时钟检测
		__usb_monitor();
	}

	USB_DMSG_1("host_trying=%d, device_trying=%d, usb_monitor_info_global->msg_center_info.usb_drv=%d\n"
		, host_trying, device_trying, usb_monitor_info_global->msg_center_info.usb_drv);

	__wrn("host_trying=%d, device_trying=%d, usb_monitor_info_global->msg_center_info.usb_drv=%d\n"
		, host_trying, device_trying, usb_monitor_info_global->msg_center_info.usb_drv);

	if((!host_trying)&&(!device_trying)&&(usb_monitor_info_global->msg_center_info.usb_drv == USB_DRV_IDLE)){

		usb_monitor_is_work = 0;
		__wrn("usb_monitor_is_work=%d\n", usb_monitor_is_work);
	}


	USB_DMSG_1("-----------------monitor end---------------------\n\n\n");
}

static void print_gpio_set(user_gpio_set_t *gpio_set)
{
	__inf("gpio_name 	= %s\n", gpio_set->gpio_name);
	__inf("port 		= %x\n", gpio_set->port);
	__inf("port_num 	= %x\n", gpio_set->port_num);
	__inf("mul_sel 		= %x\n", gpio_set->mul_sel);
	__inf("pull 		= %x\n", gpio_set->pull);
	__inf("drv_level 	= %x\n", gpio_set->drv_level);
	__inf("data 		= %x\n", gpio_set->data);
}

static void print_usb_board_info(usb_board_info_t *board_info)
{
	u32 i = 0;

	__inf("\n-----------usb board information--------------\n");

	__inf("chip                 = %x\n", board_info->chip);
	__inf("pid                  = %x\n", board_info->pid);
	__inf("sid                  = %x\n", board_info->sid);
	__inf("bid                  = %x\n", board_info->bid);
	__inf("controller number    = %x\n", (u32)USBC_MAX_CTL_NUM);

	__inf("usb_global_enable	= %x\n", board_info->usb_global_enable);
	__inf("usbc_num        		= %x\n", board_info->usbc_num);

	for(i = 0; i < USBC_MAX_CTL_NUM; i++){
		__inf("\n");
		__inf("port[%d]:\n", i);
		__inf("valid                = %x\n", board_info->usb_port.port[i].valid);
		__inf("port                 = %x\n", board_info->usb_port.port[i].port);
		__inf("port_type            = %x\n", board_info->usb_port.port[i].port_type);
		__inf("detect_type          = %x\n", board_info->usb_port.port[i].detect_type);

		__inf("id.valid             = %x\n", board_info->usb_port.port[i].id.valid);
		__inf("id.group_type        = %x\n", board_info->usb_port.port[i].id.group_type);
		print_gpio_set(&board_info->usb_port.port[i].id.gpio_set);

		__inf("vbus.valid           = %x\n", board_info->usb_port.port[i].det_vbus.valid);
		__inf("vbus.group_type      = %x\n", board_info->usb_port.port[i].det_vbus.group_type);
		print_gpio_set(&board_info->usb_port.port[i].det_vbus.gpio_set);

		__inf("i:%d drv_vbus.group_type	= %x\n", i, board_info->usb_port.port[i].drv_vbus.group_type);
		if (board_info->usb_port.port[i].drv_vbus.group_type == GROUP_TYPE_PIO)
		{
			__inf("i:%d drv_vbus.valid		= %x\n",i, board_info->usb_port.port[i].drv_vbus.valid);
			print_gpio_set(&board_info->usb_port.port[i].drv_vbus.gpio_set);
		}
		else if (board_info->usb_port.port[i].drv_vbus.group_type == GROUP_TYPE_EXIO)
		{
			__inf("i:%d drv_vbus.valid			= %x\n", i, board_info->usb_port.port[i].drv_vbus.valid);
			__inf("i:%d drv_vbus.ex_pin_no		= %x\n", i, board_info->usb_port.port[i].drv_vbus.ex_pin_no);
		}

		__inf("\n");
	}

	__inf("-------------------------------------------------\n");
}

static __s32 usb_script_parse(usb_board_info_t *board_info)
{
	s32 ret = 0;
	u32 i = 0, value = 0;
	char *set_usbc = NULL;

	/* usb_global_enable */
	ret = esCFG_GetKeyValue(SET_USB_PARA, KEY_USB_GLOBAL_ENABLE, (int *)&board_info->usb_global_enable, 1);
	if(ret != 0){
		__wrn("ERR: get usb_global_enable failed\n");
//		return -1;
	}

	/* usbc_num */
	ret = esCFG_GetKeyValue(SET_USB_PARA, KEY_USBC_NUM, (int *)&board_info->usbc_num, 1);
	if(ret != 0){
		__wrn("ERR: get usbc_num failed\n");
//		return -1;
	}

	for(i = 0; i < board_info->usbc_num; i++){
		if(i == 0){
			set_usbc = SET_USB0;
		}else if(i == 1){
			set_usbc = SET_USB1;
		}else{
			set_usbc = SET_USB2;
		}

		eLIBs_memset(&board_info->usb_port.port[i], 0, sizeof(board_info->usb_port.port));

		/* usbc enable */
		__inf("port :%d\n", i);
		ret = esCFG_GetKeyValue(set_usbc, KEY_USB_ENABLE, (int *)&board_info->usb_port.port[i].valid, 1);
		if(ret != 0){
			__wrn("ERR: get usbc(%d) enable failed\n", i);
//			return -1;
		}

		/* usbc port type */
		ret = esCFG_GetKeyValue(set_usbc, KEY_USB_PORT_TYPE, (int *)&board_info->usb_port.port[i].port_type, 1);
		if(ret != 0){
			__wrn("ERR: get usbc(%d) port type failed\n", i);
//			return -1;
		}

		/* usbc detect type */
		ret = esCFG_GetKeyValue(set_usbc, KEY_USB_DETECT_TYPE, (int *)&board_info->usb_port.port[i].detect_type, 1);
		if(ret != 0){
			__wrn("ERR: get usbc(%d) detect type failed\n", i);
//			return -1;
		}

		/* usbc id */
		ret = esCFG_GetKeyValue(set_usbc, KEY_USB_ID_GPIO, (int *)&board_info->usb_port.port[i].id.gpio_set, 64);
		if(ret != 0){
			__wrn("ERR: get usbc(%d) id failed\n", i);
//			return -1;
		}

		/* usbc det_vbus */
		ret = esCFG_GetKeyValue(set_usbc, KEY_USB_DETVBUS_GPIO, (int *)&board_info->usb_port.port[i].det_vbus.gpio_set, 64);
		if(ret != 0){
			__wrn("ERR: get usbc(%d) id failed\n", i);
//			return -1;
		}

		/* usbc drv_vbus */
		
		
		ret = esCFG_GetKeyValue(set_usbc, "usb_drv_vbus_gpiotype", (int *)&value, sizeof(u32));
		if(ret != 0 || value == 0){
			ret = esCFG_GetKeyValue(set_usbc, KEY_USB_DRVVBUS_GPIO, (int *)&board_info->usb_port.port[i].drv_vbus.gpio_set, 64);
			if(ret != 0){
				__wrn("ERR: get usbc(%d) id failed\n", i);
	//			return -1;
			}
		}
		else if (ret == 0 || value == 1)
		{
			ret = esCFG_GetKeyValue(set_usbc, KEY_USB_DRVVBUS_GPIO, (int *)&board_info->usb_port.port[i].drv_vbus.ex_pin_no, sizeof(u32));
			if(ret != 0){
				__wrn("ERR: get usbc(%d) id failed\n", i);
	//			return -1;
			}
			board_info->usb_port.port[i].det_vbus.valid = 1;
			board_info->usb_port.port[i].drv_vbus.group_type = GROUP_TYPE_EXIO;
			__inf("i:%d group_type:%x\n", i, board_info->usb_port.port[i].drv_vbus.group_type);
			__inf("i:%d ex_pin_no:%x\n", i, board_info->usb_port.port[i].drv_vbus.ex_pin_no);
		}

		/* usbc usb_scan_delay */
		ret = esCFG_GetKeyValue(set_usbc, KEY_USB_SCAN_DELAY, (int *)&board_info->usb_port.port[i].scan_delay, 1);
		if(ret != 0){
			__wrn("ERR: get usbc(%d) id failed\n", i);
//			return -1;
		}

		/* usbc usb_switch_gpio */
		ret = esCFG_GetKeyValue(set_usbc, KEY_USB_SWITCH_DPDM_GPIO, (int *)&board_info->usb_port.port[i].switch_dpdm.gpio_set, 64);
		if(ret != 0){
			__wrn("ERR: get usbc(%d) id failed\n", i);
//			return -1;
		}
	}

	return 0;
}

/*
*******************************************************************************
*                     modify_usb_borad_info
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
static void modify_usb_borad_info(usb_board_info_t *board_info)
{
	u32 i = 0;

	for(i = 0; i < board_info->usbc_num; i++){
		if(board_info->usb_port.port[i].id.gpio_set.port){
			board_info->usb_port.port[i].id.valid = 1;

			if(board_info->usb_port.port[i].id.gpio_set.port == 0xffff){
				board_info->usb_port.port[i].id.group_type = GROUP_TYPE_P1;
				board_info->usb_port.port[i].id.ex_pin_no =
					board_info->usb_port.port[i].id.gpio_set.port_num + POWER_EPT_1;
			}else{
				board_info->usb_port.port[i].id.group_type = GROUP_TYPE_PIO;
			}
		}

		if(board_info->usb_port.port[i].det_vbus.gpio_set.port){
			board_info->usb_port.port[i].det_vbus.valid = 1;

			if(board_info->usb_port.port[i].det_vbus.gpio_set.port == 0xffff){
				board_info->usb_port.port[i].det_vbus.group_type = GROUP_TYPE_P1;
				board_info->usb_port.port[i].det_vbus.ex_pin_no =
					board_info->usb_port.port[i].det_vbus.gpio_set.port_num + POWER_EPT_1;
			}else{
				board_info->usb_port.port[i].det_vbus.group_type = GROUP_TYPE_PIO;
			}
		}

		if(board_info->usb_port.port[i].drv_vbus.gpio_set.port){
			board_info->usb_port.port[i].drv_vbus.valid = 1;

			if(board_info->usb_port.port[i].drv_vbus.gpio_set.port == 0xffff){
				board_info->usb_port.port[i].drv_vbus.group_type = GROUP_TYPE_P1;
				board_info->usb_port.port[i].drv_vbus.ex_pin_no =
					board_info->usb_port.port[i].drv_vbus.gpio_set.port_num + POWER_EPT_1;
			}else{
				board_info->usb_port.port[i].drv_vbus.group_type = GROUP_TYPE_PIO;
			}
		}

		if(board_info->usb_port.port[i].switch_dpdm.gpio_set.port){
			board_info->usb_port.port[i].switch_dpdm.valid = 1;

			if(board_info->usb_port.port[i].switch_dpdm.gpio_set.port == 0xffff){
				board_info->usb_port.port[i].switch_dpdm.group_type = GROUP_TYPE_P1;
				board_info->usb_port.port[i].switch_dpdm.ex_pin_no =
					board_info->usb_port.port[i].switch_dpdm.gpio_set.port_num + POWER_EPT_1;
			}else{
				board_info->usb_port.port[i].switch_dpdm.group_type = GROUP_TYPE_PIO;
			}
		}
	}

	return;
}

/*
*******************************************************************************
*                     get_usb_board_info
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
static void get_usb_board_info(usb_board_info_t *board_info)
{
	__s32 ret = 0;

//	board_info->chip = esKSRV_GetVersion(EPDK_VER_CHIP);
//	board_info->pid  = esKSRV_GetVersion(EPDK_VER_PID);
//	board_info->sid  = esKSRV_GetVersion(EPDK_VER_SID);
//	board_info->bid  = esKSRV_GetVersion(EPDK_VER_BID);

	ret = usb_script_parse(board_info);
	if(ret != 0){
		__err("err: _cfg_parser failed\n");
	}

	modify_usb_borad_info(board_info);

	print_usb_board_info(board_info);

	return ;
}

#define USB_VBUSDRV_ON	0x80
#define USB_VBUSDRV_OFF	~(BK_ON)
#define EXIO_DEV_ADDR	0x38

static int pull_vbus_high(void)
{
	ES_FILE	*usbIICHdle	= NULL;
	__twi_dev_para_ex_t twiPara;
	__u8 twiData[1];
	__s32  ret = EPDK_FAIL;

	usbIICHdle	= eLIBs_fopen("b:\\BUS\\TWI0", "wb+");
	if(NULL == usbIICHdle)
	{
		__log("bklight ctrl ic communication failed\n");
		goto out1;
	}

	ret	= eLIBs_fioctrl(usbIICHdle, TWI_SET_SCL_CLOCK, 0, (void*)TWI_SCLK_400KHZ);
	if(EPDK_FAIL == ret)
	{
		__log("bklight clock setting failed\n");
		goto out1;
	}

	twiPara.slave_addr		= EXIO_DEV_ADDR;
	twiPara.slave_addr_flag	= TWI_SLAVE_ADDRESS_07BIT;
	twiPara.byte_addr		= NULL;
	twiPara.byte_addr_width	= 0;
	twiPara.byte_count		= 1;
	twiPara.data			= twiData;

	ret	= eLIBs_fioctrl(usbIICHdle, TWI_READ_SPEC_RS, 0, &twiPara);
	if(EPDK_FAIL == ret)
	{
		__log("bklight read exio failed\n");
		goto out1;
	}
	__log("bklight read twi data[0] = 0x%X\n", twiData[0]);

	twiData[0]	 = twiData[0] | USB_VBUSDRV_ON;
	__log("bklight on twi data = 0x%X\n", twiData[0]);

	ret	= eLIBs_fioctrl(usbIICHdle, TWI_WRITE_SPEC_RS, 0, &twiPara);
	if(EPDK_FAIL == ret)
	{
		__log("bklight read exio failed\n");
		goto out1;
	}
out1:
	if(usbIICHdle)
	{
		eLIBs_fclose(usbIICHdle);
		usbIICHdle	= NULL;
	}
	return ret;
}
/*
*********************************************************************
*                     usb_monitor_init
* Description:
*    usb_monitor初始化。获得方案信息，初始化消息处理，初始化硬件扫描。
* Parameters:
*    无
* Return value:
*    无
* Note:
*    无
*********************************************************************
*/
int usb_monitor_init(void)
{
	usb_board_info_t  *board_info = NULL;
	__target_para_t  target;

	pull_vbus_high();

	monitormsg = 0;
	usbd_info  = 0;
	HostInsmod = USBH_INSMOD_FAIL;
	usbh_msc_dev_reg = 0;
	is_stop_usb_monitor = 0;
	usb_monitor_is_work = 0;
	msg_wakeup_usb = 0;
	is_app_install_host = 0;
	UsbMon_IsUsbhWork = 0;
//{
//    __u32 temp = 1;
//    while(temp);
//}
	//--<1>--获得系统资源
	usb_monitor_info_global = (usb_monitor_info_t *)esMEMS_Malloc(0, sizeof(usb_monitor_info_t));
	if(usb_monitor_info_global == NULL){
		__err("ERR: usb_monitor_init, malloc failed\n");
		return EPDK_FAIL;
	}

	eLIBs_memset(usb_monitor_info_global, 0, sizeof(usb_monitor_info_t));

	//--<2>--获得方案信息
	board_info = &(usb_monitor_info_global->usb_monitor_sys.board_info);
	get_usb_board_info(board_info);

	//--<3>--获得系统信息
	esKSRV_GetTargetPara(&target);
	if(target.debugenable == 0){
		usb_monitor_info_global->usb_monitor_sys.target = 1;
	}else{
		usb_monitor_info_global->usb_monitor_sys.target = 0;
	}

	__wrn("usb_monitor_info_global->msg_center_info.tv_mode=%d\n", usb_monitor_info_global->msg_center_info.tv_mode);

	//--<4>--初始化消息中心
	usb_msg_center_init(&(usb_monitor_info_global->msg_center_info), &(usb_monitor_info_global->usb_monitor_sys));

	//--<5>--初始化硬件扫描
	usb_hw_scan_init(&(usb_monitor_info_global->hw_scan_info), &(usb_monitor_info_global->usb_monitor_sys));

	__wrn("usb_monitor_info_global->msg_center_info.tv_mode=%d\n", usb_monitor_info_global->msg_center_info.tv_mode);

	return X_OK;
}

/*
*********************************************************************
*                     usb_monitor_exit
* Description:
*    释放所有申请的资源。
* Parameters:
*    无
* Return value:
*    无
* Note:
*    无
*********************************************************************
*/
int usb_monitor_exit(void)
{
	//--<1>--初始化硬件扫描
	usb_hw_scan_exit(&(usb_monitor_info_global->hw_scan_info), &(usb_monitor_info_global->usb_monitor_sys));

	//--<2>--初始化消息中心
	usb_msg_center_exit(&(usb_monitor_info_global->msg_center_info), &(usb_monitor_info_global->usb_monitor_sys));

	//--<3>--释放申请的系统资源
	if(usb_monitor_info_global){
	   esMEMS_Mfree(0, usb_monitor_info_global);
	}

	return X_OK;
}









