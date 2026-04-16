/*
*********************************************************************************************************
*                                                    MELIS
*                                    the Easy Portable/Player Develop Kits
*                                                 eBoot Module
*
*                                 (c) Copyright 2006-2010, All winners Co,Ld.
*                                             All Rights Reserved
*
* File    : erase.c
* By      : james
* Version : 1.0.0
* Date    : 2011-08-23
* Descript: 
* Update  : date              author         version   notes
*           2011-08-23        james deng     1.0.0     build the file.
*********************************************************************************************************
*/

#include "update_nor.h"

/*
*********************************************************************************************************
* Function   : DISK_Clear
*              
* Description: erase spi nor
*              
* Arguments  : 
*              
* Return     : 
*              
* Notes      : 
*              
*********************************************************************************************************
*/
__s32 DISK_Clear(void)
{
	__s32 ret;
	ES_FILE *hFile;

	hFile = eLIBs_fopen("b:\\STORAGE\\SPINOR", "rb");
    if (hFile == NULL)
    {
        __wrn("open NOR file failed\n");
        return EPDK_FAIL;
    }
    
    ret = eLIBs_fioctrl(hFile, DEV_IOC_USR_PHY_ERASE, 0, 0);
    
    eLIBs_fclose(hFile);

	return ret;
}

