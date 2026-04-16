/*
**********************************************************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*                                              eMOD Sub-System
*
*                                   (c) Copyright 2007-2009, Steven.ZGJ.China
*                                             All Rights Reserved
*
* Moudle  : device management system
* File    : sdmmc_monitor.c
*
* By      : Jerry
* Version : v1.0
* Date    : 2008-11-8 16:40:18
**********************************************************************************************************************
*/
#include  "sdmmc_monitor_private.h"

#define	NO_CARD_PLUGIN	1
#define	HAS_CARD_PLUGIN	0
#define SDC_COUNT                       2

static sdmc_monitor_control sdmc_ctrl[2] = {{0,0}, {0,0}};
static __hdle  card_pin_hd[2] = {NULL};

static int debug_mode;
extern int usbd_exist;
extern int sdmmc_exist;
extern char* pl[];

static unsigned int sd_plugin  = 0; // can't plug in
static unsigned int sd_plugout = 0;
static unsigned int sd_read_write_fail = 0;

__s32 	detect_gpio_type = 0;
__u8 	detect_mcuio_num	=0x00;

void sdmmc_set_read_write_flag(__s32 flag)
{
	DebugPrintf("sdmmc_set_read_write_flag=%d\n", flag);
	sd_read_write_fail = flag;
}

void sdmmc_plugin_set_flag(void)
{
	__s32 cpu_sr = 0;

	ENTER_CRITICAL(cpu_sr);
	sd_plugin  = 1; // can plug in
	sd_plugout = 1; // can plug out
	EXIT_CRITICAL(cpu_sr);
}

void sdmmc_plugout_set_flag(void)
{
	__s32 cpu_sr = 0;

	ENTER_CRITICAL(cpu_sr);
	sd_plugin  = 0;
	sd_plugout = 0;
	EXIT_CRITICAL(cpu_sr);
}


/*
*******************************************************************************
*                     is_sdmmc_plugin
*
* Description:
*    检查device的工作状态
*
* Parameters:
*    无
*
* Return value:
*    0: 连接
*   !0: 未连接
*
* note:
*    无
*
*******************************************************************************
*/
static __u32  is_sdmmc_plugin(__u8 card_socket)
{
	__u32 ret = EPDK_FAIL;
	__s32 pin_state = NO_CARD_PLUGIN;

	if(1 == sd_read_write_fail)
	{
		sd_read_write_fail = 0;
		return NO_CARD_PLUGIN;
	}

	if(0 == detect_gpio_type)
	{
		if(card_pin_hd[card_socket])
		{
			pin_state = esPINS_ReadPinData(card_pin_hd[card_socket], 0);  //获取电平
		}
	}
	else if(1 == detect_gpio_type)
	{
		ES_FILE *extern_io_hdle = NULL;

		extern_io_hdle	= eLIBs_fopen("b:\\BUS\\EXTIO", "rb+");
		if(extern_io_hdle)
		{
			ret = eLIBs_fioctrl(extern_io_hdle, DRV_EXTIO_CMD_READ_PIN, detect_mcuio_num, (void*)&pin_state);
			eLIBs_fclose(extern_io_hdle);

			if(EPDK_OK == ret)
			{
				__wrn("sd_iic read exio succ\n");
			}
			else
			{
				__log("sd_iic read exio fail\n");
			}
		}
		else
		{
			__log("SD Detect : request open exio fail\n");
		}
	}

	return pin_state;
}

/*global*/
/*
**********************************************************************************************************************
*                                               sdmmc_monitor_init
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
__s32  sdmmc_monitor_init(void)
{
	__target_para_t  target;
	user_gpio_set_t  gpio_set[1];
	__s32            	ret;

	esKSRV_GetTargetPara(&target);
	debug_mode = target.debugenable;

	card_pin_hd[0] = NULL;
	card_pin_hd[1] = NULL;
	if(!debug_mode)
	{
		//try to request sdmmc detect pin
		eLIBs_memset(gpio_set, 0, sizeof(user_gpio_set_t));
		ret = esCFG_GetKeyValue("sddet_para", "gpiotype", &detect_gpio_type, sizeof(__s32));
		/*detect_gpio_type   : extern io flag,   1  : EXTERN GPIO   0 or other:   SOC GPIO,  */
		if((EPDK_FAIL == ret) || (detect_gpio_type > 1))
		{
			detect_gpio_type	= 0;
		}

		if(0 == detect_gpio_type)
		{
			ret = esCFG_GetKeyValue("sddet_para", "detect_pin", (int *)gpio_set, sizeof(user_gpio_set_t)/4);
			if(!ret)
			{
				card_pin_hd[0] = esPINS_PinGrpReq(gpio_set, 1);
				if(!card_pin_hd[0])
				{
					__wrn("SD Detect : request detect pin fail\n");

					goto _card_detect_init_fail;
				}
				__wrn("sd dectect pin port = %d, pin_num = %d\n", gpio_set->port, gpio_set->port_num);
			}
		}
		else
		{
			__s32 pinbit = 0;
			ret = esCFG_GetKeyValue("sddet_para", "pinbit", &pinbit, sizeof(__s32));
			if(EPDK_FAIL == ret)
			{
				__log("warning : please set the pinbit for extern io in config file!!\n");
			}
			else
			{
				detect_mcuio_num = 1 << pinbit;
			}
		}

		/*检测MS卡*/
		eLIBs_memset(&gpio_set, 0, sizeof(user_gpio_set_t));
		ret = esCFG_GetGPIOSecData("msdet_para", (void *)gpio_set, 1);
		if(!ret && gpio_set->port)
		{
			card_pin_hd[1] = esPINS_PinGrpReq(gpio_set, 1);
			if(!card_pin_hd[1])
			{
				__wrn("MS Detect : request detect pin fail\n");

			}
			__wrn("ms dectect pin port = %d, pin_num = %d\n", gpio_set->port, gpio_set->port_num);
		}

		sdmc_ctrl[0].sdmmc_debounce_count = 2;
		sdmc_ctrl[1].sdmmc_debounce_count = 2;
	}

	return EPDK_OK;

_card_detect_init_fail:
	if(card_pin_hd[0])
	{
		esPINS_PinGrpRel(card_pin_hd[0], 1);
		card_pin_hd[0] = NULL;
	}
	if(card_pin_hd[1])
	{
		esPINS_PinGrpRel(card_pin_hd[1], 1);
		card_pin_hd[1] = NULL;
	}

	return EPDK_FAIL;
}
/*
**********************************************************************************************************************
*                                               sdmmc_monitor_eixt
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
__s32  sdmmc_monitor_exit(void)
{
	/*释放gpio句柄*/
	if(card_pin_hd[0])
	{
		esPINS_PinGrpRel(card_pin_hd[0], 1);
	}

	if(card_pin_hd[1])
	{
		esPINS_PinGrpRel(card_pin_hd[1], 1);
	}

	return EPDK_OK;
}
/*
*******************************************************************************
*                     sdmc_state_check
*
* Description:
*    检查sdmc的工作状态
*
* Parameters:
*    无
*
* Return value:
*    无
*
* note:
*    每过0.5s就去检查sdmc的工作状态。
*
*******************************************************************************
*/
void  sdmmc_state_check(void)
{
	__u8    i;
	__s32   res;

	for(i = 0; i < SDC_COUNT; i++)
	{
		if((0 == i) && (detect_gpio_type == 0) && (NULL == card_pin_hd[i]))
		{
			//eLIBs_printf("card_pin_hd[%d] = 0x%X\n", i, card_pin_hd[i]);
			continue;
		}
		else if((1 == i) && (NULL == card_pin_hd[i]))
		{
			//eLIBs_printf("card_pin_hd[%d] = 0x%X\n", i, card_pin_hd[i]);
			continue;
		}

		if(is_sdmmc_plugin(i) == HAS_CARD_PLUGIN)        //有卡，低电平
		{
			//只有sd卡加载成功后才会向usb或者应用程序报告sd卡已经加载
			if(sd_plugin)
			{

				/*
				 *********************************
				 * 如果USBD存在，向USBD插入媒体
				 **********************************
				 */
				if(usbd_exist)
				{
					char   pn[MAX_PART_NAME_LEN] = {0};
					char   dn[14] = "SDMMC-DISK:";
					int    k = 0;

					dn[11] = '0' + i;
					dn[12] = '0';
					dn[13] = 0;
					for(k = 0; k < 6; k++)
					{
						if(eLIBs_GetPTName(pl[k], pn)!=EPDK_OK)
						{
							continue;
						}
						eLIBs_printf("pn %s\n", pn);

						eLIBs_printf("dn %s\n", dn);
						if(!eLIBs_strncmp(pn, dn, 13))
						{
							if(debug_mode)
							{
								esDEV_Plugin("\\drv\\usbd_msc.drv", 1+k, pl[k], 0);
							}
							else
							{
								esDEV_Plugin("\\drv\\usbd_msc.drv", 1+k, pl[k], 0);
							}
							break;
						}
					}
				}
				sdmmc_exist++;
			   sd_plugin = 0;
				/*
				 *********************************
				 * 向系统发送广播消息，通知应用程序
				 **********************************
				 */
				{
					__epos_kmsg_t        * msg;
					/* msg must alloc memory by balloc function     */
					msg = (__epos_kmsg_t *)esMEMS_Balloc(sizeof(__epos_kmsg_t));
					if(!msg)
					{
						__wrn("balloc fail!\n");
						return;
					}
					msg->target       = KMSG_TGT_BROADCST;
					msg->message      = KMSG_VAL_DEV_PLUGIN;
					msg->prio         = KMSG_PRIO_HIGH;
					msg->l.para       = KMSG_VAL_DEV_SDMMC;
					__wrn("------------------------------------------------\n");
					__wrn("SDMMC monittor send plug-in message to kserver!\n");
					__wrn("------------------------------------------------\n");
					esKSRV_SendMsgEx((void *)msg);
				}
			}

			if(!sdmc_ctrl[i].sdmc_connect)
			{
				-- sdmc_ctrl[i].sdmmc_debounce_count;
			}
			else
			{
				continue;
			}
			if(sdmc_ctrl[i].sdmmc_debounce_count <= 0)
			{
				sdmc_ctrl[i].sdmc_connect = 1;

				/*
						****************************************
						*通知hotplug，sdmc device已经连接上了
						****************************************
						*/
				__wrn("check_sdmc_state sdmc device is dectet\n");
				{
					__dev_dskinfo_t dskinfo;
					__dev_blkinfo_t blkinfo[1];
					eLIBs_strncpy((char *)dskinfo.name, "SDMMC-DISK", 16);
					dskinfo.n = 1;
					dskinfo.info = blkinfo;
					blkinfo[0].hiddennum = 0;
					blkinfo[0].headnum   = 2;
					blkinfo[0].secnum    = 4;
					blkinfo[0].partsize  = 0;

					if(1)//(i == 0)
					{
						DebugPrintf("plug in sdmmc.drv...\n");
						//res = esDEV_Plugin("\\drv\\sdmmc.drv", 0, (void *)&dskinfo, 0);
						res = esDEV_Plugin("\\drv\\sdmmc.drv", i, 0, 0);
					}
					else
					{
						DebugPrintf("plug in ms.drv...\n");
						res = esDEV_Insmod("\\drv\\ms.drv", 0, (void *)&dskinfo);
					}

					if(res)
					{
						__wrn("something error when plugin sdcard\n");
						return;
					}
				}
			}
		}
		else
		{
			if(sdmc_ctrl[i].sdmc_connect)
			{
				if(sd_plugin == 0)
				{
				if(usbd_exist)
				{
					char   pn[MAX_PART_NAME_LEN] = {0};
					char   dn[14] = "SDMMC-DISK:";
					int    k = 0;
					dn[11] = '0' + i;
					dn[12] = '0';
					dn[13] = 0;
					for(k=0;k<10;k++)
					{
						if(eLIBs_GetPTName(pl[k], pn)!=EPDK_OK)
						{
							continue;
						}
						if(!eLIBs_strncmp(pn, dn, 13))
						{

							if(debug_mode)
							{
								esDEV_Plugout("\\drv\\usbd_msc.drv", 1+k);
							}
							else
							{
								esDEV_Plugout("\\drv\\usbd_msc.drv", 1+k);
							}
							break;
						}
					}
				}
				sdmmc_exist--;

				/*
				 *********************************
				 * 向系统发送广播消息，通知应用程序
				 **********************************
				 */
				{
					__epos_kmsg_t        * msg;
					/* msg must alloc memory by balloc function     */
					msg = (__epos_kmsg_t *)esMEMS_Balloc(sizeof(__epos_kmsg_t));
					if(!msg)
					{
						__wrn("balloc fail!\n");
						return;
					}
					msg->target       = KMSG_TGT_BROADCST;
					msg->message      = KMSG_VAL_DEV_PLUGOUT;
					msg->prio         = KMSG_PRIO_HIGH;
					msg->l.para       = KMSG_VAL_DEV_SDMMC;
					__wrn("------------------------------------------------\n");
					__wrn("SDMMC monittor send plug-out message to kserver!\n");
					__wrn("------------------------------------------------\n");

					esKSRV_SendMsgEx((void *)msg);
					}
				}

				sdmc_ctrl[i].sdmc_connect = 0;
			   /*
				****************************************
				* 通知hotplug，sdmc device已经移除了
				****************************************
				*/
				__wrn("check_sdmc_state sdmc device is remove\n");
				if(1)//(i == 0)
				{
					esDEV_Plugout("\\drv\\sdmmc.drv", i);
				}
				else
				{
					esDEV_Plugout("\\drv\\ms.drv", 0);
				}
			}
			sdmc_ctrl[i].sdmmc_debounce_count = 2;
			sdmc_ctrl[i].sdmc_connect = 0;
		}
	}
	return;
}

