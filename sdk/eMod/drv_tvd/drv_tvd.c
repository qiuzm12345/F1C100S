/*
*********************************************************************************************************
*                                                    MELIS
*                                    the Easy Portable/Player Develop Kits
*                                                 TVD Driver
*
*                                    (c) Copyright 2012-2016, Kingvan.Tong China
*                                             All Rights Reserved
*
* File    : drv_tvd.h
* By      : Kingvan
* Version : v1.0
* Date    : 2012-9-27
* Descript:
* Update  : date                auther         ver     notes
*           2012-9-27 11:09:13  Kingvan.Tong   2.0     build the file.
*********************************************************************************************************
*/

#include "drv_tvd_i.h"

extern __s32 TVD_DEV_NODE_Init_Part1(void);  //TVD_DEV_NODE的初始化的第一部分
extern __s32 TVD_DEV_NODE_Init_Part2(__u32 tvd_channle,__u32 system);
extern __s32 TVD_DEV_NODE_Exit(void);

extern __hdle DEV_TVD_Open(void * open_arg, __u32 mode);
extern __s32 DEV_TVD_Close(__hdle htvd);
extern __u32 DEV_TVD_Read(void *pdata, __u32 size, __u32 n, __hdle hPower);
extern __u32 DEV_TVD_Write(const void *pdata, __u32 size, __u32 n, __hdle hPower);
extern __s32 DEV_TVD_Ioctrl(__hdle hPower, __u32 cmd, __s32 aux, void *pbuffer);

static 	__tvd_drv_t       tvd_drv;

///
/////////////////////////////////

/*
****************************************************************************************************
*
*             DRV_TVD_MInit
*
*  Description:
*       DRV_TVD_MInit
*
*  Parameters:
*
*  Return value:
*       EPDK_OK
*       EPDK_FAIL
****************************************************************************************************
*/

#define __msg(...) (eLIBs_printf("L%d(%s):", __LINE__, __FILE__),\
								 eLIBs_printf(__VA_ARGS__))
#define __wrn(...) (eLIBs_printf("L%d(%s):", __LINE__, __FILE__),\
								 eLIBs_printf(__VA_ARGS__))




__s32 DRV_TVD_MInit(void)
{
	__msg("DRV_TVD_MInit 1111\n");

		//check chip and sdk match or not

	//TVD设备节点的初始化，此时这些设备均未注册
	tvd_memset(&tvd_drv, 0, sizeof(__tvd_drv_t));
	if(EPDK_OK == TVD_DEV_NODE_Init_Part1())
	{
		tvd_drv.tvd_dev_entry.Open  = DEV_TVD_Open;
		tvd_drv.tvd_dev_entry.Close = DEV_TVD_Close;
		tvd_drv.tvd_dev_entry.Read  = DEV_TVD_Read;
		tvd_drv.tvd_dev_entry.Write = DEV_TVD_Write;
		tvd_drv.tvd_dev_entry.Ioctl = DEV_TVD_Ioctrl;
	}
	else
	{
		goto _err0;
	}
	tvd_drv.used = 0;
   // esMEM_RequestDramUsrMode(DRAM_USER_MODE_ENCODER);
	__msg("DRV_TVD_MInit 222 \n");

	return EPDK_OK;

_err0:
	TVD_DEV_NODE_Exit();
	tvd_memset(&tvd_drv, 0, sizeof(__tvd_drv_t));
	return EPDK_FAIL;
}
/*
****************************************************************************************************
*
*             DRV_TVD_MExit
*
*  Description:
*       DRV_TVD_MExit
*
*  Parameters:
*
*  Return value:
*       EPDK_OK
*       EPDK_FAIL
****************************************************************************************************
*/
__s32 DRV_TVD_MExit(void)
{
	__inf("DRV_TVD_MExit\n");
	TVD_DEV_NODE_Exit();
	tvd_memset(&tvd_drv, 0, sizeof(__tvd_drv_t));
	//esMEM_ReleaseDramUsrMode(DRAM_USER_MODE_ENCODER);

	return EPDK_OK;
}
/*
****************************************************************************************************
*
*             DRV_TVD_MOpen
*
*  Description:
*       DRV_TVD_MOpen
*
*  Parameters:
*
*  Return value:
*       EPDK_OK
*       EPDK_FAIL
****************************************************************************************************
*/
__mp *DRV_TVD_MOpen(__u32 mid, __u32 mod)
{
	__inf("DRV_TVD_MOpen\n");
	tvd_drv.mid = mid;

	return (__mp *)&tvd_drv;
}

/*
****************************************************************************************************
*
*             DRV_TVD_MClose
*
*  Description:
*       DRV_TVD_MClose
*
*  Parameters:
*
*  Return value:
*       EPDK_OK
*       EPDK_FAIL
****************************************************************************************************
*/
__s32 DRV_TVD_MClose(__mp *mp)
{
	__inf("DRV_TVD_MClose\n");

	return EPDK_OK;
}
/*
****************************************************************************************************
*
*             DRV_TVD_MRead
*
*  Description:
*       DRV_TVD_MRead
*
*  Parameters:
*
*  Return value:
*       size*n
*
****************************************************************************************************
*/
__u32 DRV_TVD_MRead(void *pdata, __u32 size, __u32 n, __mp *mp)
{
	return EPDK_OK;
}
/*
****************************************************************************************************
*
*             DRV_TVD_MWrite
*
*  Description:
*       DRV_TVD_MWrite
*
*  Parameters:
*
*  Return value:
*       size*n
*
****************************************************************************************************
*/
__u32 DRV_TVD_MWrite(const void *pdata, __u32 size, __u32 n, __mp *mp)
{
	return EPDK_OK;
}
/*
****************************************************************************************************
*
*             DRV_TVD_MIoctrl
*
*  Description:
*       DRV_TVD_MIoctrl
*
*  Parameters:
*
*  Return value:
*       EPDK_OK
*       EPDK_FAIL
****************************************************************************************************
*/
__s32 DRV_TVD_MIoctrl(__mp *mp, __u32 cmd, __s32 aux, void *pbuffer)
{
	__s32   ret;

	switch(cmd)
	{
		case DRV_CMD_PLUGIN:
		{
			if(tvd_drv.used)
			{
				__wrn("tvd already used!\n");
				return EPDK_FAIL;
			}
			tvd_drv.hReg_TvdDevHdl = esDEV_DevReg("USER", "TVD", &tvd_drv.tvd_dev_entry, 0);
			if(!tvd_drv.hReg_TvdDevHdl)
			{
				__wrn("user tvd registered Error!\n");
				return EPDK_FAIL;
			}
			__inf("drv tvd reg ok!\n");

			ret = TVD_DEV_NODE_Init_Part2(aux,(__s32)pbuffer);

			if(ret != EPDK_OK)
			{
				return ret;
			}
			tvd_drv.used = 1;

			__inf("tvd drv plugin ok!\n");

			return EPDK_OK;
		}

		case DRV_CMD_PLUGOUT:
		{
			__inf("tvd DRV_CMD_PLUGOUT!\n");
			if(tvd_drv.used == 1)
			{
				if(!tvd_drv.hReg_TvdDevHdl)
				{
					__wrn("Dev not plugin!\n");
					return EPDK_FAIL;
				}

				esDEV_DevUnreg(tvd_drv.hReg_TvdDevHdl);
				tvd_drv.hReg_TvdDevHdl = NULL;
				TVD_DEV_NODE_Exit();
			}

			tvd_drv.used = 0;
			return EPDK_OK;
		}

		case DRV_CMD_GET_STATUS:
		{
			__inf("DRV_CMD_GET_STATUS\n");
			if(tvd_drv.used)
			{
				return DRV_STA_BUSY;
			}
			else
			{
				return DRV_STA_FREE;
			}
		}
		default:
			return EPDK_FAIL;
	}
}

