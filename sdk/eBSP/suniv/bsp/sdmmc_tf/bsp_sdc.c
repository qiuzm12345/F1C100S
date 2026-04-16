/*
****************************************************************************************************
*                                               MELIS
*                               the Easy Portable/Player Develop Kits
*                                           SDMMC Module
*
*                           (c) Copyright 2011-2014, All winners Co,Ld.
*                                       All Rights Reserved
*
* File    : bsp_sdc.c
* By      : james.deng
* Version : 1.0.0
* Date    : 2011-11-23
* Descript: the implement of sdmmc module.
* Update  : <date>          <author>            <version>           <notes>
*           2011-11-23      james.deng          1.0.0               build the file.
****************************************************************************************************
*/

//#include <string.h>
#include "bsp_sdc_i.h"
#include "host/host_op.h"
#include "core/card.h"


sdc_ctrl_t *sdc_host[SDC_COUNT];

/*
****************************************************************************************************
*                                       SDC_IrqHandlerGen
*              
* Description: Interrupt generate macro.
*              
* Arguments  : pArg         : the pointer of host controller structure.
*              
* Return     : 
*              
* Notes      : 
*              
****************************************************************************************************
*/
#define SDC_IrqHandlerGen(n)                    \
static __bool SDC##n##_IsrCallBack(void *p_arg) \
{                                               \
    return sdc_irq_handler(p_arg);              \
}

SDC_IrqHandlerGen(0)
SDC_IrqHandlerGen(1)

static __bool (*SDCISRCallback[])(void *p_arg) =
{
    SDC0_IsrCallBack, SDC1_IsrCallBack
};

/*
****************************************************************************************************
*                                       BSP_SDC_Init
*              
* Description: Init SD controller.
*              
* Arguments  : card_no      : the card no.
*              dma_use      : 0 indicate not use dma, 1 indicate use dma.
*              int_use      : 0 indicate not use interrup, 1 indicate use interrupt.
*              bus_width    : 0 indicate normal card(4 line), 1 indicate 1 line card.
*              
* Return     : EPDK_OK
*              EPDK_FAIL
*              
* Notes      : 
*              
****************************************************************************************************
*/
__s32 BSP_SDC_Init(__u32 card_no, __u32 dma_use, __u32 int_use, __u32 bus_width)
{
    __s32      ret;
    sdc_ctrl_t *ctrller = NULL;
	
	eLIBs_printf("SDC %d init...\n", card_no);
    __msg("dma %d, int %d, 1bit %d\n", dma_use, int_use, bus_width);
    
    if (card_no >= SDC_COUNT)
    {
        __wrn("error card NO. %d\n", card_no);
        ret = EPDK_FAIL;
        goto err0;
    }
	__here__;
    // 分配控制器结构
    ctrller = (sdc_ctrl_t *)esMEMS_Balloc(sizeof(sdc_ctrl_t));
    if (NULL == ctrller)
    {
        __wrn("allocate SDC host structure failed\n");
        ret = EPDK_FAIL;
        goto err0;
    }
    eLIBs_memset((void *)ctrller, 0, sizeof(sdc_ctrl_t));
	__here__;
    // 初始化使用环境
    ctrller->dma_use = dma_use;
    ctrller->int_use = int_use;
    ctrller->_1bit_card = bus_width;
    ctrller->card_no = card_no;
    sdc_host[card_no] = ctrller;
	__here__;
    // 申请系统资源 clock & pins
    ret = sdc_resource_request(card_no);
    if (ret)
    {
        __wrn("request SDC system resource failed\n");
        goto err1;
    }
	__here__;
    // 初始化信号量，仅在中断环境中使用
    if (ctrller->int_use)
    {
        // create semaphore
        ctrller->lock = esKRNL_SemCreate(0);
        if (NULL == ctrller->lock)
        {
            __wrn("SDC %d request semaphore failed\n", ctrller->card_no);
            goto err2;
        }
        	__here__;

		__msg("sdcard%d isr %x\n",card_no,SDCISRCallback[card_no]);
        // register IRQ
        ret = esINT_InsISR(INTC_IRQNO_SDMMC0 + card_no, SDCISRCallback[card_no], ctrller);
        if (ret)
        {
            __wrn("SDC %d register irq failed\n");
            goto err2;
        }
    }
    return ret;

err2:
    sdc_resource_release(card_no);
err1:
    esMEMS_Bfree(ctrller, sizeof(sdc_ctrl_t));
    ctrller = NULL;
    sdc_host[card_no] = NULL;
err0:
    return ret;
}

/*
****************************************************************************************************
*                                       BSP_SDC_Exit
*              
* Description: Exit SD controller.
*              
* Arguments  : card_no      : the card no.
*              
* Return     : EPDK_OK
*              EPDK_FAIL
*              
* Notes      : 
*              
****************************************************************************************************
*/
__s32 BSP_SDC_Exit(__u32 card_no)
{
    sdc_ctrl_t *ctrller = NULL;
    
    eLIBs_printf("SDC %d exit...\n", card_no);
    
    if (card_no >= SDC_COUNT)
    {
        __wrn("error card NO. %d\n", card_no);
        return EPDK_FAIL;
    }
    
    ctrller = sdc_host[card_no];
    if (ctrller)
    {
        if (ctrller->int_use)
        {
            if (ctrller->lock)
            {
                __u8 err;
                esKRNL_SemDel(ctrller->lock, OS_DEL_NO_PEND, &err);
            }
            
            esINT_DisableINT(INTC_IRQNO_SDMMC0 + card_no);
            esINT_UniISR(INTC_IRQNO_SDMMC0 + card_no, SDCISRCallback[card_no]);
        }
        
        sdc_resource_release(card_no);
        esMEMS_Bfree(ctrller, sizeof(sdc_ctrl_t));
        ctrller = NULL;
        sdc_host[card_no] = NULL;
    }

    return EPDK_OK;
}

/*
****************************************************************************************************
*                                       BSP_SDC_AttachCard
*              
* Description: Init card.
*              
* Arguments  : card_no      : the card no.
*              
* Return     : EPDK_OK
*              EPDK_FAIL
*              
* Notes      : 
*              
****************************************************************************************************
*/
__s32 BSP_SDC_AttachCard(__u32 card_no)
{
    sdc_ctrl_t      *ctrller = NULL;
    struct mmc_card *card = NULL;
    __s32           ret;

    if (card_no >= SDC_COUNT)
    {
        __wrn("error card NO. %d\n", card_no);
        ret = EPDK_FAIL;
        goto err0;
    }
	__here__;
    ctrller = sdc_host[card_no];
    card = (struct mmc_card *)esMEMS_Balloc(sizeof(struct mmc_card));
    if (card == NULL)
    {
        __wrn("allocate MMC Card structure failed\n");
        ret = EPDK_FAIL;
        goto err0;
    }
	__here__;
    eLIBs_memset((void *)card, 0, sizeof(struct mmc_card));
    card->card_no = card_no;
	__here__;
    esCLK_MclkOnOff(ctrller->hclk, 1);
    esCLK_MclkReset(ctrller->mclk, 0);
    esCLK_MclkOnOff(ctrller->mclk, 1);
#if 0
	{
		__u32	reg_value ;
		reg_value = *((volatile __u32*)0xf1c20088);		// bit 22:20 sample clock phase control
		reg_value &= ~(0x7<<20) ;
		reg_value |= (0x3<<20) ;
		// bit 10:8 output clock phase control
		reg_value &= ~(0x7<<8) ;
		reg_value |= (0x4<<8) ;
		*((volatile __u32*)0xf1c20088) = reg_value ;	}
#endif
	__here__;
    ret = sdc_init(card_no);
    if (ret)
    {
        __wrn("init SDC controller failed\n");
        goto err1;
    }
    	__here__;

    // enable interrupt
    if (ctrller->int_use)
    {
        esINT_EnableINT(INTC_IRQNO_SDMMC0 + card_no);
    }
	__here__;
    ret = sdc_attach_card(card);
    if (ret)
    {
        eLIBs_printf("identify card failed\n");
        if (ctrller->int_use)
        {
            esINT_DisableINT(INTC_IRQNO_SDMMC0 + card_no);
        }
        goto err1;
    }
	__here__;

    ctrller->card = card;

    eLIBs_printf("SDC %d identified successfully\n", card_no);
    
    return card->csd.capacity;

err1:
    esCLK_MclkOnOff(ctrller->hclk, 0);
	esCLK_MclkReset(ctrller->mclk, 1);
    esCLK_MclkOnOff(ctrller->mclk, 0);
    esMEMS_Bfree(card, sizeof(struct mmc_card));
    card = NULL;
    ctrller->card = NULL;
err0:
    return ret;
}

/*
****************************************************************************************************
*                                       BSP_SDC_RemoveCard
*              
* Description: Exit card.
*              
* Arguments  : card_no      : the card no.
*              
* Return     : EPDK_OK
*              EPDK_FAIL
*              
* Notes      : 
*              
****************************************************************************************************
*/
__s32 BSP_SDC_RemoveCard(__u32 card_no)
{
    sdc_ctrl_t      *ctrller = sdc_host[card_no];
    struct mmc_card *card = NULL;

    if (card_no >= SDC_COUNT)
    {
        __wrn("error card NO. %d\n", card_no);
        return EPDK_FAIL;
    }

    if (ctrller)
    {
        card = ctrller->card;
        sdc_exit(card_no);
        if (ctrller->int_use)
        {
            esINT_DisableINT(INTC_IRQNO_SDMMC0 + card_no);
        }
        
		esCLK_MclkOnOff(ctrller->mclk, 0);
        esCLK_MclkOnOff(ctrller->hclk, 0);
        esCLK_MclkReset(ctrller->mclk,1);
        if (card)
        {
            esMEMS_Bfree(card, sizeof(struct mmc_card));
            card = NULL;
            ctrller->card = NULL;
        }
    }

    eLIBs_printf("SDC %d removed\n", card_no);
    
    return EPDK_OK;
}

/*
****************************************************************************************************
*                                       BSP_SDC_BlockRead
*
* Description: Read number of block from card.
*              
* Arguments  : card_no      : the card no.
*              blk          : the start block no.
*              nblk         : number of block to be read.
*              buf          : buffer receives data, alloc by caller.
*              
* Return     : EPDK_OK
*              EPDK_FAIL
*              
* Notes      : 
*              
****************************************************************************************************
*/
__s32 BSP_SDC_BlockRead(__u32 card_no, __u32 blk, __u32 nblk, void *buf)
{
    __msg("SDC %d read, blk %d, n %d\n", card_no, blk, nblk);
    return sd_mmc_blk_read(card_no, blk, nblk, buf);
}

/*
****************************************************************************************************
*                                       BSP_SDC_BlockWrite
*              
* Description: Write number of block to card.
*              
* Arguments  : card_no      : the card no.
*              blk          : the start block no.
*              nblk         : number of block to be read.
*              buf          : buffer receives data, alloc by caller.
*              
* Return     : EPDK_OK
*              EPDK_FAIL
*              
* Notes      : 
*              
****************************************************************************************************
*/
__s32 BSP_SDC_BlockWrite(__u32 card_no, __u32 blk, __u32 nblk, const void *buf)
{
    __msg("SDC %d write, blk %d, n %d\n", card_no, blk, nblk);
    return sd_mmc_blk_write(card_no, blk, nblk, buf);
}

/*
****************************************************************************************************
*                                       BSP_SDC_Clock_Change
*              
* Description: Clock change function.
*              
* Arguments  : card_no      : the card no.
*              change_sclk  : the clock source of sd.
*              
* Return     : EPDK_OK
*              EPDK_FAIL
*              
* Notes      : 
*              
****************************************************************************************************
*/
__s32 BSP_SDC_Clock_Change(__u32 card_no, __sdc_clk_src_e change_src)
{
    /*sdc_ctrl_t *ctrller = (sdc_ctrl_t *)sdc_host[card_no];
    __ccu_sys_clk_e usable_src[] = {CSP_CCM_SYS_CLK_VIDEO_PLL0, CSP_CCM_SYS_CLK_VIDEO_PLL0, CSP_CCM_SYS_CLK_SDRAM_PLL, CSP_CCM_SYS_CLK_CORE_PLL};
    __ccu_sys_clk_e source;

    source = (CSP_CCM_sysClkNo_t)esCLK_GetMclkSrc(ctrller->mclk);
    if (source != usable_src[change_src])
    {
        return EPDK_FAIL;
    }

    sdc_set_mclk(ctrller->mclk, source, 100000000);
    sdc_update_clock(card_no, ctrller->cclk);*/

    return EPDK_OK;
}

