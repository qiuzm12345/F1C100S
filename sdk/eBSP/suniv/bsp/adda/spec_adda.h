/* 
******************************************************************************* 
*           				eBase 
*                 the Abstract of Hardware 
*                     
* 
*              (c) Copyright 2006-2010, ALL WINNER TECH. 
*           								All Rights Reserved 
* 
* File     :  D:\winners\eBase\eBSP\BSP\sun_20\adda\spec_adda.h 
* Date     :  2010/12/6 15:05 
* By       :  Sam.Wu
* Version  :  V1.00 
* Description :  
* Update   :  date      author      version     
*
* notes    :
******************************************************************************* 
*/ 
#ifndef _SPEC_ADDA_H_
#define _SPEC_ADDA_H_

#define _ADDA_PHY_BASE  (0X01C23C00)
#define _ADDA_MEM_SZ    (1024)

#define _ADDA_R_OFST(n)     (0X00 + (n)*4U)
#if 1//offset of regs
#define ADDA_o_DAC_DIGI_CTL             _ADDA_R_OFST(0)
#define ADDA_o_DAC_FIFO_CTL             _ADDA_R_OFST(1)
#define ADDA_o_DAC_FIFO_STA             _ADDA_R_OFST(2)
#define ADDA_o_DAC_TX_DATA              _ADDA_R_OFST(3)


#define ADDA_o_ADC_FIFO_CTL             _ADDA_R_OFST(4)
#define ADDA_o_ADC_FIFO_STA             _ADDA_R_OFST(5)
#define ADDA_o_ADC_RX_DATA              _ADDA_R_OFST(6) //0x18

#define ADDA_o_DAC_ANA_CTL              _ADDA_R_OFST(8)//0x20
#define ADDA_o_ADC_ANA_CTL              _ADDA_R_OFST(9)
#define ADDA_o_ANA_TUNING               _ADDA_R_OFST(11)//0x2c

#define ADDA_o_DAC_TX_CNT               _ADDA_R_OFST(16)//0x40
#define ADDA_o_ADC_RX_CNT               _ADDA_R_OFST(17)
#define ADDA_o_DAC_DEBUG                _ADDA_R_OFST(18)
#define ADDA_o_ADC_DEBUG                _ADDA_R_OFST(19)

//#define AC_BASE      	   0x01c23c00
#define AC_O_ADC_DAP_CTR					(0x70)//_ADDA_R_OFST(1C)	//(AC_BASE+0x70)
#define AC_O_ADC_DAP_LCTR					(0x74)//_ADDA_R_OFST(1D)	///(AC_BASE+0x74)
#define AC_O_ADC_DAP_RCTR					(0x78)//_ADDA_R_OFST(1E)	//(AC_BASE+0x78)
#define AC_O_ADC_DAP_PARA					(0x7c)//_ADDA_R_OFST(1F)	//(AC_BASE+0x7C)
#define AC_O_ADC_DAP_LAC					(0x80)//_ADDA_R_OFST(20)		//(AC_BASE+0x80)
#define AC_O_ADC_DAP_LDAT					(0x84)//_ADDA_R_OFST(21)			//(AC_BASE+0x84)
#define AC_O_ADC_DAP_RAC					(0x88)//_ADDA_R_OFST(22)			//(AC_BASE+0x88)
#define AC_O_ADC_DAP_RDAT					(0x8c)//_ADDA_R_OFST(23)			//(AC_BASE+0x8C)
#define ADC_O_DAP_HPFC					(0x90)//_ADDA_R_OFST(24)			//(AC_BASE+0x90)
#define ADC_O_DAP_LINAC					(0x94)//_ADDA_R_OFST(25)							//(AC_BASE+0x94)
#define ADC_O_DAP_RINAC					(0x9c)//_ADDA_R_OFST(26)							//(AC_BASE+0x98)
#define ADC_O_DAP_ORT						//_ADDA_R_OFST(27)							//(AC_BASE+0x9c)
#endif

#define __REG(x) (*(volatile unsigned int *)(x))

#define ADDA_REG(_ofst)    __REG((_ofst) + ADDA_MOD_VIR_BASE)

#if 1//address of regs
#define ADDA_R_DAC_DIGI_CTL             ADDA_REG(ADDA_o_DAC_DIGI_CTL   )
#define ADDA_R_DAC_FIFO_CTL             ADDA_REG(ADDA_o_DAC_FIFO_CTL )  
#define ADDA_R_DAC_FIFO_STA             ADDA_REG(ADDA_o_DAC_FIFO_STA )  
#define ADDA_R_DAC_TX_DATA              ADDA_REG(ADDA_o_DAC_TX_DATA)   
#define ADDA_R_DAC_ANA_CTL              ADDA_REG(ADDA_o_DAC_ANA_CTL  ) 
#define ADDA_R_ANA_TUNING               ADDA_REG(ADDA_o_ANA_TUNING  ) 
#define ADDA_R_DAC_DEBUG                ADDA_REG(ADDA_o_DAC_DEBUG )  
#define ADDA_R_ADC_FIFO_CTL             ADDA_REG(ADDA_o_ADC_FIFO_CTL )  
#define ADDA_R_ADC_FIFO_STA             ADDA_REG(ADDA_o_ADC_FIFO_STA )  
#define ADDA_R_ADC_RX_DATA              ADDA_REG(ADDA_o_ADC_RX_DATA)   
#define ADDA_R_ADC_ANA_CTL              ADDA_REG(ADDA_o_ADC_ANA_CTL  ) 
#define ADDA_R_ADC_DEBUG                ADDA_REG(ADDA_o_ADC_DEBUG )  
#define ADDA_R_DAC_TX_CNT               ADDA_REG(ADDA_o_DAC_TX_CNT )  
#define ADDA_R_ADC_RX_CNT               ADDA_REG(ADDA_o_ADC_RX_CNT )  

#define AC_ADC_DAP_CTR					ADDA_REG(AC_O_ADC_DAP_CTR)
#define AC_ADC_DAP_LCTR					ADDA_REG(AC_O_ADC_DAP_LCTR  )
#define AC_ADC_DAP_RCTR					ADDA_REG(AC_O_ADC_DAP_RCTR  )
#define AC_ADC_DAP_PARA					ADDA_REG(AC_O_ADC_DAP_PARA  )
#define AC_ADC_DAP_LAC					ADDA_REG(AC_O_ADC_DAP_LAC  )
#define AC_ADC_DAP_LDAT					ADDA_REG(AC_O_ADC_DAP_LDAT  )
#define AC_ADC_DAP_RAC					ADDA_REG(AC_O_ADC_DAP_RAC  )
#define AC_ADC_DAP_RDAT					ADDA_REG(AC_O_ADC_DAP_RDAT )
#define ADC_DAP_HPFC					ADDA_REG(ADC_O_DAP_HPFC  )
#define ADC_DAP_LINAC					ADDA_REG(ADC_O_DAP_LINAC )
#define ADC_DAP_RINAC					ADDA_REG(ADC_O_DAP_RINAC)
#define ADC_DAP_ORT						ADDA_REG(ADC_O_DAP_ORT )
#endif
#define MICTOMiXERMUTELR		    (1<<4)
#define LINEINTOMIXERMUTERLR		(1<<3)
#define FMTOMIXERMUTERLR			(1<<2)
#define LRDACTOMIXERMUTER			(1<<1)
#define RLDACTOMIXERMUTER			(1<<0)
/************************************************************************/
/* Register Detail                      */
/************************************************************************/

typedef struct _DacDigiCtl{
	u32 HPVLCtrlOut 			: 6;
    u32 HPVLStepCtrl            : 6;
    u32 digiVolCtl              : 6;
    u32 HighPassFilterEnBit     : 1;//b18
	u32 HPPAMxrdCtrlEnBit		: 1;//b19
	u32 DACAChannelCtrlEnBit	: 1;
    u32 HPVLSoftMod             : 2;//5;
	u32 reserved1 				: 1;
    u32 DWAEnBit                : 1;
    u32 DACQuanLevel            : 4;
	u32 reserved3 				: 2;//B30-29
    u32 dacDigiPartEnBit        : 1;//B31
}DacDigiCtl_t;

typedef struct _DacFifoCtl{
    u32 fifoFlushBit        : 1;
    u32 fifoOvRunIrqEnbit   : 1;
    u32 fifoUnRunIrqEnbit   : 1;
    u32 fifoEmptyIrqEnbit   : 1;//b3
    u32 fifoEmptyDrqEnbit   : 1;
  /*TX DATA Reg 32 bits width, Tx Fifo Item 24 bits width, 
    *Data in Tx fifo is always MSB, if inputModeBit==1, hw dac will fetch Low 16 bits to fill hgih 16 bits of fifo item*/
 	u32 txSampResBit        : 1;//0/1--16/24 bits resolution
    u32 monoEnBit           : 1;//b6
	u32 addaLoopEnBit       : 1;//b7   
    u32 fifoEmpTrigLevel    : 7;//14-8
    u32 reserved1           : 6;//20-15
	u32 DACTXFifoLevel		: 2;//b22-b21
	u32 reserved2			: 1;//b23
	u32 fifoInputModeBit    : 2;//b25-24, tx FIFO Input Mode, if fifo input 24bit data 00/01-- data of TX DATA Reg at MSB 
	u32 unRunSampSelBit     : 1;//0/1---send zero/last audio sample when under run.(from Jerry: always send last sample)
	u32 reserved3			: 1;//b27
	u32 Fir_Ver				: 1;//b28
   /*fs select map: 0 48Khz; 1 32Khz;    2 24Khz;    3 16Khz;
                   4 12Khz; 5 8Khz;     6 reseved;  7 reserved;  */
    u32 fsSelect            : 3;//b29-31
}DacFifoCtl_t;

typedef struct _dacFifoSta{
    u32 reserved0           : 1;
    u32 fifoOvRunPendBit    : 1;
    u32 fifoUnRunPendBit    : 1;
    u32 fifoEmptyPendBit    : 1;
    u32 reserved1           : 4;//b4-b7
    u32 fifoSpaceWordCnt    : 14;//b22-b8
    u32 fifoEmptyBit        : 1;//23 at least one room for new sample
    u32 reserved2           : 8;//31-24
}DacFifoSta_t;

typedef struct _dacAnaCtl{
    u32 paVolCtl                    : 6;//b0-5
	u32 LeftHPOUTtoRightMute		: 1;//b6
	u32 RightHPOUTtoLeftMute		: 1;//b7

	u32 LeftOutPutMixerCtlMute		: 5;//b12-b8
	u32 reserved0					: 2;//b14 13
    u32 paNotMuteBit                : 1;// b15  b6 all src to pa not mute bit
    u32 RightOutPutMixerCtlMute		: 5;//20-16
	
//    u32 mixerToPaNotMuteBit         : 1;
 //   u32 dacToPaNotMuteBit           : 1;//b8
 
 //   u32 mic2ToRMixerNotMuteBit      : 1;//mic2 to mixer right channel not mute
 //   u32 mic2ToLMixerNotMuteBit      : 1;//mic2 to mixer left  channel not mute
 //   u32 mic1ToRMixerNotMuteBit      : 1;//mic1 to mixer right channel not mute
 //   u32 mic1ToLMixerNotMuteBit      : 1;//mic1 to mixer left  channel not mute
  //  u32 lDacToRMixerNotMuteBit      : 1;//Left dac to mixer right channel not mute
   // u32 rDacToRMixerNotMuteBit      : 1;//right dac to mixer right channel not mute
  //  u32 lDacToLMixerNotMuteBit      : 1;//left dac to mixer left  channel not mute
  //  u32 rFm2RMixerNotMuteBit        : 1;//right FM to mixer right channel not mute
  //  u32 lFm2LMixerNotMuteBit        : 1;//left FM to mixer left  channel not mute
 //   u32 rLineInToRMixerNotMuteBit   : 1;//right dac to mixer right channel not mute
  //  u32 lLineInToLMixerNotMuteBit   : 1;//left dac to mixer left  channel not mute
 //   u32 mic1And2ToMixerGainCtl      : 3;//20-22
 //   u32 fmToMixerGainCtl            : 3;//23-25
//    u32 LineInToMixerGainCtl        : 3;//26-28	
	u32 HPCOMPretecEnBit		:1;//21
	u32 HPCOMFC					:2;//B23,B22
	u32 LeftHPPAInPutSelect			:1;//24input  Ldac or mixer 
	u32 RightHPPAInPutSelect		:1;//25//input Rdac or mixer 
   	u32 LeftAllInputPaMute 			:1;//26
 	u32 RightAllInputPaMute 		:1;//27
	
    u32 anaOutMixerEnBitL            : 1;//28 //enable mixer
	u32 anaOutMixerEnBitR			: 1;//29
    u32 lDacEnBit                   : 1;//b30
    u32 rDacEnBit                   : 1;//b31
}DacAnaCtl_t;

/************************************************************************/
/* Analog to Digital Converter          */
/************************************************************************/
typedef struct _AdcFifoCtl{
    u32 fifoFlushBit            : 1;//b0
    u32 fifoOvRunIrqEnbit       : 1;//b1
    u32 reserved0               : 1;//b2
    u32 dataAvaIrqEnBit         : 1;//b3
    u32 dataAvaDrqEnBit         : 1;//b4
    u32 reserved1               : 1;//b5
    u32 rxSampResSelBit         : 1;//b6
    u32 monoEnBit               : 1;//b7
  
    u32 fifoFulTrigLevel        : 5;//b8-12
    u32 reserved2				: 3; // b13-15
    u32 ADCEnableDlayFun		: 1;//b16
    u32 ADCEnableDlayTime		: 2;//b17-18
    u32 reserved3               : 5;//b19-b23
    u32 rxFifoOutModeBit        : 1;//b24 0/1--expanding '0' at lsb of rx fifo Reg/expanding sign bit at MSB of rx fifo Reg
    u32 reserved4               : 3;////27-25//b17-27 11
    u32 adcDigPartEnBit         : 1;//b28
    u32 fsSelect                : 3;//b29-31
}AdcFifoCtl_t;

typedef struct _AdcFifoSta{
    u32 reserved0           : 1;//b0
    u32 fifoOvRunPendBit    : 1;//b1
    u32 reserved1           : 1;//b2
    u32 dataAvaPendBit      : 1;//b3
    u32 reserved2           : 4;//b4-7
    u32 rcvSampCnt          : 6;//b8-13
    u32 reserved3           : 9; //b14-22 
    u32 fifoNotEmptyBit     : 1;//b23
    u32 reserved4           : 8;//b24-31
}AdcFifoSta_t;

typedef struct _AdcAnaCtl{

//    u32 hpDirectDrvEn       : 1;//Headphone direct-drive enable
  //  u32 powerAmpEnBit       : 1;//b4 Codec power amplifier enable bit
  //  u32 reserved1           : 1;//b5
  
 //   u32 reserved2           : 8;//b9-16
    /* src map
     0 no input;    1 LFm + RFm;    2 mic1;
     3 no input;    4 no input;     5 no input;    
     6 Left Mixer + Right Mixer;    7 no input
    */
    
    
  //  u32 reserved3           : 2;//b23-24

	
    u32 micPreAmpGainCtl    : 3;//B2-B0
    
    u32 micPreAmpEnBit      : 1;//B3
	
	u32	FMtoLRMirerGain		: 3;//B6-B4 
	u32 paspreedselect 		: 1;//b7
	u32 adcInputSrcSel      : 6;//b13-b8. adc input source
	u32 CosSlopTimeForAntipop:2;//b15-b14
	u32 adcInputGainCtl     : 3;//b18-16, adc input gain
    u32 reserved4           : 2;//b20-19
    u32	LineintoLRMirerGain	: 3;//b23-21
    u32 MictoLRMirerGain	: 3; //b26-24
    u32 reserved5           : 4;//b30-b27
    u32 adcEnBit            : 1;//b31
}AdcAnaCtl_t;
typedef struct _AdcDactuningCtl{

	u32 BihcCtrl				:2;//b1,b0
	u32 adcDitherClkSel     	:2;//b3,b2
	u32 adcDitherEnBit      	:1;//b4
	u32 USBBiasCurSelect		:3;//b7,b6,b5
	u32 OpAAFInADCBiasCurSel	:2;//b9.b8
	u32 OpADC2BiasCurSel		:2;//b11,b10
	u32 OpADC1BiasCurSel		:2;//b13,12
	u32	OpDRVCOMOutPut			:2;//b15,14
	u32 OpMixBiasCurCtl			:2;//b17,16
	u32 OpDACBiasCurCtl			:2;//b19,18
	u32	OpVrBiasCurCtl			:2;//b21,20
	u32 OpMicBiasCurCtl			:2;//b23 22
	u32 AntiPopTimeCtl			:3;//b26-24
	u32 PaslopSeclet			:1;//b27
	u32 hpcomDebounceTime  		:2;//b29-28
	u32 MasterVolChaTimOutCtl	:1;//b30
	u32 MasterVolChaEn 			:1;//b31
	
	//: 2;//HPCOM protect de-bounce time setting
   
	//u32 hpcomDebounceTime   ;//: 2;//HPCOM protect de-bounce time setting
 	//u32 hpcomOutProtectEn   ;//: 1;//HPCOM output protection enable

}AdcDactuningCtl_t;

#endif //#ifndef _SPEC_ADDA_H_










