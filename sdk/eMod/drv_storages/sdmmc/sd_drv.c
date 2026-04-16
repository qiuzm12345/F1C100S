/*
****************************************************************************************************
*                                               MELIS
*                               the Easy Portable/Player Develop Kits
*                                           SDMMC Driver
*
*                           (c) Copyright 2011-2014, All winners Co,Ld.
*                                       All Rights Reserved
*
* File    : sd_drv.c
* By      : james.deng
* Version : 1.0.0
* Date    : 2011-11-30
* Descript: 
* Update  : <date>          <author>            <version>           <notes>
*           2011-11-30      james.deng          1.0.0               build the file.
****************************************************************************************************
*/

#include <stdio.h>
#include <string.h>
#include "mbr.h"
#include "crc32.h"
#include "sd_i.h"


static __drv_sdmmc_t drv_sd;
static __dev_sdmmc_t *pDev[SDC_COUNT]         = {0};
static  __dev_sdmmc_t NDev[SDC_COUNT] = {0};       
static __dev_sdmmc_t *pDevSys[MAX_PART_COUNT] = {0};
static MBR           *pMBR = NULL;

__u32 CardState[SDC_COUNT] = 
{
    CARD_STATE_UNREADY,
    CARD_STATE_UNREADY,
};


/*
****************************************************************************************************
*
*  FunctionName:           _get_mbr
*
*  Description:
*                  获取启动卡的mbr
*   
*  Parameters:
*       mbr   :   mbr的指针
*  Return value:
*          成功返回 EPDK_OK，失败返回EPDK_FAIL
*  Notes:
*         
****************************************************************************************************
*/
static __s32 __get_mbr(__u32 card_no, MBR *pMBR)
{
    __u32 i;
    
    // get mbr from nand device
    for (i = 0; i < MBR_COPY_NUM; i++)
    {
        if (BSP_SDC_BlockRead(card_no,
                              (MBR_START_ADDRESS + MBR_SIZE * i) / 512 + SDMMC_LOGICAL_START,
                              MBR_SIZE / 512,
                              pMBR) == 0)
        {
            // checksum
            if (*(__u32 *)pMBR == calc_crc32((__u32 *)pMBR + 1, MBR_SIZE - 4))
            {
                return EPDK_OK;
            }
        }
    }
    
    return EPDK_FAIL;
}

static __s32 sdmmc_init(void)
{
    __s32 ret = 0;
    __s32 used_card_no = 0;
    __s32 bus_width = 0;
    __u32 _1bit_card = 0;
	__s32 i = 0;
	char *card_name[] = {"sdcard0_para", "sdcard1_para"};

    esCFG_GetKeyValue("sdcard_global", "used_card_no", &used_card_no, 1);
	
	for (i = 0; i < SDC_COUNT; i++)
    {
        if (((used_card_no >> i) & 0x01) == 0)
            continue;

		// get card bus width
        ret = esCFG_GetKeyValue(card_name[i], "bus_width", &bus_width, 1);
        if (ret)
        {
            bus_width = 1;
            __wrn("get card%d bus width failed, set to default bus width: %d\n", i, bus_width);
        }
        _1bit_card = (bus_width == 1)?1:0;
#if SDMMC_PM_ENABLE
        // 1. register clock frequency change notifier callback
        // 2. register clock dram frequency change callback
        // 3. apply semaphore
        ret = sdmmc_pm_init(i);
        if (ret)
        {
            __wrn("sdmmc driver resouce initialize failed\n");
            goto out;
        }
#endif
		// init sd controller
        ret = BSP_SDC_Init(i, 1, 1, _1bit_card);
        if (ret)
        {
            __wrn("init sd controller failed\n");
            goto out;
        }
	}
	
out:
    return ret;
}

static __s32 sdmmc_exit(void)
{
    __u32 i,j;
    __s32 ret = EPDK_OK;
    __s32 used_card_no;
    char *card_name[] = {"sdcard0_para", "sdcard1_para"};
    __hdle  hpins = NULL;
	user_gpio_set_t  gpio_set[6];
	__s32 gpio_num ;

    esCFG_GetKeyValue("sdcard_global", "used_card_no", &used_card_no, 1);
    
	for (i = 0; i < SDC_COUNT; i++)
    {
        if (((used_card_no >> i) & 0x01) == 0)
            continue;

       	ret |= BSP_SDC_Exit(i);
#if SDMMC_PM_ENABLE
        ret |= sdmmc_pm_exit(i);
#endif
    	esCFG_GetKeyValue(card_name[i], "bus_width", &gpio_num, 1);
		gpio_num += 2 ;	// add sdc cllk and sdc cmd
		ret = esCFG_GetGPIOSecData(card_name[i], (void *)gpio_set, gpio_num);
		if(!ret)
		{
			__log("set pin to output low gpio_num=%d\n",gpio_num);
			for(j = 0; j < gpio_num ; j++)
			{
				gpio_set[j].mul_sel = 1 ;	// set pin function disable
				gpio_set[j].data = 0 ;	// set pin function disable
			}
			hpins = esPINS_PinGrpReq(gpio_set, gpio_num);
			esPINS_PinGrpRel(hpins, 2);
		}
	}
	__here__;
	
    return ret;
}

__s32 sdmmc_drv_init(void)
{
    __s32 ret;
	__msg("sdmmc_drv_init.......\n");
    // init sdmmc
    ret = sdmmc_init();
    if (ret)
    {
        __wrn("sdmmc init failed\n");
        return ret;
    }
    
    // parameter
    drv_sd.mid      = 0;
    drv_sd.used     = 0;
    drv_sd.busycnt  = 0;
    drv_sd.hMonitor = eLIBs_fopen("b:\\HWSC\\hwsc", "rb");
    if (NULL == drv_sd.hMonitor)
    {
        eLIBs_printf("request sdcard monitor handle failed\n");
    }
    
    return EPDK_OK;
}

__s32 sdmmc_drv_exit(void)
{
    __s32 ret;
    
    // exit sdmmc
    ret = sdmmc_exit();
    if (ret)
    {
        __wrn("sdmmc exit failed\n");
    }
    
    // parameter
    drv_sd.mid      = 0;
    drv_sd.used     = 0;
    if (drv_sd.hMonitor)
    {
        eLIBs_fclose(drv_sd.hMonitor);
        drv_sd.hMonitor = NULL;
    }
    
    return ret;
}

__mp *sdmmc_drv_open(__u32 mid, __u32 mode)
{
    __s32 cpu_sr;
    __mp  *mp = NULL;
    
    ENTER_CRITICAL(cpu_sr);
    if (drv_sd.used)
    {
        EXIT_CRITICAL(cpu_sr);
        __wrn("sdmmc driver has been opened by someone else\n");
        return NULL;
    }
    drv_sd.used = 1;
    EXIT_CRITICAL(cpu_sr);
    
    drv_sd.mid = mid;
    mp = (__mp *)&drv_sd;
    
    return mp;
}

__s32 sdmmc_drv_close(__mp *mp)
{
    __s32 cpu_sr;
    
    ENTER_CRITICAL(cpu_sr);
    if (!drv_sd.used)
    {
        EXIT_CRITICAL(cpu_sr);
        return EPDK_FAIL;
    }
    drv_sd.used = 0;
    EXIT_CRITICAL(cpu_sr);
    
    return EPDK_OK;
}

__u32 sdmmc_drv_read(void *pdata, __u32 size, __u32 n, __mp *mp)
{
    return 0;
}

__u32 sdmmc_drv_write(const void *pdata, __u32 size, __u32 n, __mp *mp)
{
    return 0;
}

__s32 sdmmc_drv_ioctrl(__mp *mp, __u32 cmd, __s32 aux, void *pbuffer)
{
    __s32 cpu_sr;
    
    switch (cmd)
    {
        case DRV_CMD_PLUGIN:
        {
            __s32 nCapacity;
            __u32 nIsBootCard;
            __u32 i;

            if (aux >= SDC_COUNT)
            {
                __wrn("sdcard %d device not supported\n", aux);
                goto out0;
            }
            __msg("card no=%d Isbootcard %s\n",aux,((__u32)pbuffer)?"bootcard":"normal card");
            ENTER_CRITICAL(cpu_sr);
            // it must be count when DRV_CMD_PLUGIN command is called.
            // because of initialize routine has been executed and
            // esDEV_Plugout will check this variable whether uninstall
            // this driver or not
            drv_sd.busycnt++;
            EXIT_CRITICAL(cpu_sr);

            // card identification process
            nCapacity = BSP_SDC_AttachCard(aux);
            if (nCapacity < 0)
            {
                __log("attach sdmmc card failed\n");
				// 解决卡一次到位加载驱动后读不到
				if(drv_sd.hMonitor)
				{
					if( EPDK_FAIL == eLIBs_fioctrl(drv_sd.hMonitor, DEV_IOC_USR_HWSC_SD_DRV_SET_READ_WRITE_FLAG, aux, (void*)1) )
			        {
			        	__wrn("send msg:DEV_IOC_USR_HWSC_SD_DRV_SET_READ_WRITE_FLAG\n");
			        }  
			   }
                goto out0;
            }
	__here__;
			// other thread is clear to read and write
	        ENTER_CRITICAL(cpu_sr);
	        CardState[aux] = CARD_STATE_READY;
	        EXIT_CRITICAL(cpu_sr);

            // check is boot card
            nIsBootCard = (__u32)pbuffer;
            if (nIsBootCard)
            {
                // this is a boot card
                DebugPrintf("hello bootcard ..............\n");
                pMBR = esMEMS_Balloc(sizeof(MBR));
                if (NULL == pMBR)
                {
                    __wrn("allocate memory failed\n");
                    goto out1;
                }
                
                if (__get_mbr(aux, pMBR))
                {
                    __wrn("sdcard get mbr failed\n");
                    goto out2;
                }

                for (i = 0; i < pMBR->PartCount; i++)
                {
                    pDevSys[i] = (__dev_sdmmc_t *)esMEMS_Balloc(sizeof(__dev_sdmmc_t));
                    if (NULL == pDevSys[i])
                    {
                        __wrn("allocate memory failed\n");
                        goto out2;
                    }
                    
                    pDevSys[i]->card_no          = aux;
                    pDevSys[i]->boot             = nIsBootCard;
                    pDevSys[i]->offset           = pMBR->array[i].addrlo;
                    pDevSys[i]->used             = 0;
                    pDevSys[i]->info.hiddennum   = 0;
                    pDevSys[i]->info.headnum     = 2;
                    pDevSys[i]->info.secnum      = 4;
                    pDevSys[i]->info.partsize    = pMBR->array[i].lenlo;
                    pDevSys[i]->info.secsize     = 512;
                    
                    // handle user disk
                    if (i == pMBR->PartCount - 1)
                    {
                        pDevSys[i]->info.partsize= nCapacity - pDevSys[i]->offset;
                    }
                    
                    eLIBs_strncpy(pDevSys[i]->major_name, (const char *)pMBR->array[i].classname, 12);
                    eLIBs_strncpy(pDevSys[i]->minor_name, (const char *)pMBR->array[i].name, 12);
                    eLIBs_printf("register device %d: major_name = %s, minor_name = %s\n", 
                        i, pDevSys[i]->major_name, pDevSys[i]->minor_name);
                    eLIBs_printf("partition size = %u, offset = %u\n", 
                        pDevSys[i]->info.partsize, pDevSys[i]->offset);
                    
                    // register partition
                    pDevSys[i]->hReg = esDEV_DevReg(pDevSys[i]->major_name, 
                                                    pDevSys[i]->minor_name,
                                                    &sdmmc_dev_op,
                                                    (void *)pDevSys[i]);
                    if (NULL == pDevSys[i]->hReg)
                    {
                        __wrn("sdcard register partition failed\n");
                        goto out2;
                    }
                }
            }
            else
            {
                // this is a normal card
                
				pDev[aux] = &NDev[aux];
                eLIBs_memset(pDev[aux], 0, sizeof(__dev_sdmmc_t));
                
                eLIBs_snprintf(pDev[aux]->name, 32, "%s:%d", "SDMMC-DISK", aux);
                eLIBs_printf("sdcard device name: %s\n", pDev[aux]->name);
                
                pDev[aux]->card_no          = aux;
                pDev[aux]->boot             = nIsBootCard;
                pDev[aux]->offset           = 0;
                pDev[aux]->used             = 0;
                pDev[aux]->info.hiddennum   = 0;
                pDev[aux]->info.headnum     = 2;
                pDev[aux]->info.secnum      = 4;
                pDev[aux]->info.partsize    = nCapacity;
                pDev[aux]->info.secsize     = 512;
                
                pDev[aux]->hReg = esDEV_DevReg("DISK", pDev[aux]->name, &sdmmc_dev_op, (void *)pDev[aux]);
                if (NULL == pDev[aux]->hReg)
                {
                    __wrn("sdcard register partition failed\n");
                    goto out1;
                }
            }
            
            if (eLIBs_fioctrl(drv_sd.hMonitor, DEV_IOC_USR_HWSC_SD_DRV_INSMOD_OK, aux, 0))
            {
                __wrn("notify sdmmc monitor plugin failed\n");
            }

			__msg("sdcard plugin finish..........\n");
            return EPDK_OK;
            
out2:
            if (pMBR)
            {
                for (i = 0; i < pMBR->PartCount; i++)
                {
                    if (pDevSys[i])
                    {
                        // unregister partition
                        if (pDevSys[i]->hReg)
                        {
                            esDEV_DevUnreg(pDevSys[i]->hReg);
                            pDevSys[i]->hReg = NULL;
                        }
                        
                        // free memory
                        esMEMS_Bfree(pDevSys[i], sizeof(__dev_sdmmc_t));
                        pDevSys[i] = NULL;
                    }
                }
                
                esMEMS_Bfree(pMBR, sizeof(MBR));
                pMBR = NULL;
            }
out1:
            if (pDev[aux])
            {
                if (pDev[aux]->hReg)
                {
                    esDEV_DevUnreg(pDev[aux]->hReg);
                    pDev[aux]->hReg = NULL;
                }
                
				eLIBs_memset(pDev[aux], 0, sizeof(__dev_sdmmc_t));
                pDev[aux] = NULL;
            }
            
            BSP_SDC_RemoveCard(aux);
out0:
	 		ENTER_CRITICAL(cpu_sr);
            drv_sd.busycnt--;
            // other thread is clear to read and write
            CardState[aux] = CARD_STATE_UNREADY;
            EXIT_CRITICAL(cpu_sr);

            eLIBs_printf("error occur when plugin card%d\n", aux);
            return EPDK_FAIL;
        }
        
        case DRV_CMD_PLUGOUT:
        {
            __u32 i;
            DebugPrintf("sd card plugout card no = %d\n",aux);
            ENTER_CRITICAL(cpu_sr);
            // prevent other thread to read and write
            CardState[aux] = CARD_STATE_UNREADY;
            EXIT_CRITICAL(cpu_sr);
            
            // 3. unmount file system
            if (pMBR)
            {
                for (i = 0; i < pMBR->PartCount; i++)
                {
                    if (pDevSys[i])
                    {
                        // unregister partition
                        if (pDevSys[i]->hReg)
                        {
                            esDEV_DevUnreg(pDevSys[i]->hReg);
                            pDevSys[i]->hReg = NULL;
                        }
                        
                        // free memory
                        esMEMS_Bfree(pDevSys[i], sizeof(__dev_sdmmc_t));
                        pDevSys[i] = NULL;
                    }
                }
                
                esMEMS_Bfree(pMBR, sizeof(MBR));
                pMBR = NULL;
            }

            if (pDev[aux])
            {
                if (pDev[aux]->hReg)
                {
                    esDEV_DevUnreg(pDev[aux]->hReg);
                    pDev[aux]->hReg = NULL;
                }
                
                eLIBs_memset(pDev[aux], 0, sizeof(__dev_sdmmc_t));
                pDev[aux] = NULL;
            }
            
            // 4. card detach
            BSP_SDC_RemoveCard(aux);
            
            if (eLIBs_fioctrl(drv_sd.hMonitor, DEV_IOC_USR_HWSC_SD_DRV_RMMOD_OK, aux, 0))
            {
                DebugPrintf("notify sdmmc monitor plugout failed\n");
            }
            
            ENTER_CRITICAL(cpu_sr);
            drv_sd.busycnt--;
            EXIT_CRITICAL(cpu_sr);
            
            return EPDK_OK;
        }
        
        case DRV_CMD_GET_STATUS:
        {
            __s32 state;
            
            ENTER_CRITICAL(cpu_sr);
            if (drv_sd.busycnt > 0)
            {
                state = DRV_STA_BUSY;
            }
            else
            {
                state = DRV_STA_FREE;
            }
            EXIT_CRITICAL(cpu_sr);
            
            return state;
        }
        
        default:
            __wrn("unsupport cmd: %d\n", cmd);
    }
    
    return EPDK_FAIL;
}


