/*
*********************************************************************************************************
*											        eMOD
*						            the Easy Portable/Player Develop Kits
*									         mod_lzlib sub-system
*
*						        	(c) Copyright 2014-2016, Kingvan.Tong, China
*											 All Rights Reserved
*
* File    : lzlib_api_entry.h
* By      : Kingvan.Tong  <kingvan@allwinnertech.com>
* Version : V1.00
* time    : 2016-01-04
*********************************************************************************************************
*/
#ifndef __LZLIB_API_ENTRY_H__
#define __LZLIB_API_ENTRY_H__

/**
  http header pair.
*/
struct Http_Header
{
	/** header name */
	char *name;
	/** header value */
	char *value;
	/** for the queue */
	struct Http_Header *next;
};

typedef struct LZLIB_API_ENTRY
{

	//获取播放地址，dest存放返回的地址，header返回需要填写http消息头信息，src需要解析的地址，0成功，-1失败
	int (*ptr_lzgetpalyvideourl)(char *dest,struct Http_Header **header,char *src);
	void (*ptr_cleanhttphead)(struct Http_Header *httpheader);

}lzlib_api_entry_t;


#ifndef USED_BY_LZLIBMOD	                        //not used by mod_lzlib module itsef

#define LZLIB_ENTRY_TBL      (0xe7300000   )     //this address is depended on the link address of mod_lzlib
#define LZLIB_FUNC_ENTRY     ((lzlib_api_entry_t *)LZLIB_ENTRY_TBL)

#define lzlib_getpalyvideourl				(LZLIB_FUNC_ENTRY->ptr_lzgetpalyvideourl					)
#define lzlib_cleanhttphead					(LZLIB_FUNC_ENTRY->ptr_cleanhttphead						)


#endif

#endif      /* __LZLIB_API_ENTRY_H__ */
