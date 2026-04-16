/*
*********************************************************************************************************
*                                                    MELIS
*                                    the Easy Portable/Player Develop Kits
*                                            net test Module
*
*                                    (c) Copyright 2011-2015, China
*                                             All Rights Reserved
*
* File    : vod.c
* By      : Kingvan
* Version : v1.0
* Date    :2015-6-8
*********************************************************************************************************
*/
#include "vod_i.h"

static int VOD_strIntToInt(const char* str)
{
	int nResult = 0;
	while( (*str!='\0') )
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

//注意通过esMEMS_Mfree()释放返回指针
//categort == NULL 得到底层目录
//注意:categort->hasseq == 0的时候,不能调用这个函数,应该调用VOD_openSecondLevelList()
VOD_FirstLevel_t* VOD_openFirstLevelList( VOD_categort_t* categort )
{
	char* sign;
	char  *content;
	__s32 content_len, i;
	__u32 net_second;
	VOD_FirstLevel_t* ret_list = NULL;
	struct json_object *new_obj, *body_obj, *catas_obj;
	tp_ad("...VOD_openFirstLevelList\n");
	if( categort == NULL )
	{
		net_second = srvnet_getWebCalibTimes();
		calibration_time(net_second);
		sign = (char*)quickEncry();
		content = srvnet_getWebMediaMainTables(sign, &content_len);
	}
	else
	{
		if( categort->hasseq == 1 )
		{
			if( categort->valid == 1 )
			{
				net_second = srvnet_getWebCalibTimes();
				tp_ad("...net_second:0x%x\n",net_second);
				calibration_time(net_second);
				sign = (char*)quickEncry();
				tp_ad("...sign:%s\n",sign);
				content = srvnet_getWebMediaCataTables( sign, categort->id, &content_len);
				tp_ad("...content:%s\n",content);
			}
			else
			{
				__log("err: categort->valid == 0\n");
				return NULL;
			}
		}
		else
		{
			__log("categort->hasseq == 0, call VOD_openSecondLevelList()\n");
			return NULL;
		}
	}
	esMEMS_Mfree(0, sign);
	sign=NULL;

	if( content == NULL )
	{
		__log("VOD_openFirstLevelList: get http json err!\n");
		return NULL;
	}

	new_obj = json_tokener_parse(content);
	esMEMS_Mfree(0, content);
	if( new_obj == NULL )
	{
		__log("FirstLevel json err!\n");
		return NULL;
	}
	body_obj = json_object_object_get(new_obj, "body");
	if( body_obj == NULL )
	{
		__log("FirstLevel json body err!\n");
		json_object_put(new_obj);
		return NULL;
	}
	catas_obj = json_object_object_get(body_obj, "catas");
	if( catas_obj == NULL )
	{
		__log("FirstLevel json catas err!\n");
		json_object_put(new_obj);
		return NULL;
	}

	ret_list = esMEMS_Malloc(0,sizeof(VOD_FirstLevel_t));
	if( ret_list == NULL )
	{
		__log("FirstLevel esMEMS_Malloc fail\n");
		json_object_put(new_obj);
		return NULL;
	}
	ret_list->categort_num = json_object_array_length(catas_obj);
	ret_list->categort = esMEMS_Balloc(ret_list->categort_num*sizeof(VOD_categort_t));
	if( ret_list->categort == NULL )
	{
		__log("FirstLevel esMEMS_Malloc 1 fail\n");
		esMEMS_Mfree(0, ret_list);
		json_object_put(new_obj);
		return NULL;
	}

	for(i=0; i < ret_list->categort_num; i++)
	{
		struct json_object *obj = json_object_array_get_idx(catas_obj, i);
		{
			json_object_object_foreach(obj, key, val)
				{
					if( eLIBs_strcmp("id", key) == 0 )
					{
						ret_list->categort[i].id = VOD_strIntToInt(json_object_get_string(val));
					}
					else if( eLIBs_strcmp("name", key) == 0 )
					{
						eLIBs_strcpy(ret_list->categort[i].name, json_object_get_string(val));
					}
					else if( eLIBs_strcmp("type", key) == 0 )
					{
						ret_list->categort[i].type = json_object_get_string(val)[0];
					}
					else if( eLIBs_strcmp("hasseq", key) == 0 )
					{
						ret_list->categort[i].hasseq = VOD_strIntToInt(json_object_get_string(val));
					}
					else if( eLIBs_strcmp("cnt", key) == 0 )
					{
						ret_list->categort[i].cnt = VOD_strIntToInt(json_object_get_string(val));
					}
					else
					{
						__log("%s: %s\n", key, /*json_object_get_string(val)*/json_object_to_json_string(val));
					}
				}
		}
		if( ret_list->categort[i].hasseq == 0 && ret_list->categort[i].cnt == 0 )
			ret_list->categort[i].valid = 0;
		else if( ret_list->categort[i].hasseq == 1 && ret_list->categort[i].cnt != 0 )
			ret_list->categort[i].valid = 0;
		else
			ret_list->categort[i].valid = 1;
	}
	json_object_put(new_obj);

	return ret_list;
}
__s32 VOD_closeFirstLevelList( VOD_FirstLevel_t* firstLevel )
{
	if( NULL != firstLevel )
	{
		if( NULL != firstLevel->categort )
		{
			esMEMS_Bfree(firstLevel->categort,firstLevel->categort_num*sizeof(VOD_categort_t));
		}
		esMEMS_Mfree(0, firstLevel);
	}
	return 0;
}

//注意通过esMEMS_Mfree()释放返回指针
//categort != NULL && categort->hasseq == 0, categort_pageindex = 1有15个结果,依此类推!
//resList!= NULL, resList->hasseq == 0的时候,不能调用这个函数,应该调用VOD_openThirdLevelList()
VOD_SecondLevel_t* VOD_openSecondLevelList( VOD_categort_t* categort, __s32 categort_pageindex, VOD_resList_t*  resList )
{
	char* sign;
	char  *content;
	__s32 content_len, i;
	__u32 net_second;
	VOD_SecondLevel_t* ret_list = NULL;
	struct json_object *new_obj, *body_obj, *catas_obj;
    
	if( categort != NULL && resList != NULL )
	{
		__log("err: categort != NULL && resList != NULL\n");
		return NULL;
	}
	else if( categort == NULL && resList == NULL )
	{
		__log("err: categort == NULL && resList == NULL\n");
		return NULL;
	}

	if( categort == NULL )
	{
		if( resList != NULL && resList->hasseq == 1 )
		{
			net_second = srvnet_getWebCalibTimes();
			calibration_time(net_second);
			sign = (char*)quickEncry();
			content = srvnet_getWebMediaResTables( sign, resList->id, -1, &content_len);
		}
		else
		{
			if( resList != NULL && resList->hasseq == 0 )
				__log("resList->hasseq == 0, call VOD_openThirdLevelList()\n");
			return NULL;
		}
	}
	else
	{
		if( categort->hasseq == 0 )
		{
			net_second = srvnet_getWebCalibTimes();
			calibration_time(net_second);
			sign = (char*)quickEncry();
			content = srvnet_getWebMediaResTables( sign, categort->id, categort_pageindex, &content_len);
		}
		else
		{
			__log("categort->hasseq == 1, call VOD_openFirstLevelList()\n");
			return NULL;
		}
	}
	esMEMS_Mfree(0, sign);
	sign=NULL;

	if( content == NULL )
	{
		__log("VOD_openSecondLevelList: get http json err!\n");
		return NULL;
	}

	new_obj = json_tokener_parse(content);
	esMEMS_Mfree(0, content);
	if( new_obj == NULL )
	{
		__log("SecondLevel json err!\n");
		return NULL;
	}
	body_obj = json_object_object_get(new_obj, "body");
	if( body_obj == NULL )
	{
		__log("SecondLevel json body err!\n");
		json_object_put(new_obj);
		return NULL;
	}
	catas_obj = json_object_object_get(body_obj, "resList");
	if( catas_obj == NULL )
	{
		__log("SecondLevel json resList err!\n");
		json_object_put(new_obj);
		return NULL;
	}

	ret_list = esMEMS_Malloc(0, sizeof(VOD_SecondLevel_t));
	if( ret_list == NULL )
	{
		__log("SecondLevel esMEMS_Malloc fail\n");
		json_object_put(new_obj);
		return NULL;
	}
	ret_list->resList_num = json_object_array_length(catas_obj);
	ret_list->resList = esMEMS_Balloc(ret_list->resList_num*sizeof(VOD_resList_t));
	if( ret_list->resList == NULL )
	{
		__log("SecondLevel esMEMS_Malloc 1 fail\n");
		esMEMS_Mfree(0, ret_list);
		json_object_put(new_obj);
		return NULL;
	}

	for(i=0; i < ret_list->resList_num; i++)
	{
		struct json_object *obj = json_object_array_get_idx(catas_obj, i);
		{
			json_object_object_foreach(obj, key, val)
				{
					if( eLIBs_strcmp("id", key) == 0 )
					{
						ret_list->resList[i].id = VOD_strIntToInt(json_object_get_string(val));
					}
					else if( eLIBs_strcmp("name", key) == 0 )
					{
						eLIBs_strcpy(ret_list->resList[i].name, json_object_get_string(val));
					}
					else if( eLIBs_strcmp("pic", key) == 0 )
					{
						eLIBs_strcpy(ret_list->resList[i].pic, json_object_get_string(val) );
					}
					else if( eLIBs_strcmp("hasseq", key) == 0 )
					{
						ret_list->resList[i].hasseq = VOD_strIntToInt(json_object_get_string(val));
					}
					else
					{
						__log("%s: %s\n", key, /*json_object_get_string(val)*/json_object_to_json_string(val));
					}
				}

		}
	}

	json_object_put(new_obj);
	return ret_list;
}
__s32 VOD_closeSecondLevelList( VOD_SecondLevel_t* secondLevel )
{
	if( NULL != secondLevel )
	{
		if( NULL != secondLevel->resList )
		{
			esMEMS_Bfree(secondLevel->resList,secondLevel->resList_num*sizeof(VOD_resList_t));
		}
		esMEMS_Mfree(0, secondLevel);
	}
	return 0;
}

//注意通过esMEMS_Mfree()释放返回指针
//resList!= NULL, resList->hasseq == 0的时候,得到文件URL
VOD_ThirdLevel_t* VOD_openThirdLevelList( VOD_resList_t*  resList )
{
	char* sign;
	char  *content;
	__s32 content_len, i;
	__u32 net_second;
	VOD_ThirdLevel_t* ret_list = NULL;
	struct json_object *new_obj, *body_obj, *catas_obj;

	if( resList != NULL && resList->hasseq == 0 )
	{
		net_second = srvnet_getWebCalibTimes();
		calibration_time(net_second);
		sign = (char*)quickEncry();
		content = srvnet_getWebMediaFilesTables( sign, resList->id, -1, &content_len);
	}
	else
	{
		if( resList != NULL && resList->hasseq == 1 )
			__log("resList->hasseq == 1, call VOD_openSecondLevelList()\n");

		return NULL;
	}
	esMEMS_Mfree(0, sign);
	sign=NULL;

	if( content == NULL )
	{
		__log("VOD_openThirdLevelList: get http json err!\n");
		return NULL;
	}

	new_obj = json_tokener_parse(content);
	esMEMS_Mfree(0, content);
	if( new_obj == NULL )
	{
		__log("ThirdLevel json err!\n");
		return NULL;
	}
	body_obj = json_object_object_get(new_obj, "body");
	if( body_obj == NULL )
	{
		__log("ThirdLevel json body err!\n");
		json_object_put(new_obj);
		return NULL;
	}
	catas_obj = json_object_object_get(body_obj, "pList");
	if( catas_obj == NULL )
	{
		__log("ThirdLevel json pList err!\n");
		json_object_put(new_obj);
		return NULL;
	}

	ret_list = esMEMS_Malloc(0, sizeof(VOD_ThirdLevel_t));
	if( ret_list == NULL )
	{
		__log("ThirdLevel esMEMS_Malloc fail\n");
		json_object_put(new_obj);
		return NULL;
	}
	ret_list->playList_num = json_object_array_length(catas_obj);
	ret_list->playList = esMEMS_Balloc(ret_list->playList_num*sizeof(VOD_playList_t));
	if( ret_list->playList == NULL )
	{
		__log("ThirdLevel esMEMS_Malloc 1 fail\n");
		esMEMS_Mfree(0, ret_list);
		json_object_put(new_obj);
		return NULL;
	}

	for(i=0; i < ret_list->playList_num; i++)
	{
		struct json_object *obj = json_object_array_get_idx(catas_obj, i);
		{
			json_object_object_foreach(obj, key, val)
				{
					if( eLIBs_strcmp("id", key) == 0 )
					{
						ret_list->playList[i].id = VOD_strIntToInt(json_object_get_string(val));
					}
					else if( eLIBs_strcmp("name", key) == 0 )
					{
						eLIBs_strcpy(ret_list->playList[i].name, json_object_get_string(val));
					}
					else if( eLIBs_strcmp("filesize", key) == 0 )
					{
						ret_list->playList[i].filesize = VOD_strIntToInt(json_object_get_string(val));
					}
					else if( eLIBs_strcmp("downurl", key) == 0 )
					{
						eLIBs_strcpy(ret_list->playList[i].downurl, json_object_get_string(val) );
						if( !srvnet_isWebDownUrl(ret_list->playList[i].downurl) )
						{
							char *durl = NULL;
							durl = srvnet_getWebLocationURL(ret_list->playList[i].downurl);
							eLIBs_strcpy(ret_list->playList[i].downurl, durl );
							esMEMS_Mfree(0, durl);
						}
					}
					else if( eLIBs_strcmp("pic", key) == 0 )
					{
						eLIBs_strcpy(ret_list->playList[i].pic, json_object_get_string(val) );
					}
					else if( eLIBs_strcmp("artist", key) == 0 )
					{
						eLIBs_strcpy(ret_list->playList[i].artist, json_object_get_string(val) );
					}
					else if( eLIBs_strcmp("palycnt", key) == 0 )
					{
						ret_list->playList[i].palycnt = VOD_strIntToInt(json_object_get_string(val));
					}
					else
					{
						__log("%s: %s\n", key, /*json_object_get_string(val)*/json_object_to_json_string(val));
					}
				}

		}
	}

	json_object_put(new_obj);
	return ret_list;
}
__s32 VOD_closeThirdLevelList( VOD_ThirdLevel_t* thirdLevel )
{
	if( NULL != thirdLevel )
	{
		if( NULL != thirdLevel->playList )
		{
			esMEMS_Bfree(thirdLevel->playList,thirdLevel->playList_num*sizeof(VOD_playList_t));
		}
		esMEMS_Mfree(0, thirdLevel);
	}
	return 0;
}

//注意通过esMEMS_Mfree()释放返回指针
char* VOD_getPlayUrl( char* url )
{
	char *ret_url = NULL;
	if( srvnet_isWebDownUrl(url) )
	{
		return srvnet_getWebLocationURL(url);
	}
	else
	{
		ret_url = esMEMS_Malloc(0, eLIBs_strlen(url)+1);
		eLIBs_strcpy(ret_url, url);
		return ret_url;
	}
}


