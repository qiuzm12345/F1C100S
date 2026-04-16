/*
****************************************************************************************************
*                                               MELIS
*                               the Easy Portable/Player Develop Kits
*                                           SDMMC Module
*
*                           (c) Copyright 2011-2014, All winners Co,Ld.
*                                       All Rights Reserved
*
* File    : sdio.c
* By      : james.deng
* Version : 1.0.0
* Date    : 2011-11-25
* Descript: the impelement of sdio.
* Update  : <date>          <author>            <version>           <notes>
*           2011-11-25      james.deng          1.0.0               build the file.
****************************************************************************************************
*/

#include "bsp_sdc_i.h"
#include "card.h"
#include "sdio.h"
#include "host_op.h"
#include "mmc.h"
#include "sdxc.h"
extern __s32 sd_mmc_select_card(struct mmc_card *card, __u32 select);

static void sleep_sdio(int nDelay)   //|¡§??¨º?¨¨???ams
{
	esKRNL_TimeDly((__u16)((nDelay + 10 - 1)/10));
	return;
}
static __s32 sdio_ioreg_read(struct mmc_card* card, __u32 func_num, __u32 addr, __u8* dat)
{
	ioreg_t io_reg = {0};
	__s32 ret = EPDK_FAIL;

	io_reg.func_num = func_num;
	io_reg.reg_addr = addr;
	ret = sdio_cmd52_io_rw_direct(card, &io_reg);
	if (ret)
		__wrn("%s,%d IO read failed!!\n", __func__, __LINE__);
	else
		*dat = io_reg.dat;

	return ret;

}
static  __s32
sdio_ioreg_write(struct mmc_card* card, unsigned int func_num, unsigned int addr, unsigned char dat)
{
	ioreg_t io_reg = {0};
	int ret = EPDK_FAIL;

	io_reg.rw_flag = IOREG_WR;
	io_reg.func_num = func_num;
	io_reg.reg_addr = addr;
	io_reg.dat = dat;
	ret = sdio_cmd52_io_rw_direct(card, &io_reg);
	if (ret)
		__wrn("%s,%d IO write failed!!\n", __func__, __LINE__);

	return ret;
}

static int sdio_frequency(struct mmc_card *card, unsigned int hz)
 {
	 unsigned int addr;
	 unsigned char data;

	 addr = SDIO_CCCR_SPEED;
	 data = 0;
	 sdio_ioreg_read(card, FN0, addr, &data);
	 __inf("%s,%d ad:%x, da:%x\n", __func__, __LINE__, addr, data);
	 if (!(data & SDIO_SPEED_SHS)) {
		 __inf("%s this sdio not support high speed mode!\n", __func__);
		 return -1;
	 }

	 if (hz > 25000000)
		 data |= SDIO_SPEED_EHS;
	 else
		 data &= ~SDIO_SPEED_EHS;
	 sdio_ioreg_write(card, FN0, addr, data);

	 /* read back for test */
	 data = 0;
	 sdio_ioreg_read(card, FN0, addr, &data);
	 __inf("%s,%d [%x]:%x\n", __func__, __LINE__, addr, data);

	 return sdc_set_clock(card, hz);
 }

static __s32 sdio_cmd52_io_rw_direct(struct mmc_card* card, ioreg_t* io_reg)
{
	//sdc_ctrl_t          *ctrller = (sdc_ctrl_t *)sdc_host[card_no];
	//struct mmc_card     *card = ctrller->card;
	struct mmc_command  mmc_cmd = {0};
	__s32               ret;

	mmc_cmd.opcode = SD_IO_RW_DIRECT;							//cmd52          --index
    mmc_cmd.arg    =  (io_reg->rw_flag ? (1U<<31) : 0) //1,2=write, 0-read
    			     | (io_reg->func_num<<28)
            	     | (io_reg->rw_flag == 2 ? (1U<<27) : 0) //RAW: rw_flag==1-write only, rw_flag==2-read after write
    			     | (io_reg->reg_addr<<9)
    			     | (io_reg->rw_flag ? io_reg->dat : 0);

	mmc_cmd.flags  = MMC_RSP_R5|MMC_CMD_AC;

	ret = sd_mmc_send_request(card->card_no, &mmc_cmd, NULL);
	if (ret)
	{
	    eLIBs_printf("SDC %d write operation failed\n",ret);
	}
	if (mmc_cmd.resp[0]&0xcf00)
	{
		eLIBs_printf("CMD52 %s Operation Error:%s%s%s%s%s !\n",
			 io_reg->rw_flag     ? "wirte"        : "read",
			mmc_cmd.resp[0]&0x8000  ? " CMDCRCErr"   : "",
			mmc_cmd.resp[0]&0x4000  ? " ILLEGALCmd"  : "",
			mmc_cmd.resp[0]&0x800   ? " GenERR"      : "",
			mmc_cmd.resp[0]&0x200   ? " FucNumErr"   : "",
			mmc_cmd.resp[0]&0x100   ? " ArgOutRange" : ""
		);
		return ret;
	}
	io_reg->dat = mmc_cmd.resp[0]&0xff;

	return ret;
}
static int sdio_reset(struct mmc_card *card)
{
	int ret;
	ioreg_t io_reg = {0};

	io_reg.rw_flag = 0;//read
	io_reg.reg_addr = SDIO_CCCR_ABORT;

	ret =sdio_cmd52_io_rw_direct(card,&io_reg);

	sleep_sdio(10);
	#if 0 // still not sure the means
	if (ret)
	io_reg.dat = 0x08;
	else
	io_reg.dat |= RES;
	#endif

	io_reg.rw_flag = 1;//write only

	io_reg.dat = RES;
	ret =sdio_cmd52_io_rw_direct(card,&io_reg);
//	ret = sdio_mmc_cmd52(card->card_no,1,0,SDIO_CCCR_ABORT,abort);
	sleep_sdio(60);

	return ret;
}
static int sdio_iox_chkrdy(struct mmc_card* card, unsigned int io_num)
{
	ioreg_t io_reg = {0};

	//func_num uses default value 0
	io_reg.reg_addr = IO_READY_REG;
	sdio_cmd52_io_rw_direct(card, &io_reg);

	if (!(io_reg.dat & IOR(io_num))) {
		__log("%s,%d IO%x is not ready !!\n", __func__, __LINE__, io_num);
		return -1;
	}

	__log("IO%x is ready !!\n", io_num);

	return 0;
}

static int sdio_enable_func(struct mmc_card *card, unsigned int io_num)
{
	ioreg_t io_reg = {0};

	/* func_num, rw_flag, dat uses default value 0 */
	io_reg.reg_addr = IO_ENABLE_REG;
	sdio_cmd52_io_rw_direct(card, &io_reg); /* read current io enable status */

	io_reg.dat |= IOE(io_num); /* keep the value of other FN's IO enb state */
	io_reg.rw_flag = IOREG_RAW; /* read after write */
	sdio_cmd52_io_rw_direct(card, &io_reg);

	if (!(io_reg.dat & IOE(io_num))) {
		__log("%s,%d IO%x Enable failed !!\n", __func__, __LINE__, io_num);
		return -1;
	}

	__log("IO%x is enabled !!\n", io_num);

	return sdio_iox_chkrdy(card, io_num);
}

/*
****************************************************************************************************
*                                       sdio_card_init
*              
* Description: Init sdio card.
*              
* Arguments  : 
*              
* Return     : EPDK_FAIL
*              
* Notes      : Not support yet.
*              
****************************************************************************************************
*/
static int sdio_enable_wide(struct mmc_card *card)
{
	int ret;
	ioreg_t io_reg = {0};
#if 0
	io_reg.rw_flag = IOREG_RD;
	io_reg.reg_addr = SDIO_CCCR_IF; /* bus width addr */

	ret=sdio_cmd52_io_rw_direct(card, &io_reg);
	if (ret != 0)
	{
		__wrn("sdio_enable_wide err:%d\n", ret);
		return ret;
	}
#endif
	/* Set Bus Width of SDIO Card */
	io_reg.rw_flag = IOREG_RAW; /* read after write */
	io_reg.reg_addr = SDIO_CCCR_IF; /* bus width addr */
	//io_reg.dat = (WideMode == SDIO_BUS_WIDE_1B) ? (CD_DISABLE | 0) : (CD_DISABLE | 2); /* dat[1:0]:  00-1bit, 10-4bit */
	io_reg.dat	=(0x1U << 7)|SDIO_BUS_WIDTH_1BIT;

	ret = sdio_cmd52_io_rw_direct(card, &io_reg);

	if (ret != 0)
		__wrn("sdio_enable_wide err1:%d\n", ret);
	else
		__msg("sdio_enable_wide ok\n");

	return ret;
}
static __s32 sdio_send_op_cond(struct mmc_card *card, __u32 ocr, __u32 *rocr)
{
    struct mmc_command cmd = {0};
    __s32              i;
    __s32              ret = EPDK_FAIL;

    cmd.opcode = SD_SEND_OP_COND;
    cmd.arg = ocr;
    cmd.flags = MMC_RSP_R4 ;

    for (i = 100; i; i--)
    {
        ret = sd_mmc_send_request(card->card_no, &cmd, NULL);
        if (ret)
            break;

        // otherwise wait until reset completes
        if (cmd.resp[0] & MMC_CARD_BUSY)
            break;
		esKRNL_TimeDly(1);
    }

    if (rocr)
        *rocr = cmd.resp[0];
    __msg("CMD5resp %x %x %x %x\n", cmd.resp[0], cmd.resp[1], cmd.resp[2], cmd.resp[3]);

    return ret;
}

__s32 sdio_card_init(struct mmc_card *card)
{
	__u32 ocr = MMC_VDD_31_32 | MMC_VDD_32_33 | MMC_VDD_33_34 | MMC_VDD_34_35;
	__s32 ret;
	__u32 rocr;

	//CMD52 reset for sdio
	sdio_reset(card);

	//CMD5 arg=0; get card support Voltage ;
	ret=sdio_send_op_cond(card,0,&rocr);

	//__msg("sdio_send_op_cond ret=%d\n",ret);

	if(ret)
	{
	return ret;
	}

#if 0
	//CMD5 arg=rocr;
	ret=sdio_send_op_cond(card,rocr,&rocr);
	if(ret)
	{
	return ret;
	}
#endif
	sleep_sdio(10);
	sleep_sdio(20);

	// CMD3   pulic RCA,
	ret = sd_send_relative_addr(card);
	if (ret)
	{
	__wrn("SD public RCA failed\n");
	return ret;
	}

	sleep_sdio(10);
	//CMD7 select/deselect card by RCA
	ret = sd_mmc_select_card(card, 1);
	if (ret)
	{
	__wrn("SD select card failed\n");
	return ret;
	}

	//read CIA(cccr,fbr,index of command CIS and each individual function's CIS.)
	//TO DO...

	//sd_switch_speed_mode	CMD52 switch speed ===like SD CMD6
#if 0
	ret = mmc_sdio_switch_hs(card,1);// CMD52 SDIO_CCCR_SPEED
	if (ret != 0)
	{
	__msg("SD switch high speed failed\n");
		return ret;
	}


	ret = mmc_sd_get_max_clock(card);
	__msg("SD mmc_sd_get_max_clock %d\n",ret);
#endif
	// Set bus speed
	sdio_frequency(card, 48000000);
//	sdc_set_clock(card, mmc_sd_get_max_clock(card));

	// Switch to wider bus (if supported)
	if (sdc_support_4bit(card->card_no) )
	{
	  // 4 bit CMD52 SDIO_CCCR_IF
	 ret = sdio_enable_wide(card);
	   if (ret)
		   return ret;
	   //sd Host Controller Register SDXC_REG_WIDTH
	   sdc_set_bus_width(card, 1);
	}

   //end
	sdio_enable_func(card,FN1);

   sleep_sdio(20);

   card->fn_bsize[FN0] = 4096;
   card->fn_bsize[FN1] = 4096;
   __msg("sdio_card_init leave\n");
	return ret;
}

