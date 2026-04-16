/* 
******************************************************************************* 
*           				eBase 
*                 the Abstract of Hardware 
*                     
* 
*              (c) Copyright 2006-2010, ALL WINNER TECH. 
*           								All Rights Reserved 
* 
* File     :  spec_spdif.h 
* Date     :  2011/3/7 15:38 
* By       :  Sam.Wu
* Version  :  V1.00 
* Description :  
* Update   :  date      author      version     
*
* notes    :
*******************************************************************************
*/
#ifndef _SPEC_SPDIF_H_
#define _SPEC_SPDIF_H_


#define SPDIF_PHY_MEM_BASE     (0X01C21400)
#define SPDIF_MEM_SZ           (1024)//1KB

#define _SPDIF_REG_OFST(n)         (4U * (n))

#define SPDIF_o_GEN_CTL             _SPDIF_REG_OFST(0x0)
#define SPDIF_o_TX_CFG              _SPDIF_REG_OFST(0x1)
#define SPDIF_o_RX_CFG              _SPDIF_REG_OFST(0x2)
#define SPDIF_o_TX_FIFO             _SPDIF_REG_OFST(0x3)
#define SPDIF_o_RX_FIFO             _SPDIF_REG_OFST(0x4)
#define SPDIF_o_FIFO_CTL            _SPDIF_REG_OFST(0x5)
#define SPDIF_o_FIFO_STA            _SPDIF_REG_OFST(0x6)
#define SPDIF_o_INT_CTL             _SPDIF_REG_OFST(0x7)
#define SPDIF_o_INT_STA             _SPDIF_REG_OFST(0x8)
#define SPDIF_o_TX_CNT              _SPDIF_REG_OFST(0x9)
#define SPDIF_o_RX_CNT              _SPDIF_REG_OFST(0xA)
#define SPDIF_o_TX_CHSTA0           _SPDIF_REG_OFST(0xB)
#define SPDIF_o_TX_CHSTA1           _SPDIF_REG_OFST(0xC)
#define SPDIF_o_RX_CHSTA0           _SPDIF_REG_OFST(0xD)
#define SPDIF_o_RX_CHSTA1           _SPDIF_REG_OFST(0xE)

#define __SPDIF_REG(ofst)           __REG(SPDIF_MEM_BASE + (ofst) )

#define SPDIF_REG_GEN_CTL             __SPDIF_REG(SPDIF_o_GEN_CTL  )           
#define SPDIF_REG_TX_CFG              __SPDIF_REG(SPDIF_o_TX_CFG   )           
#define SPDIF_REG_RX_CFG              __SPDIF_REG(SPDIF_o_RX_CFG   )           
#define SPDIF_REG_TX_FIFO             __SPDIF_REG(SPDIF_o_TX_FIFO  )           
#define SPDIF_REG_RX_FIFO             __SPDIF_REG(SPDIF_o_RX_FIFO  )           
#define SPDIF_REG_FIFO_CTL            __SPDIF_REG(SPDIF_o_FIFO_CTL )           
#define SPDIF_REG_FIFO_STA            __SPDIF_REG(SPDIF_o_FIFO_STA )           
#define SPDIF_REG_INT_CTL             __SPDIF_REG(SPDIF_o_INT_CTL  )           
#define SPDIF_REG_INT_STA             __SPDIF_REG(SPDIF_o_INT_STA  )           
#define SPDIF_REG_TX_CNT              __SPDIF_REG(SPDIF_o_TX_CNT   )           
#define SPDIF_REG_RX_CNT              __SPDIF_REG(SPDIF_o_RX_CNT   )           
#define SPDIF_REG_TX_CHSTA0           __SPDIF_REG(SPDIF_o_TX_CHSTA0)           
#define SPDIF_REG_TX_CHSTA1           __SPDIF_REG(SPDIF_o_TX_CHSTA1)           
#define SPDIF_REG_RX_CHSTA0           __SPDIF_REG(SPDIF_o_RX_CHSTA0)           
#define SPDIF_REG_RX_CHSTA1           __SPDIF_REG(SPDIF_o_RX_CHSTA1)   

typedef struct _SpdifGenCtl{
    unsigned int resetBit               : 1;
    unsigned int globeEnBit             : 1;
    unsigned int MClkOutEnBit           : 1;
    unsigned int reserved0              : 1;
    unsigned int MclkDivRatio           : 6;
    unsigned int reserved1              : 22;
}SpdifGenCtl_t;

typedef struct _SpdifTxCfg{
    unsigned int txEnBit                : 1;//tx enble bit
    unsigned int chStaModeBit           : 1;//is channel status generated from TX_chSta
    unsigned int txSampWidthSel         : 2;//tx sample format--16/20/24
    unsigned int txClkDivRatio          : 5;//tx clock divide ratio
    unsigned int reserved0              : 7;
    unsigned int txDataTypeBit          : 1;//tx audio data type
    unsigned int unRunSampSelBit        : 1;//audio sample select with tx fifo under run
    unsigned int reserved1              : 13;
    unsigned int txSingelChModeBit      : 1;//tx single channel mode
}SpdifTxCfg_t;

typedef struct _SpdifRxCfg{
    unsigned int rxEnBit                : 1;//enable rx part
    unsigned int chStaCaptureBit        : 1;//channel status info is capturing if set 1, will auto-clear after capture
    unsigned int reserved0              : 1;
    unsigned int chStaSrcBit            : 1;//0/1---rx channel status register hold status from channel A/B
    unsigned int rxLockBit              : 1;
    unsigned int reserved1              : 27;
}SpdifRxCfg_t;

typedef struct _SpdifFifoCtl{
    unsigned int rxFifoOutputMode           : 2;//rx fifo outPut mode
    unsigned int txFifoInputModeBit         : 1;//tx fifo input mode 0/1--msb/lsb
    unsigned int rxFifoFulTrigLevel         : 5;//rx fifo trigger level
    unsigned int txFifoEmpTrigLevel         : 5;
    unsigned int reserved0                  : 3;
    unsigned int rxFifoFlushBit             : 1;
    unsigned int txFifoFlushBit             : 1;
    unsigned int reserved1                  : 13;
    unsigned int txFifoSrcSelBit            : 1;//0/1--apb bus/audio codec, share with codec if 1
}SpdifFifoCtl_t;

typedef struct _SpdifFifoSta{
    unsigned int rcvSampCnt             : 6;//rx fifo available sample word counter
    unsigned int rxFifoAvailableBit     : 1;//is there at least one sample received
    unsigned int reserved0              : 1;
    unsigned int txFifoEmptyCnt         : 6;
    unsigned int txFifoNotEmptyBit      : 1;//is tx fifo full
    unsigned int reserved1              : 17;
}SpdifFifoSta_t;

typedef struct _SpdifIntCtl{
    unsigned int rxFifoDataAvaIntEnBit      : 1;
    unsigned int rxFifoOvRunIntEnBit        : 1;
    unsigned int rxFifoDataAvaDrqEnBit      : 1;
    unsigned int reserved0                  : 1;
    unsigned int txFifoEmptyIntEnBit        : 1;
    unsigned int txFifoOvRunIntEnBit        : 1;
    unsigned int txFifoUnRunIntEnBit        : 1;//tx fifo under run interrrupt
    unsigned int txFifoEmptyDrqEnBit        : 1;
    unsigned int reserved1                  : 8;
    unsigned int rxParityErrIntEnBit        : 1;
    unsigned int rxUnLockIntEnBit           : 1;
    unsigned int rxLockIntEnBit             : 1;
    unsigned int reserved2                  : 13;
}SpdifIntCtl_t;

typedef struct _SpdifIntSta{
    unsigned int rxFifoDataAvaIntPendBit            : 1;//rx fifo available pending interrupt
    unsigned int rxFifoOvRunIntPendBit              : 1;//rx fifo overrun pending interrrupt
    unsigned int reserved0                          : 2;
    unsigned int txFifoEmptyIntPendBit              : 1;
    unsigned int txFifoOvRunIntPendBit              : 1;
    unsigned int txFifoUnRunIntPendBit              : 1;
    unsigned int reserved1                          : 9;
    unsigned int rxParityErrIntPendBit              : 1;
    unsigned int rxUnLockIntPendBit                 : 1;
    unsigned int rxLockIntPendBit                   : 1;
    unsigned int reserved2                          : 13;
}SpdifIntSta_t;

typedef struct _SpdfiTxChSta{
    unsigned int appType                : 1;//0/1--consumer/professional 
    unsigned int dataType               : 1;//0/1--pcm/rawdata
    unsigned int copyRight              : 1;//is copyright asserted
    unsigned int emphasis               : 3;
    unsigned int mode                   : 2;
    unsigned int categoryCode           : 8;//kind of equipment
    unsigned int srcNo                  : 4;//source number
    unsigned int channelNo              : 4;//channel number
    unsigned int samplingFrq            : 4;//sampling frequency,fs
    unsigned int clkAccuracy            : 2;//Clock accuracy
    unsigned int reserved0              : 2;

    unsigned int maxWordLength          : 1;
    unsigned int sampleWordWith         : 3;
    unsigned int originalFs             : 4;//original sampling frequency
    unsigned int cgms_a                 : 2;//CGMS-A
    unsigned int reserved1              : 22;
}SpdifTxChSta_t;

#endif //#ifndef _SPEC_SPDIF_H_ 
