/*
*********************************************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*                                            device monitor module
*
*                                     (c) Copyright 2010-2011, kevin.z.m China
*                                             All Rights Reserved
*
* File    : drv_monitor.c
* By      : kevin.z
* Version : V1.00
* Date    : 2010-3-9 20:12
*********************************************************************************************************
*/
#include  "drv_monitor_i.h"


static __drv_monitor_t  drv_monitor;
extern __dev_devop_t    monitor_ops;



/*
*********************************************************************************************************
*                           MONITOR DRIVER MODULE INIT
*
*Description: monitor driver module init.
*
*Arguments  : None.
*
*Return     : result.
*********************************************************************************************************
*/
__s32 MInit(void)
{
	__inf("monintor driver init!\n");
	eLIBs_memset(&drv_monitor, 0, sizeof(__drv_monitor_t));
	return EPDK_OK;
}


/*
*********************************************************************************************************
*                           MONITOR DRIVER MODULE EXIT
*
*Description: monitor driver module exit.
*
*Arguments  : None.
*
*Return     : result;
*********************************************************************************************************
*/
__s32 MExit(void)
{
	__inf("monintor driver exit!\n");
	eLIBs_memset(&drv_monitor, 0, sizeof(__drv_monitor_t));
	return EPDK_OK;
}


/*
*********************************************************************************************************
*                           OPEN MONITOR DRIVER
*
*Description: open monitor driver.
*
*Arguments  : None.
*
*Return     : result;
*               0,  open monitor driver failed;
*              !0,  monitor driver handle.
*********************************************************************************************************
*/
__mp *MOpen(__u32 mid, __u32 mod)
{
	drv_monitor.mid = mid;
	return (__mp *)&drv_monitor;
}


/*
*********************************************************************************************************
*                           CLOSE MONITOR DRIVER
*
*Description: close monitor driver.
*
*Arguments  : None.
*
*Return     : result;
*               EPDK_OK,    close monitor driver successed;
*               EPDK_FAIL,  close monitor driver failed;
*********************************************************************************************************
*/
__s32 MClose(__mp *mp)
{
	if(drv_monitor.used || drv_monitor.devhdl)
	{
		__wrn("monitor driver is used by someone!");
		return EPDK_FAIL;
	}
	drv_monitor.mid = 0;
	return EPDK_OK;
}


/*
*********************************************************************************************************
*                           MONITOR DRIVER MODULE READ
*
*Description: monitor driver module read, do nothing.
*
*Arguments  :
*
*Return     :
*
*Note       :
*********************************************************************************************************
*/
__u32 MRead(void *pdata, __u32 size, __u32 n, __mp *mp)
{
	return 0;
}
/*
*********************************************************************************************************
*                           MONITOR DRIVER MODULE WRITE
*
*Description: monitor driver module write, do nothing.
*
*Arguments  :
*
*Return     :
*
*Note       :
*********************************************************************************************************
*/
__u32 MWrite(const void *pdata, __u32 size, __u32 n, __mp *mp)
{
	return 0;
}

/*
*********************************************************************************************************
*                           MONITOR DRIVER MODULE IO CONTROL
*
*Description: monitor driver module IO control.
*
*Arguments  : mp        the handle of the dac driver module;
*             cmd       the command send to dac driver;
*             aux       user define;
*             pbuffer   user define;
*
*Return     :
*********************************************************************************************************
*/
__s32 MIoctrl(__mp *mp, __u32 cmd, __s32 aux, void *pbuffer)
{
	switch(cmd)
	{
		case DRV_CMD_PLUGIN:
		{
			monitor_init();
			drv_monitor.devhdl = esDEV_DevReg(DEV_CLASS_HWSC, "monitor", &monitor_ops, 0);
			if(!drv_monitor.devhdl)
			{
				__err("Register device monitor failed!\n");
			}
			drv_monitor.used++;
			break;
		}

		case DRV_CMD_PLUGOUT:
		{
			monitor_exit();
			esDEV_DevUnreg(drv_monitor.devhdl);
			drv_monitor.devhdl = 0;
			drv_monitor.used--;
			break;
		}

		case DRV_CMD_GET_STATUS:
		{
			return drv_monitor.used;
		}
	}

	return EPDK_OK;
}


