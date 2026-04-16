/*
********************************************************************************
*                                cacti for http io
*
*                (c) Copyright 2011-2017, All winners Co,Ld.
*                        All Right Reserved
*
* FileName		:  cacti_net_io.c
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

#include "cacti_i.h"
#include "../dbg/cactiDebug.h"

//#define DISK_CEDAR_TEST
#define WLAN_SPEED_TEST

extern __u8 g_isstopFilenet;
extern __u8 g_iskeyOpen;
//static __s32 g_socket_close = 0;



const __u8 g_io_key[]={0x50, 0xba, 0x19, 0x3a, 0xe9, 0xe0, 0xc1, 0xa6, 0x35, 0x7b,
0xec, 0x7c, 0x17, 0x20, 0x1e, 0x9e, 0x62, 0xea, 0x44, 0x46,
0xe1, 0x54, 0x59, 0xc9, 0x2a, 0xb0, 0x2e, 0x2, 0xb8, 0xcb,
0x7, 0xd9, 0x1b, 0xd3, 0xb7, 0x55, 0x76, 0x61, 0x13, 0xf3,
0x32, 0xb1, 0x9b, 0x5, 0xe, 0xa5, 0x96, 0x27, 0x9a, 0x38,
0x33, 0x58, 0x3, 0xd6, 0x69, 0xdc, 0xaf, 0x3b, 0x1d, 0x57,
0xb6, 0xc2, 0xae, 0x80, 0xfb, 0x8c, 0x10, 0x8a, 0xc0, 0x11,
0xc, 0x7f, 0x97, 0xc8, 0xd8, 0xb4, 0x12, 0x0, 0x66, 0x40,
0xa4, 0xd0, 0x16, 0xb9, 0x6, 0x1f, 0xd2, 0xbf, 0x60, 0x88,
0xfe, 0xf7, 0xd1, 0x1c, 0xa8, 0x64, 0xca, 0x99, 0x77, 0x7d,
0x82, 0x79, 0x22, 0x7e, 0xe5, 0x5e, 0xff, 0x92, 0x85, 0x83,
0xb, 0x53, 0x2d, 0x9, 0x24, 0x51, 0xe2, 0x9f, 0x84, 0xd,
0x81, 0x23, 0x4b, 0x5d, 0x48, 0x6b, 0xfd, 0x75, 0x2c, 0x45,
0xcf, 0x3c, 0x1a, 0x18, 0x91, 0x78, 0xe3, 0x42, 0x29, 0x56,
0xdb, 0x6f, 0xf4, 0xd7, 0x4e, 0x3e, 0x5f, 0x70, 0x65, 0x49,
0x4a, 0x25, 0xcd, 0x8, 0xf1, 0xbd, 0xb3, 0xed, 0x34, 0x5b,
0xeb, 0xe6, 0x47, 0xf9, 0x41, 0x5a, 0xce, 0xdd, 0x93, 0x52,
0x68, 0x3d, 0xc4, 0xf2, 0x87, 0xd5, 0xa3, 0x4, 0x74, 0xac,
0xaa, 0x95, 0x14, 0x2f, 0xde, 0x4d, 0xf6, 0xc6, 0x26, 0x6a,
0xee, 0x7a, 0xb2, 0xda, 0x28, 0x90, 0xcc, 0x86, 0x21, 0x89,
0xab, 0x43, 0x1, 0x2b, 0x63, 0xe4, 0xc3, 0x39, 0x8d, 0xa9,
0x98, 0x37, 0xf0, 0xbc, 0x6d, 0x72, 0xa, 0x3f, 0x8b, 0xef,
0xe7, 0xf, 0x73, 0x31, 0xe8, 0x5c, 0x67, 0xf5, 0x8f, 0xa2,
0xa0, 0xb5, 0xc5, 0x9d, 0xc7, 0x30, 0xbe, 0xf8, 0x4f, 0x4c,
0xbb, 0xa1, 0x71, 0x94, 0xfc, 0xa7, 0xad, 0x9c, 0x6c, 0x15,
0x6e, 0xfa, 0xdf, 0x36, 0x8e, 0xd4};




typedef struct cacti_tag
{
	void* param;
	__u32 addr;

	int portnumber;
	char host_addr[256];
	char host_file[1024];

	int file_len;
	int file_offset;

	__u32 read_cnt;
}CACTI_FILE;


static void cacti_decode_key(__u8* pDate, __u32 offset, __u32 dateSize)
{
	__u32 key_offset = 0, i = 0;

	if( g_iskeyOpen == 0 )
		return;

	key_offset = (offset&0xFF);

	for( i = 0; i < dateSize; i++ )
	{
		pDate[i] ^= g_io_key[key_offset];
		key_offset++;
		key_offset = (key_offset&0xFF);
	}
}

static int cacti_strIntToInt(const char* str, int len)
{
	int nResult = 0;
	while( (*str!='\0') && (len--) )
	{
		if( *str >= '0' && *str <= '9' )
		{
			nResult = nResult*10 + *str-'0';
		}
		else
		{
			break;
		}
		str++;
	}
	return nResult;
}

static int cacti_strHexToInt(const char* str, int len)
{
	int nResult = 0;
	while( (*str!='\0') && (len--) )
	{
		if( *str >= '0' && *str <= '9' )
		{
			nResult = nResult*16 + *str-'0';
		}
		else if( *str >= 'a' && *str <= 'f' )
		{
			nResult = nResult*16 + *str-'a'+10;
		}
		else if( *str >= 'A'  && *str <= 'F' )
		{
			nResult = nResult*16 + *str-'A'+10;
		}
		else
		{
			return nResult;
		}
		str++;
	}
	return nResult;
}

static int cacti_getKeyContent(char* str, const char* key, char* content)
{
	char* temp_s;

	temp_s = cacti_comm_strstr(str, (char*)key);
	if( temp_s == NULL )
		return -1;

	temp_s += eLIBs_strlen(key);

	while( (*temp_s) != '\r' && (*temp_s) != '\n' && (*temp_s) != '\0' )
	{
		(*content) = (*temp_s);
		content++;
		temp_s++;
	}

	(*content) = '\0';

	return 0;
}

extern int eLIBs_atoi(const char *s);
static void cacti_getUrlInfo(char * url, char * web, char * file, int * port)
{
	char * pA;
	char * pB;

	eLIBs_memset(web, 0, sizeof(web));
	eLIBs_memset(file, 0, sizeof(file));
	*port = 0;

	if(!(*url))
		return;

	pA = url;
	if(!eLIBs_strncmp(pA, "http://", eLIBs_strlen("http://")))
		pA = url+eLIBs_strlen("http://");
	else if(!eLIBs_strncmp(pA, "https://", eLIBs_strlen("https://")))
		pA = url+eLIBs_strlen("https://");

	pB = eLIBs_strchr(pA, '/');

	if(pB)
	{
		eLIBs_memcpy(web, pA, eLIBs_strlen(pA) - eLIBs_strlen(pB));
		if(*(pB+1) != '\0')
		{
			eLIBs_memcpy(file, pB + 1, eLIBs_strlen(pB) - 1);
			file[eLIBs_strlen(pB) - 1] = 0;
		}
	}
	else
		eLIBs_memcpy(web, pA, eLIBs_strlen(pA));

	if(pB)
		web[eLIBs_strlen(pA) - eLIBs_strlen(pB)] = 0;
	else
		web[eLIBs_strlen(pA)] = 0;

	pA = eLIBs_strchr(web, ':');
	if(pA)
	{
		*port = eLIBs_atoi(pA + 1);
		*pA = '\0';
	}
	else
	{
		*port = 80;
	}
}

static void cacti_io_get_actualurl_httphead(char *dstUrl, char *srcUrl, char* httphead_ext)
{
	char *str_offset, *str_httphead_ext;

	if( dstUrl == NULL || srcUrl == NULL || httphead_ext == NULL )
		return;

	str_httphead_ext = eLIBs_strstr(srcUrl, CACTI_HTTPHEAD_EXT_FLAG);
	if( str_httphead_ext == NULL )
	{
		eLIBs_strcpy(httphead_ext, "User-Agent: VLC/2.2.4 LibVLC/2.2.4\r\n");
		eLIBs_strcpy(dstUrl, srcUrl);
	}
	else
	{
		eLIBs_strncpy(dstUrl, srcUrl, str_httphead_ext-srcUrl);

		str_httphead_ext += eLIBs_strlen(CACTI_HTTPHEAD_EXT_FLAG);
		str_offset = eLIBs_strstr(str_httphead_ext, "User-Agent:");
		if( str_offset == NULL )
		{
			eLIBs_strcpy(httphead_ext, "User-Agent: VLC/2.2.4 LibVLC/2.2.4\r\n");
		}
		eLIBs_strcat(httphead_ext, str_httphead_ext);
	}
}

static cacti_socket_net_io* cacti_net_init(const char * url_temp)
{
	cacti_socket_net_io* caric_socket_net_io;
	vine_err_t err;

	int send_byte, totalsend, nbytes;

	int i = 0, b=0;
	char* temp_s;
	char* url;

	if( !(url_temp[0] == 'h' && url_temp[1] == 't' && url_temp[2] == 't' && url_temp[3] == 'p') )
	{
		CACTI_ERR_DEBUG("[NET IO]:cacti_init fail:%s\n", url_temp);
		return NULL;
	}
	//__log("%s(),LINE=%d\n",__func__,__LINE__);

	//cacti_comm_print("\n\nURL", (char*)url_temp);

	caric_socket_net_io = malloc( sizeof(cacti_socket_net_io) );
	if( caric_socket_net_io == NULL )
	{
		CACTI_ERR_DEBUG("[NET IO]:caric_socket_net_io alloc fail\n");
		return NULL;
	}
	eLIBs_memset(caric_socket_net_io, 0, sizeof(cacti_socket_net_io));

	cacti_io_get_actualurl_httphead(caric_socket_net_io->socket_info.url, (char*)url_temp, caric_socket_net_io->socket_info.httphead_ext);
	url = caric_socket_net_io->socket_info.url;


LOCATION_URL_IO:

	caric_socket_net_io->socket_info.sockClient = -1;

	cacti_getUrlInfo((char*)url, caric_socket_net_io->socket_info.host_addr, caric_socket_net_io->socket_info.host_file, &caric_socket_net_io->socket_info.portnumber);/*分析网址、端口、文件名等*/
	__log("[NET IO]:webhost:%s\n", caric_socket_net_io->socket_info.host_addr);
	__log("[NET IO]:hostfile:%s\n", caric_socket_net_io->socket_info.host_file);
	__log("[NET IO]:portnumber:%d\n\n", caric_socket_net_io->socket_info.portnumber);

	wifi_reset_signal();
	err = vine_dns_gethostbyname(caric_socket_net_io->socket_info.host_addr, &caric_socket_net_io->socket_info.host);
	if( err != VINE_ERR_OK )
	{
		CACTI_ERR_DEBUG("[NET IO]:http dns error\n");
		return NULL;
	}

#if 1
	eLIBs_sprintf(caric_socket_net_io->socket_info.senfBuf, "GET /%s HTTP/1.1\r\n"
						 "Host: %s\r\n"
						 "%s"
						// "Range: bytes=0-\r\n"
						 "Connection: Close\r\n"
						 "Icy-MetaData: 1\r\n\r\n",
						 caric_socket_net_io->socket_info.host_file, caric_socket_net_io->socket_info.host_addr, caric_socket_net_io->socket_info.httphead_ext);
#else
	eLIBs_sprintf(caric_socket_net_io->socket_info.senfBuf, "GET /%s HTTP/1.1\r\n"
					 "Accept: */*\r\n"
					 "Accept-Language: zh-cn\r\n"
					 "%s"
					 "Host: %s:%d\r\n"
					 //"Range: bytes=500-\r\n"//"Range: bytes=0 - 499\r\n"
					 "Connection: Close\r\n\r\n",//Connection:Keep-Alive
					 caric_socket_net_io->socket_info.host_file, caric_socket_net_io->socket_info.httphead_ext, caric_socket_net_io->socket_info.host_addr, caric_socket_net_io->socket_info.portnumber);
#endif
	//CACTI_INF_DEBUG("[NET IO]:\n%s\n", caric_socket_net_io->socket_info.senfBuf);/*准备request，将要发送给主机*/
	//cacti_comm_print("cacti_net_init senfBuf:", caric_socket_net_io->socket_info.senfBuf);

	wifi_reset_signal();
	caric_socket_net_io->socket_info.sockClient=vine_socket(VINE_AF_INET, VINE_SOCK_STREAM, 0);// AF_INET ..tcp连接
	//初始化连接与端口号
	eLIBs_memset(&caric_socket_net_io->socket_info.addrSrv, 0, sizeof(caric_socket_net_io->socket_info.addrSrv));
	caric_socket_net_io->socket_info.addrSrv.sin_len = sizeof(caric_socket_net_io->socket_info.addrSrv);
	caric_socket_net_io->socket_info.addrSrv.sin_addr.s_addr = caric_socket_net_io->socket_info.host.addr;
	caric_socket_net_io->socket_info.addrSrv.sin_family = VINE_AF_INET;
	caric_socket_net_io->socket_info.addrSrv.sin_port = VINE_PP_HTONS(caric_socket_net_io->socket_info.portnumber);
	wifi_reset_signal();
	err = vine_connect(caric_socket_net_io->socket_info.sockClient, (struct vine_sockaddr*)&caric_socket_net_io->socket_info.addrSrv, sizeof(caric_socket_net_io->socket_info.addrSrv));
	if( err != VINE_ERR_OK )
	{
		CACTI_ERR_DEBUG("[NET IO]:connect web server fail, %d!\n", err);
		vine_closesocket(caric_socket_net_io->socket_info.sockClient);
		caric_socket_net_io->socket_info.sockClient = -1;
		free(caric_socket_net_io);
		return NULL;
	}

	caric_socket_net_io->socket_info.recv_timeout = 10*1000;
	vine_setsockopt(caric_socket_net_io->socket_info.sockClient, VINE_SOL_SOCKET, VINE_SO_RCVTIMEO, ((const void *)(&caric_socket_net_io->socket_info.recv_timeout)), sizeof(int));

	/*发送http请求request*/
	send_byte = 0;
	totalsend = 0;
	nbytes=eLIBs_strlen(caric_socket_net_io->socket_info.senfBuf);
	while(totalsend < nbytes)
	{
		wifi_reset_signal();
		send_byte = vine_send(caric_socket_net_io->socket_info.sockClient, caric_socket_net_io->socket_info.senfBuf + totalsend, nbytes - totalsend, 0);
		if(send_byte==-1)
		{
			CACTI_ERR_DEBUG("[NET IO]:send error!%d, %d(%d, %d)\n", send_byte, caric_socket_net_io->socket_info.sockClient, nbytes, totalsend);
			vine_closesocket(caric_socket_net_io->socket_info.sockClient);
			caric_socket_net_io->socket_info.sockClient = -1;
			free(caric_socket_net_io);
			return NULL;
		}
		totalsend+=send_byte;
		CACTI_INF_DEBUG("[NET IO]:%d bytes send OK!\n\n", totalsend);
	}

	 /* 连接成功了，接收http响应，response */
	i = 0;
	b = 0;
	while(i < 4)
	{
		int one_byte;
		wifi_reset_signal();
		one_byte = vine_recv(caric_socket_net_io->socket_info.sockClient,&caric_socket_net_io->socket_info.recvBuf[b],1, 0);
		if( one_byte != 1 )
		{
			CACTI_ERR_DEBUG("[io]:vine_recv one byte error!%d, %d\n", one_byte, __LINE__);
			vine_closesocket(caric_socket_net_io->socket_info.sockClient);
			caric_socket_net_io->socket_info.sockClient = -1;
			free(caric_socket_net_io);
			return NULL;
		}

		if(caric_socket_net_io->socket_info.recvBuf[b] == '\r' || caric_socket_net_io->socket_info.recvBuf[b] == '\n')
			i++;
		else
			i = 0;
		//__log("%c", caric_socket_net_io->socket_info.recvBuf[b]);/*把http头信息打印在屏幕上*/
		b++;
	}
	caric_socket_net_io->socket_info.recvBuf[b] = '\0';

	if( 0 == cacti_getKeyContent(caric_socket_net_io->socket_info.recvBuf, "Location: ", url) )
	{
		vine_closesocket(caric_socket_net_io->socket_info.sockClient);
		caric_socket_net_io->socket_info.sockClient = -1;

		goto LOCATION_URL_IO;
	}
	if( -1 == cacti_getKeyContent(caric_socket_net_io->socket_info.recvBuf, "Content-Type: ", caric_socket_net_io->file_attri.type) )
	{
		caric_socket_net_io->file_attri.type[0] = '\0';
	}
	temp_s = cacti_comm_strstr(caric_socket_net_io->socket_info.recvBuf, "Accept-Ranges: bytes");
	if( temp_s == NULL )
	{
		temp_s = cacti_comm_strstr(caric_socket_net_io->socket_info.recvBuf, "Content-Range: bytes");
		if( temp_s == NULL )
		{
			caric_socket_net_io->file_attri.isSeek = 0;
		}
		else
		{
			caric_socket_net_io->file_attri.isSeek = 1;
		}
	}
	else
	{
		caric_socket_net_io->file_attri.isSeek = 1;
	}
	//强制range
	//caric_socket_net_io->file_attri.isSeek = 1;////

	temp_s = cacti_comm_strstr(caric_socket_net_io->socket_info.recvBuf, "Content-Length: ");
	if( temp_s != NULL )
	{
		caric_socket_net_io->content_size = cacti_strIntToInt(temp_s+eLIBs_strlen("Content-Length: "), 16);
		if( caric_socket_net_io->content_size == 0 )
		{
			CACTI_ERR_DEBUG("[io]:Content-Length == 0\n");
			vine_closesocket(caric_socket_net_io->socket_info.sockClient);
			caric_socket_net_io->socket_info.sockClient = -1;
			free(caric_socket_net_io);
			return NULL;
		}
	}
	else
	{
		temp_s = cacti_comm_strstr(caric_socket_net_io->socket_info.recvBuf, "Transfer-Encoding: chunked");
		if( temp_s != NULL )
		{
			b = 0;
			i = 0;
			while( i < 2)
			{
				int one_byte;
				wifi_reset_signal();
				one_byte = vine_recv(caric_socket_net_io->socket_info.sockClient,&caric_socket_net_io->socket_info.recvBuf[b],1, 0);
				if( one_byte != 1 )
				{
					CACTI_ERR_DEBUG("[io]:vine_recv one byte error!%d, %d\n", one_byte, __LINE__);
					vine_closesocket(caric_socket_net_io->socket_info.sockClient);
					caric_socket_net_io->socket_info.sockClient = -1;
					free(caric_socket_net_io);
					return NULL;
				}

				if(caric_socket_net_io->socket_info.recvBuf[b] == '\r' || caric_socket_net_io->socket_info.recvBuf[b] == '\n')
					i++;
				else
					i = 0;
				b++;

			}
			caric_socket_net_io->chunked = 1;
			caric_socket_net_io->content_size = cacti_strHexToInt(caric_socket_net_io->socket_info.recvBuf, b-2);
			//__log("chunked:%d\n", caric_socket_net_io->content_size);
		}
		else
		{
			CACTI_ERR_DEBUG("\n\n[NET IO]:don't fined \"Content-Length:\"\n\n");
			caric_socket_net_io->content_size = 0;
		}
	}
	caric_socket_net_io->file_attri.size = caric_socket_net_io->content_size;

	caric_socket_net_io->force_seek = 0;
//	if( g_socket_close == 1 )
//	{
//		vine_closesocket(caric_socket_net_io->socket_info.sockClient);
//		caric_socket_net_io->socket_info.sockClient = -1;
//		caric_socket_net_io->force_seek = 1;
	//}
	//强制range
	//caric_socket_net_io->file_attri.isSeek = 0;

	//__log("sockClient:%d, file type:%s, file isSeek:%d, file size:%d\n", caric_socket_net_io->socket_info.sockClient, caric_socket_net_io->file_attri.type, caric_socket_net_io->file_attri.isSeek, caric_socket_net_io->file_attri.size);

	return caric_socket_net_io;
}

ES_FILE* cacti_net_fopen(const char * url, const char * mode)
{
#ifndef DISK_CEDAR_TEST
	CACTI_FILE* net_f = NULL;
	cacti_socket_net_io* caric_socket_net_io;
	char link_name[64] = {0};

	wifi_get_linkName(link_name);
	if( 0 == eLIBs_strlen(link_name) )
	{
		return NULL;
	}

	cacti_lock();

	if( !(url[0] == 'h' && url[1] == 't' && url[2] == 't' && url[3] == 'p') )
	{
		CACTI_ERR_DEBUG("[NET IO]:cacti_fopen fail:%s\n", url);
		cacti_unlock();
		return NULL;
	}

	caric_socket_net_io = cacti_net_init( url);
	if( caric_socket_net_io == NULL )
	{
		cacti_comm_print("[NET IO]:cacti_fopen->cacti_net_init fail:", (char*)url);
		cacti_unlock();
		return NULL;
	}

	net_f = (CACTI_FILE*)malloc(sizeof(CACTI_FILE));
	if( net_f == NULL )
	{
		CACTI_ERR_DEBUG("[NET IO]:net_f alloc fail\n");
		cacti_unlock();
		return NULL;
	}
	eLIBs_memset(net_f, 0, sizeof(CACTI_FILE));

	net_f->param		= (void*)caric_socket_net_io;
	net_f->addr			= caric_socket_net_io->socket_info.host.addr;
	net_f->file_len 	= caric_socket_net_io->content_size;
	net_f->file_offset 	= 0;
	net_f->read_cnt     = 0;

	net_f->portnumber	= caric_socket_net_io->socket_info.portnumber;
	eLIBs_strcpy(net_f->host_addr, caric_socket_net_io->socket_info.host_addr);
	eLIBs_strcpy(net_f->host_file, caric_socket_net_io->socket_info.host_file);

	//__log("cacti_net_fopen:%x\n", net_f);

	cacti_unlock();

	return (ES_FILE*)net_f;
#else
	return eLIBs_fopen(url, mode);
#endif

}

#ifdef WLAN_SPEED_TEST
	static __u32 ac = 0, at = 0, st = 0;
#endif

__size cacti_net_fread(void * ptr, __size size, __size nmemb, ES_FILE * f)
{
#ifndef DISK_CEDAR_TEST
	CACTI_FILE * stream = (CACTI_FILE *)f;

	__size total_size = size*nmemb;
	int recv_size = 0;
	__u8*  ptr_buf = (__u8*)ptr;
	__size recv_cnt = 0;

	cacti_socket_net_io* cacti_param = NULL;
	vine_err_t err;
	int send_byte, totalsend, nbytes;
	int i = 0, b=0;
#ifdef WLAN_SPEED_TEST
	__u32 start_t;
#endif
	__u32 again_cnt = 0;

	char link_name[64] = {0};

#ifdef	CACTI_DBG_STA
	static __u32 startTest	= 0, wrapIdx;

	if(NULL == g_pDbgInfo)
	{
		CactiDbgInit();
		if(NULL == g_pDbgInfo){
			__log("[ERR]============AVS counter request failed!!============\n");
		}else{
			__log("============statistics of wifi use ratio start============\n");
		}
	}

	if(g_pDbgInfo)
	{
		wrapIdx	= g_pDbgInfo->index % CACTI_MAX_DEBUG_CNTR;
		g_pDbgInfo->lock.lock(&g_pDbgInfo->lock);
		CactiDbgStartIndex(g_pDbgInfo, wrapIdx);
		if(0 == startTest){
			startTest	= g_pDbgInfo->time[wrapIdx];
		}
	}
#endif

	wifi_get_linkName(link_name);
	if( 0 == eLIBs_strlen(link_name) )
	{
		return (__size)-1;
	}

	if( ((__s32)total_size) < 0 )
		return (__size)-2;
	else if( ((__s32)total_size) == 0 )
		return 0;

//again_read:

	cacti_lock();

	total_size = size*nmemb;
	recv_cnt = 0;


	//__log("%s(),LINE=%d\n",__func__,__LINE__);

	if( stream == NULL || ptr == NULL )
	{
		CACTI_ERR_DEBUG("[NET IO]:[cacti]err1:%x,%x\n", stream, ptr);
		cacti_unlock();
		return (__size)-2;
	}
	//__log("cacti_net_fread:%d(%d,%d,%d)\n", cacti_param->socket_info.sockClient, stream->file_len, stream->file_offset, total_size);

	if( stream->file_offset == stream->file_len )
	{
		CACTI_INF_DEBUG("[NET IO]:1.read net file end!\n");
		cacti_unlock();
		return (__size)-1;
	}

	if( total_size + stream->file_offset > stream->file_len )
		total_size = stream->file_len-stream->file_offset;
#ifdef WLAN_SPEED_TEST
	if( st == 0 )
		st = esKRNL_TimeGet();
	else if( esKRNL_TimeGet()-st >=20 && at != 0 )
	{
		__log("speed:%d kbyte/s\n", (ac*100)/(at*1024));

		esKSRV_SendMsg( (KMSG_USR_SYSTEM_WLAN_SPEED|((ac*100)/(at*1024))), 1 );

		st = esKRNL_TimeGet();
		ac = 0;
		at = 0;
	}
	start_t = esKRNL_TimeGet();
#endif
	cacti_param = (cacti_socket_net_io*)stream->param;
	if( cacti_param->is_pause == 1 || g_isstopFilenet == 1)
	{
		__log("cacti_net_fread 1 pause!\n");
		cacti_unlock();
		return 0;
	}
	//__log("cacti_net_fread:%d(%d,%d,%d)\n", cacti_param->socket_info.sockClient, stream->file_len, stream->file_offset, total_size);
	//注意:没有释放
	//__log("[NET IO]:Range: bytes=%d-%d\n", stream->file_offset, stream->file_offset+total_size-1);
	if( cacti_param->socket_info.sockClient == -1 )
	{
	#if 1
		__log("cacti_param->file_attri.isSeek =%d \n",cacti_param->file_attri.isSeek);
		if( cacti_param->file_attri.isSeek == 0 )
		{
			eLIBs_sprintf(cacti_param->socket_info.senfBuf, "GET /%s HTTP/1.1\r\n"
								 "Host: %s\r\n"
								 "%s"
								 "Range: bytes=0-\r\n"
								 "Connection: Close\r\n"
								 "Icy-MetaData: 1\r\n\r\n",
								 cacti_param->socket_info.host_file, cacti_param->socket_info.host_addr, cacti_param->socket_info.httphead_ext);
		}
		else
		{
			eLIBs_sprintf(cacti_param->socket_info.senfBuf, "GET /%s HTTP/1.1\r\n"
								 "Host: %s\r\n"
								 "%s"
								 "Range: bytes=%d-%d\r\n"//"Range: bytes=0 - 499\r\n"
								 "Connection: Close\r\n"
								 "Icy-MetaData: 1\r\n\r\n",
								 cacti_param->socket_info.host_file, cacti_param->socket_info.host_addr, cacti_param->socket_info.httphead_ext,
								 stream->file_offset, stream->file_offset+total_size-1);
		}
	#else
		eLIBs_sprintf(cacti_param->socket_info.senfBuf, "GET /%s HTTP/1.1\r\n"
							 "Accept: */*\r\n"
							 "Accept-Language: zh-cn\r\n"
							 "%s"
							 "Host: %s:%d\r\n"
							 "Range: bytes=%d-%d\r\n"//"Range: bytes=0 - 499\r\n"
							 "Connection: Close\r\n\r\n",//Connection:Keep-Alive     Connection: Close
							 cacti_param->socket_info.host_file, cacti_param->socket_info.httphead_ext, cacti_param->socket_info.host_addr, cacti_param->socket_info.portnumber,
							 stream->file_offset, stream->file_offset+total_size-1);
	#endif
		//CACTI_INF_DEBUG("[NET IO]:%s", cacti_param->socket_info.senfBuf);/*准备request，将要发送给主机*/
		//cacti_comm_print("cacti_net_fread senfBuf:", cacti_param->socket_info.senfBuf);

		wifi_reset_signal();
		cacti_param->socket_info.sockClient=vine_socket(VINE_AF_INET, VINE_SOCK_STREAM, 0);// AF_INET ..tcp连接
		//初始化连接与端口号
		eLIBs_memset(&cacti_param->socket_info.addrSrv, 0, sizeof(cacti_param->socket_info.addrSrv));
		cacti_param->socket_info.addrSrv.sin_len = sizeof(cacti_param->socket_info.addrSrv);
		cacti_param->socket_info.addrSrv.sin_addr.s_addr = cacti_param->socket_info.host.addr;
		cacti_param->socket_info.addrSrv.sin_family = VINE_AF_INET;
		cacti_param->socket_info.addrSrv.sin_port = VINE_PP_HTONS(cacti_param->socket_info.portnumber);
		wifi_reset_signal();
		err = vine_connect(cacti_param->socket_info.sockClient, (struct vine_sockaddr*)&cacti_param->socket_info.addrSrv, sizeof(cacti_param->socket_info.addrSrv));
		if( err != VINE_ERR_OK )
		{
			CACTI_ERR_DEBUG("[NET IO]:connect web server fail, %d!\n", err);
			vine_closesocket(cacti_param->socket_info.sockClient);
			cacti_param->socket_info.sockClient = -1;
			cacti_unlock();
			return (__size)-2;
		}

		cacti_param->socket_info.recv_timeout = 10*1000;
		vine_setsockopt(cacti_param->socket_info.sockClient, VINE_SOL_SOCKET, VINE_SO_RCVTIMEO, ((const void *)(&cacti_param->socket_info.recv_timeout)), sizeof(int));

		/*发送http请求request*/
		send_byte = 0;
		totalsend = 0;
		nbytes=eLIBs_strlen(cacti_param->socket_info.senfBuf);
		while(totalsend < nbytes)
		{
			wifi_reset_signal();
			send_byte = vine_send(cacti_param->socket_info.sockClient, cacti_param->socket_info.senfBuf + totalsend, nbytes - totalsend, 0);
			if(send_byte==-1)
			{
				CACTI_ERR_DEBUG("[NET IO]:send error!%d\n", send_byte);
				vine_closesocket(cacti_param->socket_info.sockClient);
				cacti_param->socket_info.sockClient = -1;
				cacti_unlock();
				return (__size)-2;
			}
			totalsend+=send_byte;
			CACTI_INF_DEBUG("[NET IO]:%d bytes send OK!\n\n", totalsend);
		}

		 /* 连接成功了，接收http响应，response */
		i = 0;
		b = 0;
		while(i < 4)
		{
			int one_byte;
			wifi_reset_signal();
			one_byte = vine_recv(cacti_param->socket_info.sockClient,&cacti_param->socket_info.recvBuf[b],1, 0);
			if( one_byte != 1 )
			{
				CACTI_ERR_DEBUG("[url]:vine_recv one byte error!%d, %d\n", one_byte, __LINE__);
				vine_closesocket(cacti_param->socket_info.sockClient);
				cacti_param->socket_info.sockClient = -1;
				cacti_unlock();
				return (__size)-2;
			}

			if(cacti_param->socket_info.recvBuf[b] == '\r' || cacti_param->socket_info.recvBuf[b] == '\n')
				i++;
			else
				i = 0;
			//__log("%c", cacti_param->socket_info.recvBuf[b]);/*把http头信息打印在屏幕上*/
			b++;
		}
		cacti_param->socket_info.recvBuf[b] = '\0';
	}
	else
	{
		;//CACTI_ERR_DEBUG("\n\n[NET IO]:note, this socket!\n\n");
	}

	recv_size = 0;
	while(total_size > 0)
	{
		if( cacti_param->is_pause == 1 || g_isstopFilenet == 1 )
		{
			__log("cacti_net_fread 2 pause!\n");
			break;
		}
		wifi_reset_signal();
		recv_size = vine_recv(cacti_param->socket_info.sockClient, &ptr_buf[recv_cnt], total_size, 0);
		if( recv_size == -1 )
		{
#if 0
			{
				vine_closesocket(cacti_param->socket_info.sockClient);
				cacti_param->socket_info.sockClient = -1;
				cacti_unlock();
				if( again_cnt < 3 )
				{
					again_cnt++;
					goto again_read;
				}
				else
				{
					CACTI_ERR_DEBUG("[NET IO]:cacti_fread:recv error!(%d <%d,%d> %d), %d\n", recv_size, recv_cnt, size*nmemb, stream->file_offset, again_cnt);
					return (__size)-2;
				}
			}
#else
			{
				CACTI_ERR_DEBUG("[NET IO]:cacti_fread:recv error!(%d <%d,%d> %d), %d\n", recv_size, recv_cnt, size*nmemb, stream->file_offset, again_cnt);
				break;
			}
#endif
		}
		else if( recv_size == 0 )
		{
			CACTI_ERR_DEBUG("[NET IO]:cacti_fread:recv_size = 0, (%d,%d), (%d,%d)\n", size*nmemb, recv_cnt, stream->file_offset, stream->file_len);
#if 0
			vine_closesocket(cacti_param->socket_info.sockClient);
			cacti_param->socket_info.sockClient = -1;
			return (__size)-2;
#else
			break;
#endif
		}
		recv_cnt   += recv_size;
		total_size -= recv_size;
	}
	//if( esKRNL_TimeGet() - st >= 400 )
	//{
	//	CACTI_ERR_DEBUG("[NET IO]:cacti_fread time out(%d <%d,%d> %d)\n", recv_size, recv_cnt, size*nmemb, stream->file_offset);
	//}






	cacti_decode_key(ptr_buf, stream->file_offset, recv_cnt);

	#if 1
		if( size*nmemb - total_size + stream->file_offset >= stream->file_len && cacti_param->chunked == 1 )
		{
			vine_recv(cacti_param->socket_info.sockClient,&cacti_param->socket_info.recvBuf[0],2, 0);
			b = 0;
			i = 0;
			while( i < 2)
			{
				int one_byte;
				wifi_reset_signal();
				one_byte = vine_recv(cacti_param->socket_info.sockClient,&cacti_param->socket_info.recvBuf[b],1, 0);
				if( one_byte != 1 )
				{
					CACTI_ERR_DEBUG("[url]:vine_recv one byte error!%d, %d\n", one_byte, __LINE__);
					break;
				}

				//__log("L%d:%x,%c\n", __LINE__, cacti_param->socket_info.recvBuf[b], cacti_param->socket_info.recvBuf[b]);

				if(cacti_param->socket_info.recvBuf[b] == '\r' || cacti_param->socket_info.recvBuf[b] == '\n')
					i++;
				else
					i = 0;
				b++;

			}
			cacti_param->content_size += cacti_strHexToInt(cacti_param->socket_info.recvBuf, b-2);
			stream->file_len = cacti_param->content_size;
			//__log("L%d:chunked:%d\n", __LINE__, cacti_param->content_size);
		}
	#endif


	CACTI_INF_DEBUG("[NET IO]:(%d,%d) bytes recv OK!\n\n", size*nmemb, recv_cnt);
	stream->file_offset += recv_cnt;

	//note:Connection:

	//if( g_socket_close == 1)
	if( cacti_param->file_attri.isSeek == 1 && cacti_param->force_seek == 1)
	{
		__log("cacti_param->file_attri.isSeek %d,cacti_param->force_seek %d\n",cacti_param->file_attri.isSeek,cacti_param->force_seek);
		vine_closesocket(cacti_param->socket_info.sockClient);
		cacti_param->socket_info.sockClient = -1;
	}
#ifdef WLAN_SPEED_TEST
	at += (esKRNL_TimeGet()-start_t);
	ac += recv_cnt;
#endif
	stream->read_cnt += recv_cnt;

	//{
	//	//if( recv_cnt == 4096 )
	//	{
	//		int i = 0;
	//		for( i = 0; i < 1024; i++ )
	//			__log("%c", ptr_buf[i]);
	//	}
	//	__log("\n");
	//}

	cacti_unlock();
#ifdef	CACTI_DBG_STA
	if(g_pDbgInfo)
	{
		CactiDbgCountIndex(g_pDbgInfo, wrapIdx);
		g_pDbgInfo->testTime[wrapIdx]	= CactiDbgTimerGet(startTest);

		g_pDbgInfo->useRate[wrapIdx]	= g_pDbgInfo->totalTime[wrapIdx] * 100 / g_pDbgInfo->testTime[wrapIdx];
		__log("============[%d] thisTime = %dUS	testTime = %dUS============\n",	wrapIdx, g_pDbgInfo->time[wrapIdx], g_pDbgInfo->testTime[wrapIdx]);
		if(g_pDbgInfo->testTime[wrapIdx] > 100000000)
		{
			startTest	= 0;
			__log("============testTime = %dUS	totalReadTime = %dUS	useRate = %d	percent============\n",	\
							g_pDbgInfo->testTime[wrapIdx],	g_pDbgInfo->totalTime[wrapIdx], g_pDbgInfo->useRate[wrapIdx]);

			++ g_pDbgInfo->index;
			wrapIdx	= g_pDbgInfo->index % CACTI_MAX_DEBUG_CNTR;
			g_pDbgInfo->time[wrapIdx]		= 0;
			g_pDbgInfo->maxTime[wrapIdx]	= 0;
			g_pDbgInfo->totalTime[wrapIdx]	= 0;
			g_pDbgInfo->counter[wrapIdx]	= 0;
			g_pDbgInfo->testTime[wrapIdx]	= 0;
			g_pDbgInfo->useRate[wrapIdx]	= 0;
		}
		g_pDbgInfo->lock.unlock(&g_pDbgInfo->lock);
	}
#endif
	if( size*nmemb == recv_cnt )
	{
		return nmemb;
	}
	else if( size*nmemb > recv_cnt )
	{
		//CACTI_ERR_DEBUG("[NET IO]:2.net file read end!, (%d,%d)\n", size*nmemb, recv_cnt);
		return recv_cnt/size;
	}
	else
	{
		CACTI_ERR_DEBUG("[NET IO]:[cacti]err2:%d,%d\n", size*nmemb, recv_cnt);
		return 0;
	}
#else
	return eLIBs_fread(ptr, size, nmemb, f);
#endif
}

int cacti_net_fseek(ES_FILE * f, __s32 offset, int whence)
{
#ifndef DISK_CEDAR_TEST
	CACTI_FILE * stream = (CACTI_FILE *)f;
	cacti_socket_net_io* cacti_param;
	__s32 file_offset = 0;

	if( stream == NULL )
		return -1;

	__log("cacti_net_fseek whence= %d\n",whence);
	cacti_lock();

	if( whence == CACTI_SEEK_SET )
	{
		file_offset = offset;
	}
	else if( whence == CACTI_SEEK_CUR )
	{
		file_offset = stream->file_offset+offset;
	}
	else if( whence == CACTI_SEEK_END )
	{
		file_offset = stream->file_len+offset;
	}
	else
	{
		cacti_unlock();
		return -1;
	}


	if( file_offset > stream->file_len )
	{
		CACTI_ERR_DEBUG("[NET IO]:cacti_fseek err:%d,%d,%d\n", whence, file_offset, stream->file_len);
		cacti_unlock();
		return -1;
	}

	cacti_param = (cacti_socket_net_io*)stream->param;
	cacti_param->file_attri.isSeek = 1;//

	if( cacti_param->file_attri.isSeek == 0 )
	{
		CACTI_ERR_DEBUG("\n\n[NET IO]:cacti_fseek err, don't support seek\n\n");
		return -1;
	}

	stream->file_offset = file_offset;

	__log("isSeek %d,force_seek %d stream->file_offset=%d \n",cacti_param->file_attri.isSeek,cacti_param->force_seek,stream->file_offset);
	if( cacti_param->file_attri.isSeek == 1 )
	{
		cacti_param->force_seek = 1;
		if(cacti_param->socket_info.sockClient != -1)
		{
			vine_closesocket(cacti_param->socket_info.sockClient);
			cacti_param->socket_info.sockClient = -1;
		}
	}

	cacti_unlock();

	return 0;
#else
	return eLIBs_fseek(f, offset, whence);
#endif
}

__s32 cacti_net_ftell(ES_FILE * f)
{
#ifndef DISK_CEDAR_TEST
	CACTI_FILE * stream = (CACTI_FILE *)f;

	if( stream == NULL )
		return -1;

	return stream->file_offset;
#else
	return eLIBs_ftell(f);
#endif
}

int cacti_net_fclose(ES_FILE * f)
{
#ifndef DISK_CEDAR_TEST
	CACTI_FILE * stream = (CACTI_FILE *)f;
	cacti_socket_net_io* cacti_param;

	cacti_lock();

	//__log("cacti_net_fclose:%x\n", f);
	if( stream )
	{
		cacti_param = (cacti_socket_net_io*)stream->param;

		if( cacti_param != NULL )
		{
			//__log("[NET IO]:net read_cnt:%d(%d,%d)\n", cacti_param->socket_info.sockClient, stream->read_cnt, stream->file_len);

			if( cacti_param->socket_info.sockClient != -1 )
			{
				vine_closesocket(cacti_param->socket_info.sockClient);
				cacti_param->socket_info.sockClient = -1;
			}
			free(cacti_param);
		}
		free(stream);
	}

	cacti_unlock();
	return 0;
#else
	return eLIBs_fclose(f);
#endif
}

cacti_file_attri* cacti_net_fattri(ES_FILE * f)
{
	CACTI_FILE * stream = (CACTI_FILE *)f;
	cacti_socket_net_io* cacti_param;

	if( stream == NULL )
		return NULL;
	//__log("cacti_net_fattri:%x\n", f);

	cacti_param = (cacti_socket_net_io*)stream->param;

	return &cacti_param->file_attri;
}

__s32 cacti_net_fpause(ES_FILE * f)
{
	CACTI_FILE * stream = (CACTI_FILE *)f;
	cacti_socket_net_io* cacti_param;

	if( f == NULL )
	{
		g_isstopFilenet = 1;
		return 0;
	}

	if( stream == NULL )
		return NULL;
	//__log("cacti_net_fpause:%x\n", f);

	cacti_param = (cacti_socket_net_io*)stream->param;

	cacti_param->is_pause = 1;

	return 0;
}

__s32 cacti_net_fresume(ES_FILE * f)
{
	CACTI_FILE * stream = (CACTI_FILE *)f;
	cacti_socket_net_io* cacti_param;

	if( f == NULL )
	{
		g_isstopFilenet = 0;
		return 0;
	}

	if( stream == NULL )
		return NULL;

	//__log("cacti_net_fresume:%x\n", f);

	cacti_param = (cacti_socket_net_io*)stream->param;

	cacti_param->is_pause = 0;

	return 0;
}

void cacti_net_key_open(void)
{
	g_iskeyOpen = 1;
}

void cacti_net_key_close(void)
{
	g_iskeyOpen = 0;
}

void cacti_net_set_video(__s32 video_flage)
{
	__log("\n\ncacti_net_set_video\n\n");//;//g_socket_close = video_flage;
}

void cacti_net_dbg_report_time(__s32 _index)
{
	#ifdef	CACTI_DBG_STA
	if(g_pDbgInfo)
	{
		CactiDbgReportTime(g_pDbgInfo, _index);
	}
	else
	{
		__log("WRN: info point g_pDbgInfo is NULL\n");
	}
	#else
	__log("WRN: report function is not available!!\n");
	#endif
}




