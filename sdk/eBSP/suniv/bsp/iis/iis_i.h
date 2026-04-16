/* 
******************************************************************************* 
*           				eBSP 
*                 the Abstract of Hardware 
*                     
* 
*              (c) Copyright 2006-2010, ALL WINNER TECH. 
*           								All Rights Reserved 
* 
* File     :  iis_i.h
* Date     :  2010/12/29 10:47 
* By       :  Sam.Wu
* Version  :  V1.00 
* Description :  
* Update   :  date      author      version     notes    
******************************************************************************* 
*/ 
#ifndef _IIS_I_H_
#define _IIS_I_H_

#include "..\\bsp_i.h"

extern u32 g_iisMemBase;
#define IIS_MOD_VIR_BASE    g_iisMemBase

#include <stdarg.h>
#define IIS_inf(...)  do{\
    if (NULL != OSAL_printf){\
        OSAL_printf(__VA_ARGS__);}\
}while(0)

#define IIS_msg(...)  do{\
    if (NULL != OSAL_printf){\
        OSAL_printf("L%d(%s):", __LINE__, __FILE__);\
        OSAL_printf(__VA_ARGS__);}\
}while(0)


typedef struct __MCLK_SET_INF
{
    __u32       fs;          //sample rate
    __u16       MClkDivFs;   // multiply of sample rate==MClk/SampRate

    __u8        auPllDivMclk;  //MClk division from audio PLL, 0xff is invalid
    __bool      bAuPllHigh;    // select mpll, 1 - 24.576 Mhz, 0 - 22.5792 Mhz

} MClkSetInf_t;


typedef struct __BCLK_SET_INF
{
    __u8        wordSelSz;      // word select size
    __u16       MClkDivFs;      // multi of sample rate== MClk/fs, 0xff is invalid
    __u8        MClkDivBClk;    // clock division for BClk from MClk, 0xff is invalid

} BClkSetInf_t;

typedef struct _iisIF{
    const MClkSetInf_t* pMClkInfo;
    const BClkSetInf_t* pBClkInfo;
    __hdle              hPins;
    __hdle              hMOdI2sClk;
    __hdle              hApbI2sClk;
}IisIF_t;

#endif //#ifndef _IIS_I_H_


