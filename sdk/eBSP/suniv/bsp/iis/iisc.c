/* 
******************************************************************************* 
*           				eBSP 
*                 the Abstract of Hardware 
*                     
* 
*              (c) Copyright 2006-2010, ALL WINNER TECH. 
*           								All Rights Reserved 
* 
* File     :  iisc.c
* Date     :  2010/12/29 11:17 
* By       :  Sam.Wu
* Version  :  V1.00 
* Description :  
* Update   :  date      author      version     notes    
******************************************************************************* 
*/ 

#include "iis_i.h"
#include "spec_iis.h"

static const BClkSetInf_t _BClkInfo[] =
{
  {16, 128, 4},     {16, 192, 6},    {16, 256, 8},    {16, 384, 12}, {16, 512, 16},   {16, 768, 0xff},
  {24, 128, 0xff},  {24, 192, 4},    {24, 256, 0xff}, {24, 384, 8},  {24, 512, 0xff}, {24, 768, 16},
  {32, 128, 2},     {32, 192, 0xff}, {32, 256, 4},    {32, 384, 6},  {32, 512, 8},    {32, 768, 12},
};

#define _KHz            (1000)
#define _INVAL_DIV      (0XFF)

static const MClkSetInf_t  _MclkInfo[] =
{
    //fs,    MClk/fs, auPLL/MClk, auPLL select
    {_KHz*8,   128,  24,   1},  {_KHz*8,   192, 16,   1}, {_KHz*8,   256, 12,   1}, {_KHz*8,   384, 8,    1}, {_KHz*8,   512, 6,    1}, {_KHz*8,   768, 4,    1},
    {_KHz*16,  128,  12,   1},  {_KHz*16,  192, 8,    1}, {_KHz*16,  256, 6,    1}, {_KHz*16,  384, 4,    1}, {_KHz*16,  512, 0XFF, 1}, {_KHz*16,  768, 2,    1},
    {_KHz*32,  128,  6,    1},  {_KHz*32,  192, 4,    1}, {_KHz*32,  256, 0XFF, 1}, {_KHz*32,  384, 2,    1}, {_KHz*32,  512, 0XFF, 1}, {_KHz*32,  768, 1,    1},
    {_KHz*64,  128,  0XFF, 1},  {_KHz*64,  192, 2,    1}, {_KHz*64,  256, 0XFF, 1}, {_KHz*64,  384, 1,    1}, {_KHz*64,  512, 0XFF, 1}, {_KHz*64,  768, 0XFF, 1},
    {_KHz*128, 128,  0XFF, 1},  {_KHz*128, 192, 1,    1}, {_KHz*128, 256, 0XFF, 1}, {_KHz*128, 384, 0XFF, 1}, {_KHz*128, 512, 0XFF, 1}, {_KHz*128, 768, 0XFF, 1},
    {_KHz*12,  128,  16,   1},  {_KHz*12,  192, 0XFF, 1}, {_KHz*12,  256, 8,    1}, {_KHz*12,  384, 0XFF, 1}, {_KHz*12,  512, 4,    1}, {_KHz*12,  768, 0XFF, 1},
    {_KHz*24,  128,  8,    1},  {_KHz*24,  192, 0XFF, 1}, {_KHz*24,  256, 4,    1}, {_KHz*24,  384, 0XFF, 1}, {_KHz*24,  512, 2,    1}, {_KHz*24,  768, 0XFF, 1},
    {_KHz*48,  128,  4,    1},  {_KHz*48,  192, 0XFF, 1}, {_KHz*48,  256, 2,    1}, {_KHz*48,  384, 0XFF, 1}, {_KHz*48,  512, 1,    1}, {_KHz*48,  768, 0XFF, 1},
    {_KHz*96,  128,  2,    1},  {_KHz*96,  192, 0XFF, 1}, {_KHz*96,  256, 1,    1}, {_KHz*96,  384, 0XFF, 1}, {_KHz*96,  512, 0XFF, 1}, {_KHz*96,  768, 0XFF, 1},
    {_KHz*192, 128,  1,    1},  {_KHz*192, 192, 0XFF, 1}, {_KHz*192, 256, 0XFF, 1}, {_KHz*192, 384, 0XFF, 1}, {_KHz*192, 512, 0XFF, 1}, {_KHz*192, 768, 0XFF, 1},
                                                                                                                                             
    {11025,    128,  16,   0},  {11025,    192, 0XFF, 0}, {11025,    256, 8,    0}, {11025,    384, 0XFF, 0}, {11025,    512, 4,    0}, {11025,    768, 0XFF, 0},
    {22050,    128,  8,    0},  {22050,    192, 0XFF, 0}, {22050,    256, 4,    0}, {22050,    384, 0XFF, 0}, {22050,    512, 2,    0}, {22050,    768, 0XFF, 0},
    {44100,    128,  4,    0},  {44100,    192, 0XFF, 0}, {44100,    256, 2,    0}, {44100,    384, 0XFF, 0}, {44100,    512, 1,    0}, {44100,    768, 0XFF, 0},
    {88200,    128,  2,    0},  {88200,    192, 0XFF, 0}, {88200,    256, 1,    0}, {88200,    384, 0XFF, 0}, {88200,    512, 0XFF, 0}, {88200,    768, 0XFF, 0},
    {176400,   128,  1,    0},  {176400,   192, 0XFF, 0}, {176400,   256, 0XFF, 0}, {176400,   384, 0XFF, 0}, {176400,   512, 0XFF, 0}, {176400,   768, 0XFF, 0},
};


u32  g_iisMemBase = 0;
IisIF_t g_iisIf = {0};

static const unsigned _mclkDivMap[] = {1,2,4,6,8,12, 16, 24, 32, 48, 64};

//set MCLK divide ratio from Audio PLL
__inline __s32 _MClk_set_divide_ratio(unsigned divideRatio)
{
    int i = 0;

    for (i = 0; i < sizeof(_mclkDivMap)/sizeof(unsigned); i++)
    {
        if (_mclkDivMap[i] == divideRatio)
        {
            SET_BITS(IIS_REG_CLK_DIV, MCLK_DIV_RATIO_POS, MCLK_DIV_RATIO_LEN, i);
            return EBASE_TRUE;
        }
    }

    IIS_msg("mclk division %d parameter is invalid!\n", divideRatio);
    return EBASE_FALSE;
}

//get MCLK divide ratio from Audio PLL
__inline __s32 _MClk_get_divide_ratio(void)
{
    unsigned divideRatio = 0;
    int i = 0;
    const unsigned bitsVal = 
        GET_BITS_VAL(IIS_REG_CLK_DIV, MCLK_DIV_RATIO_POS, MCLK_DIV_RATIO_LEN);

    for (i = 0; i < sizeof(_mclkDivMap)/sizeof(unsigned); i++)
    {
    	if (i == bitsVal){
            return _mclkDivMap[i];
    	}
    }

    IIS_msg("Exception to get MClk!!!\n", divideRatio);
    return EBASE_FALSE;
}

#define _CHECK_DEV_TYPE(uDevType)   do\
{\
    if (AUDIO_BSP_DEV_TYPE_PLAY != uDevType){\
        IIS_msg("OOPS!! IISC can only support player now!!\n");\
        return EBASE_FALSE;}\
} while (0)


static const unsigned _bclkDivMap[] = {2,4,6,8,12, 16, 32, 64};

//set BCLK divide ratio from MClk
__inline __s32 _BClk_set_divide_ratio(unsigned divideRatio)
{
    int i = 0;

    for (i = 0; i < sizeof(_bclkDivMap)/sizeof(unsigned); i++)
    {
        if (_bclkDivMap[i] == divideRatio){
            SET_BIT(IIS_REG_CLK_DIV, MCLK_OUTPUT_EN_BIT);/////////////////////////////////
            SET_BITS(IIS_REG_CLK_DIV, BCLK_DIV_RATIO_POS, BCLK_DIV_RATIO_LEN, i);
            return EBASE_TRUE;
        }
    }
    
    IIS_msg("bclk division %d parameter is invalid!\n", divideRatio);
    return EBASE_FALSE;
}

//get bCLK divide ratio from MClk
__inline __s32 _BClk_get_divide_ratio(void)
{
    unsigned divideRatio = 0;
    int i = 0;
    const unsigned bitsVal = 
        GET_BITS_VAL(IIS_REG_CLK_DIV, BCLK_DIV_RATIO_POS, BCLK_DIV_RATIO_LEN);

    for (i = 0; i < sizeof(_bclkDivMap)/sizeof(unsigned); i++)
    {
        if (i == bitsVal){
            return _bclkDivMap[i];
        }
    }

    IIS_msg("Exception to get bit clock!!!\n", divideRatio);
    return EBASE_FALSE;
}

#define _I2S_PINS_NUM       (8)

__inline s32 _i2s_request_pins(void)
{
    user_gpio_set_t i2sPinsSet[_I2S_PINS_NUM] = {0};


    
    
    if(g_iisIf.hPins){

        eLIBs_printf("pins of iis are already requested.\n");
        IIS_msg("pins of iis are already requested.\n");
        return EBASE_FALSE;
    }
    if(OSAL_Script_FetchMainKey_GPIO_Data("iis_para", i2sPinsSet, _I2S_PINS_NUM)){

	eLIBs_printf("Fail to get i2s pins info from script.\n");
	IIS_msg("Fail to get i2s pins info from script.\n");
        return EBASE_FALSE;
    }
    g_iisIf.hPins = OSAL_GPIO_Request(i2sPinsSet, _I2S_PINS_NUM);
    if(!g_iisIf.hPins){

	eLIBs_printf("Fail to request pins for i2s.\n");
	IIS_msg("Fail to request pins for i2s.\n");
        return EBASE_FALSE;
    }

    return EBASE_TRUE;
}

__inline s32 _i2s_release_pins(void)
{
    if(g_iisIf.hPins){
        OSAL_GPIO_Release(g_iisIf.hPins, 1);
    }
    g_iisIf.hPins = 0;

    return EBASE_FALSE;
}

__inline s32 _i2s_request_clks(void)
{

    if(!g_iisIf.hApbI2sClk)
    {
        g_iisIf.hApbI2sClk = OSAL_CCMU_OpenMclk(CSP_CCM_MOD_CLK_APB_DAUDIO);
    }
    if(!g_iisIf.hMOdI2sClk)
    {
        g_iisIf.hMOdI2sClk = OSAL_CCMU_OpenMclk(CSP_CCM_MOD_CLK_DAUDIO);
    }
    if(!g_iisIf.hMOdI2sClk || !g_iisIf.hApbI2sClk)
    {
        IIS_msg("Fail to open mod clk for i2s.hApbClk=%d,hModClk=%d.\n", g_iisIf.hApbI2sClk, g_iisIf.hMOdI2sClk);
        return EBASE_FALSE;
    }


	OSAL_CCMU_SetMclkSrc(g_iisIf.hMOdI2sClk,CSP_CCM_SYS_CLK_AUDIO_PLL_8X);

	
    OSAL_CCMU_MclkOnOff(g_iisIf.hMOdI2sClk, 1);
    OSAL_CCMU_MclkOnOff(g_iisIf.hApbI2sClk, 1);
  	OSAL_CCMU_MclkReset(g_iisIf.hMOdI2sClk, 0);


    return EBASE_TRUE;
}

__inline s32 _i2s_release_clks(void)
{
    if(g_iisIf.hApbI2sClk){
        OSAL_CCMU_MclkOnOff(g_iisIf.hApbI2sClk, 0);
        OSAL_CCMU_CloseMclk(g_iisIf.hApbI2sClk);
        g_iisIf.hApbI2sClk = 0;
    }
    if(g_iisIf.hMOdI2sClk){
        OSAL_CCMU_MclkOnOff(g_iisIf.hMOdI2sClk, 0);
        OSAL_CCMU_CloseMclk(g_iisIf.hMOdI2sClk);
        g_iisIf.hMOdI2sClk = 0;
    }

    return EBASE_TRUE;
}


__s32 BSP_IIS_Init(void)
{
    int i = 0;

    __msg("BSP_IIS_Init...\n");  

    g_iisMemBase = (u32)OSAL_io_remap(IIS_PHY_MEM_BASE, IIS_PHY_MEM_SZ);
    if (!g_iisMemBase){
        IIS_msg("Fail to get memory base!!\n");
        return EBASE_FALSE;
    }


    if(EBASE_TRUE != _i2s_request_clks()){
	    __msg("iis request clks failed...\n");  	
        _i2s_release_clks();
        return EBASE_FALSE;
    }


    if(EBASE_TRUE != _i2s_request_pins()){
	    __msg("iis request pins failed...\n");  			
        _i2s_release_pins();
        return EBASE_FALSE;
    }



    //Global Enable Digital Audio Interface
    SET_BIT(IIS_REG_CTL, GLOBAL_EN_BIT);

    //Delay some cycles to wait hardware ready
    for(i = 0x40; i--;);

    CLEAR_BIT(IIS_REG_CTL, IF_SEL_BIT);//Set interface to IIS
    CLEAR_BIT(IIS_REG_CTL, MODE_SEL_BIT);//set Mode to master

    //Clear TX and RX counter
    IIS_REG_TX_CNT  = 0;
    IIS_REG_RX_CNT  = 0;


    return EBASE_TRUE;
}

__s32 BSP_IIS_Exit(void)
{
    __msg("BSP_IIS_Exit...\n");  

    //Disable the digital audio interface
    IIS_REG_CTL = 0;
    _i2s_release_clks();
    _i2s_release_pins();

    return EBASE_TRUE;
}



__s32 BSP_IIS_Enable(__u32 uDevType)
{
    _CHECK_DEV_TYPE(uDevType);

    //Enable the TX for play
    SET_BIT(IIS_REG_CTL, TX_EN_BIT);

//Set default IIS configure:
    //Set clock: MCLK divide ratio from Audio PLL to 2
    SET_BITS(IIS_REG_CLK_DIV, MCLK_DIV_RATIO_POS, MCLK_DIV_RATIO_LEN, 1U);
    SET_BIT(IIS_REG_CLK_DIV, MCLK_OUTPUT_EN_BIT);//Enable MCLK output

    //32bits word size, 16 bits sample resolution
    SET_BITS(IIS_REG_FMT0, WORD_SZ_POS, WORD_SZ_LEN, 3);//32 bits word size///////
    SET_BITS(IIS_REG_FMT0, SAMPLE_RES_POS, SAMPLE_RES_LEN, 0);//16 bits per sample
    CLEAR_BITS(IIS_REG_FMT0, DATA_FMT_POS, DATA_FMT_LEN);//Standard iis format

    //Enable SDO~SD03
   // SET_BIT(IIS_REG_CTL, SD03_EN_BIT);
   // SET_BIT(IIS_REG_CTL, SD02_EN_BIT);
   // SET_BIT(IIS_REG_CTL, SD01_EN_BIT);
    SET_BIT(IIS_REG_CTL, SD00_EN_BIT);

    //Set BCLK divide ratio from MCLK to 4
    SET_BITS(IIS_REG_CLK_DIV, BCLK_DIV_RATIO_POS, BCLK_DIV_RATIO_LEN, 1U);

    return EBSP_TRUE;
}

__s32 BSP_IIS_Disable(__u32 uDevType)
{
    _CHECK_DEV_TYPE(uDevType);

    //Disable irq
    CLEAR_BIT(IIS_REG_DMA_INT_CTL, TXF_EMP_DRQ_EN_BIT);
    //To disable Transmitter
    CLEAR_BIT(IIS_REG_CTL, TX_EN_BIT);

    return EBSP_TRUE;
}

__s32 BSP_IIS_Start(__u32 uDevType)
{
    _CHECK_DEV_TYPE(uDevType);
	
    __msg("BSP_IIS_Start...\n");  
		
    //FIFO Control
    //Flush TX and RX FIFO
    SET_BIT(IIS_REG_FIFO_CTL, TX_FLUSH_BIT);
    SET_BIT(IIS_REG_FIFO_CTL, RX_FLUSH_BIT);//needed for player??
    //Set RX FIFO Full Trigger level to half+1
    SET_BITS(IIS_REG_FIFO_CTL, RX_FIFO_FULL_TRIG_LEV_POS, RX_FIFO_FULL_TRIG_LEV_LEN, 
        ( 1<<(RX_FIFO_FULL_TRIG_LEV_LEN - 1) ) );//need for play??
    //Set TX FIFO Empty Trigger level to half
    SET_BITS(IIS_REG_FIFO_CTL, TX_FIFO_EMP_TRIG_LEV_POS, TX_FIFO_EMP_TRIG_LEV_LEN, 
        ( 1<<(TX_FIFO_EMP_TRIG_LEV_LEN - 1) ) );


    //Set significant bits of TX FIFO REG at low position part [ws-1, 0]
    SET_BIT(IIS_REG_FIFO_CTL, TX_INPUT_MODE_BIT);/////////////////////////////////

    //Set significant bits of RX FIFO REG at low position part [ws-1, 0]
    SET_BITS(IIS_REG_FIFO_CTL, RXF_OUT_MODE_POS, RXF_OUT_MODE_LEN, 1);

    //To start work
    SET_BIT(IIS_REG_FIFO_CTL, TX_FLUSH_BIT);//Flush TX FIFO
    SET_BIT(IIS_REG_DMA_INT_CTL, TXF_EMP_DRQ_EN_BIT);//Enable DRQ for playing


    return EBASE_TRUE;
}

__s32 BSP_IIS_Stop(__u32 uDevType)
{
    _CHECK_DEV_TYPE(uDevType);


    __msg("BSP_IIS_Stop...\n");  

    //Disable DRQ for playing
    CLEAR_BIT(IIS_REG_DMA_INT_CTL, TXF_EMP_DRQ_EN_BIT);

    //Flush TX FIFO
    SET_BIT(IIS_REG_FIFO_CTL, TX_FLUSH_BIT);/////////////////////////////////

    return EBASE_TRUE;
}

__s32 BSP_IIS_Pause(__u32 uDevType, __s32 nMode)
{
    _CHECK_DEV_TYPE(uDevType);

    switch (nMode)
    {
    case AUDIO_BSP_DEV_PAUSE:
        CLEAR_BIT(IIS_REG_DMA_INT_CTL, TXF_EMP_DRQ_EN_BIT);
    	break;//end case
    
    case AUDIO_BSP_DEV_CONINUE:
        SET_BIT(IIS_REG_DMA_INT_CTL, TXF_EMP_DRQ_EN_BIT);
    	break;//end case
    
    default:
        IIS_msg("Undefined Mode %d!!\n", nMode);
        return EBASE_FALSE;
    }

    return EBASE_TRUE;
}

//Attention: sample width here is Sample Resolution!! user don't care WSS
__s32 BSP_IIS_SetSampWidth(__u32 uDevType, __u32 nSampRes)
{
    _CHECK_DEV_TYPE(uDevType);


    __msg("BSP_IIS_SetSampWidth nSampRes = %d...\n",nSampRes);  

    switch (nSampRes)
    {
    case 16:
        CLEAR_BITS(IIS_REG_FMT0, SAMPLE_RES_POS, SAMPLE_RES_LEN);
    	break;//end case
    
    case 20:
        SET_BITS(IIS_REG_FMT0, SAMPLE_RES_POS, SAMPLE_RES_LEN, 1U);
        break;//end case

    case 24:
        SET_BITS(IIS_REG_FMT0, SAMPLE_RES_POS, SAMPLE_RES_LEN, 2U);
        break;//end case
    
    default:
        IIS_msg("sample width can only support 16/20/24 bits!\n");
        return EBASE_FALSE;
    }

    return EBASE_TRUE;
}

__s32 BSP_IIS_GetSampWidth(__u32 uDevType)
{
    if (AUDIO_BSP_DEV_TYPE_PLAY != uDevType){
        IIS_msg("OOPS!! Digital Audio interface can only suupport PLAYER now!!\n");
        return EBASE_FALSE;
    }

    return 16 + (GET_BITS_VAL(IIS_REG_FMT0, SAMPLE_RES_POS, SAMPLE_RES_LEN)<<2);
}

/*********************************************************************
* Method	 :    		BSP_IIS_SetSampRate
* Description: To set MClk and BClk to adjust sampling rate if available
* Parameters : 
	@__u32 uDevType 
	@__s32 nSampRate 
* Returns    :   __s32
* Note       :
*********************************************************************/
__s32 BSP_IIS_SetSampRate(__u32 uDevType, __s32 nSampRate)
{
    __s32 wordSelSz = 32;/////////////////////////////////set to 32 in enable
    int i = 0;
    const int NumOfMClkInfo = sizeof(_MclkInfo)/sizeof(MClkSetInf_t);
    const int NumOfBClkInfo = sizeof(_BClkInfo)/sizeof(BClkSetInf_t);
    const MClkSetInf_t* pMClkInfo = NULL;
    const BClkSetInf_t* pBClkInfo = NULL;
    int tmp = 0;
    int retCode = EBASE_FALSE;

   _CHECK_DEV_TYPE(uDevType);


    __msg("BSP_IIS_SetSampRate nSampRate = %d...\n",nSampRate);  

//Check whether exist MClk for user @nSampRate
    for (i = 0; i < NumOfMClkInfo; i++)
    {
        int k = 0;

        pMClkInfo = _MclkInfo + i;

        if (!(pMClkInfo->fs == nSampRate && _INVAL_DIV != pMClkInfo->auPllDivMclk) ){
            continue;
        }
        IIS_msg("Found valid MClk/fs [%d] for samp rate [%d].\n", pMClkInfo->MClkDivFs, pMClkInfo->fs);

    	//if found valid MClk for @nSampRate, try to found valid BClk for word select size
        for (k = 0; k < NumOfBClkInfo; k++)
        {
        	pBClkInfo = _BClkInfo + k;

            if (!(pBClkInfo->MClkDivFs == pMClkInfo->MClkDivFs
                  && _INVAL_DIV != pBClkInfo->MClkDivBClk) ){
                continue;
            }
            if (wordSelSz != pBClkInfo->wordSelSz){//WSS can auto adjust here, but I not do now
                continue;
            }
            IIS_msg("Found valid MClk/BClk [%d] for wss[%d].\n", pBClkInfo->MClkDivBClk, wordSelSz);

            //If execute here, then congratulations to get valid MClk and BClk
            g_iisIf.pBClkInfo = pBClkInfo;
            g_iisIf.pMClkInfo = pMClkInfo;
            break;/////////////////////////////////
        }

        if (NumOfBClkInfo > k){//condition match if found valid BClk
            break;/////break if found valid MClk and BClk
        }
    }
    //Check if braked by NumOfMClkInfo == i ?
    if (NumOfMClkInfo <= i){
        IIS_msg("Can't found MClk and BClk for Sample rate %d!\n", nSampRate);
        return EBASE_FALSE;
    }

//To set audio PLL frequency, MClk divide ratio and BClk divide ratio

	OSAL_CCMU_SetSrcFreq(CSP_CCM_SYS_CLK_AUDIO_PLL_8X, FREQ_AUDIO_PLL_HIGH);   //
	OSAL_CCMU_SetSrcFreq(CSP_CCM_SYS_CLK_AUDIO_PLL_8X, FREQ_AUDIO_PLL_LOW);   //
    tmp = pMClkInfo->bAuPllHigh ? FREQ_AUDIO_PLL_HIGH : FREQ_AUDIO_PLL_LOW;
    retCode = OSAL_CCMU_SetSrcFreq(CSP_CCM_SYS_CLK_AUDIO_PLL_8X, tmp);    
    if (retCode){
        IIS_msg("Fail to set audio pll freq with retCode=%d\n", retCode);
        return EBASE_FALSE;
    }

    //Wait some time to let hardware calm after adjust source clock
    for(tmp = 0x10000; tmp--;);

    retCode = _MClk_set_divide_ratio(pMClkInfo->auPllDivMclk);
    if (EBSP_TRUE != retCode){
        return retCode;
    }

    retCode = _BClk_set_divide_ratio(pBClkInfo->MClkDivBClk);
    if (EBSP_TRUE != retCode){
        return retCode;
    }
    IIS_msg("Succeed to set sample rate: auPll freq=%d, auPll/MClk=%d, MClk/BClk=%d\n", 
        pMClkInfo->bAuPllHigh ? FREQ_AUDIO_PLL_HIGH : FREQ_AUDIO_PLL_LOW, pMClkInfo->auPllDivMclk, pBClkInfo->MClkDivBClk);

    return retCode;
}

__s32 BSP_IIS_SetChannel(__u32 uDevType, __u32 nChnCnt)
{



    if (AUDIO_BSP_DEV_TYPE_PLAY != uDevType){
        IIS_msg("OOPS!! Digital Audio interface can only support PLAYER now!!\n");
        return EBASE_FALSE;
    }

    __msg("BSP_IIS_SetChannel nChnCnt = %d...\n",nChnCnt);  


    if (!(nChnCnt == 1 || nChnCnt == 2)){
        IIS_msg("OOPS! IIS channel number should be 1 or 2 only!\n");
        return EBASE_FALSE;
    }

    IIS_REG_TX_CHAN_SEL = nChnCnt - 1;

    return EBASE_TRUE;
}

__s32 BSP_IIS_GetSampleCnt(__u32 uDevType)
{
    if (AUDIO_BSP_DEV_TYPE_PLAY != uDevType){
        IIS_msg("OOPS!! Digital Audio interface can only support PLAYER now!!\n");
        return EBASE_FALSE;
    }

    return IIS_REG_TX_CNT;
}

__s32 BSP_IIS_SetSampleCnt(__u32 uDevType, __u32 nCnt)
{
    if (AUDIO_BSP_DEV_TYPE_PLAY != uDevType){
        IIS_msg("OOPS!! Digital Audio interface can only support PLAYER now!!\n");
        return EBASE_FALSE;
    }
    
    IIS_REG_TX_CNT = nCnt;

    return EBASE_TRUE;
}

__s32 BSP_IIS_GetVolume(__u32 uDevType)
{
    IIS_msg("IIS interface can't control audio volume!\n");
    return 0;
}

__s32 BSP_IIS_SetVolume(__u32 uDevType, __s32 nVolume)
{
    IIS_msg("IIS interface can't control audio volume!\n");
    return EBASE_FALSE;
}


__s32 BSP_IIS_GetPara(__u32 uDevType, __u32 uParType, __s32 para, void *pRet)
{
    int mClkDivideRatio = 0;
    const MClkSetInf_t* pMClkInfo = NULL;
    int i = 0;

    if (AUDIO_BSP_DEV_TYPE_PLAY != uDevType){
        IIS_msg("OOPS!! Digital Audio interface can only support PLAYER now!!\n");
        return EBASE_FALSE;
    }

    if (GET_IIS_PARA_TYPE_FSBETWEEN != uParType)
    {
        IIS_msg("Unknown parameter type when Get!!\n");
        return EBASE_FALSE;
    }

    mClkDivideRatio = _MClk_get_divide_ratio();
    if (EBASE_FALSE == mClkDivideRatio){
        IIS_msg("Fail to get MClk divide raio!\n");
        return EBASE_FALSE;
    }

    for (i = 0; i < sizeof(_MclkInfo)/sizeof(MClkSetInf_t); i++)
    {
    	pMClkInfo = _MclkInfo + i;

        if (pMClkInfo->fs == para && _INVAL_DIV != pMClkInfo->auPllDivMclk)
        {
            if (_MClk_get_divide_ratio() == pMClkInfo->auPllDivMclk){
                *(__u32*)pRet = pMClkInfo->MClkDivFs;
                return EBASE_TRUE;
            }
        }
    }

    IIS_msg("Fail to get Para!!\n");
    return EBASE_FALSE;
}

//Fifo address means tx fifo address now.
__s32 BSP_IIS_GetFifoAddr( __u32 uDevType )
{
    if (AUDIO_BSP_DEV_TYPE_PLAY != uDevType){
        IIS_msg("OOPS!! Digital Audio interface can only support PLAYER now!!\n");
        return EBASE_FALSE;
    }

    return (__s32)(g_iisMemBase + IIS_o_TX_FIFO_REG);
}
