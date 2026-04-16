/*
****************************************************************************************************
*                                               MELIS
*                               the Easy Portable/Player Develop Kits
*                                           SDMMC Module
*
*                           (c) Copyright 2011-2014, All winners Co,Ld.
*                                       All Rights Reserved
*
* File    : card.c
* By      : james.deng
* Version : 1.0.0
* Date    : 2011-11-25
* Descript: the implement of card.
* Update  : <date>          <author>            <version>           <notes>
*           2011-11-25      james.deng          1.0.0               build the file.
****************************************************************************************************
*/

#include "../bsp_sdc_i.h"
#include "../host/host_op.h"
#include "mmc.h"
#include "card.h"
//extern sdc_ctrl_t *sdc_host[SDC_NUM];
static __inline void sdmmc_request_convert_for_melis(struct mmc_request *mmc_req, sdc_request *sdc_req)
{
	struct mmc_command *cmd = mmc_req->cmd;
	struct mmc_data *data = mmc_req->data;
	sdc_cmd *ctrller_cmd = sdc_req->cmd;
	sdc_data *ctrller_data = sdc_req->data;

	if (cmd)
	{
		ctrller_cmd->cmd_val.opcode = cmd->opcode;
		// cmd0, no response
		if (mmc_resp_type(cmd) == MMC_RSP_NONE)
		{
			ctrller_cmd->cmd_val.send_init = 1;
		}
		else
		{
			if (cmd->flags & MMC_RSP_PRESENT)
			{
				ctrller_cmd->cmd_val.resp_exp = 1;
			}
			if (cmd->flags & MMC_RSP_136)
			{
				ctrller_cmd->cmd_val.long_resp = 1;
			}
			if (cmd->flags & MMC_RSP_CRC)
			{
				ctrller_cmd->cmd_val.resp_crc = 1;
			}
			ctrller_cmd->arg = cmd->arg;

			if (data)
			{
				ctrller_cmd->cmd_val.with_data = 1;
				ctrller_cmd->cmd_val.wait_pre = 1;
				if (data->flags & MMC_DATA_WRITE)
				{
					ctrller_cmd->cmd_val.wr_flag = 1;
					ctrller_data->dir = SDC_DATA_WRITE;
				}
				if (data->flags & MMC_DATA_READ)
				{
					ctrller_cmd->cmd_val.wr_flag = 0;
					ctrller_data->dir = SDC_DATA_READ;
				}
				if (data->flags & MMC_DATA_STREAM)
				{
					ctrller_cmd->cmd_val.stream_mod = 0;
					ctrller_cmd->cmd_val.auto_stop = 0;
				}
				ctrller_data->blk_size = data->blksz;
				ctrller_data->blk_cnt = data->blocks;
				ctrller_data->blist_len = data->blist_len;
				ctrller_data->blist = data->blist;

				//__msg("ctrller_data->blk_size  = %d\n",ctrller_data->blk_size);
				//__msg("ctrller_data->blist len = %d\n",ctrller_data->blist->len);
				if (data->blocks > 1)
				{
					ctrller_cmd->cmd_val.auto_stop = 1;
				}
			}
		}
	}
}

__s32 sdc_set_clock(struct mmc_card *card, __u32 clock)
{
	return sdc_update_clock(card->card_no, clock);
}

__s32 sdc_attach_card(struct mmc_card *card)
{
	__s32 ret = EPDK_OK;
	__here__;

	sdc_set_clock(card, 200000);
	__here__;

	ret = sdio_card_init(card);
	if (EPDK_OK == ret)
	{
		eLIBs_printf("SDIO card found\n");
		goto out;
	}

	ret = sd_card_init(card);
	if (EPDK_OK == ret)
	{
		eLIBs_printf("SD card found\n");
		goto out;
	}
	__here__;

	ret = mmc_card_init(card);
	if (EPDK_OK == ret)
	{
		eLIBs_printf("MMC card found\n");
		goto out;
	}
	__here__;


	eLIBs_printf("unknown card type\n");

out:
	return ret;
}

__s32 sdc_set_bus_width(struct mmc_card *card, __u32 width)
{
	return sdc_set_buswidth(card->card_no, width);
}

__u32 sdc_support_4bit(__u32 card_no)
{
	return !sdc_is_1bit_card(card_no);
}

__s32 sd_mmc_send_request(__u32 card_no, struct mmc_command *cmd, struct mmc_data *data)
{
	struct mmc_request  mrq = {0};
	sdc_request         sdc_req = {0};
	sdc_cmd             ctrller_cmd = {0};
	sdc_data            ctrller_data = {0};

	if (!cmd && !data)
	{
		__wrn("no cmd and data request\n");
		return EPDK_FAIL;
	}
	//__here__;
	if (cmd)
	{
		mrq.cmd = cmd;
		sdc_req.cmd = &ctrller_cmd;
		if (data)
		{
			//__msg("\ndata len = %d,data addr=%x\n",data->blist->len,data);
			mrq.data = data;
			//__msg("mrq.data len = %d,mrq.data addr=%x\n",mrq.data->blist->len,mrq.data);
			sdc_req.data = &ctrller_data;

			//__msg("sdc_req.data addr=%x\n",sdc_req.data);
		}
	}
//__here__;
	/* convert structrue from different os to hardware definition */
	sdmmc_request_convert_for_melis(&mrq, &sdc_req);
//__here__;
	if (sdc_sendrequest(card_no, &sdc_req))
	{__here__;
		return EPDK_FAIL;
	}

	cmd->resp[0] = sdc_req.cmd->resp[0];
	cmd->resp[1] = sdc_req.cmd->resp[1];
	cmd->resp[2] = sdc_req.cmd->resp[2];
	cmd->resp[3] = sdc_req.cmd->resp[3];

	return EPDK_OK;
}

__s32 sd_mmc_blk_read(__u32 card_no, __u32 blk, __u32 nblk, void *buf)
{
	sdc_ctrl_t          *ctrller = (sdc_ctrl_t *)sdc_host[card_no];
	struct mmc_card     *card = ctrller->card;
	struct mmc_command  mmc_cmd = {0};
	struct mmc_data     mmc_data = {0};
	struct sdc_bufflist bufflist = {0};

	mmc_cmd.opcode = nblk == 1 ? MMC_READ_SINGLE_BLOCK : MMC_READ_MULTIPLE_BLOCK;
	mmc_cmd.arg    = mmc_card_blockaddr(card) ? blk : blk << 9;
	mmc_cmd.flags  = MMC_RSP_R1 | MMC_CMD_ADTC;
	mmc_data.blksz = 512;
	mmc_data.blocks = nblk;
	mmc_data.flags = MMC_DATA_READ;
	mmc_data.blist_len = 1;
	bufflist.buffer = buf;
	bufflist.len   = 512 * nblk;
	mmc_data.blist = &bufflist;

	return sd_mmc_send_request(card_no, &mmc_cmd, &mmc_data);
}

__s32 sd_mmc_blk_write(__u32 card_no, __u32 blk, __u32 nblk, const void *buf)
{
	sdc_ctrl_t          *ctrller = (sdc_ctrl_t *)sdc_host[card_no];
	struct mmc_card     *card = ctrller->card;
	struct mmc_command  mmc_cmd = {0};
	struct mmc_data     mmc_data = {0};
	struct sdc_bufflist bufflist = {0};
	__u32               status = 0;
	__s32               ret;
	__u32               busy;

	mmc_cmd.opcode = nblk == 1 ? MMC_WRITE_BLOCK : MMC_WRITE_MULTIPLE_BLOCK;
	mmc_cmd.arg    = mmc_card_blockaddr(card) ? blk : blk << 9;
	mmc_cmd.flags  = MMC_RSP_R1 | MMC_CMD_ADTC;
	mmc_data.blksz = 512;
	mmc_data.blocks = nblk;
	mmc_data.flags = MMC_DATA_WRITE;
	mmc_data.blist_len = 1;
	bufflist.buffer = (void *)buf;
	bufflist.len   = 512 * nblk;
	mmc_data.blist = &bufflist;

	ret = sd_mmc_send_request(card_no, &mmc_cmd, &mmc_data);
	if (ret)
	{
		__wrn("SDC %d write operation failed\n");
	}

	// check busy
	do
	{
		//if (sdc_check_card_busy(card->card_no))
		//    continue;
		busy = sdc_check_card_busy(card->card_no);

		ret = sd_mmc_send_status(card, &status);
		if (ret)
			break;
	} while (!(status & 0x100) || busy);

	return ret;
}

