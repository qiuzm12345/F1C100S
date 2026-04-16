/*
********************************************************************************
*                                json
*
*                (c) Copyright 20011-2015, All winners Co,Ld.
*                        All Right Reserved
*
* Author		:  Kingvan  <kingvan@allwinnertech.com>
*
* Date			:  2015/05/19
*
* History:
*		<time> 			<author>	 <version >		<desc>
*	   2015/05/19		Kingvan			1.0			build this file
*
********************************************************************************
*/
#ifndef __NET_ENCRYPT_H__
#define __NET_ENCRYPT_H__

/**
      now = 服务器时间
     @注意：  时间要和服务器同步
*/
void calibration_time(__u32 now);

/**
    针对本项目，可以调用该函数，简化调用过程。
     @注意：  使用完后需要free，否则内存泄露
*/
char* quickEncry(void);

void net_getDate(int second, int* year, int* month, int* day);
//计算时间
void net_getTime(int seconds, int* hour, int* minute, int* second);

#endif//__NET_ENCRYPT_H__

