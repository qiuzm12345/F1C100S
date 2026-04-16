#include "tp_bus_interface.h"
#include "GSLX68X_device.h"


#if ((DEV_TP_SELECT == DEV_TP_GSL1680) ||  (DEV_TP_SELECT == DEV_TP_GSL2681))

__s32 ctp_iic_pre_cmd(void)
{
	__s32 ret;
	__u8 cmd[] = {0xff, 0x0f};

	ret = iic_write_bytes(cmd, sizeof(cmd), NULL, 0);

	if(EPDK_FAIL == ret)
	{
		__wrn("send end cmd fail...\n");
	}
	else
	{
		__wrn("send end cmd ok...\n");
	}

	return EPDK_OK;
}

__s32 ctp_iic_end_cmd(void)
{
	__s32 ret;
	__u8 cmd[] = {0x00, 0x80};

	ret = iic_write_bytes(cmd, sizeof(cmd), NULL, 0);

	if(EPDK_FAIL == ret)
	{
		__wrn("send end cmd fail...\n");
	}
	else
	{
		//  __wrn("send end cmd ok...\n");
	}
	return EPDK_OK;
}


__s32 iic_write_bytes_end_cmd(__u8  *addr, __s32 addr_len, __u8 *data, __s32 data_len)
{
	__s32 ret;

	ret = iic_write_bytes(addr, addr_len, data, data_len);

	if(EPDK_FAIL == ret)
	{
		__wrn("iic_write_bytes fail...\n");
		return EPDK_FAIL;
	}

	ret = ctp_iic_end_cmd();

	if(EPDK_FAIL == ret)
	{
		__wrn("ctp_iic_end_cmd fail...\n");
		return EPDK_FAIL;
	}

	return EPDK_OK;
}

__s32 iic_read_bytes_end_cmd(__u8  *addr, __s32 addr_len, __u8 *data, __s32 data_len)
{
	__s32 ret;

	ret = iic_read_bytes(addr, addr_len, data, data_len);

	if(EPDK_FAIL == ret)
	{
		__wrn("iic_read_bytes fail...\n");
		return EPDK_FAIL;
	}

	ret = ctp_iic_end_cmd();

	if(EPDK_FAIL == ret)
	{
		__wrn("ctp_iic_end_cmd fail...\n");
		return EPDK_FAIL;
	}

	return EPDK_OK;
}


int test_i2c(void)
{
	return EPDK_OK;
}

void clr_reg(void)
{
}

void startup_chip(void)
{
}

void reset_chip(void)
{
}


void gsl_load_fw(void)
{
	__u8 reg = 0;
	__u32 source_line = 0;
	__u32 source_len;
	__s32 ret = 0;
	struct fw_data *ptr_fw;

	__wrn("=============gsl_load_fw start==============\n");

	ptr_fw = Get_GSLX680_FW();
	source_len = GetSize_GSLX680_FW();//ARRAY_SIZE(GSLX680_FW);
	__wrn("source_len = %d \n", source_len);

	for(source_line = 0; source_line < source_len; source_line++)
	{
		reg = (u8)ptr_fw[source_line].offset;
		ret = iic_write_16_32(&reg, 1, ptr_fw[source_line].val);

		if(ret == -1)
		{
			eLIBs_printf("=============gsl_load_fw fail=============\n");
			break;
		}
	}

	__wrn("=============gsl_load_fw end=ret = %d=============\n", ret);
}

__s32 goodix_ts_version(void)
{
	__u8 buf[8] = {0};

	buf[0] = 0x7d;
	buf[1] = 0x0f;

	iic_read_bytes_end_cmd(buf, 2, buf + 2, 3);

	__wrn("**************PID:%x, VID:%x%x****************\n", buf[2], buf[3], buf[4]);

	return 1;
}

//;;0:positive 1: negative
__s32 ctp_set_irq_mode(void)
{
	__s32 ret;
	__u8 buf[8] = {0};

	buf[0] = 0xc0;
	buf[1] = 0x0f;

	__wrn("try to set irq mode to %d\n", tp_private.irq_mode);

	ret = iic_read_bytes_end_cmd(buf, 2, buf + 2, 1);

	if(EPDK_FAIL == ret)
	{
		__wrn("read Md_switch fail...\n");
		return EPDK_FAIL;
	}

	__wrn("Md_switch=%x\n", buf[2]);

	if(0 == tp_private.irq_mode)
	{
		buf[2] |= (0x1 << 3);
	}
	else
	{
		buf[2] &= ~(0x1 << 3);
	}

	ret = iic_write_bytes_end_cmd(buf, 2, buf + 2, 1);

	if(EPDK_FAIL == ret)
	{
		__wrn("write Md_switch fail...\n");
		return EPDK_FAIL;
	}

	__wrn("set irq mode to %d success\n", tp_private.irq_mode);

	return EPDK_OK;
}


__s32 gslX680_ts_worker(void)
{
	return EPDK_OK;
}
#endif

