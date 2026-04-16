/*
*********************************************************************************************************
*                                                    MELIS
*                                    the Easy Portable/Player Develop Kits
*                                            Spinor Driver Module
*
*                                 (c) Copyright 2006-2010, All winners Co,Ld.
*                                             All Rights Reserved
*
* File    : spinor_acdev.c
* By      : james
* Version : 1.0.0
* Date    : 2011-05-24
* Descript:
* Update  : date              author         version   notes
*           2011-05-24        james deng     1.0.0     build the file.
*********************************************************************************************************
*/

#include "spinor_core.h"
#include "spinor_acdev.h"


/********************************************************************************************************
* Function   : spinor_acdev_open
* Description:
* Arguments  :
* Return     :
*********************************************************************************************************/
static __hdle spinor_acdev_open(void *arg, __u32 mode)
{
	__s32            cpu_sr;
	__spinor_acdev_t *pdev = (__spinor_acdev_t *)arg;

	ENTER_CRITICAL(cpu_sr);
	if (pdev->used)
	{
		__wrn("cannot open spinor, used by someone else\n");
		EXIT_CRITICAL(cpu_sr);
		return 0;
	}
	pdev->used = 1;
	EXIT_CRITICAL(cpu_sr);

	return (__hdle)pdev;
}

/********************************************************************************************************
* Function   : spinor_acdev_close
* Description:
* Arguments  :
* Return     :
*********************************************************************************************************/
static int spinor_acdev_close(__hdle hdev)
{
	__s32            cpu_sr;
	__spinor_acdev_t *pdev = (__spinor_acdev_t *)hdev;

	ENTER_CRITICAL(cpu_sr);
	if (!pdev->used)
	{
		EXIT_CRITICAL(cpu_sr);
		return EPDK_FAIL;
	}
	pdev->used = 0;
	EXIT_CRITICAL(cpu_sr);

	return EPDK_OK;
}

/********************************************************************************************************
* Function   : spinor_acdev_read
* Description:
* Arguments  :
* Return     :
*********************************************************************************************************/
static __u32 spinor_acdev_read(void *pbuffer, __u32 block, __u32 n, __hdle hdev)
{
	debug("spinor_acdev_read called\n");
	return block * n;
}

/********************************************************************************************************
* Function   : spinor_acdev_write
* Description:
* Arguments  :
* Return     :
*********************************************************************************************************/
static __u32 spinor_acdev_write(const void *pbuffer, __u32 block, __u32 n, __hdle hdev)
{
	debug("spinor_acdev_write called\n");
	return block * n;
}

/********************************************************************************************************
* Function   : spinor_acdev_ioctrl
* Description:
* Arguments  :
* Return     :
*********************************************************************************************************/
//#define REG_PC_BASE  (0xf1c20848)
//#define writel(value,reg)	(*(volatile unsigned long *)(reg) = (value))

static __s32 spinor_acdev_ioctrl(__hdle hdev, __u32 cmd, __s32 aux, void *pbuffer)
{
	__blk_dev_rw_attr_t *op = (__blk_dev_rw_attr_t *)pbuffer;

	switch (cmd)
	{
		case DEV_IOC_USR_LOGIC_READ:  /* 读任意扇区的功能 */
		{
			if (spinor_actual_read(op->blk, op->cnt, op->buf))
				return 0;
			return op->cnt;
		}

		case DEV_IOC_USR_LOGIC_WRITE: /* 写任意扇区的功能，写之前必须擦除 */
		{
			if (spinor_actual_write(op->blk, op->cnt, op->buf))
				return 0;
			return op->cnt;
		}

		case DEV_IOC_USR_PHY_ERASE:   /* 擦除整个块的功能 */
		{
			eLIBs_printf("erase.....................\n");
			spinor_bulk_eraser();
			eLIBs_printf("erase.....................1\n");

			break;
		}

		case DEV_IOC_USR_FLUSH_CACHE: /* 将数据写入nor */
		{
			save_flash_part(aux);
			break;
		}

		case DEV_IOC_USR_BLK_ERASE:   /* 擦除一个块 */
		{
			eLIBs_printf("block erase.....................\n");
			spinor_block_eraser(aux);
			eLIBs_printf("block erase.....................1\n");
			break;
		}

		default:
		{
			break;
		}
	}

	return EPDK_OK;
}

__dev_devop_t spinor_acdev_op =
{
	spinor_acdev_open,
	spinor_acdev_close,
	spinor_acdev_read,
	spinor_acdev_write,
	spinor_acdev_ioctrl
};
