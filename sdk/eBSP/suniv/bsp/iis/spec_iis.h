/* 
******************************************************************************* 
*           				eBSP 
*                 the Abstract of Hardware 
*                     
* 
*              (c) Copyright 2006-2010, ALL WINNER TECH. 
*           								All Rights Reserved 
* 
* File     :  d:\winners\ebase\eBSP\BSP\sun_20\iis\spec_iis.h 
* Date     :  2010/12/29 10:50 
* By       :  Sam.Wu
* Version  :  V1.00 
* Description :  
* Update   :  date      author      version     notes    
******************************************************************************* 
*/ 
#ifndef _SPEC_BSP_IIS_H_
#define _SPEC_BSP_IIS_H_

#define IIS_PHY_MEM_BASE    (0x01C22000)
#define IIS_PHY_MEM_SZ      (1U<<12) //4KB

//offset of regs
#define _IIS_R_OFST(n)              (0X00 + (n)*4U)

#define IIS_o_CTL_REG               _IIS_R_OFST(0)
#define IIS_o_FMT_REG0              _IIS_R_OFST(1)
#define IIS_o_FMT_REG1              _IIS_R_OFST(2)
#define IIS_o_TX_FIFO_REG           _IIS_R_OFST(3)
#define IIS_o_RX_FIFO_REG           _IIS_R_OFST(4)
#define IIS_o_FIFO_CTL_REG          _IIS_R_OFST(5)
#define IIS_o_FIFO_STA_REG          _IIS_R_OFST(6)
#define IIS_o_DMA_INT_CTL_REG       _IIS_R_OFST(7)
#define IIS_o_INT_STA_REG           _IIS_R_OFST(8)
#define IIS_o_CLK_DIV_REG           _IIS_R_OFST(9)
#define IIS_o_TX_CNT_REG            _IIS_R_OFST(10)
#define IIS_o_RX_CNT_REG            _IIS_R_OFST(11)
#define IIS_o_TX_CHAN_SEL_REG       _IIS_R_OFST(12)
#define IIS_o_TX_CHAN_MAP_REG       _IIS_R_OFST(13)



#define IIS_REG(_ofst)     __REG((_ofst) + IIS_MOD_VIR_BASE)

//address of regs
#define IIS_REG_CTL                 IIS_REG(IIS_o_CTL_REG        )       
#define IIS_REG_FMT0                IIS_REG(IIS_o_FMT_REG0       )       
#define IIS_REG_FMT1                IIS_REG(IIS_o_FMT_REG1       )       
#define IIS_REG_TX_FIFO             IIS_REG(IIS_o_TX_FIFO_REG    )       
#define IIS_REG_RX_FIFO             IIS_REG(IIS_o_RX_FIFO_REG    )       
#define IIS_REG_FIFO_CTL            IIS_REG(IIS_o_FIFO_CTL_REG   )       
#define IIS_REG_FIFO_STA            IIS_REG(IIS_o_FIFO_STA_REG   )       
#define IIS_REG_DMA_INT_CTL         IIS_REG(IIS_o_DMA_INT_CTL_REG)       
#define IIS_REG_INT_STA             IIS_REG(IIS_o_INT_STA_REG    )       
#define IIS_REG_CLK_DIV             IIS_REG(IIS_o_CLK_DIV_REG    )       
#define IIS_REG_TX_CNT              IIS_REG(IIS_o_TX_CNT_REG     )      
#define IIS_REG_RX_CNT              IIS_REG(IIS_o_RX_CNT_REG     )      
#define IIS_REG_TX_CHAN_SEL         IIS_REG(IIS_o_TX_CHAN_SEL_REG)       
#define IIS_REG_TX_CHAN_MAP         IIS_REG(IIS_o_TX_CHAN_MAP_REG)       



//Control reg
#define SD00_EN_BIT         8U
#define SAMPLE_SEL          6U
#define MODE_SEL_BIT        5U
#define IF_SEL_BIT          4U
#define LOOP_BACK_BIT       3U
#define TX_EN_BIT           2U
#define RX_EN_BIT           1U
#define GLOBAL_EN_BIT       0U



//i2s Format Reg
#define SAMPLE_RES_POS      4U
#define SAMPLE_RES_LEN      2U
#define WORD_SZ_POS         2U
#define WORD_SZ_LEN         2U
#define DATA_FMT_POS        0U
#define DATA_FMT_LEN        2U



//FIFO Control
#define TX_SRC_BIT         	     31U 
#define TX_FLUSH_BIT                 25U
#define RX_FLUSH_BIT                 24U
#define TX_FIFO_EMP_TRIG_LEV_POS     12U
#define TX_FIFO_EMP_TRIG_LEV_LEN     7U
#define RX_FIFO_FULL_TRIG_LEV_POS    4U
#define RX_FIFO_FULL_TRIG_LEV_LEN    6U
#define TX_INPUT_MODE_BIT            2U
#define RXF_OUT_MODE_POS             0U
#define RXF_OUT_MODE_LEN             2U


//FIFO Status
#define TX_FIFO_NOT_FUL_BIT         28U
#define TX_FIFO_ROOM_POS            16U
#define TX_FIFO_ROOM_LEN            8U
#define RX_DATA_AVA_BIT             8U
#define RX_SAMP_CNT_POS             0U
#define RX_SAMP_CNT_LEN             7U



//DMA and INT Control
#define TXF_EMP_DRQ_EN_BIT      7U
#define TXF_UNRUN_IRQ_EN_BIT    6U
#define TXF_OVRUN_IRQ_EN_BIT    5U
#define TXF_EMP_IRQ_EN_BIT      4U
#define RXF_DAT_AVA_DRQ_EN_BIT  2U
#define RXF_OVRUN_IRQ_EN_BIT    1U
#define RXF_DAT_AVA_IRQ_EN_BIT  0U


//DMA and INT Status
#define TXF_UNRUN_PEND_BIT      6U
#define TXF_OVRUN_PEND_BIT      5U
#define TXF_EMP_PEND_BIT        4U
#define RXF_UNRUN_PEND_BIT      2U
#define RXF_OVRUN_PEND_BIT      1U
#define RXF_DAT_AVA_PEND_BIT    0U

//clock divide ratio
#define MCLK_OUTPUT_EN_BIT      7U
#define BCLK_DIV_RATIO_POS      4U
#define BCLK_DIV_RATIO_LEN      3U

#define MCLK_DIV_RATIO_POS      0U
#define MCLK_DIV_RATIO_LEN      4U


#endif //#ifndef _SPEC_BSP_IIS_H_

