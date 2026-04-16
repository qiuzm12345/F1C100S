/*
*********************************************************************************************************
*                                                    MELIS
*                                    the Easy Portable/Player Develop Kits
*                                            Spinor Driver Module
*
*                                 (c) Copyright 2006-2010, All winners Co,Ld.
*                                             All Rights Reserved
*
* File    : spinor_core.c
* By      : james
* Version : 1.0.0
* Date    : 2011-05-11
* Descript:
* Update  : date              author         version   notes
*           2011-05-11        james deng     1.0.0     build the file.
*********************************************************************************************************
*/

#include "spinor_core.h"
#include "mbr.h"
#include "spinor_dev.h"
#include "crc32.h"

__spinor_cmd_set_t spinor_cmd_set [] =
{
    {0x06, 0x04, 0x05, 0x01, 0x03, 0x0B, 0x3b, 0x02, 0x20, 0xD8, 0xC7, 0x13, 0x0C, 0x12, 0x21, 0xDC}
};

__spinor_info_t    spinor_info_set[] =
{
	/* AMIC系列 */
	{"AMIC",    "A25L032",    0x30, 0x00163037, 0x1537, SPINOR_UNIFORM, 256, 32 * 1024,  50000000, 100000000,  0},
	/* SPATION系列 */
	{"SPATION", "S25FL032A",  0x30, 0x00150201, 0xffff, SPINOR_UNIFORM, 256, 32 * 1024,  33000000,  50000000,  0},
	{"SPATION", "S25FL064A",  0x30, 0x00160201, 0xffff, SPINOR_UNIFORM, 256, 64 * 1024,  25000000,  50000000,  0},
	/* ST系列 */
	{"ST",      "M25P32",     0x30, 0x00162020, 0xffff, SPINOR_UNIFORM, 256, 32 * 1024,  33000000,  75000000,  0},
	{"ST",      "M25PX32",    0x30, 0x00167120, 0xffff, SPINOR_UNIFORM, 256, 32 * 1024,  33000000,  75000000,  0},
	{"ST",      "M25P64",     0x30, 0x00172020, 0xffff, SPINOR_UNIFORM, 256, 64 * 1024,  20000000,  50000000,  0},
	{"ST",      "M25PX64",    0x30, 0x00177120, 0xffff, SPINOR_UNIFORM, 256, 64 * 1024,  33000000,  75000000,  0},
	/*PM系列*/
	{"PM",   "PM25LQ032C",    0x30, 0x00469d7f, 0xffff, SPINOR_UNIFORM,  256, 32 * 1024,  10000000,  50000000,  0},
	//zhcai added
	/* MX(旺宏)系列 */
	{"MX",      "MX25L3206E",     0x30, 0x001620c2, 0xffff, SPINOR_UNIFORM, 256, 32 * 1024,  33000000,  86000000,  0},
	{"MX",      "MX25L3206E",     0x30, 0x001720c2, 0xffff, SPINOR_UNIFORM, 256, 64 * 1024,  10000000,  50000000,  0},

	{"GD",      "GD25Q32",     0x30, 0x001640c8, 0xffff, SPINOR_UNIFORM, 256, 32 * 1024,  50000000,  80000000,  0},

	{"W25",      "W25Q64BV",     0x30, 0x001740ef, 0xffff, SPINOR_UNIFORM, 256, 64 * 1024,  50000000,  80000000,  0},
	{"EN",      "EN25Q32B",     0x30, 0x0016301c, 0xffff, SPINOR_UNIFORM, 256, 32 * 1024,  50000000,  80000000,  0},
	/* EON系列 */
	{"EON",     "EN25F32",    0x30, 0x0016311C, 0x151C, SPINOR_UNIFORM, 256, 32 * 1024,  50000000, 100000000,  0},
	{"EON",     "EN25P32",    0x30, 0x0016201C, 0x151C, SPINOR_UNIFORM, 256, 32 * 1024,  66000000, 100000000,  0},
	{"EON",     "EN25P64",    0x30, 0x0017201C, 0x161C, SPINOR_UNIFORM, 256, 64 * 1024,  66000000, 100000000,  0},
	/* WINBOND系列 */
	{"WINBOND", "M25X32",     0x30, 0x001630EF, 0x15EF, SPINOR_UNIFORM, 256, 32 * 1024,  33000000,  50000000,  0},
	{"WINBOND", "M25Q32",     0x30, 0x001640EF, 0x15EF, SPINOR_UNIFORM, 256, 32 * 1024,  50000000,  80000000,  0},
	{"WINBOND", "M25X64",     0x30, 0x001730EF, 0xEFFF, SPINOR_UNIFORM, 256, 64 * 1024,  33000000,  50000000,  0},
	/* ATMEL系列 */
	{"ATMEL",   "AT26DF321",  0x30, 0x0000471F, 0xffff, SPINOR_UNIFORM, 256, 32 * 1024,  33000000,  66000000,  0},
	{"ATMEL",   "AT25DF321",  0x30, 0x0000471F, 0xffff, SPINOR_UNIFORM, 256, 32 * 1024,  33000000,  70000000,  0},
	/* INTEL系列 */
	{"INTEL",   "S33-32",     0x30, 0x00128989, 0xffff, SPINOR_BOTTOM,  256, 32 * 1024,  33000000,  68000000,  0},
	{"INTEL",   "S33-64",     0x30, 0x00138989, 0xffff, SPINOR_UNIFORM,  256, 64 * 1024,  50000000,  80000000,  0},
	/*FM复旦微系列*/
	{"FM",   "FM25W32",     0x30, 0x001628a1, 0xffff, SPINOR_UNIFORM,  256, 32 * 1024,  33000000,  33000000,  0},
	{"FM",   "FM25Q64",     0x30, 0x001740a1, 0xffff, SPINOR_UNIFORM,  256, 64 * 1024,  33000000,  33000000,  0},
	{"FM",   "FM25W128",    0x30, 0x001828a1, 0xffff, SPINOR_UNIFORM,  256, 128 * 1024,  33000000,  33000000,  0},
	/*PUYA系列*/
	{"PS",   "P25Q32H",     0x30, 0x00166085, 0xffff, SPINOR_UNIFORM,  256, 32 * 1024,  50000000,  50000000,  0},
	{"PS",   "P25Q64H",    0x30, 0x00176085, 0xffff, SPINOR_UNIFORM,  256, 64 * 1024,  50000000,  50000000,  0}
};

static ES_FILE         *hfile;
static __spinor_info_t *spinor_info = NULL;
static __bool           spinor_info_flag = 0;//spinor_info指向的结构体是否动态分配的内存

__krnl_event_t *spinor_clk_adjust_sem;

__u32 dirty_flag[MAX_PART_COUNT] = {0};
__s32 g_load_sys_part	= 0;
char  *need_load_part_buffer[MAX_PART_COUNT]	= {NULL};

extern __spinor_dev_t   *pndev[MAX_PART_COUNT];
extern MBR		mbr;

/********************************************************************************************************
* Function   : spinor_detect_basic_info
* Description: detect spinor basic info
* Arguments  :
* Return     :
*********************************************************************************************************/
static __s32 spinor_detect_basic_info(__spinor_info_t **spinor_info)
{
	__u32 rdid;
	__u32 rems;
	__u32 i, cnt = sizeof(spinor_info_set)/sizeof(__spinor_info_t);

	if (spinor_read_rdid(&rdid))
	{
		__wrn("get spinor rdid failed\n");
		return EPDK_FAIL;
	}
	__msg("spinor read rdid =%x\n",rdid);
#if 0
	if (spinor_read_rems(&rems))
	{
		__wrn("get spinor rems failed\n");
		return EPDK_FAIL;
	}

	debug("spinor rdid is 0x%08x, rems is %x\n", rdid, rems);
#endif

	do{//read nor info from config script first
		__s32 ret;
		__u32 spinor_num;
		__s32 i;
		__u32 cfg_rdid;
		__u32 cfg_freq_read;
		__u32 cfg_freq;
		__u32 cfg_capaticy;
		char name[32];
		__spinor_info_t* pnor_info;

		spinor_info_flag = 0;
		spinor_num = 0;
		ret = esCFG_GetKeyValue("spinor_para", "spinor_patten_num", (int *)&spinor_num, 1);
		if(ret != 0){
			__wrn("get spinor_patten_num failed\n");
			break;
		}

		for(i = 0 ; i < spinor_num ; i++)
		{
			eLIBs_sprintf(name, "spinor%d", i);
			ret = esCFG_GetKeyValue(name, "rdid", (int *)&cfg_rdid, 1);
			if(ret != 0){
				__wrn("get rdid failed\n");
				continue;
			}

			if(cfg_rdid != rdid)
			{
				continue;
			}

			ret = esCFG_GetKeyValue(name, "freq_read", (int *)&cfg_freq_read, 1);
			if(ret != 0){
				__wrn("get freq_read failed\n");
				continue;
			}

			ret = esCFG_GetKeyValue(name, "freq", (int *)&cfg_freq, 1);
			if(ret != 0){
				__wrn("get freq failed\n");
				continue;
			}

			ret = esCFG_GetKeyValue(name, "capaticy", (int *)&cfg_capaticy, 1);
			if(ret != 0){
				__wrn("get freq failed\n");
				continue;
			}

			pnor_info = esMEMS_Balloc(sizeof(__spinor_info_t));
			if(!pnor_info)
			{
				__wrn("esMEMS_Balloc fail...\n");
				break;
			}
			eLIBs_memset(pnor_info, 0, sizeof(__spinor_info_t));
			pnor_info->RDID_ID = cfg_rdid;
			pnor_info->freq_read= cfg_freq_read;
			pnor_info->freq = cfg_freq;
			pnor_info->capaticy = cfg_capaticy*1024;
			spinor_info_flag = 1;

			*spinor_info = pnor_info;

			return EPDK_OK;

		}

	}while(0);

	// if it is not match infor read from script ,  search info from spinor_info_set
	for (i = 0; i < cnt; i++)
	{
		if (spinor_info_set[i].RDID_ID == rdid)
		{
			__inf("successfully find one spinor\n");
			__inf("manufactory is %s, pattern is %s\n", spinor_info_set[i].factory, spinor_info_set[i].pattern);
			__inf("spinor store struct is %d\n", spinor_info_set[i].store_struct);
			__inf("spinor page size is %d, capacity is %dMB\n", spinor_info_set[i].page_size, spinor_info_set[i].capaticy >> 13);
			__inf("spinor frequency is %uMHz, read frequency is %uMHz\n",
				spinor_info_set[i].freq / 1000000, spinor_info_set[i].freq_read / 1000000);

			*spinor_info = &spinor_info_set[i];

			return EPDK_OK;
		}
	}

	eLIBs_printf("this spinor is not support, rdid is 0x%x, rems is 0x%x", rdid, rems);
	eLIBs_printf("cannot find spinor information\n");
	return EPDK_FAIL;
}

/********************************************************************************************************
* Function   : spinor_wren
* Description: write enable
* Arguments  :
* Return     :
*********************************************************************************************************/
static __s32 spinor_wren(void)
{
	__u8 sdata[4] = {0};
	__spi_dev_set_xfer_t spi_xfer;

	sdata[0] = spinor_cmd_set[spinor_info->cmd_index].WREN;
	spi_xfer.tx_addr   = sdata;
	spi_xfer.tx_count  = 1;
	spi_xfer.rx_addr   = NULL;
	spi_xfer.rx_count  = 0;
	spi_xfer.work_mode = SPINOR_WORK_MODE;
	spi_xfer.work_clk  = spinor_info->freq;
	spi_xfer.work_slot = SPINOR_CHIP_SELECT;
	spi_xfer.reserved  = NULL;

	if (eLIBs_fioctrl(hfile, SPI_DEV_CMD_MASTER_RW, 0, &spi_xfer))
	{
		return EPDK_FAIL;
	}

	return EPDK_OK;
}

/********************************************************************************************************
* Function   : spinor_rdsr
* Description: read status register
* Arguments  :
* Return     :
*********************************************************************************************************/
static __s32 spinor_rdsr(__u32 *status)
{
	__u8 sdata[4] = {0};
	__spi_dev_set_xfer_t spi_xfer;

	*status = 0;
	sdata[0] = spinor_cmd_set[spinor_info->cmd_index].RDSR;
	spi_xfer.tx_addr   = sdata;
	spi_xfer.tx_count  = 1;
	spi_xfer.rx_addr   = status;
	spi_xfer.rx_count  = 1;
	spi_xfer.work_mode = SPINOR_WORK_MODE;
	spi_xfer.work_clk  = spinor_info->freq;
	spi_xfer.work_slot = SPINOR_CHIP_SELECT;
	spi_xfer.reserved  = NULL;

	if (eLIBs_fioctrl(hfile, SPI_DEV_CMD_MASTER_RW, 0, &spi_xfer))
	{
		return EPDK_FAIL;
	}

	return EPDK_OK;
}

/********************************************************************************************************
* Function   : spinor_pp
* Description: page program
* Arguments  :
*	page_addr 块设备里面的地址
*   len 必须设为SPINOR_PAGE_SIZE
* Return     :
*********************************************************************************************************/
static __s32 spinor_page_program(__u32 page_addr, void *buf, __u32 len)
{
	__u8  sdata[261] = {0};
	__u32 status;
	__u32 i;
	__spi_dev_set_xfer_t spi_xfer;

	if (spinor_wren())
	{
		return EPDK_FAIL;
	}

	if(page_addr < 0x1000000) //16M bytes
	{
		sdata[0] = spinor_cmd_set[spinor_info->cmd_index].PP;
		sdata[1] = (page_addr >> 16) & 0xff;
		sdata[2] = (page_addr >> 8 ) & 0xff;
		sdata[3] =  page_addr        & 0xff;
		eLIBs_memcpy((void *)(sdata + 4), buf, len);
		spi_xfer.tx_count  = len + 4;
	}
	else
	{
		sdata[0] = spinor_cmd_set[spinor_info->cmd_index].PP4B;
		sdata[1] = (page_addr >> 24) & 0xff;
		sdata[2] = (page_addr >> 16) & 0xff;
		sdata[3] = (page_addr >> 8 ) & 0xff;
		sdata[4] =  page_addr        & 0xff;
		eLIBs_memcpy((void *)(sdata + 5), buf, len);
		spi_xfer.tx_count  = len + 5;
	}

	spi_xfer.tx_addr   = sdata;
	spi_xfer.rx_addr   = 0;
	spi_xfer.rx_count  = 0;
	spi_xfer.work_mode = SPINOR_WORK_MODE;
	spi_xfer.work_clk  = spinor_info->freq;
	spi_xfer.work_slot = SPINOR_CHIP_SELECT;
	spi_xfer.reserved  = NULL;

	if (eLIBs_fioctrl(hfile, SPI_DEV_CMD_MASTER_RW, 0, &spi_xfer))
	{
		__wrn("SPI_DEV_CMD_MASTER_RW fail\n");
		return EPDK_FAIL;
	}

	do
	{
		if (spinor_rdsr(&status))
		{
			return EPDK_FAIL;
		}

		for (i = 0; i < 100; i++)
			;
	} while (status & 0x01);

	return EPDK_OK;
}

static __s32 read(__u32 start_block, __u32 nblock, void *pbuf, __u8 cmd, __u32 freq)
{
	__u32 page_addr;
	__u32 temp_offset = 0;
	__u32 temp_cnt;
	__u8  sdata[5] = {0};
	void  *temp_buf;
	__u32 rx_cnt;

	__spi_dev_set_xfer_t spi_xfer;

	while (nblock)
	{
		if (nblock > 127)
		{
			temp_cnt = 127;
		}
		else
		{
			temp_cnt = nblock;
		}

		page_addr = (start_block + temp_offset) * SYSTEM_PAGE_SIZE;

		if(((start_block + temp_offset) < 32768) && ((start_block + temp_offset + temp_cnt) > 32768))
		{
			temp_cnt = 32768 - (start_block + temp_offset);
		}

		if((start_block + temp_offset) < 32768)
		{
			sdata[0] = cmd;
			sdata[1] = (page_addr >> 16) & 0xff;
			sdata[2] = (page_addr >>  8) & 0xff;
			sdata[3] =  page_addr        & 0xff;
			spi_xfer.tx_count  = 4;
		}
		else
		{
			if(cmd == spinor_cmd_set[spinor_info->cmd_index].READ)
			{
				sdata[0] = spinor_cmd_set[spinor_info->cmd_index].READ4B ;
			}
			else if(cmd == spinor_cmd_set[spinor_info->cmd_index].FAST_READ)
			{
				sdata[0] = spinor_cmd_set[spinor_info->cmd_index].FAST_READ4B ;
			}
			else
			{
				sdata[0] = cmd;
			}
			sdata[1] = (page_addr >> 24) & 0xff;
			sdata[2] = (page_addr >> 16) & 0xff;
			sdata[3] = (page_addr >>  8) & 0xff;
			sdata[4] =  page_addr        & 0xff;
			spi_xfer.tx_count  = 5;
		}

		rx_cnt    = temp_cnt * SYSTEM_PAGE_SIZE;
		temp_buf = (__u8 *)pbuf + (temp_offset * SYSTEM_PAGE_SIZE);

		spi_xfer.tx_addr   = sdata;
		spi_xfer.rx_addr   = temp_buf;
		spi_xfer.rx_count  = rx_cnt;
		spi_xfer.work_mode = SPINOR_WORK_MODE;
		spi_xfer.work_clk  = freq;
		spi_xfer.work_slot = SPINOR_CHIP_SELECT;
		spi_xfer.reserved  = NULL;

		if (eLIBs_fioctrl(hfile, SPI_DEV_CMD_MASTER_RW, 0, &spi_xfer))
		{
			__wrn("spinor send command failed\n");
			return EPDK_FAIL;
		}

		nblock      -= temp_cnt;
		temp_offset += temp_cnt;
	}

	return EPDK_OK;
}

/********************************************************************************************************
* Function   : spinor_init
* Description: init spinor
* Arguments  :
* Return     :   total sector num of spinor flash
*********************************************************************************************************/
__s32 spinor_init(void)
{
	hfile = eLIBs_fopen("b:\\BUS\\SPI0", "r+");
	if (!hfile) {
		__wrn("open spi dev failed\n");
		return EPDK_FAIL;
	}

	if (spinor_detect_basic_info(&spinor_info)) {
		return EPDK_FAIL;
	}

	return spinor_info->capaticy >> 2;	//For capaticy unit is Mbit , ( capaticy Mbit>>8)->(capaticy /8)MBYTE -> (capaticy*1024K/8)Mbyte ->((capaticy*1024/512)/8)sector->(capaticy >> 2)sector
}

/********************************************************************************************************
* Function   : spinor_exit
* Description: exit spinor
* Arguments  :
* Return     :
*********************************************************************************************************/
__s32 spinor_exit(void)
{
	__u32 i = 0;

	if (hfile) {
		eLIBs_fclose(hfile);
		hfile = NULL ;
	}

	if(spinor_info_flag && spinor_info) {
		esMEMS_Bfree(spinor_info, sizeof(__spinor_info_t));
		spinor_info = NULL;
		spinor_info_flag = 0;
	}

	for(i = 0; i < mbr.part_count; i ++) {
		if(need_load_part_buffer[i]) {
			esMEMS_Pfree(need_load_part_buffer[i], (pndev[i]->info.partsize) >> 1);
		}
	}
	return EPDK_OK;
}

/********************************************************************************************************
* Function   : spinor_read
* Description:
* Arguments  :
*   start_block 启始页，以系统页大小计算
*   nblock 读取多少个页
* Return     :
*********************************************************************************************************/
__s32 spinor_read(__u32 start_block, __u32 nblock, void *pbuf)
{
    __u8 cmd;
    __u32 mode = eLIBs_fioctrl(hfile, SPI_DEV_CMD_CHECK_DUAL, 0, pbuf);
    start_block += (SPINOR_LOGICAL_START << 1);
    if (mode)
    {
        cmd = spinor_cmd_set[spinor_info->cmd_index].FAST_READ_DUAL_OUT;//dual output
    }
    else
    {
        cmd = spinor_cmd_set[spinor_info->cmd_index].READ;//stand
    }

    if (read(start_block, nblock, pbuf, cmd, spinor_info->freq_read))
    {
        return EPDK_FAIL;
    }

	return EPDK_OK;
}

/********************************************************************************************************
* Function   : spinor_write
* Description:
* Arguments  :
*   start_block 启始页，以系统页大小计算
*   nblock 写入多少个页
* Return     :
*********************************************************************************************************/
__s32 spinor_write(__u32 start_block, __u32 nblock, void *pbuf)
{
	__u32 page_addr = (start_block + (SPINOR_LOGICAL_START << 1)) * SYSTEM_PAGE_SIZE;
	__u32 page_cnt  = nblock * NPAGE_IN_1SYSPAGE;
	__u32 i         = 0;

	for (; i < page_cnt; i++)
	{
		if (spinor_page_program(page_addr + SPINOR_PAGE_SIZE * i, (void *)((__u8 *)pbuf + SPINOR_PAGE_SIZE * i), SPINOR_PAGE_SIZE))
			return EPDK_FAIL;
	}

	return EPDK_OK;
}

/********************************************************************************************************
* Function   : spinor_virtual_read
* Description:
* Arguments  :
*   start_block 启始页，以系统页大小计算
*   nblock 读取多少个页
* Return     :
*********************************************************************************************************/
__s32 spinor_virtual_read(__u32 start_block, __u32 nblock, void *pbuf)
{
	__u32 i = mbr.part_count - 1;

	for(i = mbr.part_count - 1; i > 0; ) {
		if(start_block >= pndev[i]->offset) {
			break;
		}
		i --;
	}
	//__inf("vfs read block %d, located in part[%d]\n", start_block, i);
	if((i == 0) && (0 == g_load_sys_part)) {
		return spinor_read(start_block, nblock, pbuf);
	}

	if( need_load_part_buffer[i] == NULL) {
		return EPDK_FAIL;
	}

	eLIBs_memcpy(pbuf, need_load_part_buffer[i] + ((start_block - pndev[i]->offset) << 9), nblock << 9);

	return EPDK_OK;
}

/********************************************************************************************************
* Function   : spinor_virtual_write
* Description:
* Arguments  :
*   start_block 启始页，以系统页大小计算
*   nblock 写入多少个页
* Return     :
*********************************************************************************************************/
__s32 spinor_virtual_write(__u32 start_block, __u32 nblock, void *pbuf)
{
	__u32 partition_num = mbr.part_count - 1;

	for(partition_num = mbr.part_count - 1; partition_num > 0; ) {
		if(start_block >= pndev[partition_num]->offset) {
			break;
		}
		partition_num --;
	}
	__inf("vfs write block %d, located in part[%d]\n", start_block, i);
	if(0 == partition_num) {
		return EPDK_OK;
	}

	if( need_load_part_buffer[partition_num] == NULL) {
		return EPDK_FAIL;
	}

	//for dirty
	{
		__u32 bytes_num	= nblock << 9;
		__u32 i = 0;
		char* padd_src	= pbuf;
		char* padd_dest	= need_load_part_buffer[partition_num] + ((start_block - pndev[partition_num]->offset) << 9);

		for(i = 0; i < bytes_num; i ++)
		{
			if(padd_dest[i] != padd_src[i])
			{
				padd_dest[i] = padd_src[i];
				dirty_flag[partition_num] = 1;
			}
		}
	}
	//eLIBs_memcpy(need_load_part_buffer[i] + ((start_block - pndev[i]->offset) << 9), pbuf, nblock << 9);
	return EPDK_OK;


}

/********************************************************************************************************
* Function   : spinor_actual_read
* Description:
* Arguments  :
*   start_block 启始页，以系统页大小计算
*   nblock 读取多少个页
* Return     :
*********************************************************************************************************/
__s32 spinor_actual_read(__u32 start_block, __u32 nblock, void *pbuf)
{
	return read(start_block, nblock, pbuf, spinor_cmd_set[spinor_info->cmd_index].READ, spinor_info->freq_read);
}

/********************************************************************************************************
* Function   : spinor_actual_write
* Description:
* Arguments  :
*   start_block 启始页，以系统页大小计算
*   nblock 写入多少个页
* Return     :
*********************************************************************************************************/
__s32 spinor_actual_write(__u32 start_block, __u32 nblock, void *pbuf)
{
	__u32 page_addr = start_block * SYSTEM_PAGE_SIZE;
	__u32 page_cnt  = nblock * NPAGE_IN_1SYSPAGE;
	__u32 i         = 0;

	for (; i < page_cnt; i++)
	{
		if (spinor_page_program(page_addr + (SPINOR_PAGE_SIZE * i), (void *)((__u8 *)pbuf + (SPINOR_PAGE_SIZE * i)), SPINOR_PAGE_SIZE)) {
			__wrn("write flash fail====================\n");
			return EPDK_FAIL;
		}

	}

	return EPDK_OK;
}

/********************************************************************************************************
* Function   : spinor_fast_read
* Description:
* Arguments  :
*   start_block 启始页，以系统页大小计算
*   nblock 读取多少个页
* Return     :
*********************************************************************************************************/
__s32 spinor_fast_read(__u32 start_block, __u32 nblock, void *pbuf)
{
	return read(start_block, nblock, pbuf, spinor_cmd_set[spinor_info->cmd_index].FAST_READ, spinor_info->freq);
}

/********************************************************************************************************
* Function   : spinor_block_eraser
* Description:
* Arguments  :
* Return     :
*********************************************************************************************************/
__s32 spinor_block_eraser(__u32 block)
{
	__u32 block_addr = block * SPINOR_SECTOR_SIZE;
	__u8  sdata[5]   = {0};
	__u32 status     = 0;
	__u32 i          = 0;

	__spi_dev_set_xfer_t spi_xfer;

	debug("spinor_block_eraser: block = %u\n", block);
	if (spinor_wren()) {
		return EPDK_FAIL;
	}

	if(block < 256)
	{
		sdata[0] = spinor_cmd_set[spinor_info->cmd_index].BE;
		sdata[1] = (block_addr >> 16) & 0xff;
		sdata[2] = (block_addr >>  8) & 0xff;
		sdata[3] =  block_addr        & 0xff;
		spi_xfer.tx_count  = 4;
	}
	else
	{
		sdata[0] = spinor_cmd_set[spinor_info->cmd_index].BE4B;
		sdata[1] = (block_addr >> 24) & 0xff;
		sdata[2] = (block_addr >> 16) & 0xff;
		sdata[3] = (block_addr >>  8) & 0xff;
		sdata[4] =  block_addr        & 0xff;
		spi_xfer.tx_count  = 5;
	}

	spi_xfer.tx_addr   = sdata;
	spi_xfer.rx_addr   = NULL;
	spi_xfer.rx_count  = 0;
	spi_xfer.work_mode = SPINOR_WORK_MODE;
	spi_xfer.work_clk  = spinor_info->freq;
	spi_xfer.work_slot = SPINOR_CHIP_SELECT;
	spi_xfer.reserved  = NULL;

	__msg("spi_xfer.work_clk=%d\n", spi_xfer.work_clk);
	if (eLIBs_fioctrl(hfile, SPI_DEV_CMD_MASTER_RW, 0, &spi_xfer))
	{
		return EPDK_FAIL;
	}

	do
	{
		if (spinor_rdsr(&status))
			return EPDK_FAIL;
		for (; i < 100; i++)
			;
	} while (status & 0x01);

	return EPDK_OK;
}

/********************************************************************************************************
* Function   : spinor_bulk_eraser
* Description:
* Arguments  :
* Return     :
*********************************************************************************************************/
__s32 spinor_bulk_eraser(void)
{
	__u8  sdata[4] = {0};
	__u32 status   = 0;
	__u32 i        = 0;

	__spi_dev_set_xfer_t spi_xfer;
	if (spinor_wren()) {
		return EPDK_FAIL;
	}
	sdata[0] = spinor_cmd_set[spinor_info->cmd_index].CE;
	spi_xfer.tx_addr   = sdata;
	spi_xfer.tx_count  = 1;
	spi_xfer.rx_addr   = NULL;
	spi_xfer.rx_count  = 0;
	spi_xfer.work_mode = SPINOR_WORK_MODE;
	spi_xfer.work_clk  = spinor_info->freq;
	spi_xfer.work_slot = SPINOR_CHIP_SELECT;
	spi_xfer.reserved  = NULL;

	if (eLIBs_fioctrl(hfile, SPI_DEV_CMD_MASTER_RW, 0, &spi_xfer)) {
		return EPDK_FAIL;
	}

	do {
		if (spinor_rdsr(&status))
			return EPDK_FAIL;
		for (; i < 100; i++)
			;
	} while (status & 0x01);

	return EPDK_OK;
}

/********************************************************************************************************
* Function   : spinor_read_rdid
* Description: read spinor rdid(Read Identification (RDID))
* Arguments  :
* Return     :
*********************************************************************************************************/
__s32 spinor_read_rdid(__u32 *rdid)
{
	__u8 sdata[4] = {0};
	__spi_dev_set_xfer_t spi_xfer;

	*rdid = 0;
	sdata[0] = SPINOR_RDID_CMD;
	spi_xfer.tx_addr   = sdata;
	spi_xfer.tx_count  = 1;
	spi_xfer.rx_addr   = rdid;
	spi_xfer.rx_count  = 3;
	spi_xfer.work_mode = SPINOR_WORK_MODE;
	spi_xfer.work_clk  = SPINOR_WORK_CLK_RATE; /* use default frequency */
	spi_xfer.work_slot = SPINOR_CHIP_SELECT;
	spi_xfer.reserved  = NULL;

	if (eLIBs_fioctrl(hfile, SPI_DEV_CMD_MASTER_RW, 0, &spi_xfer)) {
		return EPDK_FAIL;
	}

	return EPDK_OK;
}

/********************************************************************************************************
* Function   : spinor_read_rems
* Description: read spinor rems(Read Electronic Manufacturer ID)
* Arguments  :
* Return     :
*********************************************************************************************************/
__s32 spinor_read_rems(__u32 *rems)
{
	__u8 sdata[4] = {0};
	__spi_dev_set_xfer_t spi_xfer;

	*rems = 0;
	sdata[0] = SPINOR_REMS_CMD;
	spi_xfer.tx_addr   = sdata;
	spi_xfer.tx_count  = 1;
	spi_xfer.rx_addr   = rems;
	spi_xfer.rx_count  = 2;
	spi_xfer.work_mode = SPINOR_WORK_MODE;
	spi_xfer.work_clk  = SPINOR_WORK_CLK_RATE; /* use default frequency */
	spi_xfer.work_slot = SPINOR_CHIP_SELECT;
	spi_xfer.reserved  = NULL;

	if (eLIBs_fioctrl(hfile, SPI_DEV_CMD_MASTER_RW, 0, &spi_xfer))
	{
		return EPDK_FAIL;
	}

	return EPDK_OK;
}

/********************************************************************************************************
* Function   : load_user_part
* Description: 加载用户分区( udisk)
* Arguments  :
* Return     :
*********************************************************************************************************/
__s32  load_flash_part(__u32 part_num)
{
	__s32 ret;

	__msg("********load flash part[%d] begin************\n", part_num);

	need_load_part_buffer[part_num] = esMEMS_Palloc( (pndev[part_num]->info.partsize) >> 1, 0);
	if (!need_load_part_buffer[part_num]) {
		__wrn("malloc failed\n");
		return EPDK_FAIL;
	}

	ret = spinor_read(pndev[part_num]->offset, pndev[part_num]->info.partsize, need_load_part_buffer[part_num]);

	__msg("user_part_start=%d\n", pndev[part_num]->offset);
	__msg("user_part_size=%d\n", pndev[part_num]->info.partsize);

	if (EPDK_FAIL == ret) {
		__wrn("read data from user partition failed, clear user data...\n");
		eLIBs_memset(need_load_part_buffer[part_num], 0xff, pndev[part_num]->info.partsize * SYSTEM_PAGE_SIZE);
		return EPDK_FAIL;
	}

	dirty_flag[part_num] = 0;
	__wrn("********load flash part[%d] end************\n", part_num);
	return EPDK_OK;
}

/********************************************************************************************************
* Function   : save_user_part
* Description: 回刷用户分区
* Arguments  :
* Return     :
*********************************************************************************************************/
__s32  save_flash_part(__u32 part_num)
{
	__u32 start_block = 0;
	__u32 i = 0, total64k = 0;
	__u32 start_real_block	= 0;
	__u32 clean_64k_start	= 0;
	__u32 clean_block_start	= 0;
	__u8 *tmpbuffer	= NULL;
	__u32 page_addr = 0;
	__u32 page_cnt  = 0;
	__s32 result	= EPDK_OK;
	__u8  err;

	if(part_num == 0) 
	{
		/*return EPDK_OK;*/
		/*in the old code part_num=0 represent udisk,   but now the last part represent udisk*/
		part_num	= mbr.part_count - 1;
	}
	__wrn("********save flash part begin************\n");
	__wrn("SPINOR_LOGICAL_START=%d\n", SPINOR_LOGICAL_START);
	__wrn("start_block=%d\n", start_block);
	__wrn("part[%d] start = %d\n", part_num, pndev[part_num]->offset);
	__wrn("part[%d] size  = %d\n", part_num, pndev[part_num]->info.partsize);

	if(part_num >= mbr.part_count) 
	{
		return EPDK_FAIL;
	}

	if(0 == dirty_flag[part_num])
	{
		return EPDK_OK;
	}


	start_block = pndev[part_num]->offset;
	esKRNL_SemPend(spinor_clk_adjust_sem, 0, &err);

	start_real_block	= start_block + (SPINOR_LOGICAL_START << 1);//add boot0+boot1 offset
	clean_64k_start		= start_real_block >> 7;
	total64k			= ((start_real_block + pndev[part_num]->info.partsize + 127) >> 7) - clean_64k_start;

	clean_block_start	= clean_64k_start * 128;
	page_addr			= clean_block_start * SYSTEM_PAGE_SIZE;

	page_cnt			= total64k * 128 * NPAGE_IN_1SYSPAGE;

	//1.backup flash data
	tmpbuffer	= esMEMS_Palloc(total64k * 64, 0);
	if(NULL == tmpbuffer) {
		esKRNL_SemPost(spinor_clk_adjust_sem);
		__msg("midfs bf request failed [%dK]\n", total64k * 64);
		return EPDK_FAIL;
	}
	eLIBs_memset(tmpbuffer, 0xFF, total64k * 64 * 1024);
	if (read(clean_block_start, total64k*128, tmpbuffer, spinor_cmd_set[spinor_info->cmd_index].READ, spinor_info->freq_read)) {
		if(tmpbuffer) {
			esMEMS_Pfree(tmpbuffer, total64k * 64);
		}
		esKRNL_SemPost(spinor_clk_adjust_sem);
		__msg("backup tmpdata failed!\n");
		return EPDK_FAIL;
	}
	//2.change data to temperory buffer
	eLIBs_memcpy((tmpbuffer + (start_real_block - clean_block_start) * SYSTEM_PAGE_SIZE), need_load_part_buffer[part_num], (pndev[part_num]->info.partsize) * SYSTEM_PAGE_SIZE);

	//3.erase flash before write
	for( i = 0; i < total64k; i ++) {
		spinor_block_eraser(clean_64k_start + i);
	}

	//4.write to flash
	result	= EPDK_OK;
	for (i = 0; i < page_cnt; i++) {
		if (spinor_page_program(page_addr + SPINOR_PAGE_SIZE * i, (void *)(tmpbuffer + SPINOR_PAGE_SIZE * i), SPINOR_PAGE_SIZE)) {
			result	= EPDK_FAIL;
			break;
		}
	}
	if(tmpbuffer) {
		esMEMS_Pfree(tmpbuffer, total64k * 64);
	}

	esKRNL_SemPost(spinor_clk_adjust_sem);

	__wrn("********save flash part end************\n");

	return result;
}



