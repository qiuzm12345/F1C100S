/*
*********************************************************************************************************
*											        ePDK
*						            the Easy Portable/Player Develop Kits
*									           ir key driver
*
*						        (c) Copyright 2006-2007, Steven.ZGJ China
*											All	Rights Reserved
*
* File    : touchpanel_main.c
* By      : Jerry
* Version : V1.00
*********************************************************************************************************
*/
#include  "touchpanel_main.h"
#include  "ts/ts_filter.h"


extern  __touchpanel_drv_t   touchpanel_drv;/* tp驱动注册信息  */
extern  _tp_private_data_set_t  tp_private;

__tp_info_set_t tp_info    = {0};/* 指定移动多少作为一个move动作及发送消息的频率 */

static __ev_tp_msg_t   drv_tp_msg = {0};/* TP消息，包含坐标及动作信息 */
static __tp_point_t    tp_point   = {0};/* 存储采样的信息，用以动作识别处理 */

static  __s32      xy_first_point[5] = {0};/* 第一个采样点 */
static  __u32      acount     = 0;/* 当前采样点存放的位置 */
static  __u32      data_index = 0;/* 采样得到的总点数 */
static  __u32      pre_action = 0;/* 前一次的动作类型 */
static  __s32      tp_flag    = 0;/* 滤波，移动过程中可能压力不够 */
static  __u32      sid        = 0;/* sid--是否安装反了 */


/* 两点识别 */
static __u32       dual_point = 0; /* 0: one point ; 1: two point   */
static __u32       sd_change  = 0; /* 改变处理模式，1点或者2点的处理切换阈值  */
static __u32       dual_first = 0; /* 开始进入tp识别                */
static __u32       dual_fp    = 0; /* 识别第一点和其他点            */
static __u32       dual_cnt   = 0; /* tp两点计数器                  */
static __u32       dual_up    = 0; /* 放大缩小采样到的数据只有5-8点,在两点keyup消息处理 */

static __s32       pinch_cnt  = 0; /* 整数表示放大，负数表示缩小    */ 
static __u32       pinch_out  = 0; /* pinch out特性，做模式切换到两点使用 */
static __u32       pinch_up   = 0; /* 是否需要在抬起的时候检查发送一个pinch动作的消息 */

static __u32       bak_index  = 0; /* 做保存index用  */
static __u32       hold_flag  = 0; /* pinch hold计数器 */
static __u32       send_first = 0; /* 保证发送第一点标志 */


/* tp硬件初始化参数  */
static  __s32      tp_samp_level = 0; /* 采样的频率,0,1,2,3四个等级分别对应1,2,4,8khz的采样频率 */
static  __u32      tp_fifo_levle = 0; /* fifo触发长度 */
static  __u32      tp_sensy_level = 0;/* 灵敏度调整 */


static __s32 tp_gesture_recognize(int *data_x, int *data_y, int count,int *xy_fp);
static __u32 tp_flick_speed(int *data_x, int *data_y, int count, int dir);
static void tp_dualpoint_catch_data(void);

__bool    (*tp_isr_task_p)(__s32 irq);
void     (*tp_catch_data)(void);

#define TP_FIRST_DELAY_FILTER (2)


/*  发送消息类型，坐标，速度和方向 */
static void tp_send_msg(__input_dev_t *dev, __ev_tp_msg_t *msg)
{
    esINPUT_SendEvent(dev, EV_ABS, ABS_MISC, msg->msg_type);
    esINPUT_SendEvent(dev, EV_ABS, ABS_X, msg->xpoint);
    esINPUT_SendEvent(dev, EV_ABS, ABS_Y, msg->ypoint);
    esINPUT_SendEvent(dev, EV_ABS, ABS_RUDDER, msg->speed_dir);
    esINPUT_SendEvent(dev, EV_ABS, ABS_BRAKE, msg->speed_val);        
 // esINPUT_SendEvent(dev, EV_KEY, BTN_TOUCH, 0);/* KEY UP */
    esINPUT_SendEvent(dev, EV_SYN, SYN_REPORT, 0);    

   // __inf("type = %x, x = %d, y = %d, dir = %x, speed(zoom) = %d \n", 
         //               msg->msg_type, msg->xpoint, msg->ypoint, msg->speed_dir, msg->speed_val);
}

/* 对4个点做平均，去掉最小值和最大值，取其中两个值的平均 */
static int tp_filter(ts_sample_t   *ts_sample,ts_sample_t *ts_out)
{
    __u32 max_x = 0,max_y = 0;
    __u32 min_x = 0xfff,min_y = 0xfff;
    __u32 sum_x = 0,sum_y = 0;
    __u32 i;

    for(i= 0; i< 4;i++)
    {
        if(min_x > ts_sample[i].x)
            min_x = ts_sample[i].x;

        if(min_y > ts_sample[i].y)
            min_y = ts_sample[i].y;
            
        if(max_x < ts_sample[i].x)
            max_x = ts_sample[i].x;

        if(max_y < ts_sample[i].y)
            max_y = ts_sample[i].y;

        sum_x += ts_sample[i].x;
        sum_y += ts_sample[i].y;
    }

    sum_x = sum_x - min_x - max_x;
    sum_y = sum_y - min_y - max_y;

    ts_out->x = sum_x>>1;
    ts_out->y = sum_y>>1;

    return 0;
}


/* 排序,速度计算用 */
static void  tp_fp_sort(ts_sample_t *in4)
{
#define TP_SORT_LEN 4
    __s32 i,j;
    __s32 temp;
    
    for( i = TP_SORT_LEN - 1; i > 0; i--)
    {
        for(j = 0; j < i; j++)
        {
            if(in4[j].x > in4[j+1].x)
            {
                temp       = in4[j].x;
                in4[j].x   = in4[j+1].x;
                in4[j+1].x = temp;
            }
                
            if(in4[j].y > in4[j+1].y)
            {
                temp       = in4[j].y;
                in4[j].y   = in4[j+1].y;
                in4[j+1].y = temp;
            }        
        }
    }

    return;
}


/*  获取采样原始数据点,单点 */
static  __s32  touchpanel_get_data(void)
{
    __u8    err;
    esKRNL_SemPend(tp_private.tp_sem_data, 8, &err);//4//
    if(err == OS_NO_ERR)
    {
        if(tp_private.crt_enable == 1)
        {
            if(sid)
            {
                BSP_TP_GetData(tp_private.crt_y, tp_private.crt_x, TP_GET_DATA_SIZE); //获取X和Y的数值
            }
            else
            {
                BSP_TP_GetData(tp_private.crt_x, tp_private.crt_y, TP_GET_DATA_SIZE);
            }
            BSP_TP_ClearFifo();//must clear fifo
            tp_private.crt_enable = 0;
            return EPDK_OK;
        }
    }
    else
    {
        __inf("sem time out\n");   //超时，取消这次取数
        return EPDK_FAIL;
    }

    return EPDK_FAIL;
}




/*
****************************************************************************************************
*
*             touchpanel_dealdata
*
*  Description:  X和Y分别处理，互相不干扰
*
*
*  Parameters:    
*                             
*
*  Return value:
*       EPDK_OK
*       EPDK_FAIL
****************************************************************************************************
*/
static __s32 touchpanel_dealdata(__s16 xpoint, __s16 ypoint, __u32 *msg_send_start, __u32 once_count)
{
    __u32 tmp_index;
    __s32 ret = EPDK_FAIL;

    /* 计算屏幕对应坐标点 */
    linear_read(tp_private.calibrate_para, xpoint, ypoint, &(tp_point.x[acount]), &(tp_point.y[acount]));
    
    ++acount;
    ++data_index;
    acount &= TP_DATA_BUFFER_MASK; 

    /* 向上层发送消息 */
    if(data_index == TP_START_POINT)     
    {   
        /* 记录第一个xy坐标消息 */
        tp_private.xpre = drv_tp_msg.xpoint = tp_point.x[0];
        tp_private.ypre = drv_tp_msg.ypoint = tp_point.y[0];        
        drv_tp_msg.msg_type = EV_TP_PRESS_START;       
        drv_tp_msg.speed_dir = 0;
        drv_tp_msg.speed_val = 0;   
        tp_send_msg(touchpanel_drv.tp_input_dev, &drv_tp_msg); 
        
        xy_first_point[0] = tp_point.x[0];
        xy_first_point[1] = tp_point.y[0];
        
        *msg_send_start = once_count + TP_START_POINT;  /* 调整下一次的发送点 */                    
        ret = EPDK_OK;
    }
    else if(data_index >= *msg_send_start)             
    {
        tmp_index = (acount + TP_DATA_BUFFER_SIZE - TP_START_POINT)&(TP_DATA_BUFFER_MASK);       
        drv_tp_msg.xpoint = tp_point.x[tmp_index];
        drv_tp_msg.ypoint = tp_point.y[tmp_index]; 
     //   eLIBs_printf("data_index =%d, acount =%d, tmp_index = %d\n",data_index,acount,tmp_index);
        if(pre_action != EV_TP_PRESS_MOVE)
        {
            /* x,y超过给定的阈值认为是move动作 */
            if((TP_ABS(tp_point.x[tmp_index] - tp_private.xpre) > tp_info.offset) || (TP_ABS(tp_point.y[tmp_index] - tp_private.ypre) > tp_info.offset))
            {
                pre_action = EV_TP_PRESS_MOVE;
            }
        }
        else if(pre_action == EV_TP_PRESS_MOVE)
        {
            /* 前面3次连续相等，移动过程会出现hold，这个阈值尽量小，比move门限要小 */  
            if((TP_ABS(tp_point.x[tmp_index] - tp_private.xpre) < 2) 
                            && (TP_ABS(tp_point.y[tmp_index] - tp_private.ypre) < 2))
            {     
                if( (TP_ABS(tp_point.x[tmp_index-2] - tp_private.xpre) < 2)
                            && (TP_ABS(tp_point.y[tmp_index-2] - tp_private.ypre) < 2)) 
                {
                    pre_action = EV_TP_PRESS_HOLD;   
                }
            }
        }
        
        tp_private.xpre = tp_point.x[tmp_index];/* 记录xy坐标消息 */
        tp_private.ypre = tp_point.y[tmp_index];    
                
        *msg_send_start += once_count;/* 调整下一次的发送点 */ 

        drv_tp_msg.msg_type = pre_action;
        tp_send_msg(touchpanel_drv.tp_input_dev, &drv_tp_msg);
        
        ret = EPDK_OK;
    }

    return ret;
}

static __s32 touchpanel_dealdata_fast(__s16 xpoint, __s16 ypoint, __u32 *msg_send_start, __u32 once_count)
{
    __u32 tmp_index;
    __s32 ret = EPDK_FAIL;

    /* 计算屏幕对应坐标点 */
    linear_read(tp_private.calibrate_para, xpoint, ypoint, &(tp_point.x[acount]), &(tp_point.y[acount]));
    
    ++acount;
    ++data_index;
    acount &= TP_DATA_BUFFER_MASK; 

    /* 向上层发送消息 */
    if(data_index == TP_START_POINT)     
    {   
        /* 记录第一个xy坐标消息 */
        tp_private.xpre = drv_tp_msg.xpoint = tp_point.x[0];
        tp_private.ypre = drv_tp_msg.ypoint = tp_point.y[0];        
        drv_tp_msg.msg_type = EV_TP_PRESS_START;       
        drv_tp_msg.speed_dir = 0;
        drv_tp_msg.speed_val = 0;   
        tp_send_msg(touchpanel_drv.tp_input_dev, &drv_tp_msg); 
        
        xy_first_point[0] = tp_point.x[0];
        xy_first_point[1] = tp_point.y[0];
        
        *msg_send_start = once_count + TP_START_POINT;  /* 调整下一次的发送点 */                    
        ret = EPDK_OK;
    }
    else if(data_index >= *msg_send_start)             
    {
        tmp_index = (acount + TP_DATA_BUFFER_SIZE - TP_START_POINT)&(TP_DATA_BUFFER_MASK);       
        drv_tp_msg.xpoint = tp_point.x[tmp_index];
        drv_tp_msg.ypoint = tp_point.y[tmp_index]; 
     //   eLIBs_printf("data_index =%d, acount =%d, tmp_index = %d\n",data_index,acount,tmp_index);
        if(pre_action != EV_TP_PRESS_MOVE)
        {
            /* x,y超过给定的阈值认为是move动作 */
            if((TP_ABS(tp_point.x[tmp_index] - tp_private.xpre) > tp_info.offset) || (TP_ABS(tp_point.y[tmp_index] - tp_private.ypre) > tp_info.offset))
            {
                pre_action = EV_TP_PRESS_MOVE;
            }
        }
        else if(pre_action == EV_TP_PRESS_MOVE)
        {
            /* 前面3次连续相等，移动过程会出现hold，这个阈值尽量小，比move门限要小 */  
            if((TP_ABS(tp_point.x[tmp_index] - tp_private.xpre) < 2) 
                            && (TP_ABS(tp_point.y[tmp_index] - tp_private.ypre) < 2))
            {     
                if( (TP_ABS(tp_point.x[tmp_index-2] - tp_private.xpre) < 2)
                            && (TP_ABS(tp_point.y[tmp_index-2] - tp_private.ypre) < 2)) 
                {
                    pre_action = EV_TP_PRESS_HOLD;   
                }
            }
        }
        
        tp_private.xpre = tp_point.x[tmp_index];/* 记录xy坐标消息 */
        tp_private.ypre = tp_point.y[tmp_index];    
                
        *msg_send_start += once_count;/* 调整下一次的发送点 */ 

        drv_tp_msg.msg_type = pre_action;
        tp_send_msg(touchpanel_drv.tp_input_dev, &drv_tp_msg);
        
        ret = EPDK_OK;
    }

    return ret;
}
/*
****************************************************************************************************
*
*             tp_catch_data_normal
*
*  Description:   普通模式下的数据处理函数
*
*  Parameters:
*
*  Return value:
*       EPDK_OK
*       EPDK_FAIL
****************************************************************************************************
*/
void  tp_catch_data_normal(void)
{
    __u32    keydown_valid, j;
    __s32    ret;
    __u32    msg_send_start;
    ts_sample_t   ts_sample[4], ts_out;
    __u32 discard = 0;

	acount         = 0;
	data_index     = 0;
	msg_send_start = 100;
	keydown_valid  = 0; /* 按键是否有效的定义, 0：没有按键按下, 1：有按键按下，但没有松开 */
	
	pre_action = EV_TP_PRESS_HOLD;
	while(tp_flag)  /* 当tp存活时，这是为了避免在移动触摸的时候可能出现的触摸压力不足导致误判为松开 */
	{
	    BSP_TP_EnableInt(TP_DATA_IRQ);                
		BSP_TP_ClearFifo();
	    tp_flag --;
	    //fecth sample data
        if(EPDK_OK == touchpanel_get_data())   
        {
            tp_flag ++;
            
            discard++;
            if(discard > TP_FIRST_DELAY_FILTER)
            {            
                for(j = 0; j < TP_ONE_TIME; j++)            
                {
                    ts_sample[j].x = tp_private.crt_x[j];
                    ts_sample[j].y = tp_private.crt_y[j];      
                }        
               // input: 4 points; output: 1 point 
                tp_filter(ts_sample, &ts_out);
                ret = touchpanel_dealdata(ts_out.x, ts_out.y, &msg_send_start, tp_info.pertime);
                if(!keydown_valid)
                {
                    keydown_valid = (ret == EPDK_OK);
                }           
            }// discard first sample point
        }
        /* 延时，释放时间给其它任务运行,做快速键盘输入和手写时无延时,要去掉 */
        esKRNL_TimeDly(2);
    }
    
    if(keydown_valid)
    {
        __u32 gesture = 0;
        __u32 speed   = 0;         
                                                 
        gesture = tp_gesture_recognize(tp_point.x, tp_point.y, data_index, xy_first_point);/* direction */
        speed   = tp_flick_speed(tp_point.x, tp_point.y, data_index, gesture); /* speed */                                     

        drv_tp_msg.msg_type  = EV_TP_ACTION_NULL;/* 抬起 */
        drv_tp_msg.xpoint = tp_point.x[(data_index-1)&TP_DATA_BUFFER_MASK];
        drv_tp_msg.ypoint = tp_point.y[(data_index-1)&TP_DATA_BUFFER_MASK];
        drv_tp_msg.speed_dir = gesture;
        drv_tp_msg.speed_val = speed;
        
        tp_send_msg(touchpanel_drv.tp_input_dev, &drv_tp_msg);
        
        //eLIBs_printf("normal:TP UP, num = %d,speed = %d,dir = %x\n\n", data_index, speed, gesture);
    }
 
}

/*
****************************************************************************************************
*
*             tp_catch_data_fast
*
*  Description:   快速模式下的数据处理函数
*
*
*  Parameters:
*
*
*  Return value:
*       EPDK_OK
*       EPDK_FAIL
****************************************************************************************************
*/
void  tp_catch_data_fast(void)
{
    __u32    keydown_valid, j;
    __s32    ret;
    __u32    msg_send_start;
    ts_sample_t   ts_sample[4], ts_out;
    __u32 discard = 0;

	acount         = 0;
	data_index     = 0;
	msg_send_start = 100;
	keydown_valid  = 0; /* 按键是否有效的定义, 0：没有按键按下, 1：有按键按下，但没有松开 */
	
	pre_action = EV_TP_PRESS_HOLD;
	while(tp_flag)  /* 当tp存活时，这是为了避免在移动触摸的时候可能出现的触摸压力不足导致误判为松开 */
	{
	    BSP_TP_EnableInt(TP_DATA_IRQ);                
	    tp_flag --;
	    //fecth sample data
        if(EPDK_OK == touchpanel_get_data())   
        {
            tp_flag ++;

            discard++;
            if(discard > TP_FIRST_DELAY_FILTER-1)
            {            
                for(j = 0; j < TP_ONE_TIME; j++)            
                {
                    ts_sample[j].x = tp_private.crt_x[j];
                    ts_sample[j].y = tp_private.crt_y[j];      
                }        
               // input: 4 points; output: 1 point 
                tp_filter(ts_sample, &ts_out);
                ret = touchpanel_dealdata_fast(ts_out.x, ts_out.y, &msg_send_start, 4);
                if(!keydown_valid)
                {
                    keydown_valid = (ret == EPDK_OK);
                }    
            }
        }
        /* 延时，释放时间给其它任务运行,做快速键盘输入和手写时无延时,要去掉 */
       // esKRNL_TimeDly(1);
    }
    
    if(keydown_valid)
    {                                  
        drv_tp_msg.msg_type  = EV_TP_ACTION_NULL;/* 抬起 */
        drv_tp_msg.xpoint = tp_point.x[(data_index-1)&TP_DATA_BUFFER_MASK];
        drv_tp_msg.ypoint = tp_point.y[(data_index-1)&TP_DATA_BUFFER_MASK];
        drv_tp_msg.speed_dir = 0;
        drv_tp_msg.speed_val = 0;
        
        tp_send_msg(touchpanel_drv.tp_input_dev, &drv_tp_msg);
        
       // eLIBs_printf("\n fast:TP UP! num = %d,speed = %d,dir = %x\n\n", data_index, speed, gesture);
       // eLIBs_printf("fast:TP UP, num = %d\n\n", data_index);
    }

}


//为了简化函数函数，创建函数指针
__bool tp_isr_task_normal(__s32 irq)
{
   	OS_SEM_DATA    pdata;
   	
    if(irq & TP_FTOUCH_PENDING)
    {
        tp_flag = 0x2;
        BSP_TP_ClearFifo();        
        esKRNL_SemAccept(tp_private.tp_sem_data);
        esKRNL_SemQuery(tp_private.tp_sem_main, &pdata);
    	if(!pdata.OSCnt)
    	{
    	    esKRNL_SemPost(tp_private.tp_sem_main);
    	}
    	return EPDK_TRUE;
    }
    
    if(irq & TP_FIFO_OV_PENDING)
    {
        __inf("fifo overflow\n");
        BSP_TP_ClearFifo(); 
    }   
    
    if(irq & TP_DATA_PENDING)
    {
        tp_private.crt_enable = 1;
        esKRNL_SemQuery(tp_private.tp_sem_data, &pdata);
    	if(!pdata.OSCnt)
    	{
    	    esKRNL_SemPost(tp_private.tp_sem_data);
    	}
    	return EPDK_TRUE;
    }  
    
    if(irq & TP_LTOUCH_PENDING)
    {
        tp_private.crt_enable = 1;
        esKRNL_SemQuery(tp_private.tp_sem_data, &pdata);
    	if(!pdata.OSCnt)
    	{
    	    esKRNL_SemPost(tp_private.tp_sem_data);
    	}
    	return EPDK_TRUE;
    }    
    
    return EPDK_FALSE;
}


//为了简化函数函数，创建函数指针
__bool tp_isr_task_calibrate(__s32 irq)
{
   	OS_SEM_DATA    pdata;

    if(irq & TP_FTOUCH_IRQ)
    {
        tp_flag = 0x0f;
		 BSP_TP_ClearFifo(); 
        esKRNL_SemAccept(tp_private.tp_sem_data);
        esKRNL_SemQuery(tp_private.tp_sem_calibrate, &pdata);
    	if(!pdata.OSCnt)
    	{
    	    esKRNL_SemPost(tp_private.tp_sem_calibrate);
    	}
		return EPDK_TRUE;
    }
	 if(irq & TP_FIFO_OV_PENDING)
    {
        __wrn("fifo overflow\n");
        BSP_TP_ClearFifo(); 
    }   
    if(irq & TP_LTOUCH_IRQ)
    {
        tp_flag = 0;
        tp_private.crt_enable = 1;
        esKRNL_SemQuery(tp_private.tp_sem_data, &pdata);
    	if(!pdata.OSCnt)
    	{
    	    esKRNL_SemPost(tp_private.tp_sem_data);
    	}
		return EPDK_TRUE;
    }
    if(irq & TP_DATA_IRQ)
    {
        tp_private.crt_enable = 1;
        esKRNL_SemQuery(tp_private.tp_sem_data, &pdata);
    	if(!pdata.OSCnt)
    	{
    	    esKRNL_SemPost(tp_private.tp_sem_data);
    	}
		return EPDK_TRUE;
    }
    else
    {
        return EPDK_FALSE;
    }

    return EPDK_TRUE;
}

static __bool touchpanel_isr_task(void *arg)
{
    __u32 pending;
    /* 获取中断类型，并且清掉pending */
    BSP_TP_DisableInt(TP_DATA_IRQ);
    pending = BSP_TP_QueryIntPending();
    BSP_TP_ClearIntPending(pending);
    
    return  tp_isr_task_p(pending);
}

void touchpanel_calibrate_task(void *p_arg)
{
    __u8     err;
    __s32    i, j, ret, index;
    __s16    tmpx[128], tmpy[128];
    ts_sample_t   ts_sample0, ts_sample_out;
    OS_SEM_DATA    pdata;

    index = 0;
    while(1)
    {
        //__wrn("Thread run here\n");
        esKRNL_SemPend(tp_private.tp_sem_calibrate, 0, &err);
    	if(esKRNL_TDelReq(OS_PRIO_SELF) == OS_TASK_DEL_REQ)
    	{
	   		esKRNL_TDel(OS_PRIO_SELF);
    	}
    	i = 0;
    	index = 0;
    	while(tp_flag)      //当tp存活时，这是为了避免在移动触摸的时候可能出现的触摸压力不足导致误判为松开
    	{
    		BSP_TP_EnableInt(TP_DATA_IRQ);
 			BSP_TP_ClearFifo();
            if(tp_private.tp_calibrate_enable == 1)
            {
                esKRNL_TimeDly(2);
            }
            else
            {
                if(touchpanel_get_data() == EPDK_OK)    //开始取tp数据
                {                    
                    for(j=0;j<2;j++)
                    {
                        ts_sample0.x = tp_private.crt_x[j];
                        ts_sample0.y = tp_private.crt_y[j];
                        ts_sample0.index  = index;
                        ts_sample0.pressure = 1;
                        ret = ts_filter(&ts_sample0, &ts_sample_out);
                        if(ret != -1)
                        {
                            tmpy[i]   = ts_sample_out.y;
                            tmpx[i++] = ts_sample_out.x;
                            __wrn("%d %d %d %d\n", tmpx[i-1], tmpy[i-1], index, i);
                        }
                        index ++;
                    }
                }
                if(i >= 125)
                {
                    index = 0;
                    ts_sample0.x = 0;
                    ts_sample0.y = 0;
                    ts_sample0.index    = index;
                    ts_sample0.pressure = 0;
                    ts_filter(&ts_sample0, &ts_sample_out);
                    //开始计算出点
                    __wrn("index = %d\n",index);
                    tp_private.tp_calibrate_result = get_point(tmpx, tmpy, i-1, &tp_private.calibrate_x, &tp_private.calibrate_y);
                    __wrn("point x= %d, y = %d\n", tp_private.calibrate_x, tp_private.calibrate_y);
                    tp_private.tp_calibrate_enable = 1;
                    //////////////////////////////////////
                }
            }
        }
        if(index)
        {
            index = 0;
            ts_sample0.x = 0;
            ts_sample0.y = 0;
            ts_sample0.index    = index;
            ts_sample0.pressure = 0;
            ts_filter(&ts_sample0, &ts_sample_out);
            //开始计算出点
            __wrn("index = %d\n",index);
            tp_private.tp_calibrate_result = get_point(tmpx, tmpy, i-1, &tp_private.calibrate_x, &tp_private.calibrate_y);
            __wrn("point x= %d, y = %d\n", tp_private.calibrate_x, tp_private.calibrate_y);
            tp_private.tp_calibrate_enable = 1;
        }
        esKRNL_SemQuery(tp_private.tp_sem_adret, &pdata);
    	if(!pdata.OSCnt)
    	{
    	    esKRNL_SemPost(tp_private.tp_sem_adret);
    	}
    }
}

/*
****************************************************************************************************
*
*             touchpanel_main_task
*
*  Description:
*       touchpanel_main_task
*
*  Parameters:
*
*  Return value:
*       none
*
****************************************************************************************************
*/
static void  touchpanel_main_task(void *p_arg)
{

#ifndef SIM_PC_WIN

    __u8 err;

    while(1)
    {
        esKRNL_SemPend(tp_private.tp_sem_main, 0, &err);
        if(esKRNL_TDelReq(OS_PRIO_SELF) == OS_TASK_DEL_REQ)
        {
            //杀线程;
            esKRNL_TDel(OS_PRIO_SELF);
        }
        tp_catch_data();
    }

#else
    __u8     err, keydown_valid;
    __s32    ret;
    ts_sample s;
    tslib_dejitter  djt;
    tslib_datalib_t datalib;
    __u32    msg_send_start;
	__ev_tp_msg_t* pTpMsg;
	int ns = 0;
	PC_InitilizeTpEvent();
    while(1)
    {
        //__wrn("Thread run here\n");
		if(esKRNL_TDelReq(OS_PRIO_SELF) == OS_TASK_DEL_REQ)
		{
			break;
			//杀线程;
		}
		esKRNL_TimeDly(3);
		if(PC_WaitForTpEvent(&drv_tp_msg) == 0)
			continue;
		esKRNL_CallBack(touchpanel_drv.tp_dev.cb, (void *)&drv_tp_msg);
	}
#endif
}

void tp_set_onepoint_mode(void)
{
    tp_samp_level  = TP_SAMP_LEVEL1;
    tp_sensy_level = TP_SENSTIVITY_L13;
    tp_fifo_levle  = TP_FIFO_LEVEL08;
    //硬件初始化,默认为单点模式
    BSP_TP_Init(tp_samp_level, tp_fifo_levle, tp_sensy_level);
    tp_catch_data = tp_catch_data_normal;//默认
}

void tp_set_dualpoint_mode(void)
{
    tp_samp_level  = TP_SAMP_LEVEL1;
    tp_sensy_level = TP_SENSTIVITY_L13;
    tp_fifo_levle  = TP_FIFO_LEVEL16;
    //硬件初始化,默认为单点模式
    BSP_TP_Init(tp_samp_level, tp_fifo_levle, tp_sensy_level);
    BSP_TP_SetWorkMode(TP_DUAL_POINT_MODE);
    tp_catch_data = tp_dualpoint_catch_data;
}

/*
****************************************************************************************************
*
*             touchpanel_init
*
*  Description:
*       touchpanel_init
*
*  Parameters:
*
*  Return value:
*       none
*
****************************************************************************************************
*/

//#define TP_TWO_POINT

__s32 touchpanel_init(void)
{
    
    if(esCFG_GetKeyValue("tp_para", "if_reverse", (__s32 *)&sid, 1))
    {
        sid = 0;
    }
    //读取屏幕校准参数
    tp_getpara(tp_private.calibrate_para, sid);

#ifdef TP_TWO_POINT
    tp_set_dualpoint_mode();
#else
    tp_set_onepoint_mode();
#endif

    tp_info.pertime = TP_DEFAULT_MSG_PERTIME;  //间隔5次采样发送一个消息
    tp_info.offset  = TP_DEFAULT_OFFSET;       //x或者y方向偏差超过7个像素认为是一个move动作

    tp_isr_task_p = tp_isr_task_normal; // 校正处理 or 触摸消息处理
    
    tp_private.tp_sem_main  = esKRNL_SemCreate(0);
    tp_private.tp_sem_data  = esKRNL_SemCreate(0);
    tp_private.main_tid = esKRNL_TCreate(touchpanel_main_task, 0, 0x800, KRNL_priolevel1);
    
    esINT_InsISR(INTC_IRQNO_TP, touchpanel_isr_task, 0);
    esINT_EnableINT(INTC_IRQNO_TP);
    
    //打开down和up中断
    BSP_TP_EnableInt(TP_LTOUCH_IRQ | TP_FTOUCH_IRQ);

    __wrn("tp init finish\n");
    return EPDK_OK;
}

/*
****************************************************************************************************
*
*             touchpanel_exit
*
*  Description:
*       touchpanel_exit
*
*  Parameters:
*
*  Return value:
*       none
*
****************************************************************************************************
*/
__s32 touchpanel_exit(void)
{
    __u8  err;

    if(tp_private.main_tid)
    {
        esKRNL_SemPost(tp_private.tp_sem_main);
        esKRNL_TDel(tp_private.main_tid);
        esKRNL_TimeDly(4);
    }

    BSP_TP_Exit();

    esKRNL_SemDel(tp_private.tp_sem_main, OS_DEL_ALWAYS, &err);
    esKRNL_SemDel(tp_private.tp_sem_data, OS_DEL_ALWAYS, &err);

    __wrn("tp exit\n");

    return EPDK_OK;
}


/*  
*   通过最后的样本点做方向判断，
*   xy_fp表示按下的第一个采样坐标点[0]表示x坐标，[1]表示y坐标，以第一个坐标点参考做垂直或者水平方向判断。
*   
*/
#define TP_FAST_FLICK_PIXEL  (12)
#define TP_SLOW_FLICK_PIXEL  (15) 
static __s32 tp_gesture_recognize(int *data_x, int *data_y, int count,int *xy_fp)
{
	int i;
	int delta;
	int max_x;
	int min_x;
	int max_y;
	int min_y;    
    // maybe fastest flick
	if(count < 3)
	{  
        return 0;//no direction,one point
	}
    // 1.fast flick
    if(count < 7)
	{
        max_x = xy_fp[0];
        min_x = xy_fp[0];
        max_y = xy_fp[1];
        min_y = xy_fp[1];
        
        for(i = 0; i < count; i++)
        {
            max_x = MAX(max_x, data_x[i]);
            min_x = MIN(min_x, data_x[i]);
            max_y = MAX(max_y, data_y[i]);
            min_y = MIN(min_y, data_y[i]);
        }
        //fast flick
        if((max_x-min_x)>(max_y-min_y))/* horizontal */
        {
            if(count > 2)
            {
                delta = data_x[count-1] - data_x[count-3];/* 倒数3个坐标点 */
            }
            else
            {
                delta = data_x[count-1] - data_x[count-2];/* 倒数2个坐标点 */
            }
            /*  */
            if(ABS(delta)>TP_FAST_FLICK_PIXEL)
            {
                return (delta > 0) ? RIGHTWARD : LEFTWARD;
            }
            else
            {
                return 0;
            }
        }
        else if((max_x-min_x)<(max_y-min_y))/* vertical */
        {
            if(count > 2)
            {
                delta = data_y[count-1] - data_y[count-3];/* 倒数2个坐标点 */
            }
            else
            {
                delta = data_y[count-1] - data_y[count-2];/* 倒数2个坐标点 */
            }
        
            if(ABS(delta)>TP_FAST_FLICK_PIXEL)
            {
                return (delta > 0) ? DOWNWARD : UPWARD;
            }
            else
            {
                return 0;
            }
        }
        else
        {
            return 0;
        }                
	}
	
    /* equal or more than 7 sample data */
    max_x = xy_fp[0];
    min_x = xy_fp[0];
    max_y = xy_fp[1];
    min_y = xy_fp[1];

	if(count < 11)
	{	
    	for(i = count - 7; i < count; i++)
    	{
    		max_x = MAX(max_x,data_x[i]);
    		min_x = MIN(min_x,data_x[i]);
    		max_y = MAX(max_y,data_y[i]);
    		min_y = MIN(min_y,data_y[i]);
    	}
	}
	else
	{
	    __u32 index = 0;
        for(i = count - 11; i < count; i++)
        {   
            index = i&TP_DATA_BUFFER_MASK;         
            max_x = MAX(max_x,data_x[index]);
            min_x = MIN(min_x,data_x[index]);
            max_y = MAX(max_y,data_y[index]);
            min_y = MIN(min_y,data_y[index]);
        }
	}
    
	if((max_x-min_x)>(max_y-min_y))/* horizontal */
	{
	    __u32 last_1 = (count-1)&TP_DATA_BUFFER_MASK;
	    __u32 last_2 = (count-2)&TP_DATA_BUFFER_MASK;
	    __u32 last_6 = (count-6)&TP_DATA_BUFFER_MASK;
	    __u32 last_7 = (count-7)&TP_DATA_BUFFER_MASK; 
	    
	    __s32 delta0 = (data_x[last_2] + data_x[last_1]);/* 倒数2个坐标点 */
		__s32 delta1 = (data_x[last_7] + data_x[last_6]);/*  */
		if(TP_ABS(delta0-delta1)>TP_SLOW_FLICK_PIXEL)
		{
    		return ABS(delta0)>ABS(delta1) ? RIGHTWARD : LEFTWARD;
    	}
    	else
    	{
            return 0;
    	}
	}
	else if((max_x-min_x)<(max_y-min_y))/* vertical */
	{
	    __u32 last_1 = (count-1)&TP_DATA_BUFFER_MASK;
	    __u32 last_2 = (count-2)&TP_DATA_BUFFER_MASK;
	    __u32 last_6 = (count-6)&TP_DATA_BUFFER_MASK;
	    __u32 last_7 = (count-7)&TP_DATA_BUFFER_MASK;	
    
	    __s32 delta0 = (data_y[last_2] + data_y[last_1]);/* 倒数3个坐标点 */
		__s32 delta1 = (data_y[last_7] + data_y[last_6]);/*  */

		if(TP_ABS(delta0-delta1)>TP_SLOW_FLICK_PIXEL)
		{
    		return ABS(delta0)>ABS(delta1) ? DOWNWARD : UPWARD;
		}
		else
		{
            return 0;
		}
	}
	else
	{
        return 0;
	}
	
}

/*  
*  xy坐标buffer的有效数据为大小为count,
*  xy坐标的最后一组采样数据的索引为count-1，
*  dir表示运动的方向；
*/
static __u32 tp_flick_speed(int *data_x, int *data_y, int count, int dir)
{        
        __s32 delta_x,delta_y;
        __u32 speed = 0;
        __u32 flick = 0;
        
        /* 计算惯性力,利用最后2点 */
        if(count < 2)
        { /* 一个点内做速度识别 */
    	    __u32 j;
    	    ts_sample_t in4[4] = {0};
            for(j = 0; j < TP_ONE_TIME; j++)            
            {                      
               in4[j].x  = tp_private.crt_x[j];
               in4[j].y  = tp_private.crt_y[j];      
            }
            tp_fp_sort(in4);
            linear_read(tp_private.calibrate_para, in4[2].x, in4[2].y, (int *)&(in4[2].x) , (int *)&(in4[2].y));
            linear_read(tp_private.calibrate_para, in4[1].x, in4[1].y, (int *)&(in4[1].x) , (int *)&(in4[1].y));  
            delta_x = in4[2].x - in4[1].x;
            delta_y = in4[2].y - in4[1].y;
            
            if((delta_x > 25) && (delta_y > 25))
            {
                return 0;// 散点
            }            
            
            if(delta_x > delta_y)/* horizontal */
            {               
                if(delta_x > 30)
                {
                    speed = 2;
                }
                else
                {
                    speed = 0;
                }
            }
            else
            {
                if(delta_y > 30)
                {
                    speed = 10;
                }
                else
                {
                    speed = 0;
                }
            }
            return speed;
            
        }
        else if(count < 3)
        {
            // 1. fast flick,sample data less than three                                      
            delta_x = TP_ABS(data_x[count-1] - data_x[count-2]);
            delta_y = TP_ABS(data_y[count-1] - data_y[count-2]);            
            flick = 1;
        }
        else if(count < 7)
        {
            // 2. fast flick,sample data less than eight. weight is heavy.             
            delta_x = TP_ABS(data_x[count-1] - data_x[count-3]);
            if(delta_x < TP_ABS(data_x[count-1] - data_x[count-2]))
            {
                delta_x = TP_ABS(data_x[count-1] - data_x[count-2]);
            }
            delta_y = TP_ABS(data_y[count-1] - data_y[count-3]); 
            if(delta_y < TP_ABS(data_y[count-1] - data_y[count-2]))
            {
                delta_y = TP_ABS(data_y[count-1] - data_y[count-2]);
            }
        }
        else
        {        
            __u32 last_1 = (count-1)&TP_DATA_BUFFER_MASK;
            __u32 last_2 = (count-2)&TP_DATA_BUFFER_MASK;    
            // 3. slow flick
            delta_x = TP_ABS(data_x[last_1] - data_x[last_2]);
            delta_y = TP_ABS(data_y[last_1] - data_y[last_2]);
        }
        
        if(dir == UPWARD || dir == DOWNWARD)// vertical 
        {       
            speed = delta_y;   
        }        
        else if(dir == RIGHTWARD || dir == LEFTWARD)// horizontical 
        {     
            speed = delta_x;    
        }
        else
        {
            if((delta_x > 25) && (delta_y > 25))
            {
                return 0;// 散点
            }  

            // can't judge direction, may be fast flick 
            if((delta_x > 30) || (delta_y > 30))
            {
                if(flick == 1)
                {
                    speed = 75; // judge as quick flick
                }
                else
                {   
                    speed = 0;
                }                
            }
            else
            {
                speed = 0;
            }            
        }

        // go out
        if(speed > 150)
        {
            speed = 150;
        }
        if(speed < 31)
        {
            speed = 0;// ignore < 6
        }
        
        return (speed/5);              
}


/*
**********************************************************************************
*  dual point process
***********************************************************************************
*/

#define iter1(N) \
    try = root + (1 << (N)); \
    if (n >= try << (N))   \
    {   n -= try << (N);   \
        root |= 2 << (N); \
    }
    
/* 开方处理 */
static __u32 tp_isqrt (__u32 n)
{
    __u32 root = 0, try;
    iter1 (15);    iter1 (14);    iter1 (13);    iter1 (12);
    iter1 (11);    iter1 (10);    iter1 ( 9);    iter1 ( 8);
    iter1 ( 7);    iter1 ( 6);    iter1 ( 5);    iter1 ( 4);
    iter1 ( 3);    iter1 ( 2);    iter1 ( 1);    iter1 ( 0);

#undef iter1
    
    return root >> 1;
}

/* 对差值滤波 */
static int tp_deltaxy_filter(__tp_delta_xy   *in_sample, __tp_delta_xy *out_sample)
{
    __u32 max_dx = 0,max_dy = 0;
    __u32 min_dx = 0x7ff,min_dy = 0x7ff;
    __u32 sum_dx = 0,sum_dy = 0;
    __u32 i;

    for(i= 0; i< 4;i++)
    {
        if(min_dx > in_sample[i].dx)
            min_dx = in_sample[i].dx;

        if(min_dy > in_sample[i].dy)
            min_dy = in_sample[i].dy;
            
        if(max_dx < in_sample[i].dx)
            max_dx = in_sample[i].dx;

        if(max_dy < in_sample[i].dy)
            max_dy = in_sample[i].dy;

        sum_dx += in_sample[i].dx;
        sum_dy += in_sample[i].dy;
    }

    sum_dx = sum_dx - min_dx - max_dx;
    sum_dy = sum_dy - min_dy - max_dy;

    out_sample->dx = sum_dx>>1;
    out_sample->dy = sum_dy>>1;

    return 0;
}


/*  获取采样原始数据点，两点 */
static  __s32  touchpanel_dualpoint_get_data(void)
{
    __u8    err = 0;
    __u32   i   = 0;
    
    esKRNL_SemPend(tp_private.tp_sem_data, 4, &err);// 40ms
    if(err == OS_NO_ERR)
    {
        if(tp_private.crt_enable == 1)
        {
            if(sid)
            {
               for(i = 0; i< TP_GET_DATA_SIZE; i++)
               {
                   BSP_TP_GetData(&(tp_private.crt_y[i]), &(tp_private.crt_x[i]), 1);   
                   BSP_TP_GetData(&(tp_private.crt_dy[i]), NULL, 1);
                   BSP_TP_GetData(&(tp_private.crt_dx[i]), NULL, 1);
               }
            }
            else
            {
                for(i = 0; i< TP_GET_DATA_SIZE; i++)
                {
                    BSP_TP_GetData(&(tp_private.crt_x[i]), &(tp_private.crt_y[i]), 1);   
                    BSP_TP_GetData(&(tp_private.crt_dx[i]), NULL, 1);
                    BSP_TP_GetData(&(tp_private.crt_dy[i]), NULL, 1);                  
                }
            }
            BSP_TP_ClearFifo(); 
                                   
            tp_private.crt_enable = 0;
            return EPDK_OK;
        }
    }
    else
    {
        __inf("sem time out\n");   //超时，取消这次取数
        return EPDK_FAIL;
    }

    return EPDK_FAIL;
}

/* 两点模式下的单点处理 */
static __s32 tp_onepoint_deal(__u32 *msg_send_start, __u32 once_count)
{
    __u32 tmp_index;
    __s32 ret = EPDK_FAIL;

    /* 向上层发送消息 */
    if(data_index == TP_START_POINT)     
    {   
        /* 记录第一个xy坐标消息 */
        tp_private.xpre = drv_tp_msg.xpoint = tp_point.x[0];
        tp_private.ypre = drv_tp_msg.ypoint = tp_point.y[0];        
        drv_tp_msg.msg_type = EV_TP_PRESS_START;       
        drv_tp_msg.speed_dir = 0;
        drv_tp_msg.speed_val = 0;   
        tp_send_msg(touchpanel_drv.tp_input_dev, &drv_tp_msg); 
        
        xy_first_point[0] = tp_point.x[0];
        xy_first_point[1] = tp_point.y[0];
        
        *msg_send_start = once_count + TP_START_POINT;  /* 调整下一次的发送点 */                    
        ret = EPDK_OK;

        send_first = 1;/* 已经发送了第一点，在两点里面避免发送 */
    }
    else if(data_index >= *msg_send_start)             
    {
        tmp_index = (acount + TP_DATA_BUFFER_SIZE - TP_START_POINT)&(TP_DATA_BUFFER_MASK);       
        drv_tp_msg.xpoint = tp_point.x[tmp_index];
        drv_tp_msg.ypoint = tp_point.y[tmp_index]; 
       // eLIBs_printf("one ponit: data_index =%d, acount =%d, tmp_index = %d\n",data_index,acount,tmp_index);
        if(pre_action != EV_TP_PRESS_MOVE)
        {
            /* x,y超过给定的阈值认为是move动作 */
            if((TP_ABS(tp_point.x[tmp_index] - tp_private.xpre) > tp_info.offset) || (TP_ABS(tp_point.y[tmp_index] - tp_private.ypre) > tp_info.offset))
            {
                pre_action = EV_TP_PRESS_MOVE;
            }
        }
        else if(pre_action == EV_TP_PRESS_MOVE)
        {
            /* 前面3次连续相等，移动过程会出现hold，这个阈值尽量小，比move门限要小 */  
            if((TP_ABS(tp_point.x[tmp_index] - tp_private.xpre) < 2) 
                            && (TP_ABS(tp_point.y[tmp_index] - tp_private.ypre) < 2))
            {     
                if( (TP_ABS(tp_point.x[tmp_index-2] - tp_private.xpre) < 2)
                            && (TP_ABS(tp_point.y[tmp_index-2] - tp_private.ypre) < 2)) 
                {
                    pre_action = EV_TP_PRESS_HOLD;   
                }
            }
        }
        
        tp_private.xpre = tp_point.x[tmp_index];/* 记录xy坐标消息 */
        tp_private.ypre = tp_point.y[tmp_index];    
                
        *msg_send_start += once_count;/* 调整下一次的发送点 */ 

        drv_tp_msg.msg_type = pre_action;
        tp_send_msg(touchpanel_drv.tp_input_dev, &drv_tp_msg);
        
        ret = EPDK_OK;
    }

    return ret;
}

/* 两点模式下的两点处理 */
static __s32 tp_dualpoint_deal(__u32 *msg_send_start, __u32 once_count)
{
    __s32 ret = EPDK_FAIL;     
    __u32 tmp_index1 = (data_index -1)&TP_DATA_BUFFER_MASK;
    __u32 tmp_index2 = (data_index -2)&TP_DATA_BUFFER_MASK;

    if((tp_point.dist[tmp_index1] < 12) 
            || (tp_point.dx[tmp_index1] < 10) 
                    || (tp_point.dy[tmp_index1] < 10))
    {
        __inf("*dual point: distant < 12 pixels*\n");
        return ret;
    }    
    
    dual_cnt++;

    /* 认为是tp两点的开始 */
    if(dual_fp == 1)     
    {   
        xy_first_point[2] = tp_point.dx[tmp_index1];
        xy_first_point[3] = tp_point.dy[tmp_index1];   
        xy_first_point[4] = tp_point.dist[tmp_index1];
        dual_fp = 0;/* 识别两点开始的xy坐标 */
        /* 是否已经发送start */
        if(!send_first)
        {
            /* 记录第一个xy坐标消息 */
            tp_private.xpre = drv_tp_msg.xpoint = tp_point.x[tmp_index1];
            tp_private.ypre = drv_tp_msg.ypoint = tp_point.y[tmp_index1];        
            drv_tp_msg.msg_type = EV_TP_PRESS_START;       
            drv_tp_msg.speed_dir = 0;
            drv_tp_msg.speed_val = 0;   
            tp_send_msg(touchpanel_drv.tp_input_dev, &drv_tp_msg);    
            __inf("two points press start.\n");
            xy_first_point[0] = tp_point.x[tmp_index1];
            xy_first_point[1] = tp_point.y[tmp_index1];        
            
            send_first = 1;
        }        
    }
    else          
    {  
        /*  区分是pinch in还是pinch out动作，或者是pinch hold动作, 4个pixel之内认为是抖动  */           
        if((tp_point.dist[tmp_index1] > tp_point.dist[tmp_index2])
                && (TP_ABS(tp_point.dist[tmp_index1] - tp_point.dist[tmp_index2]) > 3) )
        {
            //increase,pinch out
            pinch_cnt++;
        }     
        else if((tp_point.dist[tmp_index1] < tp_point.dist[tmp_index2])
                    && (TP_ABS(tp_point.dist[tmp_index1] - tp_point.dist[tmp_index2]) > 3) )
        {
            //decrease,pinch in
            pinch_cnt--;
        } 
        /* x,y 坐标及距离4个pixel之内认为是pinch hold动作 */
        if((TP_ABS(tp_point.dist[tmp_index1] - tp_point.dist[tmp_index2]) < 4)
                    &&(TP_ABS(tp_point.x[tmp_index1] - tp_point.x[tmp_index2]) < 4)
                        &&(TP_ABS(tp_point.y[tmp_index1] - tp_point.y[tmp_index2]) < 4) )
        {
            // HOLD,effective only when send first pinch msg
            if(pinch_up)
            {
                hold_flag ++;
            }
            pinch_cnt = 0;          
        }
        else
        {
            hold_flag = 0;// 连续4次hold才认为是hold
        }
        
        /* pinch可能会hold住 */ 
        if( hold_flag > 4)
        {
            __inf("-3- pinch hold = %d \n", pinch_cnt);
            drv_tp_msg.xpoint = tp_point.x[tmp_index1];
            drv_tp_msg.ypoint = tp_point.y[tmp_index1]; 
            drv_tp_msg.speed_dir = 0;
            drv_tp_msg.speed_val = 0; 
            tp_private.xpre = drv_tp_msg.xpoint;/* 记录xy坐标消息 */
            tp_private.ypre = drv_tp_msg.ypoint;  
            drv_tp_msg.msg_type = EV_TP_PINCH_HOLD;   
            tp_send_msg(touchpanel_drv.tp_input_dev, &drv_tp_msg);            
            
            hold_flag = 0;
            goto _out;
        }

        if(dual_cnt > 4)
        {       
           /*
             *  统计数据的递增还是递减程度，最少N(N>=9)个点，如果
             *  递增的计数器为N1(N1>=5)则认为是放大动作，否则认为是缩小动作   
             */
            if(dual_cnt > 8) 
            {                  
                __u32 i = 0;
                __s32 first4 = 0;
                __s32 last4  = 0;
                __s32 zoom_index = 0;
                __s32 tmp_x = 0;
                __s32 tmp_y = 0;
                for(i = 0 ; i < 9; i++)
                { 
                    if(tp_point.dist[(data_index - 1 - i)&TP_DATA_BUFFER_MASK] > 12)
                    {                            
                        if(i < 4) // 累加前4点-0,1,2,3, 忽略4.
                        {
                            first4 += tp_point.dist[(data_index - 1 - i)&TP_DATA_BUFFER_MASK];
                        }
                        else if(i > 4)// 累加后4点-5,6,7,8
                        {
                            last4 += tp_point.dist[(data_index - 1 - i)&TP_DATA_BUFFER_MASK];
                        }

                        if(i < 8)
                        {
                            tmp_x += tp_point.x[(data_index - 1 - i)&TP_DATA_BUFFER_MASK];
                            tmp_y += tp_point.y[(data_index - 1 - i)&TP_DATA_BUFFER_MASK];
                        }
                        
                    }                        
                    __inf("i. dist = %d \n", tp_point.dist[(data_index - 1 - i)&TP_DATA_BUFFER_MASK]);
                    __inf("i. x = %d, y = %d\n", tp_point.x[(data_index - 1 - i)&TP_DATA_BUFFER_MASK], 
                                                    tp_point.y[(data_index - 1 - i)&TP_DATA_BUFFER_MASK]);
                }  
                
                zoom_index = TP_ABS(last4 - first4)>>2;  
                tmp_x >>= 3;
                tmp_y >>= 3;          
                __inf("zoom_index = %d, last4- first4 = %d - %d  = %d \n",zoom_index, last4,first4,(last4-first4));
                __inf("tmp_x = %d, tmp_y = %d \n",tmp_x,tmp_y);

                drv_tp_msg.xpoint    = tmp_x;
                drv_tp_msg.ypoint    = tmp_y; 
                drv_tp_msg.speed_dir = 0;
                drv_tp_msg.speed_val = zoom_index;  /* 跟速度值复用，放大缩小的比例系数，为pixel */
                tp_private.xpre      = drv_tp_msg.xpoint;/* 记录xy坐标消息 */
                tp_private.ypre      = drv_tp_msg.ypoint;                              
                                
                //忽略中间,0,1
                if(pinch_cnt < 0)
                {                                                                                 
                    __inf("-1-  pinch in  = %d, ZOOM IN  = %d \n", pinch_cnt, zoom_index);
                    drv_tp_msg.msg_type = EV_TP_PINCH_IN;   
                    tp_send_msg(touchpanel_drv.tp_input_dev, &drv_tp_msg);
                }
                else if(pinch_cnt > 1)// pinch out, 2,3,4,5 
                {
                    __inf("-2-  pinch out = %d, ZOOM OUT = %d \n", pinch_cnt, zoom_index);                   
                    drv_tp_msg.msg_type = EV_TP_PINCH_OUT;  
                    tp_send_msg(touchpanel_drv.tp_input_dev, &drv_tp_msg);
                }                                
                
                sd_change += 2;
                pinch_cnt = 0;
                dual_cnt  = 0;
                
                dual_up   = 0;
                pinch_up  = 1;
            }
            else /* 5,6,7,8 points */
            {
                //do nothing
                //eLIBs_printf("5,6,7,8 points,do at key up\n");
                dual_up = 1;
                bak_index = data_index;/* 保存做抬起时用 */
            }            
         }// end of if(dual_cnt > 4)         
     }    
     
_out:        
    ret = EPDK_OK;
    return ret;
}

/* 两点模式下的抬起处理,count为积累的两点点数 */
static __s32 tp_dualpoint_up(__u32 count, __tp_point_t *point)
{
    __s32 ret = EPDK_FAIL;
    __u32 i = 0;
    __u32 tmp_index1,tmp_index2;
    __s32 tmp_x = 0;
    __s32 tmp_y = 0;
    __s32 zoom_index = 0;

    if(count < 5)
    {
        return ret;
    }
    
    if((dual_up == 1) && (pinch_up == 0))
    {
        pinch_cnt = 0;
        for(i = count; i > 1; i--)
        {
            tmp_index1 = (bak_index - i)&TP_DATA_BUFFER_MASK;
            tmp_index2 = (bak_index - i + 1)&TP_DATA_BUFFER_MASK;
            if( tp_point.dist[tmp_index1] >  tp_point.dist[tmp_index2])
            {
                pinch_cnt--;
            }
            else
            {
                pinch_cnt++;
            }

            tmp_x += tp_point.x[(bak_index - i)&TP_DATA_BUFFER_MASK];
            tmp_y += tp_point.y[(bak_index - i)&TP_DATA_BUFFER_MASK];

            if(count >= 7)// 7,8
            {
                if(i < 5) // i = 2,3,4,okay
                {
                    zoom_index += tp_point.dist[(bak_index - i)&TP_DATA_BUFFER_MASK];
                }
                else if(i > count-3) // 7 point-7,6,5; 8 point-8,7,6
                {
                    zoom_index -= tp_point.dist[(bak_index - i)&TP_DATA_BUFFER_MASK];
                }
            }
            else if(count <= 6)
            {
                if(i < 4) // i = 2,3,okay
                {
                    zoom_index += tp_point.dist[(bak_index - i)&TP_DATA_BUFFER_MASK];
                }
                else if(i > count-2) // 5 point- 4,5; 6 point-5,6
                {
                    zoom_index -= tp_point.dist[(bak_index - i)&TP_DATA_BUFFER_MASK];
                }
            }            
            __inf("%d. dist = %d, x = %d, y = %d\n", i, tp_point.dist[(bak_index - i)&TP_DATA_BUFFER_MASK],
                                    tp_point.x[(bak_index - i)&TP_DATA_BUFFER_MASK], 
                                    tp_point.y[(bak_index - i)&TP_DATA_BUFFER_MASK]);            
        }
        zoom_index = TP_ABS(zoom_index);
        if(count >= 7)
        {
            zoom_index /= 3;
        }
        else
        {
            zoom_index >>=1;
        }
        tmp_x /= (count-1);
        tmp_y /= (count-1);
        __inf("zoom_index = %d, tmp_x = %d, tmp_y = %d \n",zoom_index,tmp_x,tmp_y);

        drv_tp_msg.xpoint = tmp_x;
        drv_tp_msg.ypoint = tmp_y; 
        drv_tp_msg.speed_dir = 0;
        drv_tp_msg.speed_val = zoom_index;  /* 跟速度值复用，放大缩小的比例系数，为pixel */
        tp_private.xpre = drv_tp_msg.xpoint;/* 记录xy坐标消息 */
        tp_private.ypre = drv_tp_msg.ypoint; 
        
        // 5 points
        if(count == 5)
        {            
            if(pinch_cnt > 1)
            {
                __inf("*up: 5. pinch out! %d \n", pinch_cnt);
                drv_tp_msg.msg_type = EV_TP_PINCH_OUT;   
                tp_send_msg(touchpanel_drv.tp_input_dev, &drv_tp_msg);                
            }
            else if(pinch_cnt < -1)
            {
                __inf("*up: 5. pinch in! %d \n", pinch_cnt);
                drv_tp_msg.msg_type = EV_TP_PINCH_IN;   
                tp_send_msg(touchpanel_drv.tp_input_dev, &drv_tp_msg);                    
            }
            
            ret = EPDK_OK;
            goto __out;
        }
        // 6 points
        if(count == 6)
        {          
            if(pinch_cnt > 1)
            {
                __inf("*up: 6. pinch out! %d \n", pinch_cnt);
                drv_tp_msg.msg_type = EV_TP_PINCH_OUT;   
                tp_send_msg(touchpanel_drv.tp_input_dev, &drv_tp_msg);                
            }
            else if(pinch_cnt < -1)
            {
                __inf("*up: 6. pinch in! %d \n", pinch_cnt);
                drv_tp_msg.msg_type = EV_TP_PINCH_IN;   
                tp_send_msg(touchpanel_drv.tp_input_dev, &drv_tp_msg);                
            }
            
            ret = EPDK_OK;
            goto __out;
        }
        // 7 points
        if(count == 7)
        {
            if(pinch_cnt > 1)
            {
                __inf("*up: 7. pinch out! %d \n", pinch_cnt);
                drv_tp_msg.msg_type = EV_TP_PINCH_OUT;   
                tp_send_msg(touchpanel_drv.tp_input_dev, &drv_tp_msg);                
            }
            else if(pinch_cnt < -1)
            {
                __inf("*up: 7. pinch in! %d \n", pinch_cnt);
                drv_tp_msg.msg_type = EV_TP_PINCH_IN;   
                tp_send_msg(touchpanel_drv.tp_input_dev, &drv_tp_msg);                
            }
            
            ret = EPDK_OK;
            goto __out;
        }
        // 8 points
        if(count == 8)
        {
            if(pinch_cnt > 2)
            {
                __inf("*up: 8. pinch out! %d \n", pinch_cnt);
                drv_tp_msg.msg_type = EV_TP_PINCH_OUT;   
                tp_send_msg(touchpanel_drv.tp_input_dev, &drv_tp_msg);                
            }
            else if(pinch_cnt < -2)
            {
                __inf("*up: 8. pinch in! %d \n", pinch_cnt);
                drv_tp_msg.msg_type = EV_TP_PINCH_IN;   
                tp_send_msg(touchpanel_drv.tp_input_dev, &drv_tp_msg);                
            }
            
            ret = EPDK_OK;
            goto __out;
        }
    }

__out:
    return ret;
}


/* 两点模式下的数据处理  */
static void  tp_dualpoint_catch_data(void)
{
    __u32    keydown_valid, j;
    __s32    ret;
    __u32    msg_send_start;
    ts_sample_t   ts_sample[4], ts_out;    
    __tp_delta_xy in_dxdy[4], out_dxdy;
    __u32 discard = 0;

	acount         = 0;
	data_index     = 0;	
	msg_send_start = 100;
	keydown_valid  = 0; /* 按键是否有效的定义, 0：没有按键按下, 1：有按键按下，但没有松开 */

	/* 两点识别使用,初始化 */
	sd_change  = 0;
    dual_first = 0;
    dual_fp    = 0;
    dual_cnt   = 0;
    pinch_cnt  = 0;
    pinch_out  = 0;
    pinch_up   = 0;
    hold_flag  = 0;
    send_first = 0;
	
	pre_action = EV_TP_PRESS_HOLD;
	while(tp_flag)  /* 当tp存活时，这是为了避免在移动触摸的时候可能出现的触摸压力不足导致误判为松开 */
	{
	    BSP_TP_EnableInt(TP_DATA_IRQ);                
	    tp_flag --;
	    //fecth sample data
        if(EPDK_OK == touchpanel_dualpoint_get_data())   
        {
          tp_flag ++;

          discard++;
          if(discard > 3)/* 过滤第1点 */
          {                                
            for(j = 0; j < TP_ONE_TIME; j++)            
            {
                ts_sample[j].x = tp_private.crt_x[j];
                ts_sample[j].y = tp_private.crt_y[j];  
                in_dxdy[j].dx  = tp_private.crt_dx[j];
                in_dxdy[j].dy  = tp_private.crt_dy[j];
            }        
           // filter--- input: 4 points; output: 1 point 
            tp_filter(ts_sample, &ts_out);
            tp_deltaxy_filter(in_dxdy, &out_dxdy);
            
            /* 计算屏幕对应坐标点 */
            linear_read(tp_private.calibrate_para, ts_out.x, ts_out.y, &(tp_point.x[acount]), &(tp_point.y[acount]));
            tp_point.dx[acount]   = out_dxdy.dx;
            tp_point.dy[acount]   = out_dxdy.dy;
            tp_point.dist[acount] = tp_isqrt((out_dxdy.dx *out_dxdy.dx + out_dxdy.dy *out_dxdy.dy)); 
            
            __inf("dx = %d, dy = %d, dist = %d \n",tp_point.dx[acount],tp_point.dy[acount],
                                                    tp_point.dist[acount]);

            /* 1点和2点的模式切换的回滞区，双阈值 */
            if((tp_point.dx[acount] < 10) || (tp_point.dy[acount] < 10))
            {           
                if(sd_change <= 4)//最大上限 12
                {
                   if(sd_change != 0)
                   {
                       sd_change--;
                   }
                }
                else if(sd_change > 4)
                {
                    sd_change = 4; 
                }
                /* 
                     *   pinch out动作采样的数据具有慢慢上升的特性
                     *   连续三个dx或dy出现大于10 
                     */
              /*                   
                    if(tp_point.dist[acount] >= 10)
                    {
                        pinch_out++;
                    }
                    else
                    {
                        pinch_out = 0;
                    }
                    if((pinch_out > 2) && (sd_change < 4))
                    {
                        sd_change = 5;
                    }
                */
                
            }
            else if((tp_point.dx[acount] >= 10) && (tp_point.dy[acount] >= 10))
            {
                sd_change++;
                if( (tp_point.dx[acount] >= 20) && (tp_point.dy[acount] >= 20) && (!dual_first) )
                {
                    sd_change  += 5;
                    dual_first  = 1; /* 只对第一个点有效 */
                    dual_fp     = 1;
                }
            }

            /* 识别两点或一点处理 */
            if(sd_change > 2)
            {
                dual_point = 1;/* 转入两点处理 */
            }
            else
            {
                dual_point = 0;/* 转入一点处理 */
            }
                        
            ++acount;
            ++data_index;
            acount &= TP_DATA_BUFFER_MASK; 

            if(dual_point == 0)
            {   /* 一点处理 */    
                ret = tp_onepoint_deal(&msg_send_start, 5);
                dual_cnt  = 0;
                pinch_cnt = 0;
                __inf("one, sd_change = %d \n", sd_change);
            }
            else
            {   /* 两点处理 */
                ret = tp_dualpoint_deal(&msg_send_start, 1);
                 __inf("two,sd_change = %d\n", sd_change);
            }  
            if(!keydown_valid)
            {
                keydown_valid = (ret == EPDK_OK);
            }  
          }
            
        }                
        /* 延时，释放时间给其它任务运行,做快速键盘输入和手写时无延时,要去掉 */
        esKRNL_TimeDly(1);      
    }
    /* 1点抬起处理，计算速度和方向 */
    if(keydown_valid && (dual_point == 0))
    {
        __u32 gesture = 0;
        __u32 speed   = 0;         
                                                 
        gesture = tp_gesture_recognize(tp_point.x, tp_point.y, data_index, xy_first_point);// direction 
        speed   = tp_flick_speed(tp_point.x, tp_point.y, data_index, gesture); // speed                                 

        drv_tp_msg.msg_type  = EV_TP_ACTION_NULL;// key up
        drv_tp_msg.xpoint = tp_point.x[(data_index-1)&TP_DATA_BUFFER_MASK];
        drv_tp_msg.ypoint = tp_point.y[(data_index-1)&TP_DATA_BUFFER_MASK];

        drv_tp_msg.speed_dir = gesture;
        drv_tp_msg.speed_val = speed;
        
        tp_send_msg(touchpanel_drv.tp_input_dev, &drv_tp_msg);        
        __inf("speed = %d, dir = %x \n\n\n", speed, gesture);
        __inf("one point key up \n\n\n ");
    }
    else if(keydown_valid && (dual_point == 1))
    {    
        tp_dualpoint_up(dual_cnt, &tp_point);        
        drv_tp_msg.msg_type  = EV_TP_ACTION_NULL;// key up
        drv_tp_msg.xpoint = tp_point.x[(data_index-1)&TP_DATA_BUFFER_MASK];
        drv_tp_msg.ypoint = tp_point.y[(data_index-1)&TP_DATA_BUFFER_MASK];
        
        drv_tp_msg.speed_dir = 0;
        drv_tp_msg.speed_val = 0;        
        tp_send_msg(touchpanel_drv.tp_input_dev, &drv_tp_msg);        
        __inf("dual point key up \n\n\n ");        
        dual_point = 0;
        //dual_fixed = 0;
    }    
}

