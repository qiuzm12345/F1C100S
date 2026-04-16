/*
*********************************************************************************************************
*                                                   eBase
*                                           the Abstract of Hardware
*
*                                   (c) Copyright 2006-2010, holigun China
*                                              All Rights Reserved
*
* File        :  ir_i.h
* Date        :  2011-02-15
* Author      :  Victor
* Version     :  v1.00
* Description:
*                Operation for IR module,aw1619,temporary for remote control.
*               内部控制逻辑使用。
* History     :
*      <author>          <time>             <version >          <desc>
*       Victor         2011-02-15              1.0           create this file
*
*********************************************************************************************************
*/
#ifndef _IR_I_H_
#define _IR_I_H_

#include "ir_private.h"
#include "ir_protocol.h"

#define IR_NOT_CHECK_USER_CODE (0x00) //not check user code

#define IR_REPEAT_KEY_ON   (1)
#define IR_REPEAT_KEY_OFF  (0)

#define IR_IGNORE_FIRSTKEY_ON   (1)
#define IR_IGNORE_FIRSTKEY_OFF  (0)


#define IR_RAW_BUF_SIZE     128
typedef struct ir_raw_buffer
{
	__u32 len; /* Packet Count */
	__u8 buf[IR_RAW_BUF_SIZE];
}aw_ir_buffer_t;


typedef	void  (*_ir_key_proc)(u32 key_value);
typedef __s32 (*_ir_code_valid)(__u32 code, __u32 user_code);
typedef __u32 (*_ir_data_decode)(const __u8 *buf, const __u32 size);


typedef struct tag_ir_key_info
{
	volatile __u32 base_addr;//register base address

	volatile  __u8  pre_value; //previous key value
	volatile  __u8  crt_value; //current key value
	volatile  __u32 ignore_first; // 首次收到repeat code
	volatile  __u32 repeat_key; //flag, 重复按键标志

	volatile  __u32  rp_keytime; //连续按下按键消息发送频率，
	volatile  __s32  keyup_cnt;
	volatile  __s32  keyup_times;
	volatile  __u32  holdkey;       //support holdkey or not,not use now

	volatile  __hdle hpin; /* used for request and release pin */
	volatile  __hdle hclk_apb; /* apb clock gate enable*/
	volatile  __hdle hclk_ir; /* ir ccmu module register */

	volatile  __hdle hTimer; // timer handle,for detect key

	_ir_key_proc key_down;//key down procedure
	_ir_key_proc key_up; // key up procedure

	volatile  __u32  user_code;//user code or address, 0:NO CHECK user code or address code.other value: check it!
	volatile  __u32  display_flag;/* 1:display scancode code ;0: don't display scancode */
	_ir_code_valid  ir_code_valid;//是否有效按键
	_ir_data_decode ir_data_decode;//解码

}__ir_key_info_t;



#endif
