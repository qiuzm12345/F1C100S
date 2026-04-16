#include "drv_touchpanel_i.h"
#include "touchpanel_main.h"
#include "tp_bus_interface.h"

__s32 iic_write_16_32(__u8  *addr, __s32 addr_len, __u32 data) // reg aligned by __u16,__u16,__u16
{
	__s32 ret = EPDK_FAIL;
	__twi_dev_para_ex_t  siic;
	__u8 iic_data[4];

	tp_private.hIIC = eLIBs_fopen("b:\\BUS\\TWI0", "rb+");
	if(NULL == tp_private.hIIC)
	{
		__wrn("open twi2 fail...\n");
		return EPDK_FAIL;
	}

	iic_data[3] = data >> 24;
	iic_data[2] = data >> 16;
	iic_data[1] = data >> 8;
	iic_data[0] = data;

	siic.slave_addr		= SLAVE_ADDR_DRIVER_IC >> 1;
	siic.slave_addr_flag	= TWI_SLAVE_ADDRESS_07BIT;
	siic.byte_addr			= addr;
	siic.byte_addr_width	= addr_len;
	siic.data				= iic_data;
	siic.byte_count		= 4;

	ret = eLIBs_fioctrl(tp_private.hIIC, TWI_WRITE_SPEC_RS,  0, (void *)&siic);

	if(ret != EPDK_OK)
	{
		eLIBs_printf("TWI_WRITE_SPEC_RS: fail!\n");
	}
	eLIBs_fclose( tp_private.hIIC);
	tp_private.hIIC = NULL;
	return ret;
}


__s32 iic_write_bytes(__u8  *addr, __s32 addr_len, __u8 *data, __s32 data_len)
{
	__s32 ret;
	__twi_dev_para_ex_t  piic;

	tp_private.hIIC = eLIBs_fopen("b:\\BUS\\TWI0", "rb+");
	if(NULL == tp_private.hIIC)
	{
		__wrn("open twi2 fail...\n");
		return EPDK_FAIL;
	}

	eLIBs_memset(&piic, 0, sizeof(__twi_dev_para_ex_t));
	piic.slave_addr_flag	= TWI_SLAVE_ADDRESS_07BIT;
	piic.slave_addr		= SLAVE_ADDR_DRIVER_IC >> 1;
	piic.byte_addr_width	= addr_len;
	piic.byte_addr			= addr;
	piic.data				= data;
	piic.byte_count		= data_len;


	ret = eLIBs_fioctrl(tp_private.hIIC, TWI_WRITE_SPEC_RS, 0, &piic);

	if(ret != EPDK_OK)
	{
		eLIBs_printf("TWI_WRITE_SPEC_RS: fail!\n");
	}
	eLIBs_fclose( tp_private.hIIC);
	tp_private.hIIC = NULL;
	return ret;
}

__s32 iic_read_bytes(__u8  *addr, __s32 addr_len, __u8 *data, __s32 data_len)
{
	__s32 ret;
	__twi_dev_para_ex_t  piic;

	tp_private.hIIC = eLIBs_fopen("b:\\BUS\\TWI0", "rb+");
	if(NULL == tp_private.hIIC)
	{
		__wrn("open twi2 fail...\n");
		return EPDK_FAIL;
	}
	eLIBs_memset(&piic, 0, sizeof(__twi_dev_para_ex_t));
	piic.slave_addr_flag = TWI_SLAVE_ADDRESS_07BIT;
	piic.slave_addr      = SLAVE_ADDR_DRIVER_IC >> 1;
	piic.byte_addr_width = addr_len;
	piic.byte_addr       = addr;
	piic.data            = data;
	piic.byte_count      = data_len;

	ret = eLIBs_fioctrl(tp_private.hIIC, TWI_READ_SPEC_RS, 0, (void *)&piic);

	if(ret != EPDK_OK)
	{
		eLIBs_printf("TWI_READ_SPEC_RS: fail!\n");
	}
	eLIBs_fclose( tp_private.hIIC);
	tp_private.hIIC = NULL;
	return ret;
}










