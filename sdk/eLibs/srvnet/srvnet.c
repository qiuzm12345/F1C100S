/*
********************************************************************************
*                                srvnet for http
*
*                (c) Copyright 2011-2015, All winners Co,Ld.
*                        All Right Reserved
*
* FileName		:  srvnet.c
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

//获取资源分类,
//id: 为父类的id，意思是获取该类下的子分类。
//body: 如果body后的大括号内部为空(即 body={}), 则获取全部顶层分类。
//http://www.nybgjd.com/erge/api/getCata?header={"sign":"xxx","client":1}&body={"id":xx}

//获取资源列表
//id:   类别id，当id对应的hasseq必须为0才有效。 意思是：获取当前分类下的‘某页’资源列表
//pageindex： 页码，从1开始。 每页15个条目。
//http://www.nybgjd.com/erge/api/getresList?header={"sign":"xxxx","client":1}&body={"id":xxx,"pageindex":xxx}

//获取资源的播放列表。
//为什么不是获取播放地址，而是获取播放列表？因为有很多资源以类似于动画片的形式存在，有很多集，获取单集也是获取播放列表的一种特殊形式而已。
//http://www.nybgjd.com/erge/api/getPlayList?header={"sign":"xxx","client":1}&body={"id":xxx,"pageindex":xxxx}

#include "srvnet_i.h"

static __u32 srvnet_strlen(const char  *pstr)
{
	__u32  len;

    len = 0;

    while( ( pstr != (char *)0) && (*pstr != '\r') )
    {
        len++;
        pstr++;
    }

    return (len);
}

static int srvnet_strIntToInt(const char* str, int len)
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

__u32 srvnet_getWebCalibTimes(void)
{
	__u32 ret = 0;
	char* content = NULL;
	int content_len;
	char* url;

	url = esMEMS_Malloc(0, 1024);
	if( url == NULL )
	{
		SRVNET_ERR_DEBUG("srvnet_getWebCalibTimes malloc fail\n");
		return NULL;
	}
	eLIBs_strcpy(url, "http://www.nybgjd.com/erge/api/gettime");
	content = cacti_get_html_text(url, (__s32*)(&url[1000]));
	content_len = *((__s32*)(&url[1000]));
	esMEMS_Mfree(0, url);

	if( content != NULL )
	{
		ret = srvnet_strIntToInt(content, content_len);
		cacti_free_html_text(content);
	}

	return ret;
}

__u8 srvnet_isWebDownUrl(char* url)
{
	char *file = NULL;

	file = eLIBs_strchrlast(url, '/');

	if( eLIBs_strchr(file, '.') == NULL )
		return 0;
	else
		return 1;
}

//注意使用esMEMS_Mfree释放返回值
char* srvnet_getWebLocationURL(char* url)
{
	int content_len;
	char* presponse = NULL, *temp_s = NULL, *ret_url = NULL;
	char* url_t;

	url_t = esMEMS_Malloc(0, 1024);
	if( url_t == NULL )
	{
		SRVNET_ERR_DEBUG("srvnet_getWebLocationURL malloc fail\n");
		return NULL;
	}
	eLIBs_strcpy(url_t, url);
	presponse = cacti_get_url_response(url_t);
	esMEMS_Mfree(0, url_t);

	temp_s = eLIBs_strstr(presponse, "Location: ");
	if( temp_s != NULL )
	{
		content_len = srvnet_strlen(temp_s+10);
		ret_url = calloc(1, content_len+1);
		eLIBs_memcpy(ret_url, temp_s+10, content_len);
	}
	cacti_free_url_response(presponse);

	return ret_url;
}

//注意使用esMEMS_Mfree释放返回值
char* srvnet_getWebMediaMainTables(char* sign, __s32* pcontent_len)
{
	char* ret;
	char* url;

	url = esMEMS_Malloc(0, 1024);
	if( url == NULL )
	{
		SRVNET_ERR_DEBUG("srvnet_getWebMediaMainTables malloc fail\n");
		return NULL;
	}

	eLIBs_sprintf(url, "http://www.nybgjd.com/erge/api/getCata?header={\"sign\":\"%s\",\"client\":1}&body={}",
			sign);

	ret = cacti_get_html_text(url, (__s32*)(&url[1000]));
	*pcontent_len = *((__s32*)(&url[1000]));

	esMEMS_Mfree(0, url);
	return ret;
}

//注意使用esMEMS_Mfree释放返回值
char* srvnet_getWebMediaCataTables(char* sign, __s32 id, __s32* pcontent_len)
{
	char* ret;
	char* url;

	url = esMEMS_Malloc(0, 1024);
	if( url == NULL )
	{
		SRVNET_ERR_DEBUG("srvnet_getWebMediaCataTables malloc fail\n");
		return NULL;
	}

	eLIBs_sprintf(url, "http://www.nybgjd.com/erge/api/getCata?header={\"sign\":\"%s\",\"client\":1}&body={\"id\":%d}",
			sign, id);

	ret = cacti_get_html_text(url, (__s32*)(&url[1000]));
	*pcontent_len = *((__s32*)(&url[1000]));

	esMEMS_Mfree(0, url);
	return ret;
}

//注意使用esMEMS_Mfree释放返回值
char* srvnet_getWebMediaResTables(char* sign, __s32 id, __s32 pageindex, __s32* pcontent_len)
{
	char* ret;
	char* url;

	url = esMEMS_Malloc(0, 1024);
	if( url == NULL )
	{
		SRVNET_ERR_DEBUG("srvnet_getWebMediaResTables malloc fail\n");
		return NULL;
	}

	if( id != -1 && pageindex == -1 )
	{
		eLIBs_sprintf(url, "http://www.nybgjd.com/erge/api/getresList?header={\"sign\":\"%s\",\"client\":1}&body={\"id\":%d}",
				sign, id);
	}
	else if( id != -1 && pageindex != -1 )
	{
		eLIBs_sprintf(url, "http://www.nybgjd.com/erge/api/getresList?header={\"sign\":\"%s\",\"client\":1}&body={\"id\":%d,\"pageindex\":%d}",
				sign, id, pageindex);
	}
	else
	{
		SRVNET_ERR_DEBUG("MediaRes:id=%d, pageindex=%d is err!\n", id, pageindex);
		esMEMS_Mfree(0, url);
		return NULL;
	}

	ret = cacti_get_html_text(url, (__s32*)(&url[1000]));
	*pcontent_len = *((__s32*)(&url[1000]));

	esMEMS_Mfree(0, url);
	return ret;
}

//注意使用esMEMS_Mfree释放返回值
char* srvnet_getWebMediaFilesTables(char* sign, __s32 id, __s32 pageindex, __s32* pcontent_len)
{
	char* ret;
	char* url;

	url = esMEMS_Malloc(0, 1024);
	if( url == NULL )
	{
		SRVNET_ERR_DEBUG("srvnet_getWebMediaFilesTables malloc fail\n");
		return NULL;
	}

	if( id != -1 && pageindex == -1 )
	{
		eLIBs_sprintf(url, "http://www.nybgjd.com/erge/api/getPlayList?header={\"sign\":\"%s\",\"client\":1}&body={\"id\":%d}",
				sign, id);
	}
	else if( id != -1 && pageindex != -1 )
	{
		eLIBs_sprintf(url, "http://www.nybgjd.com/erge/api/getPlayList?header={\"sign\":\"%s\",\"client\":1}&body={\"id\":%d,\"pageindex\":%d}",
				sign, id, pageindex);
	}
	else
	{
		SRVNET_ERR_DEBUG("MediaFiles:id=%d, pageindex=%d is err!\n", id, pageindex);
		esMEMS_Mfree(0, url);
		return NULL;
	}

	ret = cacti_get_html_text(url, (__s32*)(&url[1000]));
	*pcontent_len = *((__s32*)(&url[1000]));

	esMEMS_Mfree(0, url);
	return ret;
}

//注意使用esMEMS_Mfree释放返回值
__u8* srvnet_GetJPGBuf(char* url, int* pcontent_size)
{
	__u8* ret;
	char* url_t;

	url_t = esMEMS_Malloc(0, 1024);
	if( url_t == NULL )
	{
		SRVNET_ERR_DEBUG("srvnet_GetJPGBuf malloc fail\n");
		return NULL;
	}
	eLIBs_strcpy(url_t, url);

	ret = (__u8*)cacti_get_octet_stream(url_t, (__s32*)(&url_t[1000]));
	*pcontent_size = *((__s32*)(&url_t[1000]));

	esMEMS_Mfree(0, url_t);
	return ret;
}

static __s32 srvnet_GetXMLKeyContent( char* xml, char* key, char* keyContent )
{
	char key_t[64];
	char* key_t_s = NULL;
	char* key_t_e = NULL;

	eLIBs_sprintf(key_t, "<%s", key);

	key_t_s = eLIBs_strstr(xml, key_t);
	if( key_t_s == NULL )
		return -1;

	key_t_s = eLIBs_strstr(key_t_s, ">");
	key_t_e = eLIBs_strstr(key_t_s, "<");

	key_t_s += 1;
	while( (key_t_s != key_t_e) && ((*key_t_s) != '\0') )
	{
		(*keyContent) = (*key_t_s);
		keyContent++;
		key_t_s++;
	}

	return 0;
}

/*
 * WIFI_mac:	即mac地址，小写无冒号
 * brand:		厂商名(品牌名)， 不可以同名
 * device:		型号名， 同一品牌下面的不可以同名
 * cur_version: 机器当前的固件版本号，必须为 xx.xx.xx的数据形式。
 * upmode:		默认会是‘ota'即差分包升级，如果是全包升级则其值必须为 'all'
  */
//注意使用esMEMS_Mfree释放返回值
firmware_xml* srvnet_GetFirmwareInfo( void )
{
	int ret;
	__u8 mac_addr[6];
	char WIFI_mac[13] = {0};
	char brand[128]={0};
	char device[128]={0};
	char cur_version[128]={0};

	char* url;
	char* xml = NULL;
	char* post_str;
	firmware_xml* xml_struct;

	ES_FILE* wlan_f;

	wlan_f = eLIBs_fopen("b:\\RTL8188EU\\WLAN_1", "r+");
	if( wlan_f == NULL )
	{
		SRVNET_ERR_DEBUG("open WLAN_1 fail!\n");
		return NULL;
	}
	ret = eLIBs_fioctrl(wlan_f, USBH_WLAN_GET_MAC, 0, (void*)mac_addr);
	if( ret )
	{
		SRVNET_ERR_DEBUG("GET_MAC fail!\n");
		eLIBs_fclose(wlan_f);
		return NULL;
	}
	eLIBs_fclose(wlan_f);


	eLIBs_sprintf(WIFI_mac, "%02x:%02x:%02x:%02x:%02x:%02x", mac_addr[0], mac_addr[1], mac_addr[2], mac_addr[3], mac_addr[4], mac_addr[5]);
    ret = esCFG_GetKeyValue("upgrade_info", "version", (int*)cur_version, 128/sizeof(int));
    if( ret )
    {
    	SRVNET_ERR_DEBUG("get upgrade_info version fail\n");
		return NULL;
    }
    ret = esCFG_GetKeyValue("upgrade_info", "brand", (int*)brand, 128/sizeof(int));
    if( ret )
    {
    	SRVNET_ERR_DEBUG("get upgrade_info brand fail\n");
		return NULL;
    }
    ret = esCFG_GetKeyValue("upgrade_info", "device", (int*)device, 128/sizeof(int));
    if( ret )
    {
    	SRVNET_ERR_DEBUG("get upgrade_info device fail\n");
		return NULL;
    }
    __log("[upgrade_info]\ncur_version:%s\nWIFI_MAC:%s\nbrand:%s\ndevice:%s\n", cur_version, WIFI_mac, brand, device);




	url = esMEMS_Malloc(0, 256);
	if( url == NULL )
	{
		SRVNET_ERR_DEBUG("srvnet_GetFirmwareInfo url malloc fail\n");
		return NULL;
	}
	eLIBs_strcpy(url, "http://www.nybgjd.com/update/api2/handler");

	post_str = esMEMS_Malloc(0, 256);
	if( post_str == NULL )
	{
		SRVNET_ERR_DEBUG("srvnet_GetFirmwareInfo post_str malloc fail\n");
		esMEMS_Mfree(0, url);
		return NULL;
	}
	eLIBs_sprintf( post_str,"mac=%s&brand=%s&device=%s&firmware=%s&upmode=all", WIFI_mac, brand, device, cur_version );

	xml = cacti_post_html_text(url, post_str, (__s32*)(&url[248]));
	esMEMS_Mfree(0, url);
	esMEMS_Mfree(0, post_str);
	if( xml == NULL )
	{
		SRVNET_ERR_DEBUG("GET IMG XML FAIL!\n");
		return NULL;
	}

	xml_struct = malloc(sizeof(firmware_xml));
	if( xml_struct == NULL )
	{
		SRVNET_ERR_DEBUG("malloc xml_struct FAIL!\n");
		return NULL;
	}
	eLIBs_memset(xml_struct, 0, sizeof(firmware_xml));

	srvnet_GetXMLKeyContent( xml, "status", xml_struct->status );
	srvnet_GetXMLKeyContent( xml, "md5", xml_struct->md5 );
	srvnet_GetXMLKeyContent( xml, "url", xml_struct->url );
	srvnet_GetXMLKeyContent( xml, "description", xml_struct->description );

	cacti_free_post_html_text(xml);
	return xml_struct;
}

__s32 srvnet_GetCurSoftwera_Note( char* curNote )
{
    return esCFG_GetKeyValue("upgrade_info", "note", (int*)curNote, 128/sizeof(int));
}

__s32 srvnet_GetCurSoftwera_Version( char* curVersion )
{
    return esCFG_GetKeyValue("upgrade_info", "version", (int*)curVersion, 128/sizeof(int));
}

__s32 srvnet_GetCurSoftwera_Brand( char* curBrand )
{
    return esCFG_GetKeyValue("upgrade_info", "brand", (int*)curBrand, 128/sizeof(int));
}

__s32 srvnet_GetCurSoftwera_Device( char* curDevice )
{
    return esCFG_GetKeyValue("upgrade_info", "device", (int*)curDevice, 128/sizeof(int));
}

//注意使用esMEMS_Mfree释放返回值
__u8* srvnet_GetOctetBuf(char* url, int* pcontent_size)
{
	__u8* ret;
	char* url_t;

	url_t = esMEMS_Malloc(0, 1024);
	if( url_t == NULL )
	{
		SRVNET_ERR_DEBUG("srvnet_GetOctetBuf malloc fail\n");
		return NULL;
	}
	eLIBs_strcpy(url_t, url);

	ret = (__u8*)cacti_get_octet_stream(url_t, (__s32*)(&url_t[1000]));
	*pcontent_size = *((__s32*)(&url_t[1000]));

	esMEMS_Mfree(0, url_t);
	return ret;
}



