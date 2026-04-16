/*
*********************************************************************************************************
*                                                    MELIS
*                                    the Easy Portable/Player Develop Kits
*                                            Spinor Driver Module
*
*                                 (c) Copyright 2006-2010, All winners Co,Ld.
*                                             All Rights Reserved
*
* File    :
* By      : james
* Version : 1.0.0
* Date    : 2011-05-11
* Descript:
* Update  : date              author         version   notes
*           2011-05-11        james deng     1.0.0     build the file.
*********************************************************************************************************
*/

#ifndef _SPINOR_CORE_H_
#define _SPINOR_CORE_H_

#include "epdk.h"


#define SPINOR_RDID_CMD      0x9f
#define SPINOR_REMS_CMD      0x90

#define SPINOR_WORK_CLK_RATE 10000000 /* 10MHz */
#define SPINOR_WORK_MODE     DRV_SPI_WORK_MODE3
#define SPINOR_CHIP_SELECT   DRV_SPI_SLOT_0

#define SPINOR_LOGICAL_START 144      /* 144KB */
#define SYSTEM_PAGE_SIZE     512      /* 512B */
#define SPINOR_PAGE_SIZE     256      /* 256B */
#define NPAGE_IN_1SYSPAGE    2        /* SYSTEM_PAGE_SIZE / SPINOR_PAGE_SIZE */
#define SPINOR_SECTOR_SIZE   65536    /* 64KB */

#define debug __wrn

/* spinor store struct */
typedef enum __SPINOR_STORE_STRUCT
{
	SPINOR_TOP     = 0,
	SPINOR_BOTTOM  = 1,
	SPINOR_UNIFORM = 2
} __spinor_store_struct_t;

/* spinor cmd set */
typedef struct __SPINOR_CMD_SET
{
	__u8 WREN;      /* 读写enable */
	__u8 WRDI;      /* 读写disable */
	__u8 RDSR;      /* Read status register */
	__u8 WRSR;      /* Write status register */
	__u8 READ;      /* Read */
	__u8 FAST_READ; /* Fast read */
    __u8 FAST_READ_DUAL_OUT;
	__u8 PP;        /* 页写功能, page program */
	__u8 SE;        /* Sector erase */
	__u8 BE;        /* Block Erase */
	__u8 CE;        /* chip Erase */

	__u8 READ4B;      /* Read */
	__u8 FAST_READ4B; /* Fast read */
	__u8 PP4B;        /* 页写功能, page program */
	__u8 SE4B;        /* Sector erase */
	__u8 BE4B;        /* Block Erase */
} __spinor_cmd_set_t;

/* spinor information */
typedef struct __SPINOR_INFO
{
	char                    factory[8];   /* 厂家名称 */
	char                    pattern[24];  /* spinor型号 */
	__u32                   interface;    /* spinor接口 */
	__u32                   RDID_ID;      /* 对应RDID的mid, did */
	__u32                   REMS_ID;      /* 对应REMS的mid */
	__spinor_store_struct_t store_struct; /* 存储架构，分为 0：top, 1:bottom, 2:Uniform */
	__u32                   page_size;    /* 页面大小，包括256bytes， 264bytes */
	__u32                   capaticy;     /* 总的容量大小，单位Mbit */
	__u32                   freq_read;    /* Clock frequency for READ instruction */
	__u32                   freq;         /* Clock frequency for all instruction, except READ */
	__s32                   cmd_index;    /* 命令集索引号 */
} __spinor_info_t;

extern __krnl_event_t *spinor_clk_adjust_sem;

/* initialize when plug in spinor dirver
 * user_part_start: start in  system page
 * user_part_size : number of system page
 */

extern __s32 g_load_sys_part;

extern __s32 spinor_open_spi_filehandle(void);
extern __s32 spinor_close_spi_filehandle(void);
extern __s32 spinor_init(void);
extern __s32 spinor_exit(void);
extern __s32 spinor_read(__u32 start_block, __u32 nblock, void *pbuf);
extern __s32 spinor_write(__u32 start_block, __u32 nblock, void *pbuf);
extern __s32 spinor_virtual_read(__u32 start_block, __u32 nblock, void *pbuf);
extern __s32 spinor_virtual_write(__u32 start_block, __u32 nblock, void *pbuf);
extern __s32 spinor_actual_read(__u32 start_block, __u32 nblock, void *pbuf);
extern __s32 spinor_actual_write(__u32 start_block, __u32 nblock, void *pbuf);
extern __s32 spinor_fast_read(__u32 start_block, __u32 nblock, void *pbuf);
extern __s32 spinor_block_eraser(__u32 block);
extern __s32 spinor_bulk_eraser(void);
extern __s32 spinor_read_rdid(__u32 *rdid);
extern __s32 spinor_read_rems(__u32 *rems);

extern __s32  load_flash_part(__u32 part_num);
extern __s32  save_flash_part(__u32 part_num);

#endif /* _SPINOR_CORE_H_ */
