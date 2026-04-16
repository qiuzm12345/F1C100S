/*
****************************************************************************************************
*                                               MELIS
*                               the Easy Portable/Player Develop Kits
*                                           SDMMC Driver
*
*                           (c) Copyright 2011-2014, All winners Co,Ld.
*                                       All Rights Reserved
*
* File    : sd_dev.c
* By      : james.deng
* Version : 1.0.0
* Date    : 2011-11-30
* Descript: 
* Update  : <date>          <author>            <version>           <notes>
*           2011-11-30      james.deng          1.0.0               build the file.
****************************************************************************************************
*/

#include "sd_i.h"


// 32KB
#define ALIGN_READ_BLK_CNT              64
#define WR_BLK_CNT_PER_TIME             (256)
#define	DEBUG_READ_WRITE
static __u32	wr_counter = 0, rd_counter = 0 ;
static __u32	max_wr_counter = 0, max_rd_counter = 0 ;
static __u32	max_wr_time = 0, max_wr_sz = 0 ;
static __u32	last_wr_blk = 0 ;

static __hdle sdmmc_dev_open(void *open_arg, __u32 Mode)
{
    __s32         cpu_sr;
    __dev_sdmmc_t *pDev = (__dev_sdmmc_t *)open_arg;

    ENTER_CRITICAL(cpu_sr);
    if (pDev->used)
    {
        EXIT_CRITICAL(cpu_sr);
        __wrn("sd device open failed, maybe used by someone else\n");
        return 0;
    }

    pDev->align_buff = esMEMS_Palloc(ALIGN_READ_BLK_CNT>>1, 0);
    if( pDev->align_buff == NULL )
    {
        __wrn("align_buff esMEMS_Palloc fail\n");
    }

    pDev->used = 1;
    EXIT_CRITICAL(cpu_sr);

    return (__hdle)pDev;
}

static int sdmmc_dev_close(__hdle hDev)
{
    __s32         cpu_sr;
    __dev_sdmmc_t *pDev = (__dev_sdmmc_t *)hDev;

    ENTER_CRITICAL(cpu_sr);
    if (!pDev->used)
    {
        EXIT_CRITICAL(cpu_sr);
        return EPDK_FAIL;
    }
    esMEMS_Pfree(pDev->align_buff, ALIGN_READ_BLK_CNT>>1);
    pDev->align_buff = NULL;
    pDev->used = 0;
    EXIT_CRITICAL(cpu_sr);

    return EPDK_OK;
}

static __u32 sdmmc_dev_read(void *pBuffer, __u32 blk, __u32 n, __hdle hDev)
{
    __dev_sdmmc_t *pDev = (__dev_sdmmc_t *)hDev;
    __u32         ret = 0;
    __u32         buff_addr = (__u32)pBuffer;
    
    if (CardState[pDev->card_no] != CARD_STATE_READY)
    {
        __wrn("card%d is not ready yet\n", pDev->card_no);
        eLIBs_printf("card%d is not ready yet\n", pDev->card_no);
        goto out0;
    }
    
    sdmmc_lock(pDev->card_no);
    //__log("sdmmc_dev_read pBuffer=%x blk=%d n=%d\n",pBuffer,blk,n);
    if (blk >= pDev->info.partsize)
    {
        __wrn("out of device capacity (%x), blk = %x, n = %x\n", pDev->info.partsize, blk, n);
        goto out1;
    }
    
    if (blk + n > pDev->info.partsize)
    {
        __wrn("out of device capacity (%x), blk = %x, n = %x\n", pDev->info.partsize, blk, n);
        n = pDev->info.partsize - blk;
    }
    
    blk += pDev->offset;
    if (pDev->boot)
    {
        blk += SDMMC_LOGICAL_START;
    }
    
    if (buff_addr & 0x3f) {
        // not 64bytes align reading routine
        char *align_buff = NULL;
        __u32 read_blk;
        __u32 read_blk_cnt = 0;
        __u32 rest_blk_cnt;
        __u32 npage;
        
        read_blk     = blk;
        rest_blk_cnt = n;
        read_blk_cnt = rest_blk_cnt < ALIGN_READ_BLK_CNT ? rest_blk_cnt : ALIGN_READ_BLK_CNT;
        npage        = (read_blk_cnt + 1) >> 1;
        align_buff   = pDev->align_buff;//esMEMS_Palloc(npage, 0);
        if (align_buff == NULL) {
            eLIBs_printf("allocate memory for align reading failed\n");
            ret = 0;
            goto out1;
        }
        
        while (rest_blk_cnt > 0) {
            read_blk_cnt = rest_blk_cnt < ALIGN_READ_BLK_CNT ? rest_blk_cnt : ALIGN_READ_BLK_CNT;
            if (BSP_SDC_BlockRead(pDev->card_no, read_blk, read_blk_cnt, (void *)align_buff)) {
                ret = 0;
                //esMEMS_Pfree(align_buff, npage);
                goto out1;
            }
            
            eLIBs_memcpy(pBuffer, align_buff, read_blk_cnt << 9);
            pBuffer = (char *)pBuffer + (read_blk_cnt<<9);
            
            read_blk += read_blk_cnt;
            rest_blk_cnt -= read_blk_cnt;
        }
        
        ret = n;
        //esMEMS_Pfree(align_buff, npage);
    }
    else {
        if (BSP_SDC_BlockRead(pDev->card_no, blk, n, (void *)pBuffer)) {
            ret = 0;
        }
        else {
            ret = n;
        }
    }

#ifdef DEBUG_READ_WRITE
	if(ret != n)
	{
		__log("sdmmc_dev_read read_block_num=%d real_read_block_num=%d\n", n,ret);
	}
#endif

out1:
    sdmmc_unlock(pDev->card_no);
out0:
    return ret;
}
#define		TIME_TICK	(0)
static __u32 sdmmc_dev_write(const void *pBuffer, __u32 blk, __u32 n, __hdle hDev)
{
    __dev_sdmmc_t *pDev = (__dev_sdmmc_t *)hDev;
    __u32         ret = 0;
    __u32         buff_addr = (__u32)pBuffer;
#if TIME_TICK
    __u32		  s_t ;
#endif
    if (CardState[pDev->card_no] != CARD_STATE_READY)
    {
        __wrn("card%d is not ready yet\n", pDev->card_no);
        eLIBs_printf("card%d is not ready yet\n", pDev->card_no);
        goto out0;
    }
    
    sdmmc_lock(pDev->card_no);
    //__log("sdmmc_dev_write pBuffer=%x blk=%d n=%d\n",pBuffer,blk,n);

    if (blk >= pDev->info.partsize)
    {
        __wrn("out of device capacity (%x), blk = %x, n = %x\n", pDev->info.partsize, blk, n);
        goto out1;
    }
    
    if (blk + n > pDev->info.partsize)
    {
        __wrn("out of device capacity (%x), blk = %x, n = %x\n", pDev->info.partsize, blk, n);
        n = pDev->info.partsize - blk;
    }
    
    blk += pDev->offset;
    if (pDev->boot)
    {
        blk += SDMMC_LOGICAL_START;
    }
#if TIME_TICK
    s_t = esKRNL_TimeGet();
#endif
    if (buff_addr & 0x3f) {
        // not 64bytes align reading routine
        char *align_buff = NULL;
        __u32 write_blk;
        __u32 write_blk_cnt = 0;
        __u32 rest_blk_cnt;
        //__u32 npage;
        
        write_blk     = blk;
        rest_blk_cnt  = n;
        write_blk_cnt = rest_blk_cnt < ALIGN_READ_BLK_CNT ? rest_blk_cnt : ALIGN_READ_BLK_CNT;
        //npage         = (write_blk_cnt + 1) >> 1;
        align_buff    = pDev->align_buff;//esMEMS_Palloc(npage, 0);
        if (align_buff == NULL) {
            eLIBs_printf("allocate memory for align reading failed\n");
            ret = 0;
            goto out1;
        }
        
        while (rest_blk_cnt > 0) {
            write_blk_cnt = rest_blk_cnt < ALIGN_READ_BLK_CNT ? rest_blk_cnt : ALIGN_READ_BLK_CNT;
            eLIBs_memcpy(align_buff, pBuffer, write_blk_cnt << 9);
            pBuffer = (char *)pBuffer + (write_blk_cnt<<9);
            
            if (BSP_SDC_BlockWrite(pDev->card_no, write_blk, write_blk_cnt, (void *)align_buff)) {
                ret = 0;
                //esMEMS_Pfree(align_buff, npage);
                goto out1;
            }
            
            write_blk += write_blk_cnt;
            rest_blk_cnt -= write_blk_cnt;
        }
        
        ret = n;
        //esMEMS_Pfree(align_buff, npage);
    }
    else {
#if 0
        if (BSP_SDC_BlockWrite(pDev->card_no, blk, n, (void *)pBuffer)) {
            ret = 0;
        }
        else {
            ret = n;
        }
#else
        __u32 write_blk;
        __u32 write_blk_cnt = 0;
        __u32 rest_blk_cnt;
        
        write_blk     = blk;
        rest_blk_cnt  = n;
        write_blk_cnt = rest_blk_cnt < WR_BLK_CNT_PER_TIME ? rest_blk_cnt : WR_BLK_CNT_PER_TIME;
        
        while (rest_blk_cnt > 0) {
            
            if (BSP_SDC_BlockWrite(pDev->card_no, write_blk, write_blk_cnt, (void *)pBuffer)) {
                ret = 0;
                //esMEMS_Pfree(align_buff, npage);
                goto out1;
            }
            pBuffer = (char *)pBuffer + (write_blk_cnt<<9);
            write_blk += write_blk_cnt;
            rest_blk_cnt -= write_blk_cnt;
	 		write_blk_cnt = rest_blk_cnt < WR_BLK_CNT_PER_TIME ? rest_blk_cnt : WR_BLK_CNT_PER_TIME;

        }
        
        ret = n;
#endif    
	}
#if TIME_TICK
	s_t = esKRNL_TimeGet() - s_t ;
	if(s_t > 40)
	{
		//__log(" time:%d  size:%d(block)\n", esKRNL_TimeGet() - s_t,n);
		__log("write spend time:%d  :%d(block)\n", s_t,n);
	}
#endif

#ifdef DEBUG_READ_WRITE
	if(ret != n)
	{
		__log("sdmmc_dev_write write_block_num=%d real_write_block_num=%d\n", n,ret);
	}
#endif

out1:
    sdmmc_unlock(pDev->card_no);
out0:
    return ret;
}

static __s32 sdmmc_dev_ioctrl(__hdle hDev, __u32 Cmd, __s32 Aux, void *pBuffer)
{
    __dev_sdmmc_t *pDev = (__dev_sdmmc_t *)hDev;
    
    switch (Cmd)
    {
        case DEV_CMD_GET_INFO:
        {
            if (!pBuffer)
            {
                return EPDK_FAIL;
            }
            
            *((__dev_blkinfo_t *)pBuffer) = pDev->info;
            return EPDK_OK;
        }

        case DEV_CMD_GET_STATUS:
            return EPDK_FAIL;

        default:
            break;
    }
    
    return EPDK_FAIL;
}


__dev_devop_t  sdmmc_dev_op =
{
    sdmmc_dev_open,
    sdmmc_dev_close,
    sdmmc_dev_read,
    sdmmc_dev_write,
    sdmmc_dev_ioctrl
};

