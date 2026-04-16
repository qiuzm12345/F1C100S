/*
*********************************************************************************************************
*											        eMOD
*						            the Easy Portable/Player Develop Kits
*									         mod_cacti sub-system
*
*						        	(c) Copyright 2014-2016, Kingvan.Tong, China
*											 All Rights Reserved
*
* File    : cacti_api_entry.h
* By      : Kingvan.Tong  <kingvan@allwinnertech.com>
* Version : V1.00
* time    : 2014-07-09
*********************************************************************************************************
*/
#ifndef __CACTI_API_ENTRY_H__
#define __CACTI_API_ENTRY_H__

typedef struct cacti_wearther_day_tag
{
	char* wearcher_icon;
	__s32 wearcher_icon_size;
	char wearcher_spec[64];
	char range_centigrade[64];
	char date[64];
}cacti_wearther_day;


typedef struct cacti_wearther_5days_tag
{
	char charset[16];//"gbk"
	char city[64];
	char cur_centigrade[64];
	char cur_humidity[64];

	cacti_wearther_day  wearther_day[5];

}cacti_wearther_5days;


typedef struct cacti_file_attri_tag
{
	char	type[64];
	__s32	isSeek;
	__u32	size;

}cacti_file_attri;


typedef struct CACTI_API_ENTRY
{
	ES_FILE * (*ptr_cacti_fopen)(const char * url, const char * mode);
	__size (*ptr_cacti_fread)(void * ptr, __size size, __size nmemb, ES_FILE * stream);
	int (*ptr_cacti_fseek)(ES_FILE * stream, __s32 offset, int whence);
	__s32 (*ptr_cacti_ftell)(ES_FILE * stream);
	int (*ptr_cacti_fclose)(ES_FILE * stream);

	cacti_wearther_5days* (*ptr_cacti_wearther)(void);
	void (*ptr_cacti_wearther_free)(cacti_wearther_5days* wearther);

	__s32 (*ptr_cacti_sntp)(__date_t* time_data, __time_t* time_time);

	char* (*ptr_cacti_get_url_location_temp)(char *host,int *size);

	char* (*ptr_cacti_net_get_html_text)(char* url, int* str_text_len);
	void (*ptr_cacti_net_free_html_text)(char* ptext);
	char* (*ptr_cacti_net_get_octet_stream)(char* url, int* stream_len);

	char* (*ptr_cacti_net_get_octet_stream_vlc)(char* url, int* stream_len,int* islocation);
	void (*ptr_cacti_net_free_octet_stream)(char* pstream);

	cacti_file_attri* (*ptr_cacti_fattri)(ES_FILE * f);

	char* (*ptr_cacti_get_url_response)(char* url);
	void (*ptr_cacti_free_url_response)(char* presponse);

	char* (*ptr_cacti_post_html_text)(char* url, char* post_str, int* str_text_len);
	void (*ptr_cacti_free_post_html_text)(char* ptext);

	char* (*ptr_cacti_post_file)(char* url, char* filePath, int* str_text_len);
	void (*ptr_cacti_free_post_file)(char* ptext);

	__s32 (*ptr_cacti_download_file)(char* url, char* filepath);

	cacti_wearther_5days* (*ptr_cacti_wearther_ext)(int day);

	char* (*ptr_cacti_get_define_http)(char* url, int* stream_len, char* headInfo);
	void (*ptr_cacti_free_get_define_http)(char* pstream);
	char* (*ptr_cacti_post_define_http)(char* url, int* stream_len, char* post_content, int post_len, char* headInfo);
	void (*ptr_cacti_free_post_define_http)(char* pstream);

	char* (*ptr_cacti_get_big_octet_stream)(char* url, int* stream_len);
	void (*ptr_cacti_free_big_octet_stream)(char* pstream, int stream_len);

	char* (*ptr_cacti_download_prog)(char* url, int* stream_len, __pCBK_t cb);
	void (*ptr_cacti_free_download_prog)(char* pstream, int stream_len);

	__s32 (*ptr_cacti_gmt)(__date_t* time_data, __time_t* time_time);

	int (*ptr_cacti_socket_connect_to)(const char *host, const char *port);
	int (*ptr_cacti_socket_close)(int fd);
	int (*ptr_cacti_socket_non_block)(int fd);
	int (*ptr_cacti_socket_no_delay)(int fd);
	int (*ptr_cacti_socket_select)(int maxfdp1, void *readset, void *writeset, void *exceptset, void *timeout);
	int (*ptr_cacti_socket_recv)(int fd, void *data, __u32 len);
	int (*ptr_cacti_socket_send)(int fd, void *data, __u32 len);

	__s32 (*ptr_cacti_fpause)(ES_FILE * f);
	__s32 (*ptr_cacti_fresume)(ES_FILE * f);

	void (*ptr_cacti_stop_get_octet_stream)(void);
	void (*ptr_cacti_start_get_octet_stream)(void);

	char* (*ptr_cacti_execute_request)(char* host_name, int port, char* request);
	void (*ptr_cacti_free_execute_request)(char* request);

	__s32 (*ptr_cacti_download_file_ext)(char* url, char* filepath, __pCBK_t cb);


	void (*ptr_cacti_key_open)(void);
	void (*ptr_cacti_key_close)(void);

	cacti_wearther_5days* (*ptr_cacti_wearther_yahoo)(int day);

	void (*ptr_cacti_set_video)(__s32 video_flage);
	void (*ptr_cacti_dbg_report_time)(__s32 _index);

}cacti_api_entry_t;


#ifndef USED_BY_CACTIMOD	                        //not used by mod_cacti module itsef

#define CACTI_ENTRY_TBL      (0xe7100000   )     //this address is depended on the link address of mod_cacti
#define CACTI_FUNC_ENTRY     ((cacti_api_entry_t *)CACTI_ENTRY_TBL)

#define cacti_fopen                                 (CACTI_FUNC_ENTRY->ptr_cacti_fopen             			)
#define cacti_fread                                 (CACTI_FUNC_ENTRY->ptr_cacti_fread              		)
#define cacti_fseek                                 (CACTI_FUNC_ENTRY->ptr_cacti_fseek               		)
#define cacti_ftell                                 (CACTI_FUNC_ENTRY->ptr_cacti_ftell                		)
#define cacti_fclose                                (CACTI_FUNC_ENTRY->ptr_cacti_fclose              		)

#define cacti_wearther                              (CACTI_FUNC_ENTRY->ptr_cacti_wearther                	)
#define cacti_wearther_free                         (CACTI_FUNC_ENTRY->ptr_cacti_wearther_free              )

#define cacti_sntp                         			(CACTI_FUNC_ENTRY->ptr_cacti_sntp              			)
#define cacti_get_url_location_temp					(CACTI_FUNC_ENTRY->ptr_cacti_get_url_location_temp			)

#define cacti_get_html_text							(CACTI_FUNC_ENTRY->ptr_cacti_net_get_html_text		)
#define cacti_free_html_text						(CACTI_FUNC_ENTRY->ptr_cacti_net_free_html_text			)
#define cacti_get_octet_stream						(CACTI_FUNC_ENTRY->ptr_cacti_net_get_octet_stream		)
#define cacti_get_octet_stream_vlc					(CACTI_FUNC_ENTRY->ptr_cacti_net_get_octet_stream_vlc		)
#define cacti_free_octet_stream						(CACTI_FUNC_ENTRY->ptr_cacti_net_free_octet_stream		)

#define cacti_fattri								(CACTI_FUNC_ENTRY->ptr_cacti_fattri						)

#define cacti_get_url_response						(CACTI_FUNC_ENTRY->ptr_cacti_get_url_response			)
#define cacti_free_url_response						(CACTI_FUNC_ENTRY->ptr_cacti_free_url_response			)

#define cacti_post_html_text 						(CACTI_FUNC_ENTRY->ptr_cacti_post_html_text				)
#define cacti_free_post_html_text					(CACTI_FUNC_ENTRY->ptr_cacti_free_post_html_text		)

#define cacti_post_file	 							(CACTI_FUNC_ENTRY->ptr_cacti_post_file					)
#define cacti_free_post_file						(CACTI_FUNC_ENTRY->ptr_cacti_free_post_file				)

#define cacti_download_file							(CACTI_FUNC_ENTRY->ptr_cacti_download_file				)

#define cacti_wearther_ext							(CACTI_FUNC_ENTRY->ptr_cacti_wearther_ext				)

#define cacti_get_define_http						(CACTI_FUNC_ENTRY->ptr_cacti_get_define_http			)
#define cacti_free_get_define_http					(CACTI_FUNC_ENTRY->ptr_cacti_free_get_define_http		)
#define cacti_post_define_http						(CACTI_FUNC_ENTRY->ptr_cacti_post_define_http			)
#define cacti_free_post_define_http					(CACTI_FUNC_ENTRY->ptr_cacti_free_post_define_http		)

#define  cacti_get_big_octet_stream					(CACTI_FUNC_ENTRY->ptr_cacti_get_big_octet_stream		)
#define  cacti_free_big_octet_stream				(CACTI_FUNC_ENTRY->ptr_cacti_free_big_octet_stream		)

#define  cacti_download_prog						(CACTI_FUNC_ENTRY->ptr_cacti_download_prog				)
#define  cacti_free_download_prog					(CACTI_FUNC_ENTRY->ptr_cacti_free_download_prog			)

#define  cacti_gmt									(CACTI_FUNC_ENTRY->ptr_cacti_gmt						)

#define  cacti_socket_connect_to					(CACTI_FUNC_ENTRY->ptr_cacti_socket_connect_to			)
#define  cacti_socket_close							(CACTI_FUNC_ENTRY->ptr_cacti_socket_close				)
#define  cacti_socket_non_block						(CACTI_FUNC_ENTRY->ptr_cacti_socket_non_block			)
#define  cacti_socket_no_delay						(CACTI_FUNC_ENTRY->ptr_cacti_socket_no_delay			)
#define  cacti_socket_select						(CACTI_FUNC_ENTRY->ptr_cacti_socket_select				)
#define  cacti_socket_recv							(CACTI_FUNC_ENTRY->ptr_cacti_socket_recv				)
#define  cacti_socket_send							(CACTI_FUNC_ENTRY->ptr_cacti_socket_send				)

#define cacti_fpause                                (CACTI_FUNC_ENTRY->ptr_cacti_fpause                		)
#define cacti_fresume                               (CACTI_FUNC_ENTRY->ptr_cacti_fresume              		)

#define cacti_stop_get_octet_stream                 (CACTI_FUNC_ENTRY->ptr_cacti_stop_get_octet_stream      )
#define cacti_start_get_octet_stream                (CACTI_FUNC_ENTRY->ptr_cacti_start_get_octet_stream     )

#define cacti_execute_request                 		(CACTI_FUNC_ENTRY->ptr_cacti_execute_request      		)
#define cacti_free_execute_request                	(CACTI_FUNC_ENTRY->ptr_cacti_free_execute_request     	)

#define cacti_download_file_ext	                	(CACTI_FUNC_ENTRY->ptr_cacti_download_file_ext     	)

#define cacti_key_open								(CACTI_FUNC_ENTRY->ptr_cacti_key_open			   		)
#define cacti_key_close								(CACTI_FUNC_ENTRY->ptr_cacti_key_close			   		)

#define cacti_wearther_yahoo						(CACTI_FUNC_ENTRY->ptr_cacti_wearther_yahoo				)

#define cacti_set_video								(CACTI_FUNC_ENTRY->ptr_cacti_set_video					)
#define cacti_dbg_report_time						(CACTI_FUNC_ENTRY->ptr_cacti_dbg_report_time			)

#endif

#endif      /* __CACTI_API_ENTRY_H__ */
