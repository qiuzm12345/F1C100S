//*****************************************************************************
//	All Winner Micro, All Right Reserved. 2009 Copyright (c)
//
//	File: 				stroke.c
//
//	Description:  The algorithms  file for AW1610 system
//
//	History:
//          2009/04/13      ZJM       0.10    Initial version for AW1610
//
//*****************************************************************************


#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <string.h>

#include "stroke.h"

#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif

/* structure for holding point data */
//typedef struct s_point *p_point;

typedef struct s_point {
  short x;
  short y;
  struct s_point *next;
} point ;

/* point list head and tail */
static point *point_list_head = NULL;
static point *point_list_tail = NULL;

/* determine which bin a point falls in */
static int stroke_bin (point *point_p, int bound_x_1, int bound_x_2,
                       int bound_y_1, int bound_y_2);

/* point list head and tail */
//static point point_list_head = NULL;
//static p_point point_list_tail = NULL;

/* metrics fo input stroke */
static int min_x = 10000;
static int min_y = 10000;
static int max_x = -1;
static int max_y = -1;
static int point_count = 0;

extern int dataready;

int  gTch_Data_Ready;
int  gTch_x;
int  gTch_y;


static void init_stroke_data (void)
{
	while (point_list_head != NULL)
	{
    	point_list_tail = point_list_head;
    	point_list_head = point_list_head->next;
    	//free (point_list_tail);
    	esMEMS_Mfree(0, point_list_tail);
  	}
  	point_list_tail = NULL;
}

void stroke_init (void)
{
  init_stroke_data ();
}

int stroke_trans (char *sequence)
{
	/* number of bins recorded in the stroke */
  	int sequence_count = 0;

  	/* points-->sequence translation scratch variables */
  	int prev_bin = 0;
  	int current_bin = 0;
  	int bin_count = 0;

  	/* flag indicating the start of a stroke - always count it in the sequence */
  	int first_bin = TRUE;

  	/* bin boundary and size variables */
  	int delta_x, delta_y;
  	int bound_x_1, bound_x_2;
  	int bound_y_1, bound_y_2;

  	/* determine size of grid */
  	delta_x = max_x - min_x;
  	delta_y = max_y - min_y;

	/*move or not 识别触点单击双击动作*/
	if((delta_x < (TP_LP_OFFSET>>2)) &&(delta_y < (TP_LP_OFFSET>>2)))
	{
		strcpy (sequence,"55");
		stroke_init();
    	return FALSE;
	}

  	/* calculate bin boundary positions */
  	bound_x_1 = min_x + (delta_x / 3);
  	bound_x_2 = min_x + 2 * (delta_x / 3);

  	bound_y_1 = min_y + (delta_y / 3);
  	bound_y_2 = min_y + 2 * (delta_y / 3);

  	if (delta_x > STROKE_SCALE_RATIO * delta_y)
  	{
  		bound_y_1 = (max_y + min_y - delta_x) / 2 + (delta_x / 3);
      	bound_y_2 = (max_y + min_y - delta_x) / 2 + 2 * (delta_x / 3);
  	}
  	else if (delta_y > STROKE_SCALE_RATIO * delta_x)
	{
    	bound_x_1 = (max_x + min_x - delta_y) / 2 + (delta_y / 3);
    	bound_x_2 = (max_x + min_x - delta_y) / 2 + 2 * (delta_y / 3);
  	}
/*
    build string by placing points in bins, collapsing bins and
    discarding those with too few points...
*/
  	while (point_list_head != NULL)
  	{
  		/* figure out which bin the point falls in */
		current_bin = stroke_bin(point_list_head,bound_x_1, bound_x_2,
		                         bound_y_1, bound_y_2);
		/* if this is the first point, consider it the previous bin,
		   too. */
		prev_bin = (prev_bin == 0) ? current_bin : prev_bin;
		/*    printf ("DEBUG:: current bin: %d\n",current_bin); */

		if (prev_bin == current_bin)
		{
			bin_count++;
		}
		else
		{
			/* we are moving to a new bin -- consider adding to the
		           sequence */
		    if ((bin_count > (point_count * STROKE_BIN_COUNT_PERCENT))			//个人觉得此步骤已经包含滤波算法
		     || (first_bin == TRUE))
			{
				first_bin = FALSE;
				//********************************************************
				if(sequence[sequence_count - 1] != (prev_bin + '0'))
				{
					sequence[sequence_count++] = '0' + prev_bin;
		    	}
		  	}
		  	/* restart counting points in the new bin */
		  	bin_count = 1;
		  	prev_bin = current_bin;

		}

		/* move to next point, freeing current point from list */
		point_list_tail = point_list_head;
		point_list_head = point_list_head->next;
		//free (point_list_tail);
		esMEMS_Mfree(0, point_list_tail);
  	}
  	point_list_tail = NULL;

    /* add the last run of points to the sequence */
    if (bin_count > (point_count * (STROKE_BIN_COUNT_PERCENT)))
    {
    	sequence[sequence_count++] = '0' + current_bin;
    }

  	/* bail out on error cases */
//  	if ((point_count < STROKE_MIN_POINTS)
//      || (sequence_count > STROKE_MAX_SEQUENCE))
		if ( sequence_count > STROKE_MAX_SEQUENCE )
  	{
    	point_count = 0;
    	strcpy (sequence,"0");
    	return FALSE;
  	}
  	/* add null termination and leave */
  	point_count = 0;
  	sequence[sequence_count] = '\0';

  	return TRUE;
}

/* figure out which bin the point falls in */
static int stroke_bin (point *point_p, int bound_x_1, int bound_x_2,
                int bound_y_1, int bound_y_2)
{
	int bin_num = 1;
  	if (point_p->x > bound_x_1) bin_num += 1;
  	if (point_p->x > bound_x_2) bin_num += 1;
  	if (point_p->y > bound_y_1) bin_num += 3;
  	if (point_p->y > bound_y_2) bin_num += 3;

 	return bin_num;
}
#if 1
void stroke_record (int x, int y)
{
	point  *new_point_p;
  	int delx, dely;
  	float ix, iy;

  	if (point_count < 10000)
  	{
  		//if((new_point_p = (p_point) malloc (sizeof(point))) == NULL)
  		if((new_point_p = (point *)esMEMS_Malloc(0, sizeof(point))) == NULL);
  		//	printf("can not malloc.\n\r");

    	if (point_list_tail == NULL)
    	{
    		/* first point in list - initialize list and metrics */
	      	point_list_head = new_point_p;
	      	point_list_tail = new_point_p;
	      	min_x = 10000;
	      	min_y = 10000;
	      	max_x = -1;
	      	max_y = -1;
	      	point_count = 0;

    	}
		else
		{
			 /* interpolate between last and current point */
		  	delx = x - point_list_tail->x;
		  	dely = y - point_list_tail->y;

		  	/* step by the greatest delta direction */
		  	if (ABS(delx) > ABS(dely))
		  	{
		    	iy = point_list_tail->y;

				/* from the last point to the current, whatever direction it may be */
		    	for (ix = point_list_tail->x;
		         (delx > 0) ? (ix < x) : (ix > x);
		         ix += (delx > 0) ? 1 : -1)
		    	{

		      		/* step the other axis by the correct increment */
		      		iy += fabs(((float) dely
		                  / (float) delx)) * (float) ((dely < 0) ? -1.0 : 1.0);

		      		/* add the interpolated point */
		      		point_list_tail->next = new_point_p;
		      		point_list_tail = new_point_p;
		      		new_point_p->x = ix;
		      		new_point_p->y = iy;
		      		new_point_p->next = NULL;

		      		/* update metrics */
		      		if (((int) ix) < min_x) min_x = (int) ix;
		      		if (((int) ix) > max_x) max_x = (int) ix;
		      		if (((int) iy) < min_y) min_y = (int) iy;
		      		if (((int) iy) > max_y) max_y = (int) iy;
		      		point_count++;

					//if((new_point_p = (p_point) malloc (sizeof(point))) == NULL)
					if((new_point_p = (point *) esMEMS_Malloc (0, sizeof(point))) == NULL);
					{
						//printf("can not malloc.\n\r");
					}

		    	}
		  	}
		  	else
		  	{  /* same thing, but for dely larger than delx case... */
		    	ix = point_list_tail->x;

		    /* go from the last point to the current, whatever direction
		       it may be */
		    	for (iy = point_list_tail->y; (dely > 0) ? (iy < y) : (iy > y);
		         	iy += (dely > 0) ? 1 : -1)
		    	{

		      /* step the other axis by the correct increment */
		      		ix += fabs(((float) delx / (float) dely))
		        		* (float) ((delx < 0) ? -1.0 : 1.0);

		      /* add the interpolated point */

		      		point_list_tail->next = new_point_p;
		      		point_list_tail = new_point_p;
		      		new_point_p->y = iy;
		      		new_point_p->x = ix;
		      		new_point_p->next = NULL;

		      /* update metrics */
		      		if (((int) ix) < min_x) min_x = (int) ix;
		      		if (((int) ix) > max_x) max_x = (int) ix;
		      		if (((int) iy) < min_y) min_y = (int) iy;
		      		if (((int) iy) > max_y) max_y = (int) iy;
		      		point_count++;
					if((new_point_p = (point *) esMEMS_Malloc (0, sizeof(point))) == NULL)
					{
						;//printf("can not malloc.\n\r");
					}
		    	}
		  	}

		  	/* add the sampled point */
		  	point_list_tail->next = new_point_p;
		  	point_list_tail = new_point_p;
		}
		/* record the sampled point values */
		new_point_p->x = x;
		new_point_p->y = y;
		new_point_p->next = NULL;
  	}
}
#else
void stroke_record (int x, int y)
{
	point *new_point_p;

  	if(point_count < STROKE_MAX_POINTS)
  	{
  		//if((new_point_p = (p_point) malloc (sizeof(point))) == NULL)
  		//if((new_point_p = (p_point)esMEMS_Malloc(0, sizeof(point))) == NULL);
  		new_point_p = (point *)esMEMS_Malloc(0, sizeof(point));
  		{
  			//uart_send_string("can not malloc.\n\r");
  		}

    	if (point_list_tail == NULL)
    	{
    		/* first point in list - initialize list and metrics */
	      	point_list_head = new_point_p;
	      	point_list_tail = new_point_p;
	      	min_x = 10000;
	      	min_y = 10000;
	      	max_x = -1;
	      	max_y = -1;
	      	point_count = 0;
    	}
		else
		{
			/* add the interpolated point */
		    point_list_tail->next = new_point_p;
		    point_list_tail = new_point_p;
		}

		new_point_p->x = x;
		new_point_p->y = y;
		new_point_p->next = NULL;
		/* update metrics */
		if (((int) x) < min_x) min_x = x;
		if (((int) x) > max_x) max_x = x;
		if (((int) y) < min_y) min_y = y;
		if (((int) y) > max_y) max_y = y;
		point_count++;
  	}
}
#endif

int stroke_recognise(char *sequence)
{
	if(strcmp(sequence, "654") == 0)
	{
		/*识别出是left动作，执行向左动作的函数。*/

		return TCHSCR_ACTION_LEFT;
	}
	else	if(strcmp(sequence,"456") == 0)
	{
		/*识别出是right动作，执行向右动作的函数。*/

	  	return TCHSCR_ACTION_RIGHT;
	}
	else	if(strcmp(sequence,"55") == 0)
	{
		/*识别出是单击动作*/

	  	return TCHSCR_ACTION_CLICK;
	}
	else	if(strcmp(sequence,"258") == 0)
	{
		/*识别出是down动作，执行向下动作的函数。*/

	  	return TCHSCR_ACTION_DOWN;
	}

	else	if(strcmp(sequence,"852") == 0)
	{
		/*识别出是up动作，执行向上动作的函数。*/

		return TCHSCR_ACTION_UP;
	}

	else if((strstr(sequence, "698") != NULL)||
			(strstr(sequence, "236") != NULL)||
			(strstr(sequence, "412") != NULL)||
			(strstr(sequence, "874") != NULL)
		   )
	{
		/*识别出是顺时针动作，执行向顺时针动作的函数。*/

	  	return TCHSCR_ACTION_CLOCKWISE;
	}
	else if((strstr(sequence, "896") != NULL)||
			(strstr(sequence, "632") != NULL)||
			(strstr(sequence, "214") != NULL)||
			(strstr(sequence, "478") != NULL)
		   )
	{
		/*识别出是逆时针动作，执行逆时针动作的函数。*/

	  	return TCHSCR_ACTION_ANTICLOCKWISE;
	}
	else if((strcmp(sequence, "753") == 0)||
			(strcmp(sequence, "78563") == 0)||
			(strcmp(sequence, "74523") == 0)||
			(strcmp(sequence, "74563") == 0)||
			(strcmp(sequence, "78523") == 0)||
			(strcmp(sequence, "7523") == 0)||
			(strcmp(sequence, "7563") == 0)||
			(strcmp(sequence, "7853") == 0)||
			(strcmp(sequence, "7453") == 0))
	{

	  	return TCHSCR_ACTION_LD2RU;
	}
	else if((strcmp(sequence, "357") == 0)||
			(strcmp(sequence, "32547") == 0)||
			(strcmp(sequence, "36587") == 0)||
			(strcmp(sequence, "32587") == 0)||
			(strcmp(sequence, "36547") == 0)||
			(strcmp(sequence, "3587") == 0)||
			(strcmp(sequence, "3547") == 0)||
			(strcmp(sequence, "3257") == 0)||
			(strcmp(sequence, "3657") == 0))
	{

	  	return TCHSCR_ACTION_RU2LD;
	}
	else if((strcmp(sequence, "951") == 0)||
			(strcmp(sequence, "98541") == 0)||
			(strcmp(sequence, "96521") == 0)||
			(strcmp(sequence, "98521") == 0)||
			(strcmp(sequence, "96541") == 0)||
			(strcmp(sequence, "9521") == 0)||
			(strcmp(sequence, "9541") == 0)||
			(strcmp(sequence, "9651") == 0)||
			(strcmp(sequence, "9851") == 0))
	{

	  	return TCHSCR_ACTION_RD2LU;
	}
	else if((strcmp(sequence, "159") == 0)||
			(strcmp(sequence, "14589") == 0)||
			(strcmp(sequence, "12569") == 0)||
			(strcmp(sequence, "12589") == 0)||
			(strcmp(sequence, "14569") == 0)||
			(strcmp(sequence, "1569") == 0)||
			(strcmp(sequence, "1589") == 0)||
			(strcmp(sequence, "1259") == 0)||
			(strcmp(sequence, "1459") == 0))
	{

	  	return TCHSCR_ACTION_LU2RD;
	}
	else
	{
		/*该动作比较复杂时候，我们没有定义该动作*/

	 	return TCHSCR_ACTION_NULL;
	 }

}


//int stroke_speed(int *data_x, int *data_y,int count,int *speed)
//{
//	int i;
//	int delta0;
//	int delta1;
//	int max_x;
//	int min_x;
//	int max_y;
//	int min_y;
//        __wrn("count = %d\n",count);
//	if(count <= 2)
//	{
//		*speed = 0;
//		return 0;
//	}
//
//	max_x = data_x[0];
//	min_x = data_x[0];
//	max_y = data_y[0];
//	min_y = data_y[0];
//
//	for(i=1; i<count;i++)
//	{
//		max_x = MAX(max_x,data_x[i]);
//		min_x = MIN(min_x,data_x[i]);
//		max_y = MAX(max_y,data_y[i]);
//		min_y = MIN(min_y,data_y[i]);
//	}
//
//	if((max_x-min_x)>(max_y-min_y))
//	{
//		delta0 = (data_x[count-1] - data_x[count-2]);
//		delta1 = (data_x[count-2] - data_x[count-3]);
//		if(ABS(delta0)>ABS(delta1))
//		{
//			if(delta0 > 10)
//			{
//				*speed = (delta0+5)/10;
//				*speed = (*speed > 6 ? 6 : *speed);
//				return RIGHTWARD;
//			}
//			else if(delta0 < -10)
//			{
//				*speed = (ABS(delta0)+5)/10;
//				*speed = (*speed > 6 ? 6 : *speed);
//				return LEFTWARD;
//			}
//			else
//			{
//				*speed = 0;
//				return 0;
//			}
//		}
//		else
//		{
//			if(delta1 > 10)
//			{
//				*speed = (delta1+5)/10;
//				*speed = (*speed > 6 ? 6 : *speed);
//				return RIGHTWARD;
//			}
//			else if(delta1 < -10)
//			{
//				*speed = (ABS(delta1)+5)/10;
//				*speed = (*speed > 6 ? 6 : *speed);
//				return LEFTWARD;
//			}
//			else
//			{
//				*speed = 0;
//				return 0;
//			}
//		}
//	}
//	else
//	{
//		delta0 = (data_y[count-1] - data_y[count-2]);
//		delta1 = (data_y[count-2] - data_y[count-3]);
//		if(ABS(delta0)>ABS(delta1))
//		{
//			if(delta0 > 10)
//			{
//				*speed = (delta0+5)/10;
//				*speed = (*speed > 6 ? 6 : *speed);
//				return DOWNWARD;
//			}
//			else if(delta0 < -10)
//			{
//				*speed = (ABS(delta0)+5)/10;
//				*speed = (*speed > 6 ? 6 : *speed);
//				return UPWARD;
//
//			}
//			else
//			{
//				*speed = 0;
//				return 0;
//			}
//		}
//		else
//		{
//			if(delta1 > 10)
//			{
//				*speed = (delta1+5)/10;
//				*speed = (*speed > 6 ? 6 : *speed);
//				return DOWNWARD;
//			}
//			else if(delta1 < -10)
//			{
//				*speed = (ABS(delta1)+5)/10;
//				*speed = (*speed > 6 ? 6 : *speed);
//				return UPWARD;
//			}
//			else
//			{
//				*speed = 0;
//				return 0;
//			}
//		}
//	}
//
//
//}






int stroke_speed(int *data_x, int *data_y,int count,int *speed)
{
	int i;
/*	
	int sum_xf = 0;
	int sum_xb = 0;
	int sum_yf = 0;
	int sum_yb = 0;
*/
	int deltax = 0;
	int deltay = 0;

        __wrn("count = %d\n",count);
	if(count <= 2)
	{
		*speed = 0;
		return 0;
	}

        if(count < 4)
        {
        	i = 0;
        }else
        {
        	i = count -4;
        }
       // __wrn("dy:\n");
        for(; i< count-1;i++)
        {
        	deltax +=(data_x[i+1]-data_x[i]);
        	
        	deltay +=(data_y[i+1]-data_y[i]);
        	//__inf("%d\n",data_y[i+1]-data_y[i]);
        }

//	for(i=0; i<count/2;i++)
//	{
//		sum_xf += data_x[i];
//		sum_yf += data_y[i];
//		sum_xb += data_x[count/2 +i];
//		sum_yb += data_y[count/2 +i];	
//	}
//	deltax =  sum_xb - sum_xf;
//	deltay =  sum_yb - sum_yf;
//	__wrn("deltax = %d, deltay = %d\n",deltax,deltay);
//	__wrn("y:\n");
//	for(i=0; i<count;i++)
//	__inf("%d\n",data_y[i]);
//	__wrn("x:\n");
//	for(i=0; i<count;i++)
//	__inf("%d\n",data_x[i]);
//	__wrn("dy:\n");
//	for(i=0; i<count-1;i++)
//	__inf("%d\n",data_y[i+1]-data_y[i]);
//	__wrn("dx:\n");
//	for(i=0; i<count-1;i++)
//	__inf("%d\n",data_x[i+1]-data_x[i]);


	if(ABS(deltax)>ABS(deltay))
	{
		if(deltax > 10)
		{
			//*speed = (deltax+5)/200;
			*speed = deltax/30;
			__wrn("RIGHTWARD = %d\n",*speed);
			*speed = (*speed > 6 ? 6 : *speed);
			return RIGHTWARD;
		}
		else if(deltax < -10)
		{
			//*speed = (ABS(deltax)+5)/200;
			*speed =ABS(deltax/30);
			__wrn("LEFTWARTD = %d\n",*speed);
			*speed = (*speed > 6 ? 6 : *speed);
			return LEFTWARD;
		}
		else
		{
			
			*speed = 0;
			return 0;
		}
	}
	else
	{
		if(deltay > 10)
		{
			//*speed = (deltay+5)/200;
		        *speed = deltay/30;
			__wrn("DOWNWARD = %d\n",*speed);
			*speed = (*speed > 6 ? 6 : *speed);
			return DOWNWARD;
		}
		else if(deltay < -10)
		{
			//*speed = (ABS(deltay)+5)/200;
			*speed =ABS(deltay/30);
			__wrn("UPWARD = %d\n",*speed);
			*speed = (*speed > 6 ? 6 : *speed);
			return UPWARD;
		}
		else
		{
			*speed = 0;
			return 0;
		}
	}

}

int stroke_proc(int *data_x, int *data_y, int count)
{
	int i;
	short x;
	short y;
	char sequence[20];

	stroke_init();

	for(i=0; i<count; i++)
	{
		x = data_x[i];
		y = data_y[i];
		x = x >> 2;
		y = y >> 2;
		stroke_record (x, y);
	}

	stroke_trans (sequence);

	i = stroke_recognise(sequence);
	stroke_init();
	return (i);
}

