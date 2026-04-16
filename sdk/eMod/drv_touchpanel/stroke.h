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

#include  "touchpanel_main.h"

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

/////////´¥ÃþÆÁ¶¯×÷////////
#define TCHSCR_ACTION_NULL				0	    //¿Õ°×¶¯×÷»òÎÞ·¨Ê¶±ðµÄ¶¯×÷
#define TCHSCR_ACTION_CLICK				1	    //´¥ÃþÆÁµ¥»÷
#define TCHSCR_ACTION_DOWN				(0x02)	//´¥ÃþÆÁÏÂ»¬
#define TCHSCR_ACTION_UP				(0x12)	//´¥ÃþÆÁÉÏ»¬
#define TCHSCR_ACTION_LEFT				(0x03)	//´¥ÃþÆÁ×ó»¬
#define TCHSCR_ACTION_RIGHT				(0x13)	//´¥ÃþÆÁÓÒ»¬
#define TCHSCR_ACTION_ANTICLOCKWISE		(0x04)	//´¥ÃþÆÁÄæÊ±Õë»¬¶¯
#define TCHSCR_ACTION_CLOCKWISE			(0x14)	//´¥ÃþÆÁË³Ê±Õë»¬¶¯
#define TCHSCR_ACTION_LD2RU				(0x05)	//´¥ÃþÆÁÐ±Ïß»¬¶¯,×óÏÂµ½ÓÒÉÏ
#define TCHSCR_ACTION_RU2LD      		(0x15)	//´¥ÃþÆÁÐ±Ïß»¬¶¯,ÓÒÉÏµ½×óÏÂ
#define TCHSCR_ACTION_LU2RD	    		(0x06)	//´¥ÃþÆÁ·´Ð±Ïß»¬¶¯,×óÉÏµ½ÓÒÏÂ
#define TCHSCR_ACTION_RD2LU 			(0x16)	//´¥ÃþÆÁ·´Ð±Ïß»¬¶¯,ÓÒÏÂµ½×óÉÏ

//added by JM
#define RIGHTWARD						(TCHSCR_ACTION_RIGHT)
#define LEFTWARD						(TCHSCR_ACTION_LEFT)
#define UPWARD							(TCHSCR_ACTION_UP)
#define DOWNWARD						(TCHSCR_ACTION_DOWN)


/* translate stroke to sequence */
static int stroke_trans (char *sequence);

/* record point in stroke */
static void stroke_record (int x, int y);
static int stroke_recognise(char *sequence);

/* initialize stroke functions
*/
static void stroke_init (void);

#define ABS(a)		((a)>=0?(a):(-(a)))
#define MAX(a,b)	((a)>(b)?(a):(b))
#define MIN(a,b)	((a)<(b)?(a):(b))

//static void stroke_filter(int ptx[], int pty[], int *x, int *y);
//static int stroke_filter6(int ptx[], int pty[], int *x, int *y, int *num, int *firsttime);
//
//static int stroke_filter10(int ptx[], int pty[], int *x, int *y, int *num, int *firsttime);
//#define MAXD (5*5)

extern int stroke_proc(int *data_x, int *data_y, int count);
extern int stroke_speed(int *data_x, int *data_y,int count,int *speed);



#endif  /*_STROKE_H_*/


