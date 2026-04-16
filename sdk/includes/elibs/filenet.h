/*
********************************************************************************
*                                filenet
*
*                (c) Copyright 20011-2015, All winners Co,Ld.
*                        All Right Reserved
*
* Author		:  Kingvan  <kingvan@allwinnertech.com>
*
* Date			:  2015/06/01
*
* History:
*		<time> 			<author>	 <version >		<desc>
*	   2015/06/01		Kingvan			1.0			build this file
*
********************************************************************************
*/
#ifndef __FILENET_H__
#define __FILENET_H__

//*********************** 模拟标准文件系统I/O **********************************/

#define FILENET_SEEK_SET 0 /* start of stream (see filenet_fseek) */
#define FILENET_SEEK_CUR 1 /* current position in stream (see filenet_fseek) */
#define FILENET_SEEK_END 2 /* end of stream (see filenet_fseek) */
#define FILENET_ES_EOF  -1

typedef struct net_file_tag
{
	void* param;
	__u32 addr;

	int portnumber;
	char host_addr[256];
	char host_file[1024];

	int file_len;
	int file_offset;
}NET_FILE;

__s32 filenet_init(const char * url);

void filenet_uninit(void);

NET_FILE* filenet_fopen(const char * url, const char * mode);

__size filenet_fread(void * ptr, __size size, __size nmemb, NET_FILE * stream);

//获得文件大小不要使用该函数, 使用filenet_fsize()
int filenet_fseek(NET_FILE * stream, __s32 offset, int whence);
//获得文件大小不要使用该函数, 使用filenet_fsize()
__s32 filenet_ftell(NET_FILE * stream);

int filenet_fclose(NET_FILE * stream);

//注意:
//提供fseek和ftell组合得到文件大小
//提高网络操作效率
__size filenet_fsize(NET_FILE * stream);

#endif//__FILENET_H__



