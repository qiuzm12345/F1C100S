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
* Date			:  2016/08/23
*
* History:
*		<time> 			<author>	 <version >		<desc>
*	   2016/08/23		Kingvan			1.0			build this file
*
********************************************************************************
*/

#include "cacti_i.h"

extern __u8 g_isstopGet;

#define CACTI_DOANLOAD_BUFFER_NUM	4
#define CACTI_DOANLOAD_BUFFER_SIZE	(16*1024) //Byte

typedef struct download_buf_inf_tag
{
	__u32			buf_size;
	__u8			*buf;
}download_buf_inf;

typedef struct download_param_tag
{
	ES_FILE				*fileH;

	download_buf_inf	buf_info[CACTI_DOANLOAD_BUFFER_NUM];
	__krnl_event_t  	*get_memQ;
	__krnl_event_t  	*set_memQ;
	__s32				write_fail;

	__u8				thdid;
}download_param;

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
			else
			{
				eLIBs_strcpy(httphead_ext, headInfo_mid);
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

//参考cacti_get_url_bigContent()函数
static __s32 cacti_get_url_bigContent_ext(char* url_temp, int* str_text_len, char* response, char* headInfo_mid, __pCBK_t cb, download_param *param)
{
	vine_err_t err;

	cacti_socket_info* cacti_html_param;

	int send_byte, totalsend, nbytes;

	download_buf_inf* content = NULL;
	int i = 0, b=0;
	char* url;
	char link_name[64] = {0};
	__u64 progress_cur = 0, progress_old = 0, len_temp;

	wifi_get_linkName(link_name);
	if( 0 == eLIBs_strlen(link_name) )
	{
		return -1;
	}

	CACTI_LINE_DEBUG

	if( g_isstopGet == 1 )
	{
		CACTI_ERR_DEBUG("[url]:g_isstopGet == 1\n");
		return -1;
	}

	url_temp = cacti_comm_get_url(url_temp);

	if( !(url_temp[0] == 'h' && url_temp[1] == 't' && url_temp[2] == 't' && url_temp[3] == 'p') )
	{
		CACTI_ERR_DEBUG("[url]:cacti_get_url_bigContent_ext fail:%s\n", url_temp);
		return -1;
	}

	//cacti_lock();

	(*str_text_len) = 0;
	if( cb != NULL ) esKRNL_CallBack(cb, (void *)0);

	cacti_html_param = cacti_alloc_socket_info();
	if( cacti_html_param == NULL )
	{
		CACTI_ERR_DEBUG("[url]:malloc fail\n");
		//cacti_unlock();
		return -1;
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
		return -1;
	}

	if( g_isstopGet == 1 )
	{
		CACTI_ERR_DEBUG("[url]:g_isstopGet == 1\n");
		cacti_free_socket_info(cacti_html_param);
		//cacti_unlock();
		return -1;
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
	//cacti_comm_print("cacti_get_url_bigContent_ext senfBuf:", cacti_html_param->senfBuf);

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

	if( g_isstopGet == 1 )
	{
		CACTI_ERR_DEBUG("[url]:g_isstopGet == 1\n");
		vine_closesocket(cacti_html_param->sockClient);
		cacti_free_socket_info(cacti_html_param);
		//cacti_unlock();
		return -1;
	}

	wifi_reset_signal();
	err = vine_connect(cacti_html_param->sockClient, (struct vine_sockaddr*)&cacti_html_param->addrSrv, sizeof(cacti_html_param->addrSrv));
	if( err != VINE_ERR_OK )
	{
		CACTI_ERR_DEBUG("[url]:connect web server fail, %d!\n", err);
		vine_closesocket(cacti_html_param->sockClient);
		cacti_free_socket_info(cacti_html_param);
		//cacti_unlock();
		return -1;
	}

	if( g_isstopGet == 1 )
	{
		CACTI_ERR_DEBUG("[url]:g_isstopGet == 1\n");
		vine_closesocket(cacti_html_param->sockClient);
		cacti_free_socket_info(cacti_html_param);
		//cacti_unlock();
		return -1;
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
			return -1;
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
		if( one_byte != 1 || g_isstopGet == 1)
		{
			CACTI_ERR_DEBUG("[url]:vine_recv one byte error!%d, %d\n", one_byte, __LINE__);
			vine_closesocket(cacti_html_param->sockClient);
			cacti_free_socket_info(cacti_html_param);
			//cacti_unlock();
			return -1;
		}

		if(cacti_html_param->recvBuf[b] == '\r' || cacti_html_param->recvBuf[b] == '\n')
			i++;
		else
			i = 0;
		CACTI_INF_DEBUG("%c", cacti_html_param->recvBuf[b]);/*把http头信息打印在屏幕上*/
		b++;
		if( b >= 2047 )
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

		return -1;
	}
	CACTI_LINE_DEBUG

	if( NULL == cacti_comm_strstr(cacti_html_param->recvBuf, "HTTP/1.1 200 OK") )
	{
		CACTI_ERR_DEBUG("[url]:%s\n", cacti_html_param->recvBuf);
		vine_closesocket(cacti_html_param->sockClient);
		cacti_free_socket_info(cacti_html_param);
		//cacti_unlock();
		return -1;
	}

	if( 0 == cacti_getKeyContent(cacti_html_param->recvBuf, "Location: ", url) )
	{
		vine_closesocket(cacti_html_param->sockClient);
		cacti_html_param->sockClient = -1;
		goto LOCATION_URL_URL;
	}
	if( cacti_comm_strstr(cacti_html_param->recvBuf, "Transfer-Encoding: chunked") != NULL )
	{
		CACTI_ERR_DEBUG("[url]:cacti_get_url_bigContent_ext Transfer-Encoding: chunked\n");
	}
	else
	{
		char* temp_s = cacti_comm_strstr(cacti_html_param->recvBuf, "Content-Length: ");
		__s32 content_size = 0, index = 0;

		if( temp_s != NULL )
		{
			(*str_text_len) = cacti_strIntToInt(temp_s+eLIBs_strlen("Content-Length: "), 16);
			content = (download_buf_inf*)esKRNL_QPend(param->set_memQ, 0, &err);
			if( param->write_fail == 1 )
			{
				CACTI_ERR_DEBUG("[url]:write file error!\n");
				vine_closesocket(cacti_html_param->sockClient);
				cacti_free_socket_info(cacti_html_param);
				//cacti_unlock();
				return -1;
			}

			CACTI_LINE_DEBUG
			content_size = (*str_text_len);
			while(content_size > 0 && content->buf != NULL)
			{
				wifi_reset_signal();
				nbytes = vine_recv(cacti_html_param->sockClient, content->buf,
						(((*str_text_len)-index)>CACTI_DOANLOAD_BUFFER_SIZE) ? CACTI_DOANLOAD_BUFFER_SIZE : ((*str_text_len)-index), 0);
				if( nbytes == 0 || nbytes == -1 || g_isstopGet == 1)
				{
					CACTI_ERR_DEBUG("[url]:recv end!\n");
					vine_closesocket(cacti_html_param->sockClient);
					cacti_free_socket_info(cacti_html_param);
					//cacti_unlock();
					return -1;
				}
				content->buf_size = nbytes;
				esKRNL_QPost(param->get_memQ, (void *)content);

				content_size -= nbytes;
				index += nbytes;

				len_temp = (*str_text_len);
				progress_cur = (len_temp-content_size)*100/len_temp;
				if( cb != NULL && progress_cur != progress_old )
				{
					esKRNL_CallBack( cb, (void*)(__s32)progress_cur );
					progress_old = progress_cur;
				}

				content = (download_buf_inf*)esKRNL_QPend(param->set_memQ, 0, &err);
				if( param->write_fail == 1 )
				{
					CACTI_ERR_DEBUG("[url]:write file error!(%d,%d)\n", (*str_text_len), content_size);
					vine_closesocket(cacti_html_param->sockClient);
					cacti_free_socket_info(cacti_html_param);
					//cacti_unlock();
					return -1;
				}
			}
			if( content_size != 0 )
				CACTI_ERR_DEBUG("[url]:recv content size (%d != %d)\n", index ,(*str_text_len));
		}
		else
		{
			CACTI_ERR_DEBUG("[url]:%s\n", cacti_html_param->recvBuf);
		}
	}
	CACTI_LINE_DEBUG

	/* 结束通讯 */
	vine_closesocket(cacti_html_param->sockClient);
	CACTI_LINE_DEBUG

	cacti_free_socket_info(cacti_html_param);


	//cacti_unlock();
	CACTI_LINE_DEBUG

	return 0;
}

static void cacti_download_thread(void *p_arg)
{
	__u8				err;
	download_buf_inf	*buf_inf;
	download_param		*param;
	__u32				ret_w;
	__s32				cnt = 0;

	param = (download_param*)p_arg;

	while(1)
	{
		buf_inf = (download_buf_inf*)esKRNL_QPend(param->get_memQ, 20, &err);
		if( err != OS_NO_ERR )
		{
			//为了将消息处理完后再删除线程
			if(esKRNL_TDelReq(EXEC_prioself) == OS_TASK_DEL_REQ)
			{
				break;
			}
			continue;
		}

		ret_w = eLIBs_fwrite(buf_inf->buf, 1, buf_inf->buf_size, param->fileH);
		cnt = 0;
		while( ret_w != buf_inf->buf_size && cnt < 10 )
		{
			esKRNL_TimeDly(1);
			CACTI_ERR_DEBUG("[url]:try to write\n");
			ret_w = eLIBs_fwrite(buf_inf->buf, 1, buf_inf->buf_size, param->fileH);
			cnt++;
		}
		if( cnt >= 10 )
		{
			CACTI_ERR_DEBUG("[url]:cacti_download_thread write fail:(%d,%d)\n", ret_w, buf_inf->buf_size);
			param->write_fail = 1;
		}

		esKRNL_QPost(param->set_memQ, (void *)buf_inf);
	}

	esKRNL_TDel(EXEC_prioself);
}

static download_param* cacti_download_file_init(char* filePath)
{
	download_param *param = NULL;
	__u8 err;
	__s32 i = 0;

	param = (download_param*)malloc( sizeof(download_param) );
	if( param ==  NULL )
	{
		CACTI_ERR_DEBUG("[url]:cacti_download_file_init fail\n");
		return NULL;
	}
	eLIBs_memset(param, 0, sizeof(download_param));


	param->fileH = eLIBs_fopen(filePath, "wb");
	if( param->fileH == NULL )
	{
		CACTI_ERR_DEBUG("[url]:cacti_download_file_init open:%s fail!\n", filePath);
		goto cacti_download_file_init_fail;
	}

	param->get_memQ = esKRNL_QCreate(CACTI_DOANLOAD_BUFFER_NUM);
	if(param->get_memQ == NULL)
	{
		CACTI_ERR_DEBUG("[url]:cacti_download_file_init esKRNL_QCreate fail!\n");
		goto cacti_download_file_init_fail;
	}
	param->set_memQ = esKRNL_QCreate(CACTI_DOANLOAD_BUFFER_NUM);
	if(param->set_memQ == NULL)
	{
		CACTI_ERR_DEBUG("[url]:cacti_download_file_init esKRNL_QCreate fail!\n");
		goto cacti_download_file_init_fail;
	}

	for(i = 0; i < CACTI_DOANLOAD_BUFFER_NUM; i++)
	{
		param->buf_info[i].buf = (__u8*)esMEMS_Palloc( CACTI_DOANLOAD_BUFFER_SIZE/1024, 0);
		if( param->buf_info[i].buf == NULL )
		{
			CACTI_ERR_DEBUG("[url]:cacti_download_file_init esMEMS_Palloc fail, %d!\n", i);
			goto cacti_download_file_init_fail;
		}
	}

	for(i = 0; i < CACTI_DOANLOAD_BUFFER_NUM; i++)
	{
		esKRNL_QPost(param->set_memQ, (void *)(&param->buf_info[i]));
	}

	param->thdid = esKRNL_TCreate(cacti_download_thread, param, 0x2000, KRNL_priolevel1);
	if( 0 == param->thdid )
	{
		CACTI_ERR_DEBUG("[url]:cacti_download_file_init esKRNL_TCreate fail!\n");
		goto cacti_download_file_init_fail;
	}

	return param;

cacti_download_file_init_fail:

	if(param->fileH) eLIBs_fclose(param->fileH);
	if(param->get_memQ) esKRNL_QDel(param->get_memQ, 0, &err);
	if(param->set_memQ) esKRNL_QDel(param->set_memQ, 0, &err);
	for(i = 0; i < CACTI_DOANLOAD_BUFFER_NUM; i++)
	{
		if( param->buf_info[i].buf != NULL )
		{
			esMEMS_Pfree((void*)param->buf_info[i].buf, CACTI_DOANLOAD_BUFFER_SIZE/1024);
		}
	}
	if(param->thdid)
	{
		err = esKRNL_TDelReq(param->thdid);
		while(err != OS_TASK_NOT_EXIST)
		{
			esKRNL_TimeDly(10);
			err = esKRNL_TDelReq(param->thdid);
		}
	}

	if(param) free(param);

	return NULL;

}

static void cacti_download_file_uninit(download_param* param)
{
	__u8 err;
	__s32 i = 0;

	if(param == NULL )
		return;

	if(param->thdid)
	{
		err = esKRNL_TDelReq(param->thdid);
		while(err != OS_TASK_NOT_EXIST)
		{
			esKRNL_TimeDly(10);
			err = esKRNL_TDelReq(param->thdid);
		}
	}

	if(param->fileH) eLIBs_fclose(param->fileH);

	if(param->get_memQ) esKRNL_QDel(param->get_memQ, 0, &err);

	if(param->set_memQ) esKRNL_QDel(param->set_memQ, 0, &err);

	for(i = 0; i < CACTI_DOANLOAD_BUFFER_NUM; i++)
	{
		if( param->buf_info[i].buf != NULL )
		{
			esMEMS_Pfree((void*)param->buf_info[i].buf, CACTI_DOANLOAD_BUFFER_SIZE/1024);
		}
	}
	if(param) free(param);
}

__s32 cacti_net_download_file_ext(char* url, char* filepath, __pCBK_t cb)
{
	download_param *param = NULL;
	__s32 ret = -1;
	int str_text_len = 0;

	param = cacti_download_file_init(filepath);
	if( param == NULL )
	{
		return -1;
	}

	ret = cacti_get_url_bigContent_ext(url, &str_text_len, NULL, NULL, cb, param);

	cacti_download_file_uninit(param);

	if( ret == -1 )
	{
		eLIBs_remove(filepath);
	}

	return ret;
}



