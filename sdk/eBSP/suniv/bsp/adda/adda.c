/*
*********************************************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*                                                 ADDA Module
*
*                                    (c) Copyright 2008-2009, kevin China
*                                             All Rights Reserved
*
* File    : adda.c
* By      : kevin
* Version : V1.0
* Date    : 2009-4-6 16:27
*********************************************************************************************************
*/

#include "adda_i.h"
#include "spec_adda.h"

u32 g_addaMemBase = 0;
u32 g_defaultset_vol = 0;  //cky add
static u32 gaudio_clk_base=0;
static u8 g_muteflag=0;
#define read3(reg)			(*(volatile unsigned long *)(reg))
#define write3(value,reg)	(*(volatile unsigned long *)(reg) = (value))
#define NOXIAOSHUFENPIN		1
AudioCodecIf_t gAudioCodecIf = {0};

//from xzd: must wait 3us to let writing take effect and avoid noise
__inline void _ADDA_wait_until_write_valid(void) 
{
    int i = 0;

    for(i=0; i<0x1000; i++);

    return;
}
static void
_adda_set_sampclk(u32 sampclk  )
{
	u32 PLL_AUDIO_pattern;
	 gaudio_clk_base = (u32)OSAL_io_remap(0x01c20000, 1024);
	 if(sampclk%1000)//22.5792Mhz 小数分频的设置 
	 {
#ifdef NOXIAOSHUFENPIN		
			write3(0x80004e14,(gaudio_clk_base+0x0008));
#else
			write3(0xc00186c2, gaudio_clk_base+0x0284);
			_ADDA_wait_until_write_valid();
			write3(0x81000200,(gaudio_clk_base+0x0008));
#endif
			_ADDA_wait_until_write_valid();
			_ADDA_wait_until_write_valid();
			_ADDA_wait_until_write_valid();
			_ADDA_wait_until_write_valid();
			_ADDA_wait_until_write_valid();
			_ADDA_wait_until_write_valid();
			_ADDA_wait_until_write_valid();
			_ADDA_wait_until_write_valid();
			_ADDA_wait_until_write_valid();
			_ADDA_wait_until_write_valid();
			_ADDA_wait_until_write_valid();
	 }else{							//由于 24.576MHZ 小数分屏不稳定，设为一般的24.576MHz
			write3(0x80005514,(gaudio_clk_base+0x0008));
			_ADDA_wait_until_write_valid();
			_ADDA_wait_until_write_valid();
			_ADDA_wait_until_write_valid();
			_ADDA_wait_until_write_valid();
			_ADDA_wait_until_write_valid();
			_ADDA_wait_until_write_valid();
			_ADDA_wait_until_write_valid();
			_ADDA_wait_until_write_valid();
			_ADDA_wait_until_write_valid();
			_ADDA_wait_until_write_valid();
			_ADDA_wait_until_write_valid();
			_ADDA_wait_until_write_valid();
			_ADDA_wait_until_write_valid();
			_ADDA_wait_until_write_valid();
	 }
}
static void 
_adda_clean_sampclk(void)
{
		u32 reg;
		reg=read3(gaudio_clk_base+0x0008);
		reg&=~(1<<31);
		write3(reg ,(gaudio_clk_base+0x0008));
		_ADDA_wait_until_write_valid();
		reg=read3(gaudio_clk_base+0x0284);
		reg&=~(1<<31);
		write3(reg,(gaudio_clk_base+0x0284));
}
static s32
_adda_release_clks(void)
{
    if (gAudioCodecIf.hClkApbCodec)
    {
        OSAL_CCMU_MclkOnOff(gAudioCodecIf.hClkApbCodec, 0);
        OSAL_CCMU_CloseMclk(gAudioCodecIf.hClkApbCodec);
        gAudioCodecIf.hClkApbCodec = NULL;
    }

    if (gAudioCodecIf.hClkModCodec){
        OSAL_CCMU_MclkOnOff(gAudioCodecIf.hClkModCodec, 0);
        OSAL_CCMU_CloseMclk(gAudioCodecIf.hClkModCodec);
        gAudioCodecIf.hClkModCodec = NULL;
    }

    return EBASE_TRUE;
}

static s32 
_adda_request_clks(void)
{

	u32 pllbase_addr=0xf1c20000;
	u32 reg;
	reg	=read3(pllbase_addr+0x0140);
	__wrn("audio codc clock 0x0140 regiser is 0x%x!\n",reg);
	reg	=read3(pllbase_addr+0x0068);
	__wrn("bus clock 0x0068 regiser is 0x%x!\n",reg);
	reg	=read3(pllbase_addr+0x02d0);
	__wrn("bus clock 0x02d0 reset regiser is 0x%x!\n",reg);
    if (gAudioCodecIf.hClkApbCodec || gAudioCodecIf.hClkModCodec){
        ADDA_wrn("Clocks for codec has been requested yet!\n");
        return EBASE_FALSE;
    }

    gAudioCodecIf.hClkApbCodec = OSAL_CCMU_OpenMclk(CSP_CCM_MOD_CLK_APB_AUDIO_CODEC);
    gAudioCodecIf.hClkModCodec = OSAL_CCMU_OpenMclk(CSP_CCM_MOD_CLK_AUDIO_CODEC);


    //eLIBs_printf("hClkApbCodec = 0x%x\n",gAudioCodecIf.hClkApbCodec);
    //eLIBs_printf("hClkModCodec = 0x%x\n",gAudioCodecIf.hClkModCodec);

    if (!gAudioCodecIf.hClkModCodec || !gAudioCodecIf.hClkApbCodec){
        ADDA_wrn("Failed to Open Clocks for Codec.\n");
        return EBASE_FALSE;
    }

    OSAL_CCMU_MclkOnOff(gAudioCodecIf.hClkApbCodec, 1);
    OSAL_CCMU_MclkOnOff(gAudioCodecIf.hClkModCodec, 1);
	OSAL_CCMU_MclkReset(gAudioCodecIf.hClkModCodec,0);
	reg	=read3(pllbase_addr+0x0140);
	__wrn("audio codc clock 0x0140 regiser is 0x%x!\n",reg);
	reg	=read3(pllbase_addr+0x0068);
	__wrn("bus clock 0x0068 regiser is 0x%x!\n",reg);
	reg	=read3(pllbase_addr+0x02d0);
	__wrn("bus clock 0x02d0 reset regiser is 0x%x!\n",reg);

    return EBASE_TRUE;
}

/*
*********************************************************************************************************
*                               AUDIO CODEC HARDWARE INIT
*
*Description: audio codec hardware init.
*
*Arguments  : none
*
*Return     : result;
*               EBASE_TRUE,    audio codec hardware init successed;
*               EBASE_FALSE,  audio codec hardware init failed;
*
*Revisions      :
*Ver  By  Date      Abstract
*1.0                initial
*1.1      09/09/11  Changed part of register default value for new platform
*********************************************************************************************************
*/
__s32 BSP_ADDA_Init()
{    
    volatile AdcAnaCtl_t* pAdcAnaCtlReg = NULL;
    volatile DacAnaCtl_t* pDacAnaCtl;
	u32 reg=0;
    __s32 ret;
    __s32 val;

    g_addaMemBase = (u32)OSAL_io_remap(_ADDA_PHY_BASE, _ADDA_MEM_SZ);
    if (!g_addaMemBase){
        ADDA_wrn("fail to get virtual mem base!\n");
        return EBSP_FALSE;
    }

    pDacAnaCtl = (volatile DacAnaCtl_t*)(ADDA_o_DAC_ANA_CTL + g_addaMemBase);
    
    if (EBASE_TRUE != _adda_request_clks()){
        _adda_release_clks();
		 ADDA_wrn("request_clks fail!\n");
        return EBASE_FALSE;
    }

	ret = esCFG_GetKeyValue("audio_para", "method", &val, 1);
	if(ret!= EPDK_OK)
	{
		val=0;
	}
	if(val)//交驱
	{
		pDacAnaCtl->HPCOMFC=0x0;
		pDacAnaCtl->HPCOMPretecEnBit=0;
//		eLIBs_printf("get audio driver para %d\n",val);
	}
	else if(0==val)//直驱
	{
		
		pDacAnaCtl->HPCOMFC=0x3;
	}
	_ADDA_wait_until_write_valid();
//    _ADDA_wait_until_write_valid();
	pDacAnaCtl->LeftAllInputPaMute=1;  
//	_ADDA_wait_until_write_valid();
	pDacAnaCtl->RightAllInputPaMute=1;
//	_ADDA_wait_until_write_valid();
	pDacAnaCtl->RightOutPutMixerCtlMute|=((1<<1)|(1<<2));
//	_ADDA_wait_until_write_valid();
	pDacAnaCtl->LeftOutPutMixerCtlMute|=((1<<1)|(1<<2));
//	_ADDA_wait_until_write_valid();
//	ADDA_R_ANA_TUNING = 0x44555556;
	_ADDA_wait_until_write_valid();		
	pDacAnaCtl->paNotMuteBit = 1;
	_ADDA_wait_until_write_valid();
    //eLIBs_printf("ADDA_R_DAC_DIGI_CTL = %x\n",ADDA_R_DAC_DIGI_CTL);
    //eLIBs_printf("ADDA_R_DAC_FIFO_CTL = %x\n",ADDA_R_DAC_FIFO_CTL);
    //eLIBs_printf("ADDA_R_DAC_FIFO_STA = %x\n",ADDA_R_DAC_FIFO_STA);
    //eLIBs_printf("ADDA_R_DAC_TX_DATA  = %x\n",ADDA_R_DAC_TX_DATA);
    //eLIBs_printf("ADDA_R_DAC_ANA_CTL  = %x\n",ADDA_R_DAC_ANA_CTL);
    //eLIBs_printf("ADDA_R_ANA_TUNING   = %x\n",ADDA_R_ANA_TUNING);
    //eLIBs_printf("ADDA_R_DAC_DEBUG    = %x\n",ADDA_R_DAC_DEBUG);
#if 1//cky add		
    

    //set registers to default value




    //enable Power Amplifier



    //let all src mute : pa mute
	pDacAnaCtl->paVolCtl=0x3b;
//    _ADDA_wait_until_write_valid();

    g_defaultset_vol = 1;
#endif

    return EBASE_TRUE;
}


/*
*********************************************************************************************************
*                               AUDIO CODEC HARDWARE EXIT
*
*Description: audio module hardware exit.-->To call this method only when driver removed!!
*
*Arguments  : none;
*
*Return     : result;
*               EBASE_TRUE,    audio codec hardware exit successed;
*               EBASE_FALSE,  audio codec hardware exit failed;
*
*Ver  By  Date      Abstract
*1.0                initial
*1.1      09/09/11  Changed part of register  value for new platform
*********************************************************************************************************
*/
__s32 BSP_ADDA_Exit(void)
{
    volatile DacAnaCtl_t* pDacAnaCtl = (volatile DacAnaCtl_t*)(ADDA_o_DAC_ANA_CTL + g_addaMemBase);
    volatile AdcAnaCtl_t* pAdcAnaCtl = (volatile AdcAnaCtl_t*)(ADDA_o_ADC_ANA_CTL + g_addaMemBase);
    volatile DacDigiCtl_t* pDacDigiCtl = (volatile DacDigiCtl_t*)(ADDA_o_DAC_DIGI_CTL + g_addaMemBase);
    //ADDA_R_ANA_TUNING   = 0x15f0a555;
    //ADDA_R_ADC_ANA_CTL  = 0x0534016;//let alone adc now, or it flies!

    //let all src mute : pa mute
    pDacAnaCtl->paNotMuteBit = 0;
    _ADDA_wait_until_write_valid();

    pDacAnaCtl->lDacEnBit = 0;
    _ADDA_wait_until_write_valid();

    pDacAnaCtl->rDacEnBit = 0;
    _ADDA_wait_until_write_valid();

    pDacDigiCtl->dacDigiPartEnBit = 0;
    _ADDA_wait_until_write_valid();
    
    //disable power amplifying
  //  pAdcAnaCtl->powerAmpEnBit = 0;
   // _ADDA_wait_until_write_valid();

    _adda_release_clks();
    _adda_clean_sampclk();
    return EBASE_TRUE;
}
/*
*********************************************************************************************************
*                               ADDA Standby
*
*Description: ADDA Enter standby mode
*
*Arguments  : none;
*
*Return     : result;
*           EBASE_TRUE,    audio codec enter standby successed;
*           EBASE_FALSE,  audio codec enter standby failed;
*
*Ver  By  Date      Abstract
*1.0                initial
*********************************************************************************************************
*/
__s32 BSP_ADDA_EnterStandby(void)
{
    volatile DacAnaCtl_t* pDacAnaCtl = (volatile DacAnaCtl_t*)(ADDA_o_DAC_ANA_CTL + g_addaMemBase);
    volatile AdcAnaCtl_t* pAdcAnaCtl = (volatile AdcAnaCtl_t*)(ADDA_o_ADC_ANA_CTL + g_addaMemBase);
    
    gAudioCodecIf.paVolWhenStandBy = pDacAnaCtl->paVolCtl;//note volume for recover when exit stand by

    //set PA  volume control to 0
    for (; pDacAnaCtl->paVolCtl > 0; )
    {
        --pDacAnaCtl->paVolCtl;
    	_ADDA_wait_until_write_valid();
    }

    //set pa to mute
    //pDacAnaCtl->paNotMuteBit = 0;
    //_ADDA_wait_until_write_valid();

    pDacAnaCtl->rDacEnBit = 0;
    pDacAnaCtl->lDacEnBit = 0;
    _ADDA_wait_until_write_valid();

    pDacAnaCtl->paNotMuteBit = 0;
    _ADDA_wait_until_write_valid();

    return EBASE_TRUE;
}

/*
*********************************************************************************************************
*                               ADDA exit Standby
*
*Description: ADDA exit standby mode
*
*Arguments  : none;
*
*Return     : result;
*           EBASE_TRUE,    audio codec exit standby successed;
*           EBASE_FALSE,  audio codec exit standby failed;
*
*Ver  By  Date      Abstract
*1.0                initial
*********************************************************************************************************
*/
__s32 BSP_ADDA_ExitStandby(void)
{
    volatile DacAnaCtl_t* pDacAnaCtl = (volatile DacAnaCtl_t*)(ADDA_o_DAC_ANA_CTL + g_addaMemBase);
    volatile AdcAnaCtl_t* pAdcAnaCtl = (volatile AdcAnaCtl_t*)(ADDA_o_ADC_ANA_CTL + g_addaMemBase);

   	pDacAnaCtl->paNotMuteBit=1;
    _ADDA_wait_until_write_valid();

//enable DAC Analog Right/left channel Enable
    pDacAnaCtl->rDacEnBit = pDacAnaCtl->lDacEnBit = 1;
    _ADDA_wait_until_write_valid();

    //Allow input source not mute.
    //pDacAnaCtl->paNotMuteBit = 1;
    //_ADDA_wait_until_write_valid();

    for (; pDacAnaCtl->paVolCtl < gAudioCodecIf.paVolWhenStandBy; )
    {
        ++pDacAnaCtl->paVolCtl;
    	_ADDA_wait_until_write_valid();
    }

    return EBASE_TRUE;
}

static 
void init_agc_function ( )
{
	u32 val;


	val = (*(volatile unsigned long *)(0Xf1C23C00+AC_O_ADC_DAP_CTR));//AC_ADC_DAP_LCTR	;//AC_ADC_DAP_CTR;        (*(volatile unsigned long *)(0Xf1C23C70));//                                                                                                                                                                                                                                                                             
	
	val |=(1 << 31);
	//(*(volatile unsigned long *)(0Xf1C23C00+AC_O_ADC_DAP_CTR))= val;
	AC_ADC_DAP_CTR=val;
	//writel(reg_val,AC_ADC_DAP_CTR);
	AC_ADC_DAP_LCTR=0x127101;//writel(0x127106,AC_ADC_DAP_LCTR);
	AC_ADC_DAP_RCTR=0x127101;//writel(0x127106,AC_ADC_DAP_RCTR);
	AC_ADC_DAP_PARA=0x36362828;//writel(0x36362828,AC_ADC_DAP_PARA);
	AC_ADC_DAP_LDAT=0x03003;//writel(0x01D0095,AC_ADC_DAP_LDAT);
	AC_ADC_DAP_RDAT=0x03003;//writel(0x01D0095,AC_ADC_DAP_RDAT);
	ADC_DAP_HPFC=0xFCABB3;//writel(0xFCABB3,ADC_DAP_HPFC);
	val=AC_ADC_DAP_CTR;//reg_val = readl(AC_ADC_DAP_CTR);
	val &= ~(1 << 30);
	val &=~(1 << 31);
	AC_ADC_DAP_CTR=val;//writel(reg_val,AC_ADC_DAP_CTR);*/
}
 
static  void exit_agc_function(void)
{
		u32 reg_val ;
		reg_val =AC_ADC_DAP_CTR;
		reg_val &= ~(1 << 31);
		reg_val &= ~(1 << 30);
		AC_ADC_DAP_CTR=reg_val;
}
 //when value ==1,gain== 24db  3db/step
 //when value =0 gain=0;
 //value  rang is 0 -7
static s32 set_premic_gain( s32 value)
{
	volatile AdcAnaCtl_t* pAdcAnaCtl = (volatile AdcAnaCtl_t*)(0x24 + 0Xf1C23C00);
	pAdcAnaCtl->micPreAmpEnBit=1;
	if(value>7||value<0)
		return -1;
	pAdcAnaCtl->micPreAmpGainCtl=value;

	return 0;
}
 //value  rang is 0-7
 //	  -4.5 db - 6db 1.6 db /step
 
static s32 set_nmic_gain( s32 value)
{
	volatile AdcAnaCtl_t* pAdcAnaCtl = (volatile AdcAnaCtl_t*)(0x24 + 0Xf1C23C00);
	if(value>7||value<0)
			return -1;
	pAdcAnaCtl->MictoLRMirerGain=value;
	return 0;
}
 //value rang is 0-7
 //0db -14db 2 db/step
 static s32 set_fm_gain( s32 value)
{
	volatile AdcAnaCtl_t* pAdcAnaCtl = (volatile AdcAnaCtl_t*)(0x24 + 0Xf1C23C00);
	if(value>7||value<0)
		return -1;
	pAdcAnaCtl->FMtoLRMirerGain=value;
	return 0;

}
  //value rang is 0-7
 //0db -14db 2 db/step
 static s32 set_linein_gain( s32 value)
 {
	volatile AdcAnaCtl_t* pAdcAnaCtl = (volatile AdcAnaCtl_t*)(0x24 + 0Xf1C23C00);
	if(value>7||value<0)
		return -1;
	pAdcAnaCtl->LineintoLRMirerGain	=value;
	return 0;

 }


/*********************************************************************
* Method	 :    		_enable_play_dev
* Description:
* Parameters : 
* Returns    :   void
* Note       : 1, Enable DAC to Digital Part
               2, Enable DAC Analog Part.
               3, Enable all source not mute bit
               4. set volume
               5, Enable DRQ of DAC.
*********************************************************************/
__inline void _enable_play_dev() 
{
    volatile DacFifoCtl_t* pDacFifoCtl  = (volatile DacFifoCtl_t*)(ADDA_o_DAC_FIFO_CTL + g_addaMemBase);
    volatile DacAnaCtl_t* pDacAnaCtl    = (volatile DacAnaCtl_t*)(ADDA_o_DAC_ANA_CTL + g_addaMemBase);
    volatile DacDigiCtl_t* pDacDigiCtl  = (volatile DacDigiCtl_t*)(ADDA_o_DAC_DIGI_CTL + g_addaMemBase);
	u32 dacDigiCtl;
	init_agc_function();
    //start digital audio interface--enable digital part control
    pDacDigiCtl->dacDigiPartEnBit = 1;

//    SET_BITS(ADDA_R_DAC_DIGI_CTL, DAC_QUANTI_LEVEL_POS, DAC_QUANTI_LEVEL_LEN, 0U);

    //set digital volume to the max value, DV=(dvc[5:0]-2)*(-1.16dB).
    pDacDigiCtl->digiVolCtl = 0;//0 is max
 

    //flush TX FIFO
    pDacFifoCtl->fifoFlushBit = 1;

    //set TX FIFO empty trigger level to default value: half + 1
    pDacFifoCtl->fifoEmpTrigLevel = 0x3f;


	pDacFifoCtl->DACTXFifoLevel |= (1<<0|1<<1);

    //When DAC fifo under run, make it send 0, not last sample 
    pDacFifoCtl->unRunSampSelBit = 1;

    //enable pa
    //SET_BIT(ADDA_R_ADC_ANA_CTL, POW_AMP_EN_BIT);//power amplify enabled when init

    //make sure all input sources to PA not mute
   // pDacAnaCtl->paNotMuteBit        = 1;
	
	//_ADDA_wait_until_write_valid();
    gAudioCodecIf.powerAmpUsers.dac = 1;


    //enable DAC Analog Right/Left channel
    pDacAnaCtl->rDacEnBit = pDacAnaCtl->lDacEnBit = 1;


    //select road to dac_to_pa, not mixer
//    pDacAnaCtl->dacToPaNotMuteBit = 1;
	pDacAnaCtl->LeftHPPAInPutSelect=0;

	pDacAnaCtl->RightHPPAInPutSelect=0;
	
    
    _ADDA_wait_until_write_valid();

    return;
}

__inline void _enable_rec_dev() 
{
    volatile AdcAnaCtl_t* pAdcAnaCtl    = (volatile AdcAnaCtl_t*)(ADDA_o_ADC_ANA_CTL + g_addaMemBase);
    volatile AdcFifoCtl_t* pAdcFifoCtl  = (volatile AdcFifoCtl_t*)(ADDA_o_ADC_FIFO_CTL + g_addaMemBase);

    //pAdcAnaCtl->adcEnBit = 1;//enable adc 

/************************************************************************/
/* ADC  FIFO   CONTROL*/
/************************************************************************/
    //enable ADC digital part for recording
    pAdcFifoCtl->adcDigPartEnBit = 1;

    //use dma only, so Disable FIFO over run irq and data ready irq
    pAdcFifoCtl->fifoOvRunIrqEnbit = 0;
    pAdcFifoCtl->dataAvaIrqEnBit   = 0;

    //set RX FIFO trigger level
    pAdcFifoCtl->fifoFulTrigLevel = 0xf;

    //set rx data msb mode, valid bits at low bits
	pAdcFifoCtl->rxFifoOutModeBit = 0;

	pAdcFifoCtl->ADCEnableDlayFun =1;
    //set sample data width to be 16bits
    pAdcFifoCtl->rxSampResSelBit = 0;

    pAdcFifoCtl->fifoFlushBit = 1;//flush fifo

/************************************************************************/
/* ADC Analog Control*/
/************************************************************************/
    //start ADC analog audio interface
   // pAdcAnaCtl->adcDitherEnBit = 1;

    //select record source to MIC1
    pAdcAnaCtl->adcInputSrcSel = 1<<5;
	pAdcAnaCtl->CosSlopTimeForAntipop=1;
    //set ADC input gain to 0db
    pAdcAnaCtl->adcInputGainCtl = 0x5;//adc gain 

	pAdcAnaCtl->MictoLRMirerGain=0x3;//mic  to l or r gain
    //enable MIC1 pre-amplifier and set gain value to 35dB
    pAdcAnaCtl->micPreAmpEnBit = 1;
    pAdcAnaCtl->micPreAmpGainCtl = 0x0;//mic boost setup set 0x06  测试时候使用0db=0，正式时候使用32db=5

    //enable ADC left/right channel 
    pAdcAnaCtl->adcEnBit = 1;
    _ADDA_wait_until_write_valid();

    //no vmic pin in 19
    //SET_BIT(ADDA_R_ADC_ANA_CTL, VMIC_PIN_VOL_EN_BIT);//enable adc vmic pin

    //delay some time to wait adc calm!!!!!!!!!!
  //  _ADDA_wait_until_write_valid();
  //  _ADDA_wait_until_write_valid();

    return;
}
/*
*********************************************************************************************************
*                               AUDIO CODEC HARDWARE ENABLE
*
*Description: audio codec hardware enable.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*             uBoardVer     board version, for config some parameter;
*
*Return     : result;
*               EBASE_TRUE,    audio codec hardware enable successed;
*               EBASE_FALSE,  audio codec hardware eanble failed;
*
*Note       :
*********************************************************************************************************
*/
__s32 BSP_ADDA_Enable(__u32 uDevType, __u32 uBoardVer)
{
    switch(uDevType)
    {
    case AUDIO_BSP_DEV_TYPE_PLAY://DAC serves for playing
        _enable_play_dev();
        break;//end case

    case AUDIO_BSP_DEV_TYPE_REC://ADC serves for recording
        _enable_rec_dev();
        break;//end case

    case AUDIO_BSP_DEV_TYPE_FM:
    default:
        ADDA_wrn("Audio device current can't support!\n");
        return EBASE_FALSE;//end switch
    }

    return EBASE_TRUE;
}

/*
*********************************************************************************************************
*                               AUDIO CODEC HARDWARE DISABLE
*
*Description: audio codec hardware disable.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*
*Return     : result;
*               EBASE_TRUE,    audio codec hardware disable successed;
*               EBASE_FALSE,  audio codec hardware disable failed;
*
*Note       :
*********************************************************************************************************
*/
__s32 BSP_ADDA_Disable(__u32 uDevType)
{
    switch(uDevType)
    {
    case AUDIO_BSP_DEV_TYPE_PLAY:
        {
            volatile DacAnaCtl_t* pDacAnaCtl    = (volatile DacAnaCtl_t*)(ADDA_o_DAC_ANA_CTL + g_addaMemBase);
            volatile DacDigiCtl_t* pDacDigiCtl  = (volatile DacDigiCtl_t*)(ADDA_o_DAC_DIGI_CTL + g_addaMemBase);

            //make all sources to PA mute
            gAudioCodecIf.powerAmpUsers.dac = 0;
            if(0 == *(u32*)(&gAudioCodecIf.powerAmpUsers)){
                pDacAnaCtl->paNotMuteBit = 0;
                _ADDA_wait_until_write_valid();
            }

            //Disable DAC Analog Right/Left channel
            pDacAnaCtl->lDacEnBit = pDacAnaCtl->rDacEnBit = 0;
      //      _ADDA_wait_until_write_valid();

            //not to disable pa !!
//             CLEAR_BIT(ADDA_R_ADC_ANA_CTL, POW_AMP_EN_BIT);//disable power amplify
//             _ADDA_wait_until_write_valid();

            //disable digital audio interface
            pDacDigiCtl->dacDigiPartEnBit = 0;
            _ADDA_wait_until_write_valid();
        }
        break;

    case AUDIO_BSP_DEV_TYPE_REC:
        { 
            volatile AdcAnaCtl_t* pAdcAnaCtl    = (volatile AdcAnaCtl_t*)(ADDA_o_ADC_ANA_CTL + g_addaMemBase);
            volatile AdcFifoCtl_t* pAdcFifoCtl  = (volatile AdcFifoCtl_t*)(ADDA_o_ADC_FIFO_CTL + g_addaMemBase); 

            /************************************************************************/
            /* ADC Analog Control*/
            /************************************************************************/
            //enable ADC dither
   //         pAdcAnaCtl->adcDitherEnBit = 1;//???

            //enable HPCOM output protection and set de-bounce time 2-3ms
//            pAdcAnaCtl->hpcomOutProtectEn = 1;
 //           pAdcAnaCtl->hpcomDebounceTime = 0;

            //select record source to MIC1
            pAdcAnaCtl->adcInputSrcSel |=1<<5 ;

            //set ADC input gain to 0db
            pAdcAnaCtl->adcInputGainCtl = 3;

            //disable MIC1 pre-amplifier and set gain value to 0
            pAdcAnaCtl->micPreAmpGainCtl = 0;//测试时候使用0db=0，正式时候使用32db=5
            pAdcAnaCtl->micPreAmpEnBit = 0;

            pAdcAnaCtl->adcEnBit = 0;
			exit_agc_function();

            /************************************************************************/
            /* ADC FIFO Control*/
            /************************************************************************/
            //disable DRQ for record
            pAdcFifoCtl->dataAvaDrqEnBit = 0;

            //flush RX FIFO
            pAdcFifoCtl->fifoFlushBit = 1;

            //Disable ADC digital part
            pAdcFifoCtl->adcDigPartEnBit = 0;

            /************************************************************************/
            /* DAC Analog Control ??is need to set???*/
            /************************************************************************/   
// 
//             //set outPut mixer to PA mute
//             pDacAnaCtl->mixerToPaNotMuteBit = 0;
// 
//             //set left/right line-in output mute
//             CLEAR_BIT(ADDA_REG(regOfst), LINE_LEFT_NOT_MUTE_BIT);
//             CLEAR_BIT(ADDA_REG(regOfst), LINE_RIGHT_NOT_MUTE_BIT);
// 
//             //disable analog output mixer 
//             CLEAR_BIT(ADDA_REG(regOfst), ANA_OUT_MIX_EN_BIT);
        }
        break;

        case AUDIO_BSP_DEV_TYPE_FM:
        default:
        {
            ADDA_wrn("Audio device current can't support!\n");
            return EBASE_FALSE;
        }
    }

    return EBASE_TRUE;
}


/*
*********************************************************************************************************
*                               AUDIO CODEC HARDWARE START
*
*Description: audio codec hardware start.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*
*Return     : result;
*               EBASE_TRUE,    audio codec hardware start successed;
*               EBASE_FALSE,  audio codec hardware start failed;
*
*Note       :
*********************************************************************************************************
*/
__s32 BSP_ADDA_Start(__u32 uDevType)
{
    switch(uDevType)
    {
    case AUDIO_BSP_DEV_TYPE_PLAY:
        {
            volatile DacFifoCtl_t* pDacFifoCtl  = (volatile DacFifoCtl_t*)(ADDA_o_DAC_FIFO_CTL + g_addaMemBase);
            volatile DacAnaCtl_t * pDacAnaCtl   = (volatile DacAnaCtl_t*)(ADDA_o_DAC_ANA_CTL + g_addaMemBase);
#if 1 //cky add
						 if( g_defaultset_vol == 0 )
            {
            	pDacAnaCtl->paVolCtl=0x3b;
				_ADDA_wait_until_write_valid();
 //               SET_BITS(ADDA_R_DAC_ANA_CTL, 0u, 6u, 0x3b);
            	g_defaultset_vol = 1;
            }

            //protect spk pa from "pa" sound
            //CLEAR_BIT(ADDA_REG(ADDA_o_DAC_ANA_CTL), 6u);
#endif
            //flush TX FIFO and enable DRQ to request tx samples
  

            pDacFifoCtl->fifoFlushBit = 1;
//			_ADDA_wait_until_write_valid();
            pDacFifoCtl->fifoEmptyDrqEnbit = 1;
  //          _ADDA_wait_until_write_valid();



			pDacAnaCtl->RightAllInputPaMute=1;
			_ADDA_wait_until_write_valid();
			pDacAnaCtl->LeftAllInputPaMute=1;
			_ADDA_wait_until_write_valid();
			pDacAnaCtl->LeftHPPAInPutSelect=0;//select ldac to pa 
//			_ADDA_wait_until_write_valid();
			pDacAnaCtl->RightHPPAInPutSelect=0;//select rdac to pa
 //           _ADDA_wait_until_write_valid();

            //pDacAnaCtl->paNotMuteBit        = 1;
            gAudioCodecIf.powerAmpUsers.dac = 1;
   //         _ADDA_wait_until_write_valid();

            pDacAnaCtl->lDacEnBit =1;
			pDacAnaCtl->rDacEnBit = 1;


	/*		if(pDacFifoCtl->monoEnBit==1)
			{
				pDacAnaCtl->lDacEnBit =0;
				pDacAnaCtl->LeftHPPAInPutSelect=1;
				pDacAnaCtl->RightHPPAInPutSelect=1;
				
				pDacAnaCtl->RightOutPutMixerCtlMute|=1<<1;	
				pDacAnaCtl->LeftOutPutMixerCtlMute|=1<<0;
				pDacAnaCtl->anaOutMixerEnBitL =1;
				pDacAnaCtl->anaOutMixerEnBitR=1;
				eLIBs_printf("mono enable\n");
				
			}	
			else*/ 
			{
//				pDacAnaCtl->lDacEnBit =1;
                #if 0

				pDacAnaCtl->RightOutPutMixerCtlMute|=1<<1;
				pDacAnaCtl->LeftOutPutMixerCtlMute|=1<<1;
				
				pDacAnaCtl->LeftHPPAInPutSelect=0;
				pDacAnaCtl->RightHPPAInPutSelect=0;
				pDacAnaCtl->anaOutMixerEnBitL =0;
				pDacAnaCtl->anaOutMixerEnBitR=0;
				#endif
			}
            _ADDA_wait_until_write_valid();
	//		eLIBs_printf("ADDA_R_ADC_ANA_CTL    = %x\n",ADDA_R_ADC_ANA_CTL );
	//		eLIBs_printf("ADDA_R_ANA_TUNING     = %x\n",ADDA_R_ANA_TUNING );
        }
        break;//end case

    case AUDIO_BSP_DEV_TYPE_REC:
        {
            volatile AdcFifoCtl_t* pAdcFifoCtl  = (volatile AdcFifoCtl_t*)(ADDA_o_ADC_FIFO_CTL + g_addaMemBase);

            //flush RX fifo
            pAdcFifoCtl->fifoFlushBit = 1;

            //enable DRQ for record
            pAdcFifoCtl->dataAvaDrqEnBit = 1;
        }
        break;//end case

    case AUDIO_BSP_DEV_TYPE_FM:
    default:
        {
            ADDA_wrn("Audio device [%d] current can't support!\n", uDevType);
            return EBASE_FALSE;
        }
    }

    return EBASE_TRUE;
}


/*
*********************************************************************************************************
*                               AUDIO CODEC HARDWARE STOP
*
*Description: audio codec hardware stop.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*
*Return     : result;
*               EBASE_TRUE,    audio codec hardware stop successed;
*               EBASE_FALSE,  audio codec hardware stop failed;
*
*Note       :stop differ from pause, stop will set volume to 0 !!
*********************************************************************************************************
*/
__s32 BSP_ADDA_Stop(__u32 uDevType)
{
    switch(uDevType)
    {
    case AUDIO_BSP_DEV_TYPE_PLAY:
        {
            volatile DacFifoCtl_t* pDacFifoCtl  = (volatile DacFifoCtl_t*)(ADDA_o_DAC_FIFO_CTL + g_addaMemBase);
            volatile DacAnaCtl_t* pDacAnaCtl    = (volatile DacAnaCtl_t*)(ADDA_o_DAC_ANA_CTL + g_addaMemBase);

            //to make pa mute
            while (pDacAnaCtl->paVolCtl)
            {
                --pDacAnaCtl->paVolCtl;
                _ADDA_wait_until_write_valid();
            }

            //pDacAnaCtl->lDacEnBit = pDacAnaCtl->rDacEnBit = 0;
            _ADDA_wait_until_write_valid();
//            pDacAnaCtl->dacToPaNotMuteBit = 0;
			//pDacAnaCtl->LeftAllInputPaMute=0;
			//pDacAnaCtl->RightAllInputPaMute=0;
            //disable DRQ for playing
            pDacFifoCtl->fifoEmptyDrqEnbit = 0;
            //flush TX FIFO
            pDacFifoCtl->fifoFlushBit = 1;
        }
        break;

    case AUDIO_BSP_DEV_TYPE_REC:
        {
            volatile AdcFifoCtl_t* pAdcFifoCtl  = (volatile AdcFifoCtl_t*)(ADDA_o_ADC_FIFO_CTL + g_addaMemBase);

            pAdcFifoCtl->dataAvaDrqEnBit = 0;  //disable DRQ
            pAdcFifoCtl->fifoFlushBit = 1;//flush RX fifo
        }
            break;//end case

    case AUDIO_BSP_DEV_TYPE_FM:
    default:
        {
            ADDA_wrn("Audio device current can't support!\n");
            return EBASE_FALSE;
        }
    }

    return EBASE_TRUE;
}


/*
*********************************************************************************************************
*                               AUDIO CODEC HARDWARE PAUSE
*
*Description: audio codec hardware pause.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*             nMode         continue or pause device;
*
*Return     : result;
*               EBASE_TRUE,    audio codec hardware pause/continue successed;
*               EBASE_FALSE,  audio codec hardware pause/continue failed;
*
*Note       :
*********************************************************************************************************
*/
__s32 BSP_ADDA_Pause(__u32 uDevType, __s32 nMode)
{
    switch(uDevType)
    {
    case AUDIO_BSP_DEV_TYPE_PLAY:
        {
            volatile DacFifoCtl_t* pDacFifoCtl  = (volatile DacFifoCtl_t*)(ADDA_o_DAC_FIFO_CTL + g_addaMemBase);
            volatile DacAnaCtl_t* pDacAnaCtl    = (volatile DacAnaCtl_t*)(ADDA_o_DAC_ANA_CTL + g_addaMemBase);

            switch(nMode)
            {
            case AUDIO_BSP_DEV_PAUSE:
                {
                    // pause current audio play
                    pDacFifoCtl->fifoEmptyDrqEnbit = 0;

                    break;//end case
                }
            case AUDIO_BSP_DEV_CONINUE://invert of puase
                {
                    // pause current audio play
                    pDacFifoCtl->fifoEmptyDrqEnbit = 1;
					_ADDA_wait_until_write_valid();

                    //make all source to to PA mute
                    //pDacAnaCtl->paNotMuteBit        = 1;
                    gAudioCodecIf.powerAmpUsers.dac = 1;
                    ADDA_msg("hw continue: disable DRQ and make all src pa mute!\n");
                    break;//end case
                }
            default:
                {
                    ADDA_wrn("Unknown mode(%d) when pause audio device!\n", nMode);
                    return EBASE_FALSE;
                }
            }

            break;
        }

    case AUDIO_BSP_DEV_TYPE_REC:
        {
            volatile AdcFifoCtl_t* pAdcFifoCtl  = (volatile AdcFifoCtl_t*)(ADDA_o_ADC_FIFO_CTL + g_addaMemBase);

            switch(nMode)
            {
            case AUDIO_BSP_DEV_PAUSE:
                {
                    // pause current audio record
                    pAdcFifoCtl->dataAvaDrqEnBit = 0;
                    break;
                }
            case AUDIO_BSP_DEV_CONINUE://invert to pause
                {
                    // pause current audio record
                    pAdcFifoCtl->dataAvaDrqEnBit = 1;
                    break;
                }

            default:
                {
                    ADDA_wrn("Unknown mode(%d) when pause audio device!\n", nMode);
                    return EBASE_FALSE;
                }
            }

            break;
        }

    case AUDIO_BSP_DEV_TYPE_FM:
    default:
        {
            ADDA_wrn("Audio device current can't support!\n");
            return EBASE_FALSE;
        }
    }

    return EBASE_TRUE;
}

/*
*********************************************************************************************************
*                                          BSP_ADDA_Continue
*
* Description: BSP ADDA Continue.
*
* Parameters : ADDA physic device type BSP_AUDIO_DEV_TYPE_PLAY\BSP_AUDIO_DEV_TYPE_REC\BSP_AUDIO_DEV_TYPE_FM.
*
* Returns    : EPDK_OK if succeeded, others if failed.
*
* Note       : 
*********************************************************************************************************
*/
__s32 BSP_ADDA_Continue(__u32 uDevType)
{
	__s32 ret = EPDK_OK;
	switch(uDevType)
	{
		case AUDIO_BSP_DEV_TYPE_PLAY:
		{
			//continue_play();			
			break;
		}
		case AUDIO_BSP_DEV_TYPE_REC:
		{
			//continue_rec();
			break;
		}
		case AUDIO_BSP_DEV_TYPE_FM:
		{
			//continue_fm();
			break;
		}
		default:
			ret = EPDK_FAIL;
			break;
	}
	return ret;
}


/*
*********************************************************************************************************
*                               AUDIO CODEC HARDWARE SET SAMPLE WIDTH
*
*Description: audio codec hardware set sample width.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*             nSampWidth    audio sample width;
*
*Return     : result;
*               EBASE_TRUE,    audio codec hardware set sample width successed;
*               EBASE_FALSE,  audio codec hardware set sample width failed;
*
*Note       :
*********************************************************************************************************
*/
__s32 BSP_ADDA_SetSampWidth(__u32 uDevType, __u32 nSampWidth)
{
    switch(uDevType)
    {
    case AUDIO_BSP_DEV_TYPE_PLAY:
        {
            volatile DacFifoCtl_t* pDacFifoCtl  = (volatile DacFifoCtl_t*)(ADDA_o_DAC_FIFO_CTL + g_addaMemBase);

            switch (nSampWidth)
            {
            case 16:
        		pDacFifoCtl->fifoInputModeBit=1; //input msb fifo 16bit  //1663 hardward register has problem
                pDacFifoCtl->txSampResBit = 0;
                break;//end case

            case 24:
                pDacFifoCtl->fifoInputModeBit = 0;
                pDacFifoCtl->txSampResBit = 1;
                break;//end case

            default:
                ADDA_wrn("audio play only support 16 or 24 bits!\n");
                return EBASE_FALSE;
            }
        }
        break;//END CASE

    case AUDIO_BSP_DEV_TYPE_REC:
        {
            volatile AdcFifoCtl_t* pAdcFifoCtl  = (volatile AdcFifoCtl_t*)(ADDA_o_ADC_FIFO_CTL + g_addaMemBase);

            switch (nSampWidth)
            {
            case 16:
                pAdcFifoCtl->rxSampResSelBit = 0;
                pAdcFifoCtl->rxFifoOutModeBit = 1;
            	break;//end case
            
            case 24:
                pAdcFifoCtl->rxSampResSelBit = 1;
                pAdcFifoCtl->rxFifoOutModeBit = 0;
            	break;//end case
            
            default:
                ADDA_wrn("audio recorder only support 16 or 24 bits!\n");
            	break;//end switch
            }
        }
        break;

    case AUDIO_BSP_DEV_TYPE_FM:
    default:
        {
            ADDA_wrn("Audio device current can't support!\n");
            return EBASE_FALSE;
        }
    }

    return EBASE_TRUE;
}

/*
*********************************************************************************************************
*                                          BSP_ADDA_GetSampleWidth
*
* Description: Get the physic sample width of ADDA device.
*
* Parameters : uDevType:ADDA physic device type BSP_AUDIO_DEV_TYPE_PLAY\BSP_AUDIO_DEV_TYPE_REC.
*
* Returns    : the sample width of ADDA device if succeeded, -1:fail.
*
* Note       : 
*********************************************************************************************************
*/
__s32 BSP_ADDA_GetSampleWidth(__u32 uDevType)
{
	__s32 samplewidth;
	switch(uDevType)
	{
		case AUDIO_BSP_DEV_TYPE_PLAY:
		{			
			//samplewidth = bsp_adda.play_dev_para.sample_width;
			break;
		}
		case AUDIO_BSP_DEV_TYPE_REC:
		{
			//samplewidth = bsp_adda.rec_dev_para.sample_width;
			break;
		}
		default:
			samplewidth = EPDK_FAIL;
			break;
	}
	return samplewidth;
}

/*
*********************************************************************************************************
*                               AUDIO CODEC HARDWARE SET SAMPLE RATE
*
*Description: audio codec hardware set sample rate.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*             nSampRate     audio sample rate;
*
*Return     : result;
*               EBASE_TRUE,    audio codec hardware set sample rate successed;
*               EBASE_FALSE,  audio codec hardware set sample rate failed;
*
*Note       : 根据samp rate 可以推算应该将时钟设置为多少！！
*********************************************************************************************************
*/
__s32 BSP_ADDA_SetSampRate(__u32 uDevType, __s32 nSampRate)
{
    u32 tmpFreq = 0,reg;

    switch(uDevType)
    {
    case AUDIO_BSP_DEV_TYPE_PLAY:
        {
            volatile DacFifoCtl_t* pDacFifoCtl  = (volatile DacFifoCtl_t*)(ADDA_o_DAC_FIFO_CTL + g_addaMemBase);

            switch(nSampRate)
            {
            case 48000:
            case 44100:
                pDacFifoCtl->fsSelect = 0;
                break;//end case

            case 32000:
                pDacFifoCtl->fsSelect = 1;
                break;//end case

            case 24000:
            case 22050:
                pDacFifoCtl->fsSelect = 2;
                break;//end case

            case 16000:
                pDacFifoCtl->fsSelect = 3;
                break;//end case

            case 12000:
            case 11025:
                pDacFifoCtl->fsSelect = 4;
                break;//end case

            case 8000:
                pDacFifoCtl->fsSelect = 5;
                break;//end case
            default:
                {
                    ADDA_wrn("Sample rate (%d) can't support!\n", nSampRate);
                    return EBASE_FALSE;
                }
            }
            break;
        }

    case AUDIO_BSP_DEV_TYPE_REC:
        {
            volatile AdcFifoCtl_t* pAdcFifoCtl  = (volatile AdcFifoCtl_t*)(ADDA_o_ADC_FIFO_CTL + g_addaMemBase);

            switch(nSampRate)
            {
            case 48000://24576000/512
            case 44100://22579200/512
                pAdcFifoCtl->fsSelect = 0;
                break;//end case

            case 32000://24576000/768
                pAdcFifoCtl->fsSelect = 1;
                break;//end case

            case 24000://24576000/1024
            case 22050:
                pAdcFifoCtl->fsSelect = 2;
                break;//end case

            case 16000://24576000/1536
                pAdcFifoCtl->fsSelect = 3;
                break;//end case

            case 12000:
            case 11025:
                pAdcFifoCtl->fsSelect = 4;
                break;//end case

            case 8000:
                pAdcFifoCtl->fsSelect = 5;
                break;//end case

            default:
                ADDA_wrn("Sample rate (%d) can't support!\n", nSampRate);
                return EBASE_FALSE;
            }
        }
        break;//end case

    case AUDIO_BSP_DEV_TYPE_FM:
    default:
        {
            ADDA_wrn("Audio device current can't support!\n");
            return EBASE_FALSE;
        }
    }

    //set audio pll clock src with @nSampleRate
  //  tmpFreq = (nSampRate % 1000) ? FREQ_AUDIO_PLL_LOW : FREQ_AUDIO_PLL_HIGH ;
   // OSAL_CCMU_SetSrcFreq(CSP_CCM_SYS_CLK_AUDIO_PLL_1X, tmpFreq);
  	_adda_set_sampclk(nSampRate);
	reg	=read3(gaudio_clk_base+0x0008);
	__wrn("PLL audio codc ctrl 0x0008 regiser is 0x%x!\n",reg);

	reg	=read3(gaudio_clk_base+0x0284);
	__wrn("PLL audio partter  ctrl 0x0284 regiser is 0x%x!\n",reg);
    return EBASE_TRUE;
}


/*
*********************************************************************************************************
*                                          BSP_ADDA_GetSampRate
*
* Description: Get the physic sample rate of ADDA device..
*
* Parameters : uDevType:ADDA physic device type BSP_AUDIO_DEV_TYPE_PLAY\BSP_AUDIO_DEV_TYPE_REC.
*
* Returns    : the sample width of ADDA device if succeeded, -1:fail.
*
* Note       : 
*********************************************************************************************************
*/
__s32 BSP_ADDA_GetSampRate(__u32 uDevType)
{
	__s32 sample_rate;
	switch(uDevType)
	{
		case AUDIO_BSP_DEV_TYPE_PLAY:
		{			
//			sample_rate = bsp_adda.play_dev_para.sample_rate;
			break;
		}
		case AUDIO_BSP_DEV_TYPE_REC:
		{
//			sample_rate = bsp_adda.rec_dev_para.sample_rate;
			break;
		}
		default:
			sample_rate = EPDK_FAIL;
			break;
	}
	return sample_rate;
}


/*
*********************************************************************************************************
*                               AUDIO CODEC HARDWARE SET CHANNEL
*
*Description: audio codec hardware set channel.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*             nChnCnt       audio channel count;
*
*Return     : result;
*               EBASE_TRUE,    audio codec hardware set channel count successed;
*               EBASE_FALSE,  audio codec hardware set channel count failed;
*
*Note       :
*********************************************************************************************************
*/
__s32 BSP_ADDA_SetChannel(__u32 uDevType, __u32 nChnCnt)
{
    switch(uDevType)
    {
        case AUDIO_BSP_DEV_TYPE_PLAY:
        {
            volatile DacFifoCtl_t* pDacFifoCtl  = (volatile DacFifoCtl_t*)(ADDA_o_DAC_FIFO_CTL + g_addaMemBase);

            switch(nChnCnt)
            {
                case 1:
                    pDacFifoCtl->monoEnBit = 1;
                    ADDA_inf("set to mono mode!\n");
                    break;

                case 2:
                    pDacFifoCtl->monoEnBit = 0;
                    ADDA_inf("set to stereo mode!!\n");
                    break;

                default:
                    ADDA_wrn("Can't support channel(%d)\n", nChnCnt);
                    return EBASE_FALSE;
            }
            break;
        }

        case AUDIO_BSP_DEV_TYPE_REC:
        {
            volatile AdcFifoCtl_t* pAdcFifoCtl  = (volatile AdcFifoCtl_t*)(ADDA_o_ADC_FIFO_CTL + g_addaMemBase);

            switch(nChnCnt)
            {
                case 1:
                    pAdcFifoCtl->monoEnBit = 1;
                    break;//end case

                case 2:
//                    pAdcFifoCtl->monoEnBit = 0;
                    pAdcFifoCtl->monoEnBit = 0;
                    ADDA_msg("usr set to 2 channel, but Only support One channel in 19.\n");
                    break;

                default:
                    ADDA_wrn("Can't support channel number: (%d)\n", nChnCnt);
                    return EBASE_FALSE;
            }
            break;
        }

        case AUDIO_BSP_DEV_TYPE_FM:
        default:
        {
            ADDA_wrn("Audio device current can't support!\n");
            return EBASE_FALSE;
        }
    }

    return EBASE_TRUE;
}


/*
*********************************************************************************************************
*                                          BSP_ADDA_GetChannel
*
* Description: SET the physic channel of ADDA device..
*
* Parameters : uDevType:ADDA physic device type BSP_AUDIO_DEV_TYPE_PLAY\BSP_AUDIO_DEV_TYPE_REC\BSP_AUDIO_DEV_TYPE_FM.
*
* Returns    : the channel of ADDA device if succeeded, -1:fail.
*
* Note       : 
*********************************************************************************************************
*/
__s32 BSP_ADDA_GetChannel(__u32 uDevType)
{
	__s32 channel;
	switch(uDevType)
	{
		case AUDIO_BSP_DEV_TYPE_PLAY:
		{			
			channel = 0;//bsp_adda.play_dev_para.channel;
			break;
		}
		case AUDIO_BSP_DEV_TYPE_REC:
		{
			channel = 0;//bsp_adda.rec_dev_para.channel;
			break;
		}
		case AUDIO_BSP_DEV_TYPE_FM:
		{
			break;
		}
		default:
			channel = EPDK_FAIL;
			break;
	}
	return channel;
}

/*
*********************************************************************************************************
*                               AUDIO CODEC HARDWARE GET AUDIO SAMPLE COUNT
*
*Description: audio codec hardware get audio sample count.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*
*Return     : result, audio sample count;
*
*Note       :
*********************************************************************************************************
*/
__s32 BSP_ADDA_GetSampleCnt(__u32 uDevType)
{
    __u32       sampCnt = 0;

    switch(uDevType)
    {
        case AUDIO_BSP_DEV_TYPE_PLAY:
        {
            sampCnt = ADDA_R_DAC_TX_CNT;
            break;
        }

        case AUDIO_BSP_DEV_TYPE_REC:
        {
            sampCnt = ADDA_R_ADC_RX_CNT;
            break;
        }

        case AUDIO_BSP_DEV_TYPE_FM:
        default:
        {
            ADDA_wrn("Audio device current can't support!\n");
            return 0;
        }
    }

    return sampCnt;
}


/*
*********************************************************************************************************
*                               AUDIO CODEC HARDWARE SET AUDIO SAMPLE COUNT
*
*Description: audio codec hardware set audio sample count.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*             nCnt          audio sample count;
*
*Return     : result;
*               EBASE_TRUE,    audio codec hardware set sample count successed;
*               EBASE_FALSE,  audio codec hardware set sample count failed;
*
*Note       :
*********************************************************************************************************
*/
__s32 BSP_ADDA_SetSampleCnt(__u32 uDevType, __u32 nCnt)
{
    switch(uDevType)
    {
        case AUDIO_BSP_DEV_TYPE_PLAY:
        {
            ADDA_R_DAC_TX_CNT = nCnt;
            break;
        }

        case AUDIO_BSP_DEV_TYPE_REC:
        {
            ADDA_R_ADC_RX_CNT = nCnt;
            break;
        }

        case AUDIO_BSP_DEV_TYPE_FM:
        default:
        {
            ADDA_wrn("Audio device current can't support!\n");
            return EBASE_FALSE;
        }
    }

    return EBASE_TRUE;
}


/*
*********************************************************************************************************
*                                          BSP_ADDA_SetSource
*
* Description: set the source of record device.
*
* Parameters : source value.
*
* Returns    : EPDK_OK if succeeded, others if failed.
*
* Note       : 
*********************************************************************************************************
*/
__s32 BSP_ADDA_SetRecSource(bsp_adda_rec_source_e source)
{
	__s32 ret = EPDK_OK;
	switch(source)
	{
		case BSP_ADDA_REC_MIC1:
		{
			//SET_REG_BITS(READ_REG32(adda_base_va_addr+ADA_ADC_ANALOG_CTRL_REG), ADC_ANA_ADC_INPUT_SRC_POS, ADC_ANA_ADC_INPUT_SRC_LEN, 0x02);
			//SET_REG_BIT(READ_REG32(adda_base_va_addr+ADA_ADC_ANALOG_CTRL_REG), ADC_ANA_MIC1_ENABLE_BIT);
			break;
		}
		case BSP_ADDA_REC_MIC2:
		{
			//SET_REG_BITS(READ_REG32(adda_base_va_addr+ADA_ADC_ANALOG_CTRL_REG), ADC_ANA_ADC_INPUT_SRC_POS, ADC_ANA_ADC_INPUT_SRC_LEN, 0x03);
			//SET_REG_BIT(READ_REG32(adda_base_va_addr+ADA_ADC_ANALOG_CTRL_REG), ADC_ANA_MIC2_ENABLE_BIT);
			break;
		}
		case BSP_ADDA_REC_MIC1_AND_MIC2:
		{
			//SET_REG_BITS(READ_REG32(adda_base_va_addr+ADA_ADC_ANALOG_CTRL_REG), ADC_ANA_ADC_INPUT_SRC_POS, ADC_ANA_ADC_INPUT_SRC_LEN, 0x02);
			//SET_REG_BIT(READ_REG32(adda_base_va_addr+ADA_ADC_ANALOG_CTRL_REG), ADC_ANA_MIC1_ENABLE_BIT);
			//SET_REG_BITS(READ_REG32(adda_base_va_addr+ADA_ADC_ANALOG_CTRL_REG), ADC_ANA_ADC_INPUT_SRC_POS, ADC_ANA_ADC_INPUT_SRC_LEN, 0x03);
			//SET_REG_BIT(READ_REG32(adda_base_va_addr+ADA_ADC_ANALOG_CTRL_REG), ADC_ANA_MIC2_ENABLE_BIT);
			break;
		}
		case BSP_ADDA_REC_FM:
		{
			//SET_REG_BITS(READ_REG32(adda_base_va_addr+ADA_ADC_ANALOG_CTRL_REG), ADC_ANA_ADC_INPUT_SRC_POS, ADC_ANA_ADC_INPUT_SRC_LEN, 0x01);
			break;
		}
		case BSP_ADDA_REC_LINEIN:
		{
			//SET_REG_BITS(READ_REG32(adda_base_va_addr+ADA_ADC_ANALOG_CTRL_REG), ADC_ANA_ADC_INPUT_SRC_POS, ADC_ANA_ADC_INPUT_SRC_LEN, 0x00);
			break;
		}
		default:
			ret = EPDK_FAIL;
			break;
	}
	return ret;
}
/*
*********************************************************************************************************
*                                          BSP_ADDA_GetRecSource
*
* Description: Get the source of adda recorder.
*
* Parameters : BSP_ADDA_REC_MIC\BSP_ADDA_REC_FM\BSP_ADDA_REC_LINEIN.
*
* Returns    :BSP_ADDA_REC_MIC\BSP_ADDA_REC_FM\BSP_ADDA_REC_LINEIN;-1,failed.
*
* Note       : 
*********************************************************************************************************
*/
bsp_adda_rec_source_e BSP_ADDA_GetRecSource(void)
{
	bsp_adda_rec_source_e rec_mode;
	__s32 retCode;
	//retCode = GET_REG_BITS_VAL(READ_REG32(adda_base_va_addr+ADA_ADC_ANALOG_CTRL_REG), ADC_ANA_ADC_INPUT_SRC_POS, ADC_ANA_ADC_INPUT_SRC_LEN);
	if(retCode == 0)
	{
		rec_mode = BSP_ADDA_REC_LINEIN;
	}
	else if(retCode == 1)
	{
		rec_mode = BSP_ADDA_REC_FM;
	}
	else if(retCode == 2)
	{
		rec_mode = BSP_ADDA_REC_MIC1;
	}
	else if(retCode == 3)
	{
		rec_mode = BSP_ADDA_REC_MIC2;
	}
	else if(retCode == 4)
	{
		rec_mode = BSP_ADDA_REC_MIC1_AND_MIC2;
	}
	return rec_mode;
}

/*
*********************************************************************************************************
*                                          BSP_ADDA_SetRecSourceGain
*
* Description: set the source gain of record device.
*
* Parameters : GAIN value.
*
* Returns    : EPDK_OK if succeeded, others if failed.
*
* Note       : 
*********************************************************************************************************
*/
__s32 BSP_ADDA_SetRecSourceGain(__s32 SourceGain)
{
	return EPDK_OK;
}
/*
*********************************************************************************************************
*                                          BSP_ADDA_SetRecAdcGain
*
* Description: set the adc gain of record device.
*
* Parameters : GAIN value.
*
* Returns    : EPDK_OK if succeeded, others if failed.
*
* Note       : 
*********************************************************************************************************
*/
__s32 BSP_ADDA_SetRecAdcGain(__s32 AdcGain)
{
	return EPDK_OK;
}

/*
*********************************************************************************************************
*                                          BSP_ADDA_SetRecIfplayback
*
* Description: if the play back when recording.
*
* Parameters : BSP_ADDA_REC_PLAYBACK\BSP_ADDA_REC_NO_PLAYBACK.
*
* Returns    :EPDK_OK if succeeded, others if failed.
*
* Note       : 
*********************************************************************************************************
*/
__s32 BSP_ADDA_SetRecIfPlayBack(bsp_adda_rec_ifplayback_e IfPlayBack)
{
	return EPDK_OK;
}

/*
ADC bits        MIC bits        total gain
0               0               -4.5
1               0               -3
2               0               -1.5
3               0               0
4               0               1.5
5               0               3
6               0               4.5
7               0               6
0               1               30.5
1               1               32
0               2               33.5
1               2               35
0               3               36.5
1               3               38
2               3               39.5
3               3               41
4               3               42.5
5               3               44
6               3               45.5
7               3               47
*/
#define _AU_REC_VOL_RANGE   (20)
const static __u8 _REC_VOLUME[_AU_REC_VOL_RANGE] = 
{
    0X00,//-4.5
    0X10,//-3
    0X20,//-1.5
    0X30,//0
    0X40,//1.5
    0X50,//3
    0X60,//4.5
    0X70,//6
    0X01,//30.5
    0X11,//32
    0X02,//33.5
    0X12,//35
    0X03,//36.5
    0X13,//38
    0X23,//39.5
    0X33,//41
    0X43,//42.5
    0X53,//44
    0X63,//45.5
    0X73,//47
};

/*
*********************************************************************************************************
*                               AUDIO CODEC HARDWARE GET VOLUME
*
*Description: audio codec hardware get volume.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*
*Return     : result, audio volume;
*
*Note       :
*********************************************************************************************************
*/
__s32 BSP_ADDA_GetVolume(__u32 uDevType)
{
    switch(uDevType)
    {
    case AUDIO_BSP_DEV_TYPE_PLAY:
        {
            volatile DacAnaCtl_t* pDacAnaCtl    = (volatile DacAnaCtl_t*)(ADDA_o_DAC_ANA_CTL + g_addaMemBase);

            return pDacAnaCtl->paVolCtl;
        }

    case AUDIO_BSP_DEV_TYPE_REC:
        {
            u32             tmpVol  = 0;
            __s32   i;
            volatile AdcAnaCtl_t* pAdcAnaCtl    = (volatile AdcAnaCtl_t*)(ADDA_o_ADC_ANA_CTL + g_addaMemBase);

            tmpVol  = pAdcAnaCtl->adcInputGainCtl<<4;
            tmpVol |= pAdcAnaCtl->micPreAmpGainCtl;

            for(i=0; i< _AU_REC_VOL_RANGE; i++)
            {
                if(_REC_VOLUME[i] == tmpVol)
                {
                    break;
                }
            }
            if(i == _AU_REC_VOL_RANGE)//record volume is invalid, config it to default value
            {
                i = _AU_REC_VOL_RANGE>>1;//half,5
                pAdcAnaCtl->adcInputGainCtl     = _REC_VOLUME[i]>>4;
                pAdcAnaCtl->micPreAmpGainCtl    = _REC_VOLUME[i] & 0x7;
            }

            tmpVol = i;

            return tmpVol;
        }

        case AUDIO_BSP_DEV_TYPE_FM:
        default:
        {
            ADDA_wrn("Audio device[%d] current can't support to get volume!\n", uDevType);
            return 0;
        }
    }

}


/*
*********************************************************************************************************
*                               AUDIO CODEC HARDWARE SET AUDIO VOLUME
*
*Description: audio codec hardware set audio volume.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*             nVolume       audio volume;
*
*Return     : result;
*               EBASE_TRUE,    audio codec hardware set audio volume successed;
*               EBASE_FALSE,  audio codec hardware set audio volume failed;
*
*Note       :
*********************************************************************************************************
*/
__s32 BSP_ADDA_SetVolume(__u32 uDevType, __s32 nVolume)
{
	if (nVolume < 0 || nVolume > 63)
	{
		ADDA_inf("usr volume[%d] out of range 0-63.\n", nVolume);
		nVolume = (nVolume < 0)? 0 : nVolume;
		nVolume = (nVolume > 63)? 63 : nVolume;
	}
	ADDA_inf("set volume to [%d], devType=%d.\n", nVolume, uDevType);

	switch(uDevType)
	{
		case AUDIO_BSP_DEV_TYPE_PLAY:
		{
			__s32 i;
			volatile DacAnaCtl_t* pDacAnaCtl    = (volatile DacAnaCtl_t*)(ADDA_o_DAC_ANA_CTL + g_addaMemBase);
			volatile DacFifoCtl_t* pDacFifoCtl  = (volatile DacFifoCtl_t*)(ADDA_o_DAC_FIFO_CTL + g_addaMemBase);

			pDacFifoCtl->unRunSampSelBit = 0;

			for(i = 0 ; i < 1 ; i++)
			{
				//_ADDA_wait_until_write_valid();
			}

			while (pDacAnaCtl->paVolCtl < nVolume)
			{
				++pDacAnaCtl->paVolCtl;

				for(i = 0 ; i < 1 ; i++)
				{
					//_ADDA_wait_until_write_valid();
				}
			}
			while (pDacAnaCtl->paVolCtl > nVolume)
			{
				--pDacAnaCtl->paVolCtl;

				for(i = 0 ; i < 1 ; i++)
				{
					//_ADDA_wait_until_write_valid();
				}
			}

			for(i = 0 ; i < 1 ; i++)
			{
				//_ADDA_wait_until_write_valid();
			}

			pDacFifoCtl->unRunSampSelBit = 1;
		}
		break;//end case

    case AUDIO_BSP_DEV_TYPE_REC:
        {
            volatile AdcAnaCtl_t* pAdcAnaCtl    = (volatile AdcAnaCtl_t*)(ADDA_o_ADC_ANA_CTL + g_addaMemBase);

            pAdcAnaCtl->adcInputGainCtl     = _REC_VOLUME[nVolume]>>4;
            pAdcAnaCtl->micPreAmpGainCtl    = _REC_VOLUME[nVolume] & 0x7;
            ADDA_inf("recVol=%d, rec_vol=%x, Adc Ana = %x.\n", nVolume, _REC_VOLUME[nVolume], *pAdcAnaCtl);
        }
        break;

    case AUDIO_BSP_DEV_TYPE_FM:
    default:
        ADDA_wrn("Audio device[%d] current can't support!\n", uDevType);
        return EBASE_FALSE;
    }

    return EBASE_TRUE;
}


//Get maximum Power Amplifier gain
__u32 BSP_ADDA_dac_max_gain(void)
{
    return 63U;
}

//Get maximum ADC 
__u32 BSP_ADDA_adc_max_gain(AudioRecMode_e recUsr)
{
    switch (recUsr)
    {
    case AUDIO_REC_MODE_MIC:
        return _AU_REC_VOL_RANGE - 1;

    case AUDIO_REC_MODE_MIXER:
    case ADUIO_REC_MODE_FM:
        return 7;

    case AUDIO_REC_MODE_NONE:
    default:
        ADDA_wrn("Unsupported recUsr = %d.\n", recUsr);
        return 0;
    }
}


/*
*********************************************************************************************************
*                               AUDIO CODEC HARDWARE GET DIGITAL VOLUME
*
*Description: audio codec hardware get digital volume.
*
*Arguments  : none;
*
*Return     : result, audio digital volume;
*
*Note       :
*********************************************************************************************************
*/
__s32 BSP_ADDA_GetDigitalVolume(void)
{
    volatile DacDigiCtl_t* pDacDigiCtl  = (volatile DacDigiCtl_t*)(ADDA_o_DAC_DIGI_CTL + g_addaMemBase);

    return 63 - pDacDigiCtl->digiVolCtl;
}


/*
*********************************************************************************************************
*                               AUDIO CODEC HARDWARE SET DIGITAL VOLUME
*
*Description: audio codec hardware set digital volume.
*
*Arguments  : volume    digital volume value;
*
*Return     : result;
*
*Note       :
*********************************************************************************************************
*/
__s32 BSP_ADDA_SetDigitalVolume(__s32 nVolume)
{
    volatile DacDigiCtl_t* pDacDigiCtl  = (volatile DacDigiCtl_t*)(ADDA_o_DAC_DIGI_CTL + g_addaMemBase);

    pDacDigiCtl->digiVolCtl = nVolume;

    return EBASE_TRUE;
}


__s32 BSP_ADDA_GetDmaCfg(__u32 uDevType)
{
    ADDA_wrn("This method is un-used in bsp.\n");
    
    return EBASE_TRUE;
}

/*
*********************************************************************************************************
*                               AUDIO CODEC HARDWARE GET FIFO ADDRESS
*
*Description: audio codec hardware get fifo address, for send audio sample.
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*
*Return     : result, fifo address;
*
*Note       :
*********************************************************************************************************
*/
__s32 BSP_ADDA_GetFifoAddr(__u32 uDevType)
{
    __u32       tmpAddr = 0;

    switch(uDevType)
    {
        case AUDIO_BSP_DEV_TYPE_PLAY:
        {
            tmpAddr = (g_addaMemBase + ADDA_o_DAC_TX_DATA);
            break;
        }

        case AUDIO_BSP_DEV_TYPE_REC:
        {
            tmpAddr = (g_addaMemBase + ADDA_o_ADC_RX_DATA);
            break;
        }

        default:
        {
            ADDA_wrn("Audio device current can't support!\n");
            return 0;
        }
    }

    return tmpAddr;
}
/*
*********************************************************************************************************
*                               AUDIO CODEC HARDWARE SET REC MODE
*
*Description: audio codec hardware set recorder sources
*
*Arguments  : uDevType      audio device type, play/record/FM ex.;
*
*Return     : rec mode
*
*Note       : Fix Me: 如何区分mixer情况下是谁跟谁mix
*********************************************************************************************************
*/
__s32 BSP_ADDA_SetRecMode(__u32 uDevType, __u32 recmode)
{
    volatile AdcAnaCtl_t* pAdcAnaCtl    = (volatile AdcAnaCtl_t*)(ADDA_o_ADC_ANA_CTL + g_addaMemBase);

    if (AUDIO_BSP_DEV_TYPE_REC != uDevType){
        ADDA_wrn("set rec mode only support recorder, illegle dev type [%d].\n", uDevType);
        return EBASE_FALSE;
    }

    switch (recmode)
    {
    case AUDIO_REC_MODE_NONE:
        pAdcAnaCtl->adcInputSrcSel = 0;
    	break;//end case

    case ADUIO_REC_MODE_FM:
       pAdcAnaCtl->adcInputSrcSel |= (1<<4)/*|(1<<3)*/;
	   //pAdcAnaCtl->adcInputSrcSel |= (1<<4)|(1<<3);
        break;//end case


    case AUDIO_REC_MODE_MIC:
        pAdcAnaCtl->adcInputSrcSel |=1<<5 ;
        //set mic default pre-amplifier to 35dB
        pAdcAnaCtl->micPreAmpEnBit = 1;
        pAdcAnaCtl->micPreAmpGainCtl = 4;
        break;//end case

    case AUDIO_REC_MODE_MIXER:
      //  pAdcAnaCtl->adcInputSrcSel = 6;
      	pAdcAnaCtl->adcInputSrcSel |= (1<<0|1<<1);
        break;//end case

    default:
        ADDA_wrn("unsupport rec mode [%d].\n", recmode);
    	return EBASE_FALSE;//end switch
    }

    //set default adc input gain to 0db. (line-in default is 7db, but there isn't line-in)
    pAdcAnaCtl->adcInputGainCtl = 3;


    return EBASE_TRUE;
}

/*
*********************************************************************************************************
*                               AUDIO CODEC HARDWARE GET REC MODE
*
*Description: audio codec hardware get record sources
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*
*Return     : successful or fail
*
*Note       :
*********************************************************************************************************
*/
__s32 BSP_ADDA_GetRecMode(__u32 uDevType)
{
    __u32        recmode; 

    switch(uDevType)
    {
        case AUDIO_BSP_DEV_TYPE_REC:
        {
            volatile AdcAnaCtl_t* pAdcAnaCtl    = (volatile AdcAnaCtl_t*)(ADDA_o_ADC_ANA_CTL + g_addaMemBase);

            recmode = pAdcAnaCtl->adcInputSrcSel;

            return recmode;
        }

        case AUDIO_BSP_DEV_TYPE_PLAY:
        default:
        {
            ADDA_wrn("Audio device[%d] current can't support!\n", uDevType);
            return EBASE_FALSE;
        }
    }
}
/*
*********************************************************************************************************
*                               AUDIO CODEC HARDWARE SET REC if PLAY OUT
*
*Description: audio codec hardware set rec if play out
*
*Arguments  : uDevType      audio device type, play/record/fm ex.;
*
*Return     : successful or fail
*
*Note       :
*********************************************************************************************************
*/
__s32 BSP_ADDA_SetRecPlayMode(__u32 uDevType, __u32 ifplay)
{
    volatile DacAnaCtl_t* pDacAnaCtl    = (volatile DacAnaCtl_t*)(ADDA_o_DAC_ANA_CTL + g_addaMemBase);
    volatile AdcAnaCtl_t* pAdcAnaCtl    = (volatile AdcAnaCtl_t*)(ADDA_o_ADC_ANA_CTL + g_addaMemBase);

    if (AUDIO_BSP_DEV_TYPE_REC != uDevType){
        ADDA_wrn("Audio device[%d] current can't support!\n", uDevType);
        return EBASE_FALSE;
    }
    
    /*0表示不需要播放出去，只录制，无法同时听声音*/
    if(ifplay == 0)
    {
//        pDacAnaCtl->mixerToPaNotMuteBit = 0;
		pDacAnaCtl->anaOutMixerEnBitL=0;  //colse the mixer
		pDacAnaCtl->anaOutMixerEnBitR=0; //colse the mixer
		pDacAnaCtl->LeftAllInputPaMute =0;
		pDacAnaCtl->RightAllInputPaMute =0;


		pDacAnaCtl->LeftHPPAInPutSelect=0;
   		pDacAnaCtl->RightHPPAInPutSelect=0;
        return EBASE_TRUE;
    }

    /*else 表示需要播放出去，录制的时候可以同时听声音*/

    switch (pAdcAnaCtl->adcInputSrcSel)
    {
    case AUDIO_REC_MODE_NONE:
        ADDA_wrn("ADC input src now is none, config it with setRecMode first.\n");
        return EBASE_FALSE;

    case AUDIO_REC_MODE_MIC:
   //     pDacAnaCtl->mic1ToLMixerNotMuteBit = 1;
    //    pDacAnaCtl->mic1ToRMixerNotMuteBit = 1;
    	pDacAnaCtl->LeftOutPutMixerCtlMute|=MICTOMiXERMUTELR;
   		pDacAnaCtl->RightOutPutMixerCtlMute|=MICTOMiXERMUTELR;
		pDacAnaCtl->LeftHPPAInPutSelect=1;//select mixer  dac
   		pDacAnaCtl->RightHPPAInPutSelect=1;//select mixer dac 
		pDacAnaCtl->anaOutMixerEnBitL=1;//enable the mixer dac 
		pDacAnaCtl->anaOutMixerEnBitR=1;//enable the micer dac
		__wrn ("mic-in......\n");
        break;//end case

    case AUDIO_REC_MODE_MIXER:
        pDacAnaCtl->anaOutMixerEnBitL= 1;//enable the l micer dac
		pDacAnaCtl->anaOutMixerEnBitR=1;//enable the R micer dac
        //pDacAnaCtl->paNotMuteBit     = 1;
        break;

    default:
        ADDA_wrn("unsupported ADC input src [%d].\n", pAdcAnaCtl->adcInputSrcSel);
        break;//end switch
    }

    pDacAnaCtl->anaOutMixerEnBitL= 1;
	pDacAnaCtl->anaOutMixerEnBitR=1;

    pDacAnaCtl->paNotMuteBit        = 1;
    gAudioCodecIf.powerAmpUsers.dac = 1;

    return EBASE_TRUE;
}

//volume route: left/right FM-->DAC Analog Mixer -->Power Amplifier
__s32 BSP_ADDA_FM_Init(void)
{
    volatile DacAnaCtl_t* pDacAnaCtl    = (volatile DacAnaCtl_t*)(ADDA_o_DAC_ANA_CTL + g_addaMemBase);
    volatile AdcAnaCtl_t* pAdcAnaCtl    = (volatile AdcAnaCtl_t*)(ADDA_o_ADC_ANA_CTL + g_addaMemBase);

    ADDA_inf("adda FM init.\n");

    //ADDA_R_DAC_ANA_CTL |= (1 << 29) | (1 << 17) |(1 << 16) |( 1 << 7)|( 1 << 6);
    // 1--let Left and Right FM output not mute
  //  pDacAnaCtl->lFm2LMixerNotMuteBit = 1;
  //  pDacAnaCtl->rFm2RMixerNotMuteBit = 1;
    pDacAnaCtl->LeftOutPutMixerCtlMute =0;
	pDacAnaCtl->RightOutPutMixerCtlMute =0;
  	pDacAnaCtl->LeftOutPutMixerCtlMute |=1<<2;
	pDacAnaCtl->RightOutPutMixerCtlMute |=1<<2;

    // 2--enable DAC Analog Output Mixer 
    pDacAnaCtl->anaOutMixerEnBitL= 1;
	pDacAnaCtl->anaOutMixerEnBitR=1;

    // 3--enable DAC Analog outPut Mixer to Power Amplifier
  //  pDacAnaCtl->mixerToPaNotMuteBit = 1;
  	pDacAnaCtl->LeftHPPAInPutSelect=1;//select mirex input 
	pDacAnaCtl->RightHPPAInPutSelect=1; //selec

	pDacAnaCtl->LeftAllInputPaMute =1;
	pDacAnaCtl->RightAllInputPaMute=1;
    // 4-- make sure Power Amplifier is not mute
    //pDacAnaCtl->paNotMuteBit        = 1;
    gAudioCodecIf.powerAmpUsers.fm  = 1;

//    ADDA_R_ANA_TUNING  = 0x15f0A555;

    //ADDA_R_ADC_ANA_CTL = 0x0534017c;
	pDacAnaCtl->paNotMuteBit=1;

    ADDA_inf("%s: DacAna=%x, AdcAna=%x.\n", __FUNCTION__, *pDacAnaCtl, *pAdcAnaCtl);

    return EBASE_TRUE;
}
/*
*********************************************************************************************************
*                               AUDIO CODEC HARDWARE FM EXIT
*
*Description:
*
*Arguments  :
*
*Return     :
*
*Note       :
*********************************************************************************************************
*/
__s32 BSP_ADDA_FM_Exit(void)
{
    volatile DacAnaCtl_t* pDacAnaCtl    = (volatile DacAnaCtl_t*)(ADDA_o_DAC_ANA_CTL + g_addaMemBase);

    //ADDA_R_DAC_ANA_CTL &= ~((1 << 29) | (1 << 17) |(1 << 16) | ( 1 << 7)|( 1 << 6));
    //1--let Left and Right FM output not mute
 //   pDacAnaCtl->lFm2LMixerNotMuteBit = 0;
  //  pDacAnaCtl->rFm2RMixerNotMuteBit = 0;
	pDacAnaCtl->LeftOutPutMixerCtlMute &=~(1<<2);
	pDacAnaCtl->RightOutPutMixerCtlMute &=~(1<<2);
    //2--disable DAC Analog Output Mixer ??
	if(  gAudioCodecIf.powerAmpUsers.lineIn ==1) //1hp
	{
	    pDacAnaCtl->anaOutMixerEnBitL= 0;
		pDacAnaCtl->anaOutMixerEnBitR= 0;

	pDacAnaCtl->LeftHPPAInPutSelect=0;
	pDacAnaCtl->RightHPPAInPutSelect=0;
		}
		//pDacAnaCtl->LeftAllInputPaMute =0;
		//pDacAnaCtl->RightAllInputPaMute=0;

    //4-- Make Power Amplifier mute if no users
    gAudioCodecIf.powerAmpUsers.fm  = 0;
    if(0 == *(u32*)(&gAudioCodecIf.powerAmpUsers)){
        //pDacAnaCtl->paNotMuteBit = 0;
        _ADDA_wait_until_write_valid();
    }

    //ADDA_R_ANA_TUNING   = 0x15f0a555;
    //ADDA_R_ADC_ANA_CTL  = 0x0534016c;

    return EBASE_TRUE;
}
/*
*********************************************************************************************************
*                               AUDIO CODEC HARDWARE LINEIN INIT
*
*Description:
*
*Arguments  :
*
*Return     :
*
*Note       :
*********************************************************************************************************
*/
__s32 BSP_ADDA_LineIn_Init(void)
{
    volatile DacAnaCtl_t* pDacAnaCtl    = (volatile DacAnaCtl_t*)(ADDA_o_DAC_ANA_CTL + g_addaMemBase);
    volatile AdcAnaCtl_t* pAdcAnaCtl    = (volatile AdcAnaCtl_t*)(ADDA_o_ADC_ANA_CTL + g_addaMemBase);

    //ADDA_R_DAC_ANA_CTL |= (1 << 29) | (1 << 17) |(1 << 19) | ( 1 << 18)|( 1 << 6);
    ADDA_inf("adda Line In init.\n");

    //ADDA_R_DAC_ANA_CTL |= (1 << 29) | (1 << 17) |(1 << 16) |( 1 << 7)|( 1 << 6);
    //1--let Left and Right Line In output not mute
//    pDacAnaCtl->lLineInToLMixerNotMuteBit = 1;
 //   pDacAnaCtl->rLineInToRMixerNotMuteBit = 1;
		pDacAnaCtl->LeftOutPutMixerCtlMute|=1<<3;
		pDacAnaCtl->RightOutPutMixerCtlMute|=1<<3;
    _ADDA_wait_until_write_valid();

    //2--enable DAC Analog Output Mixer 
    pDacAnaCtl->anaOutMixerEnBitL= 1;//enable mintex
	pDacAnaCtl->anaOutMixerEnBitR=1;
	 _ADDA_wait_until_write_valid();
    //3--enable DAC Analog outPut Mixer to Power Amplifier
//    pDacAnaCtl->mixerToPaNotMuteBit = 1;

	pDacAnaCtl->LeftHPPAInPutSelect	=1;//select mirex input not DAC
	pDacAnaCtl->RightHPPAInPutSelect=1;
	_ADDA_wait_until_write_valid();
	pDacAnaCtl->LeftAllInputPaMute =1;
	pDacAnaCtl->RightAllInputPaMute=1;
    //4-- make sure Power Amplifier is not mute
    //pDacAnaCtl->paNotMuteBit            = 1;
    gAudioCodecIf.powerAmpUsers.lineIn  = 1;

    //ADDA_R_ANA_TUNING  = 0x15f0A555;

    //ADDA_R_ADC_ANA_CTL = 0x0534017c;
	pDacAnaCtl->paNotMuteBit=1;

    return EBASE_TRUE;
}
/*
*********************************************************************************************************
*                               AUDIO CODEC HARDWARE LINEIN EXIT
*
*Description:
*
*Arguments  :
*
*Return     :
*
*Note       :
*********************************************************************************************************
*/
__s32 BSP_ADDA_LineIn_Exit(void)
{
    volatile DacAnaCtl_t* pDacAnaCtl    = (volatile DacAnaCtl_t*)(ADDA_o_DAC_ANA_CTL + g_addaMemBase);

    //ADDA_R_DAC_ANA_CTL &= ~((1 << 29) | (1 << 17) |(1 << 19) | ( 1 << 18)|( 1 << 6));

    //1--let Left and Right Line In output mute
   // pDacAnaCtl->lLineInToLMixerNotMuteBit = 0;
   // pDacAnaCtl->rLineInToRMixerNotMuteBit = 0;
	pDacAnaCtl->LeftOutPutMixerCtlMute&=~(1<<3);
	pDacAnaCtl->RightOutPutMixerCtlMute&=~(1<<3);
    _ADDA_wait_until_write_valid();

if( gAudioCodecIf.powerAmpUsers.fm==1)  // 1hp
{
    //2--disable DAC Analog Output Mixer ??
    pDacAnaCtl->anaOutMixerEnBitL = 0;
	pDacAnaCtl->anaOutMixerEnBitR = 0;

	pDacAnaCtl->LeftHPPAInPutSelect	=0;
	pDacAnaCtl->RightHPPAInPutSelect=0;
    //3--dsiable DAC Analog outPut Mixer to Power Amplifier ??
  //  pDacAnaCtl->mixerToPaNotMuteBit = 0;
	//pDacAnaCtl->LeftAllInputPaMute =0;
	//pDacAnaCtl->RightAllInputPaMute=0;
}
    //4-- Make Power Amplifier mute if no users
    gAudioCodecIf.powerAmpUsers.lineIn  = 0;
    if(0 == *(u32*)(&gAudioCodecIf.powerAmpUsers)){
        //pDacAnaCtl->paNotMuteBit = 0;
        _ADDA_wait_until_write_valid();
    }

    return EBASE_TRUE;
}

__s32 BSP_ADDA_set_headPhone_drive_mode(__u32 drvMode)
{
 //   volatile AdcAnaCtl_t* pAdcAnaCtl    = (volatile AdcAnaCtl_t*)(ADDA_o_ADC_ANA_CTL + g_addaMemBase);
	volatile DacAnaCtl_t* DACAnaCtl=(volatile DacAnaCtl_t*)(ADDA_o_DAC_ANA_CTL + g_addaMemBase);
 //   pAdcAnaCtl->hpDirectDrvEn = drvMode ? 1 : 0 ;
		DACAnaCtl->HPCOMFC=drvMode ?(1<<0|1<<1):(~(1<<0|1<<1));
		DACAnaCtl->HPCOMPretecEnBit= drvMode ? 1 : 0 ;
    //ADDA_wrn("---->adc analog =%x.\n", *pAdcAnaCtl);

    return EBASE_TRUE;
}

__s32 BSP_ADDA_DAC_output_channel_swap(__bool channelSwap)
{
    if(channelSwap)
    {
        ADDA_R_DAC_DEBUG |= 1U<<6;
    }
    else
    {
        ADDA_R_DAC_DEBUG &= ~(1U<<6);
    }

    return EBASE_TRUE;
}

//0: not mute, 1:mute
__s32 BSP_ADDA_Mute_OnOff(__u8 b_mute)
{
  //  __s32 flag;
    volatile DacAnaCtl_t* pDacAnaCtl = (volatile DacAnaCtl_t*)(ADDA_o_DAC_ANA_CTL + g_addaMemBase);
    volatile DacFifoCtl_t* pDacFifoCtl  = (volatile DacFifoCtl_t*)(ADDA_o_DAC_FIFO_CTL + g_addaMemBase);            
            
    //flag = pDacFifoCtl->unRunSampSelBit;

    //pDacFifoCtl->unRunSampSelBit = 0;
    b_mute &= 0x01;
	//pDacAnaCtl->LeftAllInputPaMute =!b_mute;
	//_ADDA_wait_until_write_valid();
	//pDacAnaCtl->RightAllInputPaMute =!b_mute;
	pDacAnaCtl->paNotMuteBit = !b_mute;
	g_muteflag=!b_mute;

    //_ADDA_wait_until_write_valid();
	//_ADDA_wait_until_write_valid();
	//_ADDA_wait_until_write_valid();
    return EPDK_OK;
}

//return 0: not mute, 1:mute
__s32 BSP_ADDA_Mute_Get_OnOff(void)
{
    volatile DacAnaCtl_t* pDacAnaCtl = (volatile DacAnaCtl_t*)(ADDA_o_DAC_ANA_CTL + g_addaMemBase);
    
    return !pDacAnaCtl->LeftAllInputPaMute;
}



__s32 BSP_ADDA_set_mic_pregain(__s32 pregain)
{
    volatile AdcAnaCtl_t* pAdcAnaCtlReg = NULL;

    
    pAdcAnaCtlReg = (volatile AdcAnaCtl_t*)(g_addaMemBase + ADDA_o_ADC_ANA_CTL);

    pregain &= 0x03;
    pAdcAnaCtlReg->micPreAmpGainCtl = pregain;
    
    return EPDK_OK;
}

__s32 BSP_ADDA_mic_pregain_onoff(__s32 onoff)
{
    volatile AdcAnaCtl_t* pAdcAnaCtlReg = NULL;

    
    pAdcAnaCtlReg = (volatile AdcAnaCtl_t*)(g_addaMemBase + ADDA_o_ADC_ANA_CTL);

    onoff &= 0x01;
    pAdcAnaCtlReg->micPreAmpEnBit = onoff;
    
    return EPDK_OK;
}

__s32 BSP_ADDA_FlushFifo(__u32 uDevType)
{
    switch(uDevType)
    {
    case AUDIO_BSP_DEV_TYPE_PLAY:
        {
            volatile DacFifoCtl_t* pDacFifoCtl  = (volatile DacFifoCtl_t*)(ADDA_o_DAC_FIFO_CTL + g_addaMemBase);            
            
            //flush TX FIFO
            pDacFifoCtl->fifoFlushBit = 1;
        }
        break;

    case AUDIO_BSP_DEV_TYPE_REC:
        {
            volatile AdcFifoCtl_t* pAdcFifoCtl  = (volatile AdcFifoCtl_t*)(ADDA_o_ADC_FIFO_CTL + g_addaMemBase);
            
            pAdcFifoCtl->fifoFlushBit = 1;//flush RX fifo
        }
            break;//end case

    case AUDIO_BSP_DEV_TYPE_FM:
    default:
        {
            ADDA_wrn("Audio device current can't support!\n");
            return EBASE_FALSE;
        }
    }
    
    _ADDA_wait_until_write_valid();

    return EBASE_TRUE;
}

//sel:0 mute ,  1 not mute
__s32 BSP_ADDA_FifoSampleSel(__u32 uDevType, __u32 sel)
{
    switch(uDevType)
    {
    case AUDIO_BSP_DEV_TYPE_PLAY:
        {
            volatile DacFifoCtl_t* pDacFifoCtl  = (volatile DacFifoCtl_t*)(ADDA_o_DAC_FIFO_CTL + g_addaMemBase);            
            
            //flush TX FIFO
            pDacFifoCtl->unRunSampSelBit = sel;
        }
        break;

    case AUDIO_BSP_DEV_TYPE_REC:
    case AUDIO_BSP_DEV_TYPE_FM:
    default:
        {
            ADDA_wrn("Audio device current can't support!\n");
            return EBASE_FALSE;
        }
    }

    
    _ADDA_wait_until_write_valid();

    return EBASE_TRUE;
}

#define PT_DAFIFO(x) eLIBs_printf(#x":%d\n", pDacFifoCtl->x);
#define PT_DAANA(x) eLIBs_printf(#x":%d\n", pDacAnaCtl->x);
#define PT_DADIG(x) eLIBs_printf(#x":%d\n", pDacDigiCtl->x);

//lr 0:left 1: right
//en: 0: disable  1:enable
__s32 BSP_ADDA_SetLRBits(__s32 lr, __s32 en)
{
    volatile DacAnaCtl_t* pDacAnaCtl    = (volatile DacAnaCtl_t*)(ADDA_o_DAC_ANA_CTL + g_addaMemBase);

    if(0 == lr)
    {
        pDacAnaCtl->lDacEnBit = en;
    }
    else
    {
        pDacAnaCtl->rDacEnBit = en;
    }
    
    return EPDK_OK;
}

__s32 BSP_ADDA_PrintRegs(void)
{
    volatile DacFifoCtl_t* pDacFifoCtl  = (volatile DacFifoCtl_t*)(ADDA_o_DAC_FIFO_CTL + g_addaMemBase);
    volatile DacAnaCtl_t* pDacAnaCtl    = (volatile DacAnaCtl_t*)(ADDA_o_DAC_ANA_CTL + g_addaMemBase);
    volatile DacDigiCtl_t* pDacDigiCtl  = (volatile DacDigiCtl_t*)(ADDA_o_DAC_DIGI_CTL + g_addaMemBase);

    PT_DAFIFO(fifoFlushBit);
    PT_DAFIFO(fifoOvRunIrqEnbit);
    PT_DAFIFO(fifoUnRunIrqEnbit);
    PT_DAFIFO(fifoEmptyIrqEnbit);
    PT_DAFIFO(fifoEmptyDrqEnbit);
//    PT_DAFIFO(reserved0);
    PT_DAFIFO(txSampResBit);
    PT_DAFIFO(monoEnBit);
    PT_DAFIFO(addaLoopEnBit);
    PT_DAFIFO(reserved1);
    PT_DAFIFO(fifoEmpTrigLevel);
    PT_DAFIFO(fifoInputModeBit);
    PT_DAFIFO(unRunSampSelBit);
    PT_DAFIFO(reserved2);
    PT_DAFIFO(fsSelect);

    PT_DAANA(paVolCtl);
    PT_DAANA(paNotMuteBit);
//    PT_DAANA(mixerToPaNotMuteBit);
//    PT_DAANA(dacToPaNotMuteBit);
 //   PT_DAANA(mic2ToRMixerNotMuteBit);
  //  PT_DAANA(mic2ToLMixerNotMuteBit);
 //   PT_DAANA(mic1ToRMixerNotMuteBit);
 //   PT_DAANA(mic1ToLMixerNotMuteBit);
 //   PT_DAANA(lDacToRMixerNotMuteBit);
 //   PT_DAANA(rDacToRMixerNotMuteBit);
 //   PT_DAANA(lDacToLMixerNotMuteBit);
 //   PT_DAANA(rFm2RMixerNotMuteBit);
  //  PT_DAANA(lFm2LMixerNotMuteBit);
  //  PT_DAANA(rLineInToRMixerNotMuteBit);
  //  PT_DAANA(lLineInToLMixerNotMuteBit);
  //  PT_DAANA(mic1And2ToMixerGainCtl);
 //   PT_DAANA(fmToMixerGainCtl);
 //   PT_DAANA(LineInToMixerGainCtl);
    PT_DAANA(anaOutMixerEnBitL);
    PT_DAANA(lDacEnBit);
    PT_DAANA(rDacEnBit);

//    PT_DADIG(reserved0)
    PT_DADIG(digiVolCtl)
    PT_DADIG(HighPassFilterEnBit)
    PT_DADIG(reserved1)
    PT_DADIG(DWAEnBit)
//    PT_DADIG(reserved2)
    PT_DADIG(dacDigiPartEnBit)
    
    
    return EPDK_OK;
}




