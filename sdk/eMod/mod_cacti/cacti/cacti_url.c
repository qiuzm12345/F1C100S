/*
********************************************************************************
*                                cacti for url
*
*                (c) Copyright 2015-2017, All winners Co,Ld.
*                        All Right Reserved
*
* FileName		:  cacti_url.c
*
* Author		:  Kingvan  <kingvan@allwinnertech.com>
*
* Date			:  2015/09/02
*
* History:
*		<time> 			<author>	 <version >		<desc>
*	   2015/09/02		Kingvan			1.0			build this file
*
********************************************************************************
*/

#include "cacti_i.h"

extern __u8 g_isstopGet;
#if 1
 #include "mbedtls/config.h"
 #include "mbedtls/platform.h"
 #include "mbedtls/net.h"
 #include "mbedtls/debug.h"
 #include "mbedtls/ssl.h"
 #include "mbedtls/entropy.h"
 #include "mbedtls/ctr_drbg.h"
 #include "mbedtls/error.h"
 #include "mbedtls/certs.h"
 #define SERVER_PORT "443"
 #define SERVER_NAME "mp.weixin.qq.com"
 //#define SERVER_NAME "localhost"
 //#define SERVER_NAME "112.80.248.74"
 #define GET_REQUEST "GET / HTTP/1.1\r\n\r\n"
 #define DEBUG_LEVEL 1
 #define POSTFILE_BUFLEN 1024 * 1024 // 1M bytes
 char Location_Url_Temp[2083]={0,};//max url length of Internet Explorer
 int is_location=0;
 static char* cacti_post_url_file_ssl(char* url, char* filePath, int* content_len, int* is_text);

 static char* cacti_get_url_content_ssl(char* url_temp, int* str_text_len, int* is_text, char* response);
#endif

 //长字符串消息打印
 static void printf_string(const char* buf)
 {
	int i = 0;
	int len = eLIBs_strlen(buf);

	for( i = 0; i < len; i++ )
		__log("%c", buf[i]);

	__log("\n");
 }

extern int eLIBs_atoi(const char *s);
static char* cacti_post_url_file(char* url, char* filePath, int* content_len, int* is_text);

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
	else if(!eLIBs_strncmp(url, "https://", eLIBs_strlen("https://")))
		*port = 443;
	else
	{
		*port = 80;
	}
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

static int cacti_getKeyFirstContent(char* str, const char* key, char* content)
{
	char* temp_s;
	__s32 cntnt_len;

	temp_s = cacti_comm_strstr(str, (char*)key);
	if( temp_s == NULL )
		return -1;

	cntnt_len = temp_s-str;

	eLIBs_strncpy(content, str, cntnt_len);

	return 0;
}


static int cacti_strcpy_line(char* src, char* dest)
{
	int len = 0;

	if( dest == NULL || src == NULL )
		return 0;

	while( (*src) != '\0' && (*src) != '\n'  )
	{
		if( (*src) != '\r' )
		{
			(*dest) = (*src);
			dest++;
			src++;
		}
		else
		{
			src++;
		}

		len++;
	}

	if( (*src) == '\n' )
	{
		(*dest) = '\n';
		len++;
	}

	return len;
}

static int cacti_m3u8AddHost(char** ppm3u8, __s32* m3u8_len, const char* host)
{
	char* pm3u8_temp;
	char* pnew_m3u8 = NULL, *pnew_m3u8_temp = NULL;
	__s32 new_m3u8_len = 0, offset = 0, host_len = 0;

	if( host == NULL || eLIBs_strlen(host) == 0 )
		return -1;

	host_len = eLIBs_strlen(host);
	pm3u8_temp = *ppm3u8;

	if( 0 != eLIBs_strncmp(pm3u8_temp, "#EXTM3U", 7) )
		return -1;

	pnew_m3u8 = malloc(1024*1024);
	if(pnew_m3u8 == NULL)
		return -1;

	pnew_m3u8_temp = pnew_m3u8;
	while( (*m3u8_len) > 2 )
	{
		if( pm3u8_temp[0] != '#' )
		{
			eLIBs_strcpy(pnew_m3u8, host);
			pnew_m3u8 += host_len;
			new_m3u8_len += host_len;

			offset = cacti_strcpy_line( pm3u8_temp, pnew_m3u8 );
			pm3u8_temp += offset;
			pnew_m3u8 += offset;
			new_m3u8_len += offset;
			(*m3u8_len) -= offset;
		}
		else
		{
			offset = cacti_strcpy_line( pm3u8_temp, pnew_m3u8 );
			pm3u8_temp += offset;
			pnew_m3u8 += offset;
			new_m3u8_len += offset;
			(*m3u8_len) -= offset;
		}
	}

	free(*ppm3u8);
	*ppm3u8 = pnew_m3u8_temp;
	*m3u8_len = new_m3u8_len;

	return 0;
}

static void cacti_url_get_actualurl_httphead(char *dstUrl, char *srcUrl, char* httphead_ext, char* headInfo_mid)
{
	char *str_offset, *str_httphead_ext, *str_headInfo_mid;

	if( dstUrl == NULL || srcUrl == NULL || httphead_ext == NULL )
		return;

	str_httphead_ext = eLIBs_strstr(srcUrl, CACTI_HTTPHEAD_EXT_FLAG);
	if( str_httphead_ext == NULL )
	{
		if( headInfo_mid != NULL )
		{
			str_headInfo_mid = eLIBs_strstr(headInfo_mid, "User-Agent:");
			if( str_headInfo_mid == NULL )
			{
				eLIBs_strcpy(httphead_ext, "User-Agent: Mozilla/4.0 (compatible; MSIE 5.01; Windows NT 5.0)\r\n");
			}
		}
		else
		{
			eLIBs_strcpy(httphead_ext, "User-Agent: Mozilla/4.0 (compatible; MSIE 5.01; Windows NT 5.0)\r\n");
		}
		eLIBs_strcpy(dstUrl, srcUrl);
	}
	else
	{
		eLIBs_strncpy(dstUrl, srcUrl, str_httphead_ext-srcUrl);

		str_httphead_ext += eLIBs_strlen(CACTI_HTTPHEAD_EXT_FLAG);
		str_offset = eLIBs_strstr(str_httphead_ext, "User-Agent:");
		if( str_offset == NULL )
		{
			if( headInfo_mid != NULL )
			{
				str_headInfo_mid = eLIBs_strstr(headInfo_mid, "User-Agent:");
				if( str_headInfo_mid == NULL )
				{
					eLIBs_strcpy(httphead_ext, "User-Agent: Mozilla/4.0 (compatible; MSIE 5.01; Windows NT 5.0)\r\n");
				}
			}
			else
			{
				eLIBs_strcpy(httphead_ext, "User-Agent: Mozilla/4.0 (compatible; MSIE 5.01; Windows NT 5.0)\r\n");
			}
		}
		eLIBs_strcat(httphead_ext, str_httphead_ext);
	}
}

static char* cacti_url_execute_request(char* host_name, int port, char* request, int* content_len)
{
	vine_err_t err;

	cacti_socket_info* cacti_html_param;

	int send_byte, totalsend, nbytes;

	char* content = NULL;
	int chunk_size = 0;
	int chunks_size = 0;
	int i = 0, b=0;
	char link_name[64] = {0};

	wifi_get_linkName(link_name);
	if( 0 == eLIBs_strlen(link_name) )
	{
		return NULL;
	}

	cacti_lock();

	*content_len = 0;

	cacti_html_param = cacti_alloc_socket_info();
	if( cacti_html_param == NULL )
	{
		CACTI_ERR_DEBUG("[url]:malloc fail\n");
		cacti_unlock();
		return NULL;
	}

	wifi_reset_signal();
	err = vine_dns_gethostbyname(host_name, &cacti_html_param->host);
	if( err != VINE_ERR_OK )
	{
		CACTI_ERR_DEBUG("[url]:http dns error\n");
		cacti_free_socket_info(cacti_html_param);
		cacti_unlock();
		return NULL;
	}
	cacti_html_param->portnumber = port;
	eLIBs_strcpy(cacti_html_param->senfBuf, request);

	wifi_reset_signal();
	cacti_html_param->sockClient=vine_socket(VINE_AF_INET, VINE_SOCK_STREAM, 0);// AF_INET ..tcp连接
	//初始化连接与端口号
	eLIBs_memset(&cacti_html_param->addrSrv, 0, sizeof(cacti_html_param->addrSrv));
	cacti_html_param->addrSrv.sin_len = sizeof(cacti_html_param->addrSrv);
	cacti_html_param->addrSrv.sin_addr.s_addr = cacti_html_param->host.addr;
	cacti_html_param->addrSrv.sin_family = VINE_AF_INET;
	cacti_html_param->addrSrv.sin_port = VINE_PP_HTONS(cacti_html_param->portnumber);
	wifi_reset_signal();
	err = vine_connect(cacti_html_param->sockClient, (struct vine_sockaddr*)&cacti_html_param->addrSrv, sizeof(cacti_html_param->addrSrv));
	if( err != VINE_ERR_OK )
	{
		CACTI_ERR_DEBUG("[url]:connect web server fail, %d!\n", err);
		vine_closesocket(cacti_html_param->sockClient);
		cacti_free_socket_info(cacti_html_param);
		cacti_unlock();
		return NULL;
	}

	/*发送http请求request*/
	send_byte = 0;
	totalsend = 0;
	nbytes = eLIBs_strlen(cacti_html_param->senfBuf);
	CACTI_INF_DEBUG("request:%d\n", nbytes);
	while(totalsend < nbytes)
	{
		wifi_reset_signal();
		send_byte = vine_send(cacti_html_param->sockClient, cacti_html_param->senfBuf + totalsend, nbytes - totalsend, 0);
		if(send_byte == -1 )
		{
			CACTI_ERR_DEBUG("[url]:send error!%d\n", send_byte);
			vine_closesocket(cacti_html_param->sockClient);
			cacti_free_socket_info(cacti_html_param);
			cacti_unlock();
			return NULL;
		}
		totalsend+=send_byte;
		CACTI_INF_DEBUG("[url]:%d bytes send OK!\n\n", totalsend);
	}

	 /* 连接成功了，接收http响应，response */
	i = 0;
	b = 0;
	while(i < 4)
	{
		int one_byte;
		wifi_reset_signal();
		one_byte = vine_recv(cacti_html_param->sockClient,&cacti_html_param->recvBuf[b],1, 0);
		if( one_byte != 1 )
		{
			CACTI_ERR_DEBUG("[url]:vine_recv one byte error!%d, %d\n", one_byte, __LINE__);
			vine_closesocket(cacti_html_param->sockClient);
			cacti_free_socket_info(cacti_html_param);
			cacti_unlock();
			return NULL;
		}

		if(cacti_html_param->recvBuf[b] == '\r' || cacti_html_param->recvBuf[b] == '\n')
			i++;
		else
			i = 0;
		CACTI_INF_DEBUG("%c", cacti_html_param->recvBuf[b]);/*把http头信息打印在屏幕上*/
		b++;
		if( b >= 3071 )
		{
			CACTI_ERR_DEBUG("[url]:%s, response is over 1024Byte\n", host_name);
			break;
		}
	}
	cacti_html_param->recvBuf[b] = '\0';

	if( cacti_comm_strstr(cacti_html_param->recvBuf, "Transfer-Encoding: chunked") != NULL )
	{
	NEXT_CHUNK:
		b = 0;
		i = 0;
		while( i < 2 )
		{
			int one_byte;
			wifi_reset_signal();
			one_byte = vine_recv(cacti_html_param->sockClient,&cacti_html_param->recvBuf[b],1, 0);
			if( one_byte != 1 )
			{
				CACTI_ERR_DEBUG("[url]:vine_recv one byte error!%d, %d\n", one_byte, __LINE__);
				vine_closesocket(cacti_html_param->sockClient);
				cacti_free_socket_info(cacti_html_param);
				free(content);
				cacti_unlock();
				return NULL;
			}

			CACTI_INF_DEBUG("%c", cacti_html_param->recvBuf[b]);
			if(cacti_html_param->recvBuf[b] == '\r' || cacti_html_param->recvBuf[b] == '\n')
				i++;
			else
				i = 0;
			b++;
		}
		chunk_size = cacti_strHexToInt(cacti_html_param->recvBuf, b-2);
		chunks_size += chunk_size;
		CACTI_INF_DEBUG("[url]:chunk_size=%d\n", chunk_size);
		if( chunk_size != 0 )
		{
			if( content == NULL )
				content = malloc(chunk_size+1);
			else
				content = realloc(content, (*content_len)+chunk_size+1);

			if( content == NULL )
				CACTI_ERR_DEBUG("[url]:text content alloc fail\n");

			nbytes = 0;
			while( nbytes != chunk_size )
			{
				int recv_ret;
				wifi_reset_signal();
				recv_ret = vine_recv(cacti_html_param->sockClient, &content[nbytes+(*content_len)], (chunk_size-nbytes), 0);
				if( recv_ret == 0 || recv_ret < 0 )
				{
					CACTI_ERR_DEBUG("[url]:recv content size (%d != %d)\n", nbytes ,chunk_size);
					vine_closesocket(cacti_html_param->sockClient);
					cacti_free_socket_info(cacti_html_param);
					free(content);
					cacti_unlock();
					return NULL;
				}
				nbytes += recv_ret;
			}
			CACTI_INF_DEBUG("[url]:content=%s\n", content);

			(*content_len) += nbytes;

			wifi_reset_signal();
			vine_recv(cacti_html_param->sockClient, cacti_html_param->recvBuf,2, 0);

			goto NEXT_CHUNK;
		}
	}
	else
	{
		char* temp_s = cacti_comm_strstr(cacti_html_param->recvBuf, "Content-Length: ");
		__s32 content_size = 0, index = 0;

		if( temp_s != NULL )
		{
			(*content_len) = cacti_strIntToInt(temp_s+eLIBs_strlen("Content-Length: "), 16);
			content = malloc((*content_len)+1);

			content_size = (*content_len);
			while(content_size > 0)
			{
				wifi_reset_signal();
				nbytes = vine_recv(cacti_html_param->sockClient, &content[index], (*content_len)-index, 0);
				if( nbytes == 0 || nbytes == -1 )
				{
					CACTI_ERR_DEBUG("[url]:recv end!\n");
					vine_closesocket(cacti_html_param->sockClient);
					cacti_free_socket_info(cacti_html_param);
					free(content);
					cacti_unlock();
					return NULL;
				}
				content_size -= nbytes;
				index += nbytes;
			}
			if( content_size != 0 )
				CACTI_ERR_DEBUG("[url]:recv content size (%d != %d)\n", index ,(*content_len));
		}
		else
		{
			CACTI_INF_DEBUG("[url]:%s\n", cacti_html_param->recvBuf);
		}
	}

	if( content != NULL )
	{
		content[*content_len] = '\0';
		(*content_len) += 1;
	}

	/* 结束通讯 */
	vine_closesocket(cacti_html_param->sockClient);

	cacti_free_socket_info(cacti_html_param);

	cacti_unlock();

	return content;
}

static char* cacti_post_url_content(char* url, char* post_content, int post_len, int* content_len, int* is_text, char* headInfo_mid)
{
	vine_err_t err;

	cacti_socket_info* cacti_html_param;

	int send_byte, totalsend, nbytes;

	char* content = NULL;
	int chunk_size = 0;
	int chunks_size = 0;
	int i = 0, b=0;
	char link_name[64] = {0};
	int iscompress = 0;

	wifi_get_linkName(link_name);
	if( 0 == eLIBs_strlen(link_name) )
	{
		return NULL;
	}

	if( !(url[0] == 'h' && url[1] == 't' && url[2] == 't' && url[3] == 'p') )
	{
		CACTI_ERR_DEBUG("[url]:cacti_post_url_content fail:%s\n", url);
		return NULL;
	}

	cacti_lock();

	*content_len = 0;

	cacti_html_param = cacti_alloc_socket_info();
	if( cacti_html_param == NULL )
	{
		CACTI_ERR_DEBUG("[url]:malloc fail\n");
		cacti_unlock();
		return NULL;
	}

	cacti_url_get_actualurl_httphead(cacti_html_param->url, url, cacti_html_param->httphead_ext, headInfo_mid);
	url = cacti_html_param->url;

	(*is_text) = 0;

	cacti_getUrlInfo(url, cacti_html_param->host_addr, cacti_html_param->host_file, &cacti_html_param->portnumber);/*分析网址、端口、文件名等*/
	CACTI_INF_DEBUG("[url]:webhost:%s\n", cacti_html_param->host_addr);
	CACTI_INF_DEBUG("[url]:hostfile:%s\n", cacti_html_param->host_file);
	CACTI_INF_DEBUG("[url]:portnumber:%d\n\n", cacti_html_param->portnumber);

	wifi_reset_signal();
	err = vine_dns_gethostbyname(cacti_html_param->host_addr, &cacti_html_param->host);
	if( err != VINE_ERR_OK )
	{
		CACTI_ERR_DEBUG("[url]:http dns error\n");
		cacti_free_socket_info(cacti_html_param);
		cacti_unlock();
		return NULL;
	}
	if( headInfo_mid == NULL )
	{
		eLIBs_sprintf(cacti_html_param->senfBuf,
						 "POST /%s HTTP/1.1\r\n"
						 "%s"
						 "Host: %s\r\n"
						 "Content-Type: application/x-www-form-urlencoded\r\n"
						 "Content-Length: %d\r\n"
						 "Accept-Encoding: gzip, deflate\r\n"//增加压缩请求
						 "Connection: Close\r\n\r\n",
						 cacti_html_param->host_file, cacti_html_param->httphead_ext, cacti_html_param->host_addr, post_len/*eLIBs_strlen(post_content)*/);
	}
	else
	{
		if( cacti_html_param->portnumber == 80 )
		{
			eLIBs_sprintf(cacti_html_param->senfBuf,
							 "POST /%s HTTP/1.1\r\n"
							 "Host: %s\r\n"
							 //"Content-Type: application/x-www-form-urlencoded\r\n"
							 //"Content-Length: %d\r\n"

							 "%s"
							 "%s"

							 //"Accept-Encoding: gzip, deflate\r\n"//增加压缩请求
							 "Connection: Close\r\n\r\n",
							 cacti_html_param->host_file, cacti_html_param->host_addr, /*eLIBs_strlen(post_content),*/ headInfo_mid, cacti_html_param->httphead_ext);
		}
		else
		{
			eLIBs_sprintf(cacti_html_param->senfBuf,
							 "POST /%s HTTP/1.1\r\n"
							 "Host: %s:%d\r\n"
							 //"Content-Type: application/x-www-form-urlencoded\r\n"
							 //"Content-Length: %d\r\n"

							 "%s"
							 "%s"

							 //"Accept-Encoding: gzip, deflate\r\n"//增加压缩请求
							 "Connection: Close\r\n\r\n",
							 cacti_html_param->host_file, cacti_html_param->host_addr, cacti_html_param->portnumber, /*eLIBs_strlen(post_content),*/ headInfo_mid, cacti_html_param->httphead_ext);
		}
	}
	//CACTI_INF_DEBUG("%s", cacti_html_param->senfBuf);/*准备request，将要发送给主机*/
	//cacti_comm_print("cacti_post_url_content senfBuf:", cacti_html_param->senfBuf);

	wifi_reset_signal();
	cacti_html_param->sockClient=vine_socket(VINE_AF_INET, VINE_SOCK_STREAM, 0);// AF_INET ..tcp连接
	//初始化连接与端口号
	eLIBs_memset(&cacti_html_param->addrSrv, 0, sizeof(cacti_html_param->addrSrv));
	cacti_html_param->addrSrv.sin_len = sizeof(cacti_html_param->addrSrv);
	cacti_html_param->addrSrv.sin_addr.s_addr = cacti_html_param->host.addr;
	cacti_html_param->addrSrv.sin_family = VINE_AF_INET;
	cacti_html_param->addrSrv.sin_port = VINE_PP_HTONS(cacti_html_param->portnumber);
	wifi_reset_signal();
	err = vine_connect(cacti_html_param->sockClient, (struct vine_sockaddr*)&cacti_html_param->addrSrv, sizeof(cacti_html_param->addrSrv));
	if( err != VINE_ERR_OK )
	{
		CACTI_ERR_DEBUG("[url]:connect web server fail, %d!\n", err);
		vine_closesocket(cacti_html_param->sockClient);
		cacti_free_socket_info(cacti_html_param);
		cacti_unlock();
		return NULL;
	}

	if( cacti_html_param->fwlan != NULL )
	{
		eLIBs_fioctrl(cacti_html_param->fwlan, USBH_WLAN_UP_ACCELERATOR, 1, 0);
	}

	/*发送http请求request*/
	send_byte = 0;
	totalsend = 0;
	nbytes = eLIBs_strlen(cacti_html_param->senfBuf);
	CACTI_INF_DEBUG("request:%d\n", nbytes);
	while(totalsend < nbytes)
	{
		wifi_reset_signal();
		send_byte = vine_send(cacti_html_param->sockClient, cacti_html_param->senfBuf + totalsend, nbytes - totalsend, 0);
		if(send_byte == -1 )
		{
			CACTI_ERR_DEBUG("[url]:send error!%d\n", send_byte);
			vine_closesocket(cacti_html_param->sockClient);
			cacti_free_socket_info(cacti_html_param);
			cacti_unlock();
			return NULL;
		}
		totalsend+=send_byte;
		CACTI_INF_DEBUG("[url]:%d bytes send OK!\n\n", totalsend);
	}


	send_byte = 0;
	totalsend = 0;
	nbytes = post_len;//eLIBs_strlen(post_content);
	CACTI_INF_DEBUG("post:%d\n", nbytes);
	while(totalsend < nbytes)
	{
		wifi_reset_signal();
		send_byte = vine_send(cacti_html_param->sockClient, post_content + totalsend, /*nbytes-totalsend*/(nbytes - totalsend)>1024?1024:(nbytes - totalsend), 0);
		if(send_byte == -1 )
		{
			CACTI_ERR_DEBUG("[url]:send error!%d\n", send_byte);
			vine_closesocket(cacti_html_param->sockClient);
			cacti_free_socket_info(cacti_html_param);
			cacti_unlock();
			return NULL;
		}
		totalsend+=send_byte;
		CACTI_INF_DEBUG("[url]:post %d bytes send OK!\n\n", totalsend);
	}

	if( cacti_html_param->fwlan != NULL )
	{
		eLIBs_fioctrl(cacti_html_param->fwlan, USBH_WLAN_UP_ACCELERATOR, 0, 0);
	}

	 /* 连接成功了，接收http响应，response */
	i = 0;
	b = 0;
	while(i < 4)
	{
		int one_byte;
		wifi_reset_signal();
		one_byte = vine_recv(cacti_html_param->sockClient,&cacti_html_param->recvBuf[b],1, 0);
		if( one_byte != 1 )
		{
			CACTI_ERR_DEBUG("[url]:vine_recv one byte error!%d, %d\n", one_byte, __LINE__);
			vine_closesocket(cacti_html_param->sockClient);
			cacti_free_socket_info(cacti_html_param);
			cacti_unlock();
			return NULL;
		}

		if(cacti_html_param->recvBuf[b] == '\r' || cacti_html_param->recvBuf[b] == '\n')
			i++;
		else
			i = 0;
		CACTI_INF_DEBUG("%c", cacti_html_param->recvBuf[b]);/*把http头信息打印在屏幕上*/
		b++;
		if( b >= 3071 )
		{
			CACTI_ERR_DEBUG("[url]:%s, response is over 1024Byte\n", url);
			break;
		}
	}
	cacti_html_param->recvBuf[b] = '\0';

	if( cacti_comm_strstr(cacti_html_param->recvBuf, "Content-Type: text") != NULL )
	{
		(*is_text) = 1;
	}

	if( cacti_comm_strstr(cacti_html_param->recvBuf, "Content-Encoding: gzip") != NULL )
	{
		iscompress = 1;
	}
	else if( cacti_comm_strstr(cacti_html_param->recvBuf, "Content-Encoding: deflate") != NULL )
	{
		iscompress = 1;
	}

	if( cacti_comm_strstr(cacti_html_param->recvBuf, "Transfer-Encoding: chunked") != NULL )
	{
	NEXT_CHUNK:
		b = 0;
		i = 0;
		while( i < 2 )
		{
			int one_byte;
			wifi_reset_signal();
			one_byte = vine_recv(cacti_html_param->sockClient,&cacti_html_param->recvBuf[b],1, 0);
			if( one_byte != 1 )
			{
				CACTI_ERR_DEBUG("[url]:vine_recv one byte error!%d, %d\n", one_byte, __LINE__);
				vine_closesocket(cacti_html_param->sockClient);
				cacti_free_socket_info(cacti_html_param);
				free(content);
				cacti_unlock();
				return NULL;
			}

			CACTI_INF_DEBUG("%c", cacti_html_param->recvBuf[b]);
			if(cacti_html_param->recvBuf[b] == '\r' || cacti_html_param->recvBuf[b] == '\n')
				i++;
			else
				i = 0;
			b++;
		}
		chunk_size = cacti_strHexToInt(cacti_html_param->recvBuf, b-2);
		chunks_size += chunk_size;
		CACTI_INF_DEBUG("[url]:chunk_size=%d\n", chunk_size);
		if( chunk_size != 0 )
		{
			if( content == NULL )
				content = malloc(chunk_size+1);
			else
				content = realloc(content, (*content_len)+chunk_size+1);

			if( content == NULL )
				CACTI_ERR_DEBUG("[url]:text content alloc fail\n");

			nbytes = 0;
			while( nbytes != chunk_size )
			{
				int recv_ret;
				wifi_reset_signal();
				recv_ret = vine_recv(cacti_html_param->sockClient, &content[nbytes+(*content_len)], (chunk_size-nbytes), 0);
				if( recv_ret == 0 || recv_ret < 0 )
				{
					CACTI_ERR_DEBUG("[url]:recv content size (%d != %d)\n", nbytes ,chunk_size);
					vine_closesocket(cacti_html_param->sockClient);
					cacti_free_socket_info(cacti_html_param);
					free(content);
					cacti_unlock();
					return NULL;
				}
				nbytes += recv_ret;
			}
			CACTI_INF_DEBUG("[url]:content=%s\n", content);

			(*content_len) += nbytes;

			wifi_reset_signal();
			vine_recv(cacti_html_param->sockClient, cacti_html_param->recvBuf,2, 0);

			goto NEXT_CHUNK;
		}
	}
	else
	{
		char* temp_s = cacti_comm_strstr(cacti_html_param->recvBuf, "Content-Length: ");
		__s32 content_size = 0, index = 0;

		if( temp_s != NULL )
		{
			(*content_len) = cacti_strIntToInt(temp_s+eLIBs_strlen("Content-Length: "), 16);
			content = malloc((*content_len)+1);

			content_size = (*content_len);
			while(content_size > 0)
			{
				wifi_reset_signal();
				nbytes = vine_recv(cacti_html_param->sockClient, &content[index], (*content_len)-index, 0);
				if( nbytes == 0 || nbytes == -1 )
				{
					CACTI_ERR_DEBUG("[url]:recv end!\n");
					vine_closesocket(cacti_html_param->sockClient);
					cacti_free_socket_info(cacti_html_param);
					free(content);
					cacti_unlock();
					return NULL;
				}
				content_size -= nbytes;
				index += nbytes;
			}
			if( content_size != 0 )
				CACTI_ERR_DEBUG("[url]:recv content size (%d != %d)\n", index ,(*content_len));
		}
		else
		{
			CACTI_INF_DEBUG("[url]:%s\n", cacti_html_param->recvBuf);
		}
	}

	if( iscompress != 1 && content != NULL )
	{
		content[*content_len] = '\0';
		(*content_len) += 1;
	}

	/* 结束通讯 */
	vine_closesocket(cacti_html_param->sockClient);

	cacti_free_socket_info(cacti_html_param);

	cacti_unlock();

	if( iscompress == 1 )
	{
		unsigned char *dest_content;
		unsigned long dest_content_len;
		int ret_unc;


		dest_content_len = 512*1024;
		dest_content = malloc(dest_content_len);
		ret_unc = uncompress(dest_content, &dest_content_len, (const unsigned char *)content, (unsigned long)(*content_len));
		if( 0 == ret_unc )
		{
			free(content);
			content = (char*)dest_content;
			*content_len = dest_content_len;
			content[*content_len] = '\0';
			(*content_len) += 1;
			CACTI_ERR_DEBUG("[url]:post uncompress success! %d\n", *content_len);
		}
		else
		{
			free(content);
			content = NULL;
			free(dest_content);
			dest_content = NULL;

			*content_len = 0;
			CACTI_ERR_DEBUG("[url]:post uncompress fail!\n");
		}
	}

	return content;
}

static char* cacti_post_url_file_old(char* url, char* filePath, int* content_len, int* is_text)
{
	int ret;
	vine_err_t err;

	cacti_socket_info* cacti_html_param;

	int send_byte, totalsend, nbytes;

	char* content = NULL;
	int chunk_size = 0;
	int chunks_size = 0;
	int i = 0, b=0;

	ES_FILE *file = NULL;
	__u8* file_date = NULL;
	int file_len = 0, post_len = 0;
	char* fileName = NULL;
	char boundary_s[256];
	char boundary_e[128];
	char link_name[64] = {0};
	int iscompress = 0;

	wifi_get_linkName(link_name);
	if( 0 == eLIBs_strlen(link_name) )
	{
		return NULL;
	}

#define POPST_BOUNDARY "KingvanSettingBoundaryForWorldchip"

	if( !(url[0] == 'h' && url[1] == 't' && url[2] == 't' && url[3] == 'p') )
	{
		CACTI_ERR_DEBUG("[url]:cacti_post_url_file url fail:%s\n", url);
		return NULL;
	}

	cacti_lock();

	if( eLIBs_strcmp(eLIBs_strchrlast(filePath, '.'), ".mp3") )
	{
		CACTI_ERR_DEBUG("[url]:this file is not mp3:%s\n", filePath);
		cacti_unlock();
		return NULL;
	}
	fileName = eLIBs_strchrlast(filePath, '\\')+1;
	eLIBs_sprintf(boundary_s,
			"--%s\r\n"
			"Content-Disposition: form-data; name=\"media\"; filename=\"%s\"\r\n"
			"Content-Type: audio/mp3\r\n"
			"\r\n",
			POPST_BOUNDARY, fileName);
	eLIBs_sprintf(boundary_e,
			"\r\n--%s--\r\n",
			POPST_BOUNDARY);

	file = eLIBs_fopen(filePath, "rb");
	if( file == NULL )
	{
		CACTI_ERR_DEBUG("[url]:cacti_post_url_file open fail:%s\n", filePath);
		cacti_unlock();
		return NULL;
	}
	eLIBs_fseek(file, 0, SEEK_END);
	file_len = eLIBs_ftell(file);
	eLIBs_fseek(file, 0, SEEK_SET);
	file_date = malloc( file_len );
	if( file_date == NULL )
	{
		CACTI_ERR_DEBUG("[url]:malloc file fail\n");
		eLIBs_fclose(file);
		cacti_unlock();
		return NULL;
	}
	ret = eLIBs_fread(file_date, 1, file_len, file);
	if( ret != file_len )
	{
		CACTI_ERR_DEBUG("[url]:read file fail, %d != %d\n", ret, file_len );
		file_len = ret;
	}
	eLIBs_fclose(file);

	*content_len = 0;

	cacti_html_param = cacti_alloc_socket_info();
	if( cacti_html_param == NULL )
	{
		CACTI_ERR_DEBUG("[url]:malloc fail\n");
		free(file_date);
		cacti_unlock();
		return NULL;
	}

	post_len = eLIBs_strlen(boundary_s) + file_len + eLIBs_strlen(boundary_e);

	CACTI_INF_DEBUG("[url]:post_len = %d+%d+%d\n", eLIBs_strlen(boundary_s), file_len, eLIBs_strlen(boundary_e) );

	(*is_text) = 0;


	cacti_getUrlInfo(url, cacti_html_param->host_addr, cacti_html_param->host_file, &cacti_html_param->portnumber);/*分析网址、端口、文件名等*/
	CACTI_INF_DEBUG("[url]:webhost:%s\n", cacti_html_param->host_addr);
	CACTI_INF_DEBUG("[url]:hostfile:%s\n", cacti_html_param->host_file);
	CACTI_INF_DEBUG("[url]:portnumber:%d\n\n", cacti_html_param->portnumber);

	wifi_reset_signal();
	err = vine_dns_gethostbyname(cacti_html_param->host_addr, &cacti_html_param->host);
	if( err != VINE_ERR_OK )
	{
		CACTI_ERR_DEBUG("[url]:http dns error\n");
		cacti_free_socket_info(cacti_html_param);
		free(file_date);
		cacti_unlock();
		return NULL;
	}

	eLIBs_sprintf(cacti_html_param->senfBuf,
					"POST /%s HTTP/1.1\r\n"
					"Host: %s\r\n"
					"Connection: keep-alive\r\n"
					"Content-Length: %d\r\n"
					"Accept: text/html,application/xhtml+xml,application/xml;q=0.9,image/webp,*/*;q=0.8\r\n"
					//"Origin: http://112.124.15.177\r\n"
					"User-Agent: Mozilla/4.0 (compatible; MSIE 5.01; Windows NT 5.0)\r\n"
					"Content-Type: multipart/form-data; boundary=%s\r\n"
					//"Referer: http://112.124.15.177/web_page/web_test/test_post_media.html\r\n"
					"Accept-Encoding: gzip, deflate\r\n"
					"Accept-Language: zh-CN,zh;q=0.8\r\n"
					"\r\n",
					 cacti_html_param->host_file, cacti_html_param->host_addr, post_len, POPST_BOUNDARY);

	CACTI_INF_DEBUG("[url]:%s", cacti_html_param->senfBuf);/*准备request，将要发送给主机*/

	wifi_reset_signal();
	cacti_html_param->sockClient=vine_socket(VINE_AF_INET, VINE_SOCK_STREAM, 0);// AF_INET ..tcp连接
	//初始化连接与端口号
	eLIBs_memset(&cacti_html_param->addrSrv, 0, sizeof(cacti_html_param->addrSrv));
	cacti_html_param->addrSrv.sin_len = sizeof(cacti_html_param->addrSrv);
	cacti_html_param->addrSrv.sin_addr.s_addr = cacti_html_param->host.addr;
	cacti_html_param->addrSrv.sin_family = VINE_AF_INET;
	cacti_html_param->addrSrv.sin_port = VINE_PP_HTONS(cacti_html_param->portnumber);
	wifi_reset_signal();
	err = vine_connect(cacti_html_param->sockClient, (struct vine_sockaddr*)&cacti_html_param->addrSrv, sizeof(cacti_html_param->addrSrv));
	if( err != VINE_ERR_OK )
	{
		CACTI_ERR_DEBUG("[url]:connect web server fail, %d!\n", err);
		vine_closesocket(cacti_html_param->sockClient);
		cacti_free_socket_info(cacti_html_param);
		free(file_date);
		cacti_unlock();
		return NULL;
	}

	if( cacti_html_param->fwlan != NULL )
	{
		eLIBs_fioctrl(cacti_html_param->fwlan, USBH_WLAN_UP_ACCELERATOR, 1, 0);
	}

	/*发送http请求request*/
	send_byte = 0;
	totalsend = 0;
	nbytes = eLIBs_strlen(cacti_html_param->senfBuf);
	while(totalsend < nbytes)
	{
		wifi_reset_signal();
		send_byte = vine_send(cacti_html_param->sockClient, cacti_html_param->senfBuf + totalsend, nbytes - totalsend, 0);
		if(send_byte == -1 )
		{
			if( cacti_html_param->fwlan != NULL )
			{
				eLIBs_fioctrl(cacti_html_param->fwlan, USBH_WLAN_UP_ACCELERATOR, 0, 0);
			}
			CACTI_ERR_DEBUG("[url]:send error!%d\n", send_byte);
			vine_closesocket(cacti_html_param->sockClient);
			cacti_free_socket_info(cacti_html_param);
			free(file_date);
			cacti_unlock();
			return NULL;
		}
		totalsend+=send_byte;
		CACTI_INF_DEBUG("[url]:%d bytes send OK!\n\n", totalsend);
	}
	send_byte = 0;
	totalsend = 0;
	nbytes = eLIBs_strlen(boundary_s);
	while(totalsend < nbytes)
	{
		wifi_reset_signal();
		send_byte = vine_send(cacti_html_param->sockClient, boundary_s + totalsend, nbytes - totalsend, 0);
		if(send_byte == -1 )
		{
			if( cacti_html_param->fwlan != NULL )
			{
				eLIBs_fioctrl(cacti_html_param->fwlan, USBH_WLAN_UP_ACCELERATOR, 0, 0);
			}
			CACTI_ERR_DEBUG("[url]:send error!%d\n", send_byte);
			vine_closesocket(cacti_html_param->sockClient);
			cacti_free_socket_info(cacti_html_param);
			free(file_date);
			cacti_unlock();
			return NULL;
		}
		totalsend+=send_byte;
		CACTI_INF_DEBUG("[url]:%d bytes send OK!\n\n", totalsend);
	}
	send_byte = 0;
	totalsend = 0;
	nbytes = file_len;
	while(totalsend < nbytes)
	{
		wifi_reset_signal();
		send_byte = vine_send(cacti_html_param->sockClient, file_date + totalsend, /*nbytes - totalsend*/((nbytes - totalsend)>1024?1024:(nbytes - totalsend)), 0);
		if(send_byte == -1 )
		{
			if( cacti_html_param->fwlan != NULL )
			{
				eLIBs_fioctrl(cacti_html_param->fwlan, USBH_WLAN_UP_ACCELERATOR, 0, 0);
			}
			CACTI_ERR_DEBUG("[url]:send error!%d\n", send_byte);
			vine_closesocket(cacti_html_param->sockClient);
			cacti_free_socket_info(cacti_html_param);
			free(file_date);
			cacti_unlock();
			return NULL;
		}
		totalsend+=send_byte;
		//CACTI_INF_DEBUG("[url]:%d bytes send OK!\n\n", totalsend);
	}
	free(file_date);
	send_byte = 0;
	totalsend = 0;
	nbytes = eLIBs_strlen(boundary_e);
	while(totalsend < nbytes)
	{
		wifi_reset_signal();
		send_byte = vine_send(cacti_html_param->sockClient, boundary_e + totalsend, nbytes - totalsend, 0);
		if(send_byte == -1 )
		{
			if( cacti_html_param->fwlan != NULL )
			{
				eLIBs_fioctrl(cacti_html_param->fwlan, USBH_WLAN_UP_ACCELERATOR, 0, 0);
			}
			CACTI_ERR_DEBUG("[url]:send error!%d\n", send_byte);
			vine_closesocket(cacti_html_param->sockClient);
			cacti_free_socket_info(cacti_html_param);
			cacti_unlock();
			return NULL;
		}
		totalsend+=send_byte;
		CACTI_INF_DEBUG("[url]:%d bytes send OK!\n\n", totalsend);
	}
	if( cacti_html_param->fwlan != NULL )
	{
		eLIBs_fioctrl(cacti_html_param->fwlan, USBH_WLAN_UP_ACCELERATOR, 0, 0);
	}

	 /* 连接成功了，接收http响应，response */
	i = 0;
	b = 0;
	while(i < 4)
	{
		int one_byte;
		wifi_reset_signal();
		one_byte = vine_recv(cacti_html_param->sockClient,&cacti_html_param->recvBuf[b],1, 0);
		if( one_byte != 1 )
		{
			CACTI_ERR_DEBUG("[url]:vine_recv one byte error!%d, %d\n", one_byte, __LINE__);
			vine_closesocket(cacti_html_param->sockClient);
			cacti_free_socket_info(cacti_html_param);
			//eLIBs_fclose(fwlan);
			cacti_unlock();
			return NULL;
		}

		if(cacti_html_param->recvBuf[b] == '\r' || cacti_html_param->recvBuf[b] == '\n')
			i++;
		else
			i = 0;
		CACTI_INF_DEBUG("%c", cacti_html_param->recvBuf[b]);/*把http头信息打印在屏幕上*/
		b++;
		if( b >= 3071 )
		{
			CACTI_ERR_DEBUG("[url]:%s, response is over 1024Byte\n", url);
			break;
		}
	}
	cacti_html_param->recvBuf[b] = '\0';

	if( cacti_comm_strstr(cacti_html_param->recvBuf, "Content-Type: text") != NULL )
	{
		(*is_text) = 1;
	}
	if( cacti_comm_strstr(cacti_html_param->recvBuf, "Content-Encoding: gzip") != NULL )
	{
		iscompress = 1;
	}
	else if( cacti_comm_strstr(cacti_html_param->recvBuf, "Content-Encoding: deflate") != NULL )
	{
		iscompress = 1;
	}
	if( cacti_comm_strstr(cacti_html_param->recvBuf, "Transfer-Encoding: chunked") != NULL )
	{
	NEXT_CHUNK:
		b = 0;
		i = 0;
		while( i < 2 )
		{
			int one_byte;
			wifi_reset_signal();
			one_byte = vine_recv(cacti_html_param->sockClient,&cacti_html_param->recvBuf[b],1, 0);
			if( one_byte != 1 )
			{
				CACTI_ERR_DEBUG("[url]:vine_recv one byte error!%d, %d\n", one_byte, __LINE__);
				vine_closesocket(cacti_html_param->sockClient);
				cacti_free_socket_info(cacti_html_param);
				free(content);
				cacti_unlock();
				return NULL;
			}

			CACTI_INF_DEBUG("%c", cacti_html_param->recvBuf[b]);
			if(cacti_html_param->recvBuf[b] == '\r' || cacti_html_param->recvBuf[b] == '\n')
				i++;
			else
				i = 0;
			b++;
		}
		chunk_size = cacti_strHexToInt(cacti_html_param->recvBuf, b-2);
		chunks_size += chunk_size;
		CACTI_INF_DEBUG("[url]:chunk_size=%d\n", chunk_size);
		if( chunk_size != 0 )
		{
			if( content == NULL )
				content = malloc(chunk_size+1);
			else
				content = realloc(content, (*content_len)+chunk_size+1);

			if( content == NULL )
				CACTI_ERR_DEBUG("[url]:text content alloc fail\n");

			nbytes = 0;
			while( nbytes != chunk_size )
			{
				int recv_ret;
				wifi_reset_signal();
				recv_ret = vine_recv(cacti_html_param->sockClient, &content[nbytes+(*content_len)], (chunk_size-nbytes), 0);
				if( recv_ret == 0 || recv_ret < 0 )
				{
					CACTI_ERR_DEBUG("[url]:recv content size (%d != %d)\n", nbytes ,chunk_size);
					vine_closesocket(cacti_html_param->sockClient);
					cacti_free_socket_info(cacti_html_param);
					free(content);
					cacti_unlock();
					return NULL;
				}
				nbytes += recv_ret;
			}
			CACTI_INF_DEBUG("[url]:content=%s\n", content);

			(*content_len) += nbytes;

			wifi_reset_signal();
			vine_recv(cacti_html_param->sockClient, cacti_html_param->recvBuf,2, 0);

			goto NEXT_CHUNK;
		}
	}
	else
	{
		char* temp_s = cacti_comm_strstr(cacti_html_param->recvBuf, "Content-Length: ");
		__s32 content_size = 0, index = 0;

		if( temp_s != NULL )
		{
			(*content_len) = cacti_strIntToInt(temp_s+eLIBs_strlen("Content-Length: "), 16);
			content = malloc((*content_len)+1);

			content_size = (*content_len);
			while(content_size > 0)
			{
				wifi_reset_signal();
				nbytes = vine_recv(cacti_html_param->sockClient, &content[index], (*content_len)-index, 0);
				if( nbytes == 0 || nbytes == -1 )
				{
					CACTI_ERR_DEBUG("[url]:recv end!\n");
					vine_closesocket(cacti_html_param->sockClient);
					cacti_free_socket_info(cacti_html_param);
					free(content);
					cacti_unlock();
					return NULL;
				}
				content_size -= nbytes;
				index += nbytes;
			}
			if( content_size != 0 )
				CACTI_ERR_DEBUG("[url]:recv content size (%d != %d)\n", index ,(*content_len));
		}
		else
		{
			CACTI_INF_DEBUG("[url]:%s\n", cacti_html_param->recvBuf);
		}
	}

	if( iscompress != 1 && content != NULL )
	{
		content[*content_len] = '\0';
		(*content_len) += 1;
	}

	/* 结束通讯 */
	vine_closesocket(cacti_html_param->sockClient);

	cacti_free_socket_info(cacti_html_param);

	cacti_unlock();

	if( iscompress == 1 )
	{
		unsigned char *dest_content;
		unsigned long dest_content_len;
		int ret_unc;


		dest_content_len = 512*1024;
		dest_content = malloc(dest_content_len);
		ret_unc = uncompress(dest_content, &dest_content_len, (const unsigned char *)content, (unsigned long)(*content_len));
		if( 0 == ret_unc )
		{
			free(content);
			content = (char*)dest_content;
			*content_len = dest_content_len;
			content[*content_len] = '\0';
			(*content_len) += 1;
			CACTI_ERR_DEBUG("[url]:post file, uncompress success! %d\n", *content_len);
		}
		else
		{
			free(content);
			content = NULL;
			free(dest_content);
			dest_content = NULL;

			*content_len = 0;
			CACTI_ERR_DEBUG("[url]:post file, uncompress fail!\n");
		}
	}

	return content;
}

#if 0
static char *url_location_init(void)
{
	char* Location_Url_Temp;

	Location_Url_Temp = malloc(128);
		if( Location_Url_Temp != NULL )
	{
		eLIBs_memset(Location_Url_Temp, 0, 128);
	}

	return Location_Url_Temp;
}
#endif
int cacti_net_get_url_location_temp(char *url,int* size)
{

	if(strlen(Location_Url_Temp)!= 0)
	{
		__log("cacti_net_get_url_location_temp: %s\n",Location_Url_Temp);
		eLIBs_strcpy(url,Location_Url_Temp);
		(*size) = strlen(Location_Url_Temp);
		return 0;
	}
	else
		return -1;
}

static char* cacti_get_url_content(char* url_temp, int* str_text_len, int* is_text, char* response, char* headInfo_mid)
{
	vine_err_t err;

	cacti_socket_info* cacti_html_param;

	int send_byte, totalsend, nbytes;

	char* content = NULL;
	int chunk_size = 0;
	int chunks_size = 0;
	int i = 0, b=0;
	char* url;
	char link_name[64] = {0};
	char m3u8_host[256] = {0};
	int iscompress = 0;
	int i_location=0;

	CACTI_LINE_DEBUG

	if( g_isstopGet == 1 )
	{
		CACTI_ERR_DEBUG("[url]:g_isstopGet == 1\n");
		return NULL;
	}

	wifi_get_linkName(link_name);
	if( 0 == eLIBs_strlen(link_name) )
	{
		return NULL;
	}

	url_temp = cacti_comm_get_url(url_temp);

	if( !(url_temp[0] == 'h' && url_temp[1] == 't' && url_temp[2] == 't' && url_temp[3] == 'p') )
	{
		CACTI_ERR_DEBUG("[url]:cacti_get_url_content fail:%s\n", url_temp);
		return NULL;
	}

	//cacti_lock();
	CACTI_LINE_DEBUG

	(*str_text_len) = 0;
	(*is_text) = 0;

	cacti_html_param = cacti_alloc_socket_info();
	if( cacti_html_param == NULL )
	{
		CACTI_ERR_DEBUG("[url]:malloc fail\n");
		//cacti_unlock();
		return NULL;
	}

	cacti_url_get_actualurl_httphead(cacti_html_param->url, url_temp, cacti_html_param->httphead_ext, headInfo_mid);
	url = cacti_html_param->url;

LOCATION_URL_URL:

	cacti_getUrlInfo(url, cacti_html_param->host_addr, cacti_html_param->host_file, &cacti_html_param->portnumber);/*分析网址、端口、文件名等*/
	CACTI_INF_DEBUG("[url]:webhost:%s\n", cacti_html_param->host_addr);
	CACTI_INF_DEBUG("[url]:hostfile:%s\n", cacti_html_param->host_file);
	CACTI_INF_DEBUG("[url]:portnumber:%d\n\n", cacti_html_param->portnumber);
	CACTI_LINE_DEBUG

	if( g_isstopGet == 1 )
	{
		CACTI_ERR_DEBUG("[url]:g_isstopGet == 1\n");
		cacti_free_socket_info(cacti_html_param);
		//cacti_unlock();
		return NULL;
	}

	wifi_reset_signal();
	err = vine_dns_gethostbyname(cacti_html_param->host_addr, &cacti_html_param->host);
	CACTI_LINE_DEBUG
	if( err != VINE_ERR_OK )
	{
		CACTI_ERR_DEBUG("[url]:http dns error\n");
		cacti_free_socket_info(cacti_html_param);
		//cacti_unlock();
		return NULL;
	}
	if( headInfo_mid == NULL )
	{
		eLIBs_sprintf(cacti_html_param->senfBuf, "GET /%s HTTP/1.1\r\n"
						 "%s"
						 "Host: %s\r\n"
						 "Range: bytes=0-\r\n"
						 "Icy-MetaData: 1\r\n"
						 "Accept-Encoding: gzip, deflate\r\n"//增加压缩请求
						 "Connection: Close\r\n\r\n",
						 cacti_html_param->host_file, cacti_html_param->httphead_ext, cacti_html_param->host_addr);
	}
	else
	{
		eLIBs_sprintf(cacti_html_param->senfBuf, "GET /%s HTTP/1.1\r\n"
						 "Host: %s\r\n"

						 "%s"
						 "%s"

						 "Range: bytes=0-\r\n"
						 "Icy-MetaData: 1\r\n"
						 "Accept-Encoding: gzip, deflate\r\n"//增加压缩请求
						 "Connection: Close\r\n\r\n",
						 cacti_html_param->host_file, cacti_html_param->host_addr, headInfo_mid, cacti_html_param->httphead_ext);
	}
	//__log("%s", cacti_html_param->senfBuf);/*准备request，将要发送给主机*/
	//cacti_comm_print("cacti_get_url_content senfBuf:", cacti_html_param->senfBuf);
	wifi_reset_signal();
	cacti_html_param->sockClient=vine_socket(VINE_AF_INET, VINE_SOCK_STREAM, 0);// AF_INET ..tcp连接

	//初始化连接与端口号
	eLIBs_memset(&cacti_html_param->addrSrv, 0, sizeof(cacti_html_param->addrSrv));
	cacti_html_param->addrSrv.sin_len = sizeof(cacti_html_param->addrSrv);
	cacti_html_param->addrSrv.sin_addr.s_addr = cacti_html_param->host.addr;
	cacti_html_param->addrSrv.sin_family = VINE_AF_INET;
	cacti_html_param->addrSrv.sin_port = VINE_PP_HTONS(cacti_html_param->portnumber);
	CACTI_LINE_DEBUG

	if( g_isstopGet == 1 )
	{
		CACTI_ERR_DEBUG("[url]:g_isstopGet == 1\n");
		vine_closesocket(cacti_html_param->sockClient);
		cacti_free_socket_info(cacti_html_param);
		//cacti_unlock();
		return NULL;
	}

	wifi_reset_signal();
	err = vine_connect(cacti_html_param->sockClient, (struct vine_sockaddr*)&cacti_html_param->addrSrv, sizeof(cacti_html_param->addrSrv));
	if( err != VINE_ERR_OK )
	{
		CACTI_ERR_DEBUG("[url]:connect web server fail, %d!\n", err);
		cacti_comm_print("[url]", url_temp);
		vine_closesocket(cacti_html_param->sockClient);
		cacti_free_socket_info(cacti_html_param);
		//cacti_unlock();
		return NULL;
	}
	CACTI_LINE_DEBUG

	cacti_html_param->recv_timeout = 15*1000;
	vine_setsockopt(cacti_html_param->sockClient, VINE_SOL_SOCKET, VINE_SO_RCVTIMEO, ((const void *)(&cacti_html_param->recv_timeout)), sizeof(int));

	if( cacti_html_param->fwlan != NULL )
	{
		eLIBs_fioctrl(cacti_html_param->fwlan, USBH_WLAN_UP_ACCELERATOR, 1, 0);
	}
	/*发送http请求request*/
	send_byte = 0;
	totalsend = 0;
	nbytes = eLIBs_strlen(cacti_html_param->senfBuf);
	while(totalsend < nbytes)
	{
		wifi_reset_signal();
		send_byte = vine_send(cacti_html_param->sockClient, cacti_html_param->senfBuf + totalsend, nbytes - totalsend, 0);
		if(send_byte == -1 || g_isstopGet == 1)
		{
			if( cacti_html_param->fwlan != NULL )
			{
				eLIBs_fioctrl(cacti_html_param->fwlan, USBH_WLAN_UP_ACCELERATOR, 0, 0);
			}
			CACTI_ERR_DEBUG("[url]:send error!%d\n", send_byte);
			vine_closesocket(cacti_html_param->sockClient);
			cacti_free_socket_info(cacti_html_param);
			//cacti_unlock();
			return NULL;
		}
		totalsend+=send_byte;
		CACTI_INF_DEBUG("[url]:%d bytes send OK!\n\n", totalsend);
	}
	CACTI_LINE_DEBUG
	if( cacti_html_param->fwlan != NULL )
	{
		eLIBs_fioctrl(cacti_html_param->fwlan, USBH_WLAN_UP_ACCELERATOR, 0, 0);
	}

	 /* 连接成功了，接收http响应，response */
	i = 0;
	b = 0;
	while(i < 4)
	{
		int one_byte;
		wifi_reset_signal();
		one_byte = vine_recv(cacti_html_param->sockClient,&cacti_html_param->recvBuf[b],1, 0);
		if( one_byte != 1 || g_isstopGet == 1 )
		{
			CACTI_ERR_DEBUG("[url]:vine_recv one byte error!%d, %d\n", one_byte, __LINE__);
			vine_closesocket(cacti_html_param->sockClient);
			cacti_free_socket_info(cacti_html_param);
			//cacti_unlock();
			return NULL;
		}

		if(cacti_html_param->recvBuf[b] == '\r' || cacti_html_param->recvBuf[b] == '\n')
			i++;
		else
			i = 0;
		//__log("%c", cacti_html_param->recvBuf[b]);/*把http头信息打印在屏幕上*/
		b++;
		if( b >= 3071 )
		{
			CACTI_ERR_DEBUG("[url]:%s, response is over 1024Byte\n", url);
			break;
		}
	}
	cacti_html_param->recvBuf[b] = '\0';
	CACTI_LINE_DEBUG

	if( response != NULL )
	{
		eLIBs_strcpy( response, cacti_html_param->recvBuf);

		/* 结束通讯 */
		vine_closesocket(cacti_html_param->sockClient);

		cacti_free_socket_info(cacti_html_param);

		//cacti_unlock();

		return NULL;
	}



	if( 0 == cacti_getKeyContent(cacti_html_param->recvBuf, "Location: ", url) )
	{
		i_location = 1;
		is_location =1;
		vine_closesocket(cacti_html_param->sockClient);
		cacti_html_param->sockClient = -1;
		cacti_getKeyFirstContent(url, "playlist.m3u8", m3u8_host);
		goto LOCATION_URL_URL;
	}

	eLIBs_memset(Location_Url_Temp,0,2083);
	if(i_location)
	{
		//eLIBs_sprintf(Location_Url_Temp,"%s:%d",cacti_html_param->host_addr,cacti_html_param->portnumber);
		eLIBs_sprintf(Location_Url_Temp,"%s",url);
		__log("Location_Url_Temp: %s\n",Location_Url_Temp);
		i_location = 0 ;
	}


	if( cacti_comm_strstr(cacti_html_param->recvBuf, "Content-Type: text") != NULL  ||
		cacti_comm_strstr(cacti_html_param->recvBuf, "application/json") != NULL  )
	{
		(*is_text) = 1;
	}

	if( cacti_comm_strstr(cacti_html_param->recvBuf, "Content-Encoding: gzip") != NULL )
	{
		iscompress = 1;
	}
	else if( cacti_comm_strstr(cacti_html_param->recvBuf, "Content-Encoding: deflate") != NULL )
	{
		iscompress = 1;
	}

	CACTI_LINE_DEBUG
	if( cacti_comm_strstr(cacti_html_param->recvBuf, "Transfer-Encoding: chunked") != NULL )
	{
		(*is_text) = 1;
	NEXT_CHUNK:
		b = 0;
		i = 0;
		while( i < 2)
		{
			int one_byte;
			wifi_reset_signal();
			one_byte = vine_recv(cacti_html_param->sockClient,&cacti_html_param->recvBuf[b],1, 0);
			if( one_byte != 1 || g_isstopGet == 1 )
			{
				CACTI_ERR_DEBUG("[url]:vine_recv one byte error!%d, %d\n", one_byte, __LINE__);
				vine_closesocket(cacti_html_param->sockClient);
				cacti_free_socket_info(cacti_html_param);
				free(content);
				//cacti_unlock();
				return NULL;
			}

			CACTI_INF_DEBUG("%c", cacti_html_param->recvBuf[b]);
			if(cacti_html_param->recvBuf[b] == '\r' || cacti_html_param->recvBuf[b] == '\n')
				i++;
			else
				i = 0;
			b++;
		}
		chunk_size = cacti_strHexToInt(cacti_html_param->recvBuf, b-2);
		chunks_size += chunk_size;
		CACTI_INF_DEBUG("url]:chunk_size=%d\n", chunk_size);
		if( chunk_size != 0 )
		{
			if( content == NULL )
				content = malloc(chunk_size+1);
			else
				content = realloc(content, (*str_text_len)+chunk_size+1);

			if( content == NULL )
				CACTI_ERR_DEBUG("[url]:text content alloc fail\n");

			nbytes = 0;
			while( nbytes != chunk_size )
			{
				int recv_ret;
				wifi_reset_signal();
				recv_ret = vine_recv(cacti_html_param->sockClient, &content[nbytes+(*str_text_len)], (chunk_size-nbytes), 0);
				if( recv_ret == 0 || recv_ret < 0 || g_isstopGet == 1 )
				{
					CACTI_ERR_DEBUG("[url]:recv content size (%d != %d)\n", nbytes ,chunk_size);
					vine_closesocket(cacti_html_param->sockClient);
					cacti_free_socket_info(cacti_html_param);
					free(content);
					//cacti_unlock();
					return NULL;
				}
				nbytes += recv_ret;
			}
			CACTI_INF_DEBUG("url]:%s\n", content);

			(*str_text_len) += nbytes;

			wifi_reset_signal();
			vine_recv(cacti_html_param->sockClient, cacti_html_param->recvBuf,2, 0);

			goto NEXT_CHUNK;
		}
	}
	else
	{
		char* temp_s = cacti_comm_strstr(cacti_html_param->recvBuf, "Content-Length: ");
		__s32 content_size = 0, index = 0;

		if( temp_s != NULL )
		{
			(*str_text_len) = cacti_strIntToInt(temp_s+eLIBs_strlen("Content-Length: "), 16);
			content = malloc((*str_text_len)+1);
			if( content == NULL )
			{
				CACTI_ERR_DEBUG("[url]:malloc content fail, %d\n", (*str_text_len)+1 );
			}

			content_size = (*str_text_len);
			while(content_size > 0 && content != NULL)
			{
				wifi_reset_signal();
				nbytes = vine_recv(cacti_html_param->sockClient, &content[index], (*str_text_len)-index, 0);
				if( nbytes == 0 || nbytes == -1 || g_isstopGet == 1 )
				{
					CACTI_ERR_DEBUG("[url]:recv end!\n");
					vine_closesocket(cacti_html_param->sockClient);
					cacti_free_socket_info(cacti_html_param);
					free(content);
					//cacti_unlock();
					return NULL;
				}
				content_size -= nbytes;
				index += nbytes;
			}
			if( content_size != 0 )
				CACTI_ERR_DEBUG("[url]:recv content size (%d != %d)\n", index ,(*str_text_len));
		}
		else
		{
			CACTI_INF_DEBUG("[url]:%s\n", cacti_html_param->recvBuf);
		}
	}
	CACTI_LINE_DEBUG

	if( content != NULL && iscompress != 1 )
	{
		content[*str_text_len] = '\0';
		(*str_text_len) += 1;
	}

	/* 结束通讯 */
	vine_closesocket(cacti_html_param->sockClient);

	CACTI_LINE_DEBUG
	cacti_free_socket_info(cacti_html_param);
	CACTI_LINE_DEBUG

	//cacti_unlock();

	if( iscompress == 1 )
	{
		unsigned char *dest_content;
		unsigned long dest_content_len;
		int ret_unc;


		dest_content_len = 1024*1024;
		dest_content = malloc(dest_content_len);
		ret_unc = uncompress(dest_content, &dest_content_len, (const unsigned char *)content, (unsigned long)(*str_text_len));
		if( 0 == ret_unc )
		{
			free(content);
			content = (char*)dest_content;
			*str_text_len = dest_content_len;
			content[*str_text_len] = '\0';
			(*str_text_len) += 1;
			CACTI_ERR_DEBUG("[url]:uncompress success! %d\n", *str_text_len);
		}
		else
		{
			free(content);
			content = NULL;
			free(dest_content);
			dest_content = NULL;

			*str_text_len = 0;
			CACTI_ERR_DEBUG("[url]:uncompress fail!\n");
		}
	}

	if( content )
		cacti_m3u8AddHost(&content, str_text_len, m3u8_host);

	CACTI_LINE_DEBUG
	return content;
}

static char* cacti_get_url_bigContent(char* url_temp, int* str_text_len, char* response, char* headInfo_mid, __pCBK_t cb)
{
	vine_err_t err;

	cacti_socket_info* cacti_html_param;

	int send_byte, totalsend, nbytes;

	char* content = NULL;
	int i = 0, b=0;
	char* url;
	char link_name[64] = {0};
	__u32 progress_cur = 0, progress_old = 0;

	wifi_get_linkName(link_name);
	if( 0 == eLIBs_strlen(link_name) )
	{
		return NULL;
	}

	CACTI_LINE_DEBUG

	url_temp = cacti_comm_get_url(url_temp);

	if( !(url_temp[0] == 'h' && url_temp[1] == 't' && url_temp[2] == 't' && url_temp[3] == 'p') )
	{
		CACTI_ERR_DEBUG("[url]:cacti_get_url_bigContent fail:%s\n", url_temp);
		return NULL;
	}

	//cacti_lock();

	(*str_text_len) = 0;
	if( cb != NULL ) esKRNL_CallBack(cb, (void *)0);

	cacti_html_param = cacti_alloc_socket_info();
	if( cacti_html_param == NULL )
	{
		CACTI_ERR_DEBUG("[url]:malloc fail\n");
		//cacti_unlock();
		return NULL;
	}
	CACTI_LINE_DEBUG

	cacti_url_get_actualurl_httphead(cacti_html_param->url, url_temp, cacti_html_param->httphead_ext, headInfo_mid);
	url = cacti_html_param->url;

LOCATION_URL_URL:

	cacti_getUrlInfo(url, cacti_html_param->host_addr, cacti_html_param->host_file, &cacti_html_param->portnumber);/*分析网址、端口、文件名等*/
	CACTI_INF_DEBUG("[url]:webhost:%s\n", cacti_html_param->host_addr);
	CACTI_INF_DEBUG("[url]:hostfile:%s\n", cacti_html_param->host_file);
	CACTI_INF_DEBUG("[url]:portnumber:%d\n\n", cacti_html_param->portnumber);

	CACTI_LINE_DEBUG

	wifi_reset_signal();
	err = vine_dns_gethostbyname(cacti_html_param->host_addr, &cacti_html_param->host);
	if( err != VINE_ERR_OK )
	{
		CACTI_ERR_DEBUG("[url]:http dns error\n");
		cacti_free_socket_info(cacti_html_param);
		//cacti_unlock();
		return NULL;
	}
	CACTI_LINE_DEBUG
	if( headInfo_mid == NULL )
	{
		eLIBs_sprintf(cacti_html_param->senfBuf, "GET /%s HTTP/1.1\r\n"
						 "%s"
						 "Host: %s\r\n"
						 "Connection: Close\r\n\r\n",
						 cacti_html_param->host_file, cacti_html_param->httphead_ext, cacti_html_param->host_addr);
	}
	else
	{
		eLIBs_sprintf(cacti_html_param->senfBuf, "GET /%s HTTP/1.1\r\n"
						 "Host: %s\r\n"

						 "%s"
						 "%s"

						 "Connection: Close\r\n\r\n",
						 cacti_html_param->host_file, cacti_html_param->host_addr, headInfo_mid, cacti_html_param->httphead_ext);
	}
	//__log("%s", cacti_html_param->senfBuf);/*准备request，将要发送给主机*/

	CACTI_LINE_DEBUG
	wifi_reset_signal();
	cacti_html_param->sockClient=vine_socket(VINE_AF_INET, VINE_SOCK_STREAM, 0);// AF_INET ..tcp连接
	//初始化连接与端口号
	eLIBs_memset(&cacti_html_param->addrSrv, 0, sizeof(cacti_html_param->addrSrv));
	cacti_html_param->addrSrv.sin_len = sizeof(cacti_html_param->addrSrv);
	cacti_html_param->addrSrv.sin_addr.s_addr = cacti_html_param->host.addr;
	cacti_html_param->addrSrv.sin_family = VINE_AF_INET;
	cacti_html_param->addrSrv.sin_port = VINE_PP_HTONS(cacti_html_param->portnumber);
	CACTI_LINE_DEBUG

	//if( g_isstopGet == 1 )
	//{
	//	CACTI_ERR_DEBUG("[url]:g_isstopGet == 1\n");
	//	vine_closesocket(cacti_html_param->sockClient);
	//	cacti_free_socket_info(cacti_html_param);
	//	//cacti_unlock();
	//	return NULL;
	//}

	wifi_reset_signal();
	err = vine_connect(cacti_html_param->sockClient, (struct vine_sockaddr*)&cacti_html_param->addrSrv, sizeof(cacti_html_param->addrSrv));
	if( err != VINE_ERR_OK )
	{
		CACTI_ERR_DEBUG("[url]:connect web server fail, %d!\n", err);
		vine_closesocket(cacti_html_param->sockClient);
		cacti_free_socket_info(cacti_html_param);
		//cacti_unlock();
		return NULL;
	}
	CACTI_LINE_DEBUG

	cacti_html_param->recv_timeout = 15*1000;
	vine_setsockopt(cacti_html_param->sockClient, VINE_SOL_SOCKET, VINE_SO_RCVTIMEO, ((const void *)(&cacti_html_param->recv_timeout)), sizeof(int));

	if( cacti_html_param->fwlan != NULL )
	{
		eLIBs_fioctrl(cacti_html_param->fwlan, USBH_WLAN_UP_ACCELERATOR, 1, 0);
	}

	CACTI_LINE_DEBUG
	/*发送http请求request*/
	send_byte = 0;
	totalsend = 0;
	nbytes = eLIBs_strlen(cacti_html_param->senfBuf);
	while(totalsend < nbytes)
	{
		wifi_reset_signal();
		send_byte = vine_send(cacti_html_param->sockClient, cacti_html_param->senfBuf + totalsend, nbytes - totalsend, 0);
		if(send_byte == -1 )
		{
			if( cacti_html_param->fwlan != NULL )
			{
				eLIBs_fioctrl(cacti_html_param->fwlan, USBH_WLAN_UP_ACCELERATOR, 0, 0);
			}
			CACTI_ERR_DEBUG("[url]:send error!%d\n", send_byte);
			vine_closesocket(cacti_html_param->sockClient);
			cacti_free_socket_info(cacti_html_param);
			//cacti_unlock();
			return NULL;
		}
		totalsend+=send_byte;
		CACTI_INF_DEBUG("[url]:%d bytes send OK!\n\n", totalsend);
	}
	CACTI_LINE_DEBUG

	if( cacti_html_param->fwlan != NULL )
	{
		eLIBs_fioctrl(cacti_html_param->fwlan, USBH_WLAN_UP_ACCELERATOR, 0, 0);
	}

	 /* 连接成功了，接收http响应，response */
	i = 0;
	b = 0;
	while(i < 4)
	{
		int one_byte;
		wifi_reset_signal();
		one_byte = vine_recv(cacti_html_param->sockClient,&cacti_html_param->recvBuf[b],1, 0);
		if( one_byte != 1 )
		{
			CACTI_ERR_DEBUG("[url]:vine_recv one byte error!%d, %d\n", one_byte, __LINE__);
			vine_closesocket(cacti_html_param->sockClient);
			cacti_free_socket_info(cacti_html_param);
			//cacti_unlock();
			return NULL;
		}

		if(cacti_html_param->recvBuf[b] == '\r' || cacti_html_param->recvBuf[b] == '\n')
			i++;
		else
			i = 0;
		//__log("%c", cacti_html_param->recvBuf[b]);/*把http头信息打印在屏幕上*/
		b++;
		if( b >= 3071 )
		{
			CACTI_ERR_DEBUG("[url]:%s, response is over 1024Byte\n", url);
			break;
		}
	}
	cacti_html_param->recvBuf[b] = '\0';
	CACTI_LINE_DEBUG

	if( response != NULL )
	{
		eLIBs_strcpy( response, cacti_html_param->recvBuf);

		/* 结束通讯 */
		vine_closesocket(cacti_html_param->sockClient);

		cacti_free_socket_info(cacti_html_param);

		//cacti_unlock();

		return NULL;
	}
	CACTI_LINE_DEBUG

	if( 0 == cacti_getKeyContent(cacti_html_param->recvBuf, "Location: ", url) )
	{
		vine_closesocket(cacti_html_param->sockClient);
		cacti_html_param->sockClient = -1;
		goto LOCATION_URL_URL;
	}
	if( cacti_comm_strstr(cacti_html_param->recvBuf, "Transfer-Encoding: chunked") != NULL )
	{
		CACTI_ERR_DEBUG("[url]:cacti_get_url_bigContent Transfer-Encoding: chunked\n");
	}
	else
	{
		char* temp_s = cacti_comm_strstr(cacti_html_param->recvBuf, "Content-Length: ");
		__s32 content_size = 0, index = 0;

		if( temp_s != NULL )
		{
			(*str_text_len) = cacti_strIntToInt(temp_s+eLIBs_strlen("Content-Length: "), 16);
			content = esMEMS_Palloc( ((*str_text_len)+1023)/1024, 0);
			if( content == NULL )
			{
				CACTI_ERR_DEBUG("[url]:malloc content fail, %d\n", (*str_text_len)+1 );
			}

			CACTI_LINE_DEBUG
			content_size = (*str_text_len);
			while(content_size > 0 && content != NULL)
			{
				wifi_reset_signal();
				nbytes = vine_recv(cacti_html_param->sockClient, &content[index], (*str_text_len)-index, 0);
				if( nbytes == 0 || nbytes == -1 )
				{
					CACTI_ERR_DEBUG("[url]:recv end!\n");
					vine_closesocket(cacti_html_param->sockClient);
					cacti_free_socket_info(cacti_html_param);
					esMEMS_Pfree(content, ((*str_text_len)+1023)/1024);
					//cacti_unlock();
					return NULL;
				}
				content_size -= nbytes;
				index += nbytes;

				progress_cur = ((*str_text_len)-content_size)*100/(*str_text_len);
				if( cb != NULL && progress_cur != progress_old )
				{
					esKRNL_CallBack( cb, (void*)progress_cur );
					progress_old = progress_cur;
				}
			}
			if( content_size != 0 )
				CACTI_ERR_DEBUG("[url]:recv content size (%d != %d)\n", index ,(*str_text_len));
		}
		else
		{
			CACTI_INF_DEBUG("[url]:%s\n", cacti_html_param->recvBuf);
		}
	}
	CACTI_LINE_DEBUG

	/* 结束通讯 */
	vine_closesocket(cacti_html_param->sockClient);
	CACTI_LINE_DEBUG

	cacti_free_socket_info(cacti_html_param);


	//cacti_unlock();
	CACTI_LINE_DEBUG

	return content;
}

#if 0
static __s32 cacti_get_url_content_to_file(char* url_temp, char* filepath)
{
	vine_err_t err;

	cacti_socket_info* cacti_html_param;

	int send_byte, totalsend, nbytes;

	ES_FILE *fileh = NULL;

	int chunk_size = 0;
	int chunks_size = 0;
	int file_len = 0;
	int i = 0, b=0;
	char url[1024];
	char link_name[64] = {0};

	wifi_get_linkName(link_name);
	if( 0 == eLIBs_strlen(link_name) )
	{
		return NULL;
	}

	if( !(url_temp[0] == 'h' && url_temp[1] == 't' && url_temp[2] == 't' && url_temp[3] == 'p') )
	{
		CACTI_ERR_DEBUG("[url]:cacti_get_url_content_to_file fail:%s\n", url);
		return -1;
	}

	cacti_lock();

	fileh = eLIBs_fopen(filepath, "wb");
	if( fileh == NULL )
	{
		CACTI_ERR_DEBUG("[url]:cacti_get_url_content_to_file open:%s fail:%s\n", filepath);
		cacti_unlock();
		return -1;
	}

	eLIBs_strcpy(url, url_temp);

	cacti_html_param = cacti_alloc_socket_info();
	if( cacti_html_param == NULL )
	{
		CACTI_ERR_DEBUG("[url]:malloc fail\n");
		eLIBs_fclose(fileh);
		cacti_unlock();
		return -1;
	}

LOCATION_URL_FILE:


	cacti_getUrlInfo(url, cacti_html_param->host_addr, cacti_html_param->host_file, &cacti_html_param->portnumber);/*分析网址、端口、文件名等*/
	CACTI_INF_DEBUG("[url]:webhost:%s\n", cacti_html_param->host_addr);
	CACTI_INF_DEBUG("[url]:hostfile:%s\n", cacti_html_param->host_file);
	CACTI_INF_DEBUG("[url]:portnumber:%d\n\n", cacti_html_param->portnumber);

	wifi_reset_signal();
	err = vine_dns_gethostbyname(cacti_html_param->host_addr, &cacti_html_param->host);
	if( err != VINE_ERR_OK )
	{
		CACTI_ERR_DEBUG("[url]:http dns error\n");
		cacti_free_socket_info(cacti_html_param);
		eLIBs_fclose(fileh);
		cacti_unlock();
		return -1;
	}

	eLIBs_sprintf(cacti_html_param->senfBuf, "GET /%s HTTP/1.1\r\n"
					 "Accept: */*\r\n"
					 "Accept-Language: zh-cn\r\n"
					 "User-Agent: Mozilla/4.0 (compatible; MSIE 5.01; Windows NT 5.0)\r\n"
					 "Host: %s:%d\r\n"
					 "Connection: Close\r\n\r\n",
					 cacti_html_param->host_file, cacti_html_param->host_addr, cacti_html_param->portnumber);
	CACTI_INF_DEBUG("[url]:%s", cacti_html_param->senfBuf);/*准备request，将要发送给主机*/

	wifi_reset_signal();
	cacti_html_param->sockClient=vine_socket(VINE_AF_INET, VINE_SOCK_STREAM, 0);// AF_INET ..tcp连接
	//初始化连接与端口号
	eLIBs_memset(&cacti_html_param->addrSrv, 0, sizeof(cacti_html_param->addrSrv));
	cacti_html_param->addrSrv.sin_len = sizeof(cacti_html_param->addrSrv);
	cacti_html_param->addrSrv.sin_addr.s_addr = cacti_html_param->host.addr;
	cacti_html_param->addrSrv.sin_family = VINE_AF_INET;
	cacti_html_param->addrSrv.sin_port = VINE_PP_HTONS(cacti_html_param->portnumber);
	wifi_reset_signal();
	err = vine_connect(cacti_html_param->sockClient, (struct vine_sockaddr*)&cacti_html_param->addrSrv, sizeof(cacti_html_param->addrSrv));
	if( err != VINE_ERR_OK )
	{
		CACTI_ERR_DEBUG("[url]:connect web server fail, %d!\n", err);
		vine_closesocket(cacti_html_param->sockClient);
		cacti_free_socket_info(cacti_html_param);
		eLIBs_fclose(fileh);
		cacti_unlock();
		return -1;
	}

	/*发送http请求request*/
	send_byte = 0;
	totalsend = 0;
	nbytes = eLIBs_strlen(cacti_html_param->senfBuf);
	while(totalsend < nbytes)
	{
		wifi_reset_signal();
		send_byte = vine_send(cacti_html_param->sockClient, cacti_html_param->senfBuf + totalsend, nbytes - totalsend, 0);
		if(send_byte == -1 )
		{
			CACTI_ERR_DEBUG("[url]:send error!%d\n", send_byte);
			vine_closesocket(cacti_html_param->sockClient);
			cacti_free_socket_info(cacti_html_param);
			eLIBs_fclose(fileh);
			cacti_unlock();
			return -1;
		}
		totalsend+=send_byte;
		CACTI_INF_DEBUG("[url]:%d bytes send OK!\n\n", totalsend);
	}

	 /* 连接成功了，接收http响应，response */
	i = 0;
	b = 0;
	while(i < 4)
	{
		int one_byte;
		wifi_reset_signal();
		one_byte = vine_recv(cacti_html_param->sockClient,&cacti_html_param->recvBuf[b],1, 0);
		if( one_byte != 1 )
		{
			CACTI_ERR_DEBUG("[url]:vine_recv one byte error!%d, %d\n", one_byte, __LINE__);
			vine_closesocket(cacti_html_param->sockClient);
			cacti_free_socket_info(cacti_html_param);
			eLIBs_fclose(fileh);
			cacti_unlock();
			return -1;
		}

		if(cacti_html_param->recvBuf[b] == '\r' || cacti_html_param->recvBuf[b] == '\n')
			i++;
		else
			i = 0;
		CACTI_INF_DEBUG("%c", cacti_html_param->recvBuf[b]);/*把http头信息打印在屏幕上*/
		b++;
		if( b >= 3071 )
		{
			CACTI_ERR_DEBUG("[url]:%s, response is over 1024Byte\n", url);
			break;
		}
	}
	cacti_html_param->recvBuf[b] = '\0';


	if( 0 == cacti_getKeyContent(cacti_html_param->recvBuf, "Location: ", url) )
	{
		vine_closesocket(cacti_html_param->sockClient);
		cacti_html_param->sockClient = -1;
		goto LOCATION_URL_FILE;
	}
	if( cacti_comm_strstr(cacti_html_param->recvBuf, "Transfer-Encoding: chunked") != NULL )
	{
	NEXT_CHUNK:
		b = 0;
		i = 0;
		while( i < 2)
		{
			int one_byte;
			wifi_reset_signal();
			one_byte = vine_recv(cacti_html_param->sockClient,&cacti_html_param->recvBuf[b],1, 0);
			if( one_byte != 1 )
			{
				CACTI_ERR_DEBUG("[url]:vine_recv one byte error!%d, %d\n", one_byte, __LINE__);
				vine_closesocket(cacti_html_param->sockClient);
				cacti_free_socket_info(cacti_html_param);
				eLIBs_fclose(fileh);
				cacti_unlock();
				return -1;
			}

			CACTI_INF_DEBUG("%c", cacti_html_param->recvBuf[b]);
			if(cacti_html_param->recvBuf[b] == '\r' || cacti_html_param->recvBuf[b] == '\n')
				i++;
			else
				i = 0;
			b++;
		}
		chunk_size = cacti_strHexToInt(cacti_html_param->recvBuf, b-2);
		chunks_size += chunk_size;
		CACTI_INF_DEBUG("url]:chunk_size=%d\n", chunk_size);
		if( chunk_size != 0 )
		{
			nbytes = 0;
			while( nbytes != chunk_size )
			{
				int recv_ret;
				wifi_reset_signal();
				recv_ret = vine_recv(cacti_html_param->sockClient, cacti_html_param->recvBuf, 1024, 0);
				if( recv_ret == 0 || recv_ret < 0 )
				{
					CACTI_ERR_DEBUG("[url]:recv content size (%d != %d)\n", nbytes ,chunk_size);
					vine_closesocket(cacti_html_param->sockClient);
					cacti_free_socket_info(cacti_html_param);
					eLIBs_fclose(fileh);
					cacti_unlock();
					return -1;
				}
				else
				{
					eLIBs_fwrite(cacti_html_param->recvBuf, 1, recv_ret, fileh);
				}
				nbytes += recv_ret;
			}

			file_len += nbytes;

			wifi_reset_signal();
			vine_recv(cacti_html_param->sockClient, cacti_html_param->recvBuf,2, 0);

			goto NEXT_CHUNK;
		}
	}
	else
	{
		char* temp_s = cacti_comm_strstr(cacti_html_param->recvBuf, "Content-Length: ");
		__s32 content_size = 0, index = 0;

		if( temp_s != NULL )
		{
			file_len = cacti_strIntToInt(temp_s+eLIBs_strlen("Content-Length: "), 16);

			content_size = file_len;
			while(content_size > 0)
			{
				wifi_reset_signal();
				nbytes = vine_recv(cacti_html_param->sockClient, cacti_html_param->recvBuf, 1024, 0);
				if( nbytes == 0 || nbytes == -1 )
				{
					CACTI_ERR_DEBUG("[url]:recv end!\n");
					vine_closesocket(cacti_html_param->sockClient);
					cacti_free_socket_info(cacti_html_param);
					eLIBs_fclose(fileh);
					cacti_unlock();
					return -1;
				}
				else
				{
					eLIBs_fwrite(cacti_html_param->recvBuf, 1, nbytes, fileh);
				}
				content_size -= nbytes;
				index += nbytes;
			}
			if( content_size != 0 )
				CACTI_ERR_DEBUG("[url]:recv content size (%d != %d)\n", index ,file_len);
		}
		else
		{
			CACTI_INF_DEBUG("[url]:%s\n", cacti_html_param->recvBuf);
		}
	}

	/* 结束通讯 */
	vine_closesocket(cacti_html_param->sockClient);

	cacti_free_socket_info(cacti_html_param);

	eLIBs_fclose(fileh);

	cacti_unlock();

	return 0;
}
#endif

char* cacti_net_get_html_text(char* url, int* str_text_len)
{
	int is_text = 0;
	char* content = NULL;
	//__log("%s(),LINE=%d\n",__func__,__LINE__);

	 if(!eLIBs_strncmp(url, "https://", eLIBs_strlen("https://")))
			content = cacti_get_url_content_ssl(url, str_text_len, &is_text, NULL);
		else
			content = cacti_get_url_content(url, str_text_len, &is_text, NULL, NULL);

	if( is_text == 1 && content != NULL )
	{
		return content;
	}
	else
	{
		if( content )
			free(content);

		(*str_text_len) = 0;

		return NULL;
	}
}

void cacti_net_free_html_text(char* ptext)
{
	if( ptext != NULL )
		free(ptext);
}


char* cacti_net_get_octet_stream(char* url, int* stream_len)
{
	int is_text = 0;
	//__log("%s(),LINE=%d\n",__func__,__LINE__);

if(!eLIBs_strncmp(url, "https://", eLIBs_strlen("https://")))
	return cacti_get_url_content_ssl(url, stream_len, &is_text, NULL);
else
	return cacti_get_url_content(url, stream_len, &is_text, NULL, NULL);
}

char* cacti_net_get_octet_stream_vlc(char* url, int* stream_len,int*location)
{
	int is_text = 0;
	char *ret=NULL;
	//__log("%s(),LINE=%d,is_location=%d\n",__func__,__LINE__,is_location);


if(!eLIBs_strncmp(url, "https://", eLIBs_strlen("https://")))
	ret = cacti_get_url_content_ssl(url, stream_len, &is_text, NULL);
else
	ret = cacti_get_url_content(url, stream_len, &is_text, NULL, "User-Agent: VLC/2.2.6 LibVLC/2.2.6\r\n");
	(*location)= is_location;

	return ret;
}


void cacti_net_free_octet_stream(char* pstream)
{
	is_location = 0;
	if( pstream != NULL )
		free(pstream);
}


char* cacti_net_get_big_octet_stream(char* url, int* stream_len)
{
	return cacti_get_url_bigContent(url, stream_len, NULL, NULL, NULL);
}

void cacti_net_free_big_octet_stream(char* pstream, int stream_len)
{
	if( pstream != NULL )
		esMEMS_Pfree(pstream, (stream_len+1023)/1024);
}

char* cacti_net_download_prog(char* url, int* stream_len, __pCBK_t cb)
{
	return cacti_get_url_bigContent(url, stream_len, NULL, NULL, cb);
}

void cacti_net_free_download_prog(char* pstream, int stream_len)
{
	if( pstream != NULL )
		esMEMS_Pfree(pstream, (stream_len+1023)/1024);
}

char* cacti_net_get_url_response(char* url)
{
	int is_text = 0;
	int stream_len;
	char* response;

	response = malloc(1024);
	if( response == NULL )
	{
		CACTI_ERR_DEBUG("[url]:malloc response fail\n");
		return NULL;
	}
	else
	{
		eLIBs_memset(response, 0, 1024);
	}

	cacti_get_url_content(url, &stream_len, &is_text, response, NULL);

	return response;
}

void cacti_net_free_url_response(char* presponse)
{
	if( presponse != NULL )
		free(presponse);
}

char* cacti_net_post_html_text(char* url, char* post_str, int* str_text_len)
{
	int is_text = 0;
	char* content = NULL;


	content = cacti_post_url_content(url, post_str, eLIBs_strlen(post_str), str_text_len, &is_text, NULL);

	if( /*is_text == 1 &&*/ content != NULL )
	{
		return content;
	}
	else
	{
		if( content )
			free(content);

		(*str_text_len) = 0;

		return NULL;
	}
}

void cacti_net_free_post_html_text(char* ptext)
{
	if( ptext != NULL )
		free(ptext);
}

char* cacti_net_post_file(char* url, char* filePath, int* str_text_len)
{
	int is_text = 0;
	char* content = NULL;


	if(!eLIBs_strncmp(url, "https://", eLIBs_strlen("https://")))
		content = cacti_post_url_file_ssl(url, filePath, str_text_len, &is_text);
	else
		content = cacti_post_url_file(url, filePath, str_text_len, &is_text);

	if( /*is_text == 1 &&*/ content != NULL )
	{
		return content;
	}
	else
	{
		if( content )
			free(content);

		(*str_text_len) = 0;

		return NULL;
	}
}

void cacti_net_free_post_file(char* ptext)
{
	if( ptext != NULL )
		free(ptext);
}

__s32 cacti_net_download_file(char* url, char* filepath)
{
#if 0
	__s32 ret;

	ret = cacti_get_url_content_to_file(url, filepath);

	if( ret == -1 )
	{
		eLIBs_remove(filepath);
	}

	return ret;
#else
	__log("\n\n\n\nplease, used cacti_download_file_ext fail!\n\n\n\n");
	return -1;
#endif
}

char* cacti_net_get_define_http(char* url, int* stream_len, char* headInfo)
{
	int is_text = 0;

	return cacti_get_url_content(url, stream_len, &is_text, NULL, headInfo);
}

void cacti_net_free_get_define_http(char* pstream)
{
	if( pstream != NULL )
		free(pstream);
}

char* cacti_net_post_define_http(char* url, int* stream_len, char* post_content, int post_len, char* headInfo)
{
	int is_text = 0;

	return cacti_post_url_content(url, post_content, post_len, stream_len, &is_text, headInfo);
}

void cacti_net_free_post_define_http(char* pstream)
{
	if( pstream != NULL )
		free(pstream);
}

void cacti_net_stop_get_octet_stream(void)
{
	g_isstopGet = 1;
}

void cacti_net_start_get_octet_stream(void)
{
	g_isstopGet = 0;
}

char* cacti_net_execute_request(char* host_name, int port, char* request)
{
	int content_len = 0;

	return cacti_url_execute_request(host_name, port, request, &content_len);
}

void cacti_net_free_execute_request(char* request)
{
	if( request != NULL )
		free(request);
}


static char* cacti_get_url_content_ssl(char* url_temp, int* str_text_len, int* is_text, char* response)
{
	vine_err_t err;

	cacti_socket_info* cacti_html_param;

	int send_byte, totalsend, nbytes;

	char* content = NULL;
	int chunk_size = 0;
	int chunks_size = 0;
	int i = 0, b=0;
	char url[1024];
	char hostaddr_temp[1024];
		int ret=-1, len;
		uint32_t flags;
		//unsigned char buf[16384+1];
		const char *pers = "ssl_client1";
		mbedtls_ssl_context ssl;

		mbedtls_net_context server_fd;
		mbedtls_entropy_context entropy;
		mbedtls_ctr_drbg_context ctr_drbg;
		mbedtls_ssl_config conf;
		mbedtls_x509_crt cacert;

	if( !(url_temp[0] == 'h' && url_temp[1] == 't' && url_temp[2] == 't' && url_temp[3] == 'p') )
	{
		CACTI_ERR_DEBUG("[url]:cacti_get_url_content fail:%s\n", url);
		return NULL;
	}

	cacti_lock();

	eLIBs_strcpy(url, url_temp);

	(*str_text_len) = 0;
	(*is_text) = 0;

	cacti_html_param = cacti_alloc_socket_info();
	if( cacti_html_param == NULL )
	{
		CACTI_ERR_DEBUG("[url]:malloc fail\n");
		cacti_unlock();
		return NULL;
	}


	eLIBs_memset(cacti_html_param, 0, sizeof(cacti_socket_info));
LOCATION_URL_URL:


	cacti_getUrlInfo(url, cacti_html_param->host_addr, cacti_html_param->host_file, &cacti_html_param->portnumber);/*分析网址、端口、文件名等*/
	cacti_html_param->portnumber = 443;


	if(strlen(cacti_html_param->host_addr)!= NULL)
	eLIBs_strcpy(hostaddr_temp,cacti_html_param->host_addr);

	if(strlen(cacti_html_param->host_addr)== NULL)
		eLIBs_strcpy(cacti_html_param->host_addr,hostaddr_temp);


	mbedtls_printf("[url]:webhost:%s\n", cacti_html_param->host_addr);
	mbedtls_printf("[url]:hostfile:%s\n", cacti_html_param->host_file);
	mbedtls_printf("[url]:portnumber:%d\n\n", cacti_html_param->portnumber);

	err = vine_dns_gethostbyname(cacti_html_param->host_addr, &cacti_html_param->host);
	if( err != VINE_ERR_OK )
	{
		CACTI_ERR_DEBUG("[url]:http dns error\n");
		cacti_free_socket_info(cacti_html_param);
		cacti_unlock();
		return NULL;
	}

			eLIBs_sprintf(cacti_html_param->senfBuf, "GET /%s HTTP/1.1\r\n"
						 "Accept: */*\r\n"
						 "Accept-Language: zh-cn\r\n"
						 "User-Agent: Mozilla/5.0 (Windows NT 5.1; rv:52.0) Gecko/20100101 Firefox/52.0\r\n"
						 "Host: %s\r\n"
						 "Connection: Close\r\n\r\n",
						 cacti_html_param->host_file, cacti_html_param->host_addr);
			CACTI_INF_DEBUG("[url]:%s", cacti_html_param->senfBuf);/*准备request，将要发送给主机*/

			/*
			* 0. Initialize the RNG and the session data
			*/

		mbedtls_ssl_init( &ssl );

		mbedtls_net_init( &server_fd );
		mbedtls_ssl_config_init( &conf );
		mbedtls_x509_crt_init( &cacert );
		mbedtls_ctr_drbg_init( &ctr_drbg );

		mbedtls_printf( "\n  . Seeding the random number generator..." );
		//fflush( stdout );
		//writebuf=(unsigned char *)malloc(1024);
		//readbuf=(unsigned char *)malloc(1024*4);

		mbedtls_entropy_init( &entropy );
		if( ( ret = mbedtls_ctr_drbg_seed( &ctr_drbg, mbedtls_entropy_func, &entropy,
								(const unsigned char *) pers,
								strlen( pers ) ) ) != 0 )
		{
		 mbedtls_printf( " failed\n  ! mbedtls_ctr_drbg_seed returned %d\n", ret );
		 goto exit;
		}

		mbedtls_printf( " ok\n" );

		/*
		* 0. Initialize certificates
		*/
		mbedtls_printf( "  . Loading the CA root certificate ..." );
		// fflush( stdout );

		ret = mbedtls_x509_crt_parse( &cacert, (const unsigned char *) mbedtls_test_cas_pem,
						   mbedtls_test_cas_pem_len );
		if( ret < 0 )
		{
		 mbedtls_printf( " failed\n  !  mbedtls_x509_crt_parse returned -0x%x\n\n", -ret );
		 goto exit;
		}

		mbedtls_printf( " ok (%d skipped)\n", ret );

		server_fd.fd=vine_socket(VINE_AF_INET, VINE_SOCK_STREAM, 0);// AF_INET ..tcp连接
		//初始化连接与端口号
		eLIBs_memset(&cacti_html_param->addrSrv, 0, sizeof(cacti_html_param->addrSrv));
		cacti_html_param->addrSrv.sin_len = sizeof(cacti_html_param->addrSrv);
		cacti_html_param->addrSrv.sin_addr.s_addr = cacti_html_param->host.addr;
		// cacti_html_param->addrSrv.sin_addr.s_addr = vine_ipaddr_addr("199.27.74.133");
		cacti_html_param->addrSrv.sin_family = VINE_AF_INET;
		cacti_html_param->addrSrv.sin_port = VINE_PP_HTONS(443);
		err = vine_connect(server_fd.fd, (struct vine_sockaddr*)&cacti_html_param->addrSrv, sizeof(cacti_html_param->addrSrv));
		if( err != VINE_ERR_OK )
		{
		CACTI_ERR_DEBUG("[url]:connect web server fail, %d!\n", err);
		goto exit;
		}
		/*
		* 2. Setup stuff
		*/
		mbedtls_printf( "  . Setting up the SSL/TLS structure..." );
		// fflush( stdout );

		if( ( ret = mbedtls_ssl_config_defaults( &conf,
		MBEDTLS_SSL_IS_CLIENT,
		MBEDTLS_SSL_TRANSPORT_STREAM,
		MBEDTLS_SSL_PRESET_DEFAULT ) ) != 0 )
		{
		mbedtls_printf( " failed\n  ! mbedtls_ssl_config_defaults returned %d\n\n", ret );
		goto exit;
		}

		mbedtls_printf( " ok\n" );

		mbedtls_ssl_conf_authmode( &conf, MBEDTLS_SSL_VERIFY_OPTIONAL );
		mbedtls_ssl_conf_ca_chain( &conf, &cacert, NULL );
		mbedtls_ssl_conf_rng( &conf, mbedtls_ctr_drbg_random, &ctr_drbg );
		//'    mbedtls_ssl_conf_dbg( &conf, my_debug, stdout );

		if( ( ret = mbedtls_ssl_setup( &ssl, &conf ) ) != 0 )
		{
		mbedtls_printf( " failed\n  ! mbedtls_ssl_setup returned %d\n\n", ret );
		goto exit;
		}

		if( ( ret = mbedtls_ssl_set_hostname( &ssl, cacti_html_param->host_addr ) ) != 0 )
		{
		mbedtls_printf( " failed\n  ! mbedtls_ssl_set_hostname returned %d\n\n", ret );
		goto exit;
		}

		mbedtls_ssl_set_bio( &ssl, &server_fd, mbedtls_net_send, mbedtls_net_recv, NULL );

		/*
		* 4. Handshake
		*/
		mbedtls_printf( "  . Performing the SSL/TLS handshake..." );
		//  fflush( stdout );

		while( ( ret = mbedtls_ssl_handshake( &ssl ) ) != 0 )
		{
		if( ret != MBEDTLS_ERR_SSL_WANT_READ && ret != MBEDTLS_ERR_SSL_WANT_WRITE )
		{
		mbedtls_printf( " failed\n  ! mbedtls_ssl_handshake returned -0x%x\n\n", -ret );
		goto exit;
		}
		}

		mbedtls_printf( " ok\n" );

		/*
		* 5. Verify the server certificate
		*/
		mbedtls_printf( "  . Verifying peer X.509 certificate..." );

		/* In real life, we probably want to bail out when ret != 0 */
		if( ( flags = mbedtls_ssl_get_verify_result( &ssl ) ) != 0 )
		{
		char vrfy_buf[512];


		mbedtls_x509_crt_verify_info( vrfy_buf, sizeof( vrfy_buf ), "  ! ", flags );

		}
		else
		mbedtls_printf( "verify ok\n" );


		/*发送http请求request*/

		mbedtls_printf( "  > Write to server:" );

		// len = sprintf( cacti_html_param->senfBuf, GET_REQUEST );
		len = eLIBs_strlen(cacti_html_param->senfBuf);

		while( ( ret = mbedtls_ssl_write( &ssl, cacti_html_param->senfBuf , len ) ) <= 0 )
		{
		if( ret != MBEDTLS_ERR_SSL_WANT_READ && ret != MBEDTLS_ERR_SSL_WANT_WRITE )
		{
			mbedtls_printf( " failed\n  ! mbedtls_ssl_write returned %d\n\n", ret );
			goto exit;
		}
		}

		len = ret;
		mbedtls_printf( " %d bytes written\n\n%s ", len, (char *) cacti_html_param->senfBuf );



	 /* 连接成功了，接收http响应，response */
	i = 0;
	b = 0;
	while(i < 4)
	{
		ret=-1;
		ret = mbedtls_ssl_read( &ssl, &cacti_html_param->recvBuf[b], 1 );


		if( ret == MBEDTLS_ERR_SSL_WANT_READ || ret == MBEDTLS_ERR_SSL_WANT_WRITE )
		continue;

		if( ret == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY )
		{

		mbedtls_printf( "\n\nMBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY\n\n" );
		 goto exit;
		}
		if( ret < 0 )
		{
		mbedtls_printf( "failed\n  ! mbedtls_ssl_read returned %d\n\n", ret );
		 goto exit;
		}

		if( ret == 0 )
		{
		mbedtls_printf( "\n\nEOF\n\n" );
		 goto exit;
		}

		if(cacti_html_param->recvBuf[b] == '\r' || cacti_html_param->recvBuf[b] == '\n')
			i++;
		else
			i = 0;
		mbedtls_printf("%c", cacti_html_param->recvBuf[b]);/*把http头信息打印在屏幕上*/

		b++;
		if( b >= 3071 )
		{
			CACTI_ERR_DEBUG("[url]:%s, response is over 3071Byte\n", url);
			break;
		}
	}
	cacti_html_param->recvBuf[b] = '\0';

	if( response != NULL )
	{
		eLIBs_strcpy( response, cacti_html_param->recvBuf);

				goto exit;
#if   0
				/* 结束通讯 */
				vine_closesocket(server_fd.fd);

				cacti_free_socket_info(cacti_html_param);

				cacti_unlock();

				return NULL;
#endif
	}

	if( 0 == cacti_getKeyContent(cacti_html_param->recvBuf, "Location: ", url) )
	{
		//vine_closesocket(server_fd.fd);
		server_fd.fd = -1;
				mbedtls_net_free( &server_fd );
				mbedtls_x509_crt_free( &cacert );
				mbedtls_ssl_free( &ssl );
				mbedtls_ssl_config_free( &conf );
				mbedtls_ctr_drbg_free( &ctr_drbg );
				mbedtls_entropy_free( &entropy );
		goto LOCATION_URL_URL;
	}
	if( cacti_comm_strstr(cacti_html_param->recvBuf, "Content-Type: text") != NULL )
	{
		(*is_text) = 1;
	}
	if( cacti_comm_strstr(cacti_html_param->recvBuf, "Transfer-Encoding: chunked") != NULL )
	{
	NEXT_CHUNK:
		b = 0;
		i = 0;
		while( i < 2)
		{
						ret=-1;
						ret = mbedtls_ssl_read( &ssl, &cacti_html_param->recvBuf[b], 1 );


						if( ret == MBEDTLS_ERR_SSL_WANT_READ || ret == MBEDTLS_ERR_SSL_WANT_WRITE )
						continue;

						if( ret == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY )
						break;

						if( ret < 0 )
						{
						mbedtls_printf( "failed\n  ! mbedtls_ssl_read returned %d\n\n", ret );
						goto exit;
						}

						if( ret == 0 )
						{
						mbedtls_printf( "\n\nEOF\n\n" );
						goto exit;
						}

			CACTI_INF_DEBUG("%c", cacti_html_param->recvBuf[b]);
			if(cacti_html_param->recvBuf[b] == '\r' || cacti_html_param->recvBuf[b] == '\n')
				i++;
			else
				i = 0;
			b++;
		}
		chunk_size = cacti_strHexToInt(cacti_html_param->recvBuf, b-2);
		chunks_size += chunk_size;
		CACTI_INF_DEBUG("url]:chunk_size=%d\n", chunk_size);
		if( chunk_size != 0 )
		{
			if( content == NULL )
				content = malloc(chunk_size+1);
			else
				content = realloc(content, (*str_text_len)+chunk_size+1);

			if( content == NULL )
				CACTI_ERR_DEBUG("[url]:text content alloc fail\n");

			nbytes = 0;
			while( nbytes != chunk_size )
			{
				int recv_ret;
				recv_ret = mbedtls_ssl_read(&ssl, &content[nbytes+(*str_text_len)], (chunk_size-nbytes));

				if( ret == MBEDTLS_ERR_SSL_WANT_READ || ret == MBEDTLS_ERR_SSL_WANT_WRITE )
				continue;

				if( ret == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY )
				{
				mbedtls_printf( "\n\nMBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY\n\n" );
				free(content);
				goto exit;
				}


				if( ret < 0 )
				{
				mbedtls_printf( "failed\n  ! mbedtls_ssl_read returned %d\n\n", ret );
				free(content);
				goto exit;
				}

				if( ret == 0 )
				{
				mbedtls_printf( "\n\nEOF\n\n" );
				free(content);
				goto exit;
				}
				mbedtls_printf( " %d bytes read***\n\n", recv_ret);
				nbytes += recv_ret;
			}
			CACTI_INF_DEBUG("url]:%p\n", content);

			(*str_text_len) += nbytes;

			nbytes = mbedtls_ssl_read(&ssl, cacti_html_param->recvBuf,2);
					if(nbytes!=2)
						mbedtls_printf( " %d=!2 bytes mbedtls_ssl_read \n", nbytes);
			goto NEXT_CHUNK;
		}
	}
	else
	{
		char* temp_s = cacti_comm_strstr(cacti_html_param->recvBuf, "Content-Length: ");
		__s32 content_size = 0, index = 0;

		if( temp_s != NULL )
		{
			(*str_text_len) = cacti_strIntToInt(temp_s+eLIBs_strlen("Content-Length: "), 16);
			content = malloc((*str_text_len)+1);
			if( content == NULL )
			{
				CACTI_ERR_DEBUG("[url]:malloc content fail, %d\n", (*str_text_len)+1 );
			}

			content_size = (*str_text_len);

						mbedtls_printf( "content_size %d\n\n", content_size );
			while(content_size > 0 && content != NULL)
			{
				nbytes = mbedtls_ssl_read(&ssl, &content[index], (*str_text_len)-index);

				if( nbytes == MBEDTLS_ERR_SSL_WANT_READ || ret == MBEDTLS_ERR_SSL_WANT_WRITE )
				continue;

				if( nbytes == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY )
				{
				mbedtls_printf( "\n\nMBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY\n\n" );
				free(content);
				goto exit;
				}
				if( nbytes < 0 )
				{
				free(content);
				mbedtls_printf( "failed\n  ! mbedtls_ssl_read returned %d\n\n", nbytes );
				goto exit;
				}

				if( nbytes == 0 )
				{
				free(content);
				mbedtls_printf( "\n\nEOF\n\n" );
				goto exit;
				}
				content_size -= nbytes;
				index += nbytes;
			}
			if( content_size != 0 )
				mbedtls_printf("[url]:recv content size (%d != %d)\n", index ,(*str_text_len));
		}
		else
		{
			CACTI_INF_DEBUG("[url]:%s\n", cacti_html_param->recvBuf);
		}
	}

		if( (*is_text) == 1 && content != NULL )
				content[*str_text_len] = '\0';
		for(i=0;i<*str_text_len;i++)
				mbedtls_printf("%c",content[i]);

	/* 结束通讯 */
//	vine_closesocket(cacti_html_param->sockClient);
	exit:
	cacti_unlock();
	mbedtls_net_free( &server_fd );
	cacti_free_socket_info(cacti_html_param);
	mbedtls_x509_crt_free( &cacert );
	mbedtls_ssl_free( &ssl );
	mbedtls_ssl_config_free( &conf );
	mbedtls_ctr_drbg_free( &ctr_drbg );
	mbedtls_entropy_free( &entropy );

	return content;
}

static void upper(char* str)
{
	if( str == NULL )
		return;

	while(*str)
	{
		*str = ((*str) - 0x20 * (((*str) >= 'a') && ((*str) <= 'z')));
		str++;
	}
}
static void my_debug( void *ctx, int level,  const char *file, int line, const char *str )
{
	((void) level);

	//eLIBs_sprintf( bufifno, "%s:%04d: %s", file, line, str );
	//fflush(  (FILE *) ctx  );
	//eLIBs_printf("%s",bufifno);
	return;
}

static char* cacti_post_url_file_ssl(char* url, char* filePath, int* content_len, int* is_text)
{
	int32_t ret;
	vine_err_t err;

	cacti_socket_info* cacti_html_param;

	int send_byte, totalsend, nbytes;

	char* content = NULL;
	int chunk_size = 0;
	int chunks_size = 0;
	int i = 0, b=0;

	//ES_FILE *fwlan;
	ES_FILE *file = NULL;
	__u8* file_date = NULL;
	uint32_t file_len = 0, post_len = 0;
	char* fileName = NULL;
	char boundary_s[256];
	char boundary_e[128];
	char ContentType[64];
	char filetype[8];
	uint32_t len,leftlen,sendlen,tn,speed;
	uint32_t flags;
	//unsigned char buf[16384+1];
	const char *pers = "ssl_client1";
	mbedtls_ssl_context ssl;

	mbedtls_net_context server_fd;
	mbedtls_entropy_context entropy;
	mbedtls_ctr_drbg_context ctr_drbg;
	mbedtls_ssl_config conf;
	mbedtls_x509_crt cacert;

#define POPST_BOUNDARY "KingvanSettingBoundaryForWorldchip"

	if( !(url[0] == 'h' && url[1] == 't' && url[2] == 't' && url[3] == 'p') )
	{
		CACTI_ERR_DEBUG("[url]:cacti_post_url_file url fail:%s\n", url);
		return NULL;
	}

	cacti_lock();

	eLIBs_strcpy(filetype,eLIBs_strchrlast(filePath, '.'));
	upper(filetype);
	eLIBs_printf("filetype %s,filePath %s\n",filetype,filePath);

	if( !eLIBs_strcmp(filetype, ".MP3") )
		strcpy(ContentType,"audio/mp3");
	else if( !eLIBs_strcmp(filetype, ".AMR") )
		strcpy(ContentType,"audio/amr");
	else if(!eLIBs_strcmp(filetype, ".JPG")
		||!eLIBs_strcmp(filetype, ".JPEG"))
		strcpy(ContentType,"image/jpeg");
	else if(!eLIBs_strcmp(filetype, ".GIF"))
		strcpy(ContentType,"image/gif");
	else if(!eLIBs_strcmp(filetype, ".PNG"))
		strcpy(ContentType,"image/png");
	else if(!eLIBs_strcmp(filetype, ".PNG"))
		strcpy(ContentType,"image/png");
	else if(!eLIBs_strcmp(filetype, ".MP4"))
		strcpy(ContentType,"video/mpeg4");
	else
	{
		CACTI_ERR_DEBUG("[url]:this file is not corret:%s\n", filePath);
		//eLIBs_fclose(fwlan);
		cacti_unlock();
		return NULL;
	}



	fileName = eLIBs_strchrlast(filePath, '\\')+1;
	eLIBs_sprintf(boundary_s,
			"--%s\r\n"
			"Content-Disposition: form-data; name=\"file\"; filename=\"%s\"\r\n"
			"Content-Type: %s\r\n"
			"\r\n",
			POPST_BOUNDARY, fileName,ContentType);
	eLIBs_sprintf(boundary_e,
			"\r\n--%s--\r\n",
			POPST_BOUNDARY);

	file = eLIBs_fopen(filePath, "rb");
	if( file == NULL )
	{
		CACTI_ERR_DEBUG("[url]:cacti_post_url_file open fail:%s\n", filePath);
		//eLIBs_fclose(fwlan);
		cacti_unlock();
		return NULL;
	}
	eLIBs_fseek(file, 0, SEEK_END);
	file_len = eLIBs_ftell(file);
	eLIBs_fseek(file, 0, SEEK_SET);
	file_date = malloc( file_len );
	if( file_date == NULL )
	{
		CACTI_ERR_DEBUG("[url]:malloc file fail\n");
		eLIBs_fclose(file);
		//eLIBs_fclose(fwlan);
		cacti_unlock();
		return NULL;
	}
	ret = eLIBs_fread(file_date, 1, file_len, file);
	if( ret != file_len )
	{
		CACTI_ERR_DEBUG("[url]:read file fail, %d != %d\n", ret, file_len );
		file_len = ret;
	}
	eLIBs_fclose(file);

	*content_len = 0;

	cacti_html_param = cacti_alloc_socket_info();
	if( cacti_html_param == NULL )
	{
		CACTI_ERR_DEBUG("[url]:malloc fail\n");
		free(file_date);
		//eLIBs_fclose(fwlan);
		cacti_unlock();
		return NULL;
	}

	post_len = eLIBs_strlen(boundary_s) + file_len + eLIBs_strlen(boundary_e);

	CACTI_INF_DEBUG("[url]:post_len = %d+%d+%d\n", eLIBs_strlen(boundary_s), file_len, eLIBs_strlen(boundary_e) );

	(*is_text) = 0;

	eLIBs_memset(cacti_html_param, 0, sizeof(cacti_socket_info));

	cacti_getUrlInfo(url, cacti_html_param->host_addr, cacti_html_param->host_file, &cacti_html_param->portnumber);/*分析网址、端口、文件名等*/
	CACTI_INF_DEBUG("[url]:webhost:%s\n", cacti_html_param->host_addr);
	CACTI_INF_DEBUG("[url]:hostfile:%s\n", cacti_html_param->host_file);
	CACTI_INF_DEBUG("[url]:portnumber:%d\n\n", cacti_html_param->portnumber);

	err = vine_dns_gethostbyname(cacti_html_param->host_addr, &cacti_html_param->host);
	if( err != VINE_ERR_OK )
	{
		CACTI_ERR_DEBUG("[url]:http dns error\n");
		cacti_free_socket_info(cacti_html_param);
		free(file_date);
		//eLIBs_fclose(fwlan);
		cacti_unlock();
		return NULL;
	}

	eLIBs_sprintf(cacti_html_param->senfBuf,
					"POST /%s HTTP/1.1\r\n"
					"Host: %s\r\n"
					"Connection: keep-alive\r\n"
					"Content-Length: %d\r\n"
					"Accept: text/html,application/xhtml+xml,application/xml;q=0.9,image/webp,*/*;q=0.8\r\n"
					//"Origin: http://112.124.15.177\r\n"
					"User-Agent: Mozilla/4.0 (compatible; MSIE 5.01; Windows NT 5.0)\r\n"
					"Content-Type: multipart/form-data; boundary=%s\r\n"
					//"Referer: http://112.124.15.177/web_page/web_test/test_post_media.html\r\n"
					"Accept-Encoding: gzip, deflate\r\n"
					"Accept-Language: zh-CN,zh;q=0.8\r\n"
					"\r\n",
					 cacti_html_param->host_file, cacti_html_param->host_addr, post_len, POPST_BOUNDARY);

	CACTI_INF_DEBUG("[url]:%s", cacti_html_param->senfBuf);/*准备request，将要发送给主机*/

	/*
		* 0. Initialize the RNG and the session data
		*/

	   mbedtls_ssl_init( &ssl );
	   mbedtls_net_init( &server_fd );
	   mbedtls_ssl_config_init( &conf );
	   mbedtls_x509_crt_init( &cacert );
	   mbedtls_ctr_drbg_init( &ctr_drbg );

	   mbedtls_printf( "\n  . Seeding the random number generator..." );


	   mbedtls_entropy_init( &entropy );
	   if( ( ret = mbedtls_ctr_drbg_seed( &ctr_drbg, mbedtls_entropy_func, &entropy,
								  (const unsigned char *) pers,
								  strlen( pers ) ) ) != 0 )
	   {
		   mbedtls_printf( " failed\n  ! mbedtls_ctr_drbg_seed returned %d\n", ret );
		   goto exit;
	   }

	   mbedtls_printf( " ok\n" );

	   /*
		* 0. Initialize certificates
		*/
	   mbedtls_printf( "  . Loading the CA root certificate ..." );

	   ret = mbedtls_x509_crt_parse( &cacert, (const unsigned char *) apache_https_sever_rsa,
							 apache_https_sever_rsa_len );
	   if( ret < 0 )
	   {
		   mbedtls_printf( " failed\n  !  mbedtls_x509_crt_parse returned -0x%x\n\n", -ret );
		   goto exit;
	   }

	   mbedtls_printf( " ok (%d skipped)\n", ret );

	  server_fd.fd=vine_socket(VINE_AF_INET, VINE_SOCK_STREAM, 0);// AF_INET ..tcp连接
	  //初始化连接与端口号
	  eLIBs_memset(&cacti_html_param->addrSrv, 0, sizeof(cacti_html_param->addrSrv));
	  cacti_html_param->addrSrv.sin_len = sizeof(cacti_html_param->addrSrv);
	 cacti_html_param->addrSrv.sin_addr.s_addr = cacti_html_param->host.addr;
	  //    cacti_html_param->addrSrv.sin_addr.s_addr = vine_ipaddr_addr("61.151.186.115");
	  cacti_html_param->addrSrv.sin_family = VINE_AF_INET;
	  cacti_html_param->addrSrv.sin_port = VINE_PP_HTONS(443);
	  err = vine_connect(server_fd.fd, (struct vine_sockaddr*)&cacti_html_param->addrSrv, sizeof(cacti_html_param->addrSrv));
	  if( err != VINE_ERR_OK )
	  {
		  CACTI_ERR_DEBUG("[url]:connect web server fail, %d!\n", err);
		  vine_closesocket(server_fd.fd);
		  cacti_free_socket_info(cacti_html_param);
		  cacti_unlock();
		  return NULL;
	  }
		  /*
		   * 2. Setup stuff
		   */
		  mbedtls_printf( "  . Setting up the SSL/TLS structure..." );
		 // fflush( stdout );

		  if( ( ret = mbedtls_ssl_config_defaults( &conf,
						  MBEDTLS_SSL_IS_CLIENT,
						  MBEDTLS_SSL_TRANSPORT_STREAM,
						  MBEDTLS_SSL_PRESET_DEFAULT ) ) != 0 )
		  {
			  mbedtls_printf( " failed\n  ! mbedtls_ssl_config_defaults returned %d\n\n", ret );
			  goto exit;
		  }

		  mbedtls_printf( " ok\n" );


		  mbedtls_ssl_conf_authmode( &conf, MBEDTLS_SSL_VERIFY_OPTIONAL );
		  mbedtls_ssl_conf_ca_chain( &conf, &cacert, NULL );
		  mbedtls_ssl_conf_rng( &conf, mbedtls_ctr_drbg_random, &ctr_drbg );
		 mbedtls_ssl_conf_dbg( &conf, my_debug, NULL );

		  if( ( ret = mbedtls_ssl_setup( &ssl, &conf ) ) != 0 )
		  {
			  mbedtls_printf( " failed\n  ! mbedtls_ssl_setup returned %d\n\n", ret );
			  goto exit;
		  }

		  if( ( ret = mbedtls_ssl_set_hostname( &ssl, SERVER_NAME ) ) != 0 )
		  {
			  mbedtls_printf( " failed\n  ! mbedtls_ssl_set_hostname returned %d\n\n", ret );
			  goto exit;
		  }

		  mbedtls_ssl_set_bio( &ssl, &server_fd, mbedtls_net_send, mbedtls_net_recv, NULL );

		  /*
		   * 4. Handshake
		   */
		  mbedtls_printf( "  . Performing the SSL/TLS handshake..." );

		  while( ( ret = mbedtls_ssl_handshake( &ssl ) ) != 0 )
		  {
			  if( ret != MBEDTLS_ERR_SSL_WANT_READ && ret != MBEDTLS_ERR_SSL_WANT_WRITE )
			  {
				  eLIBs_printf( " failed\n  ! mbedtls_ssl_handshake returned -0x%x\n\n", -ret );
				  goto exit;
			  }
		  }

		  mbedtls_printf( " ok\n" );

		  /*
		   * 5. Verify the server certificate
		   */
		  mbedtls_printf( "  . Verifying peer X.509 certificate...\n" );

		  /* In real life, we probably want to bail out when ret != 0 */
		  if( ( flags = mbedtls_ssl_get_verify_result( &ssl ) ) != 0 )
		  {
			  char vrfy_buf[512];
			  mbedtls_x509_crt_verify_info( vrfy_buf, sizeof( vrfy_buf ), "  ! ", flags );
		  }
		  else
			  mbedtls_printf( " ok\n" );

#if 0
			if( mbedtls_ssl_get_peer_cert( &ssl ) != NULL )
				{
				eLIBs_printf( "  . Peer certificate information    ...\n" );
				memset(bufifno,0,sizeof(bufifno));
				mbedtls_x509_crt_info( (char *) bufifno, sizeof( bufifno ) - 1, "      ",
					mbedtls_ssl_get_peer_cert( &ssl ) );
				eLIBs_printf( "%s\n", bufifno );
				}
#endif
	/*发送http请求request*/
	#if 0
	#else
	mbedtls_printf( "  > Write to server:\n" );

	 ret = 0;
	 totalsend = 0;
	 nbytes = eLIBs_strlen(cacti_html_param->senfBuf);

	 while(totalsend < nbytes )
	 {
		while( ( ret = mbedtls_ssl_write( &ssl, cacti_html_param->senfBuf + totalsend , nbytes - totalsend ) ) <= 0 )
		{
			if( ret != MBEDTLS_ERR_SSL_WANT_READ && ret != MBEDTLS_ERR_SSL_WANT_WRITE )
			{
				mbedtls_printf( " failed\n  ! mbedtls_ssl_write returned %d\n\n", ret );
				goto exit;
			}
		}

		totalsend+=ret;
	}

	mbedtls_printf( " \n%d bytes written:\n", nbytes );
#endif

#if 0
#else

   totalsend = 0;
   nbytes = eLIBs_strlen(boundary_s);
   while(totalsend < nbytes)
	{
	   while( ( ret = mbedtls_ssl_write( &ssl, boundary_s+totalsend , nbytes-totalsend ) ) <= 0 )
	   {
		   if( ret != MBEDTLS_ERR_SSL_WANT_READ && ret != MBEDTLS_ERR_SSL_WANT_WRITE )
		   {
			   mbedtls_printf( " failed\n  ! mbedtls_ssl_write returned %d\n\n", ret );
			   goto exit;
		   }
	   }

	   totalsend += ret;
	}
   //eLIBs_printf( " %d bytes written\n\n%s", len, (char *)boundary_s );
   //for(i=0;i<nbytes;i++)
   //mbedtls_printf( "%c", boundary_s[i] );
#endif
#if 0

#else
		nbytes = file_len;
		//sendlen = 0;
		mbedtls_printf("\nSend file date ,len=%d\n\n",file_len);

		//tn = esKRNL_TimeGet();
		ret = 0;
		totalsend = 0;

		 while(totalsend < nbytes )
		 {
			while( ( ret = mbedtls_ssl_write( &ssl, file_date + totalsend , ((nbytes - totalsend)>1024?1024:(nbytes - totalsend)) ) ) <= 0 )
			{
				if( ret != MBEDTLS_ERR_SSL_WANT_READ && ret != MBEDTLS_ERR_SSL_WANT_WRITE )
				{
					eLIBs_printf( " failed\n  ! mbedtls_ssl_write returned %d\n\n", ret );
					goto exit;
				}
			}

			totalsend+=ret;
		}

		//eLIBs_printf("speed\n");
		//speed = (100*file_len)/(1024*(esKRNL_TimeGet()-tn));

		//eLIBs_printf( "speed(%d KB/s)\n", speed);
		//eLIBs_printf( " %d bytes written\n", file_len);


#endif
#if 0
#else
		totalsend = 0;
		nbytes = eLIBs_strlen(boundary_e);
		while(totalsend < nbytes)
		 {
			while( ( ret = mbedtls_ssl_write( &ssl, boundary_e+totalsend , nbytes-totalsend ) ) <= 0 )
			{
				if( ret != MBEDTLS_ERR_SSL_WANT_READ && ret != MBEDTLS_ERR_SSL_WANT_WRITE )
				{
					mbedtls_printf( " failed\n	! mbedtls_ssl_write returned %d\n\n", ret );
					goto exit;
				}
			}

			totalsend += ret;
		 }

		//for(i=0;i<nbytes;i++)
		//eLIBs_printf( "%c", boundary_e[i] );
#endif


	 /* 连接成功了，接收http响应，response */
	i = 0;
	b = 0;
	while(i < 4)
	{

		ret=-1;
		ret = mbedtls_ssl_read( &ssl, &cacti_html_param->recvBuf[b], 1 );


		if( ret == MBEDTLS_ERR_SSL_WANT_READ || ret == MBEDTLS_ERR_SSL_WANT_WRITE )
			continue;

		if( ret == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY )
		{
			mbedtls_printf( "\n\nMBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY\n\n" );
			goto exit;
		}
		if( ret < 0 )
		{
			mbedtls_printf( "failed\n  ! mbedtls_ssl_read returned %d\n\n", ret );
			goto exit;
		}

		if( ret == 0 )
		{
			mbedtls_printf( "\n\nEOF\n\n" );
			goto exit;
		}

		if(cacti_html_param->recvBuf[b] == '\r' || cacti_html_param->recvBuf[b] == '\n')
			i++;
		else
			i = 0;
		mbedtls_printf("%c", cacti_html_param->recvBuf[b]);/*把http头信息打印在屏幕上*/
		b++;
		if( b >= 3071 )
		{
			CACTI_ERR_DEBUG("[url]:%s, response is over 1024Byte\n", url);
			break;
		}
	}
	cacti_html_param->recvBuf[b] = '\0';

	if( cacti_comm_strstr(cacti_html_param->recvBuf, "Content-Type: text") != NULL )
	{
		(*is_text) = 1;
	}
	if( cacti_comm_strstr(cacti_html_param->recvBuf, "Transfer-Encoding: chunked") != NULL )
	{
	NEXT_CHUNK:
		b = 0;
		i = 0;
		while( i < 2 )
		{
			ret=-1;
			ret = mbedtls_ssl_read( &ssl, &cacti_html_param->recvBuf[b], 1 );


			if( ret == MBEDTLS_ERR_SSL_WANT_READ || ret == MBEDTLS_ERR_SSL_WANT_WRITE )
			continue;

			if( ret == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY )
			break;

			if( ret < 0 )
			{
			mbedtls_printf( "failed\n  ! mbedtls_ssl_read returned %d\n\n", ret );
			break;
			}

			if( ret == 0 )
			{
			mbedtls_printf( "\n\nEOF\n\n" );
			break;
			}


			CACTI_INF_DEBUG("%c", cacti_html_param->recvBuf[b]);
			if(cacti_html_param->recvBuf[b] == '\r' || cacti_html_param->recvBuf[b] == '\n')
			i++;
			else
			i = 0;
			b++;
		}
		chunk_size = cacti_strHexToInt(cacti_html_param->recvBuf, b-2);
		chunks_size += chunk_size;
		CACTI_INF_DEBUG("[url]:chunk_size=%d\n", chunk_size);
		if( chunk_size != 0 )
		{
			if( content == NULL )
				content = malloc(chunk_size+1);
			else
				content = realloc(content, (*content_len)+chunk_size+1);

			if( content == NULL )
				CACTI_ERR_DEBUG("[url]:text content alloc fail\n");

			nbytes = 0;
			while( nbytes != chunk_size )
			{
				int recv_ret;
				recv_ret = mbedtls_ssl_read(&ssl, &content[nbytes+(*content_len)], (chunk_size-nbytes));
				if( recv_ret == MBEDTLS_ERR_SSL_WANT_READ || ret == MBEDTLS_ERR_SSL_WANT_WRITE )
				continue;

				if( recv_ret == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY )
				{
				mbedtls_printf( "\n\nMBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY\n\n" );
				break;
				}
				if( recv_ret < 0 )
				{
				mbedtls_printf( "failed\n  ! mbedtls_ssl_read returned %d\n\n", nbytes );
				break;
				}

				if( recv_ret == 0 )
				{
				mbedtls_printf( "\n\nEOF\n\n" );
				break;
				}

				nbytes += recv_ret;
			}

			CACTI_INF_DEBUG("[url]:content=%s\n", content);

			(*content_len) += nbytes;

			vine_recv(cacti_html_param->sockClient, cacti_html_param->recvBuf,2, 0);

			goto NEXT_CHUNK;
		}
	}
	else
	{
		char* temp_s = cacti_comm_strstr(cacti_html_param->recvBuf, "Content-Length: ");
		__s32 content_size = 0, index = 0;

		if( temp_s != NULL )
		{
			(*content_len) = cacti_strIntToInt(temp_s+eLIBs_strlen("Content-Length: "), 16);
			content = malloc((*content_len)+1);

			content_size = (*content_len);
							  mbedtls_printf( "content_size %d\n\n", content_size );
			while(content_size > 0 && content != NULL)
			{
				nbytes = mbedtls_ssl_read(&ssl, &content[index], (*content_len)-index);

				if( nbytes == MBEDTLS_ERR_SSL_WANT_READ || ret == MBEDTLS_ERR_SSL_WANT_WRITE )
				continue;

				if( nbytes == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY )
				{
				mbedtls_printf( "\n\nMBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY\n\n" );
				break;
				}
				if( nbytes < 0 )
				{
				mbedtls_printf( "failed\n  ! mbedtls_ssl_read returned %d\n\n", nbytes );
				break;
				}

				if( nbytes == 0 )
				{
				mbedtls_printf( "\n\nEOF\n\n" );
				break;
				}
				content_size -= nbytes;
				index += nbytes;
			}
			if( content_size != 0 )
				mbedtls_printf("[url]:recv content size (%d != %d)\n", index ,(*content_len));
		}
		else
		{

			CACTI_INF_DEBUG("[url]:%s\n", cacti_html_param->recvBuf);
		}
	}

	if( (*is_text) == 1 && content != NULL )
		content[*content_len] = '\0';

   // for(i=0;i<*content_len;i++)
	 //       mbedtls_printf("%c",content[i]);


	mbedtls_ssl_close_notify( &ssl );

	/* 结束通讯 */
	//vine_closesocket(cacti_html_param->sockClient);

exit:

	cacti_unlock();
	mbedtls_net_free( &server_fd );
	free(file_date);
	cacti_free_socket_info(cacti_html_param);
	mbedtls_x509_crt_free( &cacert );
	mbedtls_ssl_free( &ssl );
	mbedtls_ssl_config_free( &conf );
	mbedtls_ctr_drbg_free( &ctr_drbg );
	mbedtls_entropy_free( &entropy );

	return content;


}


static char* cacti_post_url_file(char* url, char* filePath, int* content_len, int* is_text)
{
	int ret,file_send_len;
	vine_err_t err;

	cacti_socket_info* cacti_html_param;

	int send_byte, totalsend, nbytes;

	char* content = NULL;
	int chunk_size = 0;
	int chunks_size = 0;
	int i = 0, b=0;

	ES_FILE *file = NULL;
	__u8* file_date = NULL;
	int file_len = 0, post_len = 0;
	char* fileName = NULL;
	char boundary_s[256];
	char boundary_e[128];
	char ContentType[64];
	char filetype[8];
	char link_name[64] = {0};
	int iscompress = 0;

	wifi_get_linkName(link_name);
	if( 0 == eLIBs_strlen(link_name) )
	{
		return NULL;
	}

#define POPST_BOUNDARY "KingvanSettingBoundaryForWorldchip"

	if( !(url[0] == 'h' && url[1] == 't' && url[2] == 't' && url[3] == 'p') )
	{
		CACTI_ERR_DEBUG("[url]:cacti_post_url_file url fail:%s\n", url);
		return NULL;
	}

	cacti_lock();

	eLIBs_strcpy(filetype,eLIBs_strchrlast(filePath, '.'));
	upper(filetype);
	eLIBs_printf("filetype %s,filePath %s\n",filetype,filePath);

	if( !eLIBs_strcmp(filetype, ".MP3") )
		strcpy(ContentType,"audio/mp3");
	else if( !eLIBs_strcmp(filetype, ".AMR") )
		strcpy(ContentType,"audio/amr");
	else if(!eLIBs_strcmp(filetype, ".JPG")
		||!eLIBs_strcmp(filetype, ".JPEG"))
		strcpy(ContentType,"image/jpeg");
	else if(!eLIBs_strcmp(filetype, ".GIF"))
		strcpy(ContentType,"image/gif");
	else if(!eLIBs_strcmp(filetype, ".PNG"))
		strcpy(ContentType,"image/png");
	else if(!eLIBs_strcmp(filetype, ".AVI"))
		strcpy(ContentType,"video/avi");
	else if(!eLIBs_strcmp(filetype, ".MP4"))
		strcpy(ContentType,"video/mpeg4");
	else if(!eLIBs_strcmp(filetype, ".WMV"))
		strcpy(ContentType,"video/x-ms-wmv");
	else if(!eLIBs_strcmp(filetype, ".RMVB"))
		strcpy(ContentType,"application/vnd.rn-realmedia-vbr");
	else if(!eLIBs_strcmp(filetype, ".MPEG"))
		strcpy(ContentType,"video/mpg");
	else if(!eLIBs_strcmp(filetype, ".MKV"))
		strcpy(ContentType,"video/x-matroska");

	else
	{
		CACTI_ERR_DEBUG("[url]:this file is not corret:%s\n", filePath);
		cacti_unlock();
		return NULL;
	}

	fileName = eLIBs_strchrlast(filePath, '\\')+1;
	eLIBs_sprintf(boundary_s,
			"--%s\r\n"
			"Content-Disposition: form-data; name=\"file\"; filename=\"%s\"\r\n"
			"Content-Type: %s\r\n"
			"\r\n",
			POPST_BOUNDARY, fileName,ContentType);
	eLIBs_sprintf(boundary_e,
			"\r\n--%s--\r\n",
			POPST_BOUNDARY);


	file = eLIBs_fopen(filePath, "rb");
	if( file == NULL )
	{
		CACTI_ERR_DEBUG("[url]:cacti_post_url_file open fail:%s\n", filePath);
		cacti_unlock();
		return NULL;
	}
	eLIBs_fseek(file, 0, SEEK_END);
	file_len = eLIBs_ftell(file);
	eLIBs_fseek(file, 0, SEEK_SET);

	file_date = malloc( POSTFILE_BUFLEN );// 1M bytes
	if( file_date == NULL )
	{
		CACTI_ERR_DEBUG("[url]:malloc file fail\n");
		eLIBs_fclose(file);
		cacti_unlock();
		return NULL;
	}


	*content_len = 0;

	cacti_html_param = cacti_alloc_socket_info();
	if( cacti_html_param == NULL )
	{
		CACTI_ERR_DEBUG("[url]:malloc fail\n");
		free(file_date);
		cacti_unlock();
		return NULL;
	}

	post_len = eLIBs_strlen(boundary_s) + file_len + eLIBs_strlen(boundary_e);

	CACTI_INF_DEBUG("[url]:post_len = %d+%d+%d\n", eLIBs_strlen(boundary_s), file_len, eLIBs_strlen(boundary_e) );

	(*is_text) = 0;


	cacti_getUrlInfo(url, cacti_html_param->host_addr, cacti_html_param->host_file, &cacti_html_param->portnumber);/*分析网址、端口、文件名等*/
	CACTI_INF_DEBUG("[url]:webhost:%s\n", cacti_html_param->host_addr);
	CACTI_INF_DEBUG("[url]:hostfile:%s\n", cacti_html_param->host_file);
	CACTI_INF_DEBUG("[url]:portnumber:%d\n\n", cacti_html_param->portnumber);

	wifi_reset_signal();
	err = vine_dns_gethostbyname(cacti_html_param->host_addr, &cacti_html_param->host);
	if( err != VINE_ERR_OK )
	{
		CACTI_ERR_DEBUG("[url]:http dns error\n");
		cacti_free_socket_info(cacti_html_param);
		free(file_date);
		cacti_unlock();
		return NULL;
	}

	eLIBs_sprintf(cacti_html_param->senfBuf,
					"POST /%s HTTP/1.1\r\n"
					"Host: %s\r\n"
					"Connection: keep-alive\r\n"
					"Content-Length: %d\r\n"
					"Accept: text/html,application/xhtml+xml,application/xml;q=0.9,image/webp,*/*;q=0.8\r\n"
					//"Origin: http://112.124.15.177\r\n"
					"User-Agent: Mozilla/4.0 (compatible; MSIE 5.01; Windows NT 5.0)\r\n"
					"Content-Type: multipart/form-data; boundary=%s\r\n"
					//"Referer: http://112.124.15.177/web_page/web_test/test_post_media.html\r\n"
					"Accept-Encoding: gzip, deflate\r\n"
					"Accept-Language: zh-CN,zh;q=0.8\r\n"
					"\r\n",
					 cacti_html_param->host_file, cacti_html_param->host_addr, post_len, POPST_BOUNDARY);

	CACTI_INF_DEBUG("[url]:%s", cacti_html_param->senfBuf);/*准备request，将要发送给主机*/

	wifi_reset_signal();
	cacti_html_param->sockClient=vine_socket(VINE_AF_INET, VINE_SOCK_STREAM, 0);// AF_INET ..tcp连接
	//初始化连接与端口号
	eLIBs_memset(&cacti_html_param->addrSrv, 0, sizeof(cacti_html_param->addrSrv));
	cacti_html_param->addrSrv.sin_len = sizeof(cacti_html_param->addrSrv);
	cacti_html_param->addrSrv.sin_addr.s_addr = cacti_html_param->host.addr;
	cacti_html_param->addrSrv.sin_family = VINE_AF_INET;
	cacti_html_param->addrSrv.sin_port = VINE_PP_HTONS(cacti_html_param->portnumber);
	wifi_reset_signal();
	err = vine_connect(cacti_html_param->sockClient, (struct vine_sockaddr*)&cacti_html_param->addrSrv, sizeof(cacti_html_param->addrSrv));
	if( err != VINE_ERR_OK )
	{
		CACTI_ERR_DEBUG("[url]:connect web server fail, %d!\n", err);
		vine_closesocket(cacti_html_param->sockClient);
		cacti_free_socket_info(cacti_html_param);
		free(file_date);
		cacti_unlock();
		return NULL;
	}

	if( cacti_html_param->fwlan != NULL )
	{
		eLIBs_fioctrl(cacti_html_param->fwlan, USBH_WLAN_UP_ACCELERATOR, 1, 0);
	}

	/*发送http请求request*/
	send_byte = 0;
	totalsend = 0;
	nbytes = eLIBs_strlen(cacti_html_param->senfBuf);
	while(totalsend < nbytes)
	{
		wifi_reset_signal();
		send_byte = vine_send(cacti_html_param->sockClient, cacti_html_param->senfBuf + totalsend, nbytes - totalsend, 0);
		if(send_byte == -1 )
		{
			if( cacti_html_param->fwlan != NULL )
			{
				eLIBs_fioctrl(cacti_html_param->fwlan, USBH_WLAN_UP_ACCELERATOR, 0, 0);
			}
			CACTI_ERR_DEBUG("[url]:send error!%d\n", send_byte);
			vine_closesocket(cacti_html_param->sockClient);
			cacti_free_socket_info(cacti_html_param);
			free(file_date);
			cacti_unlock();
			return NULL;
		}
		totalsend+=send_byte;
		CACTI_INF_DEBUG("[url]:%d bytes send OK!\n\n", totalsend);
	}
	send_byte = 0;
	totalsend = 0;
	nbytes = eLIBs_strlen(boundary_s);
	while(totalsend < nbytes)
	{
		wifi_reset_signal();
		send_byte = vine_send(cacti_html_param->sockClient, boundary_s + totalsend, nbytes - totalsend, 0);
		if(send_byte == -1 )
		{
			if( cacti_html_param->fwlan != NULL )
			{
				eLIBs_fioctrl(cacti_html_param->fwlan, USBH_WLAN_UP_ACCELERATOR, 0, 0);
			}
			CACTI_ERR_DEBUG("[url]:send error!%d\n", send_byte);
			vine_closesocket(cacti_html_param->sockClient);
			cacti_free_socket_info(cacti_html_param);
			free(file_date);
			cacti_unlock();
			return NULL;
		}
		totalsend+=send_byte;
		CACTI_INF_DEBUG("[url]:%d bytes send OK!\n\n", totalsend);
	}
	send_byte = 0;
	totalsend = 0;
	file_send_len =0;

	do{
		ret = eLIBs_fread(file_date, 1, POSTFILE_BUFLEN, file);
		if( ret <= 0 )
		{
			CACTI_ERR_DEBUG("[url]:read file fail, %d != %d\n", ret, file_len );
			file_len = ret;
		}
		else
		{
			CACTI_INF_DEBUG("[url]: eLIBs_fread ret= %d \n\n", ret);
			file_send_len += ret;
		}


		nbytes = ret;

		CACTI_INF_DEBUG("[url]:%d nbytes \n\n", nbytes);
		while(totalsend < nbytes)
		{
			wifi_reset_signal();
			send_byte = vine_send(cacti_html_param->sockClient, file_date + totalsend, /*nbytes - totalsend*/((nbytes - totalsend)>1024?1024:(nbytes - totalsend)), 0);
			if(send_byte == -1 )
			{
				if( cacti_html_param->fwlan != NULL )
				{
					eLIBs_fioctrl(cacti_html_param->fwlan, USBH_WLAN_UP_ACCELERATOR, 0, 0);
				}
				CACTI_ERR_DEBUG("[url]:send error!%d\n", send_byte);
				vine_closesocket(cacti_html_param->sockClient);
				cacti_free_socket_info(cacti_html_param);
				free(file_date);
				cacti_unlock();
				return NULL;
			}
			totalsend+=send_byte;
			//CACTI_INF_DEBUG("[url]:%d bytes file data send OK!\n\n", totalsend);
		}
		send_byte = 0;
		totalsend = 0;
		//eLIBs_printf("[url]:file_send_len: %d!\n\n", file_send_len);
	}while(file_send_len < file_len);


	eLIBs_fclose(file);
	free(file_date);

	send_byte = 0;
	totalsend = 0;
	nbytes = eLIBs_strlen(boundary_e);
	while(totalsend < nbytes)
	{
		wifi_reset_signal();
		send_byte = vine_send(cacti_html_param->sockClient, boundary_e + totalsend, nbytes - totalsend, 0);
		if(send_byte == -1 )
		{
			if( cacti_html_param->fwlan != NULL )
			{
				eLIBs_fioctrl(cacti_html_param->fwlan, USBH_WLAN_UP_ACCELERATOR, 0, 0);
			}
			CACTI_ERR_DEBUG("[url]:send error!%d\n", send_byte);
			vine_closesocket(cacti_html_param->sockClient);
			cacti_free_socket_info(cacti_html_param);
			cacti_unlock();
			return NULL;
		}
		totalsend+=send_byte;
		CACTI_INF_DEBUG("[url]:%d bytes send OK!\n\n", totalsend);
	}
	if( cacti_html_param->fwlan != NULL )
	{
		eLIBs_fioctrl(cacti_html_param->fwlan, USBH_WLAN_UP_ACCELERATOR, 0, 0);
	}

	 /* 连接成功了，接收http响应，response */
	i = 0;
	b = 0;
	while(i < 4)
	{
		int one_byte;
		wifi_reset_signal();
		one_byte = vine_recv(cacti_html_param->sockClient,&cacti_html_param->recvBuf[b],1, 0);
		if( one_byte != 1 )
		{
			CACTI_ERR_DEBUG("[url]:vine_recv one byte error!%d, %d\n", one_byte, __LINE__);
			vine_closesocket(cacti_html_param->sockClient);
			cacti_free_socket_info(cacti_html_param);
			//eLIBs_fclose(fwlan);
			cacti_unlock();
			return NULL;
		}

		if(cacti_html_param->recvBuf[b] == '\r' || cacti_html_param->recvBuf[b] == '\n')
			i++;
		else
			i = 0;
		CACTI_INF_DEBUG("%c", cacti_html_param->recvBuf[b]);/*把http头信息打印在屏幕上*/
		b++;
		if( b >= 3071 )
		{
			CACTI_ERR_DEBUG("[url]:%s, response is over 1024Byte\n", url);
			break;
		}
	}
	cacti_html_param->recvBuf[b] = '\0';

	if( cacti_comm_strstr(cacti_html_param->recvBuf, "Content-Type: text") != NULL )
	{
		CACTI_LINE_DEBUG
		(*is_text) = 1;
	}
	if( cacti_comm_strstr(cacti_html_param->recvBuf, "Content-Encoding: gzip") != NULL )
	{
		iscompress = 1;
	}
	else if( cacti_comm_strstr(cacti_html_param->recvBuf, "Content-Encoding: deflate") != NULL )
	{
		iscompress = 1;
	}
	if( cacti_comm_strstr(cacti_html_param->recvBuf, "Transfer-Encoding: chunked") != NULL )
	{
	NEXT_CHUNK:
		b = 0;
		i = 0;
		while( i < 2 )
		{
			int one_byte;
			wifi_reset_signal();
			one_byte = vine_recv(cacti_html_param->sockClient,&cacti_html_param->recvBuf[b],1, 0);
			if( one_byte != 1 )
			{
				CACTI_ERR_DEBUG("[url]:vine_recv one byte error!%d, %d\n", one_byte, __LINE__);
				vine_closesocket(cacti_html_param->sockClient);
				cacti_free_socket_info(cacti_html_param);
				free(content);
				cacti_unlock();
				return NULL;
			}
			CACTI_LINE_DEBUG

			CACTI_INF_DEBUG("%c", cacti_html_param->recvBuf[b]);
			if(cacti_html_param->recvBuf[b] == '\r' || cacti_html_param->recvBuf[b] == '\n')
				i++;
			else
				i = 0;
			b++;
		}
		chunk_size = cacti_strHexToInt(cacti_html_param->recvBuf, b-2);
		chunks_size += chunk_size;
		CACTI_INF_DEBUG("[url]:chunk_size=%d\n", chunk_size);
		if( chunk_size != 0 )
		{
			if( content == NULL )
				content = malloc(chunk_size+1);
			else
				content = realloc(content, (*content_len)+chunk_size+1);

			if( content == NULL )
				CACTI_ERR_DEBUG("[url]:text content alloc fail\n");

			nbytes = 0;
			while( nbytes != chunk_size )
			{
				int recv_ret;
				wifi_reset_signal();
				recv_ret = vine_recv(cacti_html_param->sockClient, &content[nbytes+(*content_len)], (chunk_size-nbytes), 0);
				if( recv_ret == 0 || recv_ret < 0 )
				{
					CACTI_ERR_DEBUG("[url]:recv content size (%d != %d)\n", nbytes ,chunk_size);
					vine_closesocket(cacti_html_param->sockClient);
					cacti_free_socket_info(cacti_html_param);
					free(content);
					cacti_unlock();
					return NULL;
				}
				nbytes += recv_ret;
			}
			CACTI_INF_DEBUG("[url]:content=%s\n", content);

			(*content_len) += nbytes;

			wifi_reset_signal();
			vine_recv(cacti_html_param->sockClient, cacti_html_param->recvBuf,2, 0);

			goto NEXT_CHUNK;
		}
	}
	else
	{
		char* temp_s = cacti_comm_strstr(cacti_html_param->recvBuf, "Content-Length: ");
		__s32 content_size = 0, index = 0;

		if( temp_s != NULL )
		{
			(*content_len) = cacti_strIntToInt(temp_s+eLIBs_strlen("Content-Length: "), 16);
			content = malloc((*content_len)+1);

			content_size = (*content_len);
			while(content_size > 0)
			{
				wifi_reset_signal();
				nbytes = vine_recv(cacti_html_param->sockClient, &content[index], (*content_len)-index, 0);
				if( nbytes == 0 || nbytes == -1 )
				{
					CACTI_ERR_DEBUG("[url]:recv end!\n");
					vine_closesocket(cacti_html_param->sockClient);
					cacti_free_socket_info(cacti_html_param);
					free(content);
					cacti_unlock();
					return NULL;
				}
				content_size -= nbytes;
				index += nbytes;
			}
			if( content_size != 0 )
				CACTI_ERR_DEBUG("[url]:recv content size (%d != %d)\n", index ,(*content_len));
		}
		else
		{
			CACTI_INF_DEBUG("[url]:%s\n", cacti_html_param->recvBuf);
		}
	}

	if( iscompress != 1 && content != NULL )
	{
		CACTI_LINE_DEBUG
		content[*content_len] = '\0';
		(*content_len) += 1;
	}
	for(i=0;i<*content_len;i++)
			eLIBs_printf("%c",content[i]);
	CACTI_LINE_DEBUG

	/* 结束通讯 */
	vine_closesocket(cacti_html_param->sockClient);

	cacti_free_socket_info(cacti_html_param);

	cacti_unlock();

	if( iscompress == 1 )
	{
		unsigned char *dest_content;
		unsigned long dest_content_len;
		int ret_unc;


		dest_content_len = 512*1024;
		dest_content = malloc(dest_content_len);
		ret_unc = uncompress(dest_content, &dest_content_len, (const unsigned char *)content, (unsigned long)(*content_len));
		if( 0 == ret_unc )
		{
			free(content);
			content = (char*)dest_content;
			*content_len = dest_content_len;
			content[*content_len] = '\0';
			(*content_len) += 1;
			CACTI_ERR_DEBUG("[url]:post file, uncompress success! %d\n", *content_len);
		}
		else
		{
			free(content);
			content = NULL;
			free(dest_content);
			dest_content = NULL;

			*content_len = 0;
			CACTI_ERR_DEBUG("[url]:post file, uncompress fail!\n");
		}
	}

	return content;
}


