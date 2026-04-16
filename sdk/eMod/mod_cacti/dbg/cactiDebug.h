/*
********************************************************************************
*                                    eMOD
*                   the Easy Portable/Player Develop Kits
*                               mod_cedar sub-system
*
*          (c) Copyright 2010-2012, Allwinner Microelectronic Co., Ltd.
*                              All Rights Reserved
*
* File   : lotusdebug.h
* Version: V1.0
* By     : xiechr
* Date   : 2011-3-6
* Description:
	debug相关函数
********************************************************************************
*/
#ifndef _CACTI_DEBUG_
#define _CACTI_DEBUG_

#include "cactilock.h"

#define CACTI_DBG_STA
#define CACTI_MAX_DEBUG_CNTR 100
typedef struct
{
	__hdle   hTimer;
	__pCBK_t CBTimerStart;  /* __s32 CBTimerStart(__u32 *startTime) */
	__pCBK_t CBGetTime;     /* __s32 CBGetTime(__u32 startTime) */
	__s32    time[CACTI_MAX_DEBUG_CNTR];        /* 开始时间 */
	__s32    maxTime[CACTI_MAX_DEBUG_CNTR];     /* 统计时间段内单次最大时间 */
	__s32    totalTime[CACTI_MAX_DEBUG_CNTR];   /* 统计时间段内总最大时间  */
	__s32    counter[CACTI_MAX_DEBUG_CNTR];     /* 统计时间段内次数  */
	__s32    testTime[CACTI_MAX_DEBUG_CNTR];     /* 统计时间段内次数  */
	__s32    useRate[CACTI_MAX_DEBUG_CNTR];     /* 统计时间段内次数  */
	__s32	 index;
	CactiLock lock;
}__cacti_dbg_inf_t;

void CactiDbgStartIndex(__cacti_dbg_inf_t *pdbgInfo, __s32 index);
void CactiDbgCountIndex(__cacti_dbg_inf_t *pdbgInfo, __s32 index);
void CactiDbgReportTime(__cacti_dbg_inf_t *pdbgInfo, __s32 index);

__cacti_dbg_inf_t* CactiDbgInit(void);
void CactiDbgExit(void);
__s32 CactiDbgTimerGet(__u32 startime);
__s32 CactiDbgTimerStart(__u32 *time);
//void SysTimeInit(void);
//__u32 GetSysTime(void);
extern __cacti_dbg_inf_t *g_pDbgInfo;
#endif  /* _CACTI_DEBUG_ */

