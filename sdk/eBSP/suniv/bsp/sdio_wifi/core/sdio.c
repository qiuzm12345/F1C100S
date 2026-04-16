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

#include "host_op.h"
#include "mmc.h"
#include "card.h"

#include "sdxc.h"
#ifdef SDIO_WIFI
#include "sdio.h"

#define READ_REG32(reg)			(*(volatile unsigned int   *)(reg))
#define WRITE_REG32(Value, reg)	(*(volatile unsigned int   *)(reg) = (Value))
#define SDIO_TEST_NUM 8192

extern __s32 sd_send_relative_addr(struct mmc_card *card);
extern __s32 sd_mmc_select_card(struct mmc_card *card, __u32 select);
extern __s32 sdc_set_clock(struct mmc_card *card, __u32 clock);
extern __u32 mmc_sd_get_max_clock(struct mmc_card *card);
static  struct mmc_card *wifi_sdio;


/*
****************************************************************************************************
*                                       CMD5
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
void sleep_sdio(int nDelay)   //µ¥Î»Îªms
{
	esKRNL_TimeDly((__u16)((nDelay + 10 - 1)/10));
	return;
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

/*
****************************************************************************************************
*                                       sdio_card_init
*
* Description: Init sdio card.
*
* Arguments  :
*		card_no:	SD Host Controller select card numbs;
*		dir	:	1 write , 0 read;
*		fn	:	function number ;
*		addr	:	addrs to write/read;
*		in	:	input for write, 0 for read mean no use
*		buf	:	point to place where store Response info --(R5)
* Return     : EPDK_FAIL
*
* Notes      : Not support yet.
*
****************************************************************************************************
*/

__s32 sdio_mmc_cmd52(__u32 card_no,__u8 dir,__u8 fn,__u32 reg_addr,u8 dat)
{
	//sdc_ctrl_t          *ctrller = (sdc_ctrl_t *)sdc_host[card_no];
	//struct mmc_card     *card = ctrller->card;
	struct mmc_command  mmc_cmd = {0};
	//__u32               status = 0;
	__s32               ret;

	mmc_cmd.opcode = SD_IO_RW_DIRECT;							//cmd52          --index
	mmc_cmd.arg    = dir ? 0x80000000 : 0x00000000;						//write/read            --flag
	mmc_cmd.arg    |= fn << 28;   									 //function number ;
	mmc_cmd.arg    |= (dir == 2) ? 0x08000000 : 0x00000000;                 	 // read after write --RAW flag;
	mmc_cmd.arg    |= reg_addr << 9;									//
	mmc_cmd.arg    |= dir? dat : 0;
	mmc_cmd.flags  = MMC_RSP_R5|MMC_CMD_AC;

	//  bufflist.buffer = (void *)buf;
	//   bufflist.len   = 512 * nblk;
	//  mmc_data.blist = &bufflist;

	ret = sd_mmc_send_request(card_no, &mmc_cmd, NULL);
	if (ret)
	{
	    __wrn("SDC %d write operation failed\n",ret);
	}
	if (mmc_cmd.resp[0]&0xcf00)
	{
		__wrn("CMD52 %s Operation Error:%s%s%s%s%s !\n",
			 dir     ? "wirte"        : "read",
			mmc_cmd.resp[0]&0x8000  ? " CMDCRCErr"   : "",
			mmc_cmd.resp[0]&0x4000  ? " ILLEGALCmd"  : "",
			mmc_cmd.resp[0]&0x800   ? " GenERR"      : "",
			mmc_cmd.resp[0]&0x200   ? " FucNumErr"   : "",
			mmc_cmd.resp[0]&0x100   ? " ArgOutRange" : ""
		);
		return EPDK_FAIL;
	}
	dat = mmc_cmd.resp[0]&0xff;

	return ret;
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

__s32 sdio_ioreg_read(struct mmc_card* card, __u32 func_num, __u32 addr, __u8* dat)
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
 __s32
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
 unsigned char
 sdio_readb(struct mmc_card *card, unsigned int func_num, unsigned int addr, int *err_ret)
 {
	 int ret;
	 unsigned char val;

	 if (err_ret)
		 *err_ret = 0;

	 ret = sdio_ioreg_read(card, func_num, addr, &val);
	 if (ret) {
		 if (err_ret)
			 *err_ret = ret;
		 return 0xFF;
	 }

	 return val;
 }


 void
 sdio_writeb(struct mmc_card *card, unsigned int func_num, const unsigned char b, unsigned int addr, int *err_ret)
 {
	 int ret;

	 ret = sdio_ioreg_write(card, func_num, addr, b);
	 if (err_ret)
		 *err_ret = ret;
 }

 /**
 *  check IOx's Function is ready.
 *  @io_num: 1~7
 */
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
 int sdio_enable_func(struct mmc_card *card, unsigned int io_num)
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
 int sdio_set_block_size(struct mmc_card *card, unsigned int fn_num, unsigned blksz)
 {
	 int ret;
	 if ((blksz == 0) || card->fn_bsize[fn_num] == blksz)
		 return -1;

	 /* sdio block size set in FN0 CCIA */
	 ret = sdio_ioreg_write(card, FN0, FN_BLOCK_SIZE_0_REG(fn_num), blksz & 0xff);
	 if (ret)
		 return ret;
	 ret = sdio_ioreg_write(card, FN0, FN_BLOCK_SIZE_1_REG(fn_num), (blksz >> 8) & 0xff);
	 if (ret)
		 return ret;

	 card->fn_bsize[fn_num] = blksz;

	 __inf("sdio set block size to %d\n", blksz);
	 return 0;
 }
 int sdio_frequency(struct mmc_card *card, unsigned int hz)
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

/*
****************************************************************************************************
*                                       CMD53  write
*
* Description: Init sdio card.
*
* Arguments  :
*		card_no:
*		dir	:
*		fn	:
*		addr	:
*		in	:
*		buf	:
* Return     : EPDK_FAIL
*
* Notes      : Not support yet.
*
****************************************************************************************************
*/
__s32 sdio_mmc_cmd53(__u32 card_no,__u8 dir,__u8 fn, __u32 addr,
	unsigned int NumberOfBlocks, unsigned int Len, const void *buf)
{
	//sdc_ctrl_t			*ctrller = (sdc_ctrl_t *)sdc_host[card_no];
	//struct mmc_card 	*card = ctrller->card;

	struct mmc_command	mmc_cmd = {0};
	struct mmc_data     mmc_data = {0};
	struct sdc_bufflist bufflist = {0};
	__s32		ret;
	unsigned int BlockSize;


	if (NumberOfBlocks)
		BlockSize = Len / NumberOfBlocks;
	else
		BlockSize = Len;

/*mmc_cmd:*/
	mmc_cmd.opcode = SD_IO_RW_EXTENDED;							//cmd53 		 --index
	mmc_cmd.arg    = (dir==1) ? 0x80000000 : 0x00000000; 					//write/read			--flag
	mmc_cmd.arg    |= fn << 28; 									 //function number ;
#if 1
	if (NumberOfBlocks == 0 )
		mmc_cmd.arg	  |= (BlockSize == 512) ? 0 : BlockSize;			 /* byte mode */
	else
		mmc_cmd.arg    |=  0x08000000| NumberOfBlocks ;	                /* block mode */
#else
		mmc_cmd.arg    |=  0x08000000 | NumberOfBlocks;
#endif
	mmc_cmd.arg    |= addr << 9;
   // mmc_cmd.arg    = mmc_card_blockaddr(card) ? addr : addr << 9;
	mmc_cmd.flags  = MMC_RSP_R5|MMC_CMD_ADTC;



/*mmc_data:*/
	mmc_data.blksz = BlockSize;

	//mmc_data.blocks = NumberOfBlocks ? NumberOfBlocks : 1;
	if(dir==1)
		mmc_data.flags = MMC_DATA_WRITE;
	else
		mmc_data.flags = MMC_DATA_READ;

	//if (NumberOfBlocks == 0)                    /* byte mode */
		mmc_data.flags |= MMC_DATA_STREAM;

	mmc_data.blist_len = 1;
	bufflist.buffer = (void *)buf;
	bufflist.len   = Len;
	mmc_data.blist = &bufflist;

	ret = sd_mmc_send_request(card_no, &mmc_cmd, &mmc_data);
	if (ret)
	{
		__wrn("SDC %d write operation failed\n");
	}
	if (mmc_cmd.resp[0]&0xcf00)
	{
		eLIBs_printf("CMD53 %s Operation Error:%s%s%s%s%s !\n",
			 dir    ? "wirte"        : "read",
			mmc_cmd.resp[0]&0x8000  ? " CMDCRCErr"   : "",
			mmc_cmd.resp[0]&0x4000  ? " ILLEGALCmd"  : "",
			mmc_cmd.resp[0]&0x800   ? " GenERR"      : "",
			mmc_cmd.resp[0]&0x200   ? " FucNumErr"   : "",
			mmc_cmd.resp[0]&0x100   ? " ArgOutRange" : ""
		);
		return ret;
	}
	return ret;
}

/**
 *  SDIO Spec: CMD53 is 48 bit long. read or write multiple I/O registers with a
 *    single command
 *  ----------------------------------------------------------------------------
 *  S|D|CMDIND|R|FUN|BLOCK MODE|OP CODE|REGISTER ADDRESS|BYTE/BLOCK COUNT|CRC7|E
 *  ----------------------------------------------------------------------------
 *  @ret : RET_OK, RET_FAIL
 *
 */

static int sdio_cmd53_io_rw_extended(struct mmc_card *card, IORegExtended *io_reg_ext, void *pbuf)
{
	int errorstate = 0;
	//__msg(" io_reg_ext->blocks=%d,io_reg_ext->byte_cnt=%d\n", io_reg_ext->blocks,io_reg_ext->byte_cnt);
	errorstate = sdio_mmc_cmd53(card->card_no,io_reg_ext->rw_flag,io_reg_ext->func_num,io_reg_ext->reg_addr,
		 io_reg_ext->blocks,io_reg_ext->byte_cnt,pbuf);
	return errorstate;
}

/**
 *  read/write IO memory in Block/Stream mode with fixed/increaming address
 *    This will split an arbitrarily sized data transfer into several IO_RW_EXTENDED commands.
 *  @func_num: function number
 *  @write: IOMEM_WR:write, IOMEM_RD:read
 *  @addr: address of register read from or write to
 *  @incr_addr: 1: in, 0: not, used for fifio
 *  @buf: pointer to data buffer
 *  @size: block counter(block mode)/byte counter(byte mode)
 *  @ret: RET_OK, RET_FAIL
 */
static int
sdio_io_rw_ext_helper(struct mmc_card *card, unsigned char func_num, int write, unsigned int addr,
                      unsigned int incr_addr, char *buf, unsigned size)
{
	IORegExtended io_reg_ext = {0};
	unsigned remainder = size;
	int ret = -1;
	unsigned int blocks;
	int fn_bsize;

	io_reg_ext.rw_flag = write;
	io_reg_ext.func_num = func_num;
	io_reg_ext.blk_mode = 0;
	io_reg_ext.op_code = 1;

	fn_bsize = card->fn_bsize[func_num];
	/* Do the bulk of the transfer using block mode (if supported). */
	while (remainder >= fn_bsize) {
		blocks = size /fn_bsize;
		size = blocks * fn_bsize;

		io_reg_ext.reg_addr = addr;
		io_reg_ext.blocks = blocks;
		io_reg_ext.byte_cnt = size;


		ret = sdio_cmd53_io_rw_extended(card, &io_reg_ext, (void *)buf);
		if (ret) {
			__log("%s,%d %s IO%x [%x] SZ:%d Err:%d, buf:0x%x !!\n",
			          __func__, __LINE__, write?"W":"R", func_num, addr, size, ret, buf);
			return ret;
		}
		remainder -= size;
		buf = buf + size;
		if (incr_addr)
			addr += size;
	}

	/* Write the remainder using byte mode. */
	while (remainder > 0) {
		io_reg_ext.reg_addr = addr;
		io_reg_ext.blocks = 0;
		size = SDIO_MIN(remainder, 512);
		io_reg_ext.byte_cnt = size;

		ret = sdio_cmd53_io_rw_extended(card, &io_reg_ext, (void *)buf);
		if (ret) {
			__log("%s,%d %s IO%x [%x] SZ:%d Err:%d !!\n",
			          __func__, __LINE__, write?"W":"R", func_num, addr, size, ret);
			return ret;
		}
		remainder -= size;
		buf += size;
		if (incr_addr)
			addr += size;
	}

	return ret;
}
int sdio_set_F0_block_size(struct mmc_card *card,int fn ,__u8 blksz)
{

	int ret = 0;

	if (blksz == 0)
		return -1;

	/* sdio block size set in FN0 CCIA */
	ret = sdio_ioreg_write(card, FN0, SDIO_FBR_BASE(fn) + SDIO_FBR_BLKSIZE, blksz & 0xff);
	if (ret)
		return ret;
	ret = sdio_ioreg_write(card, FN0, SDIO_FBR_BASE(fn) + SDIO_FBR_BLKSIZE + 1, (blksz >> 8) & 0xff);
	if (ret)
		return ret;
}
int sdio_reset(struct mmc_card *card)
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
__u32 sdio_int_mask_enable(sdc_ctrl_t* ctrller,__u32 imask)
{

    __u32 newmask;

    newmask = READ_REG32(SDXC_REG_IMASK) | imask;
    WRITE_REG32(newmask, SDXC_REG_IMASK);

    return newmask;
}

int mmc_sdio_switch_hs(struct mmc_card *card, int enable)
{
	__u32 ret;
	__u32 addr;
	__u8 data;

	addr = SDIO_CCCR_SPEED;
	data = 0;
	ret = sdio_ioreg_read(card, FN0, addr, &data);

	if (ret != 0)
	{
		__wrn("mmc_sdio_switch_hs err:%d\n", ret);
		return ret;
	}
	if (enable)
		data |= SDIO_SPEED_EHS;
	else
		data &= ~SDIO_SPEED_EHS;

	ret =sdio_ioreg_write(card, FN0, addr, data);

	if (ret != 0)
		__wrn("mmc_sdio_switch_hs err1:%d\n", ret);
	else
		__msg("mmc_sdio_switch_hs ok\n");

	return ret;

}
int sdio_enable_wide(struct mmc_card *card)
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
	io_reg.dat  =(0x1U << 7)|SDIO_BUS_WIDTH_4BIT;

	ret = sdio_cmd52_io_rw_direct(card, &io_reg);

	if (ret != 0)
		__wrn("sdio_enable_wide err1:%d\n", ret);
	else
		__msg("sdio_enable_wide ok\n");

	return ret;
}
int
sdio_memcpy_fromio(struct mmc_card *card, unsigned int func_num, void *dst, unsigned int addr, int count)
{
	   return sdio_io_rw_ext_helper(card, func_num, IOMEM_RD, addr, 1, dst, count);
}

int
sdio_memcpy_toio(struct mmc_card *card, unsigned int func_num, unsigned int addr, const void *src, int count)
{
	return sdio_io_rw_ext_helper(card, func_num, IOMEM_WR, addr, 1, (char *)src, count);
}

#if  1
void hwio_test_ex(void)
 {
	 unsigned char data = 0;
	 unsigned int addr = 0;
	 //unsigned char w_data[4] = {0x18, 0x00 ,0xA8, 0x0A};	 /* address 0x0AA80018 */

	 unsigned char w_data[4] = {0x10, 0x00 ,0x00, 0x08};	 /* address 0x0AA80018 */
	 unsigned char w_data_1[4] = {0xBB, 0x04 ,0x00, 0x10};	 /* data	0x100004bb */
	 int ret = 0;
	 int i;
	 unsigned int buff1[8];
	 unsigned int buff2[8];


	 /* wakeup */
	 addr = 0x05; /* SDIO addr:0x04, bit:12, we use addr:0x05, bit:5 */
	 data = 0x10;
	 sdio_writeb(wifi_sdio, FN1, data, addr, &ret);
	 esKRNL_TimeDly(10);

  /* test */
	 addr = 0x00;
	 data = 0;
	 data = sdio_readb(wifi_sdio, FN0, addr, &ret);
	 __msg("%s,%d ad:%x, da:%x\n", __func__, __LINE__, addr, data);
	 addr = 0x07;
	 data = 0;
	 data = sdio_readb(wifi_sdio, FN0, addr, &ret);
	 __msg("%s,%d ad:%x, da:%x\n", __func__, __LINE__, addr, data);

	 addr = 0x08;
	 data = 0;
	 data = sdio_readb(wifi_sdio, FN0, addr, &ret);
	 __msg("%s,%d ad:%x, da:%x, blk_en(smb):%d\n", __func__, __LINE__, addr, data, (data&0x02)>>1);

	 /* JTAG enable * FN1: function1
	  * 0x10/0c: start register address is 0x10/0c
	  * 0x01: OP Code. 0: Multi byte R/W to fixed address;
	  * 			   1: Multi byte R/W to incrementing address.
	  * 0x04: size to read/write.
	  * 0x04: block size.
	  * w_data: the data to read/write.
	  */
	 sdio_memcpy_toio(wifi_sdio, FN1, 0x10, w_data, 4);
	 sdio_memcpy_toio(wifi_sdio, FN1, 0x0C, w_data_1, 4);
  /* test */

	 for (i = 0; i < 8; i++)
		 buff1[i] = 0;
 	 for (i = 0; i < 8; i++)
	 	 buff2[i] = 0;
	 sdio_memcpy_fromio(wifi_sdio, FN1, buff1, 0x10, 4);
	 sdio_memcpy_fromio(wifi_sdio, FN1, buff2, 0x0C, 4);
	 __msg("w_data	:%x\n", buff1[0]);
	 __msg("w_data_1:%x\n", buff2[0]);

 }

 int sdio_test_io_sel(unsigned int sel)
{
	unsigned char w_data_5[4] = {0x44, 0x00 ,0xA8, 0x0A};  /* address AA80044 */
	unsigned char w_data_6[4] = {0xFF, 0xBF ,0xBB, 0xFB};  /* drive strength ---default 11 */
	unsigned char w_data_7[4] = {0x48, 0x00 ,0xA8, 0x0A};  /* address AA80048 */
	unsigned char w_data_8[4] = {0x7B, 0x7B ,0xFB, 0xFF};  /* drive strength ---default 11 */
	int ret = -1;
	unsigned char r_data[4] = {0};

	/* drive strength */
	switch (sel) {
	case 0:
		w_data_6[0] = 0xCC;
		w_data_6[1] = 0xBC;
		w_data_6[2] = 0xBB;
		w_data_6[3] = 0xFB;
		w_data_8[0] = 0x7B;
		w_data_8[1] = 0x7B;
		w_data_8[2] = 0xCB;
		w_data_8[3] = 0xCC;
		break;
	case 1:
		w_data_6[0] = 0xDD;
		w_data_6[1] = 0xBD;
		w_data_6[2] = 0xBB;
		w_data_6[3] = 0xFB;
		w_data_8[0] = 0x7B;
		w_data_8[1] = 0x7B;
		w_data_8[2] = 0xDB;
		w_data_8[3] = 0xDD;
		break;
	case 2:
		w_data_6[0] = 0xEE;
		w_data_6[1] = 0xBE;
		w_data_6[2] = 0xBB;
		w_data_6[3] = 0xFB;
		w_data_8[0] = 0x7B;
		w_data_8[1] = 0x7B;
		w_data_8[2] = 0xEB;
		w_data_8[3] = 0xEE;
		break;
	default:
		w_data_6[0] = 0xFF;
		w_data_6[1] = 0xBF;
		w_data_6[2] = 0xBB;
		w_data_6[3] = 0xFB;
		w_data_8[0] = 0x7B;
		w_data_8[1] = 0x7B;
		w_data_8[2] = 0xFB;
		w_data_8[3] = 0xFF;
		break;
	}

	ret = sdio_memcpy_toio(wifi_sdio, FN1, 0x10, w_data_5, 0x04);
	if (ret) {
		__msg("%s,%d Error!!!\n", __func__, __LINE__);
		return -1;
	}

	ret = sdio_memcpy_toio(wifi_sdio, FN1, 0x0C, w_data_6, 0x04);
	if (ret) {
		__msg("%s,%d Error!!!\n", __func__, __LINE__);
		return -1;
	}

	ret = sdio_memcpy_toio(wifi_sdio, FN1, 0x10, w_data_7, 0x04);
	if (ret) {
		__msg("%s,%d Error!!!\n", __func__, __LINE__);
		return -1;
	}

	ret = sdio_memcpy_toio(wifi_sdio, FN1, 0x0C, w_data_8, 0x04);
	if (ret) {
		__msg("%s,%d Error!!!\n", __func__, __LINE__);
		return -1;
	}
	esKRNL_TimeDly(10);

	return ret;
}

static int sdio_test_WR(void)
{
	unsigned char data = 0;
	unsigned int addr = 0;
	unsigned int addr_reg = 0;
	unsigned int data_r = 0;
	unsigned int i = 0;
	unsigned int error_0 = 0;
	unsigned int error_1 = 0;
	unsigned char w_data_2[4] = {0};
	unsigned char w_data_3[4] = {0xFF, 0xFF ,0xFF, 0xFF}; /* write data for test */
	unsigned char w_data_4[4] = {0x00, 0x00 ,0x00, 0x00}; /* write data for test */
	unsigned char r_data[4] = {0};
	int ret = -1;

	/* read and wirte RAM for test */
	for (i = 0; i < SDIO_TEST_NUM; i++) {
		addr_reg = 0x8020000 + i * 4;
		w_data_2[0] = (unsigned char)((addr_reg << 24) >> 24);
		w_data_2[1] = (unsigned char)((addr_reg << 16) >> 24);
		w_data_2[2] = (unsigned char)((addr_reg << 8) >> 24);
		w_data_2[3] = (unsigned char)(addr_reg >> 24);

		ret = sdio_memcpy_toio(wifi_sdio, FN1, 0x10, w_data_2, 0x04);
		if (ret) {
			__msg("%s,%d Err:%d!!\n", __func__, __LINE__, ret);
			return -1;
		}
		ret = sdio_memcpy_toio(wifi_sdio, FN1, 0x0C, w_data_3, 0x04);
		if (ret) {
			__msg("%s,%d Err:%d!!\n", __func__, __LINE__, ret);
			return -1;
		}
	}

	for (i = 0; i < SDIO_TEST_NUM; i++) {
		addr_reg = 0x8020000 + i * 4;
		w_data_2[0] = (unsigned char)((addr_reg << 24) >> 24);
		w_data_2[1] = (unsigned char)((addr_reg << 16) >> 24);
		w_data_2[2] = (unsigned char)((addr_reg << 8) >> 24);
		w_data_2[3] = (unsigned char)(addr_reg >> 24);

		ret = sdio_memcpy_toio(wifi_sdio, FN1, 0x10, w_data_2, 0x04);
		if (ret) {
			__msg("%s,%d Error!!\n", __func__, __LINE__);
			return -1;
		}

		addr = 0x01;
		data = 0x0E;
		sdio_ioreg_write(wifi_sdio, FN1, addr, data);

		do {
			sdio_ioreg_read(wifi_sdio, FN1, addr, &data);
		} while(data == 0x0E);

		ret = sdio_memcpy_fromio(wifi_sdio, FN1, r_data, 0x0C, 0x04);
		if (ret) {
			__msg("%s,%d Error!!\n", __func__, __LINE__);
			return -1;
		}
		data_r = r_data[0] + r_data[1] * 256 + r_data[2] * 256 * 256 + \
		         r_data[3] * 256 * 256 * 256;

		if ((r_data[0] == w_data_3[0]) && (r_data[1] == w_data_3[1]) && \
		    (r_data[2] == w_data_3[2]) && (r_data[3] == w_data_3[3])) {
			__msg("OK!! i = %d,reg 0x%08x = 0x%08x\n",
			          i, addr_reg, data_r);
		} else {
			__msg("%s,%d Err!! i = %d,reg 0x%08x = 0x%08x\n",
			          __func__, __LINE__, i, addr_reg, data_r);
			error_1 = error_1 + 1;
		}
	}
	if (error_1 == 0)
		__msg(" W/R 1 OK !!\n");
	else
		__msg("%s,%d ERROR !! error_1 = %d\n", __func__, __LINE__, error_1);

	for (i = 0; i < SDIO_TEST_NUM; i++) {
		addr_reg = 0x8020000 + i * 4;
		w_data_2[0] = (unsigned char)((addr_reg << 24) >> 24);
		w_data_2[1] = (unsigned char)((addr_reg << 16) >> 24);
		w_data_2[2] = (unsigned char)((addr_reg << 8) >> 24);
		w_data_2[3] = (unsigned char)(addr_reg >> 24);

		ret = sdio_memcpy_toio(wifi_sdio, FN1, 0x10, w_data_2, 0x04);
		if (ret) {
			__msg("%s,%d Error!!\n", __func__, __LINE__);
			return -1;
		}
		ret = sdio_memcpy_toio(wifi_sdio, FN1, 0x0C, w_data_4, 0x04);
		if (ret) {
			__msg("%s,%d Error!!\n", __func__, __LINE__);
			return -1;
		}
	}

	for (i = 0; i < SDIO_TEST_NUM; i++) {
		addr_reg = 0x8020000 + i*4;
		w_data_2[0] = (unsigned char)((addr_reg<<24)>>24);
		w_data_2[1] = (unsigned char)((addr_reg<<16)>>24);
		w_data_2[2] = (unsigned char)((addr_reg<<8)>>24);
		w_data_2[3] = (unsigned char)(addr_reg>>24);

		ret = sdio_memcpy_toio(wifi_sdio, FN1, 0x10, w_data_2, 0x04);
		if (ret) {
			__msg("%s,%d Error!!\n", __func__, __LINE__);
			return -1;
		}


		addr = 0x01;
		data = 0x0E;
		sdio_ioreg_write(wifi_sdio, FN1, addr, data);

		do {
			sdio_ioreg_read(wifi_sdio, FN1, addr, &data);
		} while(data == 0x0E);

		ret = sdio_memcpy_fromio(wifi_sdio, FN1, r_data, 0x0C, 0x04);
		if (ret) {
			__msg("%s,%d Error!!\n", __func__, __LINE__);
			return -1;
		}

		data_r = r_data[0] + r_data[1] * 256 + r_data[2] * 256 * 256 + \
		         r_data[3] * 256 * 256 * 256;
		if ((r_data[0] == w_data_4[0]) && (r_data[1] == w_data_4[1]) && \
		    (r_data[2] == w_data_4[2]) && (r_data[3] == w_data_4[3])) {
			__msg("OK!! i = %d,reg 0x%08x = 0x%08x\n",
			          i, addr_reg, data_r);
		} else {
			__msg("%s,%d ERROR!! i = %d,reg 0x%08x = 0x%08x\n",
			          __func__, __LINE__, i, addr_reg, data_r);
			error_0 = error_0 + 1;
		}
	}
	if (error_0 == 0)
		__msg(" W/R 0 OK !!\n");
	else
		__msg("%s,%d ERROR !! error_0 = %d\n", __func__, __LINE__, error_0);

	return ret;
}
#if 0
int sdio_frequency(sdio_t *card, unsigned int hz)
{
	unsigned int addr;
	unsigned char data;

	addr = SDIO_CCCR_SPEED;
	data = 0;
	sdio_ioreg_read(card, FN0, addr, &data);
	__msg("%s,%d ad:%x, da:%x\n", __func__, __LINE__, addr, data);
	if (!(data & SDIO_SPEED_SHS)) {
		__wrn("%s this sdio not support high speed mode!\n", __func__);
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
	__msg("%s,%d [%x]:%x\n", __func__, __LINE__, addr, data);

	return sdio_update_clk(card, hz);
}
#endif
void sdio_test(void)
{
	int ret;
	unsigned char sel = 3;

/*
	for (i=0; i < 528; i++) {
		w_data_10[i] = 0xFF;
	}
	addr_reg = 0x8020000;
	w_data_2[0] = (char)((addr_reg<<24)>>24);
	w_data_2[1] = (char)((addr_reg<<16)>>24);
	w_data_2[2] = (char)((addr_reg<<8)>>24);
	w_data_2[3] = (char)(addr_reg>>24);
	sdio_iomem_write(&card,FN1, 0x10, 0x00, 0x00, 0x04, 0x00, w_data_2);
	sdio_iomem_write(&card,FN1, 0x0C, 0x01, 0x01, 1, 528, w_data_10);
*/

	/* 50MHz, */
	//sdio_frequency(wifi_sdio, 50000000);
	//sdio_frequency(wifi_sdio, 20000000);
	/* 50MHz drive strength 0:00 */
	__msg("Test SDIO 50MHz, drive strength 00 ....\n");
	sel = 0;
	ret = sdio_test_io_sel(sel);
	if (ret) {
		__msg("%s,%d Error!!!\n", __func__, __LINE__);
		return ;
	} else
		__msg("%s,%d OK\n", __func__, __LINE__);

	ret = sdio_test_WR();
	if (ret) {
		__msg("%s,%d Error!!!\n", __func__, __LINE__);
		return ;
	} else
		__msg("%s,%d OK\n", __func__, __LINE__);

	/* 50MHz,drive strength 1:01 */
	__msg("Test SDIO 50MHz,drive strength 01 ....\n");
	sel = 1;
	ret = sdio_test_io_sel(sel);
	if (ret) {
		__msg("%s,%d Error!!!\n", __func__, __LINE__);
		return ;
	} else
		__msg("%s,%d OK\n", __func__, __LINE__);

	ret = sdio_test_WR();
	if (ret) {
		__msg("%s,%d Error!!!\n", __func__, __LINE__);
		return ;
	} else
		__msg("%s,%d OK\n", __func__, __LINE__);

	/* 50MHz,drive strength 2:10 */
	__msg("Test SDIO 50MHz,drive strength 10 ....\n");
	sel = 2;
	ret = sdio_test_io_sel(sel);
	if (ret) {
		__msg("%s,%d Error!!!\n", __func__, __LINE__);
		return ;
	} else
		__msg("%s,%d OK\n", __func__, __LINE__);

	ret = sdio_test_WR();
	if (ret) {
		__msg("%s,%d Error!!!\n", __func__, __LINE__);
		return ;
	} else
		__msg("%s,%d OK\n", __func__, __LINE__);

	/* 50MHz,drive strength 3:11 */
	__msg("Test SDIO 50MHz,drive strength 11 ....\n");
	sel = 3;
	ret = sdio_test_io_sel(sel);
	if (ret) {
		__msg("%s,%d Error!!!\n", __func__, __LINE__);
		return ;
	} else
		__msg("%s,%d OK\n", __func__, __LINE__);

	ret = sdio_test_WR();
	if (ret) {
		__msg("%s,%d Error!!!\n", __func__, __LINE__);
		return ;
	} else
		__msg("%s,%d OK\n", __func__, __LINE__);

goto end;

	/* config 20MHz */
	__msg("\n");
	//sdio_frequency(wifi_sdio, 20000000);
	/* 20MHz,drive strength 0:00 */
	__msg("Test SDIO 20MHz,drive strength 00 ....\n");
	sel = 0;
	ret = sdio_test_io_sel(sel);
	if (ret) {
		__msg("%s,%d Error!!!\n", __func__, __LINE__);
		return ;
	} else
		__msg("%s,%d OK\n", __func__, __LINE__);

	ret = sdio_test_WR();
	if (ret) {
		__msg("%s,%d Error!!!\n", __func__, __LINE__);
		return ;
	} else
		__msg("%s,%d OK\n", __func__, __LINE__);

	/* 20MHz,drive strength 1:01 */
	__msg("Test SDIO 20MHz,drive strength 01 ....\n");
	sel = 1;
	ret = sdio_test_io_sel(sel);
	if (ret) {
		__msg("%s,%d Error!!!\n", __func__, __LINE__);
		return ;
	} else
		__msg("%s,%d OK\n", __func__, __LINE__);

	ret = sdio_test_WR();
	if (ret) {
		__msg("%s,%d Error!!!\n", __func__, __LINE__);
		return ;
	} else
		__msg("%s,%d OK\n", __func__, __LINE__);

	/* 20MHz,drive strength 2:10 */
	__msg("Test SDIO 20MHz,drive strength 10 ....\n");
	sel = 2;
	ret = sdio_test_io_sel(sel);
	if (ret) {
		__msg("%s,%d Error!!!\n", __func__, __LINE__);
		return ;
	} else
		__msg("%s,%d OK\n", __func__, __LINE__);

	ret = sdio_test_WR();
	if (ret) {
		__msg("%s,%d Error!!!\n", __func__, __LINE__);
		return ;
	} else
		__msg("%s,%d OK\n", __func__, __LINE__);

	/* 20MHz,drive strength 3:11 */
	__msg("Test SDIO 20MHz,drive strength 11 ....\n");
	sel = 3;
	ret = sdio_test_io_sel(sel);
	if (ret) {
		__msg("%s,%d Error!!!\n", __func__, __LINE__);
		return ;
	} else
		__msg("%s,%d OK\n", __func__, __LINE__);
	ret = sdio_test_WR();
	if (ret) {
		__msg("%s,%d Error!!!\n", __func__, __LINE__);
		return ;
	} else
		__msg("%s,%d OK\n", __func__, __LINE__);

	/* config 60MHz */
	__msg("\n");
	//sdio_frequency(wifi_sdio, 60000000);

	/* 60MHz,drive strength 0:00 */
	__msg("Test SDIO 60MHz,drive strength 00 ....\n");
	sel = 0;
	ret = sdio_test_io_sel(sel);
	if (ret) {
		__msg("%s,%d Error!!!\n", __func__, __LINE__);
		return ;
	} else
		__msg("%s,%d OK\n", __func__, __LINE__);

	ret = sdio_test_WR();
	if (ret) {
		__msg("%s,%d Error!!!\n", __func__, __LINE__);
		return ;
	} else
		__msg("%s,%d OK\n", __func__, __LINE__);

	/* 60MHz,drive strength 1:01 */
	__msg("Test SDIO 60MHz,drive strength 01 ....\n");
	sel = 1;
	ret = sdio_test_io_sel(sel);
	if (ret) {
		__msg("%s,%d Error!!!\n", __func__, __LINE__);
		return ;
	} else
		__msg("%s,%d OK\n", __func__, __LINE__);

	ret = sdio_test_WR();
	if (ret) {
		__msg("%s,%d Error!!!\n", __func__, __LINE__);
		return ;
	} else
		__msg("%s,%d OK\n", __func__, __LINE__);

	/* 60MHz,drive strength 2:10 */
	__msg("Test SDIO 60MHz,drive strength 10 ....\n");
	sel = 2;
	ret = sdio_test_io_sel(sel);
	if (ret) {
		__msg("%s,%d Error!!!\n", __func__, __LINE__);
		return ;
	} else
		__msg("%s,%d OK\n", __func__, __LINE__);

	ret = sdio_test_WR();
	if (ret) {
		__msg("%s,%d Error!!!\n", __func__, __LINE__);
		return ;
	} else
		__msg("%s,%d OK\n", __func__, __LINE__);

	/* 60MHz,drive strength 3:11 */
	__msg("Test SDIO 60MHz,drive strength 11 ....\n");
	sel = 3;
	ret = sdio_test_io_sel(sel);
	if (ret) {
		__msg("%s,%d Error!!!\n", __func__, __LINE__);
		return ;
	} else
		__msg("%s,%d OK\n", __func__, __LINE__);
	ret = sdio_test_WR();
	if (ret) {
		__msg("%s,%d Error!!!\n", __func__, __LINE__);
		return ;
	} else
		__msg("%s,%d OK\n", __func__, __LINE__);
end:
	;
}

s32 sdio_rw_speed_test(void)
{
	u32 test_len = 128+256;// 10MB/1024
	u32 test_blk_num = test_len>>9;
	u32 ret;
	u32 rtime = 0;
	u32 wtime = 0;
	u32 start_blk = 1024;
	scatter_list sg = {0};

	unsigned char *w_data_1=NULL;
	unsigned char w_data_2[4] = {0};
	unsigned int addr_reg = 0;
	__msg(" sdio_rw_speed_test\n");


	w_data_1 = (unsigned char *)esMEMS_Balloc(test_len+1);
	if(w_data_1==NULL)
	{
	__msg(" w_data_1==NULL\n");
	return -1;
	}

	//for (i = 0; i < test_len; i++)
    //eLIBs_memset(w_data_1+i, 0x5a, 1);

    eLIBs_memset(w_data_1, 0x5a, test_len);

	addr_reg = 0x8020000;
	w_data_2[0] = (unsigned char)((addr_reg << 24) >> 24);
	w_data_2[1] = (unsigned char)((addr_reg << 16) >> 24);
	w_data_2[2] = (unsigned char)((addr_reg << 8) >> 24);
	w_data_2[3] = (unsigned char)(addr_reg >> 24);
	__msg(" w_data_1[0]=%d,w_data_1[1]=%d,w_data_1[2]=%d\n",w_data_1[0],w_data_1[1],w_data_1[2]);
	__msg(" w_data_2[0]=%d,w_data_2[1]=%d,w_data_2[2]=%d\n",w_data_2[0],w_data_2[1],w_data_2[2]);


	ret = sdio_memcpy_toio(wifi_sdio, FN1, 0x10,w_data_2 , 4);

	sg.len = test_len;
	sg.buf = w_data_1;

	rtime = esKRNL_TimeGet();
	ret = sdio_memcpy_toio(wifi_sdio, FN1, 0x0C,sg.buf, sg.len);
	rtime = esKRNL_TimeGet() - rtime;



	//__msg("raw read speed = %dKB/s \n", test_len/rtime);
	__msg("raw read time = %dms, raw write time = %dms \n", rtime, wtime);
	__msg("raw read len = %d\n", test_len);

	free(w_data_1);
	return 0;
}


#endif


int CMD5_Response_check(struct mmc_card *card,__u32 rocr,__u32 ocr)
{
    __u8 value;

	//combo card ?
	if((rocr>>24)&0x08)
	{
	card->type = MMC_TYPE_SD_COMBO;
	__wrn("sdio combo card\n");
	}
	else
	{
	card->type = MMC_TYPE_SDIO;
	__wrn("sdio only card\n");
	}
	//get funtion number
	value= (rocr>>28)&0x07;
	__wrn("sdio funtion number is %d \n",value);

	//get ocr
	rocr&=0xFFFFFF;
	//if ocr valid
	if(rocr&0x7F)
	{
	rocr&=~0x7F;
	}
	//check if host Voltage range support card Voltage;
	if(ocr&rocr==0)
	{
	__wrn("host and card Voltage match falied\n");
	return EPDK_FAIL;
	}
	return EPDK_OK;
}



__s32 sdio_card_init(struct mmc_card *card)
{
    __u32 ocr = MMC_VDD_31_32 | MMC_VDD_32_33 | MMC_VDD_33_34 | MMC_VDD_34_35;
    __s32 ret;
    __u32 rocr;

	wifi_sdio = card;
	__msg("sdio_card_init enter\n");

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

	//sd_switch_speed_mode  CMD52 switch speed ===like SD CMD6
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
	   sdc_set_bus_width(card, 4);
	}

   //end
  	sdio_enable_func(card,FN1);

   sleep_sdio(20);

   card->fn_bsize[FN0] = 4096;
   card->fn_bsize[FN1] = 4096;
   __msg("sdio_card_init leave\n");
    return ret;
}
#endif
