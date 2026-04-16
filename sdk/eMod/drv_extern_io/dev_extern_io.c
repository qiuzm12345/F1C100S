/*
*********************************************************************************************************
*											        ePDK
*						            the Easy Portable/Player Develop Kits
*									           ir key driver
*
*						        (c) Copyright 2006-2007, Steven.ZGJ China
*											All	Rights Reserved
*
* File    : DEV_KEY.c
* By      : Steven.ZGJ
* Version : V1.00
*********************************************************************************************************
*/
#include "drv_extern_io_i.h"

#define EXTIO_READ		0
#define EXTIO_WRITE		1
// #define EXTIO_DEV_ADDR 0x20
//#define EXTIO_DEV_ADDR 0x38

__s32 	sd_detect_gpio_type = 0;
__u8 	sd_detect_mcuio_num	=0x00;//公版拓展IO芯片无法设置输入状态，可能会被改写点平状态

#define CHIP_REG_VERSION_REG 0xf1c00024
 static __s32 MACC_GetChipVersion(void)
{
    __u32       tmpVal = 0;

    tmpVal = *((volatile unsigned int*)(CHIP_REG_VERSION_REG));     //ReadReg
    tmpVal |= 0x8000;
    //__log("MACC_GetChipVersion tmpVal = %08x \n",tmpVal);
    *((volatile unsigned int*)(CHIP_REG_VERSION_REG)) = tmpVal;     //WriteReg
    tmpVal = *((volatile unsigned int*)(CHIP_REG_VERSION_REG));     //ReadReg

    return (tmpVal>>16);
}

static __s32 extio_pin_ctrl(__u8 wr, __u8 pin, __u8 onoff)
{
	ES_FILE *extio_iic_hdle	= NULL;
	__twi_dev_para_ex_t twiPara;
	__u8 twiData[1];
	__s32  ret = EPDK_FAIL;

	/*1.  open twi bus*/
	extio_iic_hdle	= eLIBs_fopen("b:\\BUS\\TWI0", "wb+");
	if(NULL == extio_iic_hdle)
	{
		__msg("extern io ctrl ic communication failed, twi bus open failed!\n");
		goto out1;
	}

	ret	= eLIBs_fioctrl(extio_iic_hdle, TWI_SET_SCL_CLOCK, 0, (void*)TWI_SCLK_400KHZ);
	if(EPDK_FAIL == ret)
	{
		__msg("extern io ctrl ic communication failed, clock setting failed\n");
		goto out1;
	}

    twiPara.slave_addr = (MACC_GetChipVersion() == 0x663) ? 0x38 : 0x20;
	//twiPara.slave_addr		= EXTIO_DEV_ADDR;
	twiPara.slave_addr_flag	= TWI_SLAVE_ADDRESS_07BIT;
	twiPara.byte_addr		= NULL;
	twiPara.byte_addr_width	= 0;
	twiPara.byte_count		= 1;
	twiPara.data			= twiData;
	/*2.  get the old data of pins for protecting the unreferred pins      being modified*/
	ret	= eLIBs_fioctrl(extio_iic_hdle, TWI_READ_SPEC_RS, 0, &twiPara);
	if(EPDK_FAIL == ret)
	{
		__msg("extern io read failed\n");
		goto out1;
	}
	__msg("extern io read data[0] = 0x%X\n", twiData[0]);

	/*3.  if implement read,   asign the twiData[1] to ret then return here*/
	if(EXTIO_READ == wr)
	{
		ret	= ((__u32)twiData[0]) & 0x000000ff;/*4. different from twi read fail then return -1*/
		goto out1;
	}
	else if(EXTIO_WRITE == wr)
	{
		if(0 == onoff)
		{
			twiData[0]	 = twiData[0] & (~pin);
			twiData[0]	 = twiData[0] | sd_detect_mcuio_num;
			__msg("extern io set data = 0x%X\n", twiData[0]);
		}
		else
		{
			twiData[0]	 = twiData[0] | pin;
			twiData[0]	 = twiData[0] | sd_detect_mcuio_num;
			__msg("extern io set data = 0x%X\n", twiData[0]);
		}

		ret	= eLIBs_fioctrl(extio_iic_hdle, TWI_WRITE_SPEC_RS, 0, &twiPara);
		if(EPDK_FAIL == ret)
		{
			__msg("extern io set failed\n");
			goto out1;
		}
	}
out1:
	if(extio_iic_hdle)
	{
		eLIBs_fclose(extio_iic_hdle);
		extio_iic_hdle	= NULL;
	}
	return ret;
}

/*
****************************************************************************************************
*
*             DEV_KEY_Open
*
*  Description:
*       DRV_MOpen
*
*  Parameters:
*
*  Return value:
*       EPDK_OK
*       EPDK_FAIL
****************************************************************************************************
*/
__hdle dev_extern_io_open(void * open_arg, __u32 mode)
{
	__s32 	ret = 0;

	ret = esCFG_GetKeyValue("sddet_para", "gpiotype", &sd_detect_gpio_type, sizeof(__s32));
	/*detect_gpio_type	 : extern io flag,	 1	: EXTERN GPIO	0 or other:   SOC GPIO,  */
	if((EPDK_FAIL == ret) || (sd_detect_gpio_type > 1))
	{
		sd_detect_gpio_type	= 0;
	}

	if(0 == sd_detect_gpio_type)
	{
		sd_detect_mcuio_num = 0x00;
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
			sd_detect_mcuio_num = 1 << pinbit;
		}
	}

	__msg("%s %d: open_arg =0x%x mode = %d\n", __FILE__, __LINE__, open_arg, mode);
	return (__hdle)(!0);
}

/*
****************************************************************************************************
*
*             DEV_KEY_Close
*
*  Description:
*       DRV_irkey_MClose
*
*  Parameters:
*
*  Return value:
*       EPDK_OK
*       EPDK_FAIL
****************************************************************************************************
*/
__s32 dev_extern_io_close(__hdle hKey)
{
	__msg("%s %d\n", __FILE__, __LINE__);
	return EPDK_OK;
}

/*
****************************************************************************************************
*
*             DEV_KEY_Read
*
*  Description:
*       DRV_irkey_MRead
*
*  Parameters:
*
*  Return value:
*       size*n
*
****************************************************************************************************
*/
__u32 dev_extern_io_read(void *pdata, __u32 size, __u32 n, __hdle hKey)
{
	__msg("%s %d\n", __FILE__, __LINE__);
	return 0;
}

/*
****************************************************************************************************
*
*             DEV_KEY_Write
*
*  Description:
*       DRV_irkey_MWrite
*
*  Parameters:
*
*  Return value:
*       size*n
*
****************************************************************************************************
*/
__u32 dev_extern_io_write(const void *pdata, __u32 size, __u32 n, __hdle hKey)
{
	__msg("%s %d\n", __FILE__, __LINE__);
	return 0;
}

/*
****************************************************************************************************
*
*             DEV_KEY_Ioctrl
*
*  Description:
*       DRV_irkey_MIoctrl 句柄没有得到实际的用处，可用作判断。
*
*  Parameters:
*
*  Return value:
*       EPDK_OK
*       EPDK_FAIL
****************************************************************************************************
*/
__s32 dev_extern_io_ioctrl(__hdle hKey, __u32 cmd, __s32 aux, void *pbuffer)
{
	__s32	ret = EPDK_FAIL;

	switch(cmd)
	{
		case DRV_EXTIO_CMD_READ_PIN:
		{
			__s32	*readata	= pbuffer;
			*readata = extio_pin_ctrl(EXTIO_READ, aux, NULL);
			__msg("readata =0x%X aux = 0x%X\n", *readata, aux);
			if(*readata > 0x000000FF)
			{
				/*large than 8bit,    set EPDK_FAIL*/
				*readata	= EPDK_FAIL;
				ret = EPDK_FAIL;
			}
			else
			{
				if(*readata & aux) {
					*readata	= 1;
				} else {
					*readata	= 0;
				}
				ret = EPDK_OK;
			}

			break;
		}
		case DRV_EXTIO_CMD_SET_PIN:
		{
			extio_pin_ctrl(EXTIO_WRITE, aux, 1);
			ret = EPDK_OK;
			break;
		}
		case DRV_EXTIO_CMD_CLEAR_PIN:
		{
			extio_pin_ctrl(EXTIO_WRITE, aux, 0);
			ret = EPDK_OK;
			break;
		}
		default:
		{
			ret = EPDK_FAIL;
			break;
		}
	}

	return ret;
}

__dev_devop_t extern_io_dev_ops =
{
	dev_extern_io_open,
	dev_extern_io_close,
	dev_extern_io_read,
	dev_extern_io_write,
	dev_extern_io_ioctrl
};
