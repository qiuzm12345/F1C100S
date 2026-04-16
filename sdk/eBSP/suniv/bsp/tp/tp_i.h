/*
*********************************************************************************************************
*                                                           eBase
*                                           the Abstract of Hardware
*
*                                   (c) Copyright 2006-2010, holigun China
*                                                   All Rights Reserved
*
* File        :  tp_i.h
* Date        :  2010-12-20
* Author      :  Victor
* Version     :  v1.00
* Description:
*                                   Operation for TP module,aw1620
* History     :
*      <author>          <time>             <version >          <desc>
*       Victor         2010-12-20            1.0           create this file
*********************************************************************************************************
*/
#ifndef _TP_I_H_
#define _TP_I_H_

typedef struct tag_touch_panel
{
	__u32 base_addr;
	__u8 used;
	volatile __hdle hdma;
	__u8 *buf_in;
	__u32 buf_len_in;
	__u8 *buf_local;
	__u32 buf_len_local;
	//DMA tranfer half callback
	void (*tranfer_half_callback)(__u8 *buf, __u32 len);
	//DMA tranfer end callback
	void (*tranfer_end_callback)(__u8 *buf, __u32 len);
} __tp_info_t;

#endif
