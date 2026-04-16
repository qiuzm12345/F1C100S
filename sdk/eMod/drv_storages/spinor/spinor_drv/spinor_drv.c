/*
*********************************************************************************************************
*                                                    MELIS
*                                    the Easy Portable/Player Develop Kits
*                                            Spinor Driver Module
*
*                                 (c) Copyright 2006-2010, All winners Co,Ld.
*                                             All Rights Reserved
*
* File    : spinor_drv.c
* By      : james
* Version : 1.0.0
* Date    : 2011-05-24
* Descript:
* Update  : date              author         version   notes
*           2011-05-24        james deng     1.0.0     build the file.
*********************************************************************************************************
*/

#include "crc32.h"
#include "mbr.h"
#include "spinor_core.h"
#include "spinor_dev.h"
#include "spinor_acdev.h"
#include "spinor_drv.h"


static __hdle			h_reg;
static __hdle			h_dram_access;
static __spinor_drv_t	spinor_drv;
__spinor_dev_t			*pndev[MAX_PART_COUNT];
static __spinor_acdev_t	acdev;
MBR		mbr;

/********************************************************************************************************
* Function   : cb_spinor_dma_dram_access
* Description:
* Arguments  :
* Return     :
*********************************************************************************************************/
static cb_spinor_dma_dram_access(__u32 cmd, __s32 aux)
{
	__u8 err;

	switch (cmd)
	{
	case CLK_CMD_SCLKCHG_REQ:
		esKRNL_SemPend(spinor_clk_adjust_sem, 0, &err);
		return EPDK_OK;

	case CLK_CMD_SCLKCHG_DONE:
		esKRNL_SemPost(spinor_clk_adjust_sem);
		return EPDK_OK;

	default:
		return EPDK_FAIL;
	}
}

/********************************************************************************************************
* Function   :
* Description:
* Arguments  :
* Return     :
*********************************************************************************************************/
static get_mbr(MBR *mbr)
{
	__u32 i;

	/* get mbr from nor device */
	for (i = 0; i < MBR_COPY_NUM; i++)
	{
		if (spinor_read((MBR_START_ADDRESS + (MBR_SIZE * i)) / 512, MBR_SIZE / 512, mbr) == 0)
		{
			eLIBs_CleanFlushDCacheRegion(mbr, sizeof(MBR));
			if (*(__u32 *)mbr == calc_crc32((__u32 *)mbr + 1, sizeof(MBR) - 4))
			{
				return EPDK_OK;
			}
		}
	}

	return EPDK_FAIL;
}

/********************************************************************************************************
* Function   : spinor_drv_init
* Description: initialize spinor dirver
* Arguments  :
* Return     :
*********************************************************************************************************/
__s32 spinor_drv_init(void)
{
	__inf("init spinor driver\n");
	h_dram_access = esMEM_RegDramAccess(DRAM_DEVICE_NDMA, cb_spinor_dma_dram_access);
	spinor_clk_adjust_sem = esKRNL_SemCreate(1);
	esCFG_GetKeyValue("spi0_para", "g_load_sys_part",(int*)&g_load_sys_part, 1);
	if(1 == g_load_sys_part) {
		eLIBs_printf("g_load_sys_part	= 1\n");
	} else {
		eLIBs_printf("g_load_sys_part	0x%X set to 0\n", g_load_sys_part);
		g_load_sys_part = 0;
	}
	return EPDK_OK;
}

/********************************************************************************************************
* Function   : spinor_drv_exit
* Description:
* Arguments  :
* Return     :
*********************************************************************************************************/
__s32 spinor_drv_exit(void)
{
	__u8 err;

	__inf("exit spinor driver\n");
	if (h_dram_access)
	{
		esMEM_UnRegDramAccess(h_dram_access);
		h_dram_access = 0;
	}

	esKRNL_SemDel(spinor_clk_adjust_sem, OS_DEL_ALWAYS, &err);

	return EPDK_OK;
}

/********************************************************************************************************
* Function   : spinor_drv_open
* Description:
* Arguments  :
* Return     :
*********************************************************************************************************/
__mp* spinor_drv_open(__u32 mid, __u32 mode)
{
	__s32 cpu_sr;

	ENTER_CRITICAL(cpu_sr);
	if (spinor_drv.used)
	{
		__wrn("cannot open spinor, used by someone else\n");
		EXIT_CRITICAL(cpu_sr);
		return (__mp *)0;
	}
	spinor_drv.used = 1;
	EXIT_CRITICAL(cpu_sr);

	spinor_drv.mid  = mid;
	return (__mp *)&spinor_drv;
}

/********************************************************************************************************
* Function   : spinor_drv_close
* Description:
* Arguments  :
* Return     :
*********************************************************************************************************/
__s32 spinor_drv_close(__mp *mp)
{
	__s32 cpu_sr;

	ENTER_CRITICAL(cpu_sr);
	if (!spinor_drv.used)
	{
		EXIT_CRITICAL(cpu_sr);
		return EPDK_FAIL;
	}
	spinor_drv.used = 0;
	EXIT_CRITICAL(cpu_sr);
	return EPDK_OK;
}

/********************************************************************************************************
* Function   : spinor_drv_read
* Description:
* Arguments  :
* Return     :
*********************************************************************************************************/
__u32 spinor_drv_read(void *pdata, __u32 size, __u32 n, __mp *mp)
{
	return 0;
}

/********************************************************************************************************
* Function   : spinor_drv_write
* Description:
* Arguments  :
* Return     :
*********************************************************************************************************/
__u32 spinor_drv_write(const void *pdata, __u32 size, __u32 n, __mp *mp)
{
	return 0;
}

/********************************************************************************************************
* Function   : spinor_drv_ioctrl
* Description:
* Arguments  :
* Return     :
*********************************************************************************************************/

__s32 spinor_drv_ioctrl(__mp *mp, __u32 cmd, __s32 aux, void *pbuffer)
{
	__s32 i;
	//	MBR   mbr;

	switch (cmd)
	{
		case DRV_CMD_PLUGIN:
		{
			__u32 boot_flag;//0: nor启动  1:卡量产加载NOR驱动

			__s32 spinor_partsize = spinor_init();
			eLIBs_printf("spinor partition size is %d\n", spinor_partsize);
			boot_flag = (__u32)pbuffer;

			if(1 != boot_flag) {
				if (spinor_partsize == EPDK_FAIL) {
					__wrn("init spinor failed\n");
					return EPDK_FAIL;
				}

				__inf("init spinor success\n");

				if (get_mbr(&mbr)) {
					__wrn("spinor get mbr failed\n");
					spinor_exit();
					return EPDK_FAIL;
				}

				/* 搜索系统分区 */
				debug("spinor partition count is %u\n", mbr.part_count);
				for (i = 0; i < mbr.part_count; i++)
				{
					__msg("********i=%d**********\n", i);
					pndev[i] = esMEMS_Balloc( sizeof(__spinor_dev_t));
					if (!pndev[i]) {
						__wrn("malloc failed\n");
						goto exit;
					}

					__msg("mbr.array[%d].addrlo=%d\n",i, mbr.array[i].addrlo);
					__msg("mbr.array[%d].lenlo=%d\n", i,mbr.array[i].lenlo);

					pndev[i]->info.secsize   = 512;
					pndev[i]->info.hiddennum = 0;
					pndev[i]->info.headnum   = 2;
					pndev[i]->info.secnum    = 4;
					pndev[i]->offset         = mbr.array[i].addrlo;
					pndev[i]->info.partsize  = mbr.array[i].lenlo;

					/* last part, write enable */
					if (i == mbr.part_count - 1) {
						pndev[i]->info.partsize = spinor_partsize - (SPINOR_LOGICAL_START << 1) - pndev[i]->offset;
					}

					pndev[i]->used = 0;
					eLIBs_strcpy(pndev[i]->major_name, (char *)mbr.array[i].classname);
					eLIBs_strcpy(pndev[i]->minor_name, (char *)mbr.array[i].name);
					__msg("pndev[%d]->offset=%d\n", i,pndev[i]->offset);
					__msg("pndev[%d]->info.partsize=%d\n", i,pndev[i]->info.partsize);
					__msg("pndev[%d]->major_name=%s\n",i,pndev[i]->major_name);
					__msg("pndev[%d]->minor_name=%s\n",i,pndev[i]->minor_name);
				}

				/* 加载用户分区 */
				debug("load user partition\n");

				for(i = mbr.part_count - 1; i >= 0; i--) {
					if((i > 0) || ((i == 0) && (1 == g_load_sys_part))) {
						load_flash_part(i);
					}
				}

				/* 注册分区 */
				for (i = 0; i < mbr.part_count; i++) {
					pndev[i]->h_reg = esDEV_DevReg(pndev[i]->major_name, pndev[i]->minor_name, &spinor_dev_op, (void *)pndev[i]);
					if (!pndev[i]->h_reg) {
						__wrn("register nor partition failed\n");
						goto exit;
					}
					__msg("register nor partition, major name is %s, minor name is %s, start at %u block, size is %uKB\n",
							pndev[i]->major_name, pndev[i]->minor_name, pndev[i]->offset, pndev[i]->info.partsize >> 1);
				}
			}
			/* 挂载用户分区 */
			acdev.used = 0;

			__msg("register user partition\n");
			h_reg = esDEV_DevReg("STORAGE", "SPINOR", &spinor_acdev_op, (void *)&acdev);
			if (!h_reg) {
				__wrn("register user partition failed\n");
				goto exit;
			}

			__msg("spinor driver plugin finish \n");
			spinor_drv.busy = 1;

			//spinor_exit();
			return EPDK_OK;

exit:
			for (i = 0; i < mbr.part_count; i++) {
				if (pndev[i]) {
					if (pndev[i]->h_reg) {
						esDEV_DevUnreg(pndev[i]->h_reg);
						pndev[i]->h_reg = 0;
					}
					esMEMS_Bfree((void*)pndev[i], sizeof(__spinor_dev_t));
					pndev[i] = 0;
				}
			}

			spinor_exit();
			return EPDK_FAIL;
		}

		case DRV_CMD_PLUGOUT:
		{
			for (i = mbr.part_count - 1; i > 0; i--) {
				save_flash_part(i);
			}
			__msg("DRV_CMD_PLUGOUT.........\n");

			for (i = 0; i < mbr.part_count; i++)
			{
				if (pndev[i])
				{
					if (pndev[i]->h_reg)
					{
						esDEV_DevUnreg(pndev[i]->h_reg);
						pndev[i]->h_reg = 0;
					}
					esMEMS_Bfree((void*)pndev[i], sizeof(__spinor_dev_t));
					__here__;

					pndev[i] = 0;
				}
			}
			__here__;
			spinor_exit();
			__here__;
			spinor_drv.busy = 0;
			return EPDK_OK;
		}

		case DRV_CMD_GET_STATUS:
		{
			if (spinor_drv.busy)
				return DRV_STA_BUSY;
			else
				return DRV_STA_FREE;
		}

		default:
			__wrn("invalid command\n");
			return EPDK_FAIL;
	}
}
