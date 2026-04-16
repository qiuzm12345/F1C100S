#ifndef TTF_BASE_H
#define TTF_BASE_H

#include "ttf_config.h"
#include "epdk.h"
#include <stdlib.h>

#include "lvgl.h"

#include "ft2build.h"
#include FT_FREETYPE_H
#include FT_GLYPH_H

#define memset(buf, val, size) eLIBs_memset(buf, val, size)
#define memcpy(dest, src, size)           eLIBs_memcpy(dest, src, size)
#define malloc(x)	esMEMS_Malloc(0, x)
#define free(x) 	esMEMS_Mfree(0, x)


typedef struct ttf_font_list_s
{
	__u16 size;
	__u16 bpp;
	FT_Face face;
	__u8* buffer;
	lv_font_t *font;
	struct ttf_font_list_s*next;
}ttf_font_list_t;

typedef struct
{
	int font_id;//用于区分其他ttf文件
	char* filename;//当前ttf路径
	FT_Face face;//每个ttf文件可以一起用一个face
	__u8* buffer;//每个ttf文件只需要用到一块缓存
	ttf_font_list_t*font_list;//保存所有用到的size对应的lv_font_t
//	lv_font_t *font;
//	int  size;
//	__u8 bpp;
}ttf_font_t;





#endif
