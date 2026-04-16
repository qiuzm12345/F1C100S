/*
**********************************************************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*                                              eMOD Sub-System
*
*                                   (c) Copyright 2007-2009, Steven.ZGJ.China
*                                             All Rights Reserved
*
* Moudle  : device management system
* File    : sdmmc_monitor.h
*
* By      : Jerry
* Version : v1.0
* Date    : 2008-11-8 16:40:18
**********************************************************************************************************************
*/

#ifndef   _SDMMC_MONITOR_H_
#define   _SDMMC_MONITOR_H_

void    sdmmc_state_check(void);
__s32   sdmmc_monitor_init(void);
__s32   sdmmc_monitor_exit(void);


void sdmmc_plugin_set_flag(void);
void sdmmc_plugout_set_flag(void);
void sdmmc_set_read_write_flag(__s32 flag);


#endif /*_SDMMC_MONITOR_H_*/

