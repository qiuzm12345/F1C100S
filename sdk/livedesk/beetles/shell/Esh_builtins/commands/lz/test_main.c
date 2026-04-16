#include "epdk.h"

//#define RAMDOM_TEST

static void shell_print_log_str(char* str)
{
	char p_str[129] = {0};
	int len = 0;
	int offset = 0;

	len = eLIBs_strlen(str);

	while(len>offset)
	{
		eLIBs_strncpy(p_str, str+offset, 128);
		offset += 128;
		__log("%s",p_str);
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

static int cacti_getinputInt(void)
{
	int i;
	char input_c, input_str[20];

	i = 0;
	while( 1 )
	{
		input_c = __getc();
		if( input_c == '\r' || input_c == '\n' )
			break;

		input_str[i++] = input_c;
	}
	input_str[i] = '\0';

	return cacti_strIntToInt(input_str,20);
}

static char* cacti_getinputstring(char* str)
{
	int i;
	char input_c;

	i = 0;
	while( 1 )
	{
		input_c = __getc();
		if( input_c == '\r' || input_c == '\n' )
			break;

		str[i++] = input_c;
	}
	str[i] = '\0';

	return str;
}

#if 0
char* lz_main(char* playurl)
{
	__u8	mid_mod_lzi;
	__mp	*mod_lzi;

	char *dest = NULL;
	char sn[64] = {0};
	char check[64] = {0};
	char mvid[32] = {0};
	char covsn[32];
	char company[32];

	__s32 topgroupid = 0, grouptypeid = 0, seriesid = 0, start = 1, i = 0;
	lzinterface_topgroup_attr* topgroup = NULL;
	lzinterface_grouptype_attr* grouptype = NULL;
	lzinterface_seriesinfo_attr* seriesinfo = NULL;
	lzinterface_movelist_attr* movelist = NULL;
	lzinterface_moveplay_attr* moveplay =NULL;

do
{
	__log("%d,%d,%d,%s\n", tg_temp, gt_temp, si_temp, mv_temp);

	if( playurl == NULL )
	{
		__log("playurl == NULL\n");
		return NULL;
	}

	playurl[0] = '\0';

	//加载模块
	mid_mod_lzi = esMODS_MInstall("d:\\mod\\lzinterface.mod", 0);
	if(!mid_mod_lzi)
	{
		__log("lzinterface.mod install fail!\n");
	}
	else
	{
		//开启模块
		mod_lzi = esMODS_MOpen(mid_mod_lzi, 0);
		if(mod_lzi == 0)
		{
			__log("lzinterface.mod start fail!\n");
		}
	}

	lzi_key_setting(LZ_KEY_COVSN, LZ_KEY_COMPANY);

	//开启服务器
	if( -1 == lzi_startup(sn, check) )
	{
		__log("lzi_startup fail\n");
		goto lz_main_fail;
	}

	//登录服务器
	if( -1 == lzi_login(sn) )
	{
		__log("lzi_login fail\n");
		goto lz_main_fail1;
	}


	//获得一级目录
	topgroup = lzi_get_topgroup();
	for(i = 0; i < topgroup->topgroup_num; i++)
	{
		__log("%d:%s\n", topgroup->topgroup_unit[i].id, topgroup->topgroup_unit[i].name);
	}
#ifdef RAMDOM_TEST
	i = 2;//eLIBs_ramdom(topgroup->topgroup_num);
	topgroupid = topgroup->topgroup_unit[i].id;
#endif
	lzi_free_topgroup(topgroup);
	__log("\n");


	//获得二级目录, 广场舞没有二级目录
#ifndef RAMDOM_TEST
	__log("please input topgroupid:");
	topgroupid = cacti_getinputInt();
#endif
	__log("%d\n", topgroupid);
	if( topgroupid != 1 )
	{
		grouptype = lzi_get_grouptype(topgroupid);
		if( grouptype != NULL )
		{
			__log("#### topgroupid = %d   grouptype_num = %d #########\n", grouptype->topgroupid, grouptype->grouptype_num);
			for(i = 0; i < grouptype->grouptype_num; i++)
			{
				__log("%d:%s\n", grouptype->grouptype_unit[i].groupid, grouptype->grouptype_unit[i].name);
			}
			#ifdef RAMDOM_TEST
				i = 0;//eLIBs_ramdom(grouptype->grouptype_num);
				grouptypeid = grouptype->grouptype_unit[i].groupid;
			#endif
			lzi_free_grouptype(grouptype);
			__log("\n");
		}
		else
		{
			__log("lzi_get_grouptype fail\n");
			goto lz_main_fail1;
		}
	}
	else
	{
		grouptypeid = -1;
	}


#ifndef RAMDOM_TEST
	//获得专辑列表
	if( grouptypeid != -1 )
	{
		__log("please input grouptypeid:");
		grouptypeid = cacti_getinputInt();
	}
#endif
	__log("%d\n", grouptypeid);
	if( !(4 == topgroupid && 8192 == grouptypeid) )
	{

		start = 1;
		seriesinfo = lzi_get_seriesinfo(topgroupid, grouptypeid, start);
		if( seriesinfo != NULL )
		{
			__log("#### topgroupid = %d   grouptypeid = %d (%d,%d,%d)#########\n", seriesinfo->topgroupid, seriesinfo->grouptypeid,
			seriesinfo->seriesinfo_num, seriesinfo->seriesinfo_size, seriesinfo->seriesinfo_page_size);
			for(i = 0; i < seriesinfo->seriesinfo_num; i++)
			{
				__log("%d:%s\n", seriesinfo->seriesinfo_unit[i].seriesid, seriesinfo->seriesinfo_unit[i].name);
			}
			#ifdef RAMDOM_TEST
				i = 0;//eLIBs_ramdom(seriesinfo->seriesinfo_num);
				seriesid = seriesinfo->seriesinfo_unit[i].seriesid;
			#endif
			lzi_free_seriesinfo(seriesinfo);
			__log("\n");
		}
		else
		{
			__log("lzi_get_seriesinfo fail\n");
			goto lz_main_fail1;
		}
	}
	else
	{
		seriesid = -1;
	}


#ifndef RAMDOM_TEST
	//获得专辑里面的影片列表
	if( seriesid != -1 )
	{
		__log("please input seriesid:");
		seriesid = cacti_getinputInt();
	}
#endif
	__log("%d\n", seriesid);
	start = 1;
	movelist = lzi_get_movelist(topgroupid, grouptypeid, seriesid, start);
	if( movelist != NULL )
	{
		__log("#### topgroupid = %d   grouptypeid = %d  seriesid = %d (%d,%d,%d)#########\n", movelist->topgroupid, movelist->grouptypeid,
		movelist->seriesid, movelist->movelist_num, movelist->movelist_size, movelist->movelist_page_size);
		for(i = 0; i < movelist->movelist_num; i++)
		{
			__log("%s:%s\n", movelist->movelist_unit[i].mvid, movelist->movelist_unit[i].mvname);
		}
		#ifdef RAMDOM_TEST
			i = 0;//eLIBs_ramdom(movelist->movelist_num);
			eLIBs_strcpy( mvid, movelist->movelist_unit[i].mvid );
		#endif
		lzi_free_movelist(movelist);
		__log("\n");
	}
	else
	{
		__log("lzi_get_movelist fail\n");
		goto lz_main_fail1;
	}


#ifndef RAMDOM_TEST
	//获得影片URL地址
	__log("please input mvid:");
	cacti_getinputstring(mvid);
#endif
	__log("%s\n", mvid);
	moveplay = lzi_get_moveplay(mvid);
	if( moveplay != NULL )
	{
		dest = moveplay->moveplay_unit[0].url;
		if( eLIBs_strlen(dest) != 0 )//有可能获得空链接
		{
			__log("URL:");
			{
				int i = 0;
				int len = eLIBs_strlen((const char*)dest);

				for( i = 0; i < len; i++ )
				{
					__log("%c", dest[i]);
				}
				__log("\n");

			}
			eLIBs_strcpy(playurl, dest);
		}
		else
		{
			__log("lzi_get_moveplay: url len == 0\n");
		}
		lzi_free_moveplay(moveplay);
	}
	else
	{
		__log("lzi_get_moveplay fail\n");
	}

lz_main_fail1:
    //关闭服务器
	lzi_lzstop();
lz_main_fail:
	//关闭模块
	if( mod_lzi )
	{
		esMODS_MClose(mod_lzi);
		mod_lzi = NULL;
	}
	//卸载模块
	if( mid_mod_lzi )
	{
		esMODS_MUninstall(mid_mod_lzi);
		mid_mod_lzi = 0;
	}

	tg_temp = topgroupid;
	gt_temp = grouptypeid;
    si_temp = seriesid;
    eLIBs_strcpy(mv_temp, mvid);

}while(eLIBs_strlen(playurl) == 0);

	return playurl;
}
#else

char* lz_main(char* playurl)
{
	__u8	mid_mod_lzi;
	__mp	*mod_lzi = NULL;

	char sn[64] = {0};
	char check[64] = {0};

	char topgroupid_xk[16] = {0};
	__s32 grouptypeid_xk = 0, is_series_xk = 0, i = 0;
	char seriesid_xk[32] = {0};
	char mlistid_xk[32] = {0};
	char playlistid_xk[32] = {0};
	char playlistindex_xk[32] = {0};
	xkinterface_topgroup_attr* topgroup_xk;
	xkinterface_grouptype_attr* grouptype_xk;
	xkinterface_seriesinfo_attr* seriesinfo_xk;
	xkinterface_mlist_attr* mlist_xk;
	xkinterface_playlist_attr* playlist_xk;
	xkinterface_playurl_attr* playurl_xk;

	if( playurl == NULL )
	{
		__log("playurl == NULL\n");
		return NULL;
	}

	playurl[0] = '\0';

	//加载模块
	mid_mod_lzi = esMODS_MInstall("d:\\mod\\lzinterface.mod", 0);
	if(!mid_mod_lzi)
	{
		__log("lzinterface.mod install fail!\n");
	}
	else
	{
		//开启模块
		mod_lzi = esMODS_MOpen(mid_mod_lzi, 0);
		if(mod_lzi == 0)
		{
			__log("lzinterface.mod start fail!\n");
		}
	}

	lzi_key_setting(LZ_KEY_COVSN, LZ_KEY_COMPANY);

	//开启服务器
	if( -1 == lzi_startup(sn, check) )
	{
		__log("lzi_startup fail\n");
		goto lz_main_fail;
	}

	//登录服务器
	if( -1 == lzi_login(sn) )
	{
		__log("lzi_login fail\n");
		goto lz_main_fail1;
	}


	__log("\n\n");

	//显示一级目录
	topgroup_xk = xki_get_topgroup();
	for(i = 0; i < topgroup_xk->topgroup_num; i++)
	{
		__log("%s:%s -> %d\n", topgroup_xk->topgroup_unit[i].topgroupid, topgroup_xk->topgroup_unit[i].name, topgroup_xk->topgroup_unit[i].next_type);
	}
	xki_free_topgroup(topgroup_xk);
	__log("\n\nwait input:");
	cacti_getinputstring(topgroupid_xk);
	__log("%s\n", topgroupid_xk);


	//显示二级目录
	grouptype_xk = xki_get_grouptype(topgroupid_xk);
	for(i = 0; i < grouptype_xk->grouptype_num; i++)
	{
		__log("%d:%s -> %d\n", grouptype_xk->grouptype_unit[i].type_id, grouptype_xk->grouptype_unit[i].type_name, grouptype_xk->grouptype_unit[i].next_type);
	}
	__log("\n\nwait input:");
	grouptypeid_xk = cacti_getinputInt();
	__log("%d\n", grouptypeid_xk);
	is_series_xk = 0;
	for(i = 0; i < grouptype_xk->grouptype_num; i++)
	{
		if( grouptype_xk->grouptype_unit[i].type_id == grouptypeid_xk && grouptype_xk->grouptype_unit[i].next_type == XK_SERIES )
			is_series_xk = 1;
	}
	xki_free_grouptype(grouptype_xk);


	//显示专辑目录
	if( is_series_xk == 1 )
	{
		seriesinfo_xk = xki_get_seriesinfo(topgroupid_xk, grouptypeid_xk);
		for(i = 0; i < seriesinfo_xk->seriesinfo_num; i++)
		{
			__log("%s:%s -> %d\n", seriesinfo_xk->seriesinfo_unit[i].seriesinfoid, seriesinfo_xk->seriesinfo_unit[i].series_name, seriesinfo_xk->seriesinfo_unit[i].next_type);
		}
		xki_free_seriesinfo(seriesinfo_xk);
		__log("\n\nwait input:");
		cacti_getinputstring(seriesid_xk);
		__log("%s\n", seriesid_xk);
	}


	//显示影片目录
	mlist_xk = xki_get_mlist(topgroupid_xk, grouptypeid_xk, seriesid_xk);
	for(i = 0; i < mlist_xk->mlist_num; i++)
	{
		__log("%s:%s -> %d\n", mlist_xk->mlist_unit[i].mlistid, mlist_xk->mlist_unit[i].mlist_name, mlist_xk->mlist_unit[i].next_type);
	}
	xki_free_mlist(mlist_xk);
	__log("\n\nwait input:");
	cacti_getinputstring(mlistid_xk);
	__log("%s\n", mlistid_xk);


	//显示影片集数
	playlist_xk = xki_get_playlist(topgroupid_xk, grouptypeid_xk, seriesid_xk, mlistid_xk);
	if( playlist_xk->info != NULL )
	{
		__log("mvname:%s\n", playlist_xk->info->mvname);		//名字
		__log("type:%s\n", playlist_xk->info->type);			//类型
		__log("times:%s\n", playlist_xk->info->times);			//片长 分钟
		__log("director:%s\n", playlist_xk->info->director);		//导演
		__log("language:%s\n", playlist_xk->info->language);		//语言
		__log("actor:%s\n", playlist_xk->info->actor);		//主演
		__log("mvarea:%s\n", playlist_xk->info->mvarea);		//区域
		__log("playtime:%s\n", playlist_xk->info->playtime);		//上映时间
		__log("thumburl:");		//缩略图url
		shell_print_log_str(playlist_xk->info->thumburl);
		__log("\n");
		__log("introduction:");//介绍
		shell_print_log_str(playlist_xk->info->introduction);
		__log("\n\n");
	}
	for(i = 0; i < playlist_xk->playlist_num; i++)
	{
		__log("%s:%s -> %d\n", playlist_xk->playlist_unit[i].playlistid, playlist_xk->playlist_unit[i].playlist_name, playlist_xk->playlist_unit[i].next_type);
	}
	__log("\n\nwait input:");
	cacti_getinputstring(playlistid_xk);
	__log("%s\n", playlistid_xk);
	for(i = 0; i < playlist_xk->playlist_num; i++)
	{
		if( 0 == eLIBs_strcmp(playlistid_xk, playlist_xk->playlist_unit[i].playlistid) )
		{
			eLIBs_strcpy(playlistindex_xk, playlist_xk->playlist_unit[i].playlistindex);
		}
	}
	xki_free_playlist(playlist_xk);


	//得到影片url
	playurl_xk = xki_get_playurl(topgroupid_xk, grouptypeid_xk, seriesid_xk, mlistid_xk, playlistid_xk, playlistindex_xk);
	if( playurl_xk == NULL )
	{
		__log("(%s,%d,%s,%s,%s)\n\n\n", topgroupid_xk, grouptypeid_xk, seriesid_xk, mlistid_xk, playlistid_xk, playlistindex_xk);
	}
	else
	{
		for(i = 0; i < playurl_xk->playurl_num; i++)
		{
			__log("(%s,%d,%s,%s,%s,%s)->", topgroupid_xk, grouptypeid_xk, seriesid_xk, mlistid_xk, playlistid_xk, playlistindex_xk);
			shell_print_log_str(playurl_xk->playurl_unit[i].url);
			eLIBs_strcpy(playurl, playurl_xk->playurl_unit[i].url);
			__log("\n\n\n");
		}
		xki_free_playurl(playurl_xk);
	}


lz_main_fail1:
    //关闭服务器
	lzi_lzstop();
lz_main_fail:
	//关闭模块
	if( mod_lzi )
	{
		esMODS_MClose(mod_lzi);
		mod_lzi = NULL;
	}
	//卸载模块
	if( mid_mod_lzi )
	{
		esMODS_MUninstall(mid_mod_lzi);
		mid_mod_lzi = 0;
	}


	return playurl;
}
#endif
