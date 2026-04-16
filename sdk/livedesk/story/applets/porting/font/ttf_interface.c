#include "apps.h"
#include "lvgl.h"
#include "ttf_config.h"

__s32 TTF_Init(void) 
{
	ttf_init_library();
	ttf_reg("f:\\WQYZH.ttf",TTF_NAME1);
	ttf_reg("f:\\wqy-MicroHei.ttf",TTF_NAME2);
//	ttf_reg("f:\\kaiti.ttf",TTF_NAME3);
}

__s32 TTF_UnInit(void)
{
	ttf_destroy_library();
	ttf_unreg(TTF_NAME1);
	ttf_unreg(TTF_NAME2);
}

lv_font_t * TTF_Get_Font(int font_id,int font_size,int font_bpp)
{
	return 	ttf_get_font(font_id,font_size,font_bpp);
}

