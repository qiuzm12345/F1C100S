/*
*********************************************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*                                                 ADDA Module
*
*                                    (c) Copyright 2008-2009, kevin China
*                                             All Rights Reserved
*
* File    : adda_i.h
* By      : kevin
* Version : V1.0
* Date    : 2009-4-6 16:07
*********************************************************************************************************
*/
#ifndef _ADDA_I_H_
#define _ADDA_I_H_

#include "..\\bsp_i.h"

extern u32 g_addaMemBase;
#define ADDA_MOD_VIR_BASE   g_addaMemBase


#ifndef AUDIO_PLAY_DMA_USE_SRAM
#error "AUDIO_PLAY_DMA_USE_SRAM not define!"
#endif


#ifndef AUDIO_REC_DMA_USE_SRAM
#error "AUDIO_REC_DMA_USE_SRAM not define!"
#endif

 
#include <stdarg.h>
#define ADDA_inf(...)  do{\
    if (NULL != OSAL_printf){\
        OSAL_printf("INF:"),OSAL_printf(__VA_ARGS__);}\
}while(0)

#define ADDA_msg(...)  do{\
    if (NULL != OSAL_printf){\
        OSAL_printf("MSG:L%d(%s):", __LINE__, __FILE__),OSAL_printf(__VA_ARGS__);}\
}while(0)

#define ADDA_wrn(...)  do{\
    if (NULL != OSAL_printf){\
    OSAL_printf("WRN:L%d(%s):", __LINE__, __FILE__),OSAL_printf(__VA_ARGS__);}\
}while(0)

typedef struct _AudioCodecIf{
    __hdle          hClkApbCodec;//clock handle of CSP_CCM_MOD_CLK_APB_AUDIO_CODEC
    __hdle          hClkModCodec;//clock handle of CSP_CCM_MOD_CLK_AUDIO_CODEC
    u32             paVolWhenStandBy;
    struct{
        u32 dac         : 1;
        u32 fm          : 1;
        u32 lineIn      : 1;
        u32 reserved    : 29;
    }powerAmpUsers;
}
AudioCodecIf_t;
#endif //_ADDA_I_H_


