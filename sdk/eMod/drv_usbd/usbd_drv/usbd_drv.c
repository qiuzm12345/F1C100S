/*
**************************************************************************************************
*                                                                                                *
* MMMMMMMM  MMMMMMM    MMMMMMM  MMMMMMMM    MMMMMMMM       MM      MM    MMMMMMMMMMMMM           *
*    MMM      MMM        MMM      MMM          MM      MM        . MM        MMM        MM       *
*    MMM      MMM        MMM      MMM          MM      MM          MM        MMM        MM.      *
*    MMM      MMM        MMM      MMM          MM    . MM          MM        MMM        MMMM     *
*    MMM      MMM        MMM      MMM          MM      MMMM                  MMM        MM       *
*    MMMMMMMMMMMM        MMM      MMM          MM          MMMM              MMMMMMMMMMM         *
*    MMM      MMM        MMM      MMM          MM              MMMM          MMM          .      *
*    MMM      MMM        MMM      MMM          MM                . MM        MMM          MM     *
*    MMM      MMM        MMM      MMM          .     MM            MMMM      MMM          MMMM   *
*    MMM      MMM        MM        MM                MM            MM.       MMM          MM     *
*    MMM      MMM  .     MM        MM.               MMMM          MM        MMM          MM     *
* MMMMMMMM  MMMMMMM  MM.                MMMMM         MM      MMMM        MMMMMMMMMMMMM.         *
*                                                                                                *
**************************************************************************************************
*/

/*
**************************************************************************************************
*									               USB Device Driver
*
* File        :  usbd_drv.c
* Version     :  V1.0
* By          :  javen
* Data        :  2008-11-24
* description :  usbd driver
* histoy      :  none
***************************************************************************************************
*/
#include "usb_config.h"
#include "usb_base_types.h"

#include "udc_platform_os.h"
#include "usb_ch9.h"
#include "usb_list.h"
#include "usb_slave_interface.h"
#include "usb_slave_hid.h"
#include "usb_slave_cdc.h"
#include "usb_slave_msc.h"
#include "usbd_udc.h"
#include "uac.h"


#include  "usbd_drv.h"

usbd_t  usb_drv;
u8  is_msc_init = 0;  ///msc_init是否初始化
u8  is_usb_audio = 0;
u32 FEL_ENDPOINTS = 3;


/*------------------------------------------------------------*/

/*
*********************************************************************
*                     MInit
*
* Description:
*
*
* Parameters:
*    pdata  :
*    size   :
*    n     	:
*    mp 	:
*
* Return value:
*    0 : 成功
*   !0 : 失败
*
* note:
*
*********************************************************************
*/
__s32 MInit(void)
{
	DMSG_INFO("usbd insmod\n");
//{
//    __u32 temp = 1;
//    while(temp);
//}
	//movie to plugin, by Bayden 12.03.30
	//if(__udc_init() != 0){
	//	__wrn("usbd_drv: __udc_init failed\n");
	//    return -1;
	//}

	usb_drv.used = 0;

	return EPDK_OK;
}

/*
*********************************************************************
*                     MExit
*
* Description:
*
*
* Parameters:
*    pdata  :
*    size   :
*    n     	:
*    mp 	:
*
* Return value:
*    0 : 成功
*   !0 : 失败
*
* note:
*
*********************************************************************
*/
__s32 MExit(void)
{
	s32   ret = EPDK_OK;

	DMSG_INFO("usbd rmmod\n");

	if(__udc_exit() != 0){
		DMSG_PANIC("usbd_drv: __udc_exit failed\n");
		ret = EPDK_FAIL;
	}

	if(usb_drv.used){
		DMSG_PANIC("usbd_drv: operation error, remove usbd_drv when msc_drv is running\n");

		usb_drv.used = 0;
		func_msc_exit();

		return EPDK_FAIL;
	}

	usb_drv.used = 0;

	DMSG_INFO("usbd rmmod complete\n");

	return ret;
}

/*
*********************************************************************
*                     MOpen
*
* Description:
*
*
* Parameters:
*    pdata  :
*    size   :
*    n     	:
*    mp 	:
*
* Return value:
*    0 : 成功
*   !0 : 失败
*
* note:
*
*********************************************************************
*/
__mp  *MOpen(__u32 mid, __u32 mode)
{
	usb_drv.mid = mid;
	return (__mp *)&usb_drv;
}

/*
*********************************************************************
*                     MClose
*
* Description:
*
*
* Parameters:
*    pdata  :
*    size   :
*    n     	:
*    mp 	:
*
* Return value:
*    0 : 成功
*   !0 : 失败
*
* note:
*
*********************************************************************
*/
__s32 MClose(__mp *mp)
{
	return EPDK_OK;
}

/*
*********************************************************************
*                     MRead
*
* Description:
*
*
* Parameters:
*    pdata  :
*    size   :
*    n     	:
*    mp 	:
*
* Return value:
*    0 : 成功
*   !0 : 失败
*
* note:
*
*********************************************************************
*/
__u32 MRead(void *pdata, __u32 size, __u32 n, __mp *mp)
{
	return EPDK_OK;
}

/*
*********************************************************************
*                     MWrite
*
* Description:
*
*
* Parameters:
*    pdata  :
*    size   :
*    n     	:
*    mp 	:
*
* Return value:
*    0 : 成功
*   !0 : 失败
*
* note:
*
*********************************************************************
*/
__u32 MWrite(const void *pdata, __u32 size, __u32 n, __mp *mp)
{
	return EPDK_OK;
}

/*
*********************************************************************
*                     MIoctrl
*
* Description:
*    msc 反绑定。释放msc 的所有资源
*
* Parameters:
*    mp      :  设备句柄
*    cmd     :  命令
*    aux     :  设备类型
*    pbuffer :  设备参数
*
* Return value:
*    0 : 成功
*   !0 : 失败
*
* note:
*    在gadget 注销msc 时调用
*
*********************************************************************
*/
__s32 MIoctrl(__mp *mp, __u32 cmd, __s32 aux, void *pbuffer)
{
	int ret = -1;

	if(mp == NULL || mp != (__mp *)&usb_drv){
		DMSG_PANIC("usbd: The parameter from hotplug to usbd is wrong\n");
		DMSG_PANIC("usbd: cmd= %x, aux=%d\n", cmd, aux);
		DMSG_PANIC("usbd: may be \"mp\" is NULL, or it not belong to usbd\n");

		return EPDK_FAIL;
	}

	DMSG_INFO("MIoctrl: cmd = 0x%x, aux = 0x%x\n", cmd, aux);
	switch(cmd){
		case  DRV_CMD_PLUGIN:
			//if(pbuffer == NULL){
			//	__wrn("usbd: The parameter from hotplug to usbd is wrong\n");
			//	__wrn("usbd: cmd= %x, aux=%d, pbuffer=%x\n", cmd, aux, pbuffer);

			//	return EPDK_FAIL;
			//}

			if(aux == DEV_IOC_USR_USBD_AUX_UAC)
			{
				is_usb_audio = 1;
			}

			if(1 == is_usb_audio)
			{
				FEL_ENDPOINTS = 4;
			}
			else
			{
				FEL_ENDPOINTS = 3;
			}
			if (DEV_IOC_USR_USBD_AUX_HID == aux) {
				//msc只加载一次
			  if (!usb_drv.used)
			  {
				  if (__udc_init() != 0)
				  {
					  DMSG_PANIC("usbd_drv: __udc_init failed");
					  return -1;
				  }

				  ret = func_hid_init();
				  if (ret != 0)
				  {
					  DMSG_PANIC("PANIC :  func_msc_init failed");
					  return EPDK_FAIL;
				  }
				  is_msc_init = 1;
			  }
		  }
		else if (DEV_IOC_USR_USBD_AUX_CDC == aux) {
				//msc只加载一次
			  if (!usb_drv.used)
			  {
				  if (__udc_init() != 0)
				  {
					  DMSG_PANIC("usbd_drv: __udc_init failed");
					  return -1;
				  }

				  ret = func_cdc_init();
				  if (ret != 0)
				  {
					  DMSG_PANIC("PANIC :  func_msc_init failed");
					  return EPDK_FAIL;
				  }
				  is_msc_init = 1;
			  }
		  }
			else if(aux < DEV_IOC_USR_USBD_AUX_UVC && aux >= 0){
				//msc只加载一次
				if(!usb_drv.used && is_msc_init == 0){

					if(__udc_init() != 0){
						DMSG_PANIC("usbd_drv: __udc_init failed\n");
						return -1;
					}

					ret = func_msc_init();
					if(ret != 0){
						DMSG_PANIC("PANIC :  func_msc_init failed\n");
						return EPDK_FAIL;
					}

					is_msc_init = 1;
				}

				//加载盘符
				ret = func_msc_ioctl(cmd, aux, pbuffer);
				if(ret != 0){
					DMSG_PANIC("PANIC :  func_msc_ioctl failed\n");
					return EPDK_FAIL;
					}
			}
			else if(aux == DEV_IOC_USR_USBD_AUX_UAC){

				//msc只加载一次
				if(!usb_drv.used && is_msc_init == 0){

					if(__udc_init() != 0){
						DMSG_PANIC("usbd_drv: __udc_init failed\n");
						return -1;
					}

					ret = uac_init();
					if(ret != 0){
						DMSG_PANIC("err:  uac_init failed\n");
						return EPDK_FAIL;
					}

					is_msc_init = 1;
				}

				//加载盘符
				ret = uac_ioctrl(cmd, aux, pbuffer);
				if(ret != 0){
					DMSG_PANIC("err:  uac_ioctrl failed\n");
					return EPDK_FAIL;
				}
			}
			//只有加载盘符成功才能加1
			usb_drv.used++;
		break;

		case  DRV_CMD_PLUGOUT:
			//防止没有发plugin，就直接发plugout
			if(usb_drv.used == 0){
				DMSG_PANIC("PANIC :  msc drv is not insmod\n");
				return EPDK_FAIL;
			}

			if(aux == DEV_IOC_USR_USBD_AUX_UAC)
			{
				is_usb_audio = 0;
			}

			if(aux < DEV_IOC_USR_USBD_AUX_UVC && aux >= 0){
				//卸载盘符
				ret = func_msc_ioctl(cmd, aux, pbuffer);
				if(ret != 0){
					DMSG_PANIC("PANIC :  func_msc_ioctl failed\n");
					return EPDK_FAIL;
				}

				//消息计数的处理应该在func_msc_ioctl之后，只有当处理成功以后才能减1
				usb_drv.used--;

				//卸载msc驱动
				if(usb_drv.used == 0 && is_msc_init == 1){
					ret = func_msc_exit();
					if(ret != 0){
						DMSG_PANIC("PANIC :  func_msc_exit failed\n");
							return EPDK_FAIL;
						}

						is_msc_init = 0;
				}
			}
			else if(aux == DEV_IOC_USR_USBD_AUX_UAC)
			{
				//卸载盘符
				ret = uac_ioctrl(cmd, aux, pbuffer);
				if(ret != 0){
					DMSG_PANIC("err:  uac_ioctrl failed\n");
					return EPDK_FAIL;
				}

				//消息计数的处理应该在func_msc_ioctl之后，只有当处理成功以后才能减1
				usb_drv.used--;

				//卸载msc驱动
				if(usb_drv.used == 0 && is_msc_init == 1){
					ret = uac_exit();
					if(ret != 0){
						DMSG_PANIC("err:  uac_exit failed\n");
						return EPDK_FAIL;
					}

					is_msc_init = 0;
				}
			}
            else if (aux == DEV_IOC_USR_USBD_AUX_HID)
            {
                ret = hid_ioctrl(cmd, aux, pbuffer);
                if (ret != 0)
                {
                    DMSG_PANIC("err:  hid_ioctrl failed");
                    return EPDK_FAIL;
                }
                usb_drv.used--;
                if (usb_drv.used == 0 && is_msc_init == 1)
                {
                    ret = func_hid_exit();
                    if (ret != 0)
                    {
                        DMSG_PANIC("err:  func_hid_exit failed");
                        return EPDK_FAIL;
                    }
                    is_msc_init = 0;
                }
            }            
			else if (aux == DEV_IOC_USR_USBD_AUX_CDC)
            {
                ret = cdc_ioctrl(cmd, aux, pbuffer);
                if (ret != 0)
                {
                    DMSG_PANIC("err:  hid_ioctrl failed");
                    return EPDK_FAIL;
                }
                usb_drv.used--;
                if (usb_drv.used == 0 && is_msc_init == 1)
                {
                    ret = func_cdc_exit();
                    if (ret != 0)
                    {
                        DMSG_PANIC("err:  func_hid_exit failed");
                        return EPDK_FAIL;
                    }
                    is_msc_init = 0;
                }
            }
		break;

		case DRV_CMD_GET_STATUS:  //获得驱动的状态
		{
			if(usb_drv.used){
				return DRV_STA_BUSY;
			}else{
				return DRV_STA_FREE;
			}
		}

		default:
			DMSG_PANIC("usbd_drv: cmd=%x is not support\n", cmd);
			return  EPDK_FAIL;
	}
	return EPDK_OK;
}
