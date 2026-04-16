#include "epdk.h"

int g_isFirst = 1;
char g_lasttime[32], g_ver[32], g_guid[64];


typedef enum bbc_receive_message_type_t
{
	BBC_RECV_SAVE,
	BBC_RECV_DOWNLOAD,
}bbc_receive_message_t;

typedef struct bbc_receive_message_tag
{
	bbc_receive_message_t	t;
	void*					content;
}bbc_receive_message;

typedef struct bbc_wx_param_tag
{
	__u8			bbc_thdid;
	__krnl_event_t  *bbc_msg;
	__u8			mid_mod_bbc;
	__mp			*mod_bbc;
}bbc_wx_param;

bbc_wx_param* g_wx_param;

//长字符串消息打印
static void printf_string(const char* key, const char* buf)
{
	int i = 0;
	int len = eLIBs_strlen(buf);

	__log("%s:",key);
	for( i = 0; i < len; i++ )
		__log("%c", buf[i]);

	__log("\n");
}

//接收保存消息回调函数, 线程异步处理保存nor flash
static __s32 bbc_save( void* arg)
{
	bbc_wx_param* wx_param_temp;
	bbc_receive_message* msg_param;
	bbc_save_param_t *save_param = (bbc_save_param_t *)arg;

	wx_param_temp = g_wx_param;
	if( wx_param_temp == NULL )
	{
		__log("wx_param_temp == NULL\n");
		return -1;
	}
	if( save_param == NULL )
	{
		__log("save_param == NULL\n");
		return -1;
	}

	msg_param = esMEMS_Malloc(0, sizeof(bbc_receive_message));
	if( msg_param )
	{
		msg_param->content = esMEMS_Malloc(0, sizeof(bbc_save_param_t));
		if( msg_param->content )
		{
			msg_param->t = BBC_RECV_SAVE;
			eLIBs_memcpy(msg_param->content, save_param, sizeof(bbc_save_param_t));
			esKRNL_QPost(wx_param_temp->bbc_msg, (void *)msg_param);
		}
		else
		{
			__log("Malloc msg_param->content fail\n");
			return -1;
		}
	}
	else
	{
		__log("Malloc msg_param fail\n");
		return -1;
	}


	return 0;
}

//接收保存文字,图片,语言,短视频回调函数, 线程异步处理保存到外部存储
static __s32 bbc_download(void* arg)
{
	bbc_wx_param* wx_param_temp;
	bbc_receive_message* msg_param;
	bbc_download_info_t *download_info = (bbc_download_info_t *)arg;

	wx_param_temp = g_wx_param;
	if( wx_param_temp == NULL )
	{
		__log("wx_param_temp == NULL\n");
		return -1;
	}
	if( download_info == NULL )
	{
		__log("download_info == NULL\n");
		return -1;
	}

	msg_param = esMEMS_Malloc(0, sizeof(bbc_receive_message));
	if( msg_param )
	{
		msg_param->content = esMEMS_Malloc(0, sizeof(bbc_download_info_t));
		if( msg_param->content )
		{
			msg_param->t = BBC_RECV_DOWNLOAD;
			eLIBs_memcpy(msg_param->content, download_info, sizeof(bbc_download_info_t));
			esKRNL_QPost(wx_param_temp->bbc_msg, (void *)msg_param);
		}
		else
		{
			__log("Malloc msg_param->content fail\n");
			return -1;
		}
	}
	else
	{
		__log("Malloc msg_param fail\n");
		return -1;
	}


	return 0;
}

//线程异步处理保存
static void bbc_user_thread(void *p_arg)
{
	__u8				err;
	bbc_receive_message *msg = NULL;
	bbc_download_info_t *download_info = NULL;
	bbc_save_param_t *save_param = NULL;
	bbc_wx_param* wx_param_temp;
	char link_name[32] = {0};

	wx_param_temp = (bbc_wx_param*)p_arg;

	while(1)
	{
		//为了将消息处理完后再删除线程
		if(esKRNL_TDelReq(EXEC_prioself) == OS_TASK_DEL_REQ)
		{
			__log("delete bbc_thread task!\n");
			goto bbc_user_thread_exit2;
		}

		wifi_get_linkName(link_name);
		if( 0 == eLIBs_strlen(link_name) )
		{
			continue;
		}

		//进入微信云, isFirst(是否第一次使用微信云, 出厂设置一次), lasttime(上次使用结束的时间), ver(版本号);
		//后面需要保存这三个参数, 在线程里面保存
		if( g_isFirst == 1 )
		{
			if( bbc_wx_enter(1, BBC_DNAME, NULL, NULL, BBC_LICENCE, BBC_VENDOR, BBC_MODEL, g_guid) )//第一次设置
			{
				__log("bbc_wx_enter fail!\n");
				continue;
			}
		}
		else
		{
			if( bbc_wx_enter(0, BBC_DNAME, g_lasttime, g_ver, BBC_LICENCE, BBC_VENDOR, BBC_MODEL, g_guid) )//第一次设置
			{
				__log("bbc_wx_enter fail!\n");
				continue;
			}
		}

		//开始运行微信云, 设置保存设置回调函数, 设置文字,图片,音频,短视频接收回调函数.
		if( bbc_wx_start( esKRNL_GetCallBack((__pCBK_t)bbc_save),  esKRNL_GetCallBack((__pCBK_t)bbc_download)) )
		{
			__log("bbc_wx_start fail!\n");
			continue;
		}
		break;
	}

	bbc_wx_getTicket();
	g_isFirst = 0;

	while(1)
	{
		msg = esKRNL_QPend(wx_param_temp->bbc_msg, 100, &err);
		if( err != OS_NO_ERR )
		{
			//为了将消息处理完后再删除线程
			if(esKRNL_TDelReq(EXEC_prioself) == OS_TASK_DEL_REQ)
			{
				__log("delete bbc_thread task!\n");
				break;
			}
			continue;
		}
		if( msg->t == BBC_RECV_SAVE )//保存
		{
			save_param = (bbc_save_param_t*)msg->content;
			__log("========save========\n");
			__log("isfirst :%d\n", save_param->isfirst);				//是否第一次注册
			printf_string("lasttime", save_param->lasttime);			//上次接收的时间
			printf_string("version ", save_param->version);				//当前微信云的版本号
			printf_string("guid    ", save_param->guid);				//设备GUID
			__log("====================\n");
			eLIBs_strcpy(g_lasttime, save_param->lasttime);
			eLIBs_strcpy(g_ver, save_param->version);
			eLIBs_strcpy(g_guid, save_param->guid);
		}
		else if( msg->t == BBC_RECV_DOWNLOAD )//下载
		{
			download_info = (bbc_download_info_t*)msg->content;
			__log("========download========\n");
			__log("content type:%d\n", download_info->t);					//类型: 文字,图片,语言,视频
			printf_string("user openid ", download_info->openid);		//微信ID
			printf_string("user name   ", download_info->nickname);		//微信字
			printf_string("createtime  ", download_info->createtime);	//接收时间
			printf_string("headimgurl  ", download_info->headimgurl);	//微信图像URL
			if( download_info->t == BBC_CONTENT_TEXT )
				__log("content     :%s\n", download_info->content);
			else
				printf_string("content     ", download_info->content);		//内容的URL, 其中文字就直接是字符串了
			printf_string("thumb       ", download_info->thumb);		//视频的缩略图
			__log("========================\n");
		}
		else
		{
			__log("don't support %d\n", msg->t);
		}
		//释放内存
		esMEMS_Mfree(0, msg->content);
		esMEMS_Mfree(0, msg);

	}
/*bbc_user_thread_exit1:*/
	//暂停服务器
	bbc_wx_stop();
bbc_user_thread_exit2:

	esKRNL_TDel(EXEC_prioself);
}

void* BBC_init(const char* isfirst, const char* lastTime, const char* guid)
{
	__u8			err;

	//分配全局变量
	g_wx_param = esMEMS_Malloc(0, sizeof(bbc_wx_param));
	if( g_wx_param == NULL )
	{
		__log("alloc g_wx_param fail\n");
		return NULL;
	}
	eLIBs_memset(g_wx_param, 0, sizeof(bbc_wx_param));

	//加载模块
	g_wx_param->mid_mod_bbc = esMODS_MInstall("d:\\mod\\bbc.mod", 0);
	if(!g_wx_param->mid_mod_bbc)
	{
		__log("bbc.mod install fail!\n");
		goto bbc_main_fail;
	}
	else
	{
		//开启模块
		g_wx_param->mod_bbc = esMODS_MOpen(g_wx_param->mid_mod_bbc, 0);
		if(g_wx_param->mod_bbc == 0)
		{
			__log("bbc.mod start fail!\n");
			goto bbc_main_fail;
		}
	}

	//创建队列
	g_wx_param->bbc_msg = esKRNL_QCreate(32);
	if(g_wx_param->bbc_msg == NULL){
		__log("ERR: esKRNL_QCreate msg failed\n");
		goto bbc_main_fail;
	}

	g_isFirst = (isfirst[0] == '0') ? 0:1;
	eLIBs_strcpy(g_lasttime, lastTime);
	eLIBs_strcpy(g_ver, "0.0.8");
	eLIBs_strcpy(g_guid, guid);

	//开启线程
	g_wx_param->bbc_thdid = esKRNL_TCreate(bbc_user_thread, g_wx_param, 0x400, KRNL_priolevel3);
	if( 0 == g_wx_param->bbc_thdid )
	{
		__log("create bbc_thread failed\n");
		goto bbc_main_fail1;
	}


	return g_wx_param;


bbc_main_fail1:
	//关闭服务器
	bbc_wx_exit();
bbc_main_fail:
	//关闭模块
	if( g_wx_param->mod_bbc )
	{
		esMODS_MClose(g_wx_param->mod_bbc);
		g_wx_param->mod_bbc = NULL;
	}
	//卸载模块
	if( g_wx_param->mid_mod_bbc )
	{
		esMODS_MUninstall(g_wx_param->mid_mod_bbc);
		g_wx_param->mid_mod_bbc = 0;
	}
	//关闭线程
	if(g_wx_param->bbc_thdid)
	{
		err = esKRNL_TDelReq(g_wx_param->bbc_thdid);
		while(err != OS_TASK_NOT_EXIST)
		{
			__log("wait for delete g_wx_param->bbc_thdid!\n");
			esKRNL_TimeDlyResume(g_wx_param->bbc_thdid);
			err = esKRNL_TDelReq(g_wx_param->bbc_thdid);
			esKRNL_TimeDly(1);
		}
		g_wx_param->bbc_thdid = 0;
	}
	//删除队列
	if( g_wx_param->bbc_msg )
	{
		esKRNL_QDel(g_wx_param->bbc_msg, 0, &err);
		g_wx_param->bbc_msg = NULL;
	}
	//释放全局内存
	esMEMS_Mfree(0, g_wx_param);

	return NULL;
}

void BBC_unint(void* param)
{
	__u8 err;
	bbc_wx_param* wx_param_temp;

	param = g_wx_param;

	if( param == NULL )
		return;

	wx_param_temp = (bbc_wx_param*)param;

	//关闭线程
	if(wx_param_temp->bbc_thdid)
	{
		err = esKRNL_TDelReq(wx_param_temp->bbc_thdid);
		while(err != OS_TASK_NOT_EXIST)
		{
			__log("wait for delete wx_param_temp->bbc_thdid!\n");
			esKRNL_TimeDlyResume(wx_param_temp->bbc_thdid);
			err = esKRNL_TDelReq(wx_param_temp->bbc_thdid);
			esKRNL_TimeDly(1);
		}
		wx_param_temp->bbc_thdid = 0;
	}
	//删除队列
	if( wx_param_temp->bbc_msg )
	{
		esKRNL_QDel(wx_param_temp->bbc_msg, 0, &err);
		wx_param_temp->bbc_msg = NULL;
	}
	//关闭服务器
	bbc_wx_exit();
	//关闭模块
	if( wx_param_temp->mod_bbc )
	{
		esMODS_MClose(wx_param_temp->mod_bbc);
		wx_param_temp->mod_bbc = NULL;
	}
	//卸载模块
	if( wx_param_temp->mid_mod_bbc )
	{
		esMODS_MUninstall(wx_param_temp->mid_mod_bbc);
		wx_param_temp->mid_mod_bbc = 0;
	}
	//释放全局内存
	esMEMS_Mfree(0, wx_param_temp);
}



//回调函数显示进度的百分比, 不要在这个函数里面停留过久. 最好把里面的值给其他线程去处理显示.
static __s32 get_progress( void* arg)
{
	int progress = (int)arg;

	//progress : 0 ~ 100
	__log("progress = %d\n", progress);

	return 0;
}

__s32 download_img(void)
{
	bbc_firmware* fir = NULL;
	char* img_buf = NULL;
	int stream_len = 0;;

	//先确保bbc.mod模块加载, 如果没有加载会死机, 一般微信相框会加载
	fir = bbc_get_firmwareInfo();
	if( fir == NULL )
		return -1;

	img_buf = cacti_download_prog( fir->url, &stream_len, esKRNL_GetCallBack((__pCBK_t)get_progress) );
	if( img_buf && stream_len == fir->img_len )
	{
		__log("=============download img file OK!=================\n");
		__log("img ver        :%s\n", fir->ver);
		__log("img description:%s\n", fir->description);
		__log("===================================================\n");
		//通过img_buf去升级固件
		//todo
		return 0;
	}

	return -1;
}


__u8			mid_mod_wifi;
__mp			*mod_wifi;
//初始化WLAN
__s32 wifi_start(struct wpa_station_info* wlan_list, int cnt)
{
#if 1
	//加载模块
	mid_mod_wifi = esMODS_MInstall("d:\\mod\\wifi.mod", 0);
	if(!mid_mod_wifi)
	{
		__log("wifi.mod install fail!\n");
		return -1;
	}
	else
	{
		//开启模块
		mod_wifi = esMODS_MOpen(mid_mod_wifi, 0);
		if(mod_wifi == 0)
		{
			__log("wifi.mod start fail!\n");
			esMODS_MClose(mod_wifi);
			mod_wifi = NULL;
			return -1;
		}
	}

	wifi_init(wlan_list, cnt);
#else
	char url[128];
	int len;
	char* stream = NULL;

	__log("start test\n");

	eLIBs_strcpy(url, "http://121.40.210.205/images/la/huaijiujinqu.png");
	stream = cacti_get_octet_stream(url, &len);
	cacti_free_octet_stream(stream);

	eLIBs_strcpy(url, "http://121.40.210.205/images/la/sanshinianlaoge.png");
	stream = cacti_get_octet_stream(url, &len);
	cacti_free_octet_stream(stream);

	eLIBs_strcpy(url, "http://121.40.210.205/images/la/minge.png");
	stream = cacti_get_octet_stream(url, &len);
	cacti_free_octet_stream(stream);

	eLIBs_strcpy(url, "http://121.40.210.205/images/la/tiange.png");
	stream = cacti_get_octet_stream(url, &len);
	cacti_free_octet_stream(stream);

	eLIBs_strcpy(url, "http://121.40.210.205/images/la/liuxingyinyue.png");
	stream = cacti_get_octet_stream(url, &len);
	cacti_free_octet_stream(stream);

	eLIBs_strcpy(url, "http://121.40.210.205/images/la/caoyuangequ.png");
	stream = cacti_get_octet_stream(url, &len);
	cacti_free_octet_stream(stream);

	eLIBs_strcpy(url, "http://121.40.210.205/images/la/geminghongge.png");
	stream = cacti_get_octet_stream(url, &len);
	cacti_free_octet_stream(stream);

	eLIBs_strcpy(url, "http://121.40.210.205/images/la/yingshijinqu.png");
	stream = cacti_get_octet_stream(url, &len);
	cacti_free_octet_stream(stream);

	__log("end test\n");
#endif

	return 0;
}

//卸载WLAN
__s32 wifi_end(void)
{
	//关闭模块
	if( mod_wifi )
	{
		esMODS_MClose(mod_wifi);
		mod_wifi = NULL;
	}
	//卸载模块
	if( mid_mod_wifi )
	{
		esMODS_MUninstall(mid_mod_wifi);
		mid_mod_wifi = 0;
	}

	return 0;
}











