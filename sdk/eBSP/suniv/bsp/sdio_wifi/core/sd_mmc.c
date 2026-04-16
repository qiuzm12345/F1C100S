/*
****************************************************************************************************
*                                               MELIS
*                               the Easy Portable/Player Develop Kits
*                                           SDMMC Module
*
*                           (c) Copyright 2011-2014, All winners Co,Ld.
*                                       All Rights Reserved
*
* File    : sd_mmc.c
* By      : james.deng
* Version : 1.0.0
* Date    : 2011-11-26
* Descript: the implement of sd mmc card.
* Update  : <date>          <author>            <version>           <notes>
*           2011-11-26      james.deng          1.0.0               build the file.
****************************************************************************************************
*/

//#include <string.h>
#include "bsp_sdc_i.h"
#include "../host/host_op.h"
#include "card.h"
#include "mmc.h"
#include "sd.h"

static const unsigned int tran_exp[] =
{
    10000,      100000,     1000000,    10000000,
    0,      0,      0,      0
};

static const unsigned char tran_mant[] =
{
    0,  10, 12, 13, 15, 20, 25, 30,
    35, 40, 45, 50, 55, 60, 70, 80,
};

static const unsigned int tacc_exp[] =
{
    1,  10, 100,    1000,   10000,  100000, 1000000, 10000000,
};

static const unsigned int tacc_mant[] =
{
    0,  10, 12, 13, 15, 20, 25, 30,
    35, 40, 45, 50, 55, 60, 70, 80,
};

static __inline __u32 UNSTUFF_BITS(__u32 *resp, __u32 start, __u32 size)
{
    const int   __size = size;
    const __u32 __mask = (__size < 32 ? 1 << __size : 0) - 1;
    const int   __off = (start) / 32;
    const int   __shft = (start) & 31;
    __u32       __res;

    __res = resp[__off] >> __shft;
    if (__size + __shft > 32)
        __res |= resp[__off + 1] << ((32 - __shft) % 32);
        
    return __res & __mask;
}

static __inline void ARRAY_INVERT(const void *array, __u32 len)
{
    __u8  *buf = (__u8 *)(array);
    __u32 i;
    __u8  temp;
    
    for (i = 0; i<len >> 1; i++)
    {
        temp = buf[i];
        buf[i] = buf[len - i - 1];
        buf[len - i - 1] = temp;
    }
}

static void mmc_msdelay(__u32 n)
{
    esKRNL_TimeDly(n);
}

static __s32 sd_mmc_app_cmd(struct mmc_card *card)
{
    struct mmc_command cmd = {0};
    __s32              ret;

    cmd.opcode = MMC_APP_CMD;
	
    if (card->rca)
    {
        cmd.arg = card->rca << 16;
        cmd.flags = MMC_RSP_R1 | MMC_CMD_AC;
    }
    else
    {
        cmd.arg = 0;
        cmd.flags =  MMC_RSP_R1 | MMC_CMD_BCR;
    }
    
    ret = sd_mmc_send_request(card->card_no, &cmd, NULL);
	__msg("card->rca =%x ret=%d cmd.resp[0]=%x\n",card->rca,ret,cmd.resp[0]);
    if (ret)
        return EPDK_FAIL;

    // Check that card supported application commands
    if (!(cmd.resp[0] & R1_APP_CMD))
        return EPDK_FAIL;

    return EPDK_OK;
}

static __s32 sd_mmc_go_idle_state(struct mmc_card *card)
{
    struct mmc_command cmd = {0};
    __s32              ret;

    cmd.opcode = MMC_GO_IDLE_STATE;
    cmd.flags = MMC_RSP_NONE | MMC_CMD_BC;
    
    ret = sd_mmc_send_request(card->card_no, &cmd, NULL);
    if (ret)
        return EPDK_FAIL;

    return EPDK_OK;
}

static __s32 sd_mmc_all_send_cid(struct mmc_card *card)
{
    struct mmc_command cmd = {0};
    __s32              ret;
    
    cmd.opcode = MMC_ALL_SEND_CID;
    cmd.flags = MMC_RSP_R2 | MMC_CMD_BCR;

    ret = sd_mmc_send_request(card->card_no, &cmd, NULL);
    if (ret)
        return EPDK_FAIL;

    eLIBs_memcpy((void *)card->raw_cid, (void *)cmd.resp, sizeof(__u32) * 4);

    return EPDK_OK;
}

static __s32 sd_mmc_send_cid(struct mmc_card *card)
{
    struct mmc_command cmd = {0};
    __s32              ret;

    cmd.opcode = MMC_SEND_CID;
    cmd.flags = MMC_RSP_R2 | MMC_CMD_AC;
    cmd.arg = card->rca << 16;

    ret = sd_mmc_send_request(card->card_no, &cmd, NULL);
    if (ret)
        return EPDK_FAIL;

    eLIBs_memcpy((void *)card->raw_cid, (void *)cmd.resp, 16);

    return EPDK_OK;
}

static __s32 sd_mmc_send_csd(struct mmc_card *card)
{
    struct mmc_command cmd = {0};
    __s32              ret;
    
    cmd.opcode = MMC_SEND_CSD;
    cmd.flags = MMC_RSP_R2 | MMC_CMD_AC;
    cmd.arg = card->rca << 16;

    ret = sd_mmc_send_request(card->card_no, &cmd, NULL);
    if (ret)
        return EPDK_FAIL;

    eLIBs_memcpy((void *)card->raw_csd, (void *)cmd.resp, 16);
    
    return EPDK_OK;
}
/*static*/ __s32 sd_mmc_select_card(struct mmc_card *card, __u32 select)
{
    struct mmc_command cmd = {0};
    __s32              ret;
    
    cmd.opcode = MMC_SELECT_CARD;
    if (select)
    {
        cmd.flags = MMC_RSP_R1 | MMC_CMD_AC;
        cmd.arg = card->rca << 16;
    }
    else
    {
        cmd.flags = MMC_RSP_NONE | MMC_CMD_AC;
        cmd.arg = 0;
    }

    ret = sd_mmc_send_request(card->card_no, &cmd, NULL);
    if (ret)
        return EPDK_FAIL;
    
    __msg("CMD7resp %x %x %x %x\n", cmd.resp[0], cmd.resp[1], cmd.resp[2], cmd.resp[3]);
    return EPDK_OK;
}

__s32 sd_mmc_send_status(struct mmc_card *card, __u32 *status)
{
    struct mmc_command cmd = {0};
    __s32              ret;
    
    cmd.opcode = MMC_SEND_STATUS;
    cmd.flags = MMC_RSP_R1 | MMC_CMD_AC;
    cmd.arg = card->rca << 16;

    ret = sd_mmc_send_request(card->card_no, &cmd, NULL);
    if (ret)
        return EPDK_FAIL;

    if (status)
        *status = cmd.resp[0];

    return EPDK_OK;
}
__s32 sd_mmc_stop_transmission(struct mmc_card *card)
{
    struct mmc_command cmd = {0};
    __s32              ret;
    
    cmd.opcode = MMC_STOP_TRANSMISSION;
    cmd.flags = MMC_RSP_R1 | MMC_CMD_AC;
	cmd.arg = 0 ;
	
    ret = sd_mmc_send_request(card->card_no, &cmd, NULL);
    return EPDK_OK;
}

static __s32 sd_send_if_cond(struct mmc_card *card, __u32 ocr)
{
    struct mmc_command cmd = {0};
    static const __u8  test_pattern = 0xAA;
    __u8               result_pattern;
    __s32              ret;
    
    // To support SD 2.0 cards, we must always invoke SD_SEND_IF_COND
    // before SD_APP_OP_COND. This command will harmlessly fail for
    // SD 1.0 cards.
    cmd.opcode = SD_SEND_IF_COND;
    cmd.arg = ((ocr & 0xFF8000) != 0) << 8 | test_pattern;
    cmd.flags = MMC_RSP_R7 | MMC_CMD_BCR;

    ret = sd_mmc_send_request(card->card_no, &cmd, NULL);
    if (ret)
        return EPDK_FAIL;

    result_pattern = cmd.resp[0] & 0xFF;

    if (result_pattern != test_pattern)
        return EPDK_FAIL;

    return EPDK_OK;
}

static __s32 sd_send_app_op_cond(struct mmc_card *card, __u32 ocr, __u32 *rocr)
{
    struct mmc_command cmd = {0};
    __s32              i;
    __s32              ret = EPDK_FAIL;

    cmd.opcode = SD_APP_OP_COND;
    cmd.arg = ocr;
    cmd.flags = MMC_RSP_R3 | MMC_CMD_BCR;

    for (i = 100; i; i--)
    {
        ret = sd_mmc_app_cmd(card);	// send cmd	MMC_APP_CMD
        if (ret)
            break;

        ret = sd_mmc_send_request(card->card_no, &cmd, NULL);	// send cmd	SD_APP_OP_COND
        __msg("SD_APP_OP_COND ret=%d cmd.resp[0]=%x\n",ret,cmd.resp[0]);
        if (ret)
            break;

        // if we're just probing, do a single pass
        if (ocr == 0)
            break;

        // otherwise wait until reset completes
        if (cmd.resp[0] & MMC_CARD_BUSY)
            break;
		__here__;
        mmc_msdelay(1);
		__here__;
    }

    if (rocr)
        *rocr = cmd.resp[0];

    return ret;
}

/*static*/ __u32 mmc_sd_get_max_clock(struct mmc_card *card)
{
    __u32 max_dtr = (__u32)-1;

    if (mmc_card_highspeed(card))
    {
    	DebugPrintf("high speed mode\n");

        if (max_dtr > card->sw_caps.hs_max_dtr)
        {
        	card->sw_caps.hs_max_dtr = card->sw_caps.hs_max_dtr*2/5 ; 
            max_dtr = card->sw_caps.hs_max_dtr;
			DebugPrintf("card->sw_caps.hs_max_dtr=%d\n",card->sw_caps.hs_max_dtr);
        }

		if(0 == max_dtr)
		{
			max_dtr = card->csd.max_dtr;
		}
    }
    else if (max_dtr > card->csd.max_dtr)
    {
        max_dtr = card->csd.max_dtr;
		DebugPrintf("card->csd.max_dtr=%d\n",card->csd.max_dtr);
    }
	DebugPrintf("max_dtr=%d\n",max_dtr);
    return max_dtr;
}

__s32 sd_send_relative_addr(struct mmc_card *card)
{
    struct mmc_command cmd = {0};
    __s32              ret;
    
    eLIBs_memset(&cmd, 0, sizeof(struct mmc_command));

    cmd.opcode = SD_SEND_RELATIVE_ADDR;
    cmd.arg = 0;
    cmd.flags = MMC_RSP_R6 | MMC_CMD_BCR;

    ret = sd_mmc_send_request(card->card_no, &cmd, NULL);
    if (ret)
        return EPDK_FAIL;

    card->rca = cmd.resp[0] >> 16;
    __msg("Card %d RCA %X\n", card->card_no, card->rca);
    __msg("CMD3resp %x %x %x %x\n", cmd.resp[0], cmd.resp[1], cmd.resp[2], cmd.resp[3]);
    return EPDK_OK;
}

/*
****************************************************************************************************
*                                       sd_decode_cid
*              
* Description: Given the decoded CSD structure, decode the raw CID to our CID structure.
*              
* Arguments  : 
*              
* Return     : 
*              
* Notes      : 
*              
****************************************************************************************************
*/
void sd_decode_cid(struct mmc_card *card)
{
    __u32 *resp = card->raw_cid;

    eLIBs_memset(&card->cid, 0, sizeof(struct mmc_cid));

    // SD doesn't currently have a version field so we will
    // have to assume we can parse this.
    card->cid.manfid        = UNSTUFF_BITS(resp, 120, 8);
    card->cid.oemid         = UNSTUFF_BITS(resp, 104, 16);
    card->cid.prod_name[0]  = UNSTUFF_BITS(resp, 96, 8);
    card->cid.prod_name[1]  = UNSTUFF_BITS(resp, 88, 8);
    card->cid.prod_name[2]  = UNSTUFF_BITS(resp, 80, 8);
    card->cid.prod_name[3]  = UNSTUFF_BITS(resp, 72, 8);
    card->cid.prod_name[4]  = UNSTUFF_BITS(resp, 64, 8);
    card->cid.hwrev         = UNSTUFF_BITS(resp, 60, 4);
    card->cid.fwrev         = UNSTUFF_BITS(resp, 56, 4);
    card->cid.serial        = UNSTUFF_BITS(resp, 24, 32);
    card->cid.year          = UNSTUFF_BITS(resp, 12, 8);
    card->cid.month         = UNSTUFF_BITS(resp, 8, 4);
    
    // SD cards year offset
    card->cid.year         += 2000;

    __msg("CID(raw) %x %x %x %x\n", card->raw_cid[0], card->raw_cid[1], card->raw_cid[2], card->raw_cid[3]);
    __msg("cid->manfid    : %x\n", card->cid.manfid);
    __msg("cid->oemid     : %x\n", card->cid.oemid);
    {
        char name[8];
        eLIBs_memcpy(name, card->cid.prod_name, 5);
        name[5] = '\0';
        __msg("cid->prod_name : %s\n", name);
    }
    
    __msg("cid->hwrev     : %x\n", card->cid.hwrev);
    __msg("cid->fwrev     : %x\n", card->cid.fwrev);
    __msg("cid->serial    : %x\n", card->cid.serial);
    __msg("cid->year      : %x(%d)\n", card->cid.year, card->cid.year);
    __msg("cid->month     : %x(%d)\n", card->cid.month, card->cid.month);
}

/*
****************************************************************************************************
*                                       sd_decode_csd
*              
* Description: Given a 128-bit response, decode to our card CSD structure.
*              
* Arguments  : 
*              
* Return     : 
*              
* Notes      : 
*              
****************************************************************************************************
*/
static __s32 sd_decode_csd(struct mmc_card *card)
{
    struct mmc_csd *csd = &card->csd;
    __u32 e, m, csd_struct;
    __u32 *resp = card->raw_csd;

    csd_struct = UNSTUFF_BITS(resp, 126, 2);

    csd->structure = csd_struct;
    switch (csd_struct)
    {
        case 0:
            __msg("CSD V0\n");
            m               = UNSTUFF_BITS(resp, 115, 4);
            e               = UNSTUFF_BITS(resp, 112, 3);
            csd->tacc_ns    = (tacc_exp[e] * tacc_mant[m] + 9) / 10;
            csd->tacc_clks  = UNSTUFF_BITS(resp, 104, 8) * 100;

            m               = UNSTUFF_BITS(resp, 99, 4);
            e               = UNSTUFF_BITS(resp, 96, 3);
            csd->max_dtr    = tran_exp[e] * tran_mant[m];
            csd->cmdclass   = UNSTUFF_BITS(resp, 84, 12);

            e               = UNSTUFF_BITS(resp, 47, 3);
            m               = UNSTUFF_BITS(resp, 62, 12);
            csd->read_blkbits   = UNSTUFF_BITS(resp, 80, 4);
            csd->capacity   = (((1 + m) << (e + 2)) * (1 << csd->read_blkbits)) >> 9;
            csd->read_partial   = UNSTUFF_BITS(resp, 79, 1);
            csd->write_misalign = UNSTUFF_BITS(resp, 78, 1);
            csd->read_misalign  = UNSTUFF_BITS(resp, 77, 1);
            csd->r2w_factor     = UNSTUFF_BITS(resp, 26, 3);
            csd->write_blkbits  = UNSTUFF_BITS(resp, 22, 4);
            csd->write_partial  = UNSTUFF_BITS(resp, 21, 1);

            if (UNSTUFF_BITS(resp, 46, 1))
            {
                csd->erase_size = 1;
            }
            else if (csd->write_blkbits >= 9)
            {
                csd->erase_size = UNSTUFF_BITS(resp, 39, 7) + 1;
                csd->erase_size <<= csd->write_blkbits - 9;
            }
            break;
        case 1:
            __msg("CSD V1\n");
            
            // This is a block-addressed SDHC card. Most
            // interesting fields are unused and have fixed
            // values. To avoid getting tripped by buggy cards,
            // we assume those fixed values ourselves.
            mmc_card_set_blockaddr(card);
            
            // Unused
            csd->tacc_ns     = 0;
            
            // Unused
            csd->tacc_clks   = 0;

            m               = UNSTUFF_BITS(resp, 99, 4);
            e               = UNSTUFF_BITS(resp, 96, 3);
            csd->max_dtr    = tran_exp[e] * tran_mant[m];
            csd->cmdclass   = UNSTUFF_BITS(resp, 84, 12);

            m               = UNSTUFF_BITS(resp, 48, 22);
            csd->capacity   = (1 + m) << 10;

            csd->read_blkbits   = 9;
            csd->read_partial   = 0;
            csd->write_misalign = 0;
            csd->read_misalign  = 0;
            
            // Unused
            csd->r2w_factor     = 4;
            csd->write_blkbits  = 9;
            csd->write_partial  = 0;
            csd->erase_size     = 1;
            break;
        default:
            __msg("SD: unrecognised CSD structure version %d\n", csd_struct);
            return EPDK_FAIL;
    }

    card->erase_size = csd->erase_size;

    __msg("CSD(raw): %x %x %x %x\n", card->raw_csd[0], card->raw_csd[1], card->raw_csd[2], card->raw_csd[3]);

    __msg("csd->structure     : %x\n", csd->structure);
    __msg("csd->mmca_vsn      : %x\n", csd->mmca_vsn);
    __msg("csd->cmdclass      : %x\n", csd->cmdclass);
    __msg("csd->tacc_clks     : %x\n", csd->tacc_clks);
    __msg("csd->tacc_ns       : %x\n", csd->tacc_ns);
    __msg("csd->r2w_factor    : %x\n", csd->r2w_factor);
    __msg("csd->max_dtr       : %d\n", csd->max_dtr);
    
    // In sectors
    __msg("csd->erase_size    : %x\n", csd->erase_size);
    __msg("csd->read_blkbits  : %x\n", csd->read_blkbits);
    __msg("csd->write_blkbits : %x\n", csd->write_blkbits);
    __msg("csd->capacity      : %08x\n", csd->capacity << 9);
    __msg("csd->read_partial  : %x\n", csd->read_partial);
    __msg("csd->read_misalign : %x\n", csd->read_misalign);
    __msg("csd->write_partial : %x\n", csd->write_partial);
    __msg("csd->write_misalign: %x\n", csd->write_misalign);

    return EPDK_OK;
}

static __s32 sd_mmc_get_csd(struct mmc_card *card)
{
    __s32 ret;

    ret = sd_mmc_send_csd(card);
    if (ret)
        return EPDK_FAIL;

    return EPDK_OK;
}

/*
****************************************************************************************************
*                                       sd_decode_scr
*              
* Description: Given a 64-bit response, decode to our card SCR structure.
*              
* Arguments  : 
*              
* Return     : 
*              
* Notes      : 
*              
****************************************************************************************************
*/
static int sd_decode_scr(struct mmc_card *card)
{
    struct sd_scr *scr = &card->scr;
    __u32         scr_struct;
    __u32         resp[2];

    // scr 由读取数据得来，高byte在低字节，低byte在高字节
    // |高地址                                                                低地址   |
    // |            bit63 ~ bit32              |              bit31 ~ bit0             |
    // |            raw_scr[1]                 |              raw_scr[0]               |
    // |   scr[0]  scr[1]  scr[2]   scr[3]     |    scr[4]  scr[5]  scr[6]   scr[7]    |
    // |   [7:0]   [15:8]  [23:16]  [31:24]    |    [39:32] [47:40] [23:48]  [63:56]   |
    eLIBs_memcpy((void *)resp, (void *)card->raw_scr, 8);
    ARRAY_INVERT(resp, 8);
    
    // scr bit[63:60]
    scr_struct = UNSTUFF_BITS(resp, 60, 4);
    if (scr_struct != 0)
    {
        __msg("SD: unrecognised SCR structure version %d\n", scr_struct);
        return EPDK_FAIL;
    }

    scr->sda_vsn = UNSTUFF_BITS(resp, 56, 4);
    scr->bus_widths = UNSTUFF_BITS(resp, 48, 4);

    if (UNSTUFF_BITS(resp, 55, 1))
        card->erased_byte = 0xFF;
    else
        card->erased_byte = 0x0;

    __msg("SCR(raw)       : %x %x\n", card->raw_scr[0], card->raw_scr[1]);
    __msg("scr->sda_vsn   : %x\n", scr->sda_vsn);
    __msg("scr->bus_widths: %x\n", scr->bus_widths);

    return EPDK_OK;
}

static __s32 sd_send_app_scr(struct mmc_card *card)
{
    struct mmc_command  cmd = {0};
    struct mmc_data     data = {0};
    struct sdc_bufflist blist = {0};
    __s32               ret;
    
    // NOTE: caller guarantees scr is heap-allocated
    ret = sd_mmc_app_cmd(card);
    if (ret)
        return ret;

    cmd.opcode = SD_APP_SEND_SCR;
    cmd.arg = 0;
    cmd.flags = MMC_RSP_R1 | MMC_CMD_ADTC;

    data.blksz = 8;
    data.blocks = 1;
    data.flags = MMC_DATA_READ;
    data.blist = &blist;
    data.blist_len = 1;
    blist.buffer = (void *)card->raw_scr;
    blist.len = 8;

    ret = sd_mmc_send_request(card->card_no, &cmd, &data);
    if (ret)
        return EPDK_FAIL;

    return EPDK_OK;
}

__s32 sd_app_sd_status(struct mmc_card *card, void *ssr)
{
    struct mmc_command  cmd = {0};
    struct mmc_data     data = {0};
    struct sdc_bufflist blist = {0};
    __s32               ret;

    ret = sd_mmc_app_cmd(card);
    if (ret)
        return EPDK_FAIL;

    cmd.opcode = SD_APP_SD_STATUS;
    cmd.arg = 0;
    cmd.flags = MMC_RSP_R1 | MMC_CMD_ADTC;

    data.blksz = 64;
    data.blocks = 1;
    data.flags = MMC_DATA_READ;
    data.blist = &blist;
    data.blist_len = 1;
    blist.len = 64;
    blist.buffer = ssr;

    ret = sd_mmc_send_request(card->card_no, &cmd, &data);
    if (ret)
        return EPDK_FAIL;

    return EPDK_OK;
}

/*
****************************************************************************************************
*                                       sd_read_ssr
*              
* Description: Fetch and process SD Status register.
*              
* Arguments  : 
*              
* Return     : 
*              
* Notes      : 
*              
****************************************************************************************************
*/
static __s32 sd_read_ssr(struct mmc_card *card)
{
    __u32 au, es, et, eo;
    __s32 ret;
    __u8  ssr[64];
    __u32 *resp;

    if (!(card->csd.cmdclass & CCC_APP_SPEC))
    {
        __msg("SD: card lacks mandatory SD Status function\n");
        return EPDK_OK;
    }

    ret = sd_app_sd_status(card, ssr);
    if (ret)
    {
        __wrn("SD: problem reading SD Status register\n");
        return EPDK_FAIL;
    }

    // only use high 128bit data of ssr
    resp = (__u32 *)&ssr[48];
    ARRAY_INVERT(resp, 16);
    
    // UNSTUFF_BITS only works with four u32s so we have to offset the
    // bitfield positions accordingly.
    au = UNSTUFF_BITS(resp, 428 - 384, 4);
    if (au > 0 || au <= 9)
    {
        card->ssr.au = 1 << (au + 4);
        es = UNSTUFF_BITS(resp, 408 - 384, 16);
        et = UNSTUFF_BITS(resp, 402 - 384, 6);
        eo = UNSTUFF_BITS(resp, 400 - 384, 2);
        if (es && et)
        {
            card->ssr.erase_timeout = (et * 1000) / es;
            card->ssr.erase_offset = eo * 1000;
        }
    }
    else
    {
        __msg("SD: SD Status: invalid allocation unit size\n");
    }

    return EPDK_OK;
}

__s32 sd_switch(struct mmc_card *card, __s32 mode, __s32 group, __u8 value, __u8 *resp)
{
    struct mmc_command  cmd = {0};
    struct mmc_data     data = {0};
    struct sdc_bufflist blist = {0};
    __s32               ret;

    mode = !!mode;
    value &= 0xF;

    cmd.opcode  = SD_SWITCH;
    cmd.arg     = mode << 31 | 0x00FFFFFF;
    cmd.arg     &= ~(0xF << (group * 4));
    cmd.arg     |= value << (group * 4);
    cmd.flags   = MMC_RSP_R1 | MMC_CMD_ADTC;

    data.blksz  = 64;
    data.blocks = 1;
    data.flags  = MMC_DATA_READ;
    data.blist  = &blist;
    data.blist_len = 1;
    blist.len   = 64;
    blist.buffer   = (void *)resp;

    ret = sd_mmc_send_request(card->card_no, &cmd, &data);
    if (ret)
        return EPDK_FAIL;

    return EPDK_OK;
}

/*
****************************************************************************************************
*                                       sd_switch_speed_mode
*              
* Description: Test if the card supports high-speed mode and, if so, switch to it.
*              
* Arguments  : 
*              
* Return     : 
*              
* Notes      : 
*              
****************************************************************************************************
*/
static __s32 sd_switch_speed_mode(struct mmc_card *card, __u32 mode)
{
    __s32 ret;
    __u8  status[64] = {0};

    if (card->scr.sda_vsn < SCR_SPEC_VER_1)
    {
        __msg("SD: SPEC. version doesn't support to switch speed\n");
        return EPDK_FAIL;
    }
    if (!(card->csd.cmdclass & CCC_SWITCH))
    {
        __msg("SD: CMD class doesn't support to switch speed\n");
        return EPDK_FAIL;
    }
    
    ret = sd_switch(card, SD_SWITCH_CHECK, SD_SWITCH_GRP_ACCESS, mode, status);
    if (ret)
    {
        // If the host or the card can't do the switch, fail more gracefully.
        __msg("SD: problem reading switch capabilities, performance might suffer\n");
        return EPDK_OK;
    }

    if (status[13] & 0x02)
        card->sw_caps.hs_max_dtr = 52000000;

    ret = sd_switch(card, SD_SWITCH_SET, SD_SWITCH_GRP_ACCESS, mode, status);
    if ((status[16] & 0xF) != 1)
    {
        __wrn("SD: problem switching card into high-speed mode\n");
        return EPDK_FAIL;
    }
    else
    {
        mmc_card_set_highspeed(card);
        return EPDK_OK;
    }
}

static __s32 sd_app_set_buswidth(struct mmc_card *card, __u32 width)
{
    struct mmc_command cmd = {0};
    __s32              ret;
    
    ret = sd_mmc_app_cmd(card);
    if (ret)
        return EPDK_FAIL;

    cmd.opcode = SD_APP_SET_BUS_WIDTH;
    cmd.flags = MMC_RSP_R1 | MMC_CMD_AC;

    switch (width)
    {
        case 1:
            cmd.arg = SD_BUS_WIDTH_1;
            break;
        case 4:
            cmd.arg = SD_BUS_WIDTH_4;
            break;
        default:
            __wrn("wrong sd bus width\n");
            return EPDK_FAIL;
    }

    ret = sd_mmc_send_request(card->card_no, &cmd, NULL);
    if (ret)
        return EPDK_FAIL;

    return EPDK_OK;
}

/*
****************************************************************************************************
*                                       mmc_decode_cid
*              
* Description: Given the decoded CSD structure, decode the raw CID to our CID structure.
*              
* Arguments  : 
*              
* Return     : 
*              
* Notes      : 
*              
****************************************************************************************************
*/
static __s32 mmc_decode_cid(struct mmc_card *card)
{
    __u32 *resp = card->raw_cid;

    // The selection of the format here is based upon published
    // specs from sandisk and from what people have reported.
    switch (card->csd.mmca_vsn)
    {
        case 0: /* MMC v1.0 - v1.2 */
        case 1: /* MMC v1.4 */
            card->cid.manfid        = UNSTUFF_BITS(resp, 104, 24);
            card->cid.prod_name[0]  = UNSTUFF_BITS(resp, 96, 8);
            card->cid.prod_name[1]  = UNSTUFF_BITS(resp, 88, 8);
            card->cid.prod_name[2]  = UNSTUFF_BITS(resp, 80, 8);
            card->cid.prod_name[3]  = UNSTUFF_BITS(resp, 72, 8);
            card->cid.prod_name[4]  = UNSTUFF_BITS(resp, 64, 8);
            card->cid.prod_name[5]  = UNSTUFF_BITS(resp, 56, 8);
            card->cid.prod_name[6]  = UNSTUFF_BITS(resp, 48, 8);
            card->cid.hwrev         = UNSTUFF_BITS(resp, 44, 4);
            card->cid.fwrev         = UNSTUFF_BITS(resp, 40, 4);
            card->cid.serial        = UNSTUFF_BITS(resp, 16, 24);
            card->cid.month         = UNSTUFF_BITS(resp, 12, 4);
            card->cid.year          = UNSTUFF_BITS(resp, 8, 4) + 1997;
            break;

        case 2: /* MMC v2.0 - v2.2 */
        case 3: /* MMC v3.1 - v3.3 */
        case 4: /* MMC v4 */
            card->cid.manfid        = UNSTUFF_BITS(resp, 120, 8);
            card->cid.oemid         = UNSTUFF_BITS(resp, 104, 16);
            card->cid.prod_name[0]  = UNSTUFF_BITS(resp, 96, 8);
            card->cid.prod_name[1]  = UNSTUFF_BITS(resp, 88, 8);
            card->cid.prod_name[2]  = UNSTUFF_BITS(resp, 80, 8);
            card->cid.prod_name[3]  = UNSTUFF_BITS(resp, 72, 8);
            card->cid.prod_name[4]  = UNSTUFF_BITS(resp, 64, 8);
            card->cid.prod_name[5]  = UNSTUFF_BITS(resp, 56, 8);
			card->cid.prv			= UNSTUFF_BITS(resp, 48, 8);
            card->cid.serial        = UNSTUFF_BITS(resp, 16, 32);
            card->cid.month         = UNSTUFF_BITS(resp, 12, 4);
            card->cid.year          = UNSTUFF_BITS(resp, 8, 4) + 1997;
            break;

        default:
            __wrn("MMC: card has unknown MMCA version %d\n", card->csd.mmca_vsn);
            return EPDK_FAIL;
    }

    __msg("CID(raw) %x %x %x %x\n", card->raw_cid[0], card->raw_cid[1], card->raw_cid[2], card->raw_cid[3]);
    __msg("cid->manfid    : %x\n", card->cid.manfid);
    __msg("cid->oemid     : %x\n", card->cid.oemid);
    {
        char name[8];
        eLIBs_memcpy(name, card->cid.prod_name, 5);
        name[5] = '\0';
        __msg("cid->prod_name : %s\n", name);
    }
    __msg("cid->hwrev     : %x\n", card->cid.hwrev);
    __msg("cid->fwrev     : %x\n", card->cid.fwrev);
    __msg("cid->serial    : %x\n", card->cid.serial);
    __msg("cid->year      : %x(%d)\n", card->cid.year, card->cid.year);
    __msg("cid->month     : %x(%d)\n", card->cid.month, card->cid.month);
    
    return EPDK_OK;
}

/*
****************************************************************************************************
*                                       mmc_decode_csd
*              
* Description: Given a 128-bit response, decode to our card CSD structure.
*              
* Arguments  : 
*              
* Return     : 
*              
* Notes      : 
*              
****************************************************************************************************
*/
static int mmc_decode_csd(struct mmc_card *card)
{
    struct mmc_csd *csd = &card->csd;
    unsigned int e, m, a, b;
    __u32 *resp = card->raw_csd;

    __msg("CSD(raw): %x %x %x %x\n", card->raw_csd[0], card->raw_csd[1], card->raw_csd[2], card->raw_csd[3]);
    
    // We only understand CSD structure v1.1 and v1.2.
    // v1.2 has extra information in bits 15, 11 and 10.
    // We also support eMMC v4.4 & v4.41.
    csd->structure = UNSTUFF_BITS(resp, 126, 2);
    if (csd->structure == 0)
    {
        __wrn("MMC: unrecognised CSD structure version %d\n", csd->structure);
        return EPDK_FAIL;
    }

    csd->mmca_vsn   = UNSTUFF_BITS(resp, 122, 4);
    m               = UNSTUFF_BITS(resp, 115, 4);
    e               = UNSTUFF_BITS(resp, 112, 3);
    csd->tacc_ns    = (tacc_exp[e] * tacc_mant[m] + 9) / 10;
    csd->tacc_clks  = UNSTUFF_BITS(resp, 104, 8) * 100;

    m               = UNSTUFF_BITS(resp, 99, 4);
    e               = UNSTUFF_BITS(resp, 96, 3);
    csd->max_dtr    = tran_exp[e] * tran_mant[m];
    csd->cmdclass   = UNSTUFF_BITS(resp, 84, 12);

    e               = UNSTUFF_BITS(resp, 47, 3);
    m               = UNSTUFF_BITS(resp, 62, 12);
    csd->capacity   = (1 + m) << (e + 2);

    csd->read_blkbits   = UNSTUFF_BITS(resp, 80, 4);
    csd->read_partial   = UNSTUFF_BITS(resp, 79, 1);
    csd->write_misalign = UNSTUFF_BITS(resp, 78, 1);
    csd->read_misalign  = UNSTUFF_BITS(resp, 77, 1);
    csd->r2w_factor     = UNSTUFF_BITS(resp, 26, 3);
    csd->write_blkbits  = UNSTUFF_BITS(resp, 22, 4);
    csd->write_partial  = UNSTUFF_BITS(resp, 21, 1);

    if (csd->write_blkbits >= 9)
    {
        a = UNSTUFF_BITS(resp, 42, 5);
        b = UNSTUFF_BITS(resp, 37, 5);
        csd->erase_size = (a + 1) * (b + 1);
        csd->erase_size <<= csd->write_blkbits - 9;
    }

    __msg("csd->structure     : %x\n", csd->structure);
    __msg("csd->mmca_vsn      : %x\n", csd->mmca_vsn);
    __msg("csd->cmdclass      : %x\n", csd->cmdclass);
    __msg("csd->tacc_clks     : %x\n", csd->tacc_clks);
    __msg("csd->tacc_ns       : %x\n", csd->tacc_ns);
    __msg("csd->r2w_factor    : %x\n", csd->r2w_factor);
    __msg("csd->max_dtr       : %d\n", csd->max_dtr);
    __msg("csd->erase_size    : %x\n", csd->erase_size);  /* In sectors */
    __msg("csd->read_blkbits  : %x\n", csd->read_blkbits);
    __msg("csd->write_blkbits : %x\n", csd->write_blkbits);
    __msg("csd->capacity      : %d\n", csd->capacity << 9);
    __msg("csd->read_partial  : %x\n", csd->read_partial);
    __msg("csd->read_misalign : %x\n", csd->read_misalign);
    __msg("csd->write_partial : %x\n", csd->write_partial);
    __msg("csd->write_misalign: %x\n", csd->write_misalign);

    return EPDK_OK;
}

static __s32 mmc_send_op_cond(struct mmc_card *card, __u32 ocr, __u32 *rocr)
{
    struct mmc_command cmd  = {0};
    __s32              i;
    __s32              ret;

    cmd.opcode = MMC_SEND_OP_COND;
    cmd.arg = ocr;
    cmd.flags = MMC_RSP_R3 | MMC_CMD_BCR;

    for (i = 100; i; i--)
    {
        ret = sd_mmc_send_request(card->card_no, &cmd, NULL);
        if (ret)
            return EPDK_FAIL;

        if (ocr == 0)
            break;

        if (cmd.resp[0] & MMC_CARD_BUSY)
            break;

        mmc_msdelay(1);
    }

    if (rocr)
        *rocr = cmd.resp[0];

    return EPDK_OK;
}

static __s32 mmc_send_relative_addr(struct mmc_card *card)
{
    struct mmc_command cmd = {0};
    __s32              ret;

    cmd.opcode = MMC_SET_RELATIVE_ADDR;
    cmd.arg = card->rca << 16;
    cmd.flags = MMC_RSP_R1 | MMC_CMD_AC;

    ret = sd_mmc_send_request(card->card_no, &cmd, NULL);
    if (ret)
        return EPDK_FAIL;

    return EPDK_OK;
}

static __s32 mmc_send_ext_csd(struct mmc_card *card, __u8 *ext_csd)
{
    struct mmc_command  cmd = {0};
    struct mmc_data     data = {0};
    struct sdc_bufflist blist = {0};
    __s32               ret;

    cmd.opcode  = MMC_SEND_EXT_CSD;
    cmd.arg     = 0;
    cmd.flags   = MMC_RSP_R1 | MMC_CMD_ADTC;

    data.blksz  = 512;
    data.blocks = 1;
    data.flags  = MMC_DATA_READ;
    data.blist  = &blist;
    data.blist_len = 1;
    blist.len   = 512;
    blist.buffer   = (void *)ext_csd;

    ret = sd_mmc_send_request(card->card_no, &cmd, &data);
    if (ret)
        return EPDK_FAIL;

    return EPDK_OK;
}

static __s32 mmc_switch(struct mmc_card *card, __u8 set, __u8 index, __u8 value)
{
    struct mmc_command cmd = {0};
    __s32              ret;

    cmd.opcode  = MMC_SWITCH;
    cmd.arg     = (MMC_SWITCH_MODE_WRITE_BYTE << 24) |
                  (index << 16) |
                  (value << 8) |
                  set;
    cmd.flags = MMC_RSP_R1B | MMC_CMD_AC;

    ret = sd_mmc_send_request(card->card_no, &cmd, NULL);
    if (ret)
        return EPDK_FAIL;

    return EPDK_OK;
}

static __s32 mmc_set_buswidth_ddr(struct mmc_card *card, __u32 width, __u32 ddr)
{
    __u8  set_val;
    __s32 ret;

    if (card->csd.mmca_vsn < CSD_SPEC_VER_4)
    {
        __wrn("MMC card doesn't support to switch width\n");
        return EPDK_FAIL;
    }

    switch (width)
    {
        case 1:
            set_val = EXT_CSD_BUS_WIDTH_1;
            break;
        case 4:
            set_val = ddr ? EXT_CSD_DDR_BUS_WIDTH_4 : EXT_CSD_BUS_WIDTH_4;
            break;
        case 8:
            set_val = ddr ? EXT_CSD_DDR_BUS_WIDTH_8 : EXT_CSD_BUS_WIDTH_8;
            break;
        default:
            set_val = EXT_CSD_BUS_WIDTH_1;
    }

    ret = mmc_switch(card, EXT_CSD_CMD_SET_NORMAL, EXT_CSD_BUS_WIDTH, set_val);
    if (ret)
    {
        __wrn("MMC card switch failed, found Old-MMC Card with 1 bit data only\n");
        return EPDK_FAIL;
    }

    return EPDK_OK;
}

static __s32 mmc_sw_speed_mode(struct mmc_card *card, __u32 mode)
{
    __s32 ret;

    if (card->csd.mmca_vsn < CSD_SPEC_VER_4)
    {
        __wrn("MMC card doesn't support to switch to high speed mode\n");
        return EPDK_FAIL;
    }

    ret = mmc_switch(card, EXT_CSD_CMD_SET_NORMAL, EXT_CSD_HS_TIMING, 1);
    if (ret)
    {
        __msg("MMC card failed to switch to high speed mode\n");
        return EPDK_FAIL;
    }

    __msg("MMC card is switched to high speed\n");
    card->spd_mode = SD_SWITCH_ACCESS_HS_SDR25;
    card->sw_caps.hs_max_dtr = card->ext_csd.hs_max_dtr;

    return EPDK_OK;
}

static __s32 mmc_read_ext_csd(struct mmc_card *card)
{
    __s32 ret;
    __u8 ext_csd[512] = {0};

    if (card->csd.mmca_vsn < CSD_SPEC_VER_4)
    {
        __wrn("MMC doesn't support EXT_CSD register\n");
        return EPDK_FAIL;
    }

    ret = mmc_send_ext_csd(card, ext_csd);
    if (ret)
    {
        __wrn("MMC get EXT_CSD failed\n");
        return EPDK_FAIL;
    }

    if (card->csd.structure == CSD_STRUCT_EXT_CSD)
    {
        __u32 ext_csd_struct = ext_csd[EXT_CSD_STRUCTURE];
        if (ext_csd_struct > 2)
        {
            __wrn("MMC with unrecognised EXT_CSD structure version %d\n", ext_csd_struct);
            return EPDK_FAIL;
        }
    }

    card->ext_csd.rev = ext_csd[EXT_CSD_REV];
    if (card->ext_csd.rev > 5)
    {
        __wrn("MMC with unrecognised EXT_CSD revision %d\n", card->ext_csd.rev);
        return EPDK_FAIL;
    }

    if (card->ext_csd.rev >= 2)
    {
        card->ext_csd.sectors = ext_csd[EXT_CSD_SEC_CNT + 0] << 0 |
                                ext_csd[EXT_CSD_SEC_CNT + 1] << 8 |
                                ext_csd[EXT_CSD_SEC_CNT + 2] << 16 |
                                ext_csd[EXT_CSD_SEC_CNT + 3] << 24;

        // Cards with density > 2GiB are sector addressed
        if (card->ext_csd.sectors > (2U * 1024 * 1024 * 1024) / 512)
        {
            mmc_card_set_blockaddr(card);
        }
    }

    switch (ext_csd[EXT_CSD_CARD_TYPE] & EXT_CSD_CARD_TYPE_MASK)
    {
        case EXT_CSD_CARD_TYPE_DDR_52 | EXT_CSD_CARD_TYPE_52 |
                EXT_CSD_CARD_TYPE_26:
            card->ext_csd.hs_max_dtr = 52000000;
            card->ext_csd.card_type = EXT_CSD_CARD_TYPE_DDR_52;
            break;
        case EXT_CSD_CARD_TYPE_DDR_1_2V | EXT_CSD_CARD_TYPE_52 |
                EXT_CSD_CARD_TYPE_26:
            card->ext_csd.hs_max_dtr = 52000000;
            card->ext_csd.card_type = EXT_CSD_CARD_TYPE_DDR_1_2V;
            break;
        case EXT_CSD_CARD_TYPE_DDR_1_8V | EXT_CSD_CARD_TYPE_52 |
                EXT_CSD_CARD_TYPE_26:
            card->ext_csd.hs_max_dtr = 52000000;
            card->ext_csd.card_type = EXT_CSD_CARD_TYPE_DDR_1_8V;
            break;
        case EXT_CSD_CARD_TYPE_52 | EXT_CSD_CARD_TYPE_26:
            card->ext_csd.hs_max_dtr = 52000000;
            break;
        case EXT_CSD_CARD_TYPE_26:
            card->ext_csd.hs_max_dtr = 26000000;
            break;
        default:
            // MMC v4 spec says this cannot happen
            __wrn("MMC card is mmc v4 but doesn't support any high-speed modes.\n");
    }

    if (card->ext_csd.rev >= 3)
    {
        __u8 sa_shift = ext_csd[EXT_CSD_S_A_TIMEOUT];

        // Sleep / awake timeout in 100ns units
        if (sa_shift > 0 && sa_shift <= 0x17)
            card->ext_csd.sa_timeout = 1 << ext_csd[EXT_CSD_S_A_TIMEOUT];
        
        card->ext_csd.erase_group_def = ext_csd[EXT_CSD_ERASE_GROUP_DEF];
        card->ext_csd.hc_erase_timeout = 300 * ext_csd[EXT_CSD_ERASE_TIMEOUT_MULT];
        card->ext_csd.hc_erase_size = ext_csd[EXT_CSD_HC_ERASE_GRP_SIZE] << 10;
    }

    if (card->ext_csd.rev >= 4)
    {
        card->ext_csd.sec_trim_mult = ext_csd[EXT_CSD_SEC_TRIM_MULT];
        card->ext_csd.sec_erase_mult = ext_csd[EXT_CSD_SEC_ERASE_MULT];
        card->ext_csd.sec_feature_support = ext_csd[EXT_CSD_SEC_FEATURE_SUPPORT];
        card->ext_csd.trim_timeout = 300 * ext_csd[EXT_CSD_TRIM_MULT];
    }

    if (ext_csd[EXT_CSD_ERASED_MEM_CONT])
        card->erased_byte = 0xFF;
    else
        card->erased_byte = 0x0;

    {
        __u32 i;

        __msg("MMC EXT_CSD(raw):\n");
        for (i = 0; i < 64; i += 4)
        {
            __msg("%x : %x %x %x %x\n", i, ((__u32 *)ext_csd)[i], ((__u32 *)ext_csd)[i + 1], ((__u32 *)ext_csd)[i + 2], ((__u32 *)ext_csd)[i + 3]);
        }

        __msg("ecsd->rev                  = %x\n", card->ext_csd.rev);
        __msg("ecsd->erase_group_def      = %x\n", card->ext_csd.erase_group_def);
        __msg("ecsd->sec_feature_support  = %x\n", card->ext_csd.sec_feature_support);
        __msg("ecsd->sa_timeout           = %x\n", card->ext_csd.sa_timeout);
        __msg("ecsd->hs_max_dtr           = %d\n", card->ext_csd.hs_max_dtr);
        __msg("ecsd->sectors              = %d\n", card->ext_csd.sectors);
        __msg("ecsd->card_type            = %x\n", card->ext_csd.card_type);
        __msg("ecsd->hc_erase_size        = %d\n", card->ext_csd.hc_erase_size);
        __msg("ecsd->hc_erase_timeout     = %dms\n", card->ext_csd.hc_erase_timeout);
        __msg("ecsd->sec_trim_mult        = %d\n", card->ext_csd.sec_trim_mult);
        __msg("ecsd->sec_erase_mult       = %d\n", card->ext_csd.sec_erase_mult);
        __msg("ecsd->trim_timeout         = %dms\n", card->ext_csd.trim_timeout);
    }

    return EPDK_OK;
}

__s32 sd_card_init(struct mmc_card *card)
{
    __u32 ocr = MMC_VDD_31_32 | MMC_VDD_32_33 | MMC_VDD_33_34 | MMC_VDD_34_35;
    __s32 ret;

	__here__;
    // reset card, CMD0
    sd_mmc_go_idle_state(card);
	__here__;
    // If SD_SEND_IF_COND indicates an SD 2.0 compliant card and we should set bit 30
    // of the ocr to indicate that we can handle block-addressed SDHC cards.
    ret = sd_send_if_cond(card, ocr);
    if (EPDK_OK == ret)
        ocr |= 1U << 30;
	__here__;

    // set operation condition, ACMD41
    ret = sd_send_app_op_cond(card, ocr, NULL);
    if (ret)
    {
    	__wrn("sd_send_app_op_cond failed\n");
        return ret;
    }
    card->type = MMC_TYPE_SD;
	__here__;
    // 如果支持1v8电压切换，在此切换，CMD11
    // ...

    // all send cid, CMD2
    ret = sd_mmc_all_send_cid(card);
    if (ret)
    {
        __wrn("SD all send cid(CMD2) falied\n");
        return ret;
    }
	__here__;
    // pulic RCA, CMD3
    ret = sd_send_relative_addr(card);
    if (ret)
    {
        __wrn("SD public RCA failed\n");
        return ret;
    }
	__here__;
    // get cid, CMD10
    ret = sd_mmc_send_cid(card);
    if (ret)
    {
        __wrn("SD get cid failed\n");
        return ret;
    }
	__here__;
    // get csd, CMD9
    ret = sd_mmc_get_csd(card);
    if (ret)
    {
        __wrn("SD get csd failed\n");
        return ret;
    }
	__here__;
    ret = sd_decode_csd(card);
    if (ret)
        return ret;
    sd_decode_cid(card);
	__here__;
    ret = sd_mmc_select_card(card, 1);
    if (ret)
    {
        __wrn("SD select card failed\n");
        return ret;
    }
	__here__;
    ret = sd_send_app_scr(card);
    if (ret)
    {
        __wrn("SD get SCR failed\n");
        return ret;
    }
    sd_decode_scr(card);
	__here__;
    ret = sd_read_ssr(card);
    if (ret)
    {
        __wrn("SD read SSR failed\n");
        return ret;
    }
	__here__;
    ret = sd_switch_speed_mode(card, SD_SWITCH_ACCESS_HS_SDR25);
    if (ret)
    {
        __msg("SD switch high speed failed\n");
        ret = EPDK_OK;
    }
	__here__;
    // Set bus speed
    sdc_set_clock(card, mmc_sd_get_max_clock(card));
	__here__;
    // Switch to wider bus (if supported)
    if (sdc_support_4bit(card->card_no) && (card->scr.bus_widths & SD_SCR_BUS_WIDTH_4))
    {
        ret = sd_app_set_buswidth(card, 4);
        if (ret)
            return ret;

        sdc_set_bus_width(card, 4);
    }
	__here__;
    return ret;
}

__s32 mmc_card_init(struct mmc_card *card)
{
    __u32 ocr = MMC_VDD_31_32 | MMC_VDD_32_33 | MMC_VDD_33_34 | MMC_VDD_34_35;
    __u32 ddr = 0;
    __s32 ret;

    // reset card, CMD0
    sd_mmc_go_idle_state(card);

    ret = mmc_send_op_cond(card, ocr | (1 << 30), NULL);
    if (ret)
    {
        __wrn("MMC get operation condition failed\n");
        return ret;
    }

    // all send cid, CMD2
    ret = sd_mmc_all_send_cid(card);
    if (ret)
    {
        __wrn("MMC all send cid(CMD2) falied\n");
        return ret;
    }

    // pulic RCA, CMD3
    card->rca = 0x1234;
    ret = mmc_send_relative_addr(card);
    if (ret)
    {
        __wrn("MMC public RCA failed\n");
        return ret;
    }

    // get cid, CMD10
    ret = sd_mmc_send_cid(card);
    if (ret)
    {
        __wrn("MMC get cid failed\n\n");
        return ret;
    }

    // get csd, CMD9
    ret = sd_mmc_get_csd(card);
    if (ret)
    {
        __wrn("MMC get csd failed\n\n");
        return ret;
    }

    ret = mmc_decode_csd(card);
    if (ret)
        return ret;
    
    ret = mmc_decode_cid(card);
    if (ret)
        return ret;

    // select card, CMD7
    ret = sd_mmc_select_card(card, 1);
    if (ret)
    {
        __wrn("MMC select card failed\n");
        return ret;
    }

    // select card
    ret = mmc_read_ext_csd(card);
    if (ret)
    {
        __wrn("MMC read ext csd failed\n");
        return ret;
    }

    // Activate high speed (if supported)
    if (card->ext_csd.hs_max_dtr != 0)
    {
        ret = mmc_sw_speed_mode(card, SD_SWITCH_ACCESS_HS_SDR25);
        if (ret)
        {
            __wrn("MMC switch highspd failed\n");
            ret = EPDK_OK;
        }
        else
        {
            mmc_card_set_highspeed(card);
        }
    }

    // Set bus speed.
    sdc_set_clock(card, mmc_sd_get_max_clock(card));

    // Indicate DDR mode (if supported).
    //if (mmc_card_highspeed(card))
    //{
    //    if (card->ext_csd.card_type & EXT_CSD_CARD_TYPE_DDR_1_8V)
    //        ddr = 1;
    //    else if (card->ext_csd.card_type & EXT_CSD_CARD_TYPE_DDR_1_2V)
    //        ddr = 1;
    //}

    if (sdc_support_4bit(card->card_no))
    {
        ret = mmc_set_buswidth_ddr(card, 4, ddr);
        if (ret)
        {
            return EPDK_OK;
        }
        
        sdc_set_bus_width(card, 4);
    }
    
    return ret;
}

