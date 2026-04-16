/*
*********************************************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*                                            device monitor module
*
*                                     (c) Copyright 2010-2011, kevin.z.m China
*                                             All Rights Reserved
*
* File    : monitor.c
* By      : kevin.z
* Version : V1.00
* Date    : 2010-3-9 20:12
*********************************************************************************************************
*/
#include "monitor_i.h"

static __dev_monitor_t  monitor;

extern usb_monitor_info_t  *usb_monitor_info_global;

int usbd_exist=0;
int sdmmc_exist=0;
int g_internal_card_exist = 0;
char* pl[10]={"f:\\", "g:\\", "h:\\", "i:\\", "j:\\",
              "k:\\", "l:\\", "m:\\", "n:\\", "o:\\"};

static __s32 g_check_sdmmc = 1;//默认就检测打开

/*
*********************************************************************************************************
*                                       MONITOR TIMER SERVER
*
* Description: monitor timer server.
*
* Arguments  : none
*
* Returns    : none
*
*********************************************************************************************************
*/
static void monitor_timer_srv(void *parg)
{
    __u8        err;

    while(1)
    {
        if(esKRNL_TDelReq(EXEC_prioself) == OS_TASK_DEL_REQ)
        {
            break;
        }

        //try to get monitor lock
        esKRNL_SemPend(monitor.lock, 0, &err);
        if(err == OS_NO_ERR)
        {
            if(!monitor.standby)
            {
                __inf("********monitor_timer_srv********\n");
                //monitor timer server process                
                usb_monitor();
                if(g_check_sdmmc)
                {
                    sdmmc_state_check();/* 2011-01-17 */
                }
				disp_monitor();
			}
            //release monitor lock
            esKRNL_SemPost(monitor.lock);
        }

        esKRNL_TimeDly(DEVMONITOR_TIME_PERIOD);
    }

    esKRNL_TDel(EXEC_prioself);
}


/*
*********************************************************************************************************
*                                       MONITOR INIT
*
* Description: monitor init.
*
* Arguments  : none
*
* Returns    : result;
*               EPDK_OK,    monitor init successed.
&               EPDK_FAIL,  monitor init failed.
*********************************************************************************************************
*/
__s32 monitor_init(void)
{
    __s32 ret;
    int val;

    ret = esCFG_GetKeyValue("monitor_para", "internal_card", &val, 1);
    if(EPDK_OK != ret)
    {        
        val = 0;
    }
    
    if(1 == val)
    {
        g_internal_card_exist = 1;   
    }
    else
    {
        g_internal_card_exist = 0;
    }

    //有内置卡，计数加一
    if(1 == g_internal_card_exist)
    {
        sdmmc_exist = 1;
    }
    else
    {
        sdmmc_exist = 0;
    }
    
    //clear variable
    eLIBs_memset(&monitor, 0, sizeof(__dev_monitor_t));

    //set monitor standby as default
    monitor.standby = 1;

    monitor.lock = esKRNL_SemCreate(1);
    if(!monitor.lock)
    {
        __wrn("create semaphore for device monitor failed!\n");
        return EPDK_FAIL;
    }

    //create task for monitor
    monitor.tid = esKRNL_TCreate( monitor_timer_srv,
                                  0,
                                  0x800,
                                  KRNL_priolevel1
                                );
    if(!monitor.tid)
    {
        __wrn("create task for device monitor failed!\n");
        return EPDK_FAIL;
    }

    //process some internel initiate
    usb_monitor_init();
    sdmmc_monitor_init();/* 2011-01-17 */
    disp_monitor_init();
    return EPDK_OK;
}


/*
*********************************************************************************************************
*                                       MONITOR EXIT
*
* Description: monitor exit.
*
* Arguments  : none
*
* Returns    : result.
*
*********************************************************************************************************
*/
__s32 monitor_exit(void)
{
    __u8    err;

    if(monitor.usrcnt)
    {
        __wrn("monitor is opened by someone when exit!\n");
        return EPDK_FAIL;
    }

    if(monitor.lock)
    {
        esKRNL_SemDel(monitor.lock, OS_DEL_ALWAYS, &err);
        monitor.lock = 0;
    }

    if(monitor.tid)
    {
        while(esKRNL_TDelReq(monitor.tid) != OS_TASK_NOT_EXIST)
        {
            esKRNL_TimeDly(1);
        }

        monitor.tid = 0;
    }

    //process some internal exit
    usb_monitor_exit();
    sdmmc_monitor_exit();/* 2011-01-17 */
    disp_monitor_exit();
    return EPDK_OK;
}


/*
*********************************************************************************************************
*                                       MONITOR OPEN
*
* Description: open monitor.
*
* Arguments  : none
*
* Returns    : result.
*
*********************************************************************************************************
*/
__hdle monitor_Open  (void * open_arg, __u32 mode)
{
    monitor.usrcnt++;
    return (__hdle)&monitor;
}


/*
*********************************************************************************************************
*                                       MONITOR CLOSE
*
* Description: monitor close.
*
* Arguments  : none
*
* Returns    : result.
*
*********************************************************************************************************
*/
__s32 monitor_Close (__hdle hDev)
{
    if(monitor.usrcnt)
    {
        monitor.usrcnt--;
        return EPDK_OK;
    }

    __wrn("all monitor handle have been closed!\n");
    return EPDK_FAIL;
}


/*
*********************************************************************************************************
*                                       MONITOR READ
*
* Description: monitor read.
*
* Arguments  : none
*
* Returns    : result.
*
*********************************************************************************************************
*/
__u32 monitor_Read  (void * pBuffer, __u32 size, __u32 n, __hdle hDev)
{
    return 0;
}


/*
*********************************************************************************************************
*                                       MONITOR WRITE
*
* Description: monitor write.
*
* Arguments  : none
*
* Returns    : result.
*
*********************************************************************************************************
*/
__u32 monitor_Write (const void * pBuffer, __u32 size, __u32 n, __hdle hDev)
{
    return 0;
}


/*
*********************************************************************************************************
*                                       MONITOR I/O CONTROL
*
* Description: monitor i/o interface.
*
* Arguments  : hDev     monitor handle;
*              Cmd      command;
*              Aux      optional parameter.
*              pBuffer  optional parameter.
*
* Returns    : result.
*
*********************************************************************************************************
*/
__s32 monitor_Ioctrl(__hdle hDev, __u32 Cmd, __s32 Aux, void *pBuffer)
{
    if(hDev != (__hdle)&monitor)
    {
        __wrn("monitor handle is invalid!\n");
        return EPDK_FAIL;
    }
	__wrn("monitor_Ioctrl Cmd =0x%x,Aux=0x%x\n",Cmd,Aux);

    switch(Cmd)
    {
        case DEV_IOC_USR_ENABLE_SD_MMC_CHECK:
            g_check_sdmmc = 1;
            break;
        case DEV_IOC_USR_HWSC_USBD_SUSPEND:
            set_usb_monitormsg(USB_MONITOR_USBD_SUSPEND);
            break;

        case DEV_IOC_USR_HWSC_USBD_RESET:
            set_usb_monitormsg(USB_MONITOR_USBD_RESET);
            break;

        case DEV_IOC_USR_HWSC_USBD_START:
            set_usb_monitormsg(USB_MONITOR_USBD_START);
            break;

        case DEV_IOC_USR_HWSC_USBH_DISCONNECT:
            __msg("DEV_IOC_USR_HWSC_USBH_DISCONNECT\n");
            set_usb_monitormsg(USB_MONITOR_USBH_DISCONNECT);
            break;

        case DEV_IOC_USR_HWSC_USBH_CONNECT:
            __msg("DEV_IOC_USR_HWSC_USBH_CONNECT\n");
            set_usb_monitormsg(USB_MONITOR_USBH_CONNECT);
            break;

        case DEV_IOC_USR_HWSC_APP_INSMOD_USBH:
            set_usb_monitormsg(USB_MONITOR_APP_INSMOD_USBH);
            break;

        case DEV_IOC_USR_HWSC_APP_RMMOD_USBH:
            set_usb_monitormsg(USB_MONITOR_APP_RMMOD_USBH);
            break;

        case DEV_IOC_USR_HWSC_APP_INSMOD_USBD:
            set_usb_monitormsg(USB_MONITOR_APP_INSMOD_USBD);
            break;

        case DEV_IOC_USR_HWSC_APP_RMMOD_USBD:
            set_usb_monitormsg(USB_MONITOR_APP_RMMOD_USBD);
            break;

        case DEV_IOC_USR_HWSC_APP_DRV_NULL:
            set_usb_monitormsg(USB_MONITOR_APP_DRV_NULL);
            break;

        case DEV_IOC_USR_HWSC_TV_INSMOD_USBH:
            __wrn("DEV_IOC_USR_HWSC_TV_INSMOD_USBH\n");
            set_usb_monitormsg(USB_MONITOR_TV_INSMOD_USBH);
            break;

        case DEV_IOC_USR_HWSC_TV_RMMOD_USBH:
            set_usb_monitormsg(USB_MONITOR_TV_RMMOD_USBH);
            break;

        case DEV_IOC_USR_HWSC_GET_USB_INFO:
        {
            usbm_ioctrl_para_t *usbm_ioctrl_para = (usbm_ioctrl_para_t *)pBuffer;

            if(usbm_ioctrl_para == NULL)
            {
                __wrn("ERR: usbm_ioctrl: usbm_ioctrl_para == NULL\n");
                return EPDK_FAIL;
            }

            usbm_ioctrl_para->usb_drv = get_usb_drv_status();
            break;
        }

        case DEV_IOC_USR_HWSC_USBH_INSMOD_STATUS:
        {
            usbm_ioctrl_para_t *usbm_ioctrl_para = (usbm_ioctrl_para_t *)pBuffer;

            if(usbm_ioctrl_para == NULL){
                __wrn("ERR: usbm_ioctrl: usbm_ioctrl_para == NULL\n");
                return EPDK_FAIL;
            }

            usbm_ioctrl_para->usbh_inmod_info = GetHostInsmod();
            break;
        }

        case DEV_IOC_USR_HWSC_USBH_MSC_DEV_REG_GET:
        {
            usbm_ioctrl_para_t *usbm_ioctrl_para = (usbm_ioctrl_para_t *)pBuffer;

            if(usbm_ioctrl_para == NULL){
                __wrn("ERR: usbm_ioctrl: usbm_ioctrl_para == NULL\n");
                return EPDK_FAIL;
            }

            usbm_ioctrl_para->usbh_msc_dev_reg = get_usbh_msc_dev_reg();
            break;
        }

        case DEV_IOC_USR_HWSC_USBH_MSC_DEV_REG_SET:
        {
            __u32 msg = (__u32)*((__u32*)pBuffer);
            set_usbh_msc_dev_reg(msg);
            break;
        }

        case DEV_IOC_USR_HWSC_SET_USBH_WORK_STATUS:
        {
            __u32 msg = (__u32)*((__u32*)pBuffer);
            set_UsbMon_IsUsbhWork(msg);
            break;
        }

		/* 获取 USB 控制器 0 的 host 驱动的工作状态 */
        case DEV_IOC_USR_HWSC_GET_USBH_WORK_STATUS:
        {
            return get_UsbMon_IsUsbhWork();
        }

        case DEV_IOC_USR_GET_USB_CHARGE_SOURCE:
        {
            usbm_ioctrl_para_t *usbm_ioctrl_para = (usbm_ioctrl_para_t *)pBuffer;

            if(usbm_ioctrl_para == NULL){
                __wrn("ERR: usbm_ioctrl: usbm_ioctrl_para == NULL\n");
                return EPDK_FAIL;
            }

            usbm_ioctrl_para->usb_cattle = get_usb_charge_source();
            break;
        }

        case DEV_IOC_USR_STOP_USB_MONITOR:
        {
            return stop_usb_monitor();
        }

        case DEV_IOC_USR_START_USB_MONITOR:
        {
            return start_usb_monitor();
        }

        case DEV_IOC_USR_IS_NEED_APP_INSMOD_USBH:
        {
            return UsbMon_IsNeedAppInsmodUsbh();
        }

        case DEV_IOC_USR_GET_CURRENT_PORT:
        {
            return UsbMonGetCurrentPort();
        }

        case DEV_IOC_USR_HWSC_ENABLE_MONITOR:
        {
            __u8    err;
			__inf("-------------DEV_IOC_USR_HWSC_ENABLE_MONITOR------------------\n");
			start_usb_monitor();
            esKRNL_SemPend(monitor.lock, 0, &err);
            if(err != OS_NO_ERR)
            {
                return EPDK_FAIL;
            }
            if(monitor.standby > 0)
            {
                monitor.standby--;
            }
            esKRNL_SemPost(monitor.lock);

            return EPDK_OK;
        }

        case DEV_IOC_USR_HWSC_DISABLE_MONITOR:
        {
            __u8    err;
			__u8    cnt = 0;
            __s32 ret;
            __s32 sem_cnt;
			__wrn("-------------DEV_IOC_USR_HWSC_DISABLE_MONITOR------------------\n");

            cnt = 0;
		    while(1)
    	    {
                sem_cnt = esKRNL_SemAccept(monitor.lock);
                if(0 == sem_cnt)
                {
                    __wrn("wait for sem...\n");
                    esKRNL_TimeDly(1);
                    cnt++;
                    if(cnt > 100*20)
                    {
                        monitor.standby++;
                    	eLIBs_printf("wait for disable monitor end...\n");
                        ///esKRNL_SemPost(monitor.lock);
                        break;					
                    }
                    continue;
                }

                ret = stop_usb_monitor();
                if(0 == ret)
                {
                    monitor.standby++;
                    esKRNL_SemPost(monitor.lock);
                    break;
                }
                else
                {
                    monitor.standby++;
                    esKRNL_SemPost(monitor.lock);
                    break;
                }

                cnt++;
                __wrn("cnt=%d\n", cnt);
                if(cnt > 100*20)
                {
                    monitor.standby++;
                	__wrn("waiting for disable monitor end...\n");
                    esKRNL_SemPost(monitor.lock);
                    break;					
                }
                
                esKRNL_SemPost(monitor.lock);

                esKRNL_TimeDly(1);

				__wrn("wait for disable monitor ...\n");
         	}

            __wrn("-------------DEV_IOC_USR_HWSC_DISABLE_MONITOR------------------\n");

            
            return EPDK_OK;
        }

        /* 加载 USB 控制器 1 的 host 驱动 */
		case DEV_IOC_USR_HWSC_APP_INSMOD_USBH_1:
			insmod_host_driver_cmd(1);
		break;

        /* 卸载 USB 控制器 1 的 host 驱动 */
		case DEV_IOC_USR_HWSC_APP_RMMOD_USBH_1:
			rmmod_host_driver_cmd(1);
		break;

        /* 加载 USB 控制器 2 的 host 驱动 */
		case DEV_IOC_USR_HWSC_APP_INSMOD_USBH_2:
			insmod_host_driver_cmd(2);
		break;

        /* 卸载 USB 控制器 1 的 host 驱动 */
		case DEV_IOC_USR_HWSC_APP_RMMOD_USBH_2:
			rmmod_host_driver_cmd(2);
		break;

        /* 设置 USB 控制器 1 的 host 驱动的工作状态 */
        case DEV_IOC_USR_HWSC_SET_USBH1_WORK_STATUS:
        {
            __u32 msg = (__u32)*((__u32*)pBuffer);

            SetHostWorkStatus(1, msg);
        }
        break;

        /* 获取 USB 控制器 1 的 host 驱动的工作状态 */
        case DEV_IOC_USR_HWSC_GET_USBH1_WORK_STATUS:
        {
            GetHostWorkStatus(1);
        }
        break;

        /* 设置 USB 控制器 2 的 host 驱动的工作状态 */
        case DEV_IOC_USR_HWSC_SET_USBH2_WORK_STATUS:
        {
            __u32 msg = (__u32)*((__u32*)pBuffer);

            SetHostWorkStatus(2, msg);
        }
        break;

        /* 获取 USB 控制器 2 的 host 驱动的工作状态 */
        case DEV_IOC_USR_HWSC_GET_USBH2_WORK_STATUS:
        {
            GetHostWorkStatus(2);
        }
        break;

        case DEV_IOC_USR_HWSC_SD_DRV_INSMOD_OK:
        {
        	sdmmc_plugin_set_flag();
        }
        break;

        case DEV_IOC_USR_HWSC_SD_DRV_RMMOD_OK:
        {
        	sdmmc_plugout_set_flag();
        }
        break;

        case DEV_IOC_USR_HWSC_SD_DRV_SET_READ_WRITE_FLAG:
        {
            sdmmc_set_read_write_flag((__s32)pBuffer);
        }
        break;
        
		/*配置host速度*/
		case DEV_IOC_USR_HWSC_SET_USB_HOST_SPEED:
        {
			__inf("DEV_IOC_USR_HWSC_SET_USB_HOST_SPEED\n");

        //	config_transfer_speed(Aux);
        }
        break;

		/*查询host速度*/
		case DEV_IOC_USR_HWSC_QUERY_USB_HOST_SPEED:
        {
			__inf("DEV_IOC_USR_HWSC_QUERY_USB_HOST_SPEED\n");

        //	query_transfer_speed((u32*)pBuffer);
        }
        break;

        case DEV_IOC_USR_HWSC_SET_USB_AUDIO_WORK_STATUS:
        {
            __u32 msg = (__u32)*((__u32*)pBuffer);
            set_UsbMon_IsUsbAudioWork(msg);            
        }
        break;

        case DEV_IOC_USR_HWSC_USB_AUDIO_START:
        {        
            set_usb_monitormsg(USB_MONITOR_USB_AUDIO_START);
        }
        break;
        
        case DEV_IOC_USR_HWSC_APP_INSMOD_USB_AUDIO:
        {
        	set_usb_monitormsg(USB_MONITOR_APP_INSMOD_USB_AUDIO);
        }
        break;
		
        case DEV_IOC_USR_HWSC_APP_RMMOD_USB_AUDIO:
        {
        	set_usb_monitormsg(USB_MONITOR_APP_RMMOD_USB_AUDIO);
        }
        break;
        
        case DEV_IOC_USR_HWSC_IS_ALLOW_APP_INSMOD_USB_AUDIO:
        {
        	return UsbMon_IsAllowAppInsmodUsbAudio();
        }
        break;
        
        case DEV_IOC_USR_HWSC_GET_USB_AUDIO_WORK_STATUS:
        {
            u32 ret;
            usb_drv_state_t drv_sta;

             ret = get_UsbMon_IsUsbAudioWork();
             drv_sta = get_usb_drv_status();
             if(USB_AUDIO_DRV == drv_sta && 1 == ret)
             {
                return EPDK_TRUE;
             }
             else
             {
                return EPDK_FALSE;
             }
        }
        break;
        case DEV_IOC_USR_HWSC_USB_CDC_START:
        {
            set_usb_monitormsg(USB_MONITOR_USB_CDC_START);
        }
        break;
        case DEV_IOC_USR_HWSC_USB_CDC_REMOVE:
        {
            set_usb_monitormsg(USB_MONITOR_USB_CDC_REMOVE);
        } break;
        case DEV_IOC_USR_HWSC_APP_INSMOD_USB_CDC:
        {
            set_usb_monitormsg(USB_MONITOR_APP_INSMOD_USB_CDC);
        }
        break;
        case DEV_IOC_USR_HWSC_APP_RMMOD_USB_CDC:
        {
            set_usb_monitormsg(USB_MONITOR_APP_RMMOD_USB_CDC);
        } break;		

        case DEV_IOC_USR_HWSC_USB_HID_START:
        {
            set_usb_monitormsg(USB_MONITOR_USB_HID_START);
        }
        break;
        case DEV_IOC_USR_HWSC_APP_INSMOD_USB_HID:
        {
            set_usb_monitormsg(USB_MONITOR_APP_INSMOD_USB_HID);
        }
        break;
        case DEV_IOC_USR_HWSC_APP_RMMOD_USB_HID:
        {
            set_usb_monitormsg(USB_MONITOR_APP_RMMOD_USB_HID);
        }
        break;
        case DEV_IOC_USR_HWSC_USB_HID_REMOVE:
        {
            set_usb_monitormsg(USB_MONITOR_USB_HID_REMOVE);
        }
        break;
        case DEV_IOC_USR_ADD_USBD_MODE:
        {
			if((Aux < USBD_UDISK)||(Aux > USBD_CHARGE))
			{
				__wrn("%s,DEV_IOC_USR_ADD_USBD_MODE,Aux=%d,err\n",__FUNCTION__,Aux);
				return -1;
	 		}

            return 0;

			__wrn("%s,DEV_IOC_USR_ADD_USBD_MODE,Aux=%d,add %s mode.\n",__FUNCTION__,Aux,(Aux == USBD_UDISK) ? "udisk" : "uvc");
			//添加模式
			add_usbd_support_mode(Aux);

            //try usb device imediatlly
            if(USBD_UDISK == Aux)
            {
                usb_hw_scan_end_host_scan();
                clear_forbid_device_mode();
            }
            
            return EPDK_OK;
        }
        case DEV_IOC_USR_INIT_HOST_CONTROLER:
        {
            usb_monitor_info_t  *usb_monitor_info = usb_monitor_info_global;

            if(usb_monitor_info)
            {
                __wrn("DEV_IOC_USR_INIT_HOST_CONTROLER...\n");
                host_detect_init(&usb_monitor_info->hw_scan_info);
            }
            
            return EPDK_OK;
        }       
        case DEV_IOC_USR_DEINIT_HOST_CONTROLER:
        {
            usb_monitor_info_t  *usb_monitor_info = usb_monitor_info_global;

            if(usb_monitor_info)
            {
                __wrn("DEV_IOC_USR_DEINIT_HOST_CONTROLER...\n");
                host_detect_exit(&usb_monitor_info->hw_scan_info);
            }
            
            return EPDK_OK;
        }
        default:
            return EPDK_FAIL;
    }

    return EPDK_OK;
}


__dev_devop_t monitor_ops =
{
    monitor_Open,
    monitor_Close,
    monitor_Read,
    monitor_Write,
    monitor_Ioctrl
};

