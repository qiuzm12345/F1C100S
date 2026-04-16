/*
********************************************************************************
*                                willow show
*
*                (c) Copyright 2015-2016, All winners Co,Ld.
*                        All Right Reserved
*
* FileName		:  willow_show.c
*
* Author		:  Kingvan
*
* Date			:  2015/09/08
*
* Description	:  willow show
*
* Others		:  NULL
*
* History:
*		<time> 			<author>	 <version >		<desc>
*	   2015/09/08		Kingvan			1.0			build this file
*
********************************************************************************
*/


#include "willow_show.h"

static __u8     willow_mid;
static __mp*    willow_mod;


static void wait_willow_ready(void)
{
	__u8 status;

	while(1)
	{
		status = esMODS_MIoctrl(willow_mod, WILLOW_CMD_QUERY_STATUS, 0, 0);
		if(status != WILLOW_STATUS_BUSY)
			break;
		esKRNL_TimeDly(1);
	}
}

static void wait_willow_finish(void)
{
	__u8 status;

	while(1)
	{
		status = esMODS_MIoctrl(willow_mod, WILLOW_CMD_QUERY_STATUS, 0, 0);
		if(status == WILLOW_STATUS_FINISH)
			break;
		esKRNL_TimeDly(1);
	}
}

static __s32   photo_thumb_open(void)
{
    willow_mid = esMODS_MInstall("d:\\mod\\willow\\willow.mod", 0);
    if(willow_mid == 0)
    {
    	__log("install willow fail!\n");
        return EPDK_FAIL;
    }

    willow_mod = esMODS_MOpen(willow_mid, 0);
    if(willow_mod == NULL)
    {
    	__log("open willow fail!\n");
        esMODS_MUninstall(willow_mid);
        willow_mid = 0;
        return EPDK_FAIL;
    }

    return EPDK_OK;
}

static __s32   photo_thumb_close(void)
{
    if(willow_mod != NULL)
    {
        esMODS_MClose(willow_mod);
        willow_mod = NULL;
    }

    if(willow_mid != 0)
    {
        esMODS_MUninstall(willow_mid);
        willow_mid = 0;
    }

    return EPDK_OK;
}

static __s32   photo_thumb_get(char * file, thumb_para_t para)
{
    __u32       mode;
    __s32       result = -1;
    __willow_get_thumbs_param_t     param;


	photo_thumb_open();


    mode = WILLOW_SCALE_STRETCH;
	param.filename      = (__u8*)file;
	param.buf           = para.thumb_buf;
	param.format        = para.format;
	param.size.width    = para.size.width;
	param.size.height   = para.size.height;

    wait_willow_ready();
    result = esMODS_MIoctrl(willow_mod, WILLOW_CMD_GET_THUMBS, 0, &param);
    if(result == -1)
    {
    	__log("WILLOW_CMD_GET_THUMBS fail\n");

        photo_thumb_close();
        return EPDK_FAIL;
    }
    wait_willow_finish();
    if(param.filename)
    {
		if(esMODS_MIoctrl(willow_mod, WILLOW_CMD_CHECK_IMG, 0, &param) == EPDK_FAIL)
		{
	    	__log("WILLOW_CMD_CHECK_IMG fail\n");
			return EPDK_FAIL;
		}

		wait_willow_ready();
		esMODS_MIoctrl(willow_mod, WILLOW_CMD_START_DEC, 0, 0);

		esMODS_MIoctrl(willow_mod ,WILLOW_CMD_START_SHOW_EXT, 0, (void *)mode);

		wait_willow_finish();

	    photo_thumb_close();

        return EPDK_OK;
    }
    else
    {
    	__log("filename fail\n");

        photo_thumb_close();
        return EPDK_FAIL;
    }
}

__s32   photo_thumb_show(show_para_t* show, void * data, SIZE buf_size, int x, int y, int level)
{
	__disp_layer_info_t layer_para;
    __u32 				arg[3] = {0};


	eLIBs_memset(&layer_para, 0, sizeof(__disp_layer_info_t));
	layer_para.fb.addr[0]       = (__u32)data;
	layer_para.fb.size.width    = buf_size.width;
	layer_para.fb.size.height	= buf_size.height;
	layer_para.fb.mode          = DISP_MOD_NON_MB_PLANAR;
	layer_para.fb.format        = DISP_FORMAT_ARGB8888;
	layer_para.fb.br_swap       = 0;
	layer_para.fb.seq           = DISP_SEQ_BGRA;
	layer_para.fb.cs_mode       = DISP_BT601;

	layer_para.mode             = DISP_LAYER_WORK_MODE_NORMAL;
	layer_para.ck_enable        = 0;
	layer_para.prio             = 0xff;
	layer_para.alpha_en         = 0;
	layer_para.alpha_val        = 0xff;
	layer_para.pipe             = 0;

	layer_para.src_win.x        = 0;
	layer_para.src_win.y        = 0;
	layer_para.src_win.width    = buf_size.width;
	layer_para.src_win.height   = buf_size.height;
	
	layer_para.scn_win.x        = x;
	layer_para.scn_win.y        = y;
	layer_para.scn_win.width    = buf_size.width;
	layer_para.scn_win.height   = buf_size.height;
	
	arg[0] = show->layer_hdle;
	arg[1] = (__u32)&layer_para;
	arg[2] = 0;
	eLIBs_fioctrl(show->g_pdisp,DISP_CMD_LAYER_SET_PARA,0,(void*)arg);

	arg[0] = show->layer_hdle;
	arg[1] = 0;
	arg[2] = 0;
	eLIBs_fioctrl(show->g_pdisp,DISP_CMD_LAYER_OPEN,0,(void*)arg);

	arg[0] = show->layer_hdle;
	arg[1] = 0;
	arg[2] = 0;
	eLIBs_fioctrl(show->g_pdisp, level, 0, (void *)arg);


    return EPDK_OK;
}

show_para_t* photo_show_init(int w, int h)
{
	show_para_t  *show;
    __u32		 arg[3] = {0}, tmp_len;

	show = esMEMS_Malloc(0, sizeof(show));
	if(show == NULL)
	{
		__log("request memery for show fail\n");
		return NULL;
	}
    eLIBs_memset(show, 0, sizeof(show));

	/*open display driver handle*/
    show->g_pdisp = eLIBs_fopen("b:\\DISP\\DISPLAY", "r+");
	if(!show->g_pdisp)
	{
		__log("open display device fail!\n");
		return NULL;
	}

	arg[0] = DISP_LAYER_WORK_MODE_NORMAL;
	arg[1] = 0;
	arg[2] = 0;
	show->layer_hdle = eLIBs_fioctrl(show->g_pdisp, DISP_CMD_LAYER_REQUEST, 0, (void*)arg);
	if( show->layer_hdle == 0 )
	{
		__log("DISP_CMD_LAYER_REQUEST fail\n");
        eLIBs_fclose(show->g_pdisp);
        show->g_pdisp = NULL;
		return NULL;
	}

    // 获取当前显示设备宽高
    if( w <= 0 || h <= 0 )
    {
	    show->dis_size.width   = eLIBs_fioctrl(show->g_pdisp, DISP_CMD_SCN_GET_WIDTH, 0, (void*)NULL);
	    show->dis_size.height  = eLIBs_fioctrl(show->g_pdisp, DISP_CMD_SCN_GET_HEIGHT , 0, (void*)NULL);
	}
	else
	{
	    show->dis_size.width   = w;
	    show->dis_size.height  = h;
	}

    tmp_len = (show->dis_size.width * show->dis_size.height * 4 + 1023) / 1024;
    show->dis_buf = (void *)esMEMS_Palloc(tmp_len, 0);
    if( show->dis_buf == 0 )
    {
    	__log("dis_buf alloc fail!\n");
        if(show->layer_hdle)
        {
            __u32       buf[3];
        	buf[0] = show->layer_hdle;
        	buf[1] = 0;
        	buf[2] = 0;
            eLIBs_fioctrl(show->g_pdisp, DISP_CMD_LAYER_RELEASE, 0, (void *)buf);
    
            show->layer_hdle = NULL;
        }
        eLIBs_fclose(show->g_pdisp);
        show->g_pdisp = NULL;
		return NULL;
    }

    return show;
}

__s32 photo_show_file(char * file, show_para_t* show, __u32 format, int x, int y, int level)
{
    thumb_para_t th_para;
    
    th_para.format = format;
    th_para.size.width  = show->dis_size.width;
    th_para.size.height = show->dis_size.height;
    th_para.thumb_buf   = show->dis_buf;
    
    if( EPDK_OK == photo_thumb_get(file, th_para ) )
    {        
        photo_thumb_show(show, th_para.thumb_buf, th_para.size, x, y, level);
    }
    return 0;
}

int photo_show_uninit(show_para_t* show)
{
    __u32       buf[3], tmp_len;

    if(show->layer_hdle)
    {
    	buf[0] = show->layer_hdle;
    	buf[1] = 0;
    	buf[2] = 0;
        eLIBs_fioctrl(show->g_pdisp, DISP_CMD_LAYER_RELEASE, 0, (void *)buf);

        show->layer_hdle = NULL;
    }

    if(show->g_pdisp)
    {
        eLIBs_fclose(show->g_pdisp);
        show->g_pdisp = NULL;
    }

    if( show->dis_buf )
    {
        tmp_len = (show->dis_size.width * show->dis_size.height * 4 + 1023) / 1024;
        esMEMS_Pfree(show->dis_buf, tmp_len);
    }

    if( show )
    {
    	esMEMS_Mfree(0, show);
        show = NULL;
    }

    return 0;
}



