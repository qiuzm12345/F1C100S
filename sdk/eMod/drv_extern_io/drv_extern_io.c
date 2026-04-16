/*
*********************************************************************************************************
*											        ePDK
*						            the Easy Portable/Player Develop Kits
*									           hello world sample
*
*						        (c) Copyright 2006-2007, Steven.ZGJ China
*											All	Rights Reserved
*
* File    : drv_extern_io.c
* By      : jerry
* Version : V1.00
*********************************************************************************************************
*/
#include "drv_extern_io_i.h"
__drv_extern_io drv_extern_io={0,0,0};
extern __dev_devop_t extern_io_dev_ops;
/*
****************************************************************************************************
*
*             drv_extern_ioInit
*
*  Description:
*       drv_extern_ioInit
*
*  Parameters:
*
*  Return value:
*       EPDK_OK
*       EPDK_FAIL
****************************************************************************************************
*/
__s32 drv_extern_io_mInit(void)
{
	__msg("%s %d====\n", __FILE__, __LINE__);
	return EPDK_OK;
}

/*
****************************************************************************************************
*
*             drv_extern_ioExit
*
*  Description:
*       drv_extern_ioExit
*
*  Parameters:
*
*  Return value:
*       EPDK_OK
*       EPDK_FAIL
****************************************************************************************************
*/
__s32 drv_extern_io_mExit(void)
{
	drv_extern_io.used = 0;
	__msg("%s %d====\n", __FILE__, __LINE__);
	return EPDK_OK;
}

/*
****************************************************************************************************
*
*             drv_extern_ioOpen
*
*  Description:
*       drv_extern_ioOpen
*
*  Parameters:
*
*  Return value:
*       EPDK_OK
*       EPDK_FAIL
****************************************************************************************************
*/
__mp *drv_extern_io_mOpen(__u32 mid, __u32 mod)
{
	__s32 cpu_sr;

	ENTER_CRITICAL(cpu_sr);
	drv_extern_io.mid	= mid;
	drv_extern_io.used	= 1;
	EXIT_CRITICAL(cpu_sr);
	__msg("%s %d====\n", __FILE__, __LINE__);
	return (__mp *)(&drv_extern_io);
}

/*
****************************************************************************************************
*
*             drv_extern_ioClose
*
*  Description:
*       drv_extern_ioClose
*
*  Parameters:
*
*  Return value:
*       EPDK_OK
*       EPDK_FAIL
****************************************************************************************************
*/
__s32 drv_extern_io_mClose(__mp *mp)
{
	__msg("%s %d====\n", __FILE__, __LINE__);
	return EPDK_OK;
}

/*
****************************************************************************************************
*
*             drv_extern_ioRead
*
*  Description:
*       drv_extern_ioRead
*
*  Parameters:
*
*  Return value:
*       size*n
*
****************************************************************************************************
*/
__u32 drv_extern_io_mRead(void *pdata, __u32 size, __u32 n, __mp *mp)
{
	__msg("%s %d====\n", __FILE__, __LINE__);
	return 0;
}
/*
****************************************************************************************************
*
*             drv_extern_ioWrite
*
*  Description:
*       drv_extern_ioWrite
*
*  Parameters:
*
*  Return value:
*       size*n
*
****************************************************************************************************
*/
__u32 drv_extern_io_mWrite(const void *pdata, __u32 size, __u32 n, __mp *mp)
{
	__msg("%s %d====\n", __FILE__, __LINE__);
	return 0;
}

/*
****************************************************************************************************
*
*             drv_extern_ioIoctrl
*
*  Description:
*       drv_extern_ioIoctrl
*
*  Parameters:
*
*  Return value:
*       EPDK_OK
*       EPDK_FAIL
****************************************************************************************************
*/
__s32 drv_extern_io_mIoctrl(__mp *mp, __u32 cmd, __s32 aux, void *pbuffer)
{
	__s32 cpu_sr = 0;

	switch(cmd)
	{
		case DRV_CMD_PLUGIN:
		{
			drv_extern_io.regHdle = esDEV_DevReg("BUS", "EXTIO", &extern_io_dev_ops, (void *)0);
			if(!drv_extern_io.regHdle) 
			{
				__log("BUS EXTIO registered Error!\n");
				return EPDK_FAIL;
			}
			__log("BUS EXTIO initialize succeeded!\n");
			return EPDK_OK;
		}
		case DRV_CMD_PLUGOUT:
		{
			if(!drv_extern_io.regHdle) 
			{
				esDEV_DevUnreg(drv_extern_io.regHdle);
				ENTER_CRITICAL(cpu_sr);
				drv_extern_io.regHdle	= NULL;
				EXIT_CRITICAL(cpu_sr);
				__log("BUS EXTIO Unregistered \n");
			}
			return EPDK_OK;
		}
		default:
			break;
	}
	return EPDK_FAIL;
}


