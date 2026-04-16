/*
********************************************************************************
*                                cacti for http
*
*                (c) Copyright 2011-2015, All winners Co,Ld.
*                        All Right Reserved
*
* FileName		:  cacti.h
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
#ifndef __CACTI_I_H__
#define __CACTI_I_H__

#include "epdk.h"


//#define CACTI_INF_DEBUG	__log
#define CACTI_INF_DEBUG(...) //(eLIBs_printf("L%d(%s):", __LINE__, __FILE__),                 \
								 //	 eLIBs_printf(__VA_ARGS__)									        )
//#define CACTI_ERR_DEBUG		__log
#define CACTI_LINE_DEBUG            	//eLIBs_printf("@L%d\n", __LINE__);
#define CACTI_ERR_DEBUG(...)    		(eLIBs_printf("L%d(%s):", __LINE__, __FILE__),                 \
										 eLIBs_printf(__VA_ARGS__)									        )


#define CACTI_HTTPHEAD_EXT_FLAG "KINGVANHTTPHEADEXT"

#define realloc(ptr, size)	esMEMS_Realloc(0, ptr, size)
#define calloc(cnt, size)   esMEMS_Calloc(0, cnt, size)
#define malloc(size)		esMEMS_Malloc(0, size)
#define free(ptr)			esMEMS_Mfree(0, ptr)

//*********************** 模拟标准文件系统I/O **********************************/

#define CACTI_SEEK_SET 0 /* start of stream (see cacti_fseek) */
#define CACTI_SEEK_CUR 1 /* current position in stream (see cacti_fseek) */
#define CACTI_SEEK_END 2 /* end of stream (see cacti_fseek) */
#define CACTI_ES_EOF  -1

typedef struct cacti_socket_info_tag
{
	__s32 sockClient;
	struct vine_sockaddr_in addrSrv;
	vine_ip_addr_t host;

	char httphead_ext[512];
	//for recv and sned
	char senfBuf[2048];
	char recvBuf[3072];
	//for dns
	int portnumber;
	char host_addr[256];
	char host_file[1024];
	char url[1024];

	int recv_timeout;
	ES_FILE *fwlan;

}cacti_socket_info;

typedef struct cacti_socket_param_tag
{
	cacti_socket_info	socket_info;

	int					content_size;

	cacti_file_attri	file_attri;
	int					force_seek;
	int					chunked;

	int					is_pause;

}cacti_socket_net_io;

extern int uncompress (unsigned char *dest, unsigned long *destLen, const unsigned char *source, unsigned long sourceLen);

void cacti_lock(void);
void cacti_unlock(void);
cacti_socket_info* cacti_alloc_socket_info(void);
void cacti_free_socket_info( cacti_socket_info* info);
int cacti_comm_strncmp(const char * p1_str, const char * p2_str, __size_t len_max);
char * cacti_comm_strstr(char * pstr, char * psrch_str_temp);
void cacti_comm_print(char* keyStr, char* url);
char* cacti_comm_get_url(char* url);

ES_FILE * cacti_net_fopen(const char * url, const char * mode);
__size cacti_net_fread(void * ptr, __size size, __size nmemb, ES_FILE * f);
int cacti_net_fseek(ES_FILE * f, __s32 offset, int whence);
__s32 cacti_net_ftell(ES_FILE * f);
int cacti_net_fclose(ES_FILE * f);
cacti_file_attri* cacti_net_fattri(ES_FILE * f);
__s32 cacti_net_fpause(ES_FILE * f);
__s32 cacti_net_fresume(ES_FILE * f);

void cacti_net_key_open(void);
void cacti_net_key_close(void);

void cacti_net_set_video(__s32 video_flage);

cacti_wearther_5days* cacti_net_wearther(void);
cacti_wearther_5days* cacti_net_wearther_ext(int day);
cacti_wearther_5days* cacti_net_wearther_yahoo(int day);
void cacti_net_wearther_free(cacti_wearther_5days* wearther);

__s32 cacti_net_sntp(__date_t* time_data, __time_t* time_time);
__s32 cacti_net_gmt(__date_t* time_data, __time_t* time_time);

int cacti_net_get_url_location_temp(char *url,int* size);
char* cacti_net_get_html_text(char* url, int* str_text_len);
void cacti_net_free_html_text(char* ptext);
char* cacti_net_get_octet_stream(char* url, int* stream_len);
char* cacti_net_get_octet_stream_vlc(char* url, int* stream_len,int*location);

void cacti_net_free_octet_stream(char* pstream);

char* cacti_net_get_url_response(char* url);
void cacti_net_free_url_response(char* presponse);

char* cacti_net_post_html_text(char* url, char* post_str, int* str_text_len);
void cacti_net_free_post_html_text(char* ptext);

char* cacti_net_post_file(char* url, char* filePath, int* str_text_len);
void cacti_net_free_post_file(char* ptext);

__s32 cacti_net_download_file(char* url, char* filepath);

char* cacti_net_get_define_http(char* url, int* stream_len, char* headInfo);
void cacti_net_free_get_define_http(char* pstream);
char* cacti_net_post_define_http(char* url, int* stream_len, char* post_content, int post_len, char* headInfo);
void cacti_net_free_post_define_http(char* pstream);

char* cacti_net_get_big_octet_stream(char* url, int* stream_len);
void cacti_net_free_big_octet_stream(char* pstream, int stream_len);

char* cacti_net_download_prog(char* url, int* stream_len, __pCBK_t cb);
void cacti_net_free_download_prog(char* pstream, int stream_len);

int cacti_net_socket_connect_to(const char *host, const char *port);
int cacti_net_socket_close(int fd);
int cacti_net_socket_non_block(int fd);
int cacti_net_socket_no_delay(int fd);
int cacti_net_socket_select(int maxfdp1, void *readset, void *writeset, void *exceptset, void *timeout);
int cacti_net_socket_recv(int fd, void *data, __u32 len);
int cacti_net_socket_send(int fd, void *data, __u32 len);

void cacti_net_stop_get_octet_stream(void);
void cacti_net_start_get_octet_stream(void);

char* cacti_net_execute_request(char* host_name, int port, char* request);
void cacti_net_free_execute_request(char* request);

__s32 cacti_net_download_file_ext(char* url, char* filepath, __pCBK_t cb);
void cacti_net_dbg_report_time(__s32 index);

#endif//__CACTI_I_H__


