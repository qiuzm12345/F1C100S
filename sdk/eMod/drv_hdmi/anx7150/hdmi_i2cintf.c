#include "hdmi_i2cintf.h"


static ES_FILE      * p_i2c = 0;;

__s32 ANX7150_i2c_Request(void)
{
	__u32 clock = 400000;
	
    p_i2c = eLIBs_fopen("b:\\BUS\\TWI1", "r");//第1路twi
    if(!p_i2c)
    {
        __err("open i2c device fail!\n");
        return -1;
    }
	eLIBs_fioctrl(p_i2c, IIC_SET_SCLK, 0, (void *)clock);
	
	return 0;
}

__s32 ANX7150_i2c_Release(void)
{
	eLIBs_fclose(p_i2c);
	p_i2c = 0;

	return EPDK_OK;
}

__s32 ANX7150_i2c_write_p0_reg(__u8 offset, __u8 d)
{
	__iic_dev_para_t stwi;
	__u8			 data;
	__u8            byte_addr[2];    // 从设备的寄存器地址，低字节存放低地址，高字节存放高地址
	__s32            ret;
        
	eLIBs_memset(&stwi, 0, sizeof(__iic_dev_para_t));

    stwi.byte_addr        =  (__u32)offset; //从设备的寄存器地址
    stwi.baddr_count		=  0;        
    stwi.byte_count       =  1;     //要发送或接收的数据大小
    stwi.data             =   &d;      // 数据buffer的地址	

	ret = eLIBs_fioctrl(p_i2c, IIC_WRITE_DATA_SPEC, ANX7150_PORT0_ADDR/2, (void *)&stwi);
	if(ret != EPDK_OK)
	{
		__wrn("i2c 7150 write port0:%x,%x failed!\n",offset,d);

		return EPDK_FAIL;
	}
	else
	{
		//__wrn("i2c 7150 write port0:%x,%x ok!\n",offset,d);
	}
	
	return EPDK_OK;
}

__s32 ANX7150_i2c_write_p1_reg(__u8 offset, __u8 d)
{
	__iic_dev_para_t stwi;
	__u8			 data;
	__u8			byte_addr[2];	 // 从设备的寄存器地址，低字节存放低地址，高字节存放高地址
	__s32			 ret;
		
	eLIBs_memset(&stwi, 0, sizeof(__iic_dev_para_t));


	stwi.byte_addr        =  (__u32)offset; //从设备的寄存器地址
    stwi.baddr_count		=  0;        
    stwi.byte_count       =  1;     //要发送或接收的数据大小
    stwi.data             =   &d;      // 数据buffer的地址	

	ret = eLIBs_fioctrl(p_i2c, IIC_WRITE_DATA_SPEC, ANX7150_PORT1_ADDR/2, (void *)&stwi);
	if(ret != EPDK_OK)
	{
		__wrn("i2c 7150 write port1:%x,%x failed!\n",offset,d);

		return EPDK_FAIL;
	}
	else
	{
		//__wrn("i2c 7150 write port1:%x,%x ok!\n",offset,d);
	}
	
	return EPDK_OK;
}


__s32 ANX7150_i2c_read_p0_reg(__u8 offset, __u8 *d)
{
	__iic_dev_para_t stwi;
	__u8			byte_addr[2];	 // 从设备的寄存器地址，低字节存放低地址，高字节存放高地址
	__s32			 ret;
		
	eLIBs_memset(&stwi, 0, sizeof(__iic_dev_para_t));


	
	stwi.byte_addr        =  (__u32)offset; //从设备的寄存器地址
    stwi.baddr_count		=  0;        
    stwi.byte_count       =  1;     //要发送或接收的数据大小
    stwi.data             =   d;      // 数据buffer的地址	

	ret = eLIBs_fioctrl(p_i2c, IIC_READ_DATA_SPEC, ANX7150_PORT0_ADDR/2, (void *)&stwi);
	if(ret != EPDK_OK)
	{
		__wrn("i2c 7150 read port0:%x failed!\n",offset);

		return EPDK_FAIL;
	}
	else
	{
		//__wrn("i2c 7150 read port0:%x,%x ok!\n",offset,*d);
	}

	return EPDK_OK;
}


__s32 ANX7150_i2c_read_p1_reg(__u8 offset, __u8 *d)
{
	__iic_dev_para_t stwi;
	__u8			byte_addr[2];	 // 从设备的寄存器地址，低字节存放低地址，高字节存放高地址
	__s32			 ret;
		
	eLIBs_memset(&stwi, 0, sizeof(__iic_dev_para_t));

	stwi.byte_addr        =  (__u32)offset; //从设备的寄存器地址
    stwi.baddr_count		=  0;        
    stwi.byte_count       =  1;     //要发送或接收的数据大小
    stwi.data             =   d;      // 数据buffer的地址	

	ret = eLIBs_fioctrl(p_i2c, IIC_READ_DATA_SPEC, ANX7150_PORT1_ADDR/2, (void *)&stwi);
	if(ret != EPDK_OK)
	{
		__wrn("i2c 7150 read port1:%x failed!\n", offset);

		return EPDK_FAIL;
	}
	else
	{
		//__wrn("i2c 7150 read port1:%x,%x ok!\n",offset,*d);
	}
	
	return EPDK_OK;
}



