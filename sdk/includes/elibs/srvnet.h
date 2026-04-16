/*
********************************************************************************
*                                srvnet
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
#ifndef __SRVNET_H__
#define __SRVNET_H__

typedef struct firmware_xml_tag
{
	char status[64];		//有升级固件返回值手机"success"
	char url[1024];			//升级固件URL, 通过srvnet_GetOctetBuf得到固件Buffer
	char md5[64];			//md5校验
	char description[1024];	//升级固件修改描述
}firmware_xml;

//得到服务器时间,单位毫秒
__u32 srvnet_getWebCalibTimes(void);

//注意使用esMEMS_Mfree释放返回值, 得到主分类表
char* srvnet_getWebMediaMainTables(char* sign, __s32* pcontent_len);

//注意使用esMEMS_Mfree释放返回值, 得到主分类表
char* srvnet_getWebMediaCataTables(char* sign, __s32 id, __s32* pcontent_len);

//注意使用esMEMS_Mfree释放返回值,得到资源分类表
char* srvnet_getWebMediaResTables(char* sign, __s32 id, __s32 pageindex, __s32* pcontent_len);

//注意使用esMEMS_Mfree释放返回值, 得到文件列表
char* srvnet_getWebMediaFilesTables(char* sign, __s32 id, __s32 pageindex, __s32* pcontent_len);

//判断是否是标准的下载URL
__u8 srvnet_isWebDownUrl(char* url);

//注意使用esMEMS_Mfree释放返回值, 转换非标准下载URL
char* srvnet_getWebLocationURL(char* url);

//注意使用esMEMS_Mfree释放返回值
__u8* srvnet_GetJPGBuf(char* url, int* pcontent_size);

//注意使用esMEMS_Mfree释放返回值
firmware_xml* srvnet_GetFirmwareInfo( void );
//注意使用esMEMS_Mfree释放返回值
__u8* srvnet_GetOctetBuf(char* url, int* pcontent_size);

//字符串长度128
__s32 srvnet_GetCurSoftwera_Note( char* curNote );
//字符串长度128
__s32 srvnet_GetCurSoftwera_Version( char* curVersion );
//字符串长度128
__s32 srvnet_GetCurSoftwera_Brand( char* curBrand );
//字符串长度128
__s32 srvnet_GetCurSoftwera_Device( char* curDevice );

#endif//__SRVNET_H__



