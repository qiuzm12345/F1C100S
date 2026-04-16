/*
********************************************************************************
*                                    eMOD
*                   the Easy Portable/Player Develop Kits
*                               mod_herb sub-system
*                                mod_herb module
*
*          (c) Copyright 2009-2011, Allwinner Microelectronic Co., Ltd.
*                              All Rights Reserved
*
* File   : HerbDebug.c
* Version: V1.0
* By     : xiechr
* Date   : 2011-9-8
* Description:
********************************************************************************
*/
#include "cactiDebug.h"
__hdle  g_DbugTimer = 0;
__cacti_dbg_inf_t *g_pDbgInfo = NULL;

/*******************************************************************************
* Function name: LotusDbgInit
* Description:
*    initial debug info
*
* Parameters:
* Outputs:
*
* Return:
*    @return:handle of debug.
* Time: 2011/11/29
*******************************************************************************/
__cacti_dbg_inf_t* CactiDbgInit(void)
{
#ifdef CACTI_DBG_STA
	/* request one counter */
	g_DbugTimer = esTIME_RequestCntr(0, "CACTI_DBG");
	if (NULL == g_DbugTimer)
	{
		__log("Request counter fail\n");
		return NULL;
	}
	/* set counter prescale : source counter preacale depend on platform */
	esTIME_SetCntrPrescale(g_DbugTimer, 24);
	esTIME_SetCntrValue(g_DbugTimer, 0);
	/* start count */
	esTIME_StartCntr(g_DbugTimer);

	g_pDbgInfo = eLIBs_malloc(sizeof(__cacti_dbg_inf_t));
	if (g_pDbgInfo != NULL)
	{
		eLIBs_memset(g_pDbgInfo, 0, sizeof(__cacti_dbg_inf_t));
		g_pDbgInfo->hTimer = g_DbugTimer;
		g_pDbgInfo->CBGetTime = esKRNL_GetCallBack((__pCBK_t)CactiDbgTimerGet);
		g_pDbgInfo->CBTimerStart = esKRNL_GetCallBack((__pCBK_t)CactiDbgTimerStart);
		CactiLock_Init(&g_pDbgInfo->lock, "cactiDBG");
	}
#endif
	return g_pDbgInfo;
}


/*******************************************************************************
* Function name: LotusDbgExit
* Description:
*    herb debug exit
*
* Parameters:
* Outputs:
*
* Return:
*    @return:none.
* Time: 2011/11/29
*******************************************************************************/
void CactiDbgExit(void)
{
#ifdef CACTI_DBG_STA
	/* release timer counter */
	if (g_pDbgInfo)
	{
		if (g_pDbgInfo->hTimer)
		{
			esTIME_ReleaseCntr(g_pDbgInfo->hTimer);
			g_pDbgInfo->hTimer = 0;
			g_DbugTimer = 0;
		}
		CactiLock_Exit(&g_pDbgInfo->lock);
		eLIBs_memset(g_pDbgInfo, 0, sizeof(__cacti_dbg_inf_t));
		eLIBs_free(g_pDbgInfo);
		g_pDbgInfo = 0;
	}
#endif
}

/*******************************************************************************
* Function name: LotusDbgTimerStart
* Description:
*    开始计时，把开始时间获取到 time 中
*
* Parameters:
* Outputs:
*    @param time: timer start time.
*
* Return:
*    @return: on success return EPDK_OK otherwise return EPDK_FAIL.
* Time: 2011/11/29
*******************************************************************************/
__s32 CactiDbgTimerStart(__u32 *time)
{
	__s32 retval = EPDK_FAIL;
#ifdef CACTI_DBG_STA
	__u32 curcnt = 0;
	*time = 0;
	if (g_DbugTimer != 0)
	{
		curcnt = esTIME_QuerryCntr(g_DbugTimer);
		*time = curcnt<<1;
		retval = EPDK_OK;
	}
	else
	{
		__log("err!timer not init!\n");
	}
#endif
	return retval;
}

/*******************************************************************************
* Function name: HerbDbgGetTime
* Description:
*    get time(us)
*
* Parameters:
*    @param startime: timer start time.
* Outputs:
*
* Return:
*    @return: current time(us).
* Time: 2011/11/29
*******************************************************************************/
__s32 CactiDbgTimerGet(__u32 startime)
{
	__s64 curtime = 0;
#ifdef CACTI_DBG_STA
	if (g_DbugTimer != 0)
	{
		curtime = esTIME_QuerryCntr(g_DbugTimer)<<1;
		if (curtime < startime)
		{
			curtime += (0x100000000<<1);
		}
		curtime -= startime;
	}
	else
	{
		__log("err!timer not init!\n");
	}
#endif
	return curtime;
}
void CactiDbgStartIndex(__cacti_dbg_inf_t *pdbgInfo, __s32 index)
{
#ifdef CACTI_DBG_STA
	if (pdbgInfo != NULL && index < CACTI_MAX_DEBUG_CNTR)
	{
//        pdbgInfo->lock.lock(&pdbgInfo->lock);
		esKRNL_CallBack(pdbgInfo->CBTimerStart, &pdbgInfo->time[index]);
//        pdbgInfo->lock.unlock(&pdbgInfo->lock);
	}
#endif
}

void CactiDbgCountIndex(__cacti_dbg_inf_t *pdbgInfo, __s32 index)
{
#ifdef CACTI_DBG_STA
	if (pdbgInfo != NULL && index < CACTI_MAX_DEBUG_CNTR)
	{
//        pdbgInfo->lock.lock(&pdbgInfo->lock);
		pdbgInfo->time[index] = esKRNL_CallBack(pdbgInfo->CBGetTime, (void*)pdbgInfo->time[index]);
		pdbgInfo->totalTime[index] += pdbgInfo->time[index];
		pdbgInfo->counter[index]++;
		if (pdbgInfo->maxTime[index] < pdbgInfo->time[index])
		{
			pdbgInfo->maxTime[index] = pdbgInfo->time[index];
		}
//        pdbgInfo->lock.unlock(&pdbgInfo->lock);
	}
#endif
}


void CactiDbgReportTime(__cacti_dbg_inf_t *pdbgInfo, __s32 index)
{
#ifdef CACTI_DBG_STA
	if (pdbgInfo == NULL)
	{
		return;
	}
//    pdbgInfo->lock.lock(&pdbgInfo->lock);
	if (index >= 0 && index < CACTI_MAX_DEBUG_CNTR)
	{
		if(pdbgInfo->counter[index] > 0)
		{
			__log("[index:%d]",		index);
			__log("total:%d, ",		(__s32)pdbgInfo->totalTime[index]);
			__log("average:%d, ",	(__s32)pdbgInfo->totalTime[index]/pdbgInfo->counter[index]);
			__log("max:%d, ",		(__s32)pdbgInfo->maxTime[index]);
			__log("counter:%d ",	pdbgInfo->counter[index]);
			__log("testTime:%d, ",	pdbgInfo->testTime[index]);
			__log("useRate:%d\n",	pdbgInfo->useRate[index]);
		}
	}
	else
	{
		__s32 ii = 0;
		__s32 startIdx;
		__s32 totalIDX;
		__log("\n\n");
		__log("========\n") ;
		startIdx	= pdbgInfo->index % CACTI_MAX_DEBUG_CNTR;

		totalIDX	= (pdbgInfo->index > CACTI_MAX_DEBUG_CNTR) ? CACTI_MAX_DEBUG_CNTR : pdbgInfo->index;

		while(ii < totalIDX)
		{
			if (pdbgInfo->counter[startIdx] > 0)
			{
				__log("[index:%d testTime:%d, useRate:%d%], total:%d, average:%d, max:%d, counter:%d\n",
					ii,
					pdbgInfo->testTime[startIdx],
					pdbgInfo->useRate[startIdx],
					(__s32)pdbgInfo->totalTime[startIdx],
					(__s32)pdbgInfo->totalTime[startIdx]/pdbgInfo->counter[startIdx],
					(__s32)pdbgInfo->maxTime[startIdx],
					pdbgInfo->counter[startIdx]
					);
			}
			if(startIdx)
			{
				--startIdx;
			}
			else
			{
				startIdx	= CACTI_MAX_DEBUG_CNTR - 1;
			}
			ii++;
		}
		__log("========\n") ;
	}
//    pdbgInfo->lock.unlock(&pdbgInfo->lock);
#endif
}
#if 0
#define __REG(x)    (*(volatile unsigned int   *)(x))
#define TMRC_BASE   (0xf1c20c00)
#define TMRC_o_TMR5_CTL (0X60)
#define TMR5_R_TMR5_CTL __REG(TMRC_BASE + TMRC_o_TMR5_CTL)
#define TMRC_o_TMR5_Low     (0X6c)
#define TMR5_R_TMR5_LOW __REG(TMRC_BASE + TMRC_o_TMR5_Low)
#define TMRC_o_TMR5_High     (0X70)
#define TMR5_R_TMR5_HIGH __REG(TMRC_BASE + TMRC_o_TMR5_High)


void SysTimeInit(void)
{
	TMR5_R_TMR5_CTL |= 1U<<0;
}
/*******************************************************************************
Function name: GetSysTick
Description:
	从20开始,芯片有一个专门的硬件计数器用于计时. 默认24M,所以除以24000就是毫秒
Parameters:

Return:
	单位:ms
Time: 2011/9/29
*******************************************************************************/
__u32 GetSysTime(void)
{
	TMR5_R_TMR5_CTL |= 1U<<5;
	return (__u32)(((__u64)TMR5_R_TMR5_HIGH << 32 | TMR5_R_TMR5_LOW)/24000);
}
#endif

