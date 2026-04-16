//*****************************************************************************
//	All Winner Micro, All Right Reserved. 2009 Copyright (c)
//
//	File: 				stroke.h
//
//	Description:  The algorithms  file for AW1610 system
//
//	History:
//          2009/04/13      ZJM       0.10    Initial version for AW1610
//
//*****************************************************************************
#ifndef  _STROKE_H_
#define  _STROKE_H_

#include  "drv_touchpanel_i.h"
/* largest number of points allowed to be sampled */
#define STROKE_MAX_POINTS 10000

/* number of sample points required to have a valid stroke */
#define STROKE_MIN_POINTS 50

/* maximum number of numbers in stroke */
#define STROKE_MAX_SEQUENCE 20

/* threshold of size of smaller axis needed for it to define its own
   bin size */
#define STROKE_SCALE_RATIO 3

/* minimum percentage of points in bin needed to add to sequence */
#define STROKE_BIN_COUNT_PERCENT 0.04

/////////触摸屏动作////////
#define TCHSCR_ACTION_NULL				0	    //空白动作或无法识别的动作
#define TCHSCR_ACTION_CLICK				1	    //触摸屏单击
#define TCHSCR_ACTION_DOWN				(0x02)	//触摸屏下滑
#define TCHSCR_ACTION_UP				(0x12)	//触摸屏上滑
#define TCHSCR_ACTION_LEFT				(0x03)	//触摸屏左滑
#define TCHSCR_ACTION_RIGHT				(0x13)	//触摸屏右滑
#define TCHSCR_ACTION_ANTICLOCKWISE		(0x04)	//触摸屏逆时针滑动
#define TCHSCR_ACTION_CLOCKWISE			(0x14)	//触摸屏顺时针滑动
#define TCHSCR_ACTION_LD2RU				(0x05)	//触摸屏斜线滑动,左下到右上
#define TCHSCR_ACTION_RU2LD      		(0x15)	//触摸屏斜线滑动,右上到左下
#define TCHSCR_ACTION_LU2RD	    		(0x06)	//触摸屏反斜线滑动,左上到右下
#define TCHSCR_ACTION_RD2LU 			(0x16)	//触摸屏反斜线滑动,右下到左上

//added by JM
#define RIGHTWARD						(TCHSCR_ACTION_RIGHT)
#define LEFTWARD						(TCHSCR_ACTION_LEFT)
#define UPWARD							(TCHSCR_ACTION_UP)
#define DOWNWARD						(TCHSCR_ACTION_DOWN)


/* translate stroke to sequence */
static int stroke_trans(char *sequence);

/* record point in stroke */
static void stroke_record(int x, int y);
static int stroke_recognise(char *sequence);

/* initialize stroke functions
*/
static void stroke_init(void);


extern int stroke_proc(int *data_x, int *data_y, int count);
extern int stroke_speed(int *data_x, int *data_y, int count, int *speed);



#endif  /*_STROKE_H_*/


