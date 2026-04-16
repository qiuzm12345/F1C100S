/*
**************************************************************************************************************
*											         ePDK
*						            the Easy Portable/Player Develop Kits
*									           desktop system
*
*						        	 (c) Copyright 2007-2010, ANDY, China
*											 All Rights Reserved
*
* File    	: main_menu.c
* By      	: Andy.zhang
* Func		: desk main thread
* Version	: v1.0
* ============================================================================================================
* 2009-7-20 8:51:52  andy.zhang  create this file, implements the fundemental interface;
**************************************************************************************************************
*/

#include "app_home_i.h"
#include "main_menu.h"

static __s32 main_menu_timmer_id = 11;

enum
{
	MMENU_PAINT_ALL,
	MMENU_PAINT_ITEM
};

typedef struct tag_res_id_t
{
	__s32 lang_id;
	__s32 unfocus_bmp_id;
	__s32 focus_bmp_id;
}mm_res_id_t;

typedef struct tag_mmenu_attr
{
	HTHEME focus_bmp[MAX_ITEM_NUM];
	HTHEME unfocus_bmp[MAX_ITEM_NUM];
	char item_str[MAX_ITEM_NUM][128];

	__s32 first_item;
	__s32 focus_item;
	__s32 last_item;
	__s32 item_nr;//总个数
	__s32 item_per_screen;//一屏显示的个数
	__s32 item_w;
	__s8	  paint_flag;
	__s32 focus_txt_color;
	__s32 unfocus_txt_color;
	GUI_FONT *font;
	H_LYR	layer;
	__bool  res_init;

}mmenu_attr_t;
typedef struct home_ui_para_s
{
	 GUI_RECT home_ui[8];
}home_ui_para_t;

static home_ui_para_t ui_home_para =
{
	{
		{0,0,199,239},
		{200,0,399,239},
		{400,0,599,239},
		{600,0,799,239},

		{0,240,199,479},
		{200,240,399,479},
		{400,240,599,479},
		{600,240,799,479},
	},
};

static mm_res_id_t uipara_400_240[] =
{
	{STRING_HOME_FM, ID_HOME_MAIN_FFM_LOSE_BMP, ID_HOME_MAIN_FM_FOCUS_BMP},
	{STRING_HOME_RECORD, ID_HOME_MAIN_RECORD_LOSE_BMP, ID_HOME_MAIN_RECORD_FOCUS_BMP},
	{STRING_HOME_MOVIE, ID_HOME_MAIN_MOVIE_LOSE_BMP, ID_HOME_MAIN_MOVIE_FOCUS_BMP},
	{STRING_HOME_PHOTO, ID_HOME_MAIN_PHOTO_LOSE_BMP, ID_HOME_MAIN_PHOTO_FOCUS_BMP},
	{STRING_HOME_MUSIC, ID_HOME_MAIN_MUSIC_LOSE_BMP, ID_HOME_MAIN_MUSIC_FOCUS_BMP},
	{STRING_HOME_EBOOK, ID_HOME_MAIN_EBOOK_LOSE_BMP, ID_HOME_MAIN_EBOOK_FOCUS_BMP},
	{STRING_HOME_OTHERS, ID_HOME_MAIN_OTHERS_LOSE_BMP, ID_HOME_MAIN_OTHERS_FOCUS_BMP},
	{STRING_HOME_WIFI, ID_HOME_MAIN_MANGER_LOSE_BMP, ID_HOME_MAIN_MANGER_FOCUS_BMP},
};

static mm_res_id_t uipara_480_272[] =
{
	{STRING_HOME_FM, ID_HOME_MAIN_FFM_LOSE_BMP, ID_HOME_MAIN_FM_FOCUS_BMP},
	{STRING_HOME_RECORD, ID_HOME_MAIN_RECORD_LOSE_BMP, ID_HOME_MAIN_RECORD_FOCUS_BMP},
	{STRING_HOME_MOVIE, ID_HOME_MAIN_MOVIE_LOSE_BMP, ID_HOME_MAIN_MOVIE_FOCUS_BMP},
	{STRING_HOME_PHOTO, ID_HOME_MAIN_PHOTO_LOSE_BMP, ID_HOME_MAIN_PHOTO_FOCUS_BMP},
	{STRING_HOME_MUSIC, ID_HOME_MAIN_MUSIC_LOSE_BMP, ID_HOME_MAIN_MUSIC_FOCUS_BMP},
	{STRING_HOME_EBOOK, ID_HOME_MAIN_EBOOK_LOSE_BMP, ID_HOME_MAIN_EBOOK_FOCUS_BMP},
	{STRING_HOME_OTHERS, ID_HOME_MAIN_OTHERS_LOSE_BMP, ID_HOME_MAIN_OTHERS_FOCUS_BMP},
	{STRING_HOME_WIFI, ID_HOME_MAIN_MANGER_LOSE_BMP, ID_HOME_MAIN_MANGER_FOCUS_BMP},
};

static mm_res_id_t* main_get_ui_para(__s32 rotate)
{
	__s32           screen_width;
	__s32 			screen_height;

	dsk_display_get_size(&screen_width, &screen_height);
	switch(rotate)
	{
		case GUI_SCNDIR_NORMAL:
		case GUI_SCNDIR_ROTATE180:
		{
			if((screen_width == 400 )&&( screen_height == 240))
				return uipara_400_240;
			else if((screen_width == 480 )&&( screen_height == 272))
				return uipara_480_272;

		}
		case GUI_SCNDIR_ROTATE90:
		case GUI_SCNDIR_ROTATE270:

		break;
	}

	return uipara_400_240;
}

static __s32 main_unfocus_id[]=
{
	 ID_HOME_MAIN_FFM_LOSE_BMP,
	 ID_HOME_MAIN_RECORD_LOSE_BMP,
	 ID_HOME_MAIN_MOVIE_LOSE_BMP,
	 ID_HOME_MAIN_PHOTO_LOSE_BMP,
	 ID_HOME_MAIN_MUSIC_LOSE_BMP,
	 ID_HOME_MAIN_EBOOK_LOSE_BMP,
	 ID_HOME_MAIN_OTHERS_LOSE_BMP,
	 ID_HOME_MAIN_MANGER_LOSE_BMP,
};
static __s32 main_focus_id[]=
{
	  ID_HOME_MAIN_FM_FOCUS_BMP,
	  ID_HOME_MAIN_RECORD_FOCUS_BMP,
	  ID_HOME_MAIN_MOVIE_FOCUS_BMP,
	  ID_HOME_MAIN_PHOTO_FOCUS_BMP,
	  ID_HOME_MAIN_MUSIC_FOCUS_BMP,
	  ID_HOME_MAIN_EBOOK_FOCUS_BMP,
	  ID_HOME_MAIN_OTHERS_FOCUS_BMP,
	  ID_HOME_MAIN_MANGER_FOCUS_BMP,
};
static __s32 home_lang_id[]=
{
	STRING_HOME_FM,
	STRING_HOME_RECORD,
	STRING_HOME_MOVIE,
	STRING_HOME_PHOTO,
	STRING_HOME_MUSIC,
	STRING_HOME_EBOOK,
	STRING_HOME_SETTING,
	STRING_HOME_WIFI,
};

/*
	申请资源
*/
static __s32 init_mmenu_res(mmenu_attr_t *mmenu_attr)
{
	__u32 	i;
	home_uipara_t* home_ui_para;
	mm_res_id_t* main_ui_para;

	if(EPDK_TRUE == mmenu_attr->res_init)
	{
		return EPDK_OK;
	}

	home_ui_para = home_get_ui_para(GUI_GetScnDir());
	if(!home_ui_para)
	{
		__err("home_ui_para is null..\n");
		return EPDK_FAIL;
	}

	main_ui_para = main_get_ui_para(GUI_GetScnDir());
	if(!main_ui_para)
	{
		__err("main_ui_para is null...\n");
		return EPDK_FAIL;
	}

	mmenu_attr->item_nr = 8;

	for(i = 0; i < mmenu_attr->item_nr; i++)
	{
		mmenu_attr->unfocus_bmp[i] = dsk_theme_open(main_unfocus_id[i]);
		mmenu_attr->focus_bmp[i] = dsk_theme_open(main_focus_id[i]);
	}

	mmenu_attr->res_init = EPDK_TRUE;

	return EPDK_OK;
}

/*
	释放资源
*/
static __s32 uninit_mmenu_res(mmenu_attr_t *mmenu_attr)
{
	__u32 	i;

	if(EPDK_FALSE == mmenu_attr->res_init)
	{
		return EPDK_OK;
	}

	for (i=0; i<mmenu_attr->item_nr; i++)
	{
		dsk_theme_close(mmenu_attr->unfocus_bmp[i]);
		dsk_theme_close(mmenu_attr->focus_bmp[i]);
	}

	mmenu_attr->res_init = EPDK_FALSE;

	return EPDK_OK;
}

static void paint_mmain_item_ex(mmenu_attr_t *mmenu_attr, __s32 index , __s32 bfocus)
{
	GUI_RECT gui_rect;
	void* pbmp;
	__s32 bmp_x;
	__s32 bmp_y;
	home_uipara_t* home_ui_para;
	mm_res_id_t* main_ui_para;
	char string_lang[128]={0};

	if(mmenu_attr->res_init != EPDK_TRUE)
	{
		init_mmenu_res(mmenu_attr);
	}
	home_ui_para = home_get_ui_para(GUI_GetScnDir());
	if(!home_ui_para)
	{
		__err("home_ui_para is null..\n");
		return ;
	}

	main_ui_para = main_get_ui_para(GUI_GetScnDir());
	if(!main_ui_para)
	{
		__err("main_ui_para is null...\n");
		return ;
	}

	if (index < 0|| index >= mmenu_attr->item_nr)
	{
		__err("invalid para...\n");
		return ;
	}
	GUI_LyrWinSel(mmenu_attr->layer);
	GUI_SetFont(mmenu_attr->font);
	GUI_UC_SetEncodeUTF8();
	GUI_SetBkColor(0);

	GUI_SetDrawMode(GUI_DRAWMODE_NORMAL);
	if(bfocus)
	{
		pbmp = dsk_theme_hdl2buf(mmenu_attr->focus_bmp[index]);
	}
	else
	{
		pbmp = dsk_theme_hdl2buf(mmenu_attr->unfocus_bmp[index]);
	}

	if(NULL == pbmp)
	{
		__msg("dsk_theme_hdl2buf fail\n");
		return ;
	}

	//draw bmp
	bmp_x = ui_home_para.home_ui[index].x0+69;//..gui_rect.x0+(home_ui_para->max_main_bmp_width-bmp_width)/2;
	bmp_y = ui_home_para.home_ui[index].y0+74;//..gui_rect.y0+(home_ui_para->max_main_bmp_height-bmp_height)/2;
	GUI_BMP_Draw(pbmp,bmp_x, bmp_y);

	//draw text
	if(bfocus)
	{
		GUI_SetColor(GUI_YELLOW);
	}
	else
	{
		GUI_SetColor(GUI_WHITE);
	}
	gui_rect.x0 = ui_home_para.home_ui[index].x0+69;
	gui_rect.y0 = ui_home_para.home_ui[index].y0+74+72+15;
	gui_rect.x1 = ui_home_para.home_ui[index].x0+69+72;
	gui_rect.y1 = ui_home_para.home_ui[index].y0+74+72+15+40;
	GUI_ClearRect(gui_rect.x0,gui_rect.y0,gui_rect.x1,gui_rect.y1);
	dsk_langres_get_menu_text(home_lang_id[index], string_lang, 128);
	GUI_DispStringInRect(string_lang, &gui_rect, GUI_TA_HCENTER|GUI_TA_VCENTER);
}

static void paint_mmain_item_all(mmenu_attr_t *mmenu_attr)
{
	__s32 i;

	for(i=0; i < mmenu_attr->item_nr; i++)
	{
		if (i == mmenu_attr->focus_item)
		{
			paint_mmain_item_ex(mmenu_attr, i, 1);
		}
		else
		{
			paint_mmain_item_ex(mmenu_attr, i, 0);
		}
	}
}

static __s32  mmenu_key_proc(__gui_msg_t *msg)
{
	static __s32 last_key = -1;
	mmenu_attr_t *mmenu_attr;

	mmenu_attr = (mmenu_attr_t *)GUI_WinGetAddData(msg->h_deswin);
	if (!mmenu_attr)
	{
		__err("invalid para...\n");
		return EPDK_FAIL;
	}

	if (KEY_UP_ACTION == msg->dwAddData2)
	{
		if (GUI_MSG_KEY_ENTER == last_key)
		{
			main_cmd2parent(msg->h_deswin, ID_OP_SUB_ENTER, mmenu_attr->focus_item, mmenu_attr->first_item);
		}

		switch( msg->dwAddData1 )
		{
			case GUI_MSG_KEY_VADD:
			{
				mmenu_attr->last_item	= mmenu_attr->focus_item;
				paint_mmain_item_ex(mmenu_attr, mmenu_attr->last_item, 0);
				mmenu_attr->focus_item -- ;
				if(mmenu_attr->focus_item < 0)
				{
					mmenu_attr->focus_item	= mmenu_attr->item_nr - 1;
				}
				paint_mmain_item_ex(mmenu_attr, mmenu_attr->focus_item, 1);
			}
			break;
			case GUI_MSG_KEY_VDEC:
			{
				mmenu_attr->last_item = mmenu_attr->focus_item;
				paint_mmain_item_ex(mmenu_attr, mmenu_attr->last_item, 0);
				mmenu_attr->focus_item ++ ;
				if(mmenu_attr->focus_item > mmenu_attr->item_nr - 1)
				{
					mmenu_attr->focus_item = 0;
				}
				paint_mmain_item_ex(mmenu_attr, mmenu_attr->focus_item, 1);
			}
			break;
			default:
				break;
		}
	}
	else
	{
		switch( msg->dwAddData1 )
		{
			case GUI_MSG_KEY_LEFT:
			case GUI_MSG_KEY_LONGLEFT:
			{
				mmenu_attr->last_item	= mmenu_attr->focus_item;
				paint_mmain_item_ex(mmenu_attr, mmenu_attr->last_item, 0);
				mmenu_attr->focus_item -- ;
				if(mmenu_attr->focus_item < 0)
				{
					mmenu_attr->focus_item	= mmenu_attr->item_nr-1;
				}
				paint_mmain_item_ex(mmenu_attr, mmenu_attr->focus_item, 1);
			}
			break;
			case GUI_MSG_KEY_RIGHT:
			case GUI_MSG_KEY_LONGRIGHT:
			{
				mmenu_attr->last_item = mmenu_attr->focus_item;
				paint_mmain_item_ex(mmenu_attr, mmenu_attr->last_item, 0);
				mmenu_attr->focus_item ++ ;
				if(mmenu_attr->focus_item > mmenu_attr->item_nr-1)
				{
					mmenu_attr->focus_item = 0;
				}
				paint_mmain_item_ex(mmenu_attr, mmenu_attr->focus_item, 1);
			}
			break;
			case GUI_MSG_KEY_UP:
			case GUI_MSG_KEY_LONGUP:
			{
				mmenu_attr->last_item = mmenu_attr->focus_item;
				paint_mmain_item_ex(mmenu_attr, mmenu_attr->last_item, 0);
				mmenu_attr->focus_item -= 4;
				if(mmenu_attr->focus_item < 0)
				{
					mmenu_attr->focus_item += mmenu_attr->item_nr;
				}
				paint_mmain_item_ex(mmenu_attr, mmenu_attr->focus_item, 1);
			}
			break;
			case GUI_MSG_KEY_DOWN:
			case GUI_MSG_KEY_LONGDOWN:
			{
				mmenu_attr->last_item = mmenu_attr->focus_item;
				paint_mmain_item_ex(mmenu_attr, mmenu_attr->last_item, 0);
				mmenu_attr->focus_item += 4 ;
				if(mmenu_attr->focus_item > mmenu_attr->item_nr-1)
				{
					mmenu_attr->focus_item -= mmenu_attr->item_nr;
				}
				paint_mmain_item_ex(mmenu_attr, mmenu_attr->focus_item, 1);
			}
			break;
			case GUI_MSG_KEY_LONGVADD:
			{
				dsk_volume_inc();
				break;
			}
			case GUI_MSG_KEY_LONGVDEC:
			{
				dsk_volume_dec();
				break;
			}
			case GUI_MSG_KEY_ESCAPE:
			{
				__disp_output_type_t outType;
				break;
				outType		= dsk_display_get_output_type();
				__log("outType = 0x%x\n",outType);
				dsk_display_off();
				esKRNL_TimeDly(30);
				if(DISP_OUTPUT_TYPE_LCD == outType)
				{
					dsk_display_on(DISP_OUTPUT_TYPE_TV);
				}
				if(DISP_OUTPUT_TYPE_TV == outType)
				{
					dsk_display_on(DISP_OUTPUT_TYPE_LCD);
				}
				break;
			}
		}
	}

	if (KEY_UP_ACTION == msg->dwAddData2)
	{
		last_key = -1;
	}
	else
	{
		last_key = msg->dwAddData1;
	}

	return EPDK_OK;
}

static void get_touch_mmenu_index_by_rect(__s32 x,__s32 y,mmenu_attr_t *mmenu_attr,H_WIN cur_win)
{
	__s32 i;

	for(i = 0;i<8;i++)
	{
		if((x>ui_home_para.home_ui[i].x0&&x<ui_home_para.home_ui[i].x1)&&(y>ui_home_para.home_ui[i].y0&&y<ui_home_para.home_ui[i].y1))
		{
			mmenu_attr->last_item = mmenu_attr->focus_item;
			paint_mmain_item_ex(mmenu_attr,mmenu_attr->last_item,0);
			mmenu_attr->focus_item = i;
			paint_mmain_item_ex(mmenu_attr,mmenu_attr->focus_item,1);
			break;
		}
	}
}

static __s32 mmenu_touch_proc(__gui_msg_t *msg)
{
	__s32 x = 0, y = 0;

	mmenu_attr_t *mmenu_attr;
	mmenu_attr = (mmenu_attr_t *)GUI_WinGetAddData(msg->h_deswin);

	x = LOSWORD(msg->dwAddData2);
	y = HISWORD(msg->dwAddData2);
	switch(msg->dwAddData1)
	{
		case 128://GUI_MSG_TOUCH_DOWN:
		{
			if (GUI_WinGetCaptureWin() != msg->h_deswin)				// 设置capture
			{
				GUI_WinSetCaptureWin(msg->h_deswin);
			}
			get_touch_mmenu_index_by_rect(x,y,mmenu_attr,msg->h_deswin);
			break;
		}
		case 129://GUI_MSG_TOUCH_UP:
		{
			if(GUI_WinGetCaptureWin() == msg->h_deswin)
			{
				GUI_WinReleaseCapture();
			}
			main_cmd2parent(msg->h_deswin, ID_OP_SUB_ENTER, mmenu_attr->focus_item, 0);
			break;
		}
		default:
		{
			break;
		}
	}
	return EPDK_OK;
}

static __s32 _main_menu_Proc(__gui_msg_t *msg)
{
	home_uipara_t* home_ui_para;

	home_ui_para = home_get_ui_para(GUI_GetScnDir());
	if(!home_ui_para)
	{
		__err("home_ui_para is null..\n");
		return EPDK_FAIL;
	}

	__msg("_main_menu_Proc msg->id=%d, msg->h_deswin=%x, msg->dwAddData1=%d, msg->dwAddData2=%d\n"
		,msg->id, msg->h_deswin, msg->dwAddData1, msg->dwAddData2);
	switch(msg->id)
	{
		case GUI_MSG_CREATE:
		{
			mmenu_attr_t *mmenu_attr;
			mmenu_para_t *mmenu_para;

			mmenu_para = (mmenu_para_t *)GUI_WinGetAttr(msg->h_deswin);
			mmenu_attr = (mmenu_attr_t *)esMEMS_Balloc(sizeof(mmenu_attr_t));
			if(!mmenu_attr)
			{
				return EPDK_FAIL;
			}
			eLIBs_memset((void *)mmenu_attr, 0, sizeof(mmenu_attr));
			init_mmenu_res(mmenu_attr);

			mmenu_attr->font = mmenu_para->mmenu_font;
			mmenu_attr->layer = mmenu_para->layer;
			mmenu_attr->item_w = home_ui_para->item_width;
			mmenu_attr->focus_item = mmenu_para->focus_id;
			mmenu_attr->first_item = 0;
			mmenu_attr->focus_txt_color = APP_COLOR_YELLOW;
			mmenu_attr->unfocus_txt_color = APP_COLOR_WHITE;
			mmenu_attr->res_init = EPDK_FALSE;

			GUI_WinSetAddData(msg->h_deswin, (__s32)mmenu_attr);
			GUI_LyrWinSetSta(mmenu_attr->layer, GUI_LYRWIN_STA_ON);

			paint_mmain_item_all(mmenu_attr);
		}
		return EPDK_OK;
		case GUI_MSG_CLOSE:
		{
			GUI_FrmWinDelete(msg->h_deswin);
		}
		return EPDK_OK;
		case GUI_MSG_DESTROY:
		{
			mmenu_para_t *mmenu_para;
			mmenu_attr_t *mmenu_attr;

			if(GUI_IsTimerInstalled(msg->h_deswin, main_menu_timmer_id))
			{
				GUI_KillTimer(msg->h_deswin, main_menu_timmer_id);
			}

			mmenu_para = (mmenu_para_t *)GUI_WinGetAttr(msg->h_deswin);
			mmenu_attr = (mmenu_attr_t *)GUI_WinGetAddData(msg->h_deswin);
			uninit_mmenu_res(mmenu_attr);

			esMEMS_Bfree(mmenu_attr, sizeof(mmenu_attr_t));
			esMEMS_Bfree(mmenu_para, sizeof(mmenu_para));
		}
		return EPDK_OK;
		case GUI_MSG_PAINT:
		{
			return EPDK_OK;
		}
		case GUI_MSG_KEY:
		{
			mmenu_key_proc(msg);
			return EPDK_OK;
		}
		case GUI_MSG_TOUCH:
		{
			mmenu_touch_proc(msg);
			return EPDK_OK;
		}
		case GUI_MSG_TIMER:
		{
			__msg("main_menu_proc, GUI_MSG_TIMER\n");
			return EPDK_OK;
		}
		case GUI_MSG_COMMAND:
		{
			return EPDK_OK;
		}
		case GUI_MSG_WIN_WAKEUP:
			return EPDK_OK;
	}

	return GUI_FrmWinDefaultProc(msg);
}

__s32 main_menu_win_create(H_WIN h_parent, mmenu_para_t *para)
{
	__gui_framewincreate_para_t framewin_para;
	mmenu_para_t *mmenu_para;
	FB fb;

	GUI_LyrWinGetFB(para->layer, &fb);

	mmenu_para = (mmenu_para_t *)esMEMS_Balloc(sizeof(mmenu_para_t));
	if(!mmenu_para)
	{
		return EPDK_FAIL;
	}
	eLIBs_memset((void*)mmenu_para, 0, sizeof(mmenu_para_t));
	mmenu_para->mmenu_font = para->mmenu_font;
	mmenu_para->layer = para->layer;
	mmenu_para->focus_id = para->focus_id;

	eLIBs_memset(&framewin_para, 0, sizeof(__gui_framewincreate_para_t));
	framewin_para.name =	"main_menu_win",
	framewin_para.dwExStyle = WS_EX_NONE;
	framewin_para.dwStyle = WS_NONE|WS_VISIBLE;
	framewin_para.spCaption =  NULL;
	framewin_para.hOwner	= NULL;
	framewin_para.id         = MAIN_MENU_ID;
	framewin_para.hHosting = h_parent;
	framewin_para.FrameWinProc = (__pGUI_WIN_CB)esKRNL_GetCallBack((__pCBK_t)_main_menu_Proc);
	framewin_para.rect.x =0;
	framewin_para.rect.y = 0;
	framewin_para.rect.width= fb.size.width;
	framewin_para.rect.height = fb.size.height;
	framewin_para.BkColor.alpha =  0;
	framewin_para.BkColor.red = 0;
	framewin_para.BkColor.green = 0;
	framewin_para.BkColor.blue = 0;
	framewin_para.attr =  (void *)mmenu_para;
	framewin_para.hLayer = para->layer;

	return (GUI_FrmWinCreate(&framewin_para));
}
void main_menu_win_paint_all(H_WIN hwin)
{
	mmenu_attr_t * mmenu_attr = (mmenu_attr_t *)GUI_WinGetAddData(hwin);
	if(mmenu_attr)
	{
		GUI_LyrWinSel(mmenu_attr->layer);
		paint_mmain_item_all(mmenu_attr);
	}
}

void main_menu_win_delete(H_WIN mm_win)
{
	GUI_FrmWinDelete(mm_win);
}

void main_menu_res_uninit(H_WIN hwin)
{
	mmenu_attr_t * mmenu_attr = (mmenu_attr_t *)GUI_WinGetAddData(hwin);

	if(mmenu_attr)
	{
		uninit_mmenu_res(mmenu_attr);
	}
}

void main_menu_res_init(H_WIN hwin)
{
	mmenu_attr_t * mmenu_attr = (mmenu_attr_t *)GUI_WinGetAddData(hwin);

	if(mmenu_attr)
	{
		init_mmenu_res(mmenu_attr);
	}
}

#if 0
static __u32 seedtbl[]=
	{ 16381163, 902867507, 703006358, 825601098, 702943101, 600362569, 824180876, 928050656,
	 500242512, 600364801, 928023969, 680398149, 672661988, 825601527, 825601527, 825613410,
	 823090756, 526599359,   8342805, 631233585, 302865607, 926952182, 232272027, 824145274,
	 926933440, 919200125, 631206441, 631245671, 726297021, 726289272,  85829891, 631270516,
	 726269366, 727066702, 726269355, 750013275, 726212604, 672729451,  85809036, 825660596,
	 417735750,  18473775, 631290206};
static __u8         index = 0;
static __u32        ramdomcnt = 15;          /* used by ramdom function              */
static __u32        ramdomseed = 16;

static __u32 my_random(__u32 max)
{
	__u32 ret;

	if(index > sizeof(seedtbl)/sizeof(seedtbl[0]))
	{
		index = 0;
	}
	ramdomcnt = ramdomcnt * 29 + 314;

	ramdomseed += ramdomcnt;

	ret = ramdomcnt;

	ret = ret + seedtbl[index++];

	ret = ret - (ret / max) * max;

	return ret;
}
#endif

