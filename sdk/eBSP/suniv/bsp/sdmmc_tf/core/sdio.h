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
//for CMD52 W/R operation
#define FN(x)                           (x)
#define FN0                             FN(0)
#define FN1                             FN(1)
#define FN2                             FN(2)
#define  SDIO_BUS_WIDTH_1BIT	0x00
#define  SDIO_BUS_WIDTH_4BIT	0x02
#define SDIO_CCCR_IF		0x07	/* bus interface controls */
#define  SDIO_CCCR_SPEED		0x13
#define  SDIO_SPEED_SHS		0x01	/* Supports High-Speed mode */
#define  SDIO_SPEED_EHS		0x02	/* Enable High-Speed mode */
#define SD_IO_RW_DIRECT            52 /* ac   [31:0] See below   R5  */
#define SDIO_CCCR_ABORT		0x06	/* function abort/card reset */
#define RES                             (0x1U << 3)
#define IO_ENABLE_REG                   0x02
#define SD_SEND_OP_COND          5 /* bcr  [23:0] OCR         R4  */
#define IOE(x)                          (0x1U << (x))
#define IO_READY_REG                    0x03
#define IOR(x)                          (0x1U << (x))

enum cmd52_rw
{
	IOREG_RD = 0,
	IOREG_WR = 1,
	IOREG_RAW = 2	
};

typedef struct
{
    __u8  rw_flag;          //0-read, 1-write only, 2-read after write
    __u8  func_num;
    __u8  dat;
    __u8  reserved;
    __u32 reg_addr;
} ioreg_t;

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

