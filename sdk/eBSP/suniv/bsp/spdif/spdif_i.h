/* 
******************************************************************************* 
*           				eBase 
*                 the Abstract of Hardware 
*                     
* 
*              (c) Copyright 2006-2010, ALL WINNER TECH. 
*           								All Rights Reserved 
* 
* File     :  spdif_i.h 
* Date     :  2011/3/7 14:30 
* By       :  Sam.Wu
* Version  :  V1.00 
* Description :  
* Update   :  date      author      version     
*
* notes    :
*******************************************************************************
*/
#ifndef _SPDIF_I_H_
#define _SPDIF_I_H_

#include "..\\bsp_i.h"

extern u32 g_spdifMemBase;
#define SPDIF_MEM_BASE   g_spdifMemBase
#include "spec_spdif.h"



#include <stdarg.h>
#define BSP_SPDIF_DBG    (1)

#if BSP_SPDIF_DBG
#define SPDIF_inf(...)  do{\
    if (NULL != OSAL_printf){OSAL_printf(__VA_ARGS__);}\
}while(0)

#define SPDIF_msg(...)  do{\
    if (NULL != OSAL_printf){\
    OSAL_printf("[MSG]L%d(%s):", __LINE__, __FILE__),OSAL_printf(__VA_ARGS__);}\
}while(0)
#else
#define SPDIF_inf(...)     
#define SPDIF_msg(...)     
#endif//if CSP_SPDIF_DBG

#define SPDIF_wrn(...)  do{\
    if (NULL != OSAL_printf){\
    OSAL_printf("[WRN!]L%d(%s):", __LINE__, __FILE__),OSAL_printf(__VA_ARGS__);}\
}while(0)

#define  SPDIF_CHECK_NULL_PARA(hdl, retVal) do{\
    if(NULL == hdl){SPDIF_wrn("NULL Para!!\n"); return retVal;}\
}while(0)

typedef struct _DevSpdif{
    __bool      used;
    __hdle      hPins;
    __hdle      hSpdifClkMod;
    __hdle      hSpdifClkApbGate;
}DevSpdif_t;

#endif //#ifndef _SPDIF_I_H_
