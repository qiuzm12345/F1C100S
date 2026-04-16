/*
*********************************************************************************************************
*                                                    MELIS
*                                    the Easy Portable/Player Develop Kits
*                                               RTC Driver Module
*
*                                    (c) Copyright 2011-2014, Sunny China
*                                             All Rights Reserved
*
* File    : nop_rtc.h
* By      : Sunny
* Version : v1.0
* Date    : 2011-5-19
* Descript: nop rtc dirver.
* Update  : date                auther      ver     notes
*           2011-5-19 20:39:29  Sunny       1.0     Create this file.
*********************************************************************************************************
*/

#include "nop_rtc.h"
__u16 g_year = 1970;
__u8 g_month =1;
__u8 g_day = 1;
__u8 g_hour = 12;
__u8 g_minute = 0;
__u8 g_second = 0;
__u32 g_start_ticks;
__u32 g_datetime_seconds;//1970开始

#define START_YEAR		(1970)
#define SECOND_DAY		(86400)		//60*60*24
#define SECOND_HOUR		(3600)		//60*60
#define SECOND_MIN		(60)		//60


//是否闰年
static __bool isGregorianLeapYear(int year)
{
	__bool isLeap = EPDK_FALSE;
	if (year%4==0) isLeap = EPDK_TRUE;
	if (year%100==0) isLeap = EPDK_FALSE;
	if (year%400==0) isLeap = EPDK_TRUE;
	return isLeap;
}

//得到年月有多少天
static __u32 daysInGregorianMonth(int y, int m)
{
    __u32 months[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
    __u32 d = months[m-1];
	if (m==2 && isGregorianLeapYear(y)) d++;
	return d;
}

//得到年有多少天
static __u32 dayOfYear(int y, int m, int d)
{
	__u32 c = 0, i = 0;

	for(i = 1970; i < y; i++)
	{
		if(isGregorianLeapYear(i))
			c += 366;
		else
			c += 365;
	}

	for(i=1; i<m; i++)
	{ // Number of months passed
		c = c + daysInGregorianMonth(y,i);
	}
	c = c + d;

	return (c-1);
}

//得到当前时间的秒数
static __u32 secondOfYear()
{
	__u32 scnds = 0;

	scnds = SECOND_DAY*dayOfYear(g_year, g_month, g_day);

	scnds += g_hour*SECOND_HOUR;
	scnds += g_minute*SECOND_MIN;
	scnds += g_second;

	return scnds;
}

//判断一个年份是否为闰年，是就返回1，不是就返回0
static int isLeapYear(int year)
{
	return( (year%4 == 0 && year%100 != 0) || (year%400 == 0) );
}

//获取一年的天数
static int getDaysForYear(int year)
{
	return (isLeapYear(year)?366:365);
}

//根据秒数计算日期
static void getDate(__u32 seconds, __u16* year, __u8* month, __u8* day)
{
	const unsigned short int mon_yday[][13] =
	{
		/* Normal years.  */
		{ 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334, 365 },
		/* Leap years.  */
		{ 0, 31, 60, 91, 121, 152, 182, 213, 244, 274, 305, 335, 366 }
	};
	int days = seconds / SECOND_DAY;
	int curYear = START_YEAR;
	int leftDays = days;
	int daysCurYear;
	int isLeepYear;
	int i;

	//calc year
	daysCurYear = getDaysForYear(curYear);
	while (leftDays >= daysCurYear)
	{
		leftDays -= daysCurYear;
		curYear++;
		daysCurYear = getDaysForYear(curYear);
	}
	*year = curYear;

	//calc month and day
	isLeepYear = isLeapYear(curYear);
	for (i = 1; i < 13; i++)
	{
		if (leftDays < mon_yday[isLeepYear][i])
		{
			*month = i;
			*day = leftDays - mon_yday[isLeepYear][i-1] + 1;
			break;
		}
	}
}

//计算时间
static void getTime(__u32 seconds, __u8* hour, __u8* minute, __u8* second)
{
	int leftSeconds = seconds % SECOND_DAY;

	*hour = leftSeconds / SECOND_HOUR;
	*minute = (leftSeconds % SECOND_HOUR) / SECOND_MIN;
	*second = leftSeconds % SECOND_MIN;
}


__s32 NOP_Init(void)
{
	NOP_SetDate(1970, 1, 1);
	NOP_SetTime(12, 1, 1);

	g_start_ticks = esKRNL_TimeGet();
	g_datetime_seconds = secondOfYear();

	return EPDK_OK;
}

__s32 NOP_SetDate(__u32 year, __u32 month, __u32 day)
{
	if( year < 1970 || month == 0 || month >12 || day == 0 || day > 31 )
	{
		__log("NOP_SetDate fail, %d,%d,%d\n", year, month, day);
		return EPDK_FAIL;
	}

	g_year = year;
	g_month = month;
	g_day = day;

	g_start_ticks = esKRNL_TimeGet();
	g_datetime_seconds = secondOfYear();

    return EPDK_OK;
}


__s32 NOP_GetDate(__u32 *year, __u32 *month, __u32 *day)
{
    getDate( (g_datetime_seconds + ((esKRNL_TimeGet()-g_start_ticks)/100)), &g_year, &g_month, &g_day);

    *year = g_year;
    *month = g_month;
    *day = g_day;

    return EPDK_OK;
}


__s32 NOP_SetTime(__u32 hour, __u32 minute, __u32 second)
{
	if( hour >= 24 || minute >= 60 || second >= 60 )
	{
		__log("NOP_SetTime fail, %d,%d,%d\n", hour, minute, second);
		return EPDK_FAIL;
	}
	g_hour = hour;
	g_minute = minute;
	g_second = second;

	g_start_ticks = esKRNL_TimeGet();
	g_datetime_seconds = secondOfYear();

    return EPDK_OK;
}


__s32 NOP_GetTime(__u32 *hour, __u32 *minute, __u32 *second)
{
    getTime( (g_datetime_seconds + ((esKRNL_TimeGet()-g_start_ticks)/100)), &g_hour, &g_minute, &g_second);

    *hour = g_hour;
    *minute = g_minute;
    *second = g_second;

    return EPDK_OK;
}


__s32 NOP_AlarmEnable(void)
{
    __wrn("RTC not exist\n");
    return EPDK_FAIL;
}


__s32 NOP_AlarmDisable(void)
{
    __wrn("RTC not exist\n");
    return EPDK_FAIL;
}


__s32 NOP_AlarmInstIsr(void)
{
    __wrn("RTC not exist\n");
    return EPDK_FAIL;
}


__s32 NOP_AlarmUninstIsr(void)
{
    __wrn("RTC not exist\n");
    return EPDK_FAIL;
}


__u32 NOP_AlarmQueryINT(void)
{
    __wrn("RTC not exist\n");
    return 0;
}


__s32 NOP_AlarmEnableINT(__u32 mode, __u32 attr)
{
    __wrn("RTC not exist\n");
    return EPDK_FAIL;
}


__s32 NOP_AlarmDisableINT(__u32 mode, __u32 attr)
{
    __wrn("RTC not exist\n");
    return EPDK_FAIL;
}


__s32 NOP_AlarmSetDuration(__u32 duration)
{
    __wrn("RTC not exist\n");
    return EPDK_FAIL;
}


__u32 NOP_AlarmQuery(void)
{
    __wrn("RTC not exist\n");
    return 0;
}


