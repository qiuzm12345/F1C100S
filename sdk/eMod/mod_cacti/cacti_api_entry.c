/*
*********************************************************************************************************
*											        eMOD
*						            the Easy Portable/Player Develop Kits
*									         mod_cacti sub-system
*
*						        	(c) Copyright 2010-2011, Kingvan.Tong, China
*											 All Rights Reserved
*
* File    : cacti_api_entry.c
* By      : Kingvan.Tong
* Version : V1.00
* time    : 2014-07-09
*********************************************************************************************************
*/
#include "cacti/cacti_i.h"



#pragma arm section rodata = "API_TBL"

const cacti_api_entry_t cacti_api =
{
	cacti_net_fopen,
	cacti_net_fread,
	cacti_net_fseek,
	cacti_net_ftell,
	cacti_net_fclose,

	cacti_net_wearther,
	cacti_net_wearther_free,

	cacti_net_sntp,
	cacti_net_get_url_location_temp,

	cacti_net_get_html_text,
	cacti_net_free_html_text,
	cacti_net_get_octet_stream,
	cacti_net_get_octet_stream_vlc,
	cacti_net_free_octet_stream,

	cacti_net_fattri,

	cacti_net_get_url_response,
	cacti_net_free_url_response,

	cacti_net_post_html_text,
	cacti_net_free_post_html_text,

	cacti_net_post_file,
	cacti_net_free_post_file,

	cacti_net_download_file,

	cacti_net_wearther_ext,

	cacti_net_get_define_http,
	cacti_net_free_get_define_http,
	cacti_net_post_define_http,
	cacti_net_free_post_define_http,

	cacti_net_get_big_octet_stream,
	cacti_net_free_big_octet_stream,

	cacti_net_download_prog,
	cacti_net_free_download_prog,

	cacti_net_gmt,

	cacti_net_socket_connect_to,
	cacti_net_socket_close,
	cacti_net_socket_non_block,
	cacti_net_socket_no_delay,
	cacti_net_socket_select,
	cacti_net_socket_recv,
	cacti_net_socket_send,

	cacti_net_fpause,
	cacti_net_fresume,

	cacti_net_stop_get_octet_stream,
	cacti_net_start_get_octet_stream,

	cacti_net_execute_request,
	cacti_net_free_execute_request,

	cacti_net_download_file_ext,

	cacti_net_key_open,
	cacti_net_key_close,

	cacti_net_wearther_yahoo,

	cacti_net_set_video,
	cacti_net_dbg_report_time
};

#pragma arm section


