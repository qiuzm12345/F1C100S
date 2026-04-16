/*
****************************************************************************************************
*                                               MELIS
*                               the Easy Portable/Player Develop Kits
*                                           SDMMC Driver
*
*                           (c) Copyright 2011-2014, All winners Co,Ld.
*                                       All Rights Reserved
*
* File    : 
* By      : james.deng
* Version : 1.0.0
* Date    : 2011-11-30
* Descript: 
* Update  : <date>          <author>            <version>           <notes>
*           2011-11-30      james.deng          1.0.0               build the file.
****************************************************************************************************
*/

#ifndef __SD_I_H__
#define __SD_I_H__

#include "epdk.h"


#define SDMMC_LOGICAL_START             (20 * 1024 * 1024 / 512)
#define	SDMMC_PM_ENABLE					0

typedef struct __DRV_SDMMC
{
    __u32   mid;
    __u32   used;
    __s32   busycnt;
    ES_FILE *hMonitor;
} __drv_sdmmc_t;

typedef struct __DEV_SDMMC
{
    __u32           card_no;
    __u32           boot;
    __u32           offset;
    __u32           used;
    char            name[32];
    char            major_name[16];
    char            minor_name[16];  
    __hdle          hReg;
    __dev_blkinfo_t info;
    void*			align_buff;
} __dev_sdmmc_t;

// define at sd_drv.c
__s32 sdmmc_drv_init(void);
__s32 sdmmc_drv_exit(void);
__mp *sdmmc_drv_open(__u32 mid, __u32 mode);
__s32 sdmmc_drv_close(__mp *mp);
__u32 sdmmc_drv_read(void *pdata, __u32 size, __u32 n, __mp *mp);
__u32 sdmmc_drv_write(const void *pdata, __u32 size, __u32 n, __mp *mp);
__s32 sdmmc_drv_ioctrl(__mp *mp, __u32 cmd, __s32 aux, void *pbuffer);

#define CARD_STATE_UNREADY              0
#define CARD_STATE_READY                1
extern __u32 CardState[SDC_COUNT];

// define at sd_dev.c
extern __dev_devop_t sdmmc_dev_op;

// define at clk_for_sd.c
__s32 sdmmc_pm_init(__u32 card_no);
__s32 sdmmc_pm_exit(__u32 card_no);
__s32 sdmmc_lock(__u32 card_no);
__s32 sdmmc_unlock(__u32 card_no);

#endif // __SD_I_H__
