/*
*********************************************************************************************************
*                                                    MELIS
*                                    the Easy Portable/Player Develop Kits
*                                                 eBoot Module
*
*                                 (c) Copyright 2006-2010, All winners Co,Ld.
*                                             All Rights Reserved
*
* File    : burn.c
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
* Function   : DISK_Burn
*              
* Description: burn fw into spi nor
*              
* Arguments  : 
*              
* Return     : 
*              
* Notes      : 
*              
*********************************************************************************************************
*/
__s32 DISK_Burn(char *data, __u32 start, __u32 len)
{
	__s32 ret;
	ES_FILE *hFile;
	__blk_dev_rw_attr_t op;
	esKSRV_DisableWatchDog();
	{
		//__u32 j;

		//j=0x7fffffff;
		//while(j--);
	}
	hFile = eLIBs_fopen("b:\\STORAGE\\SPINOR", "rb");
    if (hFile == NULL)
    {
        __wrn("open NOR file failed\n");
        return EPDK_FAIL;
    }
    
	op.blk = start;
	op.cnt = len;
	op.buf = data;
	
    ret = eLIBs_fioctrl(hFile, DEV_IOC_USR_LOGIC_WRITE, 0, &op);
	__wrn("ret = %x\n======================================\n",ret);
    eLIBs_fclose(hFile);
	
	return ret;
}


__s32 DISK_Read(char *data, __u32 start, __u32 len)
{
	__s32 ret;
	ES_FILE *hFile;
	__blk_dev_rw_attr_t op;
	
	hFile = eLIBs_fopen("b:\\STORAGE\\SPINOR", "rb");
    if (hFile == NULL)
    {
        __wrn("open NOR file failed\n");
        return EPDK_FAIL;
    }
    
	op.blk = start;
	op.cnt = len;
	op.buf = data;
	
    ret = eLIBs_fioctrl(hFile, DEV_IOC_USR_LOGIC_READ, 0, &op);
    
    eLIBs_fclose(hFile);
	
	return ret;
}


