/*
****************************************************************************************************
*                                               MELIS
*                               the Easy Portable/Player Develop Kits
*                                           SDMMC Module
*
*                           (c) Copyright 2011-2014, All winners Co,Ld.
*                                       All Rights Reserved
*
* File    : host_op.c
* By      : james.deng
* Version : 1.0.0
* Date    : 2011-11-25
* Descript: the imeplement of sdmmc host operation.
* Update  : <date>          <author>            <version>           <notes>
*           2011-11-25      james.deng          1.0.0               build the file.
****************************************************************************************************
*/

//#include <string.h>
#include "bsp_sdc_i.h"
#include "host_op.h"
#include "sdxc.h"

#define SDMMC0_REG_BASE         (0x01c0f000)
#define READ_REG32(reg)			(*(volatile unsigned int   *)(reg))
#define WRITE_REG32(Value, reg)	(*(volatile unsigned int   *)(reg) = (Value))

static __u32	gctrl_bak ;
static __u32	clkcr_bak ;
static __u32	timeout_bak ;
static __u32	width_bak ;
static __u32	imask_bak ;
static __u32	ftrglevel_bak ;
static __u32	dbgc_bak ;
static __u32	dmac_bak ;
static __u32	idie_bak ;


static __s32 sdc_config_pins(__u32 card_no)
{
    sdc_ctrl_t* ctrller = sdc_host[card_no];
    char *card_name[] = {"sdcard0_para", "sdcard1_para", "sdcard2_para", "sdcard3_para"};
    __hdle  hpins = NULL;
	user_gpio_set_t  gpio_set[6];
	__s32  ret;
	__s32 gpio_num = (ctrller->_1bit_card)?3:6;
	__here__;
	ret = esCFG_GetGPIOSecData(card_name[card_no], (void *)gpio_set, gpio_num);
	
	if(!ret)
	{
		__msg("get script succeed .............\n");
		hpins = esPINS_PinGrpReq(gpio_set, gpio_num);
	}
	else
	{
		MSG_WRN("sdc%d request gpio failed!\n");
		return EBSP_FALSE;
	}
    
    ctrller->hpins = hpins;
    return EPDK_OK;
}

static __s32 sdc_config_clk(__u32 card_no, __u32 mod_clk)
{
    sdc_ctrl_t      *ctrller = sdc_host[card_no];
    __hdle          hclk = NULL;
    __hdle          mclk = NULL;
    __u32 sdc_hclk[] = {CSP_CCM_MOD_CLK_AHB_SDC0, CSP_CCM_MOD_CLK_AHB_SDC1};
    __u32 sdc_mclk[] = {CSP_CCM_MOD_CLK_SDC0, CSP_CCM_MOD_CLK_SDC1};
	__u32	i ;
    // request clock
    hclk = esCLK_OpenMclk(sdc_hclk[card_no]);
    if (NULL == hclk)
    {
        __wrn("SDC %d requset AHB clock handler failed\n", card_no);
        return EPDK_FAIL;
    }
    esCLK_MclkOnOff(hclk, 1);

    mclk = esCLK_OpenMclk(sdc_mclk[card_no]);
    if (NULL == mclk)
    {
        __wrn("SDC %d requset module clock handler failed\n", card_no);
        esCLK_MclkOnOff(hclk, 0);
        esCLK_CloseMclk(hclk);
        return EPDK_FAIL;
    }
	esCLK_MclkOnOff(hclk, 0);
	esCLK_MclkReset(mclk,1);
	for(i=0;i<1000;i++);
	esCLK_MclkReset(mclk,0);

    sdc_set_mclk(mclk, CSP_CCM_SYS_CLK_PERIPH_PLL, mod_clk);
    ctrller->hclk = hclk;
    ctrller->mclk = mclk;
    return EPDK_OK;
}

static __s32 sdc_remap_iomem(__u32 card_no)
{
    sdc_ctrl_t *ctrller = sdc_host[card_no];
    __u32      ioremap = SDMMC0_REG_BASE + card_no * 0x1000;

    ioremap = (__u32)esMEMS_GetIoVAByPA(ioremap, 0);
	__msg("ioremap=%x\n",ioremap);
    ctrller->base = ioremap;
    
    return EPDK_OK;
}

__s32 sdc_set_mclk(__hdle mclk_hdle, __s32 source, __u32 mclk)
{

    __u32 src_clk = 0;
    __u32 mclk_div = 1;
    __u32 real_mclk = 0;

    esCLK_MclkOnOff(mclk_hdle, 0);
    esCLK_SetMclkSrc(mclk_hdle, source);
    src_clk = esCLK_GetSrcFreq(source);

    real_mclk = src_clk / mclk_div;
    //while (real_mclk > mclk && mclk_div <= 64)
	while (real_mclk > mclk && mclk_div <= 16*8)
    {
        mclk_div++;
        real_mclk = src_clk / mclk_div;
    }
#ifdef FPGA_PLATFORM
	mclk_div = 0 ;
#endif
    esCLK_SetMclkDiv(mclk_hdle, mclk_div);
    esCLK_MclkOnOff(mclk_hdle, 1);
    return EPDK_OK;
}

__s32 sdc_resource_request(__u32 card_no)
{
    __s32 ret = EPDK_FAIL;
	__here__;
    ret = sdc_config_pins(card_no);
    if (ret)
    {
        goto out;
    }
	__here__;
    ret = sdc_config_clk(card_no, 100000000);
    if (ret)
    {
        goto out;
    }
	__here__;
    ret = sdc_remap_iomem(card_no);
    if (ret)
    {
        goto out;
    }
	__here__;
out:
    return ret;
}

__s32 sdc_resource_release(__u32 card_no)
{
    sdc_ctrl_t *ctrller = sdc_host[card_no];

    if (ctrller->hpins)
    {
        esPINS_PinGrpRel(ctrller->hpins, 1);
        ctrller->hpins = NULL;
    }
    
    if (ctrller->hclk)
    {
        esCLK_MclkOnOff(ctrller->hclk, 0);
        esCLK_CloseMclk(ctrller->hclk);
    }
    
    if (ctrller->mclk)
    {
        esCLK_MclkOnOff(ctrller->mclk, 0);
		esCLK_MclkReset(ctrller->mclk,1);
        esCLK_CloseMclk(ctrller->mclk);
    }

    return EPDK_OK;
}

__s32 sdc_reset(__u32 card_no)
{
    sdc_ctrl_t *ctrller = sdc_host[card_no];
    
    sdxc_reset(ctrller);
    sdxc_program_clk(ctrller);
    
    return EPDK_OK;
}

__s32 sdc_update_clock(__u32 card_no, __u32 cclk)
{
    sdc_ctrl_t      *ctrller = sdc_host[card_no];
    __u32           mclk;
    __u32           clk_div;
    __s32 		mclk_src;

#ifndef FPGA_PLATFORM
    mclk_src = esCLK_GetMclkSrc(ctrller->mclk);
    clk_div = esCLK_GetMclkDiv(ctrller->mclk);
    mclk = esCLK_GetSrcFreq(mclk_src) / clk_div;
#else
	mclk = 24000000 ;
#endif
	if( (!mclk) || (!cclk))
	{
		__wrn("source clk or request clk is null, check mclk=%d cclk=%d\n",mclk,cclk);
		return EPDK_FAIL ;
	}
    return sdxc_update_clk(ctrller, mclk, cclk);
}

__s32 sdc_set_buswidth(__u32 card_no, __u32 width)
{
    sdc_ctrl_t *ctrller = sdc_host[card_no];
    
    sdxc_set_buswidth(ctrller, width);
    
    return EPDK_OK;
}

__u32 sdc_check_card_busy(__u32 card_no)
{
    sdc_ctrl_t *ctrller = sdc_host[card_no];
    
    return sdxc_check_card_busy(ctrller);
}

__s32 sdc_set_ddr(__u32 card_no, __u32 ddr)
{
    sdc_ctrl_t *ctrller = sdc_host[card_no];
    
    if (ddr)
        sdxc_sel_ddr_mode(ctrller);
    else
        sdxc_sel_sdr_mode(ctrller);

    return EPDK_OK;
}

__s32 sdc_is_1bit_card(__u32 card_no)
{
    sdc_ctrl_t *ctrller = sdc_host[card_no];

    return ctrller->_1bit_card;
}

__s32 sdc_init(__u32 card_no)
{
    sdc_ctrl_t *ctrller = sdc_host[card_no];
    
    ctrller->ops.send_request = sdxc_request;
    ctrller->ops.finalize_requset = sdxc_request_done;
    ctrller->ops.check_status = sdxc_check_status;

    return sdxc_init(ctrller);
}

__s32 sdc_exit(__u32 card_no)
{
    sdc_ctrl_t *ctrller = sdc_host[card_no];
    
    return sdxc_exit(ctrller);
}

static __s32 sdc_clk_on_off(__u32 card_no, __u32 on_ff)
{
    sdc_ctrl_t      *ctrller = sdc_host[card_no];
    __u32 sdc_hclk[] = {CSP_CCM_MOD_CLK_AHB_SDC0, CSP_CCM_MOD_CLK_AHB_SDC1};
    __u32 sdc_mclk[] = {CSP_CCM_MOD_CLK_SDC0, CSP_CCM_MOD_CLK_SDC1};

	if( on_ff == 1)
	{
		esCLK_MclkOnOff(ctrller->hclk, 1);
		esCLK_MclkReset(ctrller->mclk,0);
	}
	else
	{
		esCLK_MclkOnOff(ctrller->hclk, 0);
		esCLK_MclkReset(ctrller->mclk,1);
	}

    return EPDK_OK;
}

static __u32 sdc_save_regs(__u32 card_no)
{
	sdc_ctrl_t  *ctrller = sdc_host[card_no];
	gctrl_bak = READ_REG32(SDXC_REG_GCTRL);
	clkcr_bak = READ_REG32(SDXC_REG_CLKCR);
	timeout_bak = READ_REG32(SDXC_REG_TMOUT);
	width_bak = READ_REG32(SDXC_REG_WIDTH);
	imask_bak = READ_REG32(SDXC_REG_IMASK);
	ftrglevel_bak = READ_REG32(SDXC_REG_FTRGL);
	dbgc_bak = READ_REG32(SDXC_REG_DBGC);
	dmac_bak = READ_REG32(SDXC_REG_DMAC);
	idie_bak = READ_REG32(SDXC_REG_IDIE);

	return 0;
}

static __u32 sdc_restore_regs(__u32 card_no)
{ 
	sdc_ctrl_t  *ctrller = sdc_host[card_no];
	WRITE_REG32(gctrl_bak,SDXC_REG_GCTRL);
	WRITE_REG32(clkcr_bak,SDXC_REG_CLKCR);
	WRITE_REG32(timeout_bak,SDXC_REG_TMOUT);
	WRITE_REG32(width_bak,SDXC_REG_WIDTH);
	WRITE_REG32(imask_bak,SDXC_REG_IMASK);
	WRITE_REG32(ftrglevel_bak,SDXC_REG_FTRGL);
	if (dbgc_bak)
	WRITE_REG32(0xdeb, SDXC_REG_DBGC);
	WRITE_REG32(dmac_bak,SDXC_REG_DMAC);
	WRITE_REG32(idie_bak,SDXC_REG_IDIE);
	return 0;
}

static __s32 change_io_function( __u32 card_no, __u32 func, __u32 value )
{
    __hdle	hpin ;
	user_gpio_set_t     gpio_set[8] = {0};
	__u32		i ;
	char *card_name[] = {"sdcard0_para", "sdcard1_para"};


    esCFG_GetGPIOSecData(card_name[card_no], (void *)gpio_set, 8);
	
	for(i=0; i<sizeof(gpio_set)/sizeof(gpio_set[0]); i++ )
	{

		gpio_set[i].mul_sel = func ;
		gpio_set[i].data = value ;
	}
	hpin = esPINS_PinGrpReq(gpio_set,8);
	esPINS_PinGrpRel(hpin,2);
	return 0 ;
}
__s32 exception_handle(__u32 card_no)
{
	sdc_ctrl_t  *ctrller = sdc_host[card_no];

	sdxc_reset(ctrller);					// reset

	change_io_function(card_no,1,1);		// set pin to output and high

	sdc_save_regs(card_no);					// save reg
	sdc_clk_on_off(card_no, 0);				// off clock and enable reset
	__log("sdc reset and off clock\n");		// don't remove, this work as delay
	sdc_clk_on_off(card_no, 1);				// on clock and disable reset
	sdc_restore_regs(card_no);				// restore reg
	sdxc_reset(ctrller);					// reset
	sdxc_program_clk(ctrller);				// update clock
	WRITE_REG32(0xffffffff,SDXC_REG_RINTR);	// clear int
	change_io_function(card_no,2,1);		// change pin function to sdcard
	return 0 ;

}
__s32 sdc_sendrequest(__u32 card_no, sdc_request *request)
{
	__s32 ret0 = EPDK_OK;
	__s32 ret1 = EPDK_OK;
    sdc_ctrl_t  *ctrller = sdc_host[card_no];
    sdc_req_ops *ops     = &ctrller->ops;

    ops->send_request(ctrller, request);
    if (ctrller->int_use && ctrller->lock)
    {
        __u8 err = 0;

        esKRNL_SemPend(ctrller->lock, 0, &err);
		if(err == OS_TIMEOUT){
			eLIBs_printf("fatal error sdc_send cmd[0x%x] timeout---------\n",(request->cmd->cmd_val));// cmd_val bit0-5 response cmd
			exception_handle(card_no);
			ret0 = EPDK_FAIL;
		}
    }
    else
    {
        __u32 complete = 0;
        __u32 err = 0;

        do
        {
            ops->check_status(ctrller, &complete, &err);
        } while (!err && !complete);
    }
	ret1 = ops->finalize_requset(ctrller);
    return (ret0 | ret1);
}

__s32 sdc_irq_handler(void *pArg)
{
    sdc_ctrl_t  *ctrller = (sdc_ctrl_t *)pArg;
    sdc_req_ops *ops = &ctrller->ops;
    __u32       complete = 0;
    __u32       err = 0;
    
    __inf("SDC %d irq handler\n", ctrller->card_no);
    ops->check_status(ctrller, &complete, &err);
    if (err || complete)
    {
        esKRNL_SemPost(ctrller->lock);
        __inf("SDC %d irq post, err %x, done %x\n", ctrller->card_no, err, complete);
    }

    return EPDK_OK;
}

