///*****************************************
//  Copyright (C) 2009-2014
//  ITE Tech. Inc. All Rights Reserved
//  Proprietary and Confidential
///*****************************************
//   @file   <IO.c>
//   @author Jau-Chih.Tseng@ite.com.tw
//   @date   2013/05/07
//   @fileversion: ITE_HDMITX_SAMPLE_3.16
//******************************************/
#include "epdk.h"
#include "it66121_typedef.h"
#include "Mcu.h"
#include "../hdmi_select.h"


__s32 IIC_Read(unsigned char IICAddr, unsigned char ByteAddr, unsigned char *Data, unsigned int Size);
__s32 IIC_Read(unsigned char IICAddr, unsigned char ByteAddr, unsigned char *Data, unsigned int Size);


#if 0
// BYTE I2CADR=RXADR;
// BYTE I2CDEV=RXDEV;

///////////////////////////////////////////////////////////////////////////////
// Start: I2C for 8051
///////////////////////////////////////////////////////////////////////////////
void set_8051_scl( BOOL bit_value )
{
     SCL_PORT=bit_value;
}

void set_8051_sda( BOOL bit_value,BYTE device )
{
     switch( device ) {
         case 0:
             TX0_SDA_PORT=bit_value;
            break;
     }
}

BOOL get_8051_sda( BYTE device )
{
     switch( device ) {
         case 0:
             TX0_SDA_PORT=1;
             return TX0_SDA_PORT;
            break;
     }
}

void i2c_8051_start( BYTE device )
{
    set_8051_sda( HIGH,device );
    set_8051_scl( HIGH );
    set_8051_sda( LOW,device );
    set_8051_scl( LOW );
}

void i2c_8051_write( BYTE byte_data,BYTE device )
{
 BYTE data bit_cnt,tmp;
 BOOL data bit_value;

     for(bit_cnt=0; bit_cnt<8; bit_cnt++) {
         tmp=(byte_data << bit_cnt) & 0x80;
         bit_value=tmp && 0x80;

         set_8051_sda( bit_value,device );
         set_8051_scl( HIGH );
         set_8051_scl( LOW );
     }
}

BOOL i2c_8051_wait_ack( BYTE device )
{
 BOOL data ack_bit_value;

    set_8051_sda( HIGH,device );
    set_8051_scl( HIGH );
    ack_bit_value=get_8051_sda( device );
    set_8051_scl( LOW );

    return ack_bit_value;
}

BYTE i2c_8051_read( BYTE device )
{
 BYTE data bit_cnt,byte_data;
 BOOL data bit_value;

     byte_data=0;
     for(bit_cnt=0; bit_cnt<8; bit_cnt++) {
         set_8051_scl( HIGH );

         bit_value=get_8051_sda( device );

         byte_data=(byte_data << 1) | bit_value;

         set_8051_scl( LOW );
     }

     return byte_data;
}

void i2c_8051_send_ack( BOOL bit_value,BYTE device )
{
     set_8051_sda( bit_value,device );
     set_8051_scl( HIGH );
     set_8051_scl( LOW );
     set_8051_sda( HIGH,device );
}

void i2c_8051_end( BYTE device )
{
     set_8051_sda( LOW,device );
     set_8051_scl( HIGH );
     set_8051_sda( HIGH,device );
}

BOOL i2c_write_byte( BYTE address,BYTE offset,BYTE byteno,BYTE *p_data,BYTE device )
{
 BYTE data i;

     i2c_8051_start(device);                // S

     i2c_8051_write(address&0xFE,device);        // slave address (W)
     if( i2c_8051_wait_ack(device)==1 )    {        // As
         i2c_8051_end(device);
     return 0;
      }

     i2c_8051_write(offset,device);            // offset
     if( i2c_8051_wait_ack(device)==1 )    {        // As
         i2c_8051_end(device);
     return 0;
     }

     for(i=0; i<byteno-1; i++) {
          i2c_8051_write(*p_data,device);        // write d
          if( i2c_8051_wait_ack(device)==1 ) {        // As
              i2c_8051_end(device);
         return 0;
         }
         p_data++;
     }

     i2c_8051_write(*p_data,device);            // write last d
     if( i2c_8051_wait_ack(device)==1 )    {        // As
          i2c_8051_end(device);
     return 0;
     }
     else {
          i2c_8051_end(device);
     return 1;
     }
}

BOOL i2c_read_byte( BYTE address,BYTE offset,BYTE byteno,BYTE *p_data,BYTE device )
{
 BYTE data i;

     i2c_8051_start(device);                // S

     i2c_8051_write(address&0xFE,device);        // slave address (W)
     if( i2c_8051_wait_ack(device)==1 ) {        // As
         i2c_8051_end(device);
         return 0;
     }

     i2c_8051_write(offset,device);            // offset
     if( i2c_8051_wait_ack(device)==1 ) {        // As
         i2c_8051_end(device);
         return 0;
     }

     i2c_8051_start(device);

     i2c_8051_write(address|0x01,device);        // slave address (R)
     if( i2c_8051_wait_ack(device)==1 ) {        // As
         i2c_8051_end(device);
         return 0;
     }

     for(i=0; i<byteno-1; i++) {
         *p_data=i2c_8051_read(device);        // read d
         i2c_8051_send_ack(LOW,device);        // Am

         p_data++;
     }

     *p_data=i2c_8051_read(device);            // read last d
     i2c_8051_send_ack(HIGH,device);            // NAm
     i2c_8051_end(device);

    return 1;
}
#endif

BYTE HDMITX_ReadI2C_Byte(BYTE RegAddr)
{
#if 0
    BYTE data p_data;
    i2c_read_byte(TX0ADR,RegAddr,1,&p_data,TX0DEV);
    return p_data;
#endif
	BYTE p_data;
	IIC_Read(TX0ADR, RegAddr, &p_data, 1);
	return  p_data;
}

SYS_STATUS HDMITX_WriteI2C_Byte(BYTE RegAddr,BYTE d)
{
#if 0
    BOOL data flag;
    flag=i2c_write_byte(TX0ADR,RegAddr,1,&d,TX0DEV);
    return !flag;	
#endif

	__s32 flag;
	flag =  IIC_Write(TX0ADR, RegAddr,&d, 1);
	return flag;

}

SYS_STATUS HDMITX_ReadI2C_ByteN(BYTE RegAddr,BYTE *pData,int N)
{
#if 0
    BOOL data flag;

    flag=i2c_read_byte(TX0ADR,RegAddr,N,pData,TX0DEV);
    return !flag;
#endif
	__s32 flag;
	__u32  size = (__u32) N;
	flag = IIC_Read(TX0ADR, RegAddr, pData,size);
	return flag;
}

SYS_STATUS HDMITX_SetI2C_Byte(BYTE Reg,BYTE Mask,BYTE Value)
{
    BYTE Temp;
    if( Mask != 0xFF )
    {
        Temp=HDMITX_ReadI2C_Byte(Reg);
        Temp&=(~Mask);
        Temp|=Value&Mask;
    }
    else
    {
        Temp=Value;
    }
    return HDMITX_WriteI2C_Byte(Reg,Temp);
}


BYTE CEC_ReadI2C_Byte(BYTE RegAddr)
{
#if 0
    BYTE data p_data;
    i2c_read_byte(TX0CECADR,RegAddr,1,&p_data,TX0DEV);
    return p_data;
#endif
	BYTE p_data;
	IIC_Read(TX0CECADR, RegAddr, &p_data, 1);
	return  p_data;
}

SYS_STATUS CEC_WriteI2C_Byte(BYTE RegAddr,BYTE d)
{
#if 0
    BOOL data flag;
    flag=i2c_write_byte(TX0CECADR,RegAddr,1,&d,TX0DEV);
    return !flag;
#endif
	__s32 flag;
	flag =  IIC_Write(TX0CECADR, RegAddr,&d, 1);
	return flag;
}


SYS_STATUS CEC_SetI2C_Byte(BYTE Reg,BYTE Mask,BYTE Value)
{
    BYTE Temp;
    Temp=CEC_ReadI2C_Byte(Reg);
    Temp&=(~Mask);
    Temp|=Value&Mask;
    return CEC_WriteI2C_Byte(Reg,Temp);
}

__s32 IIC_Write(unsigned char IICAddr, unsigned char ByteAddr, unsigned char *Data, unsigned int Size)
{
	__s32 ret = EPDK_OK;
	
	ES_FILE  				*ftwi = NULL;
    __twi_dev_para_ex_t        stwi;    // 需要填充的参数

	
    eLIBs_memset((void*)&stwi, 0, sizeof(__twi_dev_para_ex_t));
	ftwi = eLIBs_fopen(HDMI_ICC_CHANNEL, "w");
	if(ftwi == NULL)
	{
		__inf("cant not open the TWI device!\n");
		ret = EPDK_FAIL;
		return ret;
	}
	
	eLIBs_fioctrl(ftwi, TWI_SET_SCL_CLOCK, 0, (void *)100000);
	
    stwi.byte_addr        =  &ByteAddr; //从设备的寄存器地址
    stwi.byte_addr_width		=  0;        
    stwi.byte_count       =  Size;     //要发送或接收的数据大小
    stwi.data             =  Data;      // 数据buffer的地址
    
    ret = eLIBs_fioctrl(ftwi, TWI_WRITE_SPEC_RS, IICAddr/2, (void *)&stwi);
    
    eLIBs_fclose(ftwi);

	return ret;
}

__s32 IIC_Read(unsigned char IICAddr, unsigned char ByteAddr, unsigned char *Data, unsigned int Size)
{

	__s32 ret = EPDK_OK;

	ES_FILE  				*ftwi;
    __twi_dev_para_ex_t        stwi;    // 需要填充的参数
	
    eLIBs_memset((void*)&stwi, 0, sizeof(__twi_dev_para_ex_t));

	ftwi = eLIBs_fopen(HDMI_ICC_CHANNEL, "r");
	if(ftwi == NULL)
	{
		__inf("cant not open the TWI device!\n");
		ret = EPDK_FAIL;
		return ret;
	}
	
	eLIBs_fioctrl(ftwi, TWI_SET_SCL_CLOCK, 0, (void *)100000);
	
    stwi.byte_addr_width	=  0 ;     // 7 bit address  
    stwi.byte_addr        =  &ByteAddr; //从设备的寄存器地址
    stwi.byte_count       =  Size;     //要发送或接收的数据大小
    stwi.data             =  Data;      // 数据buffer的地址
    
    ret = eLIBs_fioctrl(ftwi, TWI_READ_SPEC_RS, IICAddr/2, (void *)&stwi);

__msg("---IIC read status = %d\n", ret);
	
    eLIBs_fclose(ftwi);

	return ret;

}

