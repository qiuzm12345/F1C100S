/*
*********************************************************************************************************
*                                                   eBase
*                                           the Abstract of Hardware
*
*                                   (c) Copyright 2006-2012, holigun China
*                                              All Rights Reserved
*
* File        :  ir_protocol.h
* Date        :  2011-02-15
* Author      :  Victor
* Version     :  v1.00
* Description:
*                                   Operation for IR module,aw1619,for remote control.
* History     :
*      <author>          <time>             <version >          <desc>
*       Victor         2011-02-15              1.0           create this file
*
*********************************************************************************************************
*/
#ifndef _IR_PROTOCOL_H_
#define _IR_PROTOCOL_H_

#include "ir_private.h"

#define IR_ERROR_CODE  0xffffffff
#define IR_REPEAT_CODE 0

/* IR remote control setting for NEC protocol */
/* 根据系统选择的IR时钟配置 */
/* 24MHz 下512 分频系数,得到 sample_fre = 46.875Khz, sample_clk = 1/sample_fre = 21.33us
* CCMU模块选择固定24Mhz，
*  1.CCMU-IR clock Setup Register, 分频系数范围[1-64],除8为3Mhz
*  2.IR模块分频系数范围{64,128,256,512}.选择64，8x64 = 512；
*
*/

/* Pulse of NEC Remote >560us */
#define NEC_IR_RXFILT_VAL		(16)	/* Filter Threshold = 16*21.33us   ~= 341 < 560us */
#define NEC_IR_RXIDLE_VAL		(4)   	/* Idle Threshold = (4+1)*128*21.33 = ~13.651ms > 9ms */


#define NEC_IR_SRC_SAMPLE_DIV   (1)   /* 24MHz,ccmu decrease 1 */
#define NEC_IR_MOD_SAMPLE_DIV   (IR_CIR_SCS_LEVLE0) /* 3MHz/64 = 46.875khz */


//#define NEC_IR_FORMAT_LEADING          401  /*sample_clk = 21.33us, 8.5ms   < sample_clk*408 ~= 8.53ms  < 9ms(NEC leading word) */
#define NEC_IR_FORMAT_LEADING          380 /* sample_clk = 21.33us, sample_clk*380 ~= 8.1ms  < 9ms(NEC leading word)  */

#define NEC_IR_NORMAL_OR_REPEAT_CODE   160  /*sample_clk = 21.33us, 2.25ms  < sample_clk*160 ~=3.4ms   < 4.5ms(NEC repeat word) */
#define NEC_IR_ONE_OR_ZERO_BIT         53   /*sample_clk = 21.33us, 0.565ms < sample_clk*53 ~=1.1275ms < 1.69ms(NEC high bit duration) */
//#define NEC_IR_DMAX                  84  /*sample_clk = 21.33us, sample_clk*84 =  1792us > 1690us = 2250us - 560us */
#define NEC_IR_DMAX                    90  /*sample_clk = 21.33us, sample_clk*90 =  1919us > 1690us = 2250us - 560us */

#define NEC_IR_PMAX                    35   /*sample_clk = 21.33us, sample_clk*30 =  640us  >  560us */


extern __s32 ir_nec_code_valid(__u32 code, __u32 user_code);
extern __u32 ir_nec_data_decode(const __u8 *buf, const __u32 size);


/* IR remote control setting for RC5,6,7 protocol */
extern __s32 ir_rc5_code_valid(__u32 code, __u32 user_code);
extern __u32 ir_rc5_data_decode(const __u8 *buf, const __u32 size);


/* IR remote control setting for other protocol */
//extern __s32 ir_other_code_valid(__u32 code);
//extern __u32 ir_other_data_decode(const __u8 *buf, const __u32 size);


#endif
