#include "apps.h"
#include "lvgl.h" 
#include "story_init_i.h" 

static lv_task_t *init_low_power_check_task = NULL;
static lv_task_t *init_screen_protect_check_task = NULL;
static lv_task_t *init_auto_poweroff_check_task = NULL;

static void lv_tick_inc_task(void *arg)
{
	while(1)
	{
		esKRNL_TimeDly(2);  
		
		lv_tick_inc(20);
	}
}
static int gesture_recognition(u32 x,u32 y)
{
	return 0;
}
static __s32 tp_hook_cb(__gui_msg_t *msg)
{
	//gesture_recognition();

	GUI_SendTpMsg(msg);

	lv_task_reset(init_screen_protect_check_task); 
	lv_task_reset(init_auto_poweroff_check_task); 
	
	return 0;
}

static __s32 key_hook_cb(__gui_msg_t *msg)
{
	//esKRNL_QPost(tp_msg, msg);
	lv_task_reset(init_screen_protect_check_task); 
	lv_task_reset(init_auto_poweroff_check_task); 

	return 0;
}





/* desktop msg hook */
static __s32 init_hook_cb(__gui_msg_t *msg)
{
	//esKRNL_QPost(tp_msg, msg);
	static lv_obj_t *msgb = NULL;
	__log("msg id = %d,part = %c\n",msg->id,msg->dwAddData2);
	if(msg->id == 8469)
	{
		//if(strcmp(msg->dwAddData2,'F')==0)
		{
			//if(msgb!= NULL)lv_obj_del(msgb);
			//msgb = message_box_win( lv_scr_act(),"message","TF plugin","ok","cancel");
			lv_obj_t *mbox = lv_mbox_create(lv_scr_act(),NULL);
				   static const char * mbox_btns[] = {"ok", "cancel",""};
				lv_mbox_add_btns(mbox,mbox_btns);
				lv_mbox_set_text(mbox,"USB plugin");
		}
	}
		if(msg->id == 8487)
	{
		if(strcmp(msg->dwAddData2,'F')==0)
		{
		
			//if(msgb!= NULL)lv_obj_del(msgb);
			//message_box_win( lv_scr_act(),"message","TF plugout","ok","cancel");
			lv_obj_t *mbox = lv_mbox_create(lv_scr_act(),NULL);
				   static const char * mbox_btns[] = {"ok", "cancel",""};
				lv_mbox_add_btns(mbox,mbox_btns);
				lv_mbox_set_text(mbox,"TF plugout");
				
		}
				if(strcmp(msg->dwAddData2,'E')==0)
		{
		
			//if(msgb!= NULL)lv_obj_del(msgb);
			//message_box_win( lv_scr_act(),"message","TF plugout","ok","cancel");
			lv_obj_t *mbox = lv_mbox_create(lv_scr_act(),NULL);
				   static const char * mbox_btns[] = {"ok", "cancel",""};
				lv_mbox_add_btns(mbox,mbox_btns);
				lv_mbox_set_text(mbox,"E: plugout");
				
		}
	}
				if(msg->id == 8486)
	{
		if(strcmp(msg->dwAddData2,'F')==0)
		{
		
			//if(msgb!= NULL)lv_obj_del(msgb);
			//message_box_win( lv_scr_act(),"message","TF plugout","ok","cancel");
			lv_obj_t *mbox = lv_mbox_create(lv_scr_act(),NULL);
				   static const char * mbox_btns[] = {"ok", "cancel",""};
				lv_mbox_add_btns(mbox,mbox_btns);
				lv_mbox_set_text(mbox,"TF plugin");
				
		}
				if(strcmp(msg->dwAddData2,'E')==0)
		{
		
			//if(msgb!= NULL)lv_obj_del(msgb);
			//message_box_win( lv_scr_act(),"message","TF plugout","ok","cancel");
			lv_obj_t *mbox = lv_mbox_create(lv_scr_act(),NULL);
				   static const char * mbox_btns[] = {"ok", "cancel",""};
				lv_mbox_add_btns(mbox,mbox_btns);
				lv_mbox_set_text(mbox,"E: plugin");
				
		}
	}
	if(msg->id == 8470)
	{
		if(strcmp(msg->dwAddData2,'F')==0)
		{
		
			//if(msgb!= NULL)lv_obj_del(msgb);
			//message_box_win( lv_scr_act(),"message","TF plugout","ok","cancel");
			lv_obj_t *mbox = lv_mbox_create(lv_scr_act(),NULL);
				   static const char * mbox_btns[] = {"ok", "cancel",""};
				lv_mbox_add_btns(mbox,mbox_btns);
				lv_mbox_set_text(mbox,"TF plugin");
				
		}
			//	if(strcmp(msg->dwAddData2,'E')==0)
		{
		
			//if(msgb!= NULL)lv_obj_del(msgb);
			//message_box_win( lv_scr_act(),"message","TF plugout","ok","cancel");
			lv_obj_t *mbox = lv_mbox_create(lv_scr_act(),NULL);
				   static const char * mbox_btns[] = {"ok", "cancel",""};
				lv_mbox_add_btns(mbox,mbox_btns);
				lv_mbox_set_text(mbox,"E: plugin");
				
		}
	}

	APP_BroadcastMsg(msg);
	
	return 0;
}

void init_low_power_check(lv_task_cb_t *arg)
{
	__bool status;
	if(dsk_power_is_low() == EPDK_TRUE)
	{
		lv_task_del(init_low_power_check_task);
		APP_Destroy_all();
	}
}
void init_screen_protect_check(lv_task_cb_t *arg)
{

}
void init_auto_poweroff_check(lv_task_cb_t *arg)
{

}



__s32 res_init(void)
{
	__memit_hook_t  emit_hook;

	esDEV_Plugin("\\drv\\audio.drv", 0, 0, 1);
	esDEV_Plugin("\\drv\\touchpanel.drv", 0, 0, 1);

	lv_msg_emit_init(); 
	emit_hook.key_hook		= key_hook_cb;
	emit_hook.tp_hook		= tp_hook_cb;
	//emit_hook.init_hook	    = init_hook_cb;
	lv_msg_emit_register_hook(&emit_hook); 

	esKRNL_TCreate(lv_tick_inc_task, NULL, 0x1000, KRNL_priolevel1);

	//init_low_power_check_task = lv_task_create(init_low_power_check, 10000, LV_TASK_PRIO_LOW, NULL);
	//init_screen_protect_check_task = lv_task_create(init_screen_protect_check, 50000, LV_TASK_PRIO_LOW, NULL);
	//init_auto_poweroff_check_task = lv_task_create(init_auto_poweroff_check, 100, LV_TASK_PRIO_LOW, NULL);
	
	//lv_font_ttf_init();
	lv_font_sft_init();

	//dsk_theme_init(THEME_DIR);
	TTF_Init();
	rat_init();
	dsk_reg_init_para();
	return EPDK_OK;
}

__s32 res_uninit(void)
{
//	lv_font_sft_uninit();
	return EPDK_OK;
}






