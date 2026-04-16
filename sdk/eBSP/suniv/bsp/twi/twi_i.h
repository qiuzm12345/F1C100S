/*
*********************************************************************************************************
*                                                      eBase
*                                           the Abstract of Hardware
*
*                                   (c) Copyright 2006-2010, AW China
*                                               All Rights Reserved
*
* File        :  twi_i.h
* Date        :  2011-01-22
* Author      :  Victor
* Version     :  v1.00
* Description:
*                                   Operation for TWI module,aw1619
* History     :
*      <author>          <time>             <version >          <desc>
*       Victor         2011-01-22              1.0           create this file
*
*********************************************************************************************************
*/

#ifndef _TWI_I_H_
#define _TWI_I_H_

#include "../bsp_i.h"
#include "twi_private.h"

/* ------------------------internel i2c process------------------------------ */


/* 7 bits or 10 bits slave address  */
#define TWI_SLAVE_7BITS_ADDR  (0)
#define TWI_SLAVE_10BITS_ADDR (1)

/* slave's data register address length */
typedef enum{
	TWI_DATA_REG_0_BYTE   = 0,
	TWI_DATA_REG_1_BYTE   = 1,
	TWI_DATA_REG_2_BYTE   = 2,
	TWI_DATA_REG_3_BYTE   = 3,
	TWI_DATA_REG_4_BYTE   = 4,
}TWI_DATA_REG_LEN_T;


/* i2c write or read command */
#define TWI_WRITE_FLAG (0)
#define TWI_READ_FLAG  (1)


/* read or write format */
/* temporary support one types of write format and three types of read format */
typedef enum
{
	 TWI_WRITE_DATA_RS          =  0, //spec write
	 TWI_READ_DATA_RS           =  1, //spec read
	 TWI_READ_DATA_EX_NO_RS     =  2, // no restart3
	 TWI_READ_DATA_EX_STP_RS    =  3, //stop + restart
 }TWI_RW_CMD_T;


/* aw_i2c_msg: flags bitmap */
#define TWI_M_RD		(0x0001)  /* read data, from slave to master */
#define TWI_M_WR        (0x0002)  /* write data, from master to slave */
#define TWI_M_TEN		(0x0004)  /* this is a ten bit chip address,default is 7bit addr */
#define TWI_M_RFW       (0x0010)  /* read command follow N write bytes, read one msg+reg addr */
#define TWI_M_WFW       (0x0020)  /* write one msg+reg addr,spec write */
#define TWI_M_STO_RS    (0x0040)  /* read two msg, second msg: stop+restart */


/*aw_i2c_adapter: transfer status */
typedef enum
{
	TWI_XFER_IDLE    = 0x1,
	TWI_XFER_START   = 0x2,
	TWI_XFER_RUNNING = 0x4,

}TWI_STATUS_T;

typedef struct aw_twi_msg
{
	__u16 addr;	/* slave address */
	__u16 flags;/* bitmap indicates 7bit or 10 bit slave addr,read or write,specail command etc. */
	__u16 len;	/* data length */
	__u8 *buf;	/* pointer to data buffer */

}TWI_MSG_T;


/*read command follow N write bytes,for enhance function register and write SPEC*/
typedef struct aw_twi_data_addr
{
	__u8 len;      //length of register data address
	__u8 buf[4];   //0,1,2,3

}TWI_REG_ADDR_T;


/* internel logic process */
typedef struct aw_twi_adapter
{
	__u32  base_addr;
	__s32  busnum;
	__u32  status;//start,running,idle,temporary not used!!!
	__u32  poll_flag;// 1 : poll method ; 0: interrupt method
	__u32 actived; // 0: inactived ; 1:actived.

	TWI_MSG_T   msg[2];// Write cmd:only one msg;  Read cmd: one or two msg
	__u32	    msg_num;//1,2
	__u32	    msg_idx;//msg counter
	__u32	    msg_ptr;//msg's length pointer

	TWI_REG_ADDR_T   reg_addr;	//only one data register for one msg
	__u32            reg_ptr;  //DATA REGISTER length pointer

	void (*wakup_cb)(__s32 ret); //wakup the upper layer

	__hdle hpin;// for gpio handle
	__hdle hclk;// for ccmu handle

	__u32 debug_state;/*log the twi machine state*/

}TWI_ADAPT_T;

typedef TWI_ADAPT_T __hTWI;


#endif
