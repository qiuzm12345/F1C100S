/*
****************************************************************************************************
*                                               MELIS
*                               the Easy Portable/Player Develop Kits
*                                           SDMMC Driver
*
*                           (c) Copyright 2011-2014, All winners Co,Ld.
*                                       All Rights Reserved
*
* File    : clk_for_sd.c
* By      : james.deng
* Version : 1.0.0
* Date    : 2011-11-30
* Descript: 
* Update  : <date>          <author>            <version>           <notes>
*           2011-11-30      james.deng          1.0.0               build the file.
****************************************************************************************************
*/

#include "sd_i.h"
#if SDMMC_PM_ENABLE
static __s32 cb_SDMMC_ClockChange(__u32 cmd, __s32 aux, __u32 card_no);

#define cb_SDMMC_ClockChangeGen(n) \
static __s32 cb_SDMMC##n##_ClockChange(__u32 cmd, __s32 aux) \
{ \
    return cb_SDMMC_ClockChange(cmd, aux, n); \
}

cb_SDMMC_ClockChangeGen(0)
cb_SDMMC_ClockChangeGen(1)

static __s32(*Callback[])(__u32 cmd, __s32 aux) =
{
    cb_SDMMC0_ClockChange,
    cb_SDMMC1_ClockChange,
};
#endif
// 需要保留 sd_clk_adjust_sem信号量，做保护用，但是怎样跟上层保持一致，
// 比如，ccmu变频时或者dram变频时，需要锁住，不让外部读写。
static __krnl_event_t *sd_clk_adjust_sem[SDC_COUNT] = {NULL};

#if SDMMC_PM_ENABLE
static __u32          clk_adjust_lock[SDC_COUNT] = {0};

// sdcard module clock id
static __s32 sdmmc_mod_clk[SDC_COUNT] =
{
    CSP_CCM_MOD_CLK_SDC0,
    CSP_CCM_MOD_CLK_SDC1,
};
#endif

#if SDMMC_PM_ENABLE
static __s32 cb_SDMMC_ClockChange(__u32 cmd, __s32 aux, __u32 card_no)
{
    __s32 cpu_sr;
    
    switch (cmd)
    {
        case CLK_CMD_SCLKCHG_REQ:
        {
            __u32 tmpLock;

            ENTER_CRITICAL(cpu_sr);
            tmpLock = clk_adjust_lock[card_no];
            clk_adjust_lock[card_no]++;
            EXIT_CRITICAL(cpu_sr);

            if (!tmpLock)
            {
                sdmmc_lock(card_no);
            }
            
            return EPDK_OK;
        }

        case CLK_CMD_SCLKCHG_DONE:
        {
            __u32 tmpLock;

            ENTER_CRITICAL(cpu_sr);
            clk_adjust_lock[card_no]--;
            tmpLock = clk_adjust_lock[card_no];
            EXIT_CRITICAL(cpu_sr);

            if (!tmpLock)
            {
                // sdc is attach to VE PLL, which clock is stable
                // just make sure sdc is locked when AHB clock changing
                sdmmc_unlock(card_no);
            }
            
            return EPDK_OK;
        }
        
        default:
        {
            return EPDK_FAIL;
        }
    }
}

/*
****************************************************************************************************
*                                       sdmmc_pm_init
*              
* Description: 
*              
* Arguments  : 
*              
* Return     : 
*              
* Notes      : 
*              
****************************************************************************************************
*/
__s32 sdmmc_pm_init(__u32 card_no)
{
    __s32 ret;
    __u8  err;
    
    // create semaphore
    sd_clk_adjust_sem[card_no] = esKRNL_SemCreate(1);
    if (!sd_clk_adjust_sem[card_no])
    {
        __wrn("create semphore failed\n");
        return EPDK_FAIL;
    }

    clk_adjust_lock[card_no] = 0;

    // register callback
    ret = esCLK_MclkRegCb(sdmmc_mod_clk[card_no], Callback[card_no]);
    if (ret)
    {
        esKRNL_SemDel(sd_clk_adjust_sem[card_no], OS_DEL_ALWAYS, &err);
    }
    
    return ret;
}

/*
****************************************************************************************************
*                                       sdmmc_pm_exit
*              
* Description: 
*              
* Arguments  : 
*              
* Return     : 
*              
* Notes      : 
*              
****************************************************************************************************
*/
__s32 sdmmc_pm_exit(__u32 card_no)
{
    __u8 err;
    
    clk_adjust_lock[card_no] = 0;

    if (sd_clk_adjust_sem[card_no])
    {
        esKRNL_SemDel(sd_clk_adjust_sem[card_no], OS_DEL_ALWAYS, &err);
    }

    /* unregister callback */
    esCLK_MclkUnregCb(sdmmc_mod_clk[card_no], Callback[card_no]);
    
    return EPDK_OK;
}
#endif
/*
****************************************************************************************************
*                                       sdmmc_lock
*              
* Description: Lock sdcard.
*              
* Arguments  : card_no      : which card to be lock.
*              
* Return     : EPDK_OK
*              
* Notes      : Make sure the card_no is valid.
*              
****************************************************************************************************
*/
__s32 sdmmc_lock(__u32 card_no)
{
    __u8 err;
    
    esKRNL_SemPend(sd_clk_adjust_sem[card_no], 0, &err);
	if(OS_NO_ERR!= err)
	{
    	return EPDK_FAIL;    
	}
    return EPDK_OK;
}

/*
****************************************************************************************************
*                                       sdmmc_unlock
*              
* Description: Unlock sdcard.
*              
* Arguments  : card_no      : which card to be unlock.
*              
* Return     : EPDK_OK
*              EPDK_FAIL
*              
* Notes      : Make sure the card_no is valid.
*              
****************************************************************************************************
*/
__s32 sdmmc_unlock(__u32 card_no)
{
    esKRNL_SemPost(sd_clk_adjust_sem[card_no]);
    
    return EPDK_OK;
}

