/**
 * @file lv_port_disp_templ.c
 *
 */

 /*Copy this file as "lv_port_disp.c" and set this value to "1" to enable content*/
#if 1

/*********************
 *      INCLUDES
 *********************/
#include "lv_port_disp.h"
#include "lv_conf.h"

/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 *  STATIC PROTOTYPES
 **********************/
static __s32 disp_init(void);

static void disp_flush(lv_disp_drv_t * disp_drv, const lv_area_t * area, lv_color_t * color_p);
#if LV_USE_GPU
static void gpu_blend(lv_disp_drv_t * disp_drv, lv_color_t * dest, const lv_color_t * src, uint32_t length, lv_opa_t opa);
static void gpu_fill(lv_disp_drv_t * disp_drv, lv_color_t * dest_buf, lv_coord_t dest_width,
        const lv_area_t * fill_area, lv_color_t color);
#endif

/**********************
 *  STATIC VARIABLES
 **********************/

/**********************
 *      MACROS
 **********************/

/**********************
 *   GLOBAL FUNCTIONS
 **********************/
static ES_FILE      * p_disp;
static __hdle lvgl_layer = NULL;

void lv_port_disp_init(void)
{
    /*-------------------------
     * Initialize your display
     * -----------------------*/
    disp_init();

    /*-----------------------------
     * Create a buffer for drawing
     *----------------------------*/

    /* LittlevGL requires a buffer where it draws the objects. The buffer's has to be greater than 1 display row
     *
     * There are three buffering configurations:
     * 1. Create ONE buffer with some rows: 
     *      LittlevGL will draw the display's content here and writes it to your display
     * 
     * 2. Create TWO buffer with some rows: 
     *      LittlevGL will draw the display's content to a buffer and writes it your display.
     *      You should use DMA to write the buffer's content to the display.
     *      It will enable LittlevGL to draw the next part of the screen to the other buffer while
     *      the data is being sent form the first buffer. It makes rendering and flushing parallel.
     * 
     * 3. Create TWO screen-sized buffer: 
     *      Similar to 2) but the buffer have to be screen sized. When LittlevGL is ready it will give the
     *      whole frame to display. This way you only need to change the frame buffer's address instead of
     *      copying the pixels.
     * */

    /* Example for 1) */
    //static lv_disp_buf_t disp_buf_1;
    //static lv_color_t buf1_1[LV_HOR_RES_MAX * 10];                      /*A buffer for 10 rows*/
    //lv_disp_buf_init(&disp_buf_1, buf1_1, NULL, LV_HOR_RES_MAX * 10);   /*Initialize the display buffer*/

    /* Example for 2) */
   ///static lv_disp_buf_t disp_buf_2;
    //static lv_color_t buf2_1[LV_HOR_RES_MAX * 10];                        /*A buffer for 10 rows*/
    //static lv_color_t buf2_2[LV_HOR_RES_MAX * 10];                        /*An other buffer for 10 rows*/
    //lv_disp_buf_init(&disp_buf_2, buf2_1, buf2_2, LV_HOR_RES_MAX * 10);   /*Initialize the display buffer*/

    /* Example for 3) */
    static lv_disp_buf_t disp_buf_3;
    //static lv_color_t buf3_1[LV_HOR_RES_MAX * LV_VER_RES_MAX];            /*A screen sized buffer*/
    //static lv_color_t buf3_2[LV_HOR_RES_MAX * LV_VER_RES_MAX];            /*An other screen sized buffer*/
	static lv_color_t *buf3_1 = NULL;
	
	static lv_color_t *buf3_2 = NULL;
	buf3_1 = esMEMS_Palloc((LV_HOR_RES_MAX*LV_VER_RES_MAX*4+1023)>>10, 0);
	buf3_2 = esMEMS_Palloc((LV_HOR_RES_MAX*LV_VER_RES_MAX*4+1023)>>10, 0);
    lv_disp_buf_init(&disp_buf_3, buf3_1, buf3_2, LV_HOR_RES_MAX * LV_VER_RES_MAX);   /*Initialize the display buffer*/

	__log("buffer 1 = %p buffer = %p\n",buf3_1,buf3_2);
    /*-----------------------------------
     * Register the display in LittlevGL 
     *----------------------------------*/

    lv_disp_drv_t disp_drv;                         /*Descriptor of a display driver*/
    lv_disp_drv_init(&disp_drv);                    /*Basic initialization*/

    /*Set up the functions to access to your display*/

    /*Set the resolution of the display*/
    disp_drv.hor_res = LV_HOR_RES_MAX;
    disp_drv.ver_res = LV_VER_RES_MAX;

    /*Used to copy the buffer's content to the display*/
    disp_drv.flush_cb = disp_flush;

    /*Set a display buffer*/
    disp_drv.buffer = &disp_buf_3;

#if LV_USE_GPU
    /*Optionally add functions to access the GPU. (Only in buffered mode, LV_VDB_SIZE != 0)*/

    /*Blend two color array using opacity*/
    disp_drv.gpu_blend_cb = gpu_blend;

    /*Fill a memory array with a color*/
    disp_drv.gpu_fill_cb = gpu_fill;
#endif

    /*Finally register the driver*/
    lv_disp_drv_register(&disp_drv);
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

/* Initialize your display and the required peripherals. */
static __s32 disp_init(void)
{
    /*You code here*/
	__s32		width, height;
	__disp_layer_info_t layer_para;
    __u32 arg[3];
    __s32 ret;
	__u32 value;

	p_disp = eLIBs_fopen("b:\\DISP\\DISPLAY", "r+");
	if(!p_disp)
	{
		__wrn("open display device fail!\n");
		return EPDK_FAIL;
	}	

	width  = LV_HOR_RES_MAX;//eLIBs_fioctrl(p_disp, DISP_CMD_SCN_GET_WIDTH, 0, 0);
	height = LV_VER_RES_MAX;//eLIBs_fioctrl(p_disp, DISP_CMD_SCN_GET_HEIGHT, 0, 0);

    arg[0] = DISP_LAYER_WORK_MODE_NORMAL;
	arg[1] = 0;
    arg[2] = 0;
    lvgl_layer = eLIBs_fioctrl(p_disp, DISP_CMD_LAYER_REQUEST, 0, (void*)arg);
	if(lvgl_layer != NULL)
	{
		eLIBs_printf("layer ok! lvgl_layer = %d\n",lvgl_layer);
	}
	return EPDK_OK;
	
}

/* Flush the content of the internal buffer the specific area on the display
 * You can use DMA or any hardware acceleration to do this operation in the background but
 * 'lv_disp_flush_ready()' has to be called when finished. */
static void disp_flush(lv_disp_drv_t * disp_drv, const lv_area_t * area, lv_color_t * color_p)
{
	__s32		width, height;
	static __disp_layer_info_t layer_para;
    __u32 arg[3];
    __s32 ret;
	__u32 value;
	static int cnt;
	static __u32 time11,time22;
	__u32 pdispbuffer[3];
	static __disp_fb_t disp_fb_para;
	static lv_color_t*pic = NULL;

//	eLIBs_printf("take1 = %d\n",esKRNL_TimeGet()-time22);
	time22 = esKRNL_TimeGet();

	//__log("disp_flush\n");
	//eLIBs_printf("x1:%d,y1:%d,x2:%d,y2:%d\n", area->x1, area->y1, area->x2, area->y2);

    /*The most simple case (but also the slowest) to put all pixels to the screen one-by-one*/
#if 0
    int32_t x;
    int32_t y;
    for(y = area->y1; y <= area->y2; y++) {
        for(x = area->x1; x <= area->x2; x++) {
            /* Put a pixel to the display. For example: */
            /* put_px(x, y, *color_p)*/
            color_p++;
        }
    }
#else

	if(cnt == 0)
	{
		cnt ++;
		layer_para.mode = DISP_LAYER_WORK_MODE_NORMAL;
		__log("cnt = 0,color_p = %p 0x%x\n",color_p,(__u32)color_p);
		//memset(color_p,0xff, LV_HOR_RES_MAX*LV_VER_RES_MAX*4);
		esMEMS_CleanFlushDCacheRegion((__u32)color_p, LV_HOR_RES_MAX*LV_VER_RES_MAX*2);
		layer_para.fb.addr[0]       = (__u32)color_p; 
		layer_para.fb.addr[1]       = NULL; 
		layer_para.fb.addr[2]       = NULL; 
		layer_para.fb.size.width    =  LV_HOR_RES_MAX;//picture->Width;
		layer_para.fb.size.height    = LV_VER_RES_MAX;//picture->Height;
		layer_para.fb.mode          = DISP_MOD_INTERLEAVED;
		layer_para.fb.format        = DISP_FORMAT_RGB888;
		layer_para.fb.br_swap       = 0;
		layer_para.fb.seq           = DISP_SEQ_ARGB;
		layer_para.ck_enable        = 0;
		layer_para.alpha_en         = 0; 
		layer_para.alpha_val        = 0xff;
		layer_para.pipe             = 0; 
		layer_para.src_win.x        = 0;
		layer_para.src_win.y        = 0;
		layer_para.src_win.width    = LV_HOR_RES_MAX;//picture->Width;
		layer_para.src_win.height   = LV_VER_RES_MAX;//picture->Height;

		layer_para.scn_win.x        = 0;//(width-picture->Width)>>1;
		layer_para.scn_win.y        = 0;//(height-picture->Height)>>1;
		layer_para.scn_win.width    = LV_HOR_RES_MAX;//picture->Width;
		layer_para.scn_win.height   = LV_VER_RES_MAX;//picture->Height;

	    arg[0] = lvgl_layer;
	    arg[1] = (__u32)&layer_para;
	    arg[2] = 0;
	    eLIBs_fioctrl(p_disp,DISP_CMD_LAYER_SET_PARA,0,(void*)arg);
		arg[0] = lvgl_layer;
		arg[1] = 0;
		arg[2] = 0;
		eLIBs_fioctrl(p_disp,DISP_CMD_LAYER_OPEN,0,(void*)arg);

		pdispbuffer[0] = lvgl_layer;
		pdispbuffer[1] = (__u32)&disp_fb_para;
		pdispbuffer[2] = 0;
		eLIBs_fioctrl(p_disp, DISP_CMD_LAYER_GET_FB, 0, (void *)pdispbuffer);
	} 
	else
	{
	
		//__log("cnt = 1,color_p = %p\n",color_p);

		//memset(color_p,0xff, LV_HOR_RES_MAX*LV_VER_RES_MAX*4);
		
		//time11 = esKRNL_TimeGet();
		esMEMS_CleanFlushDCacheRegion((__u32)color_p, LV_HOR_RES_MAX*LV_VER_RES_MAX*4);
		disp_fb_para.addr[0] = (__u32)color_p;
		arg[0] = lvgl_layer;
		arg[1] = (__u32)&disp_fb_para;
		arg[2] = 0;
		eLIBs_fioctrl(p_disp,DISP_CMD_LAYER_SET_FB,0,(void *)arg);
		
		//eLIBs_printf("take = %d\n",esKRNL_TimeGet()-time11);
		//eLIBs_printf("flush\n");
	}
#endif
    /* IMPORTANT!!!
     * Inform the graphics library that you are ready with the flushing*/


    lv_disp_flush_ready(disp_drv);
}


/*OPTIONAL: GPU INTERFACE*/
#if LV_USE_GPU

/* If your MCU has hardware accelerator (GPU) then you can use it to blend to memories using opacity
 * It can be used only in buffered mode (LV_VDB_SIZE != 0 in lv_conf.h)*/
static void gpu_blend(lv_disp_drv_t * disp_drv, lv_color_t * dest, const lv_color_t * src, uint32_t length, lv_opa_t opa)
{
    /*It's an example code which should be done by your GPU*/
    uint32_t i;
    for(i = 0; i < length; i++) {
        dest[i] = lv_color_mix(dest[i], src[i], opa);
    }
}

/* If your MCU has hardware accelerator (GPU) then you can use it to fill a memory with a color
 * It can be used only in buffered mode (LV_VDB_SIZE != 0 in lv_conf.h)*/
static void gpu_fill(lv_disp_drv_t * disp_drv, lv_color_t * dest_buf, lv_coord_t dest_width,
                    const lv_area_t * fill_area, lv_color_t color)
{
    /*It's an example code which should be done by your GPU*/
    int32_t x, y;
    dest_buf += dest_width * fill_area->y1; /*Go to the first line*/

    for(y = fill_area->y1; y <= fill_area->y2; y++) {
        for(x = fill_area->x1; x <= fill_area->x2; x++) {
            dest_buf[x] = color;
        }
        dest_buf+=dest_width;    /*Go to the next line*/
    }
}

#endif  /*LV_USE_GPU*/

#else /* Enable this file at the top */

/* This dummy typedef exists purely to silence -Wpedantic. */
typedef int keep_pedantic_happy;
#endif
