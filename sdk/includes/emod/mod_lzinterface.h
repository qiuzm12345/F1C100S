/*
*********************************************************************************************************
*											        eMOD
*						            the Easy Portable/Player Develop Kits
*									         mod_lzinterface sub-system
*
*						        	(c) Copyright 2014-2016, Kingvan.Tong, China
*											 All Rights Reserved
*
* File    : lzinterface_api_entry.h
* By      : Kingvan.Tong  <kingvan@allwinnertech.com>
* Version : V1.00
* time    : 2016-01-04
*********************************************************************************************************
*/
#ifndef __LZINTERFACE_API_ENTRY_H__
#define __LZINTERFACE_API_ENTRY_H__


#define LZ_KEY_COVSN	"C500_NET"
#define LZ_KEY_COMPANY	"AWINNER"

typedef enum LZIF_LEVEL_TYPE
{
	TOP,	//一级目录
	GROUP,	//二级目录
	SERIES,	//专辑
	MLIST,	//播放列表
	mPLAY	//播放地址
}LZIF_LEVEL_T;

//主目录, 一级
typedef struct lzinterface_topgroup_unit_tag
{
	char			name[16];//utf-8字符
	LZIF_LEVEL_T	next_type;//对应下级的类型,调用不同函数
	char			id;
}lzinterface_topgroup_unit;
typedef struct lzinterface_topgroup_tag
{
	__s32 						topgroup_num;		//一级目录数目
	lzinterface_topgroup_unit	*topgroup_unit;     //各级目录
}lzinterface_topgroup_attr;

//二级目录
typedef struct lzinterface_grouptype_unit_tag
{
	char			picture[1024];
    __s32			idx;
	char			name[128];//utf-8字符
	char			state[4];
	__s32			vsn;
    __s32			groupid;
	LZIF_LEVEL_T	next_type;//对应下级的类型,调用不同函数
}lzinterface_grouptype_unit;
typedef struct lzinterface_grouptype_tag
{
	__s32						topgroupid;			//上一级目录的ID
	__s32 						grouptype_num;		//一级目录数目
	lzinterface_grouptype_unit	*grouptype_unit;     //各级目录
}lzinterface_grouptype_attr;

//二级目录里面的专辑
typedef struct lzinterface_seriesinfo_unit_tag
{
	char			picture[1024];
    __s32			idx;
    __s32			seriesid;
	char			name[128];//utf-8字符
	char			state[4];
	__s32			vsn;
	char			info;
	LZIF_LEVEL_T	next_type;//对应下级的类型,调用不同函数
}lzinterface_seriesinfo_unit;
typedef struct lzinterface_seriesinfo_tag
{
	__s32						topgroupid;				//上上一级目录的ID
	__s32						grouptypeid;				//上一级目录的ID
	__s32 						seriesinfo_num;			//当前页的个数
	__s32 						seriesinfo_size;		//总数目, 如有N页, 每页119个, 总数目=N*119
	__s32 						seriesinfo_page_size;	//每页的格式, 119
	lzinterface_seriesinfo_unit	*seriesinfo_unit;   	//各级目录
}lzinterface_seriesinfo_attr;

//专辑里面的电影列表
typedef struct lzinterface_movelist_unit_tag
{
	char			picture[1024];
    __s32			idx;
    char 			bigpic[4];
    char			mvid[64];
	char			mvname[128];//utf-8字符
	char			state[4];
	char			language[24];
	__s32			vsn;
	char			info;
	LZIF_LEVEL_T	next_type;//对应下级的类型,调用不同函数
}lzinterface_movelist_unit;
typedef struct lzinterface_movelist_tag
{
	__s32						topgroupid;				//上上上一级目录的ID
	__s32						grouptypeid;				//上上一级目录的ID
	__s32						seriesid;				//上一级目录的ID
	__s32 						movelist_num;			//当前页的个数
	__s32 						movelist_size;		//总数目, 如有N页, 每页119个, 总数目=N*119
	__s32 						movelist_page_size;	//每页的格式, 119
	lzinterface_movelist_unit	*movelist_unit;   	//各级目录
}lzinterface_movelist_attr;

//获取播放地址（url，a解码）
typedef struct lzinterface_moveplay_unit_tag
{
	char			url[2048];
}lzinterface_moveplay_unit;
typedef struct lzinterface_moveplay_tag
{
	__s32 						moveplay_num;		//该电影有几个url
	lzinterface_moveplay_unit	*moveplay_unit;   	//各个URL内容
}lzinterface_moveplay_attr;


/********************************vvvvvvvvvvvvvvvvvvvvvvvvvvvvvv******************************/
typedef enum XKIF_LEVEL_TYPE
{
	XK_TOP,		//一级目录
	XK_GROUP,	//二级目录
	XK_SERIES,	//专辑
	XK_MLIST,	//播放列表
	XK_PLAYLIST,//集数
	XK_PLAYURL	//播放地址
}XKIF_LEVEL_T;

//主目录, 一级
typedef struct xkinterface_topgroup_unit_tag
{
	char			name[32];						//utf-8字符
	char			topgroupid[16];					//ID
	XKIF_LEVEL_T	next_type;						//对应下级的类型,调用不同函数
}xkinterface_topgroup_unit;
typedef struct xkinterface_topgroup_tag
{
	__s32 						topgroup_num;		//一级目录数目
	xkinterface_topgroup_unit	*topgroup_unit;     //各一级目录信息
}xkinterface_topgroup_attr;

//二级目录
typedef struct xkinterface_grouptype_unit_tag
{
	char			type_name[128];					//utf-8字符
	__s32			type_id;						//ID
	XKIF_LEVEL_T	next_type;						//对应下级的类型,调用不同函数
}xkinterface_grouptype_unit;
typedef struct xkinterface_grouptype_tag
{
	char						topgroupid[16];		//一级目录的ID
	__s32 						grouptype_num;		//二级目录数目
	xkinterface_grouptype_unit	*grouptype_unit;    //各二级目录信息
}xkinterface_grouptype_attr;

//目录里面的专辑
typedef struct xkinterface_seriesinfo_unit_tag
{
	char			series_name[128];				//utf-8字符
	char			seriesinfoid[64];				//ID
	char			thumburl[512];					//缩略图url
	XKIF_LEVEL_T	next_type;						//对应下级的类型,调用不同函数
}xkinterface_seriesinfo_unit;
typedef struct xkinterface_seriesinfo_tag
{
	char						topgroupid[16];		//一级目录的ID
	__s32						grouptypeid;		//二级目录的ID
	__s32 						seriesinfo_num;		//专辑目录数目
	xkinterface_seriesinfo_unit	*seriesinfo_unit;   //各专辑信息
}xkinterface_seriesinfo_attr;

//目录里面的影片列表
typedef struct xkinterface_mlist_unit_tag
{
	char			mlist_name[128];				//utf-8字符
	char			mlistid[64];					//ID
	char			thumburl[512];					//缩略图url
	XKIF_LEVEL_T	next_type;						//对应下级的类型,调用不同函数
}xkinterface_mlist_unit;
typedef struct xkinterface_mlist_tag
{
	char					topgroupid[16];			//一级目录的ID
	__s32					grouptypeid;			//二级目录的ID
	char					seriesinfoid[64];		//专辑目录的ID, 是0长度说明没有这一级
	__s32 					mlist_num;				//影片列表目录数目
	xkinterface_mlist_unit	*mlist_unit;   			//各影片列表目录信息
}xkinterface_mlist_attr;

//影片集数
typedef struct xkinterface_playlist_info_tag
{
	char mvname[128];		//名字
    char type[32];			//类型
    char times[16];			//片长 分钟
    char director[64];		//导演
    char language[64];		//语言
    char actor[1024];		//主演
    char mvarea[64];		//区域
    char playtime[16];		//上映时间
	char thumburl[512];		//缩略图url
    char introduction[2048];//介绍
}xkinterface_playlist_info;
typedef struct xkinterface_playlist_unit_tag
{
	char			playlist_name[128];				//utf-8字符
	char			playlistid[64];					//ID
	char			playlistindex[64];				//index
	XKIF_LEVEL_T	next_type;						//对应下级的类型,调用不同函数
}xkinterface_playlist_unit;
typedef struct xkinterface_playlist_tag
{
	char					topgroupid[16];			//一级目录的ID
	__s32					grouptypeid;			//二级目录的ID
	char					seriesinfoid[64];		//专辑目录的ID, 是0长度说明没有这一级
	char					mlistid[64];			//影片列表ID

	xkinterface_playlist_info*	info;				//影片介绍
	__s32 					playlist_num;			//影片集数
	xkinterface_playlist_unit	*playlist_unit;   	//各影片集数信息
}xkinterface_playlist_attr;

//影片URL
typedef struct xkinterface_playurl_unit_tag
{
	char			url[2048];//播放URL
}xkinterface_playurl_unit;
typedef struct xkinterface_playurl_tag
{
	char						topgroupid[16];		//一级目录的ID
	__s32						grouptypeid;		//二级目录的ID
	char						seriesinfoid[64];	//专辑目录的ID, 是0长度说明没有这一级
	char						mlistid[64];		//电影列表ID
	char						playlistid[64];		//影片列表ID
	char						playlistindex[64];		//影片列表ID
	__s32 						playurl_num;		//URL个数,一般是1
	xkinterface_playurl_unit	*playurl_unit;   	//播放URL
}xkinterface_playurl_attr;
/********************************^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^************************/



typedef struct LZINTERFACE_API_ENTRY
{

	__s32 (*ptr_lzinterface_startup)(char *sn, char *check);
	__s32 (*ptr_lzinterface_login)(char* sn);
	__s32 (*ptr_lzinterface_stop)(void);
	__s32 (*ptr_lzinterface_reset)(char *sn, char *check);

	lzinterface_topgroup_attr* (*ptr_lzinterface_get_topgroup)(void);
	void (*ptr_lzinterface_free_topgroup)(lzinterface_topgroup_attr* attr);

	lzinterface_grouptype_attr* (*ptr_lzinterface_get_grouptype)(__s32 topgroupid);
	void (*ptr_lzinterface_free_grouptype)(lzinterface_grouptype_attr* attr);

	lzinterface_seriesinfo_attr* (*ptr_lzinterface_get_seriesinfo)(__s32 topgroupid, __s32 grouptypeid, __s32 start);
	void (*ptr_lzinterface_free_seriesinfo)(lzinterface_seriesinfo_attr* attr);

	lzinterface_movelist_attr* (*ptr_lzinterface_get_movelist)(__s32 topgroupid, __s32 grouptypeid, __s32 seriesid, __s32 start);
	void (*ptr_lzinterface_free_movelist)(lzinterface_movelist_attr* attr);

	lzinterface_moveplay_attr* (*ptr_lzinterface_get_moveplay)(char* mvid);
	void (*ptr_lzinterface_free_moveplay)(lzinterface_moveplay_attr* attr);

	lzinterface_movelist_attr* (*ptr_lzinterface_get_search_movelist)(char* keywords, __s32 start);
	void (*ptr_lzinterface_free_search_movelist)(lzinterface_movelist_attr* attr);

	void (*ptr_lzinterface_key_setting)(char* covsn, char* company);


	xkinterface_topgroup_attr* (*ptr_xkinterface_get_topgroup)(void);
	void (*ptr_xkinterface_free_topgroup)(xkinterface_topgroup_attr* attr);

	xkinterface_grouptype_attr* (*ptr_xkinterface_get_grouptype)(char* topgroupid );
	void (*ptr_xkinterface_free_grouptype)(xkinterface_grouptype_attr* attr);

	xkinterface_seriesinfo_attr* (*ptr_xkinterface_get_seriesinfo)(char* topgroupid, __s32 grouptypeid);
	void (*ptr_xkinterface_free_seriesinfo)(xkinterface_seriesinfo_attr* attr);

	xkinterface_mlist_attr* (*ptr_xkinterface_get_mlist)(char* topgroupid, __s32 grouptypeid, char* seriesinfoid);
	void (*ptr_xkinterface_free_mlist)(xkinterface_mlist_attr* attr);

	xkinterface_playlist_attr* (*ptr_xkinterface_get_playlist)(char* topgroupid, __s32 grouptypeid, char* seriesinfoid, char* mlistid);
	void (*ptr_xkinterface_free_playlist)(xkinterface_playlist_attr* attr);

	xkinterface_playurl_attr* (*ptr_xkinterface_get_playurl)(char* topgroupid, __s32 grouptypeid, char* seriesinfoid, char* mlistid, char* playlistid, char* playlistindex);
	void (*ptr_xkinterface_free_playurl)(xkinterface_playurl_attr* attr);

}lzinterface_api_entry_t;


#ifndef USED_BY_LZINTERFACEMOD	                        //not used by mod_lzinterface module itsef

#define LZINTERFACE_ENTRY_TBL      (0xe7200000   )     //this address is depended on the link address of mod_lzinterface
#define LZINTERFACE_FUNC_ENTRY     ((lzinterface_api_entry_t *)LZINTERFACE_ENTRY_TBL)

#define lzi_startup					(LZINTERFACE_FUNC_ENTRY->ptr_lzinterface_startup				)
#define lzi_login					(LZINTERFACE_FUNC_ENTRY->ptr_lzinterface_login					)
#define lzi_lzstop					(LZINTERFACE_FUNC_ENTRY->ptr_lzinterface_stop					)
#define lzi_reset					(LZINTERFACE_FUNC_ENTRY->ptr_lzinterface_reset					)

#define lzi_get_topgroup			(LZINTERFACE_FUNC_ENTRY->ptr_lzinterface_get_topgroup   		)
#define lzi_free_topgroup			(LZINTERFACE_FUNC_ENTRY->ptr_lzinterface_free_topgroup  		)

#define lzi_get_grouptype			(LZINTERFACE_FUNC_ENTRY->ptr_lzinterface_get_grouptype  		)
#define lzi_free_grouptype			(LZINTERFACE_FUNC_ENTRY->ptr_lzinterface_free_grouptype 		)

#define lzi_get_seriesinfo			(LZINTERFACE_FUNC_ENTRY->ptr_lzinterface_get_seriesinfo 		)
#define lzi_free_seriesinfo			(LZINTERFACE_FUNC_ENTRY->ptr_lzinterface_free_seriesinfo		)

#define lzi_get_movelist			(LZINTERFACE_FUNC_ENTRY->ptr_lzinterface_get_movelist   		)
#define lzi_free_movelist			(LZINTERFACE_FUNC_ENTRY->ptr_lzinterface_free_movelist  		)

#define lzi_get_moveplay			(LZINTERFACE_FUNC_ENTRY->ptr_lzinterface_get_moveplay   		)
#define lzi_free_moveplay			(LZINTERFACE_FUNC_ENTRY->ptr_lzinterface_free_moveplay  		)

#define lzi_get_search_movelist		(LZINTERFACE_FUNC_ENTRY->ptr_lzinterface_get_search_movelist   	)
#define lzi_free_search_movelist	(LZINTERFACE_FUNC_ENTRY->ptr_lzinterface_free_search_movelist  	)

#define lzi_key_setting				(LZINTERFACE_FUNC_ENTRY->ptr_lzinterface_key_setting		  	)




#define xki_get_topgroup			(LZINTERFACE_FUNC_ENTRY->ptr_xkinterface_get_topgroup               )//一级目录
#define xki_free_topgroup			(LZINTERFACE_FUNC_ENTRY->ptr_xkinterface_free_topgroup              )

#define xki_get_grouptype			(LZINTERFACE_FUNC_ENTRY->ptr_xkinterface_get_grouptype              )//二级目录
#define xki_free_grouptype			(LZINTERFACE_FUNC_ENTRY->ptr_xkinterface_free_grouptype             )

#define xki_get_seriesinfo			(LZINTERFACE_FUNC_ENTRY->ptr_xkinterface_get_seriesinfo             )//专辑
#define xki_free_seriesinfo			(LZINTERFACE_FUNC_ENTRY->ptr_xkinterface_free_seriesinfo            )

#define xki_get_mlist				(LZINTERFACE_FUNC_ENTRY->ptr_xkinterface_get_mlist                  )//影视列表
#define xki_free_mlist				(LZINTERFACE_FUNC_ENTRY->ptr_xkinterface_free_mlist                 )

#define xki_get_playlist			(LZINTERFACE_FUNC_ENTRY->ptr_xkinterface_get_playlist               )//集数
#define xki_free_playlist			(LZINTERFACE_FUNC_ENTRY->ptr_xkinterface_free_playlist              )//集数

#define xki_get_playurl				(LZINTERFACE_FUNC_ENTRY->ptr_xkinterface_get_playurl                )//播放地址
#define xki_free_playurl			(LZINTERFACE_FUNC_ENTRY->ptr_xkinterface_free_playurl               )

#endif

#endif      /* __LZINTERFACE_API_ENTRY_H__ */
