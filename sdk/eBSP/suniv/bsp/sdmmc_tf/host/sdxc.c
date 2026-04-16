/*
****************************************************************************************************
*                                               MELIS
*                               the Easy Portable/Player Develop Kits
*                                           SDMMC Module
*
*                           (c) Copyright 2011-2014, All winners Co,Ld.
*                                       All Rights Reserved
*
* File    : sdxc.c
* By      : james.deng
* Version : 1.0.0
* Date    : 2011-11-25
* Descript: the imeplement of sd 3.0 controller.
* Update  : <date>          <author>            <version>           <notes>
*           2011-11-25      james.deng          1.0.0               build the file.
****************************************************************************************************
*/

//#include <string.h>
#include "../bsp_sdc_i.h"
#include "host_op.h"
#include "sdxc.h"

#define READ_REG32(reg)			(*(volatile unsigned int   *)(reg))
#define WRITE_REG32(Value, reg)	(*(volatile unsigned int   *)(reg) = (Value))

#define		ALLOC_IDMA_BUF_ONE_TIME		1
#if ALLOC_IDMA_BUF_ONE_TIME
static  smc_idma_des 		   *pidma_des_buf;
#endif
static __inline void sdxc_fifo_reset(sdc_ctrl_t *ctrller)
{
    WRITE_REG32(READ_REG32(SDXC_REG_GCTRL) | SDXC_FIFOReset, SDXC_REG_GCTRL);
}

static __inline void sdxc_dma_reset(sdc_ctrl_t *ctrller)
{
    WRITE_REG32(READ_REG32(SDXC_REG_GCTRL) | SDXC_DMAReset, SDXC_REG_GCTRL);
}

static __inline void sdxc_int_enable(sdc_ctrl_t *ctrller)
{
    WRITE_REG32(READ_REG32(SDXC_REG_GCTRL) | SDXC_INTEnb, SDXC_REG_GCTRL);
}

static __inline void sdxc_int_disable(sdc_ctrl_t *ctrller)
{
    WRITE_REG32(READ_REG32(SDXC_REG_GCTRL) & (~SDXC_INTEnb), SDXC_REG_GCTRL);
}

static __inline void sdxc_dma_enable(sdc_ctrl_t *ctrller)
{
    WRITE_REG32(READ_REG32(SDXC_REG_GCTRL) | SDXC_DMAEnb, SDXC_REG_GCTRL);
}

static __inline void sdxc_dma_disable(sdc_ctrl_t *ctrller)
{
    WRITE_REG32(READ_REG32(SDXC_REG_GCTRL) | SDXC_DMAReset, SDXC_REG_GCTRL);
    WRITE_REG32(READ_REG32(SDXC_REG_GCTRL) & (~SDXC_DMAEnb), SDXC_REG_GCTRL);
}

static __inline void sdxc_idma_reset(sdc_ctrl_t *ctrller)
{
    WRITE_REG32(SDXC_IDMACSoftRST, SDXC_REG_DMAC);
}

static __inline void sdxc_idma_on(sdc_ctrl_t *ctrller)
{
    WRITE_REG32(SDXC_IDMACFixBurst | SDXC_IDMACIDMAOn, SDXC_REG_DMAC);
}

static __inline void sdxc_idma_off(sdc_ctrl_t *ctrller)
{
    WRITE_REG32(0, SDXC_REG_DMAC);
}

static __inline void sdxc_idma_int_enable(sdc_ctrl_t *ctrller, __u32 int_mask)
{
    WRITE_REG32(READ_REG32(SDXC_REG_IDIE) | int_mask, SDXC_REG_IDIE);
}

static __inline void sdxc_idma_int_disable(sdc_ctrl_t *ctrller, __u32 int_mask)
{
    WRITE_REG32(READ_REG32(SDXC_REG_IDIE) & (~int_mask), SDXC_REG_IDIE);
}

static __inline void sdxc_cd_debounce_on(sdc_ctrl_t *ctrller)
{
    WRITE_REG32(READ_REG32(SDXC_REG_GCTRL) | SDXC_DebounceEnb, SDXC_REG_GCTRL);
}

static __inline void sdxc_cd_debounce_off(sdc_ctrl_t *ctrller)
{
    WRITE_REG32(READ_REG32(SDXC_REG_GCTRL) & (~SDXC_DebounceEnb), SDXC_REG_GCTRL);
}

static __inline void sdxc_sel_access_mode(sdc_ctrl_t *ctrller, __u32 access_mode)
{
    WRITE_REG32((READ_REG32(SDXC_REG_GCTRL) & (~SDXC_ACCESS_BY_AHB)) | access_mode, SDXC_REG_GCTRL);
}

static __inline __u32 sdxc_enable_imask(sdc_ctrl_t *ctrller, __u32 imask)
{
    __u32 newmask;
    
    newmask = READ_REG32(SDXC_REG_IMASK) | imask;
    WRITE_REG32(newmask, SDXC_REG_IMASK);
    
    return newmask;
}

static __inline __u32 sdxc_disable_imask(sdc_ctrl_t *ctrller, __u32 imask)
{
    __u32 newmask;
    
    newmask = READ_REG32(SDXC_REG_IMASK) & (~imask);
    WRITE_REG32(newmask, SDXC_REG_IMASK);
    
    return newmask;
}

void sdxc_sel_ddr_mode(sdc_ctrl_t *ctrller)
{
    WRITE_REG32(READ_REG32(SDXC_REG_GCTRL) | SDXC_DDR_MODE, SDXC_REG_GCTRL);
}

void sdxc_sel_sdr_mode(sdc_ctrl_t *ctrller)
{
    WRITE_REG32(READ_REG32(SDXC_REG_GCTRL) & (~SDXC_DDR_MODE), SDXC_REG_GCTRL);
}

void sdxc_set_buswidth(sdc_ctrl_t *ctrller, __u32 width)
{
    switch (width)
    {
        case 1:
            WRITE_REG32(SDXC_WIDTH1, SDXC_REG_WIDTH);
            break;
            
        case 4:
            WRITE_REG32(SDXC_WIDTH4, SDXC_REG_WIDTH);
            break;
            
        case 8:
            WRITE_REG32(SDXC_WIDTH8, SDXC_REG_WIDTH);
            break;
            
        default:
            WRITE_REG32(SDXC_WIDTH1, SDXC_REG_WIDTH);
    }
}

__s32 sdxc_reset(sdc_ctrl_t *ctrller)
{
    __u32 value = SDXC_SoftReset | SDXC_FIFOReset | SDXC_DMAReset;
    __s32 time = 0xffff;
	__here__;

	DebugPrintf("SDC %d reset ctrller->base=%x\n", ctrller->card_no,ctrller->base);
    WRITE_REG32(value, SDXC_REG_GCTRL);
    while (time-- && (READ_REG32(SDXC_REG_GCTRL) & value));
    if (time <= 0)
    {
        __log("SDC %d reset time out\n", ctrller->card_no);
        return EPDK_FAIL;
    }
	DebugPrintf("SDC reset finish \n");
    return EPDK_OK;
}

__s32 sdxc_program_clk(sdc_ctrl_t *ctrller)
{
    __u32 value;
    __s32 time = 0xf000;
    __s32 ret = EPDK_OK;

    value = SDXC_Start | SDXC_UPCLKOnly | SDXC_WaitPreOver;
    WRITE_REG32(value, SDXC_REG_CMDR);

    // disable command done interrupt
    sdxc_disable_imask(ctrller, SDXC_CmdDone);

    while (time-- && (READ_REG32(SDXC_REG_CMDR) & SDXC_Start));
    if (time <= 0)
    {
        __wrn("SDC %d change clock time out\n");
        ret = EPDK_FAIL;
    }

    // clear command done flag
    value = READ_REG32(SDXC_REG_RINTR);
    WRITE_REG32(value, SDXC_REG_RINTR);

    // enable command done interrupt
    sdxc_enable_imask(ctrller, SDXC_CmdDone);

    return ret;
}

__s32 sdxc_update_clk(sdc_ctrl_t *ctrller, __u32 sclk, __u32 cclk)
{
    __u32 value = 0;
    __u32 clk_div = 0;
    __u32 real_clk = 0;

    // caculate new clock divider
    clk_div = (sclk / cclk) >> 1;
    real_clk = clk_div ? sclk / (clk_div << 1) : sclk;
    while (real_clk > cclk)
    {
        clk_div++;
        real_clk = sclk / (clk_div << 1);
    }

    __msg("sdc %d change clock over, src_clk %d, req_clk %d, real_clk %d, div %d\n", ctrller->card_no, sclk, cclk, real_clk, clk_div);

    // update new clock
    // disable clock
    value = READ_REG32(SDXC_REG_CLKCR) & (~SDXC_CardClkOn);
    WRITE_REG32(value, SDXC_REG_CLKCR);
    if (sdxc_program_clk(ctrller))
    {
        __wrn("clock program failed in step 1\n");
        return EPDK_FAIL;
    }

    // update divider
    value = READ_REG32(SDXC_REG_CLKCR);
    value &= ~0xff;
    value |= clk_div & 0xff;
    WRITE_REG32(value, SDXC_REG_CLKCR);
    if (sdxc_program_clk(ctrller))
    {
        __wrn("clock program failed in step 2\n");
        return EPDK_FAIL;
    }

    // re-enable clock
   // value = READ_REG32(SDXC_REG_CLKCR) | SDXC_CardClkOn | SDXC_LowPowerOn;
	value = READ_REG32(SDXC_REG_CLKCR) | SDXC_CardClkOn ;
    WRITE_REG32(value, SDXC_REG_CLKCR);
    if (sdxc_program_clk(ctrller))
    {
        __wrn("clock program failed in step 3\n");
        return EPDK_FAIL;
    }

    ctrller->cclk = real_clk;
    
    return real_clk;
}

static void sdxc_send_cmd(sdc_ctrl_t *ctrller, sdc_cmd *cmd)
{
    __u32 cmd_val = 0;
    __u32 *cmd_p = (__u32 *)&cmd->cmd_val;

    cmd_val = SDXC_Start | *cmd_p;

    ctrller->wait = SDC_WAIT_CMD_DONE;
    if (ctrller->dma_hdle && !(cmd_val & SDXC_Write))
	{
		ctrller->wait = SDC_WAIT_IDMA_DONE;
	}
	else if (cmd_val & SDXC_SendAutoStop)
    {
    	sdxc_disable_imask(ctrller, 0x3c);
        ctrller->wait = SDC_WAIT_AUTOCMD_DONE;
    }
    else if (cmd_val & SDXC_DataExp)
    {
    	sdxc_disable_imask(ctrller, 0x34);
        ctrller->wait = SDC_WAIT_DATA_OVER;
    }

    WRITE_REG32(cmd->arg, SDXC_REG_CARG);
    WRITE_REG32(cmd_val, SDXC_REG_CMDR);
}

static void sdxc_trans_by_ahb(sdc_ctrl_t *ctrller, sdc_data *data)
{
    __u32 i, j;
    __u32 *buf_temp;
    __u32 time;

    for (i = 0; i < data->blist_len; i++)
    {
        buf_temp = data->blist[i].buffer;
        if (data->dir == SDC_DATA_READ)
        {
            for (j = 0; j < (data->blist[i].len >> 2); j++)
            {
                time = 0x7ffff;
                while ((READ_REG32(SDXC_REG_STAS) & SDXC_FIFOEmpty) && time--);
				if (time == 0) {
					__wrn("read timeout\n");
				}
                buf_temp[j] = READ_REG32(SDXC_REG_FIFO);
            }
        }
        else if (data->dir == SDC_DATA_WRITE)
        {
            for (j = 0; j < (data->blist[i].len >> 2); j++)
            {
                time = 0x7ffff;
                while ((READ_REG32(SDXC_REG_STAS) & SDXC_FIFOFull) && time--);
				if (time == 0) {
					__wrn("write timeout\n");
				}
				WRITE_REG32(buf_temp[j], SDXC_REG_FIFO);
            }
        }
        else
        {
            __wrn("illigle data request\n");
        }
    }
}

static smc_idma_des *sdxc_alloc_idma_des(sdc_data *data)
{
    smc_idma_des *pdes = NULL;
    __u32 des_idx = 0;
    __u32 buff_frag_num = 0;
    __u32 remain;
    __u32 i, j;

#if ALLOC_IDMA_BUF_ONE_TIME
	if(pidma_des_buf == NULL)
	{
		pidma_des_buf = (smc_idma_des *)esMEMS_Balloc(sizeof(smc_idma_des) * SDXC_MAX_DES_NUM);
	    if (pidma_des_buf == NULL)
	    {
	        return NULL;
	    }
	}
	pdes = pidma_des_buf ;
	eLIBs_memset((void *)pdes, 0, sizeof(smc_idma_des) * SDXC_MAX_DES_NUM);
#else
    pdes = (smc_idma_des *)esMEMS_Balloc(sizeof(smc_idma_des) * SDXC_MAX_DES_NUM);
    if (pdes == NULL)
    {
        return NULL;
    }
    eLIBs_memset((void *)pdes, 0, sizeof(smc_idma_des) * SDXC_MAX_DES_NUM);
#endif
    // ≥ı ºªØIDMA Descriptor
#if SDXC_DES_MODE == 0
    for (i = 0; i < data->blist_len; i++)
    {
        // SDXC_DES_NUM_SHIFT == 13, num = len/8192 = len>>13
        buff_frag_num = data->blist[i].len >> SDXC_DES_NUM_SHIFT;
        remain = data->blist[i].len & (SDXC_DES_BUFFER_MAX_LEN - 1);
        if (remain)
        {
            buff_frag_num ++;
        }
        else
        {
            remain = SDXC_DES_BUFFER_MAX_LEN;
        }
        for (j = 0; j < buff_frag_num; j++, des_idx++)
        {
            __inf("sg %d, frag %d, remain %d\n", i, j, remain);
            pdes[des_idx].des_chain = 1;
            pdes[des_idx].own = 1;
            pdes[des_idx].dic = 1;
            if (buff_frag_num > 1 && j != buff_frag_num - 1)
            {
                pdes[des_idx].data_buf1_sz = SDXC_DES_BUFFER_MAX_LEN;
            }
            else
            {
                pdes[des_idx].data_buf1_sz = remain;
            }

            pdes[des_idx].buf_addr_ptr1 = (__u32)esMEMS_VA2PA(data->blist[i].buffer) + j * SDXC_DES_BUFFER_MAX_LEN;
            if (i == 0 && j == 0)
            {
                pdes[des_idx].first_des = 1;
            }

            if ((i == data->blist_len - 1) && (j == buff_frag_num - 1))
            {
                pdes[des_idx].dic = 0;
                pdes[des_idx].last_des = 1;
                pdes[des_idx].end_of_ring = 0;
                pdes[des_idx].buf_addr_ptr2 = NULL;
            }
            else
            {
                pdes[des_idx].buf_addr_ptr2 = (__u32)esMEMS_VA2PA(&pdes[des_idx + 1]);
            }
            
            __inf("des[%d](%x): [0] = %x, [1] = %x, [2] = %x, [3] = %x\n", des_idx, &pdes[des_idx],
                ((__u32 *)&pdes[des_idx])[0], ((__u32 *)&pdes[des_idx])[1],
                ((__u32 *)&pdes[des_idx])[2], ((__u32 *)&pdes[des_idx])[3]);
        }

        esMEMS_CleanFlushDCacheRegion(data->blist[i].buffer, data->blist[i].len);
    }
#else

#endif

    esMEMS_CleanFlushDCacheRegion(pdes, sizeof(smc_idma_des) * SDXC_MAX_DES_NUM);

    return pdes;
}

static __hdle sdxc_prepare_dma(sdc_ctrl_t *ctrller, sdc_data *data)
{
    smc_idma_des *pdes = NULL;

    __inf("prepare dma\n");
    pdes = sdxc_alloc_idma_des(data);
    if (NULL == pdes)
    {
        __wrn("alloc IDMA descriptor failed\n");
        return NULL;
    }
    
    sdxc_dma_enable(ctrller);
    sdxc_dma_reset(ctrller);
    sdxc_idma_reset(ctrller);
    sdxc_idma_on(ctrller);
    sdxc_idma_int_disable(ctrller, SDXC_IDMACTransmitInt | SDXC_IDMACReceiveInt);
    if (SDC_DATA_READ == data->dir)
    {
        sdxc_idma_int_enable(ctrller, SDXC_IDMACReceiveInt);
    }
    else
    {
        sdxc_idma_int_enable(ctrller, SDXC_IDMACTransmitInt);
    }

    // write descriptor address to register
    WRITE_REG32((__u32)esMEMS_VA2PA(pdes), SDXC_REG_DLBA);

    // write water level
    WRITE_REG32((2U << 28) | (7 << 16) | 8, SDXC_REG_FTRGL);

    return (__hdle)pdes;
}

void sdxc_request(sdc_ctrl_t *ctrller, sdc_request *request)
{
    sdc_cmd             *cmd = request->cmd;
    sdc_data            *data = request->data;
    struct sdc_bufflist *blist = NULL;
    __u32               byte_cnt = 0;
    __u32               i;
    __u32               data_in_sdram = 0;

    ctrller->req = request;
    ctrller->int_sum = 0;

    __inf("SDC %d send request, cmd %d(%x), arg %x data=%x\n", ctrller->card_no, cmd->cmd_val.opcode, *((__u32 *)&cmd->cmd_val), cmd->arg,data);
    if (data)
    {
        blist = data->blist;
        for (i = 0; i < data->blist_len; i++)
        {
            byte_cnt += blist[i].len;
            if ((__u32)esMEMS_VA2PA(blist[i].buffer) >= DRAM_pBASE)
            {
                data_in_sdram |= 1;
            }
        }

        WRITE_REG32(data->blk_size, SDXC_REG_BLKSZ);
        WRITE_REG32(byte_cnt, SDXC_REG_BCNTR);

        __inf("-> with data %d bytes, sg_len %d\n", byte_cnt, data->blist_len);
        if (data_in_sdram && ctrller->dma_use && byte_cnt > 64)
        {
            sdxc_sel_access_mode(ctrller, SDXC_ACCESS_BY_DMA);
            ctrller->todma = 0;
            ctrller->dma_hdle = sdxc_prepare_dma(ctrller, data);
            if (NULL == ctrller->dma_hdle)
            {
                __wrn("SDC %d prepare DMA failed\n", ctrller->card_no);
            }
        }
        else
        {
            sdxc_sel_access_mode(ctrller, SDXC_ACCESS_BY_AHB);
        }

    }

    if (ctrller->int_use)
    {
        sdxc_int_enable(ctrller);
        sdxc_enable_imask(ctrller, 0xffce);
    }

    // disable card detect debounce
    //sdxc_cd_debounce_off(ctrller);
    sdxc_send_cmd(ctrller, cmd);
    
    if (data && NULL == ctrller->dma_hdle)
    {
        sdxc_trans_by_ahb(ctrller, data);
        sdxc_sel_access_mode(ctrller, SDXC_ACCESS_BY_DMA);
    }
}

void sdxc_check_status(sdc_ctrl_t *ctrller, __u32 *complete, __u32 *err)
{
    __u32 raw_int;
    __u32 msk_int;
    __u32 idma_inte;
    __u32 idma_int;

    if (ctrller->int_use)
    {
        sdxc_int_disable(ctrller);
    }

    raw_int = READ_REG32(SDXC_REG_RINTR);
    msk_int = READ_REG32(SDXC_REG_MISTA);
    idma_inte = READ_REG32(SDXC_REG_IDIE);
    idma_int = READ_REG32(SDXC_REG_IDST);

    ctrller->int_sum |= raw_int;

    if ((raw_int & SDXC_IntErrBit) || (idma_int & SDXC_IDMA_ERR))
    {
        *err = raw_int & SDXC_IntErrBit;
        ctrller->wait = SDC_WAIT_NONE;
        goto out;
    }

    if (ctrller->wait == SDC_WAIT_AUTOCMD_DONE && (raw_int & SDXC_AutoCMDDone))
        *complete = SDC_WAIT_AUTOCMD_DONE;
    else if (ctrller->wait == SDC_WAIT_DATA_OVER && (raw_int & SDXC_DataOver))
        *complete = SDC_WAIT_DATA_OVER;
    else if (ctrller->wait == SDC_WAIT_CMD_DONE && (raw_int & SDXC_CmdDone) && !(ctrller->int_sum & SDXC_IntErrBit))
        *complete = SDC_WAIT_CMD_DONE;
    else if (ctrller->wait == SDC_WAIT_IDMA_DONE && (idma_int & SDXC_IDMA_OVER))
        *complete = SDC_WAIT_IDMA_DONE;

out:
    WRITE_REG32(raw_int, SDXC_REG_RINTR);
    WRITE_REG32(idma_int, SDXC_REG_IDST);

    if (ctrller->int_use)
    {
        sdxc_int_enable(ctrller);
    }
}

__s32 sdxc_request_done(sdc_ctrl_t *ctrller)
{
    sdc_request *req = ctrller->req;
    __u32       temp;
    __s32       ret = EPDK_OK;

    if (ctrller->int_use)
    {
        sdxc_int_disable(ctrller);
    }
	if(((25 == req->cmd->cmd_val.opcode) || (12 == req->cmd->cmd_val.opcode)) && (ctrller->int_sum & SDXC_RespTimeout))
	{
		ctrller->int_sum &= (~SDXC_RespTimeout);//failed but don't print log here, write function will get emmc status through cmd13
	}
    if (ctrller->int_sum & SDXC_IntErrBit)
    {
        __log("SDC %d err, cmd %d, %s%s%s%s%s%s%s%s%s%s\n",
              ctrller->card_no, req->cmd->cmd_val.opcode,
              ctrller->int_sum & SDXC_RespErr     ? " RE"     : "",
              ctrller->int_sum & SDXC_RespCRCErr  ? " RCE"    : "",
              ctrller->int_sum & SDXC_DataCRCErr  ? " DCE"    : "",
              ctrller->int_sum & SDXC_RespTimeout ? " RTO"    : "",
              ctrller->int_sum & SDXC_DataTimeout ? " DTO"    : "",
              ctrller->int_sum & SDXC_DataStarve  ? " DS"     : "",
              ctrller->int_sum & SDXC_FIFORunErr  ? " FE"     : "",
              ctrller->int_sum & SDXC_HardWLocked ? " HL"     : "",
              ctrller->int_sum & SDXC_StartBitErr ? " SBE"    : "",
              ctrller->int_sum & SDXC_EndBitErr   ? " EBE"    : ""
             );

        ret = EPDK_FAIL;
        goto out;
    }

    if (req->cmd)
    {
        req->cmd->resp[0] = READ_REG32(SDXC_REG_RESP0);
        if (req->cmd->cmd_val.long_resp)
        {
            req->cmd->resp[1] = READ_REG32(SDXC_REG_RESP1);
            req->cmd->resp[2] = READ_REG32(SDXC_REG_RESP2);
            req->cmd->resp[3] = READ_REG32(SDXC_REG_RESP3);
        }
    }

out:
    if (req->data)
    {
        if (ctrller->dma_hdle)
        {
            WRITE_REG32(0x337, SDXC_REG_IDST);
            WRITE_REG32(0, SDXC_REG_IDIE);
            sdxc_dma_disable(ctrller);
            sdxc_idma_off(ctrller);
#if ( 0==ALLOC_IDMA_BUF_ONE_TIME )
            esMEMS_Bfree((void *)ctrller->dma_hdle, sizeof(smc_idma_des) * SDXC_MAX_DES_NUM);
#endif
            ctrller->dma_hdle = NULL;
        }
        
        sdxc_fifo_reset(ctrller);
    }

    temp = READ_REG32(SDXC_REG_STAS);
    if ((temp & SDXC_DataFSMBusy) || (ctrller->int_sum & SDXC_HardWLocked))
    {
        __wrn("SDC %d data FSM busy or SDXC_HardWLocked\n", ctrller->card_no);
        sdxc_reset(ctrller);
        sdxc_program_clk(ctrller);
    }

    WRITE_REG32(0xffffffff, SDXC_REG_RINTR);

    __inf("SDC %d done, resp %x %x %x %x\n", ctrller->card_no, req->cmd->resp[0], req->cmd->resp[1], req->cmd->resp[2], req->cmd->resp[3]);

    return ret;
}

__u32 sdxc_check_card_busy(sdc_ctrl_t *ctrller)
{
    return READ_REG32(SDXC_REG_STAS) & SDXC_CardDataBusy;
}

__s32 sdxc_init(sdc_ctrl_t *ctrller)
{
    ctrller->sdc_ver = 3;
	__here__;
    // reset controller
    if (sdxc_reset(ctrller))
    {
        return EPDK_FAIL;
    }
    // config DMA/Interrupt Trigger threshold
    WRITE_REG32((BURST_SIZE<<28)|(SMC_RX_WLEVEL<<16)|SMC_TX_WLEVEL, SDXC_REG_FTRGL);

    // config timeout register
    WRITE_REG32(0xffffffff, SDXC_REG_TMOUT);

    // clear interrupt flags
    WRITE_REG32(0, SDXC_REG_IMASK);
    WRITE_REG32(0xffffffff, SDXC_REG_RINTR);
#if ALLOC_IDMA_BUF_ONE_TIME
	pidma_des_buf = (smc_idma_des *)esMEMS_Balloc(sizeof(smc_idma_des) * SDXC_MAX_DES_NUM);
    if (pidma_des_buf == NULL)
    {
    	__err("balloc smc_idma_des for sdc fail\n");
        return EPDK_FAIL;
    }
    eLIBs_memset((void *)pidma_des_buf, 0, sizeof(smc_idma_des) * SDXC_MAX_DES_NUM);
#endif
    //WRITE_REG32(0xdeb, SDXC_REG_DBGC);
    //WRITE_REG32(0xceaa0000, SDXC_REG_FUNS);
	__here__;
    return EPDK_OK;
}

__s32 sdxc_exit(sdc_ctrl_t *ctrller)
{
    // reset controller
    if (sdxc_reset(ctrller))
    {
        return EPDK_FAIL;
    }
#if ALLOC_IDMA_BUF_ONE_TIME
	if(pidma_des_buf)
	{
		esMEMS_Bfree((void*)pidma_des_buf, sizeof(smc_idma_des) * SDXC_MAX_DES_NUM );
		pidma_des_buf = NULL ;
	}
#endif
    return EPDK_OK;
}

