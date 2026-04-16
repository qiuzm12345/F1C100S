/*
********************************************************************************
*                                ERIC MODULE
*
*                (c) Copyright 2017-2020, All winners Co,Ld.
*                        All Right Reserved
*
* Author		:  Kingvan
* Date			:  2017/01/20
* Description	:  eric for game
* History:
*		<time> 			<author>	 <version >		<desc>
*	   2017.01.20		Kingvan			1.0			build this file
*
********************************************************************************
*/
#include "display.h"
#include "layer.h"
#include "loading.h"

mde_lcd *plcd = NULL;

#if OS_SYS_PLATFORM == OS_MELIS
static __s32 MDE_LcdOpen( void )
{
	if( plcd == NULL )
		return -1;

	plcd->hdis = eLIBs_fopen( "b:\\DISP\\DISPLAY", "r+");
	if( plcd->hdis == NULL)
	{
		eric_dbg("Error in opening disp!\n");
		return -1;
	}

	plcd->scnW = eLIBs_fioctrl(plcd->hdis, DISP_CMD_SCN_GET_WIDTH, 0, NULL);
	plcd->scnH = eLIBs_fioctrl(plcd->hdis, DISP_CMD_SCN_GET_HEIGHT, 0, NULL);

	return 0;
}

static void MDE_LcdClose( void )
{
	if( plcd == NULL )
		return;

	if( plcd->hdis )
	{
		eLIBs_fclose( plcd->hdis );
		plcd->hdis = NULL;
	}
}

static __hdle  MDE_RequestLayer( void* buf, __s32 pipe )
{
	__disp_layer_info_t     image_layer_info;
	__disp_fb_t             image_fb_para;
	__hdle                  hlayer = NULL;
	__u32 arg[3];
	__s32 w = 0, h = 0;
	__u8 byte;
	mgpu_pic_type *loadingPic;

	if( plcd == NULL )
		return NULL;

	loadingPic = (mgpu_pic_type*)MRES_getResBuf("loading.png");
	if( loadingPic )
	{
		MGPU_Mixing_Cpy((__u32*)buf, plcd->winW/2-loadingPic->width/2, plcd->winH/2-loadingPic->height, plcd->winW, plcd->winH,
			(__u32*)((__u8*)loadingPic+sizeof(mgpu_pic_type)), loadingPic->width, loadingPic->height, 0, 0,
			loadingPic->width, loadingPic->height);

		MRES_freeResBuf(loadingPic);
	}
	else
	{
		for( h = 0; h < LOADING_HEIGHT; h++ )
		{
			for( w = 0; w < LOADING_WIDTH; w++ )
			{
				byte = g_loadingBuf[(h*LOADING_WIDTH+w)/8];
				((__u32*)buf)[(plcd->winH/2-LOADING_HEIGHT/2+h)*plcd->winW+plcd->winW/2-LOADING_WIDTH/2+w] = (( byte >> ((h*LOADING_WIDTH+w)%8))&0x1) ? 0xFFFFFFFF:0x00;
			}
		}
	}

	eLIBs_memset(&image_layer_info, 0, sizeof(__disp_layer_info_t));
	eLIBs_memset(&image_fb_para, 0, sizeof(__disp_fb_t));

	image_layer_info.fb.addr[0]       = (__u32)buf;
	image_layer_info.fb.size.width    = plcd->winW;
	image_layer_info.fb.size.height	  = plcd->winH;
	image_layer_info.fb.mode          = DISP_MOD_INTERLEAVED;
	image_layer_info.fb.format        = DISP_FORMAT_ARGB8888;
	image_layer_info.fb.br_swap       = 0;
	image_layer_info.fb.seq           = DISP_SEQ_ARGB;

	if( plcd->winW != plcd->scnW && plcd->winH != plcd->scnH )
		image_layer_info.mode             = DISP_LAYER_WORK_MODE_SCALER;
	else
		image_layer_info.mode             = DISP_LAYER_WORK_MODE_NORMAL;

	image_layer_info.ck_enable        = 0;
	image_layer_info.prio             = 0xff;
	image_layer_info.alpha_en         = 0;
	image_layer_info.alpha_val        = 0xff;
	image_layer_info.pipe             = pipe;

	image_layer_info.src_win.x        = 0;
	image_layer_info.src_win.y        = 0;
	image_layer_info.src_win.width    = plcd->winW;
	image_layer_info.src_win.height   = plcd->winH;

	image_layer_info.scn_win.x        = 0;
	image_layer_info.scn_win.y        = 0;
	image_layer_info.scn_win.width    = plcd->scnW;
	image_layer_info.scn_win.height   = plcd->scnH;

	if( plcd->winW != plcd->scnW && plcd->winH != plcd->scnH )
		arg[0] = DISP_LAYER_WORK_MODE_SCALER;
	else
		arg[0] = DISP_LAYER_WORK_MODE_NORMAL;

	arg[1] = 0;
	arg[2] = 0;
	hlayer = eLIBs_fioctrl( plcd->hdis, DISP_CMD_LAYER_REQUEST, 0, (void *)arg );
	if( hlayer == NULL )
	{
		eric_dbg("MDE_RequestLayer request layer.\n");
		return NULL;
	}

	arg[0] = hlayer;
	arg[1] = (__u32)&image_layer_info;
	arg[2] = 0;
	eLIBs_fioctrl( plcd->hdis, DISP_CMD_LAYER_SET_PARA, 0, (void *)arg );

	arg[0] = hlayer;
	arg[1] = 0;
	arg[2] = 0;
	eLIBs_fioctrl(plcd->hdis, DISP_CMD_LAYER_TOP, 0, (void *)arg);

    arg[0] = hlayer;
    arg[1] = 0;
    arg[2] = 0;
    eLIBs_fioctrl(plcd->hdis,DISP_CMD_LAYER_OPEN,0,(void*)arg);

	return hlayer;

}

static __s32 MDE_SetLayerBuf(__hdle hlayer, void *buf)
{
    __disp_layer_info_t de_lyr;
    __u32 arg[3];

    arg[0] = hlayer;
    arg[1] = (__u32)&de_lyr;
    arg[2] = 0;
    eLIBs_fioctrl(plcd->hdis, DISP_CMD_LAYER_GET_PARA, 0, arg);


    de_lyr.fb.addr[0] = (__u32)buf;
    eLIBs_fioctrl(plcd->hdis, DISP_CMD_LAYER_SET_PARA, 0, arg);

    return 0;
}

static void MDE_ReleaseLayer( __hdle hlayer )
{
	if( hlayer != NULL )
	{
		__u32 arg[3];
		arg[0] = hlayer;
		arg[1] = 0;
		arg[2] = 0;
		eLIBs_fioctrl( plcd->hdis, DISP_CMD_LAYER_RELEASE, 0, (void *)arg );
		hlayer = NULL;
	}
}
#endif

__s32 MDE_LcdInit(__s32 winW, __s32 winH)
{
	plcd = (void*)eric_balloc(sizeof(mde_lcd));
	if( plcd == NULL )
	{
		eric_dbg("MDE_LcdInit alloc fail\n");
		return -1;
	}
	plcd->winW = winW;
	plcd->winH = winH;

#if OS_SYS_PLATFORM == OS_MELIS
	plcd->layer_buf[0] = esMEMS_Palloc((plcd->winW*plcd->winH*4+1023)/1024, 0);
	if( plcd->layer_buf[0] == NULL )
	{
		eric_dbg("ERIC_Init Palloc fail %d page\n", (plcd->winW*plcd->winH*4+1023)/1024);
		MDE_LcdUninit();
		return -1;
	}
	plcd->layer_buf[1] = esMEMS_Palloc((plcd->winW*plcd->winH*4+1023)/1024, 0);
	if( plcd->layer_buf[1] == NULL )
	{
		eric_dbg("ERIC_Init Palloc fail %d page\n", (plcd->winW*plcd->winH*4+1023)/1024);
		MDE_LcdUninit();
		return -1;
	}
	eLIBs_memset(plcd->layer_buf[0], 0, plcd->winW*plcd->winH*4);
	//eLIBs_memset(plcd->layer_buf[1], 0, plcd->winW*plcd->winH*4);

	if( MDE_LcdOpen() )
	{
		MDE_LcdUninit();
		return -1;
	}

	plcd->bufIndex = 0;
	plcd->hlayer = MDE_RequestLayer( plcd->layer_buf[ plcd->bufIndex], 1);
	if( plcd->hlayer == NULL )
	{
		MDE_LcdUninit();
		return -1;
	}
#elif OS_SYS_PLATFORM == OS_WINDOWS
	if( SDL_Init( SDL_INIT_AUDIO|SDL_INIT_VIDEO|SDL_INIT_TIMER ) < 0 )
	{
		eric_dbg( "Unable to init SDL:%s\n", SDL_GetError() );
	}

	plcd->screen = SDL_SetVideoMode( winW, winH, 0, SDL_ANYFORMAT|SDL_SRCALPHA );
	if( plcd->screen == NULL )
	{
		eric_dbg( "Unable to set %dX%d video:%s\n", winW, winH, SDL_GetError() );
	}
	{
		__s32 w = 0, h = 0;
		__u8 byte;
		mgpu_pic_type *loadingPic;
		
		loadingPic = (mgpu_pic_type*)MRES_getResBuf("loading.png");
		if( loadingPic )
		{
			MGPU_Mixing_Cpy((__u32*)plcd->screen->pixels, plcd->winW/2-loadingPic->width/2, plcd->winH/2-loadingPic->height, plcd->winW, plcd->winH,
				(__u32*)((__u8*)loadingPic+sizeof(mgpu_pic_type)), loadingPic->width, loadingPic->height, 0, 0,
				loadingPic->width, loadingPic->height);

			MRES_freeResBuf(loadingPic);
		}
		else
		{
			for( h = 0; h < LOADING_HEIGHT; h++ )
			{
				for( w = 0; w < LOADING_WIDTH; w++ )
				{
					byte = g_loadingBuf[(h*LOADING_WIDTH+w)/8];
					((__u32*)plcd->screen->pixels)[(plcd->winH/2-LOADING_HEIGHT/2+h)*plcd->winW+plcd->winW/2-LOADING_WIDTH/2+w] = (( byte >> ((h*LOADING_WIDTH+w)%8))&0x1) ? 0xFFFFFFFF:0x00;
				}
			}
		}
		SDL_UpdateRect(plcd->screen, 0, 0, plcd->screen->w, plcd->screen->h);
	}
	plcd->scnW = winW;
	plcd->scnH = winH;
#endif

	return 0;

}

void MDE_LcdUninit(void)
{
	if( plcd == NULL )
		return;

#if OS_SYS_PLATFORM == OS_MELIS
	MDE_ReleaseLayer(plcd->hlayer);
	MDE_LcdClose();
	if( plcd->layer_buf[0] )
		esMEMS_Pfree(plcd->layer_buf[0], (plcd->winW*plcd->winH*4+1023)/1024);
	if( plcd->layer_buf[1] )
		esMEMS_Pfree(plcd->layer_buf[1], (plcd->winW*plcd->winH*4+1023)/1024);
#elif OS_SYS_PLATFORM == OS_WINDOWS
	SDL_Quit();
#endif
	eric_bfree(plcd, sizeof(mde_lcd));
	plcd = NULL;
}

void MDE_UpdateView(void)
{
#if OS_SYS_PLATFORM == OS_MELIS
	if( 0 == MGPU_Render(plcd->layer_buf[plcd->bufIndex]) )
	{
		MDE_SetLayerBuf(plcd->hlayer, plcd->layer_buf[plcd->bufIndex]);
		plcd->bufIndex = (plcd->bufIndex+1)%2;
	}
#elif OS_SYS_PLATFORM == OS_WINDOWS
	if( 0 == MGPU_Render(plcd->screen->pixels) )
	{
		SDL_UpdateRect(plcd->screen, 0, 0, plcd->screen->w, plcd->screen->h);
	}
#endif
}

void MDE_GetLcdWH(__s32 *w, __s32 *h)
{
	*w = plcd->scnW;
	*h = plcd->scnH;
}







