#ifndef TTF_INTERFACE_H
#define TTF_INTERFACE_H
#include "lvgl.h"
#include "ttf_config.h"


__s32 TTF_Init(void);
__s32 TTF_UnInit(void);
lv_font_t * TTF_Get_Font(int font_id,int font_size,int font_bpp);



#endif
