/*
*********************************************************************************************************
*											        ePDK
*						            the Easy Portable/Player Develop Kits
*									           ir key driver
*
*						        (c) Copyright 2006-2007, Steven.ZGJ China
*											All	Rights Reserved
*
* File    : tslib.c
* By      : Jerry
* Version : V1.00
*********************************************************************************************************
*/
#include  "tslib.h"

#define    NR_SAMPHISTLEN            4
#ifndef    INT_MAX
#define    INT_MAX 0x3ff
#endif

#define LIMIT  (50)

/* To keep things simple (avoiding division) we ensure that
 * SUM(weight) = power-of-two. Also we must know how to approximate
 * measurements when we have less than NR_SAMPHISTLEN samples.
 */
static const unsigned char weight [NR_SAMPHISTLEN - 1][NR_SAMPHISTLEN + 1] =
{
	/* The last element is pow2(SUM(0..3)) */
	{ 5, 3, 0, 0, 3 },	/* When we have 2 samples ... */
	{ 8, 5, 3, 0, 4 },	/* When we have 3 samples ... */
	{ 6, 4, 3, 3, 4 },	/* When we have 4 samples ... */
};

static void average (tslib_dejitter *djt, ts_sample *samp)
{
	const unsigned char *w;
	int sn = djt->head;
	int i, x = 0, y = 0;

    w = weight [djt->nr - 2];

	for (i = 0; i < djt->nr; i++)
	{
	    //__inf("ac x = %d, y = %d\n", djt->hist [sn].x, djt->hist [sn].y);
		x += djt->hist [sn].x * w [i];
		y += djt->hist [sn].y * w [i];
		sn = (sn - 1) & (NR_SAMPHISTLEN - 1);
	}

	samp->x = x >> w [NR_SAMPHISTLEN];
	samp->y = y >> w [NR_SAMPHISTLEN];

}

__s32 dejitter_read(tslib_dejitter *djt, ts_sample *s, tslib_datalib_t  *datalib, __u32 flag)
{
    __s32 value;

    //__inf("XXXXXX\n");
    djt->hist[djt->head].x = s->x;
    djt->hist[djt->head].y = s->y;

    if(djt->nr < NR_SAMPHISTLEN)
    {
        djt->nr ++;
    }

    if (djt->nr < 2)
    {
        djt->head = (djt->head + 1) & (NR_SAMPHISTLEN - 1);
        return EPDK_FAIL;
	}
	else
	{
		average (djt, s);
	}

	djt->head = (djt->head + 1) & (NR_SAMPHISTLEN - 1);
    //__inf("head = %d, x = %d, y = %d\n", datalib->head, s->x, s->y);
	datalib->tp[datalib->head].x = s->x;
	datalib->tp[datalib->head].y = s->y;
	value = datalib->head + 1;
    datalib->head = (value < 8) ? value : 0;
    datalib->count ++;

    if(!flag)
    {
        if(datalib->count <= 3)
    	{
    	    return EPDK_FAIL;
    	}

    	s->x = datalib->tp[datalib->tail].x;
    	s->y = datalib->tp[datalib->tail].y;
    	//__inf("tail = %d, x = %d, y = %d\n", datalib->tail, s->x, s->y);
    	value = datalib->tail + 1;
        datalib->tail = (value < 8) ? value : 0;
        datalib->count --;
    }
    else
    {
        s->x = datalib->tp[datalib->tail].x;
    	s->y = datalib->tp[datalib->tail].y;
    }

	return EPDK_OK;
}

//__s32 dejitter_read(tslib_dejitter *djt, ts_sample *s, tslib_datalib_t  *datalib)
//{
//    __s32 value;
//    __s32 ret = EPDK_OK;
//
//    __inf("XXXXXX\n");
//    datalib->tp[datalib->head].x = s->x;
//    datalib->tp[datalib->head].y = s->y;
//    value = datalib->head + 1;
//    datalib->head = (value < 8) ? value : 0;
//    datalib->count ++;
//
//	if(datalib->count <= 3)
//	{
//	    return EPDK_FAIL;
//	}
//
//    //__inf("tail = %d, head = %d, djthead = %d\n", datalib->tail, datalib->head, djt->head);
//    djt->hist[djt->head].x = datalib->tp[datalib->tail].x;
//	djt->hist[djt->head].y = datalib->tp[datalib->tail].y;
//
//	value = datalib->tail + 1;
//    datalib->tail = (value < 8) ? value : 0;
//    datalib->count --;
//
//    if (djt->nr < 4)
//    {
//        djt->nr ++;
//        ret = EPDK_FAIL;
//	}
//	else
//	{
//		average (djt, s);
//	}
//
//	djt->head = (djt->head + 1) & (NR_SAMPHISTLEN - 1);
//
//	return ret;
//}
/*
 * We have 4 complete samples.  Calculate the variance between each,
 * treating X and Y values separately.  Then pick the two with the
 * least variance, and average them.
 */
__s32 variance_calculate(__s16 *xdata,__s16 *ydata, ts_sample *s, __s32 nr)
{
	int i, j;
	int diff_x, min_x, i_x, j_x;
	int diff_y, min_y, i_y, j_y;

	min_x = INT_MAX;
	min_y = INT_MAX;

	for (i = 0; i < nr - 1; i++) {
		for (j = i + 1; j < nr; j++) {
			/*
			 * Calculate the variance between sample 'i'
			 * and sample 'j'.  X and Y values are treated
			 * separately.
			 */
			diff_x = xdata[i] - xdata[j];
			if (diff_x < 0)
				diff_x = -diff_x;

			diff_y = ydata[i] - ydata[j];
			if (diff_y < 0)
				diff_y = -diff_y;



			/*
			 * Is the variance between any two samples too large?
			 */
			if (diff_x > LIMIT  || diff_y > LIMIT)
				return EPDK_FAIL;

			/*
			 * Find the minimum X variance.
			 */
			if (min_x > diff_x) {
				min_x = diff_x;
				i_x = i;
				j_x = j;
			}

			/*
			 * Find the minimum Y variance.
			 */
			if (min_y > diff_y) {
				min_y = diff_y;
				i_y = i;
				j_y = j;
			}

		}
	}

	s->x		 = (xdata[i_x] + xdata[j_x]) >>1;
	s->y		 = (ydata[i_y] + ydata[j_y]) >>1;

	return EPDK_OK;
}

