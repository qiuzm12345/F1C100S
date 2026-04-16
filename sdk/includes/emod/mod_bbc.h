/*
*********************************************************************************************************
*											        eMOD
*						            the Easy Portable/Player Develop Kits
*									         mod_bbc sub-system
*
*						        	(c) Copyright 2014-2016, Kingvan.Tong, China
*											 All Rights Reserved
*
* File    : bbc.h
* By      : Kingvan.Tong  <kingvan@allwinnertech.com>
* Version : V1.00
* time    : 2016-01-25
*********************************************************************************************************
*/
#ifndef __BBC_API_ENTRY_H__
#define __BBC_API_ENTRY_H__


//#define BBC_LICENCE "cd30345846fb5ccee3aefb83334221aa02950e280700bf06ca594b5b6c6b36d2a5822e81570233e1"
//#define BBC_VENDOR  "allwinnerbuone"
//#define BBC_MODEL	"AWMELISTEST"
//#define BBC_DNAME	"AW"

//#define BBC_LICENCE "test"
//#define BBC_VENDOR  "allwinner"
//#define BBC_MODEL	"F1C500"
//#define BBC_DNAME	"AW"

#define BBC_LICENCE "c36e4cb058def8c70e84cc9776c4cd289273ed799b8ddb9080c73706b8b580f4917f347215abc890"
#define BBC_VENDOR  "awtest"
#define BBC_MODEL	"test001"
#define BBC_DNAME	"AW"

typedef struct bbc_save_param_tag
{
	int isfirst;
	char lasttime[64];
	char version[64];
	char guid[64];
}bbc_save_param_t;

typedef enum bbc_content_type_e
{
	BBC_CONTENT_NONE,
	BBC_CONTENT_TEXT,	//推送文本消息
	BBC_CONTENT_VOICE,	//推送音频
	BBC_CONTENT_IMAGE,	//推送图片
	BBC_CONTENT_VIDEO,	//推送视频

	BBC_CONTENT_TICKET,	//推送二维码
	BBC_CONTENT_BIND,	//推送用户绑定
	BBC_CONTENT_UNBIND,	//推送用户解除绑定
	BBC_CONTENT_OTA,	//推送软件更新消息

	BBC_SERVER_ERR,		//处理服务器错误

	BBC_CONTENT_MAX,
}bbc_content_type;
typedef struct bbc_download_info_tag
{
	bbc_content_type	t;
	char				openid[64];
	char				nickname[64];
	char				createtime[32];
	char				mediaId[128];
	char				headimgurl[1024];
	char				content[1024];//text, image url, voice url, video url
	char				thumb[1024];//video thumb
}bbc_download_info_t;

typedef struct bbc_firmware_tag
{
	char url[1024];			//升级固件URL, 通过cacti_get_octet_stream得到固件Buffer
	char md5[64];			//md5校验
	char ver[32];			//升级版
	char description[1024];	//升级固件修改描述, utf-8字符
	__u32 img_len;
}bbc_firmware;

typedef struct BBC_API_ENTRY
{
	int (*ptr_bbc_wx_enter)(int isFirst, const char* cmp, const char* lasttime, const char* ver, const char* licence, const char* vendor, const char* model, const char* guid);
	int (*ptr_bbc_wx_start)(__pCBK_t save_cb, __pCBK_t download_cb);
	int (*ptr_bbc_wx_stop)(void);
	int (*ptr_bbc_wx_exit)(void);
	int (*ptr_bbc_wx_unbind)(const char* openid);
	void (*ptr_bbc_wx_getTicket)(void);
	void (*ptr_bbc_wx_getBinders)(void);
	const char* (*ptr_bbc_wx_getDevID)(void);
	bbc_firmware* (*ptr_bbc_get_firmwareInfo)( void );
	__s32 (*ptr_bbc_free_firmwareInfo)(bbc_firmware* finfo);
	__s32 (*ptr_bbc_wx_likeImage)(char* imageUrl, char* mediaId);
	__s32 (*ptr_bbc_wx_commentImage)(char* imageUrl, char* mediaId, char* comment);
	__s32 (*ptr_bbc_wx_sendVoice)(char* voicePath);
	__s32 (*ptr_bbc_wx_sendText)(char* text);

	int (*ptr_bbc_wx_getTicket_ext)(const char* guid, __u32* buf, __s32 width, __s32 height);

}bbc_api_entry_t;


#ifndef USED_BY_BBCMOD	                        //not used by mod_bbc module itsef

#define BBC_ENTRY_TBL      (0xe7400000   )     //this address is depended on the link address of mod_bbc
#define BBC_FUNC_ENTRY     ((bbc_api_entry_t *)BBC_ENTRY_TBL)

#define bbc_wx_enter					(BBC_FUNC_ENTRY->ptr_bbc_wx_enter				)
#define bbc_wx_start					(BBC_FUNC_ENTRY->ptr_bbc_wx_start				)
#define bbc_wx_stop						(BBC_FUNC_ENTRY->ptr_bbc_wx_stop				)
#define bbc_wx_exit						(BBC_FUNC_ENTRY->ptr_bbc_wx_exit				)
#define bbc_wx_unbind					(BBC_FUNC_ENTRY->ptr_bbc_wx_unbind				)
#define bbc_wx_getTicket				(BBC_FUNC_ENTRY->ptr_bbc_wx_getTicket			)
#define bbc_wx_getBinders				(BBC_FUNC_ENTRY->ptr_bbc_wx_getBinders			)
#define bbc_wx_getDevID					(BBC_FUNC_ENTRY->ptr_bbc_wx_getDevID			)
#define bbc_wx_likeImage				(BBC_FUNC_ENTRY->ptr_bbc_wx_likeImage			)//图片点赞
#define bbc_wx_commentImage				(BBC_FUNC_ENTRY->ptr_bbc_wx_commentImage		)//图片评论
#define bbc_get_firmwareInfo			(BBC_FUNC_ENTRY->ptr_bbc_get_firmwareInfo		)
#define bbc_free_firmwareInfo			(BBC_FUNC_ENTRY->ptr_bbc_free_firmwareInfo		)
#define bbc_wx_sendVoice				(BBC_FUNC_ENTRY->ptr_bbc_wx_sendVoice			)
#define bbc_wx_sendText					(BBC_FUNC_ENTRY->ptr_bbc_wx_sendText			)

#define bbc_wx_getTicket_ext			(BBC_FUNC_ENTRY->ptr_bbc_wx_getTicket_ext		)


#endif

#endif      /* __BBC_API_ENTRY_H__ */
