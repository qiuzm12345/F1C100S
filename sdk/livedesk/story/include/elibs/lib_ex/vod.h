/*
*********************************************************************************************************
*                                                    MELIS
*                                    the Easy Portable/Player Develop Kits
*                                            net test Module
*
*                                    (c) Copyright 2011-2015, cele.ma China
*                                             All Rights Reserved
*
* File    : vod.h
* By      : Kingvan
* Version : v1.0
* Date    :2015-6-8
*********************************************************************************************************
*/
#ifndef __VOD_H__
#define __VOD_H__

#define VOD_URL_LEN		256
#define VOD_NAME_LEN	64
typedef struct VOD_playList_tag
{
	__u32 id;
	char  name[VOD_NAME_LEN];		//utf-8
	__u32 filesize;
	char  downurl[VOD_URL_LEN];
	char  pic[VOD_URL_LEN];
	char  artist[VOD_NAME_LEN];		//utf-8
	__u32 palycnt;
}VOD_playList_t;

typedef struct VOD_resList_tag
{
	__u32 id;
	char  name[VOD_NAME_LEN];		//utf-8
	char  pic[VOD_URL_LEN];			//路径
	__s8  hasseq;  					//如果hasseq == 1, id的下一级还是resList
}VOD_resList_t;

typedef struct VOD_categort_tag
{
	__u32 id;
	char  name[VOD_NAME_LEN];		//utf-8
	__u32 cnt;     					//如果hasseq == 0的时候cnt != 0
	__s8  hasseq;  					//如果hasseq == 1, id的下一级还是categort
	char  type;    					//视频'v', 音频'a'
	__s8  valid;   					//该目录是否有效, 0无效, 1有效

}VOD_categort_t;

typedef struct VOD_FirstLevel_tag
{
	__u32 categort_num;

	//注意通过esMEMS_Mfree()释放
	VOD_categort_t* categort;		//hasseq == 1还是第一级, hasseq == 0进入第二级
}VOD_FirstLevel_t;

typedef struct VOD_SecondLevel_tag
{
	__u32 resList_num;

	//注意通过esMEMS_Mfree()释放
	VOD_resList_t*  resList;		//hasseq == 1还是第二级, hasseq == 0进入第三级
}VOD_SecondLevel_t;

typedef struct VOD_ThirdLevel_tag
{
	__u32 playList_num;

	//注意通过esMEMS_Mfree()释放
	VOD_playList_t* playList;
}VOD_ThirdLevel_t;




typedef struct VOD_FirstLevel_content_tag
{
	__u32 cur_index;

	//注意通过esMEMS_Mfree()释放
	VOD_categort_t categort;		
}VOD_FirstLevel_content_t;

typedef struct VOD_SecondLevel_content_tag
{
	__u32 cur_index;

	//注意通过esMEMS_Mfree()释放
	VOD_resList_t  resList;		
}VOD_SecondLevel_content_t;


//注意通过esMEMS_Mfree()释放返回指针
VOD_FirstLevel_t* VOD_openFirstLevelList( VOD_categort_t* categort );
__s32 VOD_closeFirstLevelList( VOD_FirstLevel_t* firstLevel );

//注意通过esMEMS_Mfree()释放返回指针
VOD_SecondLevel_t* VOD_openSecondLevelList( VOD_categort_t* categort, __s32 categort_pageindex, VOD_resList_t*  resList );
__s32 VOD_closeSecondLevelList( VOD_SecondLevel_t* secondLevel );

//注意通过esMEMS_Mfree()释放返回指针
VOD_ThirdLevel_t* VOD_openThirdLevelList( VOD_resList_t*  resList );
__s32 VOD_closeThirdLevelList( VOD_ThirdLevel_t* thirdLevel );

//注意通过esMEMS_Mfree()释放返回指针
char* VOD_getPlayUrl( char* url );


#endif//__VOD_H__

