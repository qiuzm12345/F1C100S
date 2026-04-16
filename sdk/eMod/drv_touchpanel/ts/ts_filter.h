
#ifndef  _algorithm_h_
#define  _algorithm_h_

#include "..\\touchpanel_main.h"
#define TS_DELAY 2
#define TS_TIMES 2
#define LIMIT    500
#define J_LIMIT  750
#define CAL_SAMPLE_TIMES 5
#define TS_XPRE    314
#define R_TOUCH    400
#define P_LIMIT    400
#define P_DIFF     500

typedef struct ts_sample
{
	unsigned int		x;
	unsigned int		y;
	unsigned int    	pressure;
	unsigned int        index;
}ts_sample_t;



typedef struct tp_sample
{
    unsigned int x;
    unsigned int y;
}tp_sample_t;

extern int ts_filter(ts_sample_t  *sample,ts_sample_t *tsout );
extern int ts_filter0( ts_sample_t *samp, ts_sample_t *tsout);
extern int linear_read(int *a, int xtemp, int ytemp, int *retx, int *rety);
extern int perform_calibration(_tp_adjust_pt_set_t *tpcal, int count, int *para);
extern int get_point(short *x, short *y, int index, unsigned short *retx, unsigned short *rety);
extern int variance_judge_hand(tp_sample_t *tp_data,tp_sample_t *tp_out, int nr,int limit);
//extern int ts_filter1(ts_event_t *ts, ts_sample_t *tp_out);
//extern int ts_filter2(ts_event_t *ts, ts_sample_t *tp_out,__u32 tp_index);
//extern int ts_filter3(ts_event_t *ts, ts_sample_t *tp_out, __u32 tp_index);



#endif /*_algorithm_h_*/
