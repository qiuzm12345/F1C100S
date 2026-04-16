//
//

#include "app_uvc.h"

__mp *mod_video_play;	
__u8 mid_video_play;


 __s32 app_video_init(void) 
{    
	mid_video_play = esMODS_MInstall("d:\\mod\\video_play.mod", 0); 
	if(!mid_video_play)
	{
		eLIBs_printf("install video_play mod fail!\n");
		return EPDK_FAIL;
	}
	mod_video_play = esMODS_MOpen(mid_video_play, 1/*UVC*/);
	if(!mod_video_play)
	{
		eLIBs_printf("video_play mod failed!\n");
		return EPDK_FAIL;
	}      
  	return EPDK_OK;
}

 __s32 app_video_exit(void) 
{    
	if(mod_video_play)
	{
		esMODS_MClose(mod_video_play);
	}	
	if(mid_video_play)
	{
		esMODS_MUninstall(mid_video_play);
	}
	
    return EPDK_OK;
}

__s32 app_video_open(void)
{	
	if(mod_video_play)
	{
		return esMODS_MIoctrl(mod_video_play, VIDEO_PLAY_START, 0, 0);
	}	
}


__s32 app_video_close(void)
{
	if(mod_video_play)
	{	
		return esMODS_MIoctrl(mod_video_play, VIDEO_PLAY_STOP, 0, 0);
	}
}

static void app_uvc_sendMsg(H_WIN hWin, __u32 id)
{
	__gui_msg_t sendMsg;

	sendMsg.h_deswin = hWin;
	sendMsg.h_srcwin = NULL;
	sendMsg.id = id;
	sendMsg.dwAddData1 = 0;
	sendMsg.dwAddData2 = 0;
	sendMsg.dwReserved = 0;

	GUI_PostMessage(&sendMsg);
}
void  app_uvc_cmd2parent(H_WIN hwin, __s32 id, __s32 data1, __s32 data2)
{
	__gui_msg_t msg;

	msg.h_deswin = GUI_WinGetParent(hwin);
	msg.h_srcwin = NULL;
	msg.id = GUI_MSG_COMMAND;
	msg.dwAddData1 = MAKELONG(GUI_WinGetItemId(hwin), id);
	msg.dwAddData2 = data1;
	msg.dwReserved = data2;

	GUI_SendNotifyMessage(&msg);
}
static H_LYR uvc_8bpp_layer_create(void)
{
	H_LYR layer = NULL;
	RECT LayerRect = {0,0,400,240};

	FB  fb =
	{
	    {0, 0},                                   					/* size      */
	    {0, 0, 0},                                      			/* buffer    */
	    {FB_TYPE_RGB, {PIXEL_MONO_8BPP, 0, (__rgb_seq_t)0}},   /* fmt       */

	};
	__disp_layer_para_t lstlyr =
	{
		DISP_LAYER_WORK_MODE_PALETTE,
	    0,                                              /* ck_mode   */
	    0,                                              /* alpha_en  */
	    0,                                              /* alpha_val */
	    1,                                              /* pipe      */
	    0xff,                                           /* prio      */
	    {0, 0, 0, 0},                           		/* screen    */
	    {0, 0, 0, 0},                               	/* source    */
	    DISP_LAYER_OUTPUT_CHN_DE_CH1,                   /* channel   */
	   NULL                                            /* fb        */
    };
    __layerwincreate_para_t lyrcreate_info =
    {
        "app_uvc",
      	NULL,
      	GUI_LYRWIN_STA_SUSPEND,
      	GUI_LYRWIN_NORMAL
    };

    fb.size.width			= LayerRect.width;
    fb.size.height			= LayerRect.height;

	lstlyr.src_win.x  		= LayerRect.x;
	lstlyr.src_win.y  		= LayerRect.y;
	lstlyr.src_win.width 	= LayerRect.width;
	lstlyr.src_win.height 	= LayerRect.height;

	lstlyr.scn_win.x		= LayerRect.x;
	lstlyr.scn_win.y		= LayerRect.y;
	lstlyr.scn_win.width  	= LayerRect.width;
	lstlyr.scn_win.height 	= LayerRect.height;

	lstlyr.pipe = 1;
	lstlyr.fb = &fb;
	lyrcreate_info.lyrpara = &lstlyr;

	layer = GUI_LyrWinCreate(&lyrcreate_info);

	if( !layer )
	{
		__err("app bar layer create error !\n");
	}
	return layer;
}

static __s32 app_uvc_on_create(__gui_msg_t *msg)
{
	puvc_ctrl_t puvc_para;

	eLIBs_printf("app_uvc_on_create\n");
			
	puvc_para = (puvc_ctrl_t)GUI_WinGetAttr(msg->h_deswin);

	gscene_bgd_set_state(BGD_STATUS_HIDE);
	gscene_hbar_set_state(HBAR_ST_HIDE);

	puvc_para->layer = uvc_8bpp_layer_create();
	puvc_para->sem = esKRNL_SemCreate(1);

	app_video_init();
	app_video_open();	
	 
	return EPDK_OK;
}
static __s32 app_uvc_on_close(__gui_msg_t *msg)
{
	GUI_ManWinDelete(msg->h_deswin);

	return EPDK_OK;
}
static __s32 app_uvc_on_destory(__gui_msg_t *msg)
{
	puvc_ctrl_t puvc_para;
	__u8 err;

	eLIBs_printf("app_uvc_on_destory\n");

	puvc_para = (puvc_ctrl_t)GUI_WinGetAttr(msg->h_deswin);

	app_video_close();	
	app_video_exit();

	esKRNL_SemDel(puvc_para->sem,OS_DEL_ALWAYS,&err);
	puvc_para->sem = 0;
	GUI_LyrWinDelete(puvc_para->layer);
	puvc_para->layer = 0;

	esMEMS_Bfree(puvc_para, sizeof(uvc_ctrl_t));

	gscene_bgd_set_state(BGD_STATUS_SHOW);
	gscene_hbar_set_state(HBAR_ST_SHOW);


	return EPDK_OK;
}
static __s32 app_uvc_on_restore(__gui_msg_t *msg)
{
    return EPDK_OK;
}

static __s32 app_uvc_on_touch(__gui_msg_t *msg)
{
	puvc_ctrl_t puvc_para;
	puvc_para = (puvc_ctrl_t)GUI_WinGetAttr(msg->h_deswin);
	switch(msg->dwAddData1 )
	{
		case GUI_MSG_TOUCH_DOWN:
			break;
		case GUI_MSG_TOUCH_MOVE:
			break;			
		case GUI_MSG_TOUCH_UP:
			break;			
	}
	
    return EPDK_OK;
}

static __s32 app_uvc_on_timer(__gui_msg_t *msg)
{
	puvc_ctrl_t puvc_para;	    
	puvc_para = (puvc_ctrl_t)GUI_WinGetAttr(msg->h_deswin);
	

    return EPDK_OK;
}


static __s32 app_uvc_on_key(__gui_msg_t *msg)
{
	puvc_ctrl_t puvc_para;
	__u8 err;
	__s32 ret;
	

	puvc_para = (puvc_ctrl_t)GUI_WinGetAttr(msg->h_deswin);

	if (KEY_UP_ACTION == msg->dwAddData2)
	{
		
	}

	return EPDK_OK;
}

static __s32 app_uvc_on_command(__gui_msg_t *msg)
{
	return EPDK_OK;
}

static __s32 _uvc_manager_win_proc(__gui_msg_t *msg)
{
	switch(msg->id)
	{
		case GUI_MSG_CREATE:
			return app_uvc_on_create(msg);
		case GUI_MSG_CLOSE:
			return app_uvc_on_close(msg);
		case GUI_MSG_DESTROY:
			return app_uvc_on_destory(msg);
		case GUI_MSG_KEY:
			app_uvc_on_key(msg);
			break;
		case GUI_MSG_TIMER:
			app_uvc_on_timer(msg);
			break;
		case DSK_MSG_UVC_DEVICE_PLUGOUT:
			eLIBs_printf("uvc DSK_MSG_UVC_DEVICE_PLUGOUT.\n");
			app_uvc_cmd2parent(msg->h_deswin, SWITCH_TO_MMENU, 0, 0);
			break;
			
		case DSK_APP_RESTORE:
			return app_uvc_on_restore(msg);
		case GUI_MSG_TOUCH:
			return app_uvc_on_touch(msg);
			break;
		case GUI_MSG_COMMAND:
			return app_uvc_on_command(msg);		
	}
	return GUI_ManWinDefaultProc(msg);
}

__s32 app_uvc_create(root_para_t  *para)
{
	__gui_manwincreate_para_t 	create_info;
	puvc_ctrl_t				puvc_ctrl = NULL;

	eLIBs_printf("********enter uvc application  root_type %d**************\n", para->root_type);

	esMEMS_Info();
	puvc_ctrl = (puvc_ctrl_t)esMEMS_Balloc(sizeof(uvc_ctrl_t));
	if( puvc_ctrl == NULL )
	{
		__msg("esMEMS_Balloc fail\n");
		return NULL;
	}
	eLIBs_memset(puvc_ctrl, 0, sizeof(uvc_ctrl_t));
	eLIBs_memset(&create_info, 0, sizeof(__gui_manwincreate_para_t));

	puvc_ctrl->pfont = para->font;
	puvc_ctrl->root_type = para->root_type;

	create_info.name            = APP_UVC;
	create_info.hParent         = para->h_parent;
	create_info.ManWindowProc   = (__pGUI_WIN_CB)esKRNL_GetCallBack((__pCBK_t)_uvc_manager_win_proc);
	create_info.attr            = (void*)puvc_ctrl;
	create_info.id				= APP_UVC_ID;
	create_info.hHosting        = NULL;

	eLIBs_printf("app_uvc_create GUI_ManWinCreate\n");
	return(GUI_ManWinCreate(&create_info));
}





