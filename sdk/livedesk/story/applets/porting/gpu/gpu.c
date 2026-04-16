#include  "epdk.h"
#include "lvgl.h"

void mp_blend(void)
{
	ES_FILE      * p_disp;
	ES_FILE      * g_fs_mp;
	p_disp = eLIBs_fopen("b:\\DISP\\DISPLAY", "r+");
	if(!p_disp)
	{
		__log("open display device fail!\n");
		return EPDK_FAIL;
	}
	g_fs_mp = eLIBs_fopen("b:\\MP\\MIXER", "r+");
	if(g_fs_mp == NULL)
	{		
		__log("open mp fail\n");	
	}

	__u32		pdispbuffer[3];
	__disp_fb_t disp_fb_para;

	pdispbuffer[0] = 100;
	pdispbuffer[1] = (__u32)&disp_fb_para;
	pdispbuffer[2] = 0;

	eLIBs_fioctrl(p_disp, DISP_CMD_LAYER_GET_FB, 0, (void *)pdispbuffer);


	__mp_alpha_blend_t g_mp_blend={0};
	
	eLIBs_fioctrl(g_fs_mp, MP_CMD_REQUEST , 0, 0 ); 

	g_mp_blend.alpha_value = 50;
	g_mp_blend.dst.addr[0] = (__u32)disp_fb_para.addr[0];
	g_mp_blend.dst.h	= 480;
	g_mp_blend.dst.stride	= 800;
//	g_mp_blend.flag = MP_NONE;//没有alpha
//	g_mp_blend.flag =MP_MULTI_ALPHA;//混合alpha
	g_mp_blend.flag =MP_PLANE_ALPHA;//面alpha
//	g_mp_blend.flag =MP_PIXEL_ALPHA;//点alpha
	g_mp_blend.seq = 1;
	g_mp_blend.src.addr[0] = (__u32)disp_fb_para.addr[0];
	g_mp_blend.src.h	= 480;
	g_mp_blend.src.stride	= 800;
	g_mp_blend.src_rect.x = 0;
	g_mp_blend.src_rect.y = 0;
	g_mp_blend.src_rect.w = 800;
	g_mp_blend.src_rect.h = 200;
	g_mp_blend.dx = 0;
	g_mp_blend.dy = 240;

	
	eLIBs_fioctrl(g_fs_mp, MP_CMD_ALPHA, 0, &g_mp_blend);
	eLIBs_fioctrl(g_fs_mp, MP_CMD_RELEASE, 0, 0);


	
}

void mp_copy(void)
{
	ES_FILE      * p_disp;
	ES_FILE      * g_fs_mp;
	p_disp = eLIBs_fopen("b:\\DISP\\DISPLAY", "r+");
	if(!p_disp)
	{
		__log("open display device fail!\n");
		return EPDK_FAIL;
	}
	g_fs_mp = eLIBs_fopen("b:\\MP\\MIXER", "r+");
	if(g_fs_mp == NULL)
	{		
		__log("open mp fail\n");	
	}

	__u32		pdispbuffer[3];
	__disp_fb_t disp_fb_para;

	pdispbuffer[0] = 100;
	pdispbuffer[1] = (__u32)&disp_fb_para;
	pdispbuffer[2] = 0;

	eLIBs_fioctrl(p_disp, DISP_CMD_LAYER_GET_FB, 0, (void *)pdispbuffer);


	__mp_copy_t g_mp_copy={0};
	__mp_fill_t g_mp_fill={0};

	eLIBs_fioctrl(g_fs_mp, MP_CMD_REQUEST , 0, 0 ); 
	g_mp_copy.src.addr[0] = (__u32)disp_fb_para.addr[0];
	g_mp_copy.src.h = 480;
	g_mp_copy.src.stride = 800;
	g_mp_copy.src_rect.h = 200;
	g_mp_copy.src_rect.w = 200;
	g_mp_copy.src_rect.x = 300;
	g_mp_copy.src_rect.y = 0;
	g_mp_copy.seq = 1;
	g_mp_copy.dst.addr[0] = (__u32)disp_fb_para.addr[0] ;
	g_mp_copy.dst.h = 480;
	g_mp_copy.dst.stride = 800;
	g_mp_copy.dx = 100;
	g_mp_copy.dy = 240;
	//__log("before copy\n");
	//time2 = esKRNL_TimeGet();
	eLIBs_fioctrl(g_fs_mp, MP_CMD_COPY, 0, &g_mp_copy);
	//time3 = esKRNL_TimeGet();
	//__log("after copy\n");
	eLIBs_fioctrl(g_fs_mp, MP_CMD_RELEASE, 0, 0);
}

static void my_gpu_fill(lv_disp_drv_t * disp_drv, lv_color_t * dest_buf, lv_coord_t dest_width,
                    const lv_area_t * fill_area, lv_color_t color)
{
	ES_FILE      * g_fs_mp = NULL;

	g_fs_mp = eLIBs_fopen("b:\\MP\\MIXER", "r+");
	if(g_fs_mp == NULL)
	{		
		__log("open mp fail\n");	
	}

	__mp_fill_t g_mp_fill={0};

	eLIBs_fioctrl(g_fs_mp, MP_CMD_REQUEST, 0, 0);
	g_mp_fill.fill_color = color.full;
	g_mp_fill.seq = 1;
	g_mp_fill.dst.addr[0] = dest_buf;
	g_mp_fill.dst.h =		480;
	g_mp_fill.dst.stride =	800;
	g_mp_fill.dst_rect.h = fill_area->x2-fill_area->x1;
	g_mp_fill.dst_rect.w = fill_area->y2-fill_area->y1;
	g_mp_fill.dst_rect.x = fill_area->x1;
	g_mp_fill.dst_rect.y = fill_area->y1;
	eLIBs_fioctrl(g_fs_mp, MP_CMD_FILL, 0, &g_mp_fill);
	eLIBs_fioctrl(g_fs_mp, MP_CMD_RELEASE, 0, 0);

	if(g_fs_mp)
	{
		eLIBs_fclose(g_fs_mp);
	}
}
void mp_fill(__u32 x,__u32 y,__u32 w,__u32 h,__u32 color)
{
	ES_FILE      * p_disp;
	ES_FILE      * g_fs_mp;
	p_disp = eLIBs_fopen("b:\\DISP\\DISPLAY", "r+");
	if(!p_disp)
	{
		__log("open display device fail!\n");
		return EPDK_FAIL;
	}
	g_fs_mp = eLIBs_fopen("b:\\MP\\MIXER", "r+");
	if(g_fs_mp == NULL)
	{		
		__log("open mp fail\n");	
	}

	__u32		pdispbuffer[3];
	__disp_fb_t disp_fb_para;

	pdispbuffer[0] = 100;
	pdispbuffer[1] = (__u32)&disp_fb_para;
	pdispbuffer[2] = 0;

	eLIBs_fioctrl(p_disp, DISP_CMD_LAYER_GET_FB, 0, (void *)pdispbuffer);


	__mp_copy_t g_mp_copy={0};
	__mp_fill_t g_mp_fill={0};

	eLIBs_fioctrl(g_fs_mp, MP_CMD_REQUEST, 0, 0);
	g_mp_fill.fill_color = color;
	g_mp_fill.seq = 1;
	g_mp_fill.dst.addr[0] = (__u32)disp_fb_para.addr[0];
	g_mp_fill.dst.h =		480;
	g_mp_fill.dst.stride =	800;
	g_mp_fill.dst_rect.h = h;
	g_mp_fill.dst_rect.w = w;
	g_mp_fill.dst_rect.x = x;
	g_mp_fill.dst_rect.y = y;
	eLIBs_fioctrl(g_fs_mp, MP_CMD_FILL, 0, &g_mp_fill);
	eLIBs_fioctrl(g_fs_mp, MP_CMD_RELEASE, 0, 0);

	
}


void mp_test(void)
{
		int i;
	for(i=0;i<0;i++)
	{
		u32 cc = 0x000000ff;
		__u32 temp = 10*i;
		cc = cc |(temp<<24);
		mp_fill(800/25*i,0,100,200,cc);
	}

	//mp_copy();
	//mp_blend();
	//mp_fill(100,0,100,200,0xf10000ff);
	
	//mp_fill(200,0,100,200,0xf00000ff);
	
	//mp_fill(300,0,100,200,0x0f0000ff);
	
	//mp_fill(400,0,100,200,0x500000ff);
	
	//mp_fill(500,0,100,200,0x400000ff);
	
	//mp_fill(600,0,100,200,0x300000ff);
	//mp_fill(700,0,100,200,0x200000ff);
	
	//mp_fill(800,0,100,200,0x100000ff);
	//mp_fill(100,100,100,200,LV_COLOR_RED);
	//mp_fill(100,0,100,200,LV_COLOR_GREEN);
}
