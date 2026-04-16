#include "ttf_base.h"

static ttf_font_t*ttf_fonts[TTF_MAX] = {0};//所有ttf接口
static FT_Library library;//公用library

static const uint8_t* copy_bitmap1(FT_Bitmap *bitmap,uint8_t*dst_buffer,uint32_t size,uint8_t real_bpp,uint8_t dst_bpp)
{
}

static const uint8_t* copy_bitmap2(FT_Bitmap *bitmap,uint8_t*dst_buffer,uint32_t size,uint8_t real_bpp,uint8_t dst_bpp)
{
//	return ( const uint8_t*)dst_buffer;

    int mask = 0;
    switch(dst_bpp)
    {
        case 4:
            mask = 0xf0;
            break;
        case 2:

            mask = 0xc0;
            break;
        case 1:

            mask = 0x80;
             break;
        default:
          
            break;
    }
    if(real_bpp <dst_bpp)//需要转换
    {
       
    }

    uint8_t *src = bitmap->buffer;//获取数据
    uint32_t src_size = bitmap->width*bitmap->rows;

    uint8_t *dst = dst_buffer;
    memset(dst,0,DEFAULT_FONT_SIZE*DEFAULT_FONT_SIZE);//以最大字形大小清零
	int cnt=0,cnt1 = 0,cnt2=0;
	int i,j;
    // convert to bpp format
    #if 1
    for ( j = 0; j < src_size*dst_bpp/8; ++j)//以字节为单位遍历
    {
        for ( i = 0; i < 8; i += dst_bpp)//移动mask后的位置
        {
            const bool ok = ((uint32_t)(src - bitmap->buffer) < src_size);//检查指针还在范围内
            const uint8_t val = (ok?*src:0);
            *dst |= ((val & mask) >> i);
            if (ok)
            {
                ++src; // 获取下一个字节
                cnt1++;
            }
            else{
                cnt2++;
            }
        }
        ++dst; // 移动到下一个字节
        cnt++;
    }
	#endif
   
    return ( const uint8_t*)dst_buffer;

}




static const uint8_t * __user_font_get_bitmap1(const lv_font_t * font, uint32_t unicode_letter)
{
 //   eLIBs_printf("__user_font_get_bitmap1 font = %p\n",font);
	ttf_font_list_t *list = (ttf_font_list_t *)font->dsc;
    uint8_t *dst_buffer = list->buffer;
	FT_Error error;
    
	FT_UInt glyph_index;
	 FT_Glyph glyph;
	 static int size_last = DEFAULT_FONT_SIZE;
	 if(size_last != list->size)
	 {
	 	FT_Set_Pixel_Sizes(list->face, 0, list->size);
		size_last = list->size;
	 }


	glyph_index = FT_Get_Char_Index(list->face, unicode_letter);//根据unicode搜索ttf，返回字形索引
    if(glyph_index == 0)
    {
        
         return false;
    }
    error = FT_Load_Glyph(list->face, glyph_index, FT_LOAD_DEFAULT);//尝试加载字形到字形槽，每个face只有一个槽
    error |= FT_Render_Glyph(list->face->glyph, FT_RENDER_MODE_NORMAL);//将字形槽内字形转换为位图,8bit透明度
    FT_Get_Glyph(list->face->glyph, &glyph);//将字形存储到glyph
    uint8_t real_bpp = list->face->glyph->bitmap.pixel_mode;
    switch(real_bpp)
    {
        case 1:
            real_bpp = 1;
            break;
        case 2:
            real_bpp = 8;
            break;
        default:
            break;
    }

    if(list->bpp == 8)
    {
        return (const uint8_t *)(list->face->glyph->bitmap.buffer);
    }
    else
    {
        return copy_bitmap2(&list->face->glyph->bitmap,dst_buffer,list->size,real_bpp,list->bpp);
    }


}

static bool __user_font_get_glyph_dsc1(const lv_font_t * font, lv_font_glyph_dsc_t * dsc_out, uint32_t unicode_letter, uint32_t unicode_letter_next)
{
     //  eLIBs_printf("__user_font_get_glyph_dsc1\n");
    FT_Error error;
    FT_Glyph glyph;
    FT_UInt glyph_index;


    ttf_font_list_t *list = (ttf_font_list_t *)font->dsc;
	static int size_last = DEFAULT_FONT_SIZE;
	//eLIBs_printf("__user_font_get_glyph_dsc1 list->face = %p\n",list->face);
	//eLIBs_printf("__user_font_get_glyph_dsc1 font = %p\n",font);
	if(size_last != list->size)
	{
		FT_Set_Pixel_Sizes(list->face, 0, list->size);
		size_last = list->size;
	}
	//    eLIBs_printf("__user_font_get_glyph_dsc2\n");

    glyph_index = FT_Get_Char_Index(list->face, unicode_letter);//根据unicode搜索ttf，返回字形索引
    if(glyph_index == 0)
    {
        eLIBs_printf("__user_font_get_glyph_dsc1 can not find letter = 0x%x\n",unicode_letter);
         return false;
    }
	//    eLIBs_printf("__user_font_get_glyph_dsc3\n");
    error = FT_Load_Glyph(list->face, glyph_index, FT_LOAD_DEFAULT);//尝试加载字形到字形槽，每个face只有一个槽
    error |= FT_Render_Glyph(list->face->glyph, FT_RENDER_MODE_NORMAL);//将字形槽内字形转换为位图,8bit透明度
    FT_Get_Glyph(list->face->glyph, &glyph);//将字形存储到glyph


    if(error)
    return false;

    dsc_out->adv_w = list->face->glyph->metrics.horiAdvance >> 6;
    dsc_out->box_h = list->face->glyph->bitmap.rows;
    dsc_out->box_w = list->face->glyph->bitmap.width;
    dsc_out->ofs_x = list->face->glyph->bitmap_left;
    dsc_out->ofs_y = list->face->glyph->bitmap_top - list->face->glyph->bitmap.rows;
    dsc_out->bpp   = list->bpp;
    return true;

}



//所有ttf公用一个library
__s32 ttf_init_library(void)
{
	FT_Error error;
    error = FT_Init_FreeType(&library);
	if(error)
 	{
 		eLIBs_printf("ttf init library err code = %d\n",error);
		return EPDK_FAIL;
 	}
	return EPDK_OK;
}
__s32 ttf_destroy_library(void)
{
	FT_Error error;
	error = FT_Done_FreeType(library);
    library = NULL;
}

__s32 ttf_reg(char* filename,int font_id)
{
	FT_Error error;
	ttf_font_t * ttf_font = malloc(sizeof(ttf_font_t));//ttf文件的结构体
	if(ttf_font == NULL)
	{
		eLIBs_printf("ttf_load_file malloc err font id = %d\n",font_id);
	}
	memset(ttf_font,0,sizeof(ttf_font_t));

    error = FT_New_Face(library, filename, 0, &ttf_font->face); 
    error |= FT_Set_Pixel_Sizes(ttf_font->face, 0, DEFAULT_FONT_SIZE);
	
	ttf_font->buffer = (uint8_t*)malloc(DEFAULE_FONT_BUF_SIZE);
	strcpy(ttf_font->filename,filename);
	ttf_font->font_id = font_id;
//	ttf_font->bpp = DEFAULT_FONT_BPP;

	ttf_font_list_t* font_list = malloc(sizeof(ttf_font_list_t));//不同size的链表，如果size相同，直接找出来即可
	if(font_list == NULL)
	{	
		free(ttf_font->buffer);
		free(ttf_font);
		ttf_font = NULL;
		ttf_font->buffer = NULL;
		return NULL;
	}
	memset(font_list,0,sizeof(ttf_font_list_t));


	lv_font_t* lv_font = malloc(sizeof(lv_font_t));//具体的lv_font_t，申请内存
	if(lv_font == NULL)
	{	
		free(ttf_font->buffer);
		free(ttf_font);
		ttf_font = NULL;
		ttf_font->buffer = NULL;
		return NULL;
	}
	memset(lv_font,0,sizeof(lv_font_t));

	lv_font->get_glyph_dsc = __user_font_get_glyph_dsc1;
	lv_font->get_glyph_bitmap = __user_font_get_bitmap1;
	lv_font->line_height =  (ttf_font->face->size->metrics.height >> 6);
	lv_font->base_line = -(ttf_font->face->size->metrics.descender >> 6);
	lv_font->dsc = font_list;//用font来解析参数


	
	font_list->font = lv_font;
	font_list->face = ttf_font->face;
	font_list->buffer = ttf_font->buffer;
	font_list->size = DEFAULT_FONT_SIZE;
	font_list->bpp  = DEFAULT_FONT_BPP;
	font_list->next = NULL;

	ttf_font->font_list = font_list;
	
	
	ttf_fonts[font_id] = ttf_font;
	eLIBs_printf("reg ok !!!\n");
}


__s32 ttf_unreg(int font_id)
{
	FT_Error error;
	ttf_font_t * ttf_font = ttf_fonts[font_id];
	
	error = FT_Done_Face(ttf_font->face);
	free(ttf_font->buffer);

	free(ttf_font);
	ttf_font = NULL;
}

lv_font_t*ttf_get_font(int font_id,int size,int bpp)
{
	//参数检查 id
	FT_Error error;
	ttf_font_t*ttf_font = ttf_fonts[font_id];//先获取ttf文件的结构体
	
	ttf_font_list_t*list = ttf_font->font_list;
	int deep=0;
	while(list)
	{
		if(list->size == size)//找到相同的size
		{
			eLIBs_printf("find size !! size = %d face = %p font = %p\n",size,list->face,list->font);

			return list->font;
		}
		list = list->next;
		deep++;
	}
	eLIBs_printf("can not find size !\n");
	//没能找到size，创建size
	ttf_font_list_t* font_list = malloc(sizeof(ttf_font_list_t));//不同size的链表，如果size相同，直接找出来即可
	if(font_list == NULL)
	{	
		return NULL;
	}
	memset(font_list,0,sizeof(ttf_font_list_t));

	lv_font_t* lv_font = malloc(sizeof(lv_font_t));//具体的lv_font_t，申请内存
	if(lv_font == NULL)
	{	
		free(font_list);
		return NULL; 
	}
	memset(lv_font,0,sizeof(lv_font_t));

	//初始化新的lv_font_t结构体
	error = FT_Set_Pixel_Sizes(ttf_font->face, 0, size);//先设置一下size，获取一些参数
	eLIBs_printf("set new size  ,error = %d\n",error);
	lv_font->get_glyph_dsc = __user_font_get_glyph_dsc1;
	lv_font->get_glyph_bitmap = __user_font_get_bitmap1;
	lv_font->line_height =  (ttf_font->face->size->metrics.height >> 6);
	lv_font->base_line = -(ttf_font->face->size->metrics.descender >> 6);
	lv_font->dsc = font_list;//用font来解析参数
eLIBs_printf("line_height = %d  base_line = %d lv_font = %p\n",lv_font->line_height,lv_font->base_line,lv_font);
	//初始化新的list元素
	font_list->font = lv_font;
	font_list->face = ttf_font->face;
	font_list->buffer = ttf_font->buffer;
	font_list->size = size;
	font_list->bpp  = DEFAULT_FONT_BPP;
	font_list->next = NULL;
	
	list->next = font_list;//经过前面的遍历，list已经指向最后一个元素，直接把现在的list添加到末尾
	list = ttf_font->font_list;
	while(list)
	{
		eLIBs_printf("list->size = %d\n",font_list->size);
		eLIBs_printf("list->font = %p\n",list->font);
		eLIBs_printf("lv_font->line_height = %d\n",lv_font->line_height);
		eLIBs_printf("lv_font->base_line = %d\n",lv_font->base_line);
		list = list->next;
	}
	return lv_font;
}

