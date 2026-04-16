/* 
******************************************************************************* 
*           				eBase 
*                 the Abstract of Hardware 
*                     
* 
*              (c) Copyright 2006-2010, ALL WINNER TECH. 
*           								All Rights Reserved 
* 
* File     :  bsp_spdif.c 
* Date     :  2011/3/7 16:14 
* By       :  Sam.Wu
* Version  :  V1.00 
* Description :  
* Update   :  date      author      version     
*
* notes    :
*******************************************************************************
*/
#include "spdif_i.h"

u32 g_spdifMemBase = 0;
DevSpdif_t g_devSpdif = {0};

__s32 BSP_SPDIF_Init(void)
{




    EBSP_CPSR_REG cpsr = 0;
    //u32 spdifPins[SPDIF_PIN_MAX] = {SPDIF_MCLK,SPDIF_DI,SPDIF_DO};
    user_gpio_set_t spdifPinsSet[1] = {0};

	__msg("BSP_SPDIF_Init\n");

    ENTER_CRITICAL(cpsr);
    if(g_devSpdif.used)
    {
        __wrn("Spdif alreay inited yet!\n");
        EXIT_CRITICAL(cpsr);
        return EBASE_FALSE;
    }
    EXIT_CRITICAL(cpsr);

    g_spdifMemBase = (u32)OSAL_io_remap(SPDIF_PHY_MEM_BASE, SPDIF_MEM_SZ);
    if(!g_spdifMemBase){
        __wrn("Fail to io-remap!\n");
        return EBASE_FALSE;
    }
    
    g_devSpdif.used = 1;


    if(OSAL_Script_FetchMainKey_GPIO_Data("spdif_para", spdifPinsSet, 1)){
        __wrn("Fail to get pin info for spdif from script.\n");
        return EBASE_FALSE;
    }
    g_devSpdif.hPins = OSAL_GPIO_Request(spdifPinsSet, 1);
    if(!g_devSpdif.hPins){
        __wrn("Fail to request pins.\n");
        return EBASE_FALSE;
    }



    g_devSpdif.hSpdifClkApbGate = OSAL_CCMU_OpenMclk(CSP_CCM_MOD_CLK_APB_SPDIF);
    if(!g_devSpdif.hSpdifClkApbGate){
        __wrn("Fail to request apb_spdif clock.\n");
        return EBASE_FALSE;
    }
    g_devSpdif.hSpdifClkMod = OSAL_CCMU_OpenMclk(CSP_CCM_MOD_CLK_SPDIF);
    if(!g_devSpdif.hSpdifClkMod){
        __wrn("Fail to req mod_spdif clock.\n");
        OSAL_CCMU_CloseMclk(g_devSpdif.hSpdifClkApbGate);
        return EBASE_FALSE;
    }
    OSAL_CCMU_MclkOnOff(g_devSpdif.hSpdifClkApbGate, 1);
    OSAL_CCMU_MclkOnOff(g_devSpdif.hSpdifClkMod, 1);
  	OSAL_CCMU_MclkReset(g_devSpdif.hSpdifClkMod, 0);
  
    

    return EBASE_TRUE;
}

__s32 BSP_SPDIF_Exit(void)
{
    __msg("BSP_SPDIF_Exit\n");

    SPDIF_REG_GEN_CTL = 0;//disable spdif interface

    //OSAL_PIN_DEV_release(g_devSpdif.hPins);
    OSAL_GPIO_Release(g_devSpdif.hPins, 1);

    OSAL_CCMU_MclkOnOff(g_devSpdif.hSpdifClkApbGate, 0);
    OSAL_CCMU_CloseMclk(g_devSpdif.hSpdifClkApbGate);

    OSAL_CCMU_MclkOnOff(g_devSpdif.hSpdifClkMod, 0);
    OSAL_CCMU_CloseMclk(g_devSpdif.hSpdifClkMod);

    g_devSpdif.used = 0;


    return EBASE_TRUE;
}

#define _SPDIF_CHECK_TYPE(uDevType) do{\
    if(AUDIO_BSP_DEV_TYPE_PLAY != uDevType){\
        __wrn("spdif bsp can only support tx for player now!cann't support dev[%d].\n", uDevType);\
        return EBASE_FALSE;}\
} while (0)






__s32 BSP_SPDIF_Enable(__u32 uDevType)
{
    volatile SpdifGenCtl_t* pGenCtl     = (volatile SpdifGenCtl_t*)(g_spdifMemBase + SPDIF_o_GEN_CTL);
    volatile SpdifFifoCtl_t* pFifoCtl   = (volatile SpdifFifoCtl_t*)(g_spdifMemBase + SPDIF_o_FIFO_CTL);
    int i = 0;

    __msg("BSP_SPDIF_Enable\n");
    
    _SPDIF_CHECK_TYPE(uDevType);

    pGenCtl->resetBit = 1;
    pGenCtl->globeEnBit = 1;

    for (i = 0x400; i--;);//delay some time to wait hardware calm

    SPDIF_REG_TX_CNT = 0;

    //set default configure
    pFifoCtl->txFifoEmpTrigLevel = 0x10;
    pFifoCtl->txFifoInputModeBit = 1;//set valid data at LSB of tx_fifo_reg
    pFifoCtl->txFifoFlushBit     = 1;

    return EBASE_TRUE;
}

__s32 BSP_SPDIF_Disable(__u32 uDevType)
{

    __msg("BSP_SPDIF_Disable\n");


    SPDIF_REG_GEN_CTL = 0;//disable spdif interface

    return EBASE_TRUE;
}

__s32 BSP_SPDIF_SetSampRate(__u32 uDevType, __s32 nSampRate)
{
    volatile SpdifTxChSta_t* pTxChSta = (volatile SpdifTxChSta_t*)(SPDIF_o_TX_CHSTA0 + g_spdifMemBase);

    _SPDIF_CHECK_TYPE(uDevType);

    

    switch (nSampRate)
    {
    case 44100:
        pTxChSta->samplingFrq = 0;
        break;
    case 48000:
        pTxChSta->samplingFrq = 2;
        break;
    case 32000:
        pTxChSta->samplingFrq = 3;
        break;
    case 22050:
        pTxChSta->samplingFrq = 4;
        break;
    case 24000:
        pTxChSta->samplingFrq = 6;
        break;
    case 768000:
        pTxChSta->samplingFrq = 9;
        break;
    case 96000:
        pTxChSta->samplingFrq = 10;
        break;
    case 176400:
        pTxChSta->samplingFrq = 12;
        break;
    case 192000:
        pTxChSta->samplingFrq = 14;
        break;
    default:
        __wrn("sample rate[%d] cann't be supported by.\n", nSampRate);
        return EBASE_FALSE;
    }

    return EBASE_TRUE;
}

__s32 BSP_SPDIF_SetChannel(__u32 uDevType, __u32 nChnCnt)
{
    volatile SpdifTxChSta_t* pTxChSta = (volatile SpdifTxChSta_t*)(SPDIF_o_TX_CHSTA0 + g_spdifMemBase);

    pTxChSta->channelNo = nChnCnt;////

    return EBASE_TRUE;
}

__s32 BSP_SPDIF_SetSampWidth(__u32 uDevType, __u32 nSampWidth)
{
    volatile SpdifTxCfg_t* pTxCfg   = (volatile SpdifTxCfg_t*)(g_spdifMemBase + SPDIF_o_TX_CFG);
    volatile SpdifTxChSta_t* pTxChSta = (volatile SpdifTxChSta_t*)(SPDIF_o_TX_CHSTA0 + g_spdifMemBase);

    _SPDIF_CHECK_TYPE(uDevType);
    if(!(16 == nSampWidth || 20 == nSampWidth || 24 == nSampWidth))
    {
        __wrn("sample width [%d] not supported, can only 16/20/24.\n", nSampWidth);
        return EBASE_FALSE;
    }
    pTxCfg->txSampWidthSel = (nSampWidth - 16)>>2;

    if(24 == nSampWidth)
    {
        pTxChSta->maxWordLength = 1;//Maximum smaple word length is 24 bits
        pTxChSta->sampleWordWith = 5;
    }
    else
    {
        pTxChSta->maxWordLength = 0;
        pTxChSta->sampleWordWith = nSampWidth - 15;
    }

    return EBASE_TRUE;
}

__s32 BSP_SPDIF_Start(__u32 uDevType, __u32 start_mode)
{
    volatile SpdifIntCtl_t* pIntCtl = (volatile SpdifIntCtl_t*)(g_spdifMemBase + SPDIF_o_INT_CTL);
    volatile SpdifTxCfg_t* pTxCfg   = (volatile SpdifTxCfg_t*)(g_spdifMemBase + SPDIF_o_TX_CFG);
    volatile SpdifTxChSta_t* pTxChSta = (volatile SpdifTxChSta_t*)(SPDIF_o_TX_CHSTA0 + g_spdifMemBase);
    volatile SpdifFifoCtl_t* pFifoCtl   = (volatile SpdifFifoCtl_t*)(g_spdifMemBase + SPDIF_o_FIFO_CTL);

    _SPDIF_CHECK_TYPE(uDevType);

    pTxCfg->txEnBit = 1;//enable tx part
    pTxCfg->chStaModeBit = 1;//channel status A&B generated from tx_chaSta

    pTxChSta->clkAccuracy = 0;
    pTxChSta->appType = 0;//Consumer Application
    pTxChSta->cgms_a = 0;//copying permitted without restriction
    pTxChSta->originalFs = 0;//original fs not indicated


    if(!start_mode)//linear-PCM
    {
        pTxCfg->txDataTypeBit = 0;//linear pcm
        pTxCfg->unRunSampSelBit = 1;//send last sample when unRun

        //set tx channel status
    }
    else
    {
        pTxCfg->txDataTypeBit = 1;//raw data
        pTxCfg->unRunSampSelBit = 0;//send 0 when under run
    }

    pIntCtl->txFifoEmptyDrqEnBit = 1;
    pFifoCtl->txFifoFlushBit = 1;

    return EBASE_TRUE;
}

__s32 BSP_SPDIF_Stop(__u32 uDevType)
{
    volatile SpdifFifoCtl_t* pFifoCtl   = (volatile SpdifFifoCtl_t*)(g_spdifMemBase + SPDIF_o_FIFO_CTL);
    volatile SpdifIntCtl_t* pIntCtl = (volatile SpdifIntCtl_t*)(g_spdifMemBase + SPDIF_o_INT_CTL);
    
    _SPDIF_CHECK_TYPE(uDevType);
    pIntCtl->txFifoEmptyDrqEnBit = 0;
    pFifoCtl->txFifoFlushBit = 1;

    return EBASE_TRUE;
}

__s32 BSP_SPDIF_Pause(__u32 uDevType, __s32 nMode)
{
    volatile SpdifIntCtl_t* pIntCtl = (volatile SpdifIntCtl_t*)(g_spdifMemBase + SPDIF_o_INT_CTL);

    _SPDIF_CHECK_TYPE(uDevType);

    if(AUDIO_BSP_DEV_PAUSE == nMode)
    {
        pIntCtl->txFifoEmptyDrqEnBit = 0;
    }
    switch (nMode)
    {
    case AUDIO_BSP_DEV_PAUSE:
        pIntCtl->txFifoEmptyDrqEnBit = 0;
        break;
    case AUDIO_BSP_DEV_CONINUE:
        pIntCtl->txFifoEmptyDrqEnBit = 1;
        break;
    default:
        __wrn("Un-supported pause type [%d].\n", nMode);
        return EBASE_FALSE;
    }

    return EBASE_TRUE;
}

__s32 BSP_SPDIF_SetVolume(__u32 uDevType, __s32 nVolume)
{
    __wrn("SPDIF interface can't control audio volume!\n");
    
    return EBASE_FALSE;
}

__s32 BSP_SPDIF_GetVolume(__u32 uDevType)
{
    __wrn("SPDIF interface can't control audio volume!\n");

    return EBASE_FALSE;
}

__s32 BSP_SPDIF_GetSampleCnt(__u32 uDevType)
{
    _SPDIF_CHECK_TYPE(uDevType);

    return SPDIF_REG_TX_CNT;
}

__s32 BSP_SPDIF_SetSampleCnt(__u32 uDevType, __u32 nCnt)
{
    _SPDIF_CHECK_TYPE(uDevType);

    SPDIF_REG_TX_CNT = nCnt;

    return EBASE_TRUE;
}

// __s32 BSP_SPDIF_GetDmaCfg(__u32 uDevType)
// {
// 
// }

__s32 BSP_SPDIF_GetFifoAddr(__u32 uDevType)
{
    _SPDIF_CHECK_TYPE(uDevType);

    return g_spdifMemBase + SPDIF_o_TX_FIFO;
} 
