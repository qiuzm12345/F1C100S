/*
*********************************************************************************************************
*                                                    MELIS
*                                    the Easy Portable/Player Develop Kits
*                                                Monitor Module
*
*                                    (c) Copyright 2006-2010, kevin.z China
*                                             All Rights Reserved
*
* File    : disp_monitor.c
* By      : vito
* Version : v1.0
* Date    : 2011-3-26 15:36
* Descript: monitor for display.
* Update  : date                auther      ver     notes
*           2011-3-26 15:36     kevin.z.m   v1.1    clean file.
*********************************************************************************************************
*/
#include "tv_monitor.h"


/*
*********************************************************************************************************
*                                   DISPLAY MONITOR
*
* Description: monitor for display;
*
* Arguments  : none;
*
* Returns    : none;
*
* Note       :
*********************************************************************************************************
*/
void disp_monitor(void)
{
    tv_monitor();
    return;
}


/*
*********************************************************************************************************
*                                   DISPLAY MONITOR INITIALISE
*
* Description: display monitor initialise;
*
* Arguments  : none;
*
* Returns    : result, EPDK_OK/EPDK_FAIL;
*
* Note       :
*********************************************************************************************************
*/
__s32 disp_monitor_init(void)
{
    //initial tv monitor
    tv_monitor_init();

    return EPDK_OK;
}


/*
*********************************************************************************************************
*                                   DISPLAY MONITOR EXIT
*
* Description: exit display monitor;
*
* Arguments  : none
*
* Returns    : result, EPDK_OK/EPDK_FAIL;
*
* Note       :
*********************************************************************************************************
*/
__s32 disp_monitor_exit(void)
{
    //initialise tv monitor
    tv_monitor_exit();

    return EPDK_OK;
}

