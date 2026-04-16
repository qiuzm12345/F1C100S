/*
*********************************************************************************************************
*                                                    MELIS
*                                    the Easy Portable/Player Develop Kits
*                                                 eBoot Module
*
*                                 (c) Copyright 2006-2010, All winners Co,Ld.
*                                             All Rights Reserved
*
* File    : clear_fw.c
* By      : james
* Version : 1.0.0
* Date    : 2011-08-23
* Descript: 
* Update  : date              author         version   notes
*           2011-08-23        james deng     1.0.0     build the file.
*********************************************************************************************************
*/

#include "image/image.h"
#include "update_nor.h"

/*
*********************************************************************************************************
* Function   : FW_GetClear
*              
* Description: 
*              
* Arguments  : 
*              
* Return     : 
*              
* Notes      : 
*              
*********************************************************************************************************
*/
HIMAGE g_h_img;
HIMAGEITEM g_h_item;
__u8* img_buf;

__s32 FW_GetClear(const char *fw_name, __update_info_t *info)
{
	HIMAGE h_img;
	HIMAGEITEM h_item;
	__s32 ret = EPDK_OK;
	
	/* open fw img */
	h_img = Img_Open((char*)fw_name);
	if (!h_img)
	{
		__wrn("img is invalid\n");
		ret = EPDK_FAIL;
		return EPDK_FAIL;
	}
	g_h_img = h_img;

	h_item = Img_OpenItem(h_img, "RFSFAT16", "VFULLIMG_0000000");
	if(h_item)
	{
		__u32 size=0;
		__u8 buff[32];
		size=Img_GetItemSize(h_img,h_item);
		__wrn("===========================size=%d\n",size);
		Img_ReadItemData(h_img,h_item,buff,size);
		info->verify_value = *(u32 *)buff;
		__wrn("===========================verry:size=0x%08x\n",*(u32 *)buff);
		Img_CloseItem(h_img,h_item);
	}
	else
	{
		eLIBs_printf("不检验........................\n");
	}
	/* open fw iso */
	h_item = Img_OpenItem(h_img, "12345678", "FULLIMG_00000000");
	if (!h_item)
	{
		__wrn("item is invalid\n");
		ret = EPDK_FAIL;
		goto __out0;
	}
	g_h_item = h_item;

	/* get item len */
	info->len = Img_GetItemSize(h_img, h_item)>>9;
	__msg("rootfs item size is %dKB\n", info->len >> 1);

	/* get item data */
	//modify by hot.lee  一次分配8M连续内存，可能内存碎片太多造成申请不成功
	info->data = esMEMS_Palloc((info->len>>1),0); //16是把固件分成16份下载
    
	if (!info->data)
	{
		esMEMS_Info();
		__wrn("can not request memory\n");
		ret = EPDK_FAIL;
		goto __out1;
	}

	if ((info->len<<9) != Img_ReadItemData(h_img, h_item, info->data, info->len<<9))
	{
		__wrn("read data fail\n");
		ret = EPDK_FAIL;
	}
	
__out1:
#if 0	 // move to FW_Clear by hot.lee
	if (h_item)
	{
		Img_CloseItem(h_img, h_item);
	}
#endif	
__out0:	
	/* close fw img */
#if 0	 // move to FW_Clear by hot.lee
	if (h_img)
	{
		Img_Close(h_img);
	}
#endif
	return ret;
}

/*shiqingli 20190730 add:为大容量flash升级，固件太大，原来的方案会申请较大内存
可能会失败，这个函数兼容了原来8M的固件，按逻辑来说，不管
固件多大，使用这个函数都能升级成功*/
__s32 FW_GetClear_new(const char *fw_name, __update_info_t *info)
{
	HIMAGE h_img;
	HIMAGEITEM h_item;
	__s32 ret = EPDK_OK;
	
	/* open fw img */
	h_img = Img_Open((char*)fw_name);
	if (!h_img)
	{
		__wrn("img is invalid\n");
		ret = EPDK_FAIL;
		return EPDK_FAIL;
	}
	g_h_img = h_img;

	h_item = Img_OpenItem(h_img, "RFSFAT16", "VFULLIMG_0000000");
	if(h_item)
	{
		__u32 size=0;
		__u8 buff[32];
		size=Img_GetItemSize(h_img,h_item);
		__wrn("===========================size=%d\n",size);
		Img_ReadItemData(h_img,h_item,buff,size);
		info->verify_value = *(u32 *)buff;
		__wrn("===========================verry:size=0x%08x\n",*(u32 *)buff);
		Img_CloseItem(h_img,h_item);
	}
	else
	{
		eLIBs_printf("不检验........................\n");
	}
	/* open fw iso */
	h_item = Img_OpenItem(h_img, "12345678", "FULLIMG_00000000");
	if (!h_item)
	{
		__wrn("item is invalid\n");
		ret = EPDK_FAIL;
		goto __out0;
	}
	g_h_item = h_item;

	/* get item len */
	info->len = Img_GetItemSize(h_img, h_item)>>9;
	__msg("rootfs item size is %dKB\n", info->len >> 1);

	/* get item data */
	//modify by hot.lee  一次分配8M连续内存，可能内存碎片太多造成申请不成功
	info->data = esMEMS_Palloc(8*1024,0); //申请8M空间
    
	if (!info->data)
	{
		esMEMS_Info();
		__wrn("can not request memory\n");
		ret = EPDK_FAIL;
		goto __out1;
	}

	if (8*1024*1024 != Img_ReadItemData(h_img, h_item, info->data, 8*1024*1024))
	{
		__wrn("read data fail\n");
		ret = EPDK_FAIL;
	}
__out1:
#if 0	 // move to FW_Clear by hot.lee
	if (h_item)
	{
		Img_CloseItem(h_img, h_item);
	}
#endif	
__out0:	
	/* close fw img */
#if 0	 // move to FW_Clear by hot.lee
	if (h_img)
	{
		Img_Close(h_img);
	}
#endif
	return ret;
}
__s32 FW_GetClear_with_buffer(const __u8 * Image_buffer, __update_info_t *info)
{
	HIMAGE h_img;
	HIMAGEITEM h_item;
	__s32 ret = EPDK_OK;
	img_buf = (__u8 *)Image_buffer;

	/* open fw img */
	h_img = Img_Open_with_buffer((__u8 *)Image_buffer);
	if (!h_img)
	{
		
		ret = EPDK_FAIL;
		return EPDK_FAIL;
	}
	g_h_img = h_img;
    
	h_item = Img_OpenItem(h_img, "RFSFAT16", "VFULLIMG_0000000");
	if(h_item)
	{
		__u32 size=0;
		__u8 buff[32];
		size=Img_GetItemSize(h_img,h_item);
		__wrn("===========================size=%d\n",size);
		Img_ReadItemData_with_buffer(h_img,h_item,buff,size);
		info->verify_value = *(u32 *)buff;
		__wrn("===========================verry:0x%08x\n",*(u32 *)buff);
		//while(1);

		Img_CloseItem(h_img,h_item);
	}
	else
	{
		eLIBs_printf("不检验........................\n");
	}

	/* open fw iso */
	h_item = Img_OpenItem(h_img, "12345678", "FULLIMG_00000000");
	if (!h_item)
	{
		__wrn("item is invalid\n");
		ret = EPDK_FAIL;
		goto __out0;
	}
	g_h_item = h_item;

	/* get item len */
	info->len = Img_GetItemSize(h_img, h_item)>>9;
	__wrn("===========================len=%d\n",info->len);
	/* get item data */
	//modify by hot.lee  一次分配8M连续内存，可能内存碎片太多造成申请不成功
	info->data = esMEMS_Palloc((info->len>>1),0); //16是把固件分成16份下载
	if (!info->data)
	{
		esMEMS_Info();
		ret = EPDK_FAIL;
		goto __out1;
	}
	
#if 1
	//eLIBs_printf(".....info->len:0x%x\n", info->len);
	//eLIBs_printf(".....info->data:0x%x\n", info->data);
	//eLIBs_printf(".....<<9len:0x%x\n", info->len<<9);
	//eLIBs_printf("...aaaImage_buffer:0x%x\n",Image_buffer);
	//eLIBs_printf("...img_buf:0x%x\n",img_buf);
	if ((info->len<<9) != Img_ReadItemData_with_buffer(h_img, h_item, info->data, info->len<<9))
	{
		eLIBs_printf("read data fail\n");
		ret = EPDK_FAIL;
	}
	//eLIBs_printf("ret:%d\n",ret);
#endif

__out1:
#if 0	 // move to FW_Clear by hot.lee
	if (h_item)
	{
		Img_CloseItem(h_img, h_item);
	}
#endif	
__out0:	
	/* close fw img */
#if 0	 // move to FW_Clear by hot.lee
	if (h_img)
	{
		Img_Close(h_img);
	}
#endif
	return ret;
}

//add by hot.lee 
void FW_Clear(void)
{
#if 1
	if (g_h_item)
	{
		Img_CloseItem(g_h_img, g_h_item);
	}
#endif	
__out0:	
	/* close fw img */
#if 1	
	if (g_h_img)
	{
		Img_Close(g_h_img);
	}
#endif	

	g_h_item = NULL;
	g_h_img = NULL;

}

void FW_Clear_buf(void)
{
#if 1
	if (g_h_item)
	{
		Img_CloseItem(g_h_img, g_h_item);
	}
#endif	
__out0:	
	/* close fw img */
#if 1	
	if (g_h_img)
	{
		Img_Close_buf(g_h_img);
	}
#endif	

	g_h_item = NULL;
	g_h_img = NULL;

}



