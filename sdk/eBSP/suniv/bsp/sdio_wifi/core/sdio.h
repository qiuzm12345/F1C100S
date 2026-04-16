/*
****************************************************************************************************
*                                               MELIS
*                               the Easy Portable/Player Develop Kits
*                                           SDMMC Module
*
*                           (c) Copyright 2011-2014, All winners Co,Ld.
*                                       All Rights Reserved
*
* File    : sdio.h
* By      : james.deng
* Version : 1.0.0
* Date    : 2011-11-25
* Descript: the header of sdio.
* Update  : <date>          <author>            <version>           <notes>
*           2011-11-25      james.deng          1.0.0               build the file.
****************************************************************************************************
*/

#ifndef __SDIO_H__
#define __SDIO_H__
#if 1
#include "card.h"
#include "epdk.h"
 /*
****************************************************************************************************
*                                       macro
*              
****************************************************************************************************
*/      
#define SD_SEND_OP_COND          5 /* bcr  [23:0] OCR         R4  */
#define SD_IO_RW_DIRECT            52 /* ac   [31:0] See below   R5  */
#define SD_IO_RW_EXTENDED          53 /* adtc [31:0] See below   R5  */

	
#define SDIO_CCCR_CCCR		0x00
	
#define  SDIO_CCCR_REV_1_00	0	/* CCCR/FBR Version 1.00 */
#define  SDIO_CCCR_REV_1_10	1	/* CCCR/FBR Version 1.10 */
#define  SDIO_CCCR_REV_1_20	2	/* CCCR/FBR Version 1.20 */
	
#define  SDIO_SDIO_REV_1_00	0	/* SDIO Spec Version 1.00 */
#define  SDIO_SDIO_REV_1_10	1	/* SDIO Spec Version 1.10 */
#define  SDIO_SDIO_REV_1_20	2	/* SDIO Spec Version 1.20 */
#define  SDIO_SDIO_REV_2_00	3	/* SDIO Spec Version 2.00 */
	
#define SDIO_CCCR_SD		0x01
	
#define  SDIO_SD_REV_1_01	0	/* SD Physical Spec Version 1.01 */
#define  SDIO_SD_REV_1_10	1	/* SD Physical Spec Version 1.10 */
#define  SDIO_SD_REV_2_00	2	/* SD Physical Spec Version 2.00 */
	
#define SDIO_CCCR_IOEx		0x02
#define SDIO_CCCR_IORx		0x03
	
#define SDIO_CCCR_IENx		0x04	/* Function/Master Interrupt Enable */
#define SDIO_CCCR_INTx		0x05	/* Function Interrupt Pending */
	
#define SDIO_CCCR_ABORT		0x06	/* function abort/card reset */
	
#define SDIO_CCCR_IF		0x07	/* bus interface controls */
	
#define  SDIO_BUS_WIDTH_1BIT	0x00
#define  SDIO_BUS_WIDTH_4BIT	0x02
#define  SDIO_BUS_ECSI		0x20	/* Enable continuous SPI interrupt */
#define  SDIO_BUS_SCSI		0x40	/* Support continuous SPI interrupt */
	
#define  SDIO_BUS_ASYNC_INT	0x20
	
#define  SDIO_BUS_CD_DISABLE     0x80	/* disable pull-up on DAT3 (pin 1) */
	
#define SDIO_CCCR_CAPS		0x08
	
#define  SDIO_CCCR_CAP_SDC	0x01	/* can do CMD52 while data transfer */
#define  SDIO_CCCR_CAP_SMB	0x02	/* can do multi-block xfers (CMD53) */
#define  SDIO_CCCR_CAP_SRW	0x04	/* supports read-wait protocol */
#define  SDIO_CCCR_CAP_SBS	0x08	/* supports suspend/resume */
#define  SDIO_CCCR_CAP_S4MI	0x10	/* interrupt during 4-bit CMD53 */
#define  SDIO_CCCR_CAP_E4MI	0x20	/* enable ints during 4-bit CMD53 */
#define  SDIO_CCCR_CAP_LSC	0x40	/* low speed card */
#define  SDIO_CCCR_CAP_4BLS	0x80	/* 4 bit low speed card */
	
#define SDIO_CCCR_CIS		0x09	/* common CIS pointer (3 bytes) */
	
	/* Following 4 regs are valid only if SBS is set */
#define SDIO_CCCR_SUSPEND	0x0c
#define SDIO_CCCR_SELx		0x0d
#define SDIO_CCCR_EXECx		0x0e
#define SDIO_CCCR_READYx	0x0f
	
#define SDIO_CCCR_BLKSIZE	0x10
	
#define SDIO_CCCR_POWER		0x12
	
#define  SDIO_POWER_SMPC	0x01	/* Supports Master Power Control */
#define  SDIO_POWER_EMPC	0x02	/* Enable Master Power Control */
	
#define  SDIO_CCCR_SPEED		0x13
	
#define  SDIO_SPEED_SHS		0x01	/* Supports High-Speed mode */
#define  SDIO_SPEED_EHS		0x02	/* Enable High-Speed mode */
	
	/*
	 * Function Basic Registers (FBR)
	 */
	
#define SDIO_FBR_BASE(f)	((f) * 0x100) /* base of function f's FBRs */
	
#define SDIO_FBR_STD_IF		0x00
	
#define  SDIO_FBR_SUPPORTS_CSA	0x40	/* supports Code Storage Area */
#define  SDIO_FBR_ENABLE_CSA	0x80	/* enable Code Storage Area */
	
#define SDIO_FBR_STD_IF_EXT	0x01
	
#define SDIO_FBR_POWER		0x02
	
#define  SDIO_FBR_POWER_SPS	0x01	/* Supports Power Selection */
#define  SDIO_FBR_POWER_EPS	0x02	/* Enable (low) Power Selection */
	
#define SDIO_FBR_CIS		0x09	/* CIS pointer (3 bytes) */
	
	
#define SDIO_FBR_CSA		0x0C	/* CSA pointer (3 bytes) */
	
#define SDIO_FBR_CSA_DATA	0x0F
	
#define SDIO_FBR_BLKSIZE	0x10	/* block size (2 bytes) */

#define RES                             (0x1U << 3)

#define FN(x)                           (x)
#define FN0                             FN(0)
#define FN1                             FN(1)
#define FN2                             FN(2)
#define SDIO_MIN(a, b) (((a) < (b)) ? (a) : (b))
#define IO_ENABLE_REG                   0x02
#define IOE(x)                          (0x1U << (x))

#define IO_READY_REG                    0x03
#define IOR(x)                          (0x1U << (x))
#define FN_BLOCK_SIZE_0_REG(x)          (0x100 * (x) + 0x10)
#define FN_BLOCK_SIZE_1_REG(x)          (0x100 * (x) + 0x11)

/*
****************************************************************************************************
*                                       struct and   variable
*              

****************************************************************************************************
*/
	/* typedef */
	typedef signed char 		  s8;
	typedef signed char 		  __s8;
	typedef signed char 		  int8;
								  
	typedef unsigned char		  u8;
	typedef unsigned char		  __u8;
	typedef unsigned char		  uint8;
								  
								  
	typedef short int			  s16;
	typedef short int			  __s16;
	typedef short int			  int16;
								  
	typedef unsigned short		  u16;
	typedef unsigned short		  __u16;
	typedef unsigned short		  uint16;
								  
	typedef int 				  s32;
	typedef int 				  __s32;
	typedef int 				  int32;
								  
	typedef unsigned int		  u32;
	typedef unsigned int		  __u32;
	typedef unsigned int		  uint32;

typedef struct
{
    __u8  rw_flag;          //0-read, 1-write only, 2-read after write
    __u8  func_num;
    __u8  dat;
    __u8  reserved;
    __u32 reg_addr;
} ioreg_t;
//for CMD52 W/R operation
enum cmd52_rw
{
	IOREG_RD = 0,
	IOREG_WR = 1,
	IOREG_RAW = 2	
};
/* for CMD53 W/R operation */
enum cmd53_rw
{
	IOMEM_RD = 0,
	IOMEM_WR = 1
};

/* define for read/write operation */
typedef struct
{
	unsigned char rw_flag;      /* 0-read, 1-write only */
	unsigned char func_num;
	unsigned char blk_mode;
	unsigned char op_code;
	unsigned int reg_addr;
	unsigned int byte_cnt;      /* byte_cnt-stream mode, block_cnt - block mode */
	unsigned int blocks;
} IORegExtended;

#endif

typedef struct {
    u32 len;
    u8* buf;
} scatter_list;

/*
****************************************************************************************************
*                                       sdio_card_init
*              
* Description: Init sdio card.
*              
* Arguments  : 
*              
* Return     : EPDK_FAIL
*              
* Notes      : Not support yet.
*              
****************************************************************************************************
*/
__s32 sdio_card_init(struct mmc_card *card);

#endif // __SDIO_H__

