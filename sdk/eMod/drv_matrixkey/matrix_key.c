/*
*********************************************************************************************************
*                                                    MELIS
*                                    the Easy Portable/Player Develop Kits
*                                           Matrix Key Driver Module
*
*                                    (c) Copyright 2006-2010, All winners Co,Ld.
*                                             All Rights Reserved
*
* File    : matrix_key.c
* By      : james deng <csjamesdeng@gmail.com>
* Version : 1.0.0
* Date    : 2011-04-25
* Descript:
* Update  : date              author         ver       notes
*           2011-04-25        james deng     1.0.0     build the file.
*********************************************************************************************************
*/
 
#include "drv_matrix_key_i.h"
#include "bsp_rk.h"

//#define DENGYUMING
//#define			KEY_IR_EX	0x188
//#define			NOKEY		0xffff
//static u32		PrevKeyValue = NOKEY;
//static __hdle	ex_key_int=0;
//static ES_FILE  *iic_file;

//__u32  ir_power_flag = 0;
//__u8 check_mic_ad_count = 0;
//__u32  mic_level;

//static __u32 g_pw_off_support = 0;//为1则代表使用PA3口检测关机，和jtag口复用

//static __u32 input_row1 = 0;
//static __u32 input_row2 = 0;
//static __u32 input_row3 = 0;
//static __u32 x2_output = 0;
//static __u32 y1_output = 0;

__u8 adc_key_init_ok = 0;
__u8 key_time_count = 0;

__u8 adc_key_down = 0;
//__u8 ex_key_down = 0;
static __u32 key_type = 0;
static __u8 key_flag = 0;
//static __u32 pw_off = 0;

/* 扫描周期 */
static __s32 period;
/* 关机时间 */
static __s32 pw_off_time;
/* 按键按下延迟的时间，设为扫描周期的倍数，提高用户体验 */
static __s32 key_down_delay;
static __s32 volatile is_power_off = EPDK_FALSE;
static __krnl_stmr_t *timer = NULL;
static __u8 matrix_key_tid = 0;

//以下定义为了解决在组合按键检测情况下可能出现的按键down、up消息不配对的情况
static __u32 g_key_down_tbl[KEY_CNT] = {0};

void Matrixkey_ScanThread();//(void *p_arg)
__u32 adc_key_scan();

/********************************************************************************************************
* Function:    Request_GPIO
* Description: read routine
* Input：      downup 2-pull down 1-pull up,0-default
* Output：     
* Other：      
*********************************************************************************************************/
/*
static __u32 Request_GPIO(const char *ioname,int downup)
{
	//申请input_row1 
	__u32			 GPIO;
	__s32            ret;
    user_gpio_set_t  gpio_set[1];

    eLIBs_memset(gpio_set, 0, sizeof(user_gpio_set_t));
    ret = esCFG_GetKeyValue("matrixkey_para", (char *)ioname, (int *)gpio_set, sizeof(user_gpio_set_t)/4);
    if (!ret)
    {
        GPIO = esPINS_PinGrpReq(gpio_set, 1);
        if (!GPIO)
        {
            __wrn("request %s pin failed\n",ioname);
            return 0;
        }
    }
    else
    {
        __wrn("%s fetch para from script failed\n",ioname);
        return 0;
    }
	if(downup == 2)
	{
		ret = esPINS_SetPinPull(GPIO, PIN_PULL_DOWN, NULL);
		if (ret)
		{
			__wrn("pull %s failed\n",ioname);
			return 0;
		}
	}
	else if(downup == 1)
	{		
		ret = esPINS_SetPinPull(GPIO, PIN_PULL_UP, NULL);
		if (ret)
		{
			__wrn("pull %s failed\n",ioname);
			return 0;
		}
	}
	return GPIO;
}
*/
/********************************************************************************************************
* Function:    matrix_key_down
* Description: matrix key down
* Input：      
* Output：     
* Other：      
*********************************************************************************************************/
static void matrix_key_down(__u32 key_value)
{
    __key_msg_t msg;
    
    msg.key_value = key_value;
    msg.flag = 1;
    
	//eLIBs_printf("&&&&&&&&&&& KEY DOWN &&&&&&&&&&\n");
    dev_matrix_key_ioctrl(0, DRV_KEY_CMD_PUTKEY, 0, &msg);

    g_key_down_tbl[key_value]++;
}

/********************************************************************************************************
* Function:    matrix_key_up
* Description: matrix key up
* Input：      
* Output：     
* Other：      
*********************************************************************************************************/
static void matrix_key_up(__u32 key_value)
{
    __key_msg_t msg;

    if(g_key_down_tbl[key_value] > 0)
    {
        g_key_down_tbl[key_value]--;
    }
    else
    {
        return ;
    }
    
	//eLIBs_printf("&&&&&&&&&&& KEY UP &&&&&&&&&&\n");
	
    msg.key_value = key_value;
    msg.flag = 0;
    
    dev_matrix_key_ioctrl(0, DRV_KEY_CMD_PUTKEY, 0, &msg);
}

/********************************************************************************************************
* Function:    matrix_key_read
* Description: read routine
* Input：      
* Output：     
* Other：      
*********************************************************************************************************/
static __u32 matrix_key_read()
{
	return 0;
}

static __s32 get_adc_valume(void)
{
    #define AD_DATA_NUM 8
    __u32 ret;
    __s32 data[AD_DATA_NUM];
    __s32 data_out[AD_DATA_NUM];
    __s32 average;
    __s32 i;
    __s32 cnt;
    __s32 valid_num;
    
    //RK_SelectChannel(RK_CHANNEL_Y1);
    //RK_ClearFifo();
    
    // 读取数据
    cnt = 0;
    while(1)
    {      
        ret = RK_QueryIntPending();
        if(ret & RK_DATA_PENDING)
        {
            RK_GetData(data, sizeof(data)/sizeof(data[0]));
            RK_ClearIntPending(ret);
            RK_ClearFifo();     
            break;
        }
        if(cnt++ > 2)
        {
            RK_ClearIntPending(ret);
            RK_ClearFifo();     
            break;
        }
        esKRNL_TimeDly(2);
    }

    if(!(ret & RK_DATA_PENDING))
    {
       return 0x7ff;//直接返回最大值，默认为没有。
    }

    //C500采样精度比C100多1bit，所以除以2
    {
        for(i = 0 ; i < sizeof(data)/sizeof(data[0]) ; i++)
        {
            data[i] /= 2;
        }  
    }

    //过滤不合法值
	{
        //eLIBs_printf("\n111111111111\n ");
    
        valid_num = 0;
        for(i = 0 ; i < sizeof(data)/sizeof(data[0]) ; i++)
        {
            //eLIBs_printf("%d, ", data[i]);
            
            if(data[i] < 0x7ff)
            {
                data[valid_num++]  = data[i];
            }
        }
        
        //eLIBs_printf("\n222222222222\n ");
    }

    //过滤后如果没有合法值，直接返回7ff认为没有采样到合法值
    if(valid_num <= 0)
    {
		//eLIBs_printf("%s,%d>>>HERE<<<\n",__FILE__,__LINE__);
        return 0x7ff;
    }

    //滤波
    valid_num = data_filter(data,data_out, valid_num);

    //取平均
    average = 0;
    for(i = 0 ; i < valid_num ; i++)
    {
        average += data_out[i];
       // __msg("data[i]=%d \n", data[i]);
    }

    average /= valid_num;

    return average;    
}

__s32 data_filter(__s32 *input, __s32  *output ,int arr_len)
{
    __s32 tmp, i, j, half, rec, k = 0;
    __s32 *data;
    data = input;
    i = arr_len;
    for (i = 0; i < arr_len - 1; i++)
    {
        for (j = 0; j < arr_len - i - 1; j++)
        {
            if (data[j] > data[j + 1])
            {
                tmp = data[j];
                data[j] = data[j + 1];
                data[j + 1] = tmp;
            }
        }
    }
    half = arr_len / 2;
    for (i = 0; i < arr_len; i++)
    {
        if (data[half] > data[i])
        {
            rec = data[half] - data[i];
        }
        else
        {
            rec = data[i] - data[half];
        }
        if (rec < 30)
        {
            output[k] = data[i];
            k++;
        }

    }
    return k;
}

static __u32 adc_key_scan_Y1()
{
	__s32 adc_valume;
	__u32 key = 0;
	
	adc_valume = get_adc_valume();
	//eLIBs_printf("&&&&&&&&&&&&&& adc_valume_Y1 = %d &&&&&&&&&&&&&\n",adc_valume);

	if(adc_valume < 1700)//1700-->2.8v
	{
		//esKRNL_TimeDly(1);
		//adc_valume = get_adc_valume();
		//eLIBs_printf("&&&&&&&&&&&&&& adc_valume_Y1 = %d &&&&&&&&&&&&&\n",adc_valume);
		if(adc_valume < 1700)
		{
			if(adc_valume >= 0 && adc_valume <= 60)//2
			{
				__inf("key is KPAD_NUM1\r\n");
				key = KPAD_NUM1;
			}	
			else if(adc_valume>= 110 && adc_valume < 140)//176
			{
				__inf("key is KPAD_NUM1\r\n");
				key = KPAD_NUM2;
			}
			else if(adc_valume >= 220 && adc_valume < 250)//335
			{
				__inf("key is KPAD_NUM2\r\n");
				key = KPAD_NUM3;
			}	
			else if(adc_valume >= 340 && adc_valume < 370)
			{
				__inf("key is KPAD_NUM4\r\n");
				key = KPAD_NUM4;
			}	
			else if(adc_valume >= 440 && adc_valume < 480)
			{
				__inf("key is KPAD_NUM5\r\n");
				key = KPAD_NUM5;
			}	
			else if(adc_valume >= 550 && adc_valume < 590)
			{
				__inf("key is KPAD_NUM6\r\n");
				key = KPAD_NUM6;
			}	
			else if(adc_valume >= 660 && adc_valume < 700)
			{
				__inf("key is KPAD_NUM7\r\n");
				key = KPAD_NUM7;
			}	
			else if(adc_valume>= 770 && adc_valume < 810)//335
			{
				__inf("key is KPAD_NUM8\r\n");
				key = KPAD_NUM8;
			}
			else if(adc_valume >= 870 && adc_valume < 910)
			{
				__inf("key is KPAD_NUM9\r\n");
				key = KPAD_NUM9;
			}	
			else if(adc_valume >= 970 && adc_valume < 990)//335
			{
				__inf("key is KPAD_NUM0\r\n");
				key = KPAD_NUM0;
			}
			if(key)
			{
				adc_key_down = 1;
			}
		}
		//eLIBs_printf(">>>&&&&&&&&&&&&&& adc_valume_y1 = %d &&&&&&&&&&&&&\n",adc_valume);
	}
	
	return key;
}

#define CHIP_REG_VERSION_REG 0xf1c00024
 static __s32 MACC_GetChipVersion(void)
{
    __u32       tmpVal = 0;

    tmpVal = *((volatile unsigned int*)(CHIP_REG_VERSION_REG));     //ReadReg
    tmpVal |= 0x8000;
    //__log("MACC_GetChipVersion tmpVal = %08x \n",tmpVal);
    *((volatile unsigned int*)(CHIP_REG_VERSION_REG)) = tmpVal;     //WriteReg
    tmpVal = *((volatile unsigned int*)(CHIP_REG_VERSION_REG));     //ReadReg

    return (tmpVal>>16);
}

static __u32 adc_key_scan_X1()
{
	__s32 adc_valume;
	__u32 key = 0;
	
	adc_valume = get_adc_valume();
	//eLIBs_printf("&&&&&&&&&&&&&& adc_valume_x1 = %d &&&&&&&&&&&&&\n", adc_valume);

	if(adc_valume <= 1700)
	{
		//esKRNL_TimeDly(1);
		//adc_valume = get_adc_valume();
		
		//eLIBs_printf("&&&&&&&&&&&&&& adc_valume_x1 = %d &&&&&&&&&&&&&\n", adc_valume);
		if (MACC_GetChipVersion() == 0x663)
		{
    		if(adc_valume <= 1700)
    		{
    			if(adc_valume>= 110 && adc_valume < 160)//176
    			{
    				__inf("key is KPAD_VOICEUP\n");
    				key	= KPAD_LEFT;//KPAD_VOICEUP;
    			}
    			else if(adc_valume >= 230 && adc_valume < 280)//335
    			{
    				__inf("key is KPAD_VOICEDOWN\n");
    				key	= KPAD_RIGHT;//KPAD_VOICEDOWN;
    			}
    			else if(adc_valume >= 360 && adc_valume < 410)
    			{
    				__inf("key is KPAD_MENU\n");
    				key	= KPAD_MENU;
    			}
    			else if(adc_valume >= 480 && adc_valume < 530)
    			{
    				__inf("key is KPAD_HOME\n");
    				key	= KPAD_HOME;
    			}
    			else if(adc_valume >= 590 && adc_valume < 640)
    			{
    				__inf("key is KPAD_ENTER\n");
    				key	= KPAD_ENTER;
    			}
    			if(key)
    			{
    				adc_key_down = 1;
    			}
    		}
		}
		else
		{
            if(adc_valume <= 1600)
            {
                if(adc_valume>= 100 && adc_valume < 110)//176
                {
                    __inf("key is KPAD_VOICEUP\n");
                    key = KPAD_LEFT;//KPAD_VOICEUP;
                }
                else if(adc_valume >= 220 && adc_valume < 230)//335
                {
                    __inf("key is KPAD_VOICEDOWN\n");
                    key = KPAD_RIGHT;//KPAD_VOICEDOWN;
                }
                else if(adc_valume >= 335 && adc_valume < 355)
                {
                    __inf("key is KPAD_MENU\n");
                    key = KPAD_MENU;
                }
                else if(adc_valume >= 440 && adc_valume < 470)
                {
                    __inf("key is KPAD_HOME\n");
                    key = KPAD_HOME;
                }
                else if(adc_valume >= 550 && adc_valume < 580)
                {
                    __inf("key is KPAD_ENTER\n");
                    key = KPAD_ENTER;
                }
                if(key)
                {
                    adc_key_down = 1;
                }
            }
		}
		
		//eLIBs_printf("&&&&&&&&&&&&&& adc_valume_x2 = %d &&&&&&&&&&&&&\n",adc_valume);
	}
	
	return key;
}

//全部按键松开后，用于补充发送未发送的key up消息
static void matrix_match_key_down(void)
{
    __s32 i;
    __s32 key_cnt;

    key_cnt = sizeof(g_key_down_tbl)/sizeof(g_key_down_tbl[0]);

    for(i = 0 ; i < key_cnt ; i++)
    {
        while(g_key_down_tbl[i] > 0)
        {
            matrix_key_up(i);
        }
    }
}

/********************************************************************************************************
* Function:    power_off_timer
* Description: 
* Input：      
* Output：     
* Other：      
*********************************************************************************************************/
static void power_off_timer(void* arg)
{
    matrix_key_down(KPAD_POWEROFF);
    matrix_key_up(KPAD_POWEROFF);
	is_power_off = EPDK_TRUE;
}

__s32 adc_key_init()
{
	RK_Init();
	__here__;
    RK_SetFifoDepth(RK_FIFO_DEPTH_08);
    RK_SetSampleRate(RK_SAMPLE_RATE_16K);
    RK_EnableInt(RK_DATA_IRQ);

    RK_SelectChannel(RK_CHANNEL_X1);
    RK_ClearFifo();
}
/********************************************************************************************************
* Function:    matrix_key_thread
* Description: matrix key running thread
* Input：      
* Output：     
* Other：      
*********************************************************************************************************/
static void matrix_key_thread(void *p_arg)
{    
    __u32 old_key, new_key, key = 0;
	__s32 delay;
	
	__s32 adc_valume;

    //以下定义用于自动测试
    static int auto_test_enable;
    
    {//如果是debug模式，则自动测试，随机向系统发按键消息
        if(EPDK_OK == esCFG_GetKeyValue("auto_test_para", "auto_test_enable", &auto_test_enable, 1))
        {
            __msg("***********auto_test_enable********=%d\n", auto_test_enable);
        }
        else
        {
            auto_test_enable = 0;
        }
        __msg("***********auto_test_enable********=%d\n", auto_test_enable);
    } 

	if(adc_key_init_ok == 0)
	{
		while(key_time_count < 15)
		{
			key_time_count++;
			esKRNL_TimeDly(20);
		}
		adc_key_init();
		adc_key_init_ok = 1;
	}

    while (1)
    {
        if (esKRNL_TDelReq(OS_PRIO_SELF) == OS_TASK_DEL_REQ)
        {
            break;
        }

		RK_ClearFifo();
		if(adc_key_down == 1)
		{
			esKRNL_TimeDly(10);
			adc_key_down = 0;
		}
		else
		{
			esKRNL_TimeDly(5);
		}

		key_type = 0x88;
		key_flag = 0;//记录按键第一次按下

		old_key = adc_key_scan_X1();
		if (old_key)
		{
			key_type = RK_CHANNEL_X1;
			key_flag = 1;
		}

		//eLIBs_printf("&&&&&&&&&&&&&&  old_key=%d &&&&&&&&&&&&&\n",old_key);

        //enter键被优先检测，因此如果不是enter键，
        //说明enter键没被按下或者已经抬起，需重置定时器,防止组合键的时候关机处理不正确
        if(KPAD_ENTER != old_key && old_key)
        {
            __msg("stop pw-off timmer...\n");
            if (esKRNL_TmrStateGet(timer) == OS_TMR_STATE_RUNNING)
    		{
    			esKRNL_TmrStop(timer, OS_TMR_OPT_NONE, NULL);

    			if (is_power_off)
    			{
    				is_power_off = EPDK_FALSE;
    			}
            }
        }

		delay = 0;
		while (old_key)
		{
            esKRNL_TimeDly(2);
            new_key = 0;

            if (key_type == RK_CHANNEL_X1)
            {
                //RK_SelectChannel(RK_CHANNEL_X1);
                //RK_ClearFifo();
                new_key = adc_key_scan_X1();
                if (new_key == 0 && key_flag)
                {
                    new_key = old_key;
                }
                else if (new_key && (new_key != old_key))
                {
                    new_key = old_key;
                }
                key_flag = 0;
            }

            //eLIBs_printf("&&&&&&&&&&&&&&  new_key =%d &&&&&&&&&&&&&\n",new_key);
            //enter键被优先检测，因此如果不是enter键，
            //说明enter键没被按下或者已经抬起，需重置定时器,防止组合键的时候关机处理不正确        
            if(KPAD_ENTER != new_key && new_key)
            {
				// __msg("stop pw-off timmer...\n");
                if (esKRNL_TmrStateGet(timer) == OS_TMR_STATE_RUNNING)
        		{
        			esKRNL_TmrStop(timer, OS_TMR_OPT_NONE, NULL);

        			if (is_power_off)
        			{
        				is_power_off = EPDK_FALSE;
        			}
                }
            }

			if (new_key) /* 读到一个有效值 */
			{
				// __here__;
				/* 前后两次读到的值不同，并且前面读到的值有效 */
				if ((new_key ^ old_key) && old_key)
				{
                    __msg("new_key=%d\n", new_key);
                    __msg("old_key=%d\n", old_key);
                    __here__;
					break;
				}

				delay += period;

				if (new_key == KPAD_ENTER)
				{
                    __msg("start pw-off timmer...\n");
					/* start timer if not start, otherwise do nothing */
					if (esKRNL_TmrStateGet(timer) == OS_TMR_STATE_STOPPED)
					{
					    key = new_key;
						esKRNL_TmrStart(timer);
					}
				}
				else if (!(delay ^ key_down_delay))
				{
                    __here__;
					/* 发送消息前检查是否延迟是否达到事先设定的阈值 */
				    key = new_key;
				    matrix_key_down(key);
				}
				//if(ex_key_down == 1)
				{
					//esKRNL_TimeDly(5);
					//ex_key_down = 0;
					//adc_key_down = 0;
				}
			}
			else if (key) /* 按键弹起 */
			{
                __here__;
			    if (key == KPAD_ENTER)
			    {
                    __msg("stop pw-off timmer...\n");
                    if (esKRNL_TmrStateGet(timer) == OS_TMR_STATE_RUNNING)
    				{
    					esKRNL_TmrStop(timer, OS_TMR_OPT_NONE, NULL);
    
    					if (is_power_off)
    					{
    						is_power_off = EPDK_FALSE;
    					}
    					else
    					{
    						/* 发送消息前检查是否延迟是否达到事先设定的阈值 */
    						if (delay >= key_down_delay)
    						{
    	                        matrix_key_down(key);
    	                        matrix_key_up(key);
    						}
    					}
    				}
    			}
				else
				{
                    __here__;
				    matrix_key_up(key);
				}
				
				key = 0;
			    break; /* 退出内循环 */
			}
			else /* 读到一个无效值 */
			{
                //__here__;
                __wrn("____________________new_key = %d\n",new_key);
			    delay = 0;
                matrix_match_key_down();
			}
		}
    }
}

/********************************************************************************************************
* Function:    matrix_key_init
* Description: initial matrix key
* Input：      
* Output：     
* Other：      
*********************************************************************************************************/
__s32 matrix_key_init(void)
{
    __s32            ret;

	/* 读取扫描周期 */
	ret = esCFG_GetKeyValue("matrixkey_para", "period", &period, 1);
	if (ret)
	{
	    __wrn("fetch para: period from script failed\n");
	    period = 2;
	}
	__msg("matrix key update period: %d\n", period);
	
	/* 读取关机时间 */
	ret = esCFG_GetKeyValue("matrixkey_para", "pw_off_time", &pw_off_time, 1);
	if (ret)
	{
	    __wrn("fetch para: pw_off_time from script failed\n");
		pw_off_time = 2000;
	}
	__msg("power off time: %d\n", pw_off_time);

	/* 读取按键按下延迟的时间 */
	ret = esCFG_GetKeyValue("matrixkey_para", "key_down_delay", &key_down_delay, 1);
	if (ret)
	{
		__wrn("fetch para: key_down_delay from script failed\n");
		key_down_delay = 1 * period;
	}
	
	__msg("key down delay: %d\n", key_down_delay);

	/* 创建timer */
	timer = esKRNL_TmrCreate(
				pw_off_time, 
				OS_TMR_OPT_PRIO_HIGH | OS_TMR_OPT_PERIODIC,
				(OS_TMR_CALLBACK)power_off_timer,
				NULL);
	if (!timer)
	{
		__wrn("create timer failed\n");
		esKRNL_TmrDel(timer);
		timer = NULL;
	}

    matrix_key_tid = esKRNL_TCreate(matrix_key_thread, 0, 0x800, KRNL_priolevel1);
    
    __msg("matrix key init finish\n");
    
    return EPDK_OK;
}

/********************************************************************************************************
* Function:    matrix_key_exit
* Description: exit matrix key
* Input：      
* Output：     
* Other：      
*********************************************************************************************************/
__s32 matrix_key_exit(void)
{
    //if(1 == g_pw_off_support)
	{
        //esPINS_PinGrpRel(pw_off, 0);
    }

    esKRNL_TDel(matrix_key_tid);

	if (!timer)
	{
		esKRNL_TmrDel(timer);
		timer = NULL;
	}

	RK_Exit();

    __msg("matrix key exit finish\n");
    
    return EPDK_OK;
}
