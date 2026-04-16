/*
************************************************************************************************************************
*                                                        robin
*
*                             Copyright(C), 2009-2010, SoftWinners Microelectronic Co., Ltd.
*											       All Rights Reserved
*
* File Name   : robin_ab.c
*
* Author      : Gary.Wang
*
* Version     : 1.1.0
*
* Date        : 2009.09.27
*
* Description :
*
* Others      : None at present.
*
*
* History     :
*
*  <Author>        <time>       <version>      <description>
*
* Gary.Wang      2009.09.27       1.1.0        build the file
*
************************************************************************************************************************
*/
#ifndef  __robin_ab_c
#define  __robin_ab_c


#include "..\\robin_i.h"



/***************************************************************************************************
*Name        : robin_set_ab_a
*Prototype   : __s32  robin_set_ab_a( void )
*Arguments   : void
*Return      : ==0       succeed
*              !=0       fail
*Description : set the current time point as the A point in AB play mode.
*Other       :
***************************************************************************************************/
__s32  robin_set_ab_a( void )
{
	/*-----------------===== to be refreshed =====-----------------------*/
	if( esMODS_MIoctrl( robin_hced, CEDAR_CMD_SET_AB_A, 0, NULL ) == EPDK_OK )
		return 0;
	else
		return -1;
}

__s32  robin_set_ab_a_v2(__u32 time)
{
    /*-----------------===== to be refreshed =====-----------------------*/
    if (esMODS_MIoctrl(robin_hced, CEDAR_CMD_SET_AB_A_V2, time, NULL) == EPDK_OK)
    {
        return 0;
    }
    else
    {
        return -1;
    }
}


/***************************************************************************************************
*Name        : robin_set_ab_b
*Prototype   : __s32  robin_set_ab_b( void )
*Arguments   : void
*Return      : ==0       succeed
*              !=0       fail
*Description : set the current time point as the B point in AB play mode and start AB play mode.
*Other       :
***************************************************************************************************/
__s32  robin_set_ab_b( void )
{
	/*-----------------===== to be refreshed =====-----------------------*/
	if( esMODS_MIoctrl( robin_hced, CEDAR_CMD_SET_AB_B, 0, NULL ) == EPDK_OK )
		return 0;
	else
		return -1;
}

__s32  robin_set_ab_b_v2(__u32 time)
{
    /*-----------------===== to be refreshed =====-----------------------*/
    if (esMODS_MIoctrl(robin_hced, CEDAR_CMD_SET_AB_B_V2, time, NULL) == EPDK_OK)
    {
        return 0;
    }
    else
    {
        return -1;
    }
}

/***************************************************************************************************
*Name        : robin_set_ab_loop_count
*Prototype   : __s32  robin_set_ab_loop_count( __u32 count )
*Arguments   : count     input. AB loop count.
*Return      : ==0       succeed
*              !=0       fail
*Description : set the loop count in AB play mode.
*Other       :
***************************************************************************************************/
__s32  robin_set_ab_loop_count( __u32 count )
{
	/*-----------------===== to be refreshed =====-----------------------*/
	if( esMODS_MIoctrl( robin_hced, CEDAR_CMD_SET_AB_LOOPCNT, count, NULL ) == EPDK_OK )
		return 0;
	else
		return -1;
}

__s32  robin_set_ab_loop_count_v2(__u32 count)
{
    /*-----------------===== to be refreshed =====-----------------------*/
    __u32 ret;

    if ((ret = esMODS_MIoctrl(robin_hced, CEDAR_CMD_SET_AB_LOOPCNT_V2, count, NULL)) == EPDK_OK)
    {
         __log("[1][]nABLoopCnt:%d,\n",count);
        return 0;
    }
    else
    {
        __log("[1][]nABLoopCnt:%d,\n",count);
        return -1;
    }
}


/***************************************************************************************************
*Name        : robin_cancle_ab
*Prototype   : __s32  robin_cancle_ab( void )
*Arguments   : void
*Return      : ==0       succeed
*              !=0       fail
*Description : cancle AB play.
*Other       :
***************************************************************************************************/
__s32  robin_cancle_ab( void )
{
	/*-----------------===== to be refreshed =====-----------------------*/
	if( esMODS_MIoctrl( robin_hced, CEDAR_CMD_CLEAR_AB, 0, NULL ) == EPDK_OK )
		return 0;
	else
		return -1;
}
__s32  robin_cancle_ab_v2(void)
{
    /*-----------------===== to be refreshed =====-----------------------*/
    if (esMODS_MIoctrl(robin_hced, CEDAR_CMD_CLEAR_AB_V2, 0, NULL) == EPDK_OK)
    {
        return 0;
    }
    else
    {
        return -1;
    }
}
__s32  robin_enable_ab(void)
{
    /*-----------------===== to be refreshed =====-----------------------*/
    __u32 ret;

    if ((ret = esMODS_MIoctrl(robin_hced, CEDAR_CMD_ENABLE_AB_V2, 0, NULL)) == EPDK_OK)
    {
        return 0;
    }
    else
    {
        return -1;
    }
}

void robin_loop_play_enble(void)
{
    esMODS_MIoctrl(robin_hced, CEDAR_CMD_FAST_LOOPPLAY_ENABLE, 0, NULL);
}
void robin_loop_play_disenble(void)
{
    esMODS_MIoctrl(robin_hced, CEDAR_CMD_FAST_LOOPPLAY_DISENABLE, 0, NULL);
}
void robin_set_loop_play_cnt(__s32 count)
{
   esMODS_MIoctrl(robin_hced, CEDAR_CMD_SET_FAST_LOOPPLAY_CNT, count, NULL); 
}

__s32 robin_get_loop_play_cnt(void)
{
   return esMODS_MIoctrl(robin_hced, CEDAR_CMD_GET_FAST_LOOPPLAY_CNT, 0, NULL); 
}


#endif     //  ifndef __robin_ab_c

/* end of robin_ab.c */
