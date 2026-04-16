/*
*********************************************************************************************************
*											        ePDK
*						            the Easy Portable/Player Develop Kits
*									           touchpanel driver
*
*						        (c) Copyright 2006-2007, Steven.ZGJ China
*											All	Rights Reserved
*
* File    : dev_touchpanel.c
* By      : Jerry
* Version : V1.00
*********************************************************************************************************
*/

#include "drv_touchpanel_i.h"
#include  "ts/ts_filter.h"


extern  void    touchpanel_calibrate_task(void *p_arg);
extern  __bool  tp_isr_task_normal(__s32 irq);
extern  __bool  tp_isr_task_calibrate(__s32 irq);
extern  void    tp_catch_data_normal(void);
extern  void    tp_catch_data_fast(void);
extern  __bool  (*tp_isr_task_p)(__s32 irq);
extern  void    (*tp_catch_data)(void);

extern  _tp_private_data_set_t  tp_private;
extern  __tp_info_set_t         tp_info;

static  _tp_adjust_pt_set_t  calibrate_pt[5] = {0};
static  __u8                 adjust_flag = 0;


/*
****************************************************************************************************
*
*             DEV_KEY_Open
*
*  Description:
*       DRV_MOpen
*
*  Parameters:
*
*  Return value:
*       EPDK_OK
*       EPDK_FAIL
****************************************************************************************************
*/
__hdle DEV_TP_Open(void * open_arg, __u32 mode)
{
    __touchpanel_dev_t  *tp_dev = (__touchpanel_dev_t *)open_arg;
    __s32 cpu_sr = 0;
    
    if(tp_dev == NULL)
    {
        __wrn("open para is NULL!\n");
        return (__hdle)0;
    }
    
    if(tp_dev->used == 0)
    {
        ENTER_CRITICAL(cpu_sr);
        tp_dev->used = 1;
        EXIT_CRITICAL(cpu_sr);
    }
    else
    {
        __wrn("tp dev have already opened by someone!\n");
        return (__hdle)0;
    }

    return (__hdle)tp_dev;
}

/*
****************************************************************************************************
*
*             DEV_KEY_Close
*
*  Description:
*       DRV_irkey_MClose
*
*  Parameters:
*
*  Return value:
*       EPDK_OK
*       EPDK_FAIL
****************************************************************************************************
*/
__s32 DEV_TP_Close(__hdle hTouchPanel)
{
    __touchpanel_dev_t  *tp_dev = (__touchpanel_dev_t *)hTouchPanel;
    __s32 cpu_sr = 0;
    
    if(tp_dev == NULL)
    {
        __wrn("hdle is NULL!\n");
        return EPDK_FAIL;
    }
    
    if(tp_dev->used == 1)
    {
        ENTER_CRITICAL(cpu_sr);
        tp_dev->used = 0;
        EXIT_CRITICAL(cpu_sr);
    }
    else
    {
        __wrn("tp dev doesn't opened!\n");
        return EPDK_FAIL;
    }
    
	return EPDK_OK;
}
/*
****************************************************************************************************
*
*             DEV_KEY_Read
*
*  Description:
*       DRV_irkey_MRead
*
*  Parameters:
*
*  Return value:
*       size*n
*
****************************************************************************************************
*/
__u32 DEV_TP_Read(void *pdata, __u32 size, __u32 n, __hdle hTouchPanel)
{
    return 0;
}
/*
****************************************************************************************************
*
*             DEV_KEY_Write
*
*  Description:
*       DRV_irkey_MWrite
*
*  Parameters:
*
*  Return value:
*       size*n
*
****************************************************************************************************
*/
__u32 DEV_TP_Write(const void *pdata, __u32 size, __u32 n, __hdle hTouchPanel)
{
    return size * n;
}
/*
****************************************************************************************************
*
*             DEV_KEY_Ioctrl
*
*  Description:
*       DRV_irkey_MIoctrl
*
*  Parameters:
*
*  Return value:
*       EPDK_OK
*       EPDK_FAIL
****************************************************************************************************
*/
__s32 DEV_TP_Ioctrl(__hdle hTouchPanel, __u32 cmd, __s32 aux, void *pbuffer)
{
    __touchpanel_dev_t  *tp_dev = (__touchpanel_dev_t *)hTouchPanel;
    __s32           ret = EPDK_OK;
    __s32           cpu_sr;

    if(tp_dev == NULL)
    {
        __wrn("hdle is null \n");
        return EPDK_FAIL;
    }

    switch(cmd)
    {
        case DRV_TP_CMD_ADJUST:                     //校准程序
        {
            __u8  err;
            __ev_tp_pos_t  *tp_ad = (__ev_tp_pos_t *)pbuffer;

            switch(aux)
            {
                case 0: //参数0：初始化校准程序，创建线程获取数据
                {
                    eLIBs_memset(calibrate_pt, 0, 5 * sizeof(_tp_adjust_pt_set_t));
                    if(!adjust_flag)
                    {
                        __wrn("0\n");
                        adjust_flag = 1;
                        tp_private.tp_sem_calibrate = esKRNL_SemCreate(0);
                        tp_private.tp_sem_adret     = esKRNL_SemCreate(0);
                        tp_private.calibrate_tid    = esKRNL_TCreate(touchpanel_calibrate_task, 0, 0x800, KRNL_priolevel1);
                        __inf("calibrate tid = %d\n", tp_private.calibrate_tid);
                        ENTER_CRITICAL(cpu_sr);
                        tp_isr_task_p = tp_isr_task_calibrate;
                        EXIT_CRITICAL(cpu_sr);
                    }
                    break;
                }
                case 1:   //屏幕校准第一步，获取第一个采样点
                {
                    __wrn("1\n");
                    tp_private.tp_calibrate_enable = 0;
                    tp_private.tp_calibrate_result = -1;
                    calibrate_pt[0].disp_x = tp_ad->disp_xpos;
                    calibrate_pt[0].disp_y = tp_ad->disp_ypos;
                    esKRNL_SemPend(tp_private.tp_sem_adret, 0, &err);
                    if(tp_private.tp_calibrate_result != EPDK_OK)
                    {
                        __wrn("TP CALIBRATE : POINT 1 fail\n");
                        return EPDK_FAIL;
                    }
                    calibrate_pt[0].tp_x = tp_private.calibrate_x;
                    calibrate_pt[0].tp_y = tp_private.calibrate_y;
                    __inf("disp x = %d, y = %d, adc x = %d, y = %d\n", calibrate_pt[0].disp_x, calibrate_pt[0].disp_y, calibrate_pt[0].tp_x, calibrate_pt[0].tp_y);
                    if((!calibrate_pt[0].tp_x) || (!calibrate_pt[0].tp_y))
                    {
                        ret = EPDK_FAIL;
                    }
                    break;
                }
                case 2:  //屏幕校准第二步，获取第二个采样点，需要比较第一，二个点的x坐标
                {
                    __wrn("2\n");
                    tp_private.tp_calibrate_enable = 0;
                    tp_private.tp_calibrate_result = -1;
                    calibrate_pt[1].disp_x = tp_ad->disp_xpos;
                    calibrate_pt[1].disp_y = tp_ad->disp_ypos;
                    esKRNL_SemPend(tp_private.tp_sem_adret, 0, &err);
                    if(tp_private.tp_calibrate_result != EPDK_OK)
                    {
                        __wrn("TP CALIBRATE : POINT 2 fail\n");
                        return EPDK_FAIL;
                    }
                    calibrate_pt[1].tp_x = tp_private.calibrate_x;
                    calibrate_pt[1].tp_y = tp_private.calibrate_y;
                    __inf("disp x = %d, y = %d, adc x = %d, y = %d\n", calibrate_pt[1].disp_x, calibrate_pt[1].disp_y, calibrate_pt[1].tp_x, calibrate_pt[1].tp_y);
                    if((!calibrate_pt[1].tp_x) || (!calibrate_pt[1].tp_y))
                    {
                        ret = EPDK_FAIL;
                    }
                    break;
                }
                case 3:
                {
                    __wrn("3\n");
                    tp_private.tp_calibrate_enable = 0;
                    tp_private.tp_calibrate_result = -1;
                    calibrate_pt[2].disp_x = tp_ad->disp_xpos;
                    calibrate_pt[2].disp_y = tp_ad->disp_ypos;
                    esKRNL_SemPend(tp_private.tp_sem_adret, 0, &err);
                    if(tp_private.tp_calibrate_result != EPDK_OK)
                    {
                        __wrn("TP CALIBRATE : POINT 3 fail\n");
                        return EPDK_FAIL;
                    }
                    calibrate_pt[2].tp_x = tp_private.calibrate_x;
                    calibrate_pt[2].tp_y = tp_private.calibrate_y;
                    __inf("disp x = %d, y = %d, adc x = %d, y = %d\n", calibrate_pt[2].disp_x, calibrate_pt[2].disp_y, calibrate_pt[2].tp_x, calibrate_pt[2].tp_y);
                    if((!calibrate_pt[2].tp_x) || (!calibrate_pt[2].tp_y))
                    {
                        ret = EPDK_FAIL;
                    }
                    break;
                }
                case 4:
                {
                    __wrn("4\n");
                    tp_private.tp_calibrate_enable = 0;
                    tp_private.tp_calibrate_result = -1;
                    calibrate_pt[3].disp_x = tp_ad->disp_xpos;
                    calibrate_pt[3].disp_y = tp_ad->disp_ypos;
                    esKRNL_SemPend(tp_private.tp_sem_adret, 0, &err);
                    if(tp_private.tp_calibrate_result != EPDK_OK)
                    {
                        __wrn("TP CALIBRATE : POINT 4 fail\n");
                        return EPDK_FAIL;
                    }
                    calibrate_pt[3].tp_x = tp_private.calibrate_x;
                    calibrate_pt[3].tp_y = tp_private.calibrate_y;
                    __inf("disp x = %d, y = %d, adc x = %d, y = %d\n", calibrate_pt[3].disp_x, calibrate_pt[3].disp_y, calibrate_pt[3].tp_x, calibrate_pt[3].tp_y);
                    if((!calibrate_pt[3].tp_x) || (!calibrate_pt[3].tp_y))
                    {
                        ret = EPDK_FAIL;
                    }
                    break;
                }
                case 5:
                {
                    __wrn("5\n");
                    tp_private.tp_calibrate_enable = 0;
                    tp_private.tp_calibrate_result = -1;
                    calibrate_pt[4].disp_x = tp_ad->disp_xpos;
                    calibrate_pt[4].disp_y = tp_ad->disp_ypos;
                    esKRNL_SemPend(tp_private.tp_sem_adret, 0, &err);
                    if(tp_private.tp_calibrate_result != EPDK_OK)
                    {
                        __wrn("TP CALIBRATE : POINT 5 fail\n");
                        return EPDK_FAIL;
                    }
                    calibrate_pt[4].tp_x = tp_private.calibrate_x;
                    calibrate_pt[4].tp_y = tp_private.calibrate_y;
                    __inf("disp x = %d, y = %d, adc x = %d, y = %d\n", calibrate_pt[4].disp_x, calibrate_pt[4].disp_y, calibrate_pt[4].tp_x, calibrate_pt[4].tp_y);
                    if((!calibrate_pt[4].tp_x) || (!calibrate_pt[4].tp_y))
                    {
                        ret = EPDK_FAIL;
                        break;
                    }
                    //在这个位置对已经取得的数据进行校准
                    if(perform_calibration(calibrate_pt, 5, tp_private.calibrate_para) == EPDK_FAIL)
                    {
                        eLIBs_memset(calibrate_pt, 0, 5 * sizeof(_tp_adjust_pt_set_t));
                        ret = -2;
                    }
                    else
                    {
                        __s32 count;

                        for(count = 0; count < 7; count++)
                        {
                            __wrn("para[%d] = %d\n", count, tp_private.calibrate_para[count]);
                        }
                        tp_setpara(tp_private.calibrate_para);
                        adjust_flag = 0;
                        __wrn("thread deleted begin \n");
                        esKRNL_TDel(tp_private.calibrate_tid);
                        esKRNL_SemPost(tp_private.tp_sem_calibrate);
                        BSP_TP_EnableInt(TP_FTOUCH_IRQ);
                        __wrn("thread deleted end \n");
                        ENTER_CRITICAL(cpu_sr);
                        tp_isr_task_p = tp_isr_task_normal;
                        EXIT_CRITICAL(cpu_sr);
                        esKRNL_SemDel(tp_private.tp_sem_adret, OS_DEL_ALWAYS, &err);        //删除信号量
                        esKRNL_SemDel(tp_private.tp_sem_calibrate, OS_DEL_ALWAYS, &err);    //删除信号量
                    }
                    break;
                }
                case 6:
                {
                    adjust_flag = 0;
                    __wrn("thread deleted begin \n");
                    esKRNL_TDel(tp_private.calibrate_tid);
                    esKRNL_SemPost(tp_private.tp_sem_calibrate);
                    BSP_TP_EnableInt(TP_FTOUCH_IRQ);
                    __wrn("thread deleted end \n");
                    ENTER_CRITICAL(cpu_sr);
                    tp_isr_task_p = tp_isr_task_normal;
                    EXIT_CRITICAL(cpu_sr);
                    esKRNL_SemDel(tp_private.tp_sem_adret, OS_DEL_ALWAYS, &err);        //删除信号量
                    esKRNL_SemDel(tp_private.tp_sem_calibrate, OS_DEL_ALWAYS, &err);    //删除信号量
                    break;
                }
                default:
                {
                    __wrn("Unknown adjust parameter\n");
                    ret = EPDK_FAIL;
                    break;
                }
            }

            break;
        }
        case DRV_TP_CMD_SET_OFFSET_INFO:
            tp_info.offset = aux;
            break;
        case DRV_TP_CMD_GET_OFFSET_INFO:
            ret = tp_info.offset;
            break;
            
        case DRV_TP_CMD_SET_MSG_PERTIME:
            tp_info.pertime = aux;
            break;
        case DRV_TP_CMD_GET_MSG_PERTIME:
            ret = tp_info.pertime;
            break;
        //暂时这个命令还是空的
        case DRV_TP_CMD_SET_WORKMODE:
            ENTER_CRITICAL(cpu_sr);
            if(aux == DRV_TP_MODE_FAST)
            {
                tp_set_onepoint_mode();
                tp_catch_data = tp_catch_data_fast;
            }
            else if(aux == DRV_TP_MODE_NORMAL)
            {
                tp_set_onepoint_mode();// default is tp_catch_data_normal
            }
            else if(aux == DRV_TP_MODE_DUAL)
            {
                tp_set_dualpoint_mode();
            }
            else
            {
                ret = EPDK_FAIL;
            }
            EXIT_CRITICAL(cpu_sr);
            break;

        default:
        {
            __wrn("Unknown TP Command\n");
            break;
        }
    }
	return ret;
}

__dev_devop_t   touchpanel_dev_ops =
{
    DEV_TP_Open,
    DEV_TP_Close,
    DEV_TP_Read,
    DEV_TP_Write,
    DEV_TP_Ioctrl
};
