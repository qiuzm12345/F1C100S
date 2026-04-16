#include "epdk.h"
#include <stdlib.h>

#include "lvgl.h"
#include "sfte.h" 


#define FONT_SIZE  16+4
#define malloc(x)	esMEMS_Malloc(0, x)


static SFTE_Face face;
static u8* dst_buffer;
static u32 baseline ;

static void copy_bitmap(SFTE_Bitmap *bitmap, __s32  x, __s32 y)
{
	if(0)//show bitmap
	{
		int i,j,k;
		
		const uint8_t *src = bitmap->buffer;
		for(i=0;i<bitmap->rows;i++)
		{
			for(j=0;j<bitmap->pitch;j++)
			{
				u8 n = *src++;
				for(k=7;k>=0;k--)
				{
					if(((n)&1<<k?1:0) == 1)
					{
						eLIBs_printf("*");
					}
					else
					{
						eLIBs_printf("-");
					}
				}  
			}
			eLIBs_printf("\n");
		}
	}

	int i;
    const uint8_t *src;
	u8* dst = dst_buffer;
	src = bitmap->buffer;
	dst = dst+(bitmap->pitch)*y;
	memset(dst_buffer,0,FONT_SIZE*FONT_SIZE);
	for(i=0;i<bitmap->rows;i++)
	{
		memcpy(dst,src,bitmap->pitch);
		src+=bitmap->pitch;
		dst+=(bitmap->pitch);
	}
	return ;
}




static const uint8_t * __user_font_get_bitmap(const lv_font_t * font, uint32_t unicode_letter) {
	u32 error ;
	error = SFTE_Get_Glyph(face,unicode_letter);

	//pPixel =  ( (SFTE_Face)(GUI_Context.pAFont->Font_EXT.faceHandle))->glyph->bitmap.buffer;
	u32 rows = (face)->glyph->bitmap.rows;
	u32 width = (face)->glyph->bitmap.width;
	u32 pitch = (face)->glyph->bitmap.pitch;
	u32 pixelmode = (face)->glyph->bitmap.pixel_mode;

	//eLIBs_printf("row = %d w = %d pitch = %d mode = %d baseline = %d top = %d left = %d\n",rows,width,pitch,pixelmode,baseline,face->glyph->bitmap_top,face->glyph->bitmap_left);
	copy_bitmap(&face->glyph->bitmap, 0, baseline-face->glyph->bitmap_top);
	return (const uint8_t *)dst_buffer;

	
}

static bool __user_font_get_glyph_dsc(const lv_font_t * font, lv_font_glyph_dsc_t * dsc_out, uint32_t unicode_letter, uint32_t unicode_letter_next) {

	u32 error ;
	error = SFTE_Get_Glyph(face,unicode_letter);
	
	if(error)
		return false;

    dsc_out->adv_w = ((face)->glyph->bitmap.width+2)<(face->glyph->bitmap.pitch*8)?((face)->glyph->bitmap.width+2):(face->glyph->bitmap.pitch*8);//face->glyph->bitmap.pitch*8+face->glyph->bitmap_left;
    dsc_out->box_h = FONT_SIZE;
    dsc_out->box_w = face->glyph->bitmap.pitch*8;
    dsc_out->ofs_x = 0;
    dsc_out->ofs_y = 0;
    dsc_out->bpp   = 1;
	return true;
}


__s32 lv_font_sft_init(void)
{
	__msg("lv_font_sft_init start\n");
	face = SFTE_New_Face("f:\\font16.sft");
	if(face == NULL)
	{
		return -1;
	}
	if (SFTE_Set_Pixel_Sizes(face, 16 ) == -1)
	{
		__wrn("set pixel size fail\n");
		return -1;
	}
	if(SFTE_Get_Index_Table(face) == -1)
	{
		__wrn("get index table fail\n");
		return -1;
	}

	dst_buffer = (uint8_t*)malloc(FONT_SIZE*FONT_SIZE);
	baseline =face->size->metrics.ascender >> 6;
	eLIBs_printf("baseline = %d\n",baseline);

	
    return 0;
}
__s32 lv_font_sft_uninit(void)
{
	if(face != NULL)
	{		
		SFTE_Done_Face(face);
		free(dst_buffer);
		face = NULL;
		dst_buffer = NULL;
	}
    return 0;
}


lv_font_t lv_font_sft = {
    .dsc = NULL,
    .get_glyph_bitmap = __user_font_get_bitmap,//获取点阵
    .get_glyph_dsc = __user_font_get_glyph_dsc,//获取dsc信息
    .line_height = FONT_SIZE,
    .base_line = 0,
};
	
#if 0
	uint8_t lv_origin = (uint8_t)(H_PX * 0.85);
	uint8_t copy_pos = lv_origin - slot->metrics.horiBearingY/64 - 1;
	
	copy_bitmap(&slot->bitmap,copy_pos);


void copy_bitmap(FT_Bitmap*  bitmap,uint8_t copy_pos)
{
    int h_count = H_PX - bitmap->rows;
    memset(lv_bitmap, 0,  H_PX * bitmap->width);
    memcpy(&lv_bitmap[copy_pos * bitmap->width], bitmap->buffer, bitmap->rows*bitmap->width);
}
#endif
