/*
*********************************************************************************************************
*											        ePDK
*						            the Easy Portable/Player Develop Kits
*									           ir key driver
*
*						        (c) Copyright 2006-2007, Steven.ZGJ China
*											All	Rights Reserved
*
* File    : tslib.h
* By      : Jerry
* Version : V1.00
*********************************************************************************************************
*/
#ifndef __TSLIB_H_
#define __TSLIB_H_

#include "touchpanel_main.h"

typedef struct __ts_sample_t
{
	__s16		x;
	__s16		y;
}
ts_sample;


struct ts_hist {
	int x;
	int y;
};

typedef struct __tslib_dejitter_t
{
	int x;
	int y;
	int nr;
	int head;
	struct ts_hist hist[4];
}
tslib_dejitter;

typedef struct  __tslib_datalib
{
    __u32  head;
    __u32  tail;
    __u32  count;
    ts_sample   tp[8];
}
tslib_datalib_t;

extern  __s32 variance_calculate(__s16 *xdata,__s16 *ydata, ts_sample *s, __s32 nr);
extern  __s32 dejitter_read(tslib_dejitter *djt,  ts_sample *s, tslib_datalib_t *datalib, __u32 flag);

#endif

