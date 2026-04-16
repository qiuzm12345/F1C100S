/*
*********************************************************************************************************
*                                                    MELIS
*                                    the Easy Portable/Player Develop Kits
*                                            Spinor Driver Module
*
*                                 (c) Copyright 2006-2010, All winners Co,Ld.
*                                             All Rights Reserved
*
* File    : spinor_dev.c
* By      : james
* Version : 1.0.0
* Date    : 2011-05-24
* Descript:
* Update  : date              author         version   notes
*           2011-05-24        james deng     1.0.0     build the file.
*********************************************************************************************************
*/

#include "spinor_core.h"
#include "spinor_drv.h"
#include "spinor_dev.h"

/********************************************************************************************************
* Function   : spinor_dev_open
* Description: 
* Arguments  : 
* Return     : 
*********************************************************************************************************/
static __hdle spinor_dev_open(void *arg, __u32 mode)
{
    __s32          cpu_sr;
    __spinor_dev_t *pndev = (__spinor_dev_t *)arg;

    ENTER_CRITICAL(cpu_sr);
    if (pndev->used)
    {
        __wrn("cannot open spinor, used by someone else\n");
        EXIT_CRITICAL(cpu_sr);
        return 0;
    }
    pndev->used = 1;
    EXIT_CRITICAL(cpu_sr);
    
    return (__hdle)pndev;
}

/********************************************************************************************************
* Function   : spinor_dev_close
* Description: 
* Arguments  : 
* Return     : 
*********************************************************************************************************/
static int spinor_dev_close(__hdle hdev)
{
	__s32          cpu_sr;
	__spinor_dev_t *pndev = (__spinor_dev_t *)hdev;

	ENTER_CRITICAL(cpu_sr);
	if (!pndev->used)
	{
		ENTER_CRITICAL(cpu_sr);
		return EPDK_FAIL;
	}
	pndev->used = 0;
	EXIT_CRITICAL(cpu_sr);

	return EPDK_OK;
}


/********************************************************************************************************
* Function   : spinor_dev_read
* Description: 
* Arguments  : 
* Return     : 
*********************************************************************************************************/
static __u32 spinor_dev_read(void *pbuffer, __u32 block, __u32 n, __hdle hdev)
{
	__u8           err;
	__spinor_dev_t *pndev = (__spinor_dev_t *)hdev;

#if 0
    if(0 == eLIBs_strcmp("UDISK", pndev->minor_name))
    {
        __wrn("pndev->major_name=%s\n", pndev->major_name);
        __wrn("pndev->minor_name=%s\n", pndev->minor_name);
        __wrn("pndev->offset=%d\n", pndev->offset);
        __wrn("pndev->info.partsize=%d\n", pndev->info.partsize);
        __wrn("block=%d\n", block);
        __wrn("n=%d\n", n);    
    }
#endif
    
	esKRNL_SemPend(spinor_clk_adjust_sem, 0, &err);
	if (block     >=  pndev->info.partsize)
	{
		__wrn("out of device capacity\n");
		goto exit;
	}

	if (block + n > pndev->info.partsize)
	{
		__wrn("out of device capacity\n");
        __wrn("pndev->major_name=%s\n", pndev->major_name);
        __wrn("pndev->minor_name=%s\n", pndev->minor_name);
        __wrn("pndev->offset=%d\n", pndev->offset);
        __wrn("pndev->info.partsize=%d\n", pndev->info.partsize);
        __wrn("block=%d\n", block);
        __wrn("n=%d\n", n);   
		n = pndev->info.partsize - block;
	}

	block += pndev->offset;
	if (spinor_virtual_read(block, n, pbuffer))
		goto exit;

	esKRNL_SemPost(spinor_clk_adjust_sem);
	return n;

exit:
	esKRNL_SemPost(spinor_clk_adjust_sem);
	return 0;
}

/********************************************************************************************************
* Function   : spinor_dev_write
* Description: 
* Arguments  : 
* Return     : 
*********************************************************************************************************/
static __u32 spinor_dev_write(const void *pbuffer, __u32 block, __u32 n, __hdle hdev)
{
	__u8           err;
	__spinor_dev_t *pndev = (__spinor_dev_t *)hdev;

	esKRNL_SemPend(spinor_clk_adjust_sem, 0, &err);

#if 0
    if(0 == eLIBs_strcmp("UDISK", pndev->minor_name))
    {
        __wrn("pndev->major_name=%s\n", pndev->major_name);
        __wrn("pndev->minor_name=%s\n", pndev->minor_name);
        __wrn("pndev->offset=%d\n", pndev->offset);
        __wrn("pndev->info.partsize=%d\n", pndev->info.partsize);
        __wrn("block=%d\n", block);
        __wrn("n=%d\n", n);    
    }  
#endif
    
	if (block     >=  pndev->info.partsize)
	{
		__wrn("out of device capacity\n");
		goto exit;
	}   
    
	if (block + n > pndev->info.partsize)
	{
		__wrn("out of device capacity\n");
        __wrn("pndev->major_name=%s\n", pndev->major_name);
        __wrn("pndev->minor_name=%s\n", pndev->minor_name);
        __wrn("pndev->offset=%d\n", pndev->offset);
        __wrn("pndev->info.partsize=%d\n", pndev->info.partsize);
        __wrn("block=%d\n", block);
        __wrn("n=%d\n", n);   
		n = pndev->info.partsize - block;
	}

	block += pndev->offset;
	if (spinor_virtual_write(block, n, (void *)pbuffer))
		goto exit;

	esKRNL_SemPost(spinor_clk_adjust_sem);
	return n;

exit:
	esKRNL_SemPost(spinor_clk_adjust_sem);
	return 0;
}

/********************************************************************************************************
* Function   : spinor_dev_ioctrl
* Description: 
* Arguments  : 
* Return     : 
*********************************************************************************************************/
static __s32 spinor_dev_ioctrl(__hdle hdev, __u32 cmd, __s32 aux, void *pbuffer)
{
	__spinor_dev_t *pndev = (__spinor_dev_t *)hdev;
	switch (cmd)
	{
		case DEV_CMD_GET_INFO:
		{
			if (!pbuffer)
				return EPDK_FAIL;
			*((__dev_blkinfo_t *)pbuffer) = pndev->info;
			return EPDK_OK;
		}
		case DEV_CMD_GET_STATUS:
			return EPDK_OK;
		default:
			return EPDK_OK;
	}
}

__dev_devop_t spinor_dev_op =
{
	spinor_dev_open,
	spinor_dev_close,
	spinor_dev_read,
	spinor_dev_write,
	spinor_dev_ioctrl
};
