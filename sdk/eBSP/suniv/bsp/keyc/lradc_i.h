/*
*********************************************************************************************************
*                                                   eBase
*                                           the Abstract of Hardware
*
*                                   (c) Copyright 2006-2010, AW China
*                                              All Rights Reserved
*
* File        :  lradc_i.h
* Date        :  2011-01-25
* Author      :  Victor
* Version     :  v1.00
* Description:
*                                   Operation for LRADC module,aw1619
* History     :
*      <author>          <time>             <version >          <desc>
*       Victor         2011-01-25              1.0           create this file
*********************************************************************************************************
*/
#ifndef _LRADC_I_H_
#define _LRADC_I_H_

#include "lradc_private.h"

/* scancode boundary--ADC precision: 6bit--64 level */
#define LRADCK_SCANCODE_BOUNDARY   (64)

/* line control */
#define LRADC_0     1
#define LRADC_1     2
#define LRADC_LINE_INT_COME    (0x0)
#define LRADC_LINE_INT_GO      (0x1)


typedef	void (*lradc_process)(__u32 key_value);

typedef struct tag_lradc_key_info
{
	volatile __u32 base_addr;//register virtual base address

	volatile __u32 key_adc;//for key adc, 0:no line control,1:ADC0,2:ADC1,3:reserved,

	volatile __u32 pre_value; //previous key value
	volatile __u32 crt_value; //current key value
	volatile __u32 effective_value; //send keydown msg,not use now

	volatile __u32  holdkey;       //support holdkey or not,not use now

	volatile __u32  keydown_cnt;   //continuous key press

	volatile __u32  debounce_time; //filter para,set by USER.
	volatile __u32  first_key_time; //sensitive
	volatile __u32  first_key_delay;
	volatile __u32  repeat_key_time;
	volatile __u32  last_tick;     //last time tick when lradc key interrupt coming

	lradc_process keydown;//key down procedure
	lradc_process keyup; // key up procedure

	//line control
	volatile __u32 line_adc;//0:no line control,1:ADC0,2:ADC1,3:reserved
	lradc_process line_notifier;

}LRADC_KEY_INFO;

#endif
