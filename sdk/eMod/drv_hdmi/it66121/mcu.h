///*****************************************
//  Copyright (C) 2009-2014
//  ITE Tech. Inc. All Rights Reserved
//  Proprietary and Confidential
///*****************************************
//   @file   <mcu.h>
//   @author Jau-Chih.Tseng@ite.com.tw
//   @date   2013/05/07
//   @fileversion: ITE_HDMITX_SAMPLE_3.16
//******************************************/

#ifndef _MCU_H_
#define _MCU_H_

#include <stdio.h>
#include <stdlib.h>

//#define MySon
//#define Unixtar

/***************************************/
/* DEBUG INFO define                   */
/**************************************/
//#define Build_LIB
//#define MODE_RS232



/*************************************/
/*Port Using Define                  */
/*************************************/

#define _1PORT_



/************************************/
/* Function DEfine                  */
/***********************************/


#define       _HBR_I2S_


///////////////////////////////////////////////////////////////////////////////
// Include file
///////////////////////////////////////////////////////////////////////////////

#define FALSE 0
#define TRUE 1

#define SUCCESS 0
#define FAIL -1


#ifndef NULL
#define NULL 0
#endif
///////////////////////////////////////////////////////////////////////////////
// Constant Definition
///////////////////////////////////////////////////////////////////////////////
#define TX0DEV            0
#define TX0ADR    0x98
//#define TX0ADR	  0x9A
#define TX0CECADR     0x9C

#define RXADR            0x90

#define EDID_ADR        0xA0    // alex 070321


///////////////////////////////////////////////////////////////////////////////
// 8051 Definition
///////////////////////////////////////////////////////////////////////////////

#ifdef _ENCEC_
    #define CECDEV    0
#endif

    #define DevNum    1
    #define LOOPMS    20
    #define SCL_PORT        P1_0
    #define TX0_SDA_PORT    P1_1
    #define Hold_Pin        P1_5

#endif    // _MCU_H_
