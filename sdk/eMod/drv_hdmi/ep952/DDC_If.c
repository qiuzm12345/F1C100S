/******************************************************************************\

          (c) Copyright Explore Semiconductor, Inc. Limited 2005
                           ALL RIGHTS RESERVED 

--------------------------------------------------------------------------------

  File        :  DDC_If.c

  Description :  EP952 DDC Interface

\******************************************************************************/

#include <string.h>

#include "DDC_If.h"
#include "../hdmi_select.h"
#include "epdk.h"

//--------------------------------------------------------------------------------------------------

#define EDID_ADDR       		0xA0     // EDID Address
#define EDID_SEGMENT_PTR		0x60	 // EDID segment pointer

//--------------------------------------------------------------------------------------------------

#define HDCP_RX_ADDR            0x74     // TV HDCP RX Address
#define HDCP_RX_BKSV_ADDR       0x00     // TV HDCP RX, BKSV Register Address
#define HDCP_RX_RI_ADDR         0x08     // TV HDCP RX, RI Register Address
#define HDCP_RX_AKSV_ADDR       0x10     // TV HDCP RX, AKSV Register Address
#define HDCP_RX_AINFO_ADDR      0x15     // TV HDCP RX, AINFO Register Address
#define HDCP_RX_AN_ADDR         0x18     // TV HDCP RX, AN Register Address
#define HDCP_RX_SHA1_HASH_ADDR  0x20     // TV HDCP RX, SHA-1 Hash Value Start Address
#define HDCP_RX_BCAPS_ADDR      0x40     // TV HDCP RX, BCAPS Register Address
#define HDCP_RX_BSTATUS_ADDR    0x41     // TV HDCP RX, BSTATUS Register Address
#define HDCP_RX_KSV_FIFO_ADDR   0x43     // TV HDCP RX, KSV FIFO Start Address

//--------------------------------------------------------------------------------------------------

// Private Data
SMBUS_STATUS status;

unsigned char DDC_Data[128];
unsigned char TempBit;

// Private Functions
SMBUS_STATUS DDC_Write(unsigned char IICAddr, unsigned char ByteAddr, unsigned char *Data, unsigned int Size);
SMBUS_STATUS DDC_Read(unsigned char IICAddr, unsigned char ByteAddr, unsigned char *Data, unsigned int Size);
//==================================================================================================

//--------------------------------------------------------------------------------------------------
//
// Downstream HDCP Control
//

unsigned char Downstream_Rx_read_BKSV(unsigned char *pBKSV)
{
	int i, j;
	status = DDC_Read(HDCP_RX_ADDR, HDCP_RX_BKSV_ADDR, pBKSV, 5);
	if(status != SMBUS_STATUS_Success) {
		DBG_printf(("ERROR: BKSV read - DN DDC %d\r\n", (int)status));
		return 0;
	}

	i = 0;
	j = 0;
	while (i < 5) {
		TempBit = 1;
		while (TempBit) {
			if (pBKSV[i] & TempBit) j++;
			TempBit <<= 1;
		}
		i++;
	}
	if(j != 20) {
		DBG_printf(("ERROR: BKSV read - Key Wrong\r\n"));
		DBG_printf(("ERROR: BKSV=0x%02X,0x%02X,0x%02X,0x%02X,0x%02X\r\n", (unsigned int)pBKSV[0], (unsigned int)pBKSV[1], (unsigned int)pBKSV[2], (unsigned int)pBKSV[3], (unsigned int)pBKSV[4]));
		return 0;
	}
	return 1;
}

unsigned char Downstream_Rx_BCAPS(void)
{
	DDC_Read(HDCP_RX_ADDR, HDCP_RX_BCAPS_ADDR, DDC_Data, 1);
	return DDC_Data[0];
}

void Downstream_Rx_write_AINFO(char ainfo) 
{
	DDC_Write(HDCP_RX_ADDR, HDCP_RX_AINFO_ADDR, &ainfo, 1);
}

void Downstream_Rx_write_AN(unsigned char *pAN)
{
	DDC_Write(HDCP_RX_ADDR, HDCP_RX_AN_ADDR, pAN, 8);
}

void Downstream_Rx_write_AKSV(unsigned char *pAKSV)
{
	DDC_Write(HDCP_RX_ADDR, HDCP_RX_AKSV_ADDR, pAKSV, 5);
}

unsigned char Downstream_Rx_read_RI(unsigned char *pRI)
{
	// Short Read
	status = DDC_Read(HDCP_RX_ADDR, HDCP_RX_RI_ADDR, pRI, 2);
	if(status != SMBUS_STATUS_Success) {
		DBG_printf(("ERROR: Rx Ri read - MCU IIC %d\r\n", (int)status));
		return 0;
	}
	return 1;
}

void Downstream_Rx_read_BSTATUS(unsigned char *pBSTATUS)
{
	DDC_Read(HDCP_RX_ADDR, HDCP_RX_BSTATUS_ADDR, pBSTATUS, 2);
}

void Downstream_Rx_read_SHA1_HASH(unsigned char *pSHA)
{
	DDC_Read(HDCP_RX_ADDR, HDCP_RX_SHA1_HASH_ADDR, pSHA, 20);
}

// Retrive a 5 byte KSV at "Index" from FIFO
unsigned char Downstream_Rx_read_KSV_FIFO(unsigned char *pBKSV, unsigned char Index, unsigned char DevCount)
{
	int i, j;

	// Try not to re-read the previous KSV
	if(Index == 0) { // Start 
		// Support a max 25 device count because of DDC_Data[] size is 128 byte
		status = DDC_Read(HDCP_RX_ADDR, HDCP_RX_KSV_FIFO_ADDR, DDC_Data, min(DevCount, 25));
	}
	memcpy(pBKSV, DDC_Data+(Index*5), 5);

	if(status != SMBUS_STATUS_Success) {
		DBG_printf(("ERROR: KSV FIFO read - DN DDC %d\r\n", (int)status));
		return 0;
	}

	i = 0;
	j = 0;
	while (i < 5) {
		TempBit = 1;
		while (TempBit) {
			if (pBKSV[i] & TempBit) j++;
			TempBit <<= 1;
		}
		i++;
	}
	if(j != 20) {
		DBG_printf(("ERROR: KSV FIFO read - Key Wrong\r\n"));
		return 0;
	}	
	return 1;
}

//--------------------------------------------------------------------------------------------------
//
// Downstream EDID Control
//

EDID_STATUS Downstream_Rx_read_EDID(unsigned char *pEDID)
{
	int i;
	unsigned char seg_ptr = 1, BlockCount = 0, Block1Found = 0; 

	// =========================================================
	// I. Read the block 0

	status = DDC_Read(EDID_ADDR, 0, pEDID, 128);
	if(status != SMBUS_STATUS_Success) {
		DBG_printf(("ERROR: EDID b0 read - DN DDC %d\r\n", (int)status));
		return status;
	}
	//DBG_printf(("EDID b0 read:"));
	for(i=0; i<128; ++i) {
		if(i%16 == 0) DBG_printf(("\r\n"));
		if(i%8 == 0) DBG_printf((" "));
		DBG_printf(("0x%02X, ", (int)pEDID[i] ));
	}
	DBG_printf(("\r\n"));


	// =========================================================
	// II. Read other blocks and find Timing Extension Block

	BlockCount = pEDID[126];
	Block1Found = 0;
	if(BlockCount >= 8)
	{
		BlockCount = 1;	
	}

	if(BlockCount != 0)
	{
		for(seg_ptr = 1; seg_ptr <= BlockCount; ++seg_ptr) 
		{
			status = DDC_Read(EDID_ADDR, (seg_ptr & 0x01) << 7, DDC_Data, 128);
			
			if(status != SMBUS_STATUS_Success) {
				DBG_printf(("ERROR: EDID bi read - DN DDC %d\r\n", (int)status));
				return status;
			}
	
			// Check EDID
			if(DDC_Data[0] == 0x02 && Block1Found == 0) {
				Block1Found = 1;
				memcpy(&pEDID[128], DDC_Data, 128);
			}
			
			//DBG_printf(("EDID b%d read:", (int)seg_ptr));
			for(i=0; i<128; ++i) {
				if(i%16 == 0) DBG_printf(("\r\n"));
				if(i%8 == 0) DBG_printf((" "));
				DBG_printf(("0x%02X, ", (int)DDC_Data[i] ));
			}
			DBG_printf(("\r\n"));
		}
		DBG_printf(("\r\n"));
	}
		
	if(Block1Found) {
		pEDID[126] = 1;
	}
	else {
		pEDID[126] = 0;
	}

	return EDID_STATUS_Success;
}

//==================================================================================================
//
// Private Functions
//

SMBUS_STATUS DDC_Write(unsigned char IICAddr, unsigned char ByteAddr, unsigned char *Data, unsigned int Size)
{
	/////////////////////////////////////////////////////////////////////////////////////////////////
	// return 0; for success
	// return 2; for No_ACK
	// return 4; for Arbitration
	/////////////////////////////////////////////////////////////////////////////////////////////////

	unsigned 				char status = 0;
	__s32	ret;

	ES_FILE  				*ftwi = NULL;
	__twi_dev_para_ex_t        stwi;    // 需要填充的参数

#if 0
	__u8				    byte_addr[2];	 // 从设备的寄存器地址，低字节存放低地址，高字节存放高地址

	byte_addr[0] = ByteAddr;
	byte_addr[1] = 0;
#endif
	eLIBs_memset((void*)&stwi, 0, sizeof(__twi_dev_para_ex_t));
	ftwi = eLIBs_fopen(HDMI_ICC_CHANNEL, "ab+");
	if(ftwi == NULL)
	{
		__inf("cant not open the TWI device!\n");
		status = 2;
		return status;
	}

	eLIBs_fioctrl(ftwi, TWI_SET_SCL_CLOCK, 0, (void *)100000);

	stwi.slave_addr		= IICAddr/2;
	stwi.slave_addr_flag	= 0;
	stwi.byte_addr			=  &ByteAddr; //从设备的寄存器地址
	stwi.byte_addr_width	=  1;     // 7 bit address
	stwi.byte_count		=  Size;     //要发送或接收的数据大小
	stwi.data				=  Data;      // 数据buffer的地址

	ret = eLIBs_fioctrl(ftwi, TWI_WRITE_SPEC_RS, 0, (void *)&stwi);

	eLIBs_fclose(ftwi);

	if(ret != EPDK_OK)
	{
		status = 2;
	}
	else
	{
		status = 0;
	}
	return status;
}

SMBUS_STATUS DDC_Read(unsigned char IICAddr, unsigned char ByteAddr, unsigned char *Data, unsigned int Size)
{
	/////////////////////////////////////////////////////////////////////////////////////////////////
	// return 0; for success
	// return 2; for No_ACK
	// return 4; for Arbitration
	/////////////////////////////////////////////////////////////////////////////////////////////////

	unsigned char status = 0;
	__s32 ret;

	ES_FILE  				*ftwi;
	__twi_dev_para_ex_t        stwi;    // 需要填充的参数
#if 0
	 __u8				    byte_addr[2];	 // 从设备的寄存器地址，低字节存放低地址，高字节存放高地址

	byte_addr[0] = ByteAddr;
	byte_addr[1] = 0;
#endif
	eLIBs_memset((void*)&stwi, 0, sizeof(__twi_dev_para_ex_t));

	ftwi = eLIBs_fopen(HDMI_ICC_CHANNEL, "ab+");
	if(ftwi == NULL)
	{
		__inf("cant not open the TWI device!\n");
		status = 2;
		return status;
	}

	eLIBs_fioctrl(ftwi, TWI_SET_SCL_CLOCK, 0, (void *)100000);

	stwi.slave_addr		= IICAddr/2;
	stwi.slave_addr_flag	= 0;
	stwi.byte_addr			=  &ByteAddr; //从设备的寄存器地址
	stwi.byte_addr_width	=  1;     // 1byte
	stwi.byte_count		=  Size;     //要发送或接收的数据大小
	stwi.data				=  Data;      // 数据buffer的地址

	ret = eLIBs_fioctrl(ftwi, TWI_READ_SPEC_RS, IICAddr/2, (void *)&stwi);

	eLIBs_fclose(ftwi);

	if(ret != EPDK_OK)
	{
		status = 2;
	}
	else
	{
		status = 0;
	}

	return status;

}

