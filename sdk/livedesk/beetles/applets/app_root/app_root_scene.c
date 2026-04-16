/*
**************************************************************************************************************
*											         ePDK
*						            the Easy Portable/Player Develop Kits
*									           desktop system
*
*						        	 (c) Copyright 2007-2010, ANDY, China
*											 All Rights Reserved
*
* File    		: app_root_win_scene.c
* By      		: Bayden
* Func		: app_root applets plugin interface define
* Version	: v1.0
* ============================================================================================================
* 2010-9-28 17:11:20  andy.zhang  create this file, implements the fundemental interface;
**************************************************************************************************************
*/

#include "beetles_app.h"
#include "app_root.h"
#include "app_root_scene.h"
#include "app_root_init.h"
#include "home/app_home.h"
#include "explorer/explorer.h"
#include "movie/app_movie.h"
#include "music/music.h"
#include "photo/app_photo.h"
#include "setting/app_setting.h"
//..#include "fm/app_fm.h"
//..#include "ebook/app_ebook.h"
//..#include "record/app_record.h"
#define HBAR_WIFI_SIGNAL_PAINT		(GUI_MSG_USER_DEF+8)	// 绘制标题

typedef struct tag_root_ctrl
{
	H_WIN	h_app_home;
	H_WIN	h_app_explorer;
	H_WIN	h_app_fm;
	H_WIN	h_app_movie;
	H_WIN	h_app_music;
	H_WIN	h_app_photo;
	H_WIN	h_app_ebook;
	H_WIN	h_app_setting;
	H_WIN	h_app_calendar;
	H_WIN	h_app_record;
	H_WIN	h_app_net_explorer;
	H_WIN	h_app_wifi;
	H_WIN	h_app_ota;
	H_WIN	h_app_weather;
	H_WIN	h_app_uvc;	
	root_para_t *root_para;
}root_ctrl_t;

/**********************************************************************************************************************/

typedef enum
{
	APP_ROOT_MSG_DO_ASYNC=GUI_MSG_+1,
}app_root_msg_id_t;

typedef __s32 (*p_app_root_fun)(void* arg);
H_WIN app_net_explorer_create(root_para_t *para);
__s32 app_calendar_create(root_para_t *para);
__s32 app_uvc_create(root_para_t  *para);

static __krnl_event_t* g_root_scene_sem = NULL;

__s32 __root_scene_sem_init(void)
{
	if (0 == g_root_scene_sem)
	{
		g_root_scene_sem = esKRNL_SemCreate(1);
	}

	if(g_root_scene_sem)
	{
		return EPDK_OK;
	}
	else
	{
		return EPDK_FAIL;
	}
}

__s32 __root_scene_sem_deinit(void)
{
	if (g_root_scene_sem)
	{
		__u8 err;

		esKRNL_SemDel(g_root_scene_sem, OS_DEL_ALWAYS, &err);
		g_root_scene_sem = NULL;
	}

	return EPDK_OK;
}

__s32 __root_scene_sem_pend(void)
{
	__u8 err;

	if(g_root_scene_sem)
	{
		__msg("before esKRNL_SemPend(g_root_scene_sem\n");
		esKRNL_SemPend(g_root_scene_sem, 0, &err);
		__msg("after esKRNL_SemPend(g_root_scene_sem\n");
	}

	return 0;
}

__s32 __root_scene_sem_accept(void)
{
	__u16 sem_nr;

	sem_nr = 0;

	if(g_root_scene_sem)
	{
		sem_nr = esKRNL_SemAccept(g_root_scene_sem);
	}

	return sem_nr;
}

__s32 __root_scene_sem_post(void)
{
	if(g_root_scene_sem)
	{
		esKRNL_SemPost(g_root_scene_sem);
	}

	return 0;
}


//向hwin发送异步消息，执行pfun函数
static __s32 __app_do_async(H_WIN hwin, __u32 msg_id, p_app_root_fun pfun, void* arg)
{
	if(0 == hwin)
	{
		return EPDK_FAIL;
	}

	{
		__gui_msg_t		setmsg;
		setmsg.id			=  msg_id;
		setmsg.h_srcwin		=  NULL;
		setmsg.h_deswin		=  hwin;
		setmsg.dwAddData1	=  (__u32)pfun;
		setmsg.dwAddData2	=  (__u32)arg;
		setmsg.p_arg		=  NULL;

		__msg("setmsg.id=%x, setmsg.h_deswin=%x, setmsg.dwAddData1=%x\n, setmsg.dwAddData2=%x\n",
			setmsg.id, setmsg.h_deswin, setmsg.dwAddData1, setmsg.dwAddData2);
		GUI_SendNotifyMessage(&setmsg);
	}

	return EPDK_OK;
}

//向hwin发送setfocus消息，syn 为1代表需要直接调用GUI_WinSetFocusChild。
static void __app_set_focus_child(H_WIN hwin, __s32 syn)
{
	if (0 == hwin)
	{
		return;
	}

	if (1 == syn)
	{
		GUI_WinSetFocusChild(hwin);
	}
	else
	{
		__gui_msg_t setmsg;
		setmsg.id			=  GUI_MSG_SET_FOCUS;
		setmsg.h_srcwin		=  NULL;
		setmsg.h_deswin		=  hwin;
		setmsg.dwAddData1	=  NULL;
		setmsg.dwAddData2	=  NULL;
		setmsg.p_arg		=  NULL;
		GUI_SendNotifyMessage(&setmsg);
	}

}

static void __app_home_restore(__gui_msg_t* msg)
{
	root_ctrl_t   *root_ctrl;

	root_ctrl = (root_ctrl_t *)GUI_WinGetAddData(msg->h_deswin);
	tp_ad("root_ctrl->h_app_home:0x%x\n",root_ctrl->h_app_home);
	if (root_ctrl->h_app_home)
	{
		__gui_msg_t mymsg;

		mymsg.h_deswin = root_ctrl->h_app_home;
		mymsg.id = DSK_APP_RESTORE;
		mymsg.dwAddData1 =0;
		mymsg.dwAddData2 = 0;
		GUI_SendNotifyMessage(&mymsg);

		mymsg.h_deswin = root_ctrl->h_app_home;
		mymsg.id = DSK_MSG_FS_PART_PLUGOUT;
		mymsg.dwAddData1 = msg->dwAddData1;
		mymsg.dwAddData2 = msg->dwAddData2;
		GUI_SendNotifyMessage(&mymsg);

		__app_set_focus_child(root_ctrl->h_app_home, 0);
	}
	else
	{
		root_ctrl->h_app_home = app_home_create(root_ctrl->root_para);
		__app_set_focus_child(root_ctrl->h_app_home, 0);
	}
}

static __s32 __app_root_is_bg_music_exist(__gui_msg_t *msg, H_WIN* hMusic)
{
	H_WIN root, child;
	char  winname[256];
	__bool exist;

	root  = GUI_WinGetHandFromName(APP_ROOT);
	child = GUI_WinGetFirstChild(root);

	exist = 0;
	*hMusic = 0;
	while( child != NULL )
	{
		eLIBs_memset(winname, 0, 256);
		GUI_WinGetName(child, winname);

		__msg("winname = %s \n", winname);

		if( 0 == eLIBs_strcmp( APP_MUSIC, winname))
		{
			*hMusic = child;
			exist = 1;
			break;
		}

		child = GUI_WinGetNextBro(child);
	}

	return exist;
}

static void __app_root_delete_bg_music(__gui_msg_t *msg)
{
	H_WIN root, child, next_child;
	char  winname[256];
	root_ctrl_t   *root_ctrl;

	root_ctrl = (root_ctrl_t   *)GUI_WinGetAddData(msg->h_deswin);

	root  = GUI_WinGetHandFromName(APP_ROOT);
	if(!root)
	{
		__err("GUI_WinGetHandFromName fail...\n");
		return ;
	}
	child = GUI_WinGetFirstChild(root);

	while( child != NULL )
	{
		eLIBs_memset(winname, 0, 256);
		GUI_WinGetName(child, winname);

		next_child = GUI_WinGetNextBro(child);

		__msg("winname = %s \n", winname);

		if( 0 == eLIBs_strcmp( APP_MUSIC, winname))
		{
			GUI_ManWinDelete(child);
			root_ctrl->h_app_music = NULL;
			break;
		}

		child = next_child;
	}
}

static void __app_root_create_bg_music(__gui_msg_t *msg)
{
	H_WIN root, child;
	char  winname[256];
	__bool exist;
	root_para_t *root_para;
	root_ctrl_t   *root_ctrl;

	root_ctrl = (root_ctrl_t   *)GUI_WinGetAddData(msg->h_deswin);
	root_para = root_ctrl->root_para;

	root  = GUI_WinGetHandFromName(APP_ROOT);
	child = GUI_WinGetFirstChild(root);

	exist = 0;
	while( child != NULL )
	{
		eLIBs_memset(winname, 0, 256);
		GUI_WinGetName(child, winname);

		__msg("winname = %s \n", winname);

		if( 0 == eLIBs_strcmp( APP_MUSIC, winname))
		{
			exist = 1;
			break;
		}

		child = GUI_WinGetNextBro(child);
	}

	if(0 == exist)
	{
		root_para->data = MUSICPLAYER_BACKGROUND;
		root_ctrl->root_para->h_parent= GUI_WinGetParent(root_ctrl->h_app_home);
		root_ctrl->h_app_music =  app_music_create(root_para);
	}
}

//进入应用之前把背景设置为默认背景
static void __app_root_change_to_default_bg(void)
{
	reg_init_para_t* para;
	para = dsk_reg_get_para_by_app(REG_APP_INIT);
	if(para)
	{
		para->bgd_flag_in_main = gscene_bgd_get_flag();
		if(EPDK_TRUE == para->bgd_flag_in_main)//当前是默认背景，则不做任何事情
		{
		}
		else//当前不是默认背景，修改为默认背景
		{
			gscene_bgd_set_flag(EPDK_TRUE);
			gscene_bgd_refresh();
		}
	}
	else
	{
		__msg("dsk_reg_get_para_by_app fail...\n");
	}
}

static __s32 app_root_command_proc(__gui_msg_t *msg)
{
	root_para_t *root_para;
	root_ctrl_t   *root_ctrl;


	root_ctrl = (root_ctrl_t   *)GUI_WinGetAddData(msg->h_deswin);
	root_para = root_ctrl->root_para;

	__msg("*****************app_root_command_proc**************\n");

	switch (LOWORD(msg->dwAddData1))
	{
		case APP_HOME_ID:
		{
			switch (HIWORD(msg->dwAddData1))
			{
				case SWITCH_TO_OTHER_APP:
				{
					switch(msg->dwAddData2)
					{
						case ID_HOME_FM:
						case ID_HOME_RECORD:
						{
						}
						break;
						case ID_HOME_MOVIE:
						{
							gscene_hbar_set_state(HBAR_ST_HIDE);
							__app_root_change_to_default_bg();
							__msg("**********enter movie explorer**********\n");
							__msg("root type=%d\n", msg->dwReserved);
							root_para->root_type = msg->dwReserved;//RAT_XX;
							root_para->explr_root = (rat_root_t)(msg->dwReserved);
							root_para->data = ID_EXPLORER_MOVIE;
							root_ctrl->root_para->h_parent= GUI_WinGetParent(root_ctrl->h_app_home);
							root_ctrl->h_app_explorer =  app_explorer_create(root_para);
							__msg("root_ctrl->h_app_explorer = %x\n", root_ctrl->h_app_explorer);
							GUI_WinSetFocusChild(root_ctrl->h_app_explorer);
						}
						break;
						case ID_HOME_PHOTO:
						{
							gscene_hbar_set_state(HBAR_ST_HIDE);
							__app_root_change_to_default_bg();

							__msg("**********enter photo explorer**********\n");
							__msg("root type=%d\n", msg->dwReserved);
							root_para->root_type = msg->dwReserved;//RAT_XX;
							root_para->explr_root = (rat_root_t)(msg->dwReserved);
							root_para->data = ID_EXPLORER_PHOTO;
							root_ctrl->root_para->h_parent= GUI_WinGetParent(root_ctrl->h_app_home);
							root_ctrl->h_app_explorer =  app_explorer_create(root_para);
							__msg("root_ctrl->h_app_explorer = %x\n", root_ctrl->h_app_explorer);
							GUI_WinSetFocusChild(root_ctrl->h_app_explorer);
						}
						break;
						case ID_HOME_MUSIC:
						{
							__s32 ret;
							__s32 exist;
							H_WIN hmusic;

							gscene_hbar_set_state(HBAR_ST_HIDE);
							__app_root_change_to_default_bg();

							root_para->explorer_play_music = 0;
							root_para->root_type = msg->dwReserved;//RAT_XX;
							root_para->data = MUSICPLAYER_NORMAL;
							root_ctrl->root_para->h_parent= GUI_WinGetParent(root_ctrl->h_app_home);

							exist = __app_root_is_bg_music_exist(msg, &hmusic);
							if(1 == exist)//重建后台音乐
							{
								ret = app_music_restore(hmusic, root_para);
								if(EPDK_OK == ret)
								{
									if(root_ctrl->h_app_music != hmusic)
									{
										__msg("*******root_ctrl->h_app_music != hmusic********\n");
									}
									root_ctrl->h_app_music = hmusic;
								}
								else
								{
									__msg("*****app_music_restore fail*******\n");
									__app_root_delete_bg_music(msg);
									root_ctrl->h_app_music =  app_music_create(root_para);
								}
							}
							else
							{
								root_ctrl->h_app_music =  app_music_create(root_para);
							}
							GUI_WinSetFocusChild(root_ctrl->h_app_music);
						}
						break;
						case ID_HOME_EBOOK:
						{
							gscene_hbar_set_state(HBAR_ST_HIDE);
							__app_root_change_to_default_bg();
							root_para->root_type = msg->dwReserved;//RAT_XX;
							root_para->explr_root = (rat_root_t)(msg->dwReserved);
							root_para->data = ID_EXPLORER_EBOOK;
							root_ctrl->root_para->h_parent= GUI_WinGetParent(root_ctrl->h_app_home);
							root_ctrl->h_app_explorer=  app_explorer_create(root_para);
							GUI_WinSetFocusChild(root_ctrl->h_app_explorer);
						}
						break;
						case ID_HOME_SETTING:
						{
							gscene_hbar_set_state(HBAR_ST_HIDE);
							__msg("**********enter other apps**********\n");
							if (0 == msg->dwReserved)
							{
								__app_root_change_to_default_bg();

								__msg("**********enter setting**********\n");
								root_ctrl->root_para->setting_opt = SETTING_GENERAL;//通用设置
								root_ctrl->root_para->h_parent= GUI_WinGetParent(root_ctrl->h_app_home);
								root_ctrl->h_app_setting=  app_setting_create(root_para);
								GUI_WinSetFocusChild(root_ctrl->h_app_setting);
							}
							else if (1 == msg->dwReserved)
							{
								__app_root_change_to_default_bg();

								__msg("**********enter setting**********\n");
								root_ctrl->root_para->setting_opt = SETTING_POWER_MANAGE;//电源管理
								root_ctrl->root_para->h_parent= GUI_WinGetParent(root_ctrl->h_app_home);
								root_ctrl->h_app_setting=  app_setting_create(root_para);
								GUI_WinSetFocusChild(root_ctrl->h_app_setting);
							}
							else
							{
								__err("sub menu focus item invalid...\n");
							}
							break;
						}
						case ID_HOME_EXPLORER:
						{
							gscene_hbar_set_state(HBAR_ST_HIDE);
							__app_root_change_to_default_bg();
							root_para->root_type = msg->dwReserved;//RAT_XX;
							root_para->explr_root = (rat_root_t)(msg->dwReserved);
							root_para->data = ID_EXPLORER_ALL;
							root_ctrl->root_para->h_parent= GUI_WinGetParent(root_ctrl->h_app_home);
							root_ctrl->h_app_explorer=  app_explorer_create(root_para);
							GUI_WinSetFocusChild(root_ctrl->h_app_explorer);
						}
						break;
						default:
							break;
					}
				}
				break;

				default:
				break;
			}
		}
		break;

		case APP_EXPLORER_ID:
		{
			switch(HIWORD(msg->dwAddData1))
			{
				case SWITCH_TO_OTHER_APP:
				{
					switch( msg->dwAddData2 )
					{
						case EXPLR_SW_TO_MAIN:
						{
							if(root_ctrl->h_app_explorer)
							{
								GUI_ManWinDelete(root_ctrl->h_app_explorer);
								root_ctrl->h_app_explorer = 0;
							}
							__here__;

							__app_home_restore(msg);
						}
						break;
						case EXPLR_SW_TO_MOVIE:
						{
							__app_root_delete_bg_music(msg);

							__msg("**********explorer to movie**********\n");

							root_para->data = 0;
							root_para->root_type = root_para->explr_root  ;
							root_ctrl->h_app_movie = app_movie_create(root_para);
							GUI_WinSetFocusChild(root_ctrl->h_app_movie);
						}
						break;
						case EXPLR_SW_TO_PHOTO:
						{
							__msg("**********explorer to photo**********\n");

							//root_para->root_type = msg->dwReserved;
							root_para->data = 0;
							root_para->root_type = root_para->explr_root  ;
							root_ctrl->h_app_photo = app_photo_create(root_para);
							GUI_WinSetFocusChild(root_ctrl->h_app_photo);
						}
						break;
						case EXPLR_SW_TO_MUSIC:
						{
							__s32 ret;
							__s32 exist;
							H_WIN hmusic;

							gscene_hbar_set_state(HBAR_ST_HIDE);
							__app_root_change_to_default_bg();

							root_para->explorer_play_music = 1;
							root_para->root_type = root_para->explr_root  ;

							//root_para->root_type = root_para->explr_root;
							__msg("app_root_scene, root_para->root_type = %d\n", root_para->root_type);
							root_para->data = MUSICPLAYER_NORMAL;
							root_ctrl->root_para->h_parent= GUI_WinGetParent(root_ctrl->h_app_home);

							exist = __app_root_is_bg_music_exist(msg, &hmusic);
							if(1 == exist)//重建后台音乐
							{
								//ret = app_music_restore(hmusic, root_para->root_type);
								ret = app_music_restore(hmusic, root_para);
								if(EPDK_OK == ret)
								{
									if(root_ctrl->h_app_music != hmusic)
									{
										__msg("*******root_ctrl->h_app_music != hmusic********\n");
									}
									root_ctrl->h_app_music = hmusic;
								}
								else
								{
									__msg("*****app_music_restore fail*******\n");
									__app_root_delete_bg_music(msg);
									__here__;
									root_ctrl->h_app_music =  app_music_create(root_para);
									__here__;
								}
							}
							else
							{
								root_ctrl->h_app_music =  app_music_create(root_para);
							}
							GUI_WinSetFocusChild(root_ctrl->h_app_music);
						}
						break ;
						case EXPLR_SW_TO_EBOOK:
						{
						}
						break;
						default:
						{
							__err("media type err...\n");
						}
						break;
					}
					root_ctrl->h_app_explorer = NULL;//浏览器已自己删除
				}
				break;
			default:
				break;
			}
		}
		break;
		case APP_MOVIE_ID:
		{
			__msg("**********movie to explorer**********\n");
			__msg("msg->dwAddData1=%d\n", msg->dwAddData1);
			__msg("msg->dwAddData2=%d\n", msg->dwAddData2);
			__msg("msg->dwReserved=%d\n", msg->dwReserved);
			switch (HIWORD(msg->dwAddData1))
			{
				case SWITCH_TO_EXPLORER:
				{
					GUI_ManWinDelete(root_ctrl->h_app_movie);
					root_ctrl->h_app_movie = 0;
					__here__;
					root_para->root_type = root_para->explr_root;
					root_para->data = ID_EXPLORER_MOVIE;
					root_ctrl->root_para->h_parent= GUI_WinGetParent(root_ctrl->h_app_home);
					root_ctrl->h_app_explorer =  app_explorer_create(root_para);
					GUI_WinSetFocusChild(root_ctrl->h_app_explorer);
					break;
				}
				case SWITCH_TO_MMENU:
				{
					GUI_ManWinDelete(root_ctrl->h_app_movie);
					root_ctrl->h_app_movie = 0;
					__here__;
					__app_home_restore(msg);

					break;
				}
				case VIDEO_SW_TO_AUDIO:
				{
					GUI_ManWinDelete(root_ctrl->h_app_movie);
					root_ctrl->h_app_movie = 0;
					DebugPrintf("music switch to movie ...........root_para->explr_root=%d\n",root_para->explr_root);
					root_para->root_type = root_para->explr_root;
					root_para->data = MUSICPLAYER_NORMAL;
					root_ctrl->root_para->h_parent= GUI_WinGetParent(root_ctrl->h_app_home);
					root_ctrl->h_app_music=  app_music_create(root_para);
					GUI_WinSetFocusChild(root_ctrl->h_app_music);
					break;
				}
				default:
				{
					break;
				}
			}
			break;
		}
		case APP_MUSIC_ID:
		{
			__msg("**********receive msg from music,msg->dwAddData2=%d**********\n", msg->dwAddData2);

			switch (msg->dwAddData2)
			{
				case SWITCH_TO_MMENU:
				{
					if(MUSICPLAYER_BACKGROUND == msg->dwReserved)//音乐后台，不删除音乐
					{
						__msg("music background...\n");
					}
					else
					{
						__msg("delete music...\n");
						GUI_ManWinDelete(root_ctrl->h_app_music);
						root_ctrl->h_app_music = 0;
					}
					__app_home_restore(msg);
					break;
				}
				case CLOSE_BG_MUSIC:
				{
					__msg("delete background music...\n");
					if(root_ctrl->h_app_music)
					{
						GUI_ManWinDelete(root_ctrl->h_app_music);
						root_ctrl->h_app_music = 0;
					}
					break;
				}
				case AUDIO_SW_TO_VIDEO:
				{
					GUI_ManWinDelete(root_ctrl->h_app_music);
					root_ctrl->h_app_music = 0;
					DebugPrintf("video switch to music ...........\n");
					root_para->root_type = msg->dwReserved;
					root_ctrl->root_para->h_parent= GUI_WinGetParent(root_ctrl->h_app_home);
					root_ctrl->h_app_movie=  app_movie_create(root_para);
					GUI_WinSetFocusChild(root_ctrl->h_app_movie);
					break;
				}
				default:
				{
					break;
				}
			}
		}
		break;
		case APP_PHOTO_ID:
		{
			switch (HIWORD(msg->dwAddData1))
			{
				case SWITCH_TO_EXPLORER:
				{
					__msg("**********photo to explorer**********\n");
					GUI_ManWinDelete(root_ctrl->h_app_photo);
					root_ctrl->h_app_photo = 0;
					gscene_bgd_set_flag(EPDK_TRUE);
					__here__;
					root_para->root_type = root_para->explr_root;
					root_para->data = ID_EXPLORER_PHOTO;
					root_ctrl->root_para->h_parent= GUI_WinGetParent(root_ctrl->h_app_home);
					root_ctrl->h_app_explorer =  app_explorer_create(root_para);
					GUI_WinSetFocusChild(root_ctrl->h_app_explorer);
					break;
				}
				case OPEN_BG_MUSIC:
				{
					__app_root_create_bg_music(msg);
					break;
				}
				case CLOSE_BG_MUSIC:
				{
					__app_root_delete_bg_music(msg);
					break;
				}
				case SWITCH_TO_MMENU:
				{
					GUI_ManWinDelete(root_ctrl->h_app_photo);
					root_ctrl->h_app_photo= 0;
					__app_home_restore(msg);
					break;
				}
				default:
				{
					break;
				}
			}
			break;
		}
		case APP_EBOOK_ID:
		{
			switch (HIWORD(msg->dwAddData1))
			{
				case SWITCH_TO_EXPLORER:
				{
					__msg("**********ebook to explorer**********\n");
					GUI_ManWinDelete(root_ctrl->h_app_ebook);
					root_ctrl->h_app_ebook = 0;
					root_para->root_type = root_para->explr_root;
					root_para->data = ID_EXPLORER_EBOOK;
					root_ctrl->h_app_explorer =  app_explorer_create(root_para);
					GUI_WinSetFocusChild(root_ctrl->h_app_explorer);
					break;
				}
				case OPEN_BG_MUSIC:
				{
					__app_root_create_bg_music(msg);
					break;
				}
				case CLOSE_BG_MUSIC:
				{
					__app_root_delete_bg_music(msg);
					break;
				}
				case SWITCH_TO_MMENU:
				{
					GUI_ManWinDelete(root_ctrl->h_app_ebook);
					root_ctrl->h_app_ebook = 0;
					__here__;
					__app_home_restore(msg);
					break;
				}
				default:
				{
					break;
				}
			}
			break;
		}
		case APP_FM_ID:
		{
			switch (HIWORD(msg->dwAddData1))
			{
				case SWITCH_TO_MMENU:
				{
					__msg("**********fm to home**********\n");
					GUI_ManWinDelete(root_ctrl->h_app_fm);
					root_ctrl->h_app_fm = 0;
					__app_home_restore(msg);

					{//重新初始化按键音
						__set_keytone_t state;

						dsk_keytone_get_state(&state);
						dsk_keytone_exit();
						dsk_keytone_init(BEETLES_APP_ROOT"res\\sounds\\chord.wav");
						dsk_keytone_set_state(state);
					}
					break;
				}
				case SWITCH_TO_OTHER_APP:
				{
					switch(LOWORD(msg->dwAddData2))
					{
						case FM_SW_TO_RECORD:
						{
							__here__;
							break;
						}
						default:
						{
							break;
						}
					}
				}
				default:
				{
					break;
				}
			}
			break;
		}
		case APP_RECORD_ID:
		{
			switch (HIWORD(msg->dwAddData1))
			{
				case SWITCH_TO_MMENU:
				{
					__msg("**********record to home**********\n");

					GUI_ManWinDelete(root_ctrl->h_app_record);
					root_ctrl->h_app_record = 0;

					__app_home_restore(msg);

					break;
				}
				case SWITCH_TO_OTHER_APP:
				{
					switch(LOWORD(msg->dwAddData2))
					{
						case RECORD_SW_TO_FM:
						{
							break;
						}
						default:
						{
							break;
						}
					}
				}
				default:
				{
					break;
				}
			}

			break;
		}
		case APP_UVC_ID:
		{
			switch (HIWORD(msg->dwAddData1))
			{
				case SWITCH_TO_MMENU:
				{
					eLIBs_printf("**********record to home**********\n");

					GUI_ManWinDelete(root_ctrl->h_app_uvc);
					root_ctrl->h_app_uvc = 0;

					__app_home_restore(msg);

					break;
				}				
				default:
				{
					break;
				}
			}

			break;
		}	
		case APP_CALENDAR_ID:
		{
			switch (HIWORD(msg->dwAddData1))
			{
				case SWITCH_TO_MMENU:
				{
					__msg("**********calendar to home**********\n");

					GUI_ManWinDelete(root_ctrl->h_app_calendar);
					root_ctrl->h_app_calendar = 0;

					__app_home_restore(msg);

					break;
				}
				default:
				{
					break;
				}
			}
			break;
		}
		case APP_SETTING_ID:
		{
			switch(HIWORD(msg->dwAddData1))
			{
				case SWITCH_TO_OTHER_APP:
				{
					switch(msg->dwAddData2)
					{
						case SETTING_SW_TO_MAIN:
						{
							__msg("**********setting to home**********\n");
							GUI_ManWinDelete(root_ctrl->h_app_setting);
							root_ctrl->h_app_setting= 0;
							__app_home_restore(msg);
						}
						break;
						case SETTING_SW_TO_MULTIMEDIA:
						{
						}
						break;
						case SETTING_SW_TO_PROMPT_UPGRADE:
						{
						}
						break;
						case SETTING_SW_TO_PROMPT_DEFAULT:
						{
						}
						break;
						case EXPLR_SW_TO_UPGRADE:
						{
						}
						break;
						default:
							break;
					}
					//root_ctrl->h_app_setting = NULL;
				}
				break;

				default:
					break;
			}
			break;
		}
		case APP_NET_EXPLORER_ID:
		{
			switch(HIWORD(msg->dwAddData1))
			{
				case SWITCH_TO_MMENU:
				{
					tp_ad("**********net_explorer to home**********\n");
					GUI_ManWinDelete(root_ctrl->h_app_net_explorer);
					root_ctrl->h_app_net_explorer= 0;
					__app_home_restore(msg);
				}
				break;
				case SWITCH_TO_MOVIE:
				{
					GUI_ManWinDelete(root_ctrl->h_app_net_explorer);
					root_ctrl->h_app_net_explorer= 0;
					root_para->data = 0;
					root_para->root_type = root_para->explr_root  ;
					root_ctrl->h_app_movie = app_movie_create(root_para);
					GUI_WinSetFocusChild(root_ctrl->h_app_movie);
				}
				default:
					break;
			}
			break;
		}
		case APP_WIFI_ID:
		{
			switch(HIWORD(msg->dwAddData1))
			{
				case SWITCH_TO_MMENU:
				{
					__log("**********wifi to home**********\n");

					GUI_ManWinDelete(root_ctrl->h_app_wifi);
					root_ctrl->h_app_wifi= 0;
					tp_ad("**__app_home_restore**\n");
					__app_home_restore(msg);
					break;
				}
				default:
					break;
			}
			break;
		}
		case APP_WEATHER_ID:
		{
			switch(HIWORD(msg->dwAddData1))
			{
				case SWITCH_TO_MMENU:
				{

					__log("**********wifi to home**********\n");

					GUI_ManWinDelete(root_ctrl->h_app_weather);
					root_ctrl->h_app_weather= 0;
					tp_ad("**__app_home_restore**\n");
					__app_home_restore(msg);
					break;
				}
				default:
					break;
			}
			break;
		}
		case APP_OTA_ID:
		{
			switch(HIWORD(msg->dwAddData1))
			{
				case SWITCH_TO_MMENU:
				{
					__log("**********wifi to home**********\n");

					GUI_ManWinDelete(root_ctrl->h_app_ota);
					root_ctrl->h_app_ota= 0;
					tp_ad("**__app_home_restore**\n");
					__app_home_restore(msg);
					break;
				}
				default:
					break;
			}
			break;
		}
		default:
			break;
	}

	return EPDK_OK;
}

static __s32 __app_root_broadcast_msg(__gui_msg_t *msg)
{
	H_WIN root, child;
	char  winname[256];
	__gui_msg_t set_msg;

	eLIBs_memcpy(&set_msg, msg, sizeof(__gui_msg_t));

	root  = msg->h_deswin;
	child = GUI_WinGetFirstChild(root);

	while( child != NULL )
	{
		eLIBs_memset(winname, 0, 256);
		GUI_WinGetName(child, winname);

		__msg("app_root_broadcast_msg msg->id=%d,winname = %s \n",msg->id, winname);

		set_msg.h_deswin = child;
		GUI_SendMessage(&set_msg);
		// GUI_SendNotifyMessage(&set_msg);
		__here__;

		child = GUI_WinGetNextBro(child);
	}

	return EPDK_OK;
}
//#define VIRTUAL_DISK_GET_AUDIO_DATA
#ifdef VIRTUAL_DISK_GET_AUDIO_DATA
typedef struct __WAVE_HEADER0
{
    __u32       uRiffFcc;       // four character code, "RIFF"
    __u32       uFileLen;       // file total length, don't care it

    __u32       uWaveFcc;       // four character code, "WAVE"

    __u32       uFmtFcc;        // four character code, "fmt "
    __u32       uFmtDataLen;    // Length of the fmt data (=16)
    __u16       uWavEncodeTag;  // WAVE File Encoding Tag
    __u16       uChannels;      // Channels: 1 = mono, 2 = stereo
    __u32       uSampleRate;    // Samples per second: e.g., 44100
    __u32       uBytesPerSec;   // sample rate * block align
    __u16       uBlockAlign;    // channels * bits/sample / 8
    __u16       uBitsPerSample; // 8 or 16

    __u32       uDataFcc;       // four character code "data"
    __u32       uSampDataSize;  // Sample data size(n)

} __wave_header_t0;
__wave_header_t0 WavFileHdr;
__u8 * media_buff = NULL;
static ES_FILE *p_hdl_audio = NULL;
static ES_FILE *p_hdl_virtual = NULL;
#define FILE_BUF_SIZE	1024*1024
static __u8 RecMemTaskPrio = 0;
static __krnl_event_t *virtual_media_thread_sleep;
int audio_record_thread(void)
{
	__s32   ret = EPDK_FAIL;
	__log("%s %d %s\n", __FILE__, __LINE__, __func__);
	ret = eLIBs_fioctrl(p_hdl_audio, AUDIO_DEV_CMD_START, 0,0);
	__log("%s %d %s\n", __FILE__, __LINE__, __func__);
	if(EPDK_FAIL == ret)
	{ 
		__log("AUDIO_DEV_CMD_START failed====\n");
	}
	while(1)
	{ 
		__u8 err = 0;
        if(esKRNL_TDelReq(EXEC_prioself) == OS_TASK_DEL_REQ)
        {
            __log("delete audio decoder main task!\n");
			eLIBs_fioctrl(p_hdl_audio, AUDIO_DEV_CMD_STOP, 0, 0);
            goto task_exit;
        }
		/*1. certificate available length to output*/
		ret = eLIBs_fioctrl(p_hdl_audio, AUDIO_DEV_CMD_QUERY_BUFSIZE, AUDIO_DEV_QUERY_BUF_SIZE_DATA,0); 
		if( 0 == ret)
		{ 
			esKRNL_SemPend(virtual_media_thread_sleep, 20, &err);
			continue; 
		}
		//__log("data len =%d\n",ret);
		/*2.read data to audio buffer*/
		ret = eLIBs_fioctrl(p_hdl_audio, AUDIO_DEV_CMD_READ_DATA, ret, media_buff);
		eLIBs_fwrite(media_buff, sizeof(unsigned char), ret, p_hdl_virtual);
		esKRNL_SemPend(virtual_media_thread_sleep, 20, &err);
	}
task_exit:	
    esKRNL_TDel(EXEC_prioself);
}
static int virtual_disk_audio_init(void)
{
	static __u32 temp=0;
	__audio_dev_para_t ply_para	= {0};
	__s32   ret = EPDK_FAIL;
	int init = 0;

	p_hdl_audio = eLIBs_fopen("b:\\AUDIO\\REC", "r+");
	if(NULL == p_hdl_audio)
	{ 
		__log("AUDIO_REC open failed!!!!!!!!!!!!!\n");
		return -1; 
	}
	__log("AUDIO_REC open ok!!!!!!!!!!!!!\n");
	
	media_buff = (__u8 *)esMEMS_Malloc(0, FILE_BUF_SIZE);
	if(NULL == media_buff)
	{ 
		if(p_hdl_audio)	
		{
		   eLIBs_fclose(p_hdl_audio);
		}
		__log("PCM file buffer request failed !!!!!!!!!!!!!\n");
		return -1; 
	}
	__log("PCM file buffer request ok !!!!!!!!!!!!!\n");

	ply_para.chn = 2;
	ply_para.bps = 16;
	ply_para.fs = 44100;
	
	ret = eLIBs_fioctrl(p_hdl_audio, AUDIO_DEV_CMD_SET_PARA, 0, &ply_para); 
	if(EPDK_FAIL == ret)
	{
		__log("AUDIO_DEV_CMD_SET_PARA failed1====\n"); 
		return -1;
	}

	ret = eLIBs_fioctrl(p_hdl_audio, AUDIO_DEV_CMD_REG_USERMODE, AUDIO_REC_USR_LINEIN,0); 

	eLIBs_fioctrl(p_hdl_audio, AUDIO_DEV_CMD_SET_SAMPCNT, 0,0);
	ret = eLIBs_fioctrl(p_hdl_audio, AUDIO_DEV_CMD_GET_VOLUME, 0,0);
	__log("GET_VOLUME = %d",ret);
#define USBD_VIRTUAL_DEST_FILE_SIZE		(800*1024*1024)

	eLIBs_memset(&WavFileHdr, 0x00, sizeof(WavFileHdr));
	WavFileHdr.uRiffFcc = ('R'<<0) | ('I'<<8) | ('F'<<16) | ('F'<<24);
	WavFileHdr.uFileLen = USBD_VIRTUAL_DEST_FILE_SIZE - 8;// sizeof(__wave_header_adpcm_t)??±?×￠òaòaoí???yμ?×??úêyò???2?DD,???°ó|??ê?48×??ú.±?D???è￥?aê?μ?8×??ú; //512;512 - 464

	WavFileHdr.uWaveFcc = ('W'<<0) | ('A'<<8) | ('V'<<16) | ('E'<<24);
	WavFileHdr.uFmtFcc = ('f'<<0) | ('m'<<8) | ('t'<<16) | (' '<<24);
	WavFileHdr.uFmtDataLen = 16;
	WavFileHdr.uWavEncodeTag = 0x01;
	WavFileHdr.uChannels = ply_para.chn;
	WavFileHdr.uSampleRate = ply_para.fs;
	WavFileHdr.uBlockAlign = ply_para.chn*(ply_para.bps/8);
	WavFileHdr.uBitsPerSample = ply_para.bps;//ply_para.bps;//adpcm = 4

	WavFileHdr.uBytesPerSec = ply_para.fs * WavFileHdr.uBlockAlign;

	WavFileHdr.uDataFcc = ('d'<<0) | ('a'<<8) | ('t'<<16) | ('a'<<24);
	WavFileHdr.uSampDataSize = USBD_VIRTUAL_DEST_FILE_SIZE - sizeof(WavFileHdr);
	__log("%s %d %s\n", __FILE__, __LINE__, __func__);

	virtual_media_thread_sleep = esKRNL_SemCreate(0);	
	p_hdl_virtual = eLIBs_fopen("b:\\USBD\\virtual", "wb");
	if(p_hdl_virtual == NULL)
	{
		__log("%s %d %s\n", __FILE__, __LINE__, __func__);
		__wrn(" virtual cannot be open !\n");
		return EPDK_FAIL;		
	} 
	__log("%s %d %s\n", __FILE__, __LINE__, __func__);
	RecMemTaskPrio = esKRNL_TCreate(audio_record_thread, 0, 0x800, (0x00 | 0x3));
	if(!RecMemTaskPrio)
	{
		__err("audio_rec_mem Create fail!!!!!!");
	}
	return 0;
}
#endif

__s32 app_root_win_proc(__gui_msg_t *msg)
{
	__msg("app_root_win_proc msg->id=%d, msg->h_deswin=%x, msg->dwAddData1=%d, msg->dwAddData2=%d\n"
		,msg->id, msg->h_deswin, msg->dwAddData1, msg->dwAddData2);
	switch(msg->id)
	{
		case GUI_MSG_CREATE:
		{
			root_para_t *root_para;
			root_ctrl_t   *root_ctrl;

			root_para = esMEMS_Balloc(sizeof(root_para_t));
			if(!root_para)
			{
				return EPDK_FAIL;
			}
			eLIBs_memset(root_para, 0, sizeof(root_para_t));

			root_ctrl = esMEMS_Balloc(sizeof(root_ctrl_t));
			if(!root_ctrl)
			{
				esMEMS_Bfree(root_para, sizeof(root_para_t));
				return EPDK_FAIL;
			}

			eLIBs_memset(root_ctrl, 0, sizeof(root_ctrl_t));

			root_para->h_parent		= msg->h_deswin;
			root_para->font			= SWFFont;
			root_para->root_type		= RAT_UNKNOWN;
			root_ctrl->h_app_home		= app_home_create(root_para);
			__msg("root_ctrl->h_app_home = %x\n", root_ctrl->h_app_home);

			GUI_WinSetFocusChild(root_ctrl->h_app_home);

			root_ctrl->root_para = root_para;
			GUI_WinSetAddData(msg->h_deswin, (__u32)root_ctrl);

			__root_scene_sem_init();
			//GUI_SetTimer(msg->h_deswin, TEST_WIFI_SIGNAL_ID, 500, NULL);
#ifdef VIRTUAL_DISK_GET_AUDIO_DATA
			if (1)
			{
				static ES_FILE *p_hdl_test = NULL;
				p_hdl_test = eLIBs_fopen("b:\\USBD\\virtual", "wb");
				if(p_hdl_test != NULL)
				{
					eLIBs_fclose(p_hdl_test);
					virtual_disk_audio_init();
				} 
			}
#endif
		}
		return EPDK_OK;
		case GUI_MSG_CLOSE:
		{
			GUI_ManWinDelete(msg->h_deswin);
		}
		return EPDK_OK;
		case GUI_MSG_TIMER:
		{
			return EPDK_OK;
		}
		case GUI_MSG_DESTROY:
		{
			root_para_t *root_para;
			root_ctrl_t   *root_ctrl;

			root_ctrl = (root_ctrl_t *)GUI_WinGetAddData(msg->h_deswin);
			if (!root_ctrl)
			{
				__msg("******err****\n");
				return EPDK_OK;
			}

			root_para = (root_para_t *)root_ctrl->root_para;
			if (!root_para)
			{
				__msg("******err****\n");
				return EPDK_OK;
			}
			esMEMS_Bfree(root_para, sizeof(root_para_t));
			esMEMS_Bfree(root_ctrl, sizeof(root_ctrl_t));

			__root_scene_sem_deinit();
		}
		return EPDK_OK;
		case GUI_MSG_COMMAND:
		{
			app_root_command_proc(msg);
			return EPDK_OK;
		}
		case GUI_MSG_KEY:
			break;
		case GUI_MSG_TOUCH:
		{
			break;
		}
		case DSK_MSG_FS_PART_PLUGOUT:
		{
			if(('D' == msg->dwAddData2)&&('E' == msg->dwAddData2)&&('Z' == msg->dwAddData2))
			{
				__msg("internal disk, not need kill apps, msg->dwAddData1=%d\n", msg->dwAddData2);
				__root_scene_sem_post();
				return EPDK_OK;
			}

			__app_root_broadcast_msg(msg);
			__app_do_async(msg->h_deswin, APP_ROOT_MSG_DO_ASYNC, rat_clear_all_list_by_root, (void*)(msg->dwAddData2));

			return EPDK_OK;
		}		
#ifdef VIRTUAL_DISK_GET_AUDIO_DATA
		case DSK_MSG_USBD_PLUG_IN:				/* usb device plug in */
			__log("%s %d %s\n", __FILE__, __LINE__, __func__);
			virtual_disk_audio_init();
		break;
#endif		

		case DSK_MSG_FS_PART_PLUGIN:
		{
			if(('D' == msg->dwAddData1)&&('E' == msg->dwAddData1)&&('Z' == msg->dwAddData1))
			{
				__msg("internal disk, not need notify home app, msg->dwAddData1=%d\n", msg->dwAddData1);
				return EPDK_OK;
			}

			__app_root_broadcast_msg(msg);
			return EPDK_OK;
		}
		case DSK_MSG_VOLTAGE_CHANGE:
		{
			__app_root_broadcast_msg(msg);
			return EPDK_OK;
		}
		
		case DSK_MSG_UVC_DEVICE_PLUGIN:
		{
			char  winname[256]; 
			root_ctrl_t   *root_ctrl;
			H_WIN root,focus;
			root_para_t *root_para;

			root_ctrl = (root_ctrl_t *)GUI_WinGetAddData(msg->h_deswin);
			root_para = root_ctrl->root_para;

			eLIBs_printf("root scene DSK_MSG_UVC_DEVICE_PLUGIN\n");

			root  = GUI_WinGetHandFromName(APP_ROOT);
			focus = GUI_WinGetFocusChild(root);
			eLIBs_memset(winname, 0, 256);
			GUI_WinGetName(focus, winname);

			if(0 == eLIBs_strcmp(APP_HOME,winname))
			{
				GUI_ManWinDelete(focus);
				root_ctrl->h_app_home = 0;
				root_ctrl->h_app_uvc	= app_uvc_create(root_para);            
				GUI_WinSetFocusChild(root_ctrl->h_app_uvc);			
			}

			return EPDK_OK;
		}

		case DSK_MSG_UVC_DEVICE_PLUGOUT:
		{
			eLIBs_printf("root scene DSK_MSG_UVC_DEVICE_PLUGOUT\n");
			__app_root_broadcast_msg(msg);
			return EPDK_OK;
		}
		case DSK_MSG_TVDAC_PLUGOUT:
		case DSK_MSG_HDMI_PLUGOUT:
		{
			__msg("__app_root_broadcast_msg, msg->dwAddData1=%d\n", msg->dwAddData1);
			__app_root_broadcast_msg(msg);
			return EPDK_OK;
		}
		case APP_ROOT_MSG_DO_ASYNC:
		{
			p_app_root_fun pfun;

			__msg("msg->dwAddData1=%x, msg->dwAddData2=%x\n",	msg->dwAddData1, msg->dwAddData2);

			if(!msg->dwAddData1)
			{
				return EPDK_OK;
			}

			pfun = (p_app_root_fun)(msg->dwAddData1);
			__msg("pfun=%x, msg->dwAddData2=%x\n", pfun, msg->dwAddData2);
			pfun((void*)(msg->dwAddData2));
			return EPDK_OK;
		}
	}

	return GUI_ManWinDefaultProc(msg);
}

__s32 app_root_win_proc_test(__gui_msg_t *msg)
{
	__log("app_root_win_proc_test msg->id=%d, msg->h_deswin=%x, msg->dwAddData1=%d, msg->dwAddData2=%d\n"
		,msg->id, msg->h_deswin, msg->dwAddData1, msg->dwAddData2);
	switch(msg->id)
	{
		case GUI_MSG_CREATE:
		{
			__msg("app_root_win_proc_test GUI_MSG_CREATE\n");
		}
		return EPDK_OK;
		case GUI_MSG_CLOSE:
		{
			GUI_ManWinDelete(msg->h_deswin);
		}
		return EPDK_OK;
		case GUI_MSG_DESTROY:
		{
			__msg("app_root_win_proc_test GUI_MSG_DESTROY\n");
		}
		return EPDK_OK;
		case GUI_MSG_COMMAND:
		{
			__msg("app_root_win_proc_test GUI_MSG_COMMAND\n");

			return EPDK_OK;
		}
		case GUI_MSG_KEY:
		{
			__msg("app_root_win_proc_test GUI_MSG_KEY\n");
			return EPDK_OK;
		}
	}

	return GUI_ManWinDefaultProc(msg);
}


/* 创建根窗口 */
H_WIN app_root_wincreate(Activity *activity)
{
	H_WIN  						hManWin;
	__gui_manwincreate_para_t  	create_info;

	eLIBs_memset(&create_info, 0, sizeof(__gui_manwincreate_para_t));

	create_info.attr            = activity;
	create_info.hParent			= activity_get_root_win(activity) ;
	create_info.hHosting 		= NULL;
	create_info.ManWindowProc   = (__pGUI_WIN_CB)esKRNL_GetCallBack((__pCBK_t)app_root_win_proc);
	create_info.name            = APP_ROOT;
	hManWin 					= GUI_ManWinCreate(&create_info);

	__msg("root win = %x\n", hManWin);

	if(hManWin == NULL)
	{
		__wrn("home: create movie windows failed!\n");
		return NULL;
	}

	return hManWin;
}
