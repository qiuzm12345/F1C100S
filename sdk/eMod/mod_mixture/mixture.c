
#include "mixture.h"
#include "mixture_Picture.h"

#define LOGO_PATH	"d:\\res\\picture\\"
//#define LOGO_PATH	"f:\\pic_logo\\"

mod_mixture_t   mixture;
#define ALIGN_TO_16B(x)   ((((x) + (1 <<  4) - 1) >>  4) <<  4)
#define ALIGN_TO_32B(x)   ((((x) + (1 <<  5) - 1) >>  5) <<  5)
typedef enum
{
	STATIC_LOGO = 0,
	CHANGE_LOGO,
	ANIMATION
} startup_type_t;


typedef enum
{
	JPG = 0,
	BMP
}picture_type_t;


typedef struct
{
    __u32 width;
    __u32 height;
} JPG_SIZE;
typedef struct
{
	__u32 mid;
	startup_type_t stype;
	picture_type_t ptype;
	__u32 b_stop;
	__u32 logo_enlarge;
	__u32 boot_logo_en;
	__hdle logo_layer;
	__u32 picture_size;
	__u8 *picture_addr;
	__u32 picture_index;

	_jpeg_frame_info *jpeg_info;
	__u32 jpeg_yuv_size;

	Picture_t *picture;

	__u32 t_animation_task;
	__u32 total_frame;
	__u32 cur_frame;
	__u32 inter_time;
	__u32 b_animation;
	__u8 *frame_addr;
	__u32 frame_size;

	__u32 carback_en;
	__u32 t_carback_task;
	__u32 b_carback;
	__krnl_event_t *cvbs_sem;
	__krnl_event_t *anim_sem;

} mod_logo_data_t;

static mod_logo_data_t *plogo_data = NULL;
static __hdle nosi_layer = NULL;
static Picture_t * picture_nosi = NULL;
static __u32 task_id;
static __u8 ppctl;

__s32 read_picture_index(void)
{
	__u8 str;
	__u32 read_len;
	__s32 value = -1;
	ES_FILE *fp = NULL;

	fp = eLIBs_fopen(LOGO_PATH"index.bin", "rb");
    if (fp == NULL)
    {
        __err("open file err\n");
        goto err;
    }

	read_len = eLIBs_fread(&str, 1, 1, fp);
	if (read_len != 1)
    {
        __err("fread fail...\n");
        goto err;
    }
	value = eLIBs_atoi(&str);

	err:
    if (fp)
    {
        eLIBs_fclose(fp);
    }
    return value;
}


__s32 LoadDataFromFile(const __u8 *path, __u8 **data, __u32 *size)
{
    ES_FILE *fp = NULL;
    __u8 *tmpBuf;
    __u32 fileLen;
    __u32 realLen;

    fp = eLIBs_fopen(path, "rb");
    if (fp == NULL)
    {
        __err("open file err\n");
        goto err;
    }

    eLIBs_fllseek(fp, 0, SEEK_END);
    fileLen = eLIBs_flltell(fp);
    __inf("fileLen=%d\n", fileLen);

   // tmpBuf = eLIBs_malloc(fileLen);
	   tmpBuf = (__u8*)esMEMS_Palloc(((fileLen + 1023) >> 10), 0);
    if (tmpBuf == NULL)
    {
        __err("palloc err\n");
        goto err;
    }

    eLIBs_fllseek(fp, 0, SEEK_SET);
    realLen = eLIBs_fread(tmpBuf, 1, fileLen, fp);
    if (realLen != fileLen)
    {
        __err("fread fail...\n");
        goto err;
    }
	*data = tmpBuf;
	*size = realLen;
	return realLen;

	err:
	if(tmpBuf)
	{
     	esMEMS_Pfree((void *)tmpBuf, ((realLen + 1023) >> 10));
	}

    if (fp)
    {
        eLIBs_fclose(fp);
    }
    return -1;

}


__s32 plogo_data_init(void)
{
	__u32 addr = 0;
	__u32 size = 0;
	__s32 param = 0;
	__u8 path[64];

	if (esCFG_GetKeyValue("mixture_para", "boot_logo_en", &param, 1) != EPDK_OK)
	{
		param = 0;
	}
	plogo_data->boot_logo_en = param;

	if (esCFG_GetKeyValue("mixture_para", "logo_type", &param, 1) != EPDK_OK)//one pic   few pic  animation
    {
        param = 0;
    }
	plogo_data->stype = (startup_type_t)param;

	if (esCFG_GetKeyValue("mixture_para", "picture_type", &param, 1) != EPDK_OK)//JPG BMP
    {
        param = 0;
    }
	plogo_data->ptype = (picture_type_t)param;

	if (esCFG_GetKeyValue("mixture_para", "carback_en", &param, 1) != EPDK_OK)
    {
        param = 0;
    }
	plogo_data->carback_en = param;

	if (esCFG_GetKeyValue("mixture_para", "logo_enlarge", &param, 1) != EPDK_OK)
    {
        param = 0;
    }
	plogo_data->logo_enlarge = param;


//	__log(" stype=%d, ptype=%d, carback_en=%d, logo_enlarge=%d\n",plogo_data->stype, plogo_data->ptype, plogo_data->carback_en, plogo_data->logo_enlarge);

	if (plogo_data->stype == STATIC_LOGO)
	{
		if(plogo_data->boot_logo_en)
		{
			esKSRV_get_logo_info(&addr, &size);

		if(addr == NULL || size == 0)
		{
			__err("boot addr is null failed\n");
			return -1;
		}
			plogo_data->picture_addr = (__u8 *)addr;
			plogo_data->picture_size = size;
			__log("picture addr=0x%x, size=%d\n", plogo_data->picture_addr, plogo_data->picture_size);
		}
		else
		{
			plogo_data->picture_index = 1;
			eLIBs_sprintf(path, LOGO_PATH"logo%d.bin", plogo_data->picture_index);
			LoadDataFromFile(path, &plogo_data->picture_addr, &plogo_data->picture_size);
			__inf("picture index=%d, addr=0x%x, size=%d\n", plogo_data->picture_index,
				plogo_data->picture_addr, plogo_data->picture_size);
		}
	}
	else if (plogo_data->stype == CHANGE_LOGO)
	{
		plogo_data->picture_index = read_picture_index();
		eLIBs_sprintf(path, LOGO_PATH"logo%d.bin", plogo_data->picture_index);
		LoadDataFromFile(path, &plogo_data->picture_addr, &plogo_data->picture_size);
		__inf("picture index=%d, addr=0x%x, size=%d\n", plogo_data->picture_index,
			plogo_data->picture_addr, plogo_data->picture_size);
	}
	else if (plogo_data->stype == ANIMATION)
	{
		if (esCFG_GetKeyValue("mixture_para", "ani_total_frame", &param, 1) != EPDK_OK)
	    {
	        param = 0;
	    }
		plogo_data->total_frame = param;

		if (esCFG_GetKeyValue("mixture_para", "ani_inter_time", &param, 1) != EPDK_OK)
	    {
	        param = 0;
	    }
		plogo_data->inter_time = param;
		plogo_data->cur_frame = 1;
		__log("total_frame=%d, cur_frame=%d, inter_time=%d\n", plogo_data->total_frame,
			plogo_data->cur_frame, plogo_data->inter_time);
		if(plogo_data->carback_en)
		{
			 plogo_data->cvbs_sem = esKRNL_SemCreate(0);
			 plogo_data->anim_sem = esKRNL_SemCreate(0);
		}
	}

	return 0;
}



__s32 plogo_data_uninit(void)
{
	__u8 err = 0;
	if (plogo_data->stype == STATIC_LOGO)
	{
		if (plogo_data->picture_addr)
		{
			esMEMS_Pfree(plogo_data->picture_addr,(plogo_data->picture_size + 1023 ) /1024);
			plogo_data->picture_addr = NULL;
			plogo_data->picture_size= 0;
		}
	}
	else if (plogo_data->stype == CHANGE_LOGO)
	{
		if (plogo_data->picture_addr)
		{
			esMEMS_Pfree(plogo_data->picture_addr,(plogo_data->picture_size + 1023 ) /1024);
			plogo_data->picture_addr = NULL;
			plogo_data->picture_size= 0;
		}
	}
	else if (plogo_data->stype == ANIMATION)
	{

		if(plogo_data->carback_en)
		{
			 esKRNL_SemDel(plogo_data->cvbs_sem, OS_DEL_ALWAYS, &err);
			 esKRNL_SemDel(plogo_data->anim_sem, OS_DEL_ALWAYS, &err);
		}
	}

	return 0;
}


static __u32 get_size_jpg(JPG_SIZE *size, __u8 *pic_buf)
{
    __u8 *mark;
    __u8 temp1, temp2;
    __u32 offset;

    mark = pic_buf;

    if (!(mark[0] == 0xFF && mark[1] == 0xD8))
    {
        __err("not jpg ,get jpg size fail!, (%x, %x)\n", mark[0], mark[1]);
        mark = NULL;
        return -1;
    }

    mark += 2;
    temp1 = mark[0];
    mark += 2;
    while (temp1 == 0xFF)
    {
        offset = ((mark[1]) | (mark[0] << 8));
        mark += 2;
        //__log(" offset = %x", offset);
        mark += (offset - 2);
        temp1 = mark[0];
        temp2 = mark[1];
        mark += 2;
        if (temp2 == 0xC0 || temp2 == 0xC2)
        {
            __u8 *temp;
            mark += 3;
            temp = mark;
            size->height = ((temp[1]) | (temp[0] << 8));
            mark += 2;
            temp = mark;
            size->width = ((temp[1]) | (temp[0] << 8));
            __log("jpg picture width = %d, height = %d  ", size->width, size->height);
            temp += 2;
            break;
        }

    }
    return 0;

}


static __s32 show_jpg_logo(void)
{
    __hdle logo_p_disp = NULL;
	JPG_SIZE size;
    __u32 arg[3] = {0};
    __u32 vcoder_mod_id = 0;
    __mp *vcoder = NULL;
    __u32 logo_enlarge;
    __u32 scn_w = 0, scn_h = 0, disp_w = 0, disp_h = 0;
    __disp_layer_info_t logo_layer_para;

    eLIBs_memset(&logo_layer_para, 0x00, sizeof(logo_layer_para));
    plogo_data->jpeg_info = (_jpeg_frame_info *)esMEMS_Palloc(sizeof(_jpeg_frame_info),0);
    logo_p_disp = esFSYS_fopen("b:\\DISP\\DISPLAY", "r+");
    if (logo_p_disp == NULL)
    {
    	__log("open disp failed.\n");
        return -1;
    }

    arg[0] = DISP_LAYER_WORK_MODE_SCALER;
    arg[1] = 0;
    arg[2] = 0;
    plogo_data->logo_layer = esFSYS_fioctrl(logo_p_disp, DISP_CMD_LAYER_REQUEST, 0, (void *)arg);
    if (plogo_data->logo_layer == 0)
    {
        __err("request logo_layer fail");
		return -1;
    }

    disp_w = esFSYS_fioctrl(logo_p_disp, DISP_CMD_SCN_GET_WIDTH, 0, 0);
    disp_h = esFSYS_fioctrl(logo_p_disp, DISP_CMD_SCN_GET_HEIGHT, 0, 0);

    vcoder_mod_id = esMODS_MInstall("c:\\mod\\vcoder.mod", 0);
    if (!vcoder_mod_id)
    {
        __err("install vcoder failed...\n");
		return -1;
    }
    if (!vcoder)
    {
        vcoder = esMODS_MOpen(vcoder_mod_id, 0);
        if (!vcoder)
        {
            __err("open mod ailed!\n");
            return -1;
        }
    }

    if (plogo_data->picture_addr == 0 || plogo_data->picture_size == 0)
    {
    	__err("no picture\n");
        return -1;
    }
    plogo_data->jpeg_info->jpegData = plogo_data->picture_addr;
    plogo_data->jpeg_info->jpegData_len = plogo_data->picture_size;

    if (get_size_jpg(&size, plogo_data->picture_addr) == EPDK_FAIL)
    {
        __err("get the jpg size fail!");
		return -1;
    }
    plogo_data->jpeg_yuv_size = (ALIGN_TO_32B(size.width)) * ALIGN_TO_32B((size.height));
    plogo_data->jpeg_info->y_buf = (__u8 *)esMEMS_Palloc(((plogo_data->jpeg_yuv_size + 1023) >> 10), 0);
    plogo_data->jpeg_info->c_buf = (__u8 *)esMEMS_Palloc(((plogo_data->jpeg_yuv_size + 1023) >> 10), 0);
    if (plogo_data->jpeg_info->y_buf == NULL || plogo_data->jpeg_info->c_buf == NULL)
    {
        __err("jpeg_info->yuv_buf malloc fail,size:%d\n", plogo_data->jpeg_yuv_size);
		return -1;
    }
    //esMEMS_CleanFlushDCacheRegion((void *)plogo_data->jpeg_info->yuv_buf, plogo_data->jpeg_yuv_size);
    //esMEMS_CleanFlushDCacheRegion((void *)plogo_data->jpeg_info->yuv_buf, plogo_data->jpeg_yuv_size);
    esMODS_MIoctrl(vcoder, MPEJ_CODEC_CMD_DECODER, 0, plogo_data->jpeg_info);
    esMODS_MClose(vcoder);
    esMODS_MUninstall(vcoder_mod_id);

	logo_enlarge = plogo_data->logo_enlarge;
    if (logo_enlarge == 1)
    {
        scn_w = disp_w;
        scn_h = disp_h;
    }
    else if (logo_enlarge == 2)
    {
        scn_w = size.width * 2;
        scn_h = size.height * 2;
    }
    else
    {
        scn_w = size.width;
        scn_h = size.height;
    }

	if(scn_w > disp_w)
	{
		scn_w = disp_w;
	}
	if(scn_h > disp_h)
	{
		scn_h = disp_h;
	}
#if 0
	if(0)
	{
		ES_FILE *yfile;
		ES_FILE *ufile;
		yfile=eLIBs_fopen("f:\\y.dat","wb");
	if(yfile)
	{
	  __log("Create y.dat successed\n");
	  eLIBs_fwrite((void *)plogo_data->jpeg_info->y_buf,1,plogo_data->jpeg_info->pic_width * plogo_data->jpeg_info->pic_height,yfile);
	  eLIBs_fclose(yfile);
	}
	ufile=eLIBs_fopen("f:\\u.dat","wb");
	if(ufile)
	{
	  __log("Create u.dat successed\n");
	  eLIBs_fwrite((void *)plogo_data->jpeg_info->c_buf,1,plogo_data->jpeg_info->pic_width * plogo_data->jpeg_info->pic_height,ufile);
	  eLIBs_fclose(ufile);
	}

	}
#endif

    logo_layer_para.fb.format        = plogo_data->jpeg_info->format;
	logo_layer_para.fb.seq           = DISP_SEQ_UYVY;
    logo_layer_para.fb.mode          = DISP_MOD_MB_UV_COMBINED;
    logo_layer_para.fb.br_swap       = 1;
    logo_layer_para.fb.cs_mode      = DISP_YCC;
    logo_layer_para.mode = DISP_LAYER_WORK_MODE_SCALER;
    logo_layer_para.pipe             = 0;
    logo_layer_para.prio             = 0xFF;
    logo_layer_para.alpha_en         = 0;
    logo_layer_para.alpha_val        = 0;
    logo_layer_para.ck_enable        = 0;
    logo_layer_para.src_win.x        = 0;
    logo_layer_para.src_win.y        = 0;
    logo_layer_para.src_win.width    = plogo_data->jpeg_info->pic_width;
    logo_layer_para.src_win.height   = plogo_data->jpeg_info->pic_height;
    logo_layer_para.scn_win.x        = (disp_w - scn_w) >> 1;
    logo_layer_para.scn_win.y        = (disp_h - scn_h) >> 1;
    logo_layer_para.scn_win.width    = scn_w;
    logo_layer_para.scn_win.height   = scn_h;
    logo_layer_para.fb.addr[0]       = (__u32)plogo_data->jpeg_info->y_buf;
    logo_layer_para.fb.addr[1]       = (__u32)plogo_data->jpeg_info->c_buf;
    logo_layer_para.fb.addr[2]       = NULL;
    logo_layer_para.fb.size.width = plogo_data->jpeg_info->pic_width;
    logo_layer_para.fb.size.height = plogo_data->jpeg_info->pic_height;

    arg[0] = plogo_data->logo_layer;
    arg[1] = (__u32)&logo_layer_para;
    arg[2] = 0;
    esFSYS_fioctrl(logo_p_disp, DISP_CMD_LAYER_SET_PARA, 0, (void *)arg);
    esFSYS_fioctrl(logo_p_disp, DISP_CMD_LAYER_OPEN, 0, (void *)arg);


    esFSYS_fclose(logo_p_disp);
    return 0;

}


static __s32 show_bmp_logo(void)
{
    __u32 arg[3];
    __s32 ret;
	__u32 logo_enlarge;
	__u32 scn_w = 0, scn_h = 0;
	ES_FILE       *p_disp;
	 __s32       width, height;
    __disp_layer_info_t layer_para;

	__u8 *tmp_buf = NULL;
	__u32 tmp_size = 0;

	eLIBs_memset(&layer_para, 0, sizeof(__disp_layer_info_t));
    plogo_data->picture = (Picture_t *)eLIBs_malloc(sizeof(Picture_t));
    if (plogo_data->picture == NULL)
    {
        __err("malloc logo bmp buffer failed!");
        return -1;
    }
    eLIBs_memset(plogo_data->picture, 0, sizeof(Picture_t));

	tmp_size = plogo_data->picture_size;
	tmp_buf = eLIBs_malloc(tmp_size);
	if (tmp_buf == NULL)
	{
		__err("malloc tmp_buf buffer failed!");
        return -1;
	}
	eLIBs_memcpy(tmp_buf, plogo_data->picture_addr, plogo_data->picture_size);

	// note: this function has been aready relesed frist param memory
	ret = Parse_Pic_BMP_ByRam(tmp_buf, tmp_size, plogo_data->picture, NULL);
    if (-1 == ret)
    {
    	__err("Parse BMP pic failed\n");
        return -1;
    }
	tmp_buf = NULL;
	tmp_size = 0;

    p_disp = eLIBs_fopen("b:\\DISP\\DISPLAY", "r+");
    if (!p_disp)
    {
        __wrn("open display device fail!");
        return -1;
    }

    width  = eLIBs_fioctrl(p_disp, DISP_CMD_SCN_GET_WIDTH, 0, 0);
    height = eLIBs_fioctrl(p_disp, DISP_CMD_SCN_GET_HEIGHT, 0, 0);

    arg[0] = DISP_LAYER_WORK_MODE_SCALER;
    arg[1] = 0;
    arg[2] = 0;
    plogo_data->logo_layer = (__hdle)eLIBs_fioctrl(p_disp, DISP_CMD_LAYER_REQUEST, 0, (void *)arg);

	logo_enlarge = plogo_data->logo_enlarge;
	if (logo_enlarge == 1)
    {
        scn_w = width;
        scn_h = height;
    }
    else if (logo_enlarge == 2)
    {
        scn_w = plogo_data->picture->Width * 2;
        scn_h = plogo_data->picture->Height * 2;
    }
    else
    {
        scn_w = plogo_data->picture->Width;
        scn_h = plogo_data->picture->Height;
    }

	if(scn_w > width)
	{
		scn_w = width;
	}
	if(scn_h > height)
	{
		scn_h = height;
	}
	#if 0
	{
	ES_FILE *yfile;
	yfile=eLIBs_fopen("f:\\rgbb.dat","wb");
	if(yfile)
	{
	  __log("Create rgbb.dat successed\n");
	  eLIBs_fwrite((void *)plogo_data->picture->Buffer,1,plogo_data->picture->Width * plogo_data->picture->Height * 4,yfile);
	  eLIBs_fclose(yfile);
	}


	}
	#endif
    layer_para.mode = DISP_LAYER_WORK_MODE_SCALER;
    layer_para.fb.addr[0]       = (__u32)plogo_data->picture->Buffer;
    layer_para.fb.size.width    =  plogo_data->picture->Width;
    layer_para.fb.size.height    = plogo_data->picture->Height;
    layer_para.fb.format        = DISP_FORMAT_ARGB8888;
	layer_para.fb.seq           = DISP_SEQ_ARGB;
	layer_para.fb.mode          = DISP_MOD_INTERLEAVED;
	layer_para.fb.cs_mode       = DISP_BT601;
    layer_para.fb.br_swap       = 0;
    layer_para.ck_enable        = 0;
    layer_para.alpha_en         = 1;
    layer_para.alpha_val        = 0xff;
    layer_para.pipe             = 0;
    layer_para.src_win.x        = 0;
    layer_para.src_win.y        = 0;
    layer_para.src_win.width    = plogo_data->picture->Width;
    layer_para.src_win.height   = plogo_data->picture->Height;
    layer_para.scn_win.x        = (width - scn_w) >> 1;
    layer_para.scn_win.y        = (height - scn_h) >> 1;
    layer_para.scn_win.width    = scn_w;
    layer_para.scn_win.height   = scn_h;

    arg[0] = (__u32)plogo_data->logo_layer;
    arg[1] = (__u32)&layer_para;
    arg[2] = 0;
    eLIBs_fioctrl(p_disp, DISP_CMD_LAYER_SET_PARA, 0, (void *)arg);

    arg[0] = (__u32)plogo_data->logo_layer;
    arg[1] = 0;
    arg[2] = 0;
    eLIBs_fioctrl(p_disp, DISP_CMD_LAYER_OPEN, 0, (void *)arg);

    eLIBs_fclose(p_disp);
    return 0;
}

static void __bmp_animation(void *parg)
{
    __u32 arg[3];
	__u8 err;
	__u8 path[64];
	__u32 logo_enlarge;
	__u32 scn_w = 0, scn_h = 0;
	ES_FILE *    p_disp = NULL;
	 __s32       width, height;
    __disp_layer_info_t layer_para;

	plogo_data->b_animation = 1;
	eLIBs_memset(&layer_para, 0, sizeof(__disp_layer_info_t));
    plogo_data->picture = (Picture_t *)eLIBs_malloc(sizeof(Picture_t));
    if (plogo_data->picture == NULL)
    {
        __err("err malloc logo bmp buffer failed!");
        goto EXIT_TASK;
    }
    eLIBs_memset(plogo_data->picture, 0, sizeof(Picture_t));

    p_disp = eLIBs_fopen("b:\\DISP\\DISPLAY", "r+");
    if (!p_disp)
    {
        __err("err open display device fail!");
        goto EXIT_TASK;
    }

    width  = eLIBs_fioctrl(p_disp, DISP_CMD_SCN_GET_WIDTH, 0, 0);
    height = eLIBs_fioctrl(p_disp, DISP_CMD_SCN_GET_HEIGHT, 0, 0);

    arg[0] = DISP_LAYER_WORK_MODE_SCALER;
    arg[1] = 0;
    arg[2] = 0;
    plogo_data->logo_layer = (__hdle)eLIBs_fioctrl(p_disp, DISP_CMD_LAYER_REQUEST, 0, (void *)arg);

	eLIBs_sprintf(path, LOGO_PATH"logo%d.bin", plogo_data->cur_frame);
	LoadDataFromFile(path, &plogo_data->frame_addr, &plogo_data->frame_size);
	Parse_Pic_BMP_ByRam(plogo_data->frame_addr, plogo_data->frame_size, plogo_data->picture, NULL);
	plogo_data->frame_addr = NULL;
	plogo_data->frame_size = 0;

	logo_enlarge = plogo_data->logo_enlarge;
	if (logo_enlarge == 1)
    {
        scn_w = width;
        scn_h = height;
    }
    else if (logo_enlarge == 2)
    {
        scn_w = plogo_data->picture->Width * 2;
        scn_h = plogo_data->picture->Height * 2;
    }
    else
    {
        scn_w = plogo_data->picture->Width;
        scn_h = plogo_data->picture->Height;
    }

	if(scn_w > width)
	{
		scn_w = width;
	}
	if(scn_h > height)
	{
		scn_h = height;
	}
	//
	while(1)
	{
		if(esKRNL_TDelReq(OS_PRIO_SELF) == OS_TASK_DEL_REQ)
		{
			goto EXIT_TASK;
		}
		#if 1
	    layer_para.mode = DISP_LAYER_WORK_MODE_SCALER;
	    layer_para.fb.addr[0]       = (__u32)plogo_data->picture->Buffer;
	    layer_para.fb.size.width    =  plogo_data->picture->Width;
	    layer_para.fb.size.height    = plogo_data->picture->Height;
	    layer_para.fb.format        = DISP_FORMAT_ARGB8888;
		layer_para.fb.seq           = DISP_SEQ_ARGB;
		layer_para.fb.mode          = DISP_MOD_INTERLEAVED;
		layer_para.fb.cs_mode       = DISP_BT601;
	    layer_para.fb.br_swap       = 0;
	    layer_para.ck_enable        = 0;
	    layer_para.alpha_en         = 1;
	    layer_para.alpha_val        = 0xff;
	    layer_para.pipe             = 0;
	    layer_para.src_win.x        = 0;
	    layer_para.src_win.y        = 0;
	    layer_para.src_win.width    = plogo_data->picture->Width;
	    layer_para.src_win.height   = plogo_data->picture->Height;
	    layer_para.scn_win.x        = (width - scn_w) >> 1;
	    layer_para.scn_win.y        = (height - scn_h) >> 1;
	    layer_para.scn_win.width    = scn_w;
	    layer_para.scn_win.height   = scn_h;

	    arg[0] = (__u32)plogo_data->logo_layer;
	    arg[1] = (__u32)&layer_para;
	    arg[2] = 0;
	    eLIBs_fioctrl(p_disp, DISP_CMD_LAYER_SET_PARA, 0, (void *)arg);

	    arg[0] = (__u32)plogo_data->logo_layer;
	    arg[1] = 0;
	    arg[2] = 0;
	    eLIBs_fioctrl(p_disp, DISP_CMD_LAYER_OPEN, 0, (void *)arg);

		if (plogo_data->inter_time)
		{
			esKRNL_TimeDly(plogo_data->inter_time);
		}

		if (plogo_data->carback_en && plogo_data->b_carback)
		{
			arg[0] = plogo_data->logo_layer;
			arg[1] = 0;
			arg[2] = 0;
			eLIBs_fioctrl(p_disp, DISP_CMD_LAYER_CLOSE, 0, (void *)arg);
			eLIBs_fioctrl(p_disp, DISP_CMD_LAYER_RELEASE, 0, (void *)arg);

			esKRNL_SemPost(plogo_data->cvbs_sem);
			esKRNL_SemPend(plogo_data->anim_sem, 0, &err);
		    if (OS_NO_ERR != err)
		    {
		        __err("anim_sem pend fail, err=%d", err);
		    }

			arg[0] = DISP_LAYER_WORK_MODE_SCALER;
		    arg[1] = 0;
		    arg[2] = 0;
		    plogo_data->logo_layer = eLIBs_fioctrl(p_disp, DISP_CMD_LAYER_REQUEST, 0, (void *)arg);
		    if (plogo_data->logo_layer == 0)
		    {
		        __err("request logo_layer fail");
				goto EXIT_TASK;
		    }
		}

		plogo_data->cur_frame++;
		__log("total_frame=%d, cur_frame=%d\n", plogo_data->total_frame, plogo_data->cur_frame);
		if (plogo_data->cur_frame > plogo_data->total_frame)
		{
			goto EXIT_TASK;
		}

		eLIBs_sprintf(path, LOGO_PATH"logo%d.bin", plogo_data->cur_frame);
		LoadDataFromFile(path, &plogo_data->frame_addr, &plogo_data->frame_size);
		Parse_Pic_BMP_ByRam(plogo_data->frame_addr, plogo_data->frame_size, plogo_data->picture, plogo_data->picture->Buffer);
		plogo_data->frame_addr = NULL;
		plogo_data->frame_size = 0;
		#endif
	}

	EXIT_TASK:
	plogo_data->b_animation = 0;
	if(p_disp)
	{
		eLIBs_fclose(p_disp);
		p_disp = NULL;
	}
	esKRNL_TDel(EXEC_prioself);
}

static void __jpg_animation()//mod_logo_data_t *plogo_data
{
	__hdle logo_p_disp = NULL;
    JPG_SIZE size;
    __u32 arg[3] = {0};
    __u32 vcoder_mod_id = 0;
    __mp *vcoder = NULL;
    __u32 logo_enlarge;
    __u32 scn_w = 0, scn_h = 0, disp_w = 0, disp_h = 0;
    __disp_layer_info_t logo_layer_para;
	__u8 path[64];
	__u8 err;

	plogo_data->b_animation = 1;
	eLIBs_memset(&logo_layer_para, 0x00, sizeof(logo_layer_para));
    plogo_data->jpeg_info = (_jpeg_frame_info *)esMEMS_Malloc(0, sizeof(_jpeg_frame_info));
    logo_p_disp = esFSYS_fopen("b:\\DISP\\DISPLAY", "r+");
    if (logo_p_disp == NULL)
    {
    	__err("open disp failed.\n");
        goto EXIT_TASK;
    }

	arg[0] = DISP_LAYER_WORK_MODE_SCALER;
    arg[1] = 0;
    arg[2] = 0;
    plogo_data->logo_layer = esFSYS_fioctrl(logo_p_disp, DISP_CMD_LAYER_REQUEST, 0, (void *)arg);
    if (plogo_data->logo_layer == 0)
    {
        __log("request logo_layer fail");
		goto EXIT_TASK;
    }

    disp_w = esFSYS_fioctrl(logo_p_disp, DISP_CMD_SCN_GET_WIDTH, 0, 0);
    disp_h = esFSYS_fioctrl(logo_p_disp, DISP_CMD_SCN_GET_HEIGHT, 0, 0);

    vcoder_mod_id = esMODS_MInstall("c:\\mod\\vcoder.mod", 0);
    if (!vcoder_mod_id)
    {
        __err("install vcoder failed...\n");
		goto EXIT_TASK;
    }

    if (!vcoder)
    {
        vcoder = esMODS_MOpen(vcoder_mod_id, 0);
        if (!vcoder)
        {
            __err("open mod ailed!\n");
            goto EXIT_TASK;
        }
    }

	eLIBs_sprintf(path, LOGO_PATH"logo%d.bin", plogo_data->cur_frame);
	LoadDataFromFile(path, &plogo_data->frame_addr, &plogo_data->frame_size);
    plogo_data->jpeg_info->jpegData = plogo_data->frame_addr;
	plogo_data->jpeg_info->jpegData_len = plogo_data->frame_size;

	if (get_size_jpg(&size, plogo_data->frame_addr) == EPDK_FAIL)
	{
		__err("get the jpg size fail!");
		goto EXIT_TASK;
	}

	logo_enlarge = plogo_data->logo_enlarge;
	if (logo_enlarge == 1)
    {
        scn_w = disp_w;
        scn_h = disp_h;
    }
    else if (logo_enlarge == 2)
    {
        scn_w = size.width * 2;
        scn_h = size.height * 2;
    }
    else
    {
        scn_w = size.width;
        scn_h = size.height;
    }

	if(scn_w > disp_w)
	{
		scn_w = disp_w;
	}
	if(scn_h > disp_h)
	{
		scn_h = disp_h;
	}

	plogo_data->jpeg_yuv_size = (ALIGN_TO_16B(size.width)) * (ALIGN_TO_16B(size.height));
	plogo_data->jpeg_info->y_buf = (__u8 *)esMEMS_Palloc(((plogo_data->jpeg_yuv_size + 1023) >> 10), 0);
	plogo_data->jpeg_info->c_buf = (__u8 *)esMEMS_Palloc(((plogo_data->jpeg_yuv_size + 1023) >> 10), 0);
	if(plogo_data->jpeg_info->y_buf == NULL || plogo_data->jpeg_info->c_buf == NULL)
	{
		__err("jpeg_info->yuv_buf malloc fail,size:%d\n", plogo_data->jpeg_yuv_size);
		goto EXIT_TASK;
	}
//	esMEMS_CleanFlushDCacheRegion((void *)plogo_data->jpeg_info->y_buf, plogo_data->jpeg_yuv_size/2);
//	esMEMS_CleanFlushDCacheRegion((void *)plogo_data->jpeg_info->c_buf, plogo_data->jpeg_yuv_size/2);
	while (1)
    {
	    esMODS_MIoctrl(vcoder, MPEJ_CODEC_CMD_DECODER, 0, plogo_data->jpeg_info);
		esKRNL_TimeDly(1);
		#if 0
	if(0)
	{
		ES_FILE *yfile;
		ES_FILE *cfile;
		char yname[50];
		char cname[50];

		eLIBs_sprintf(yname, "f:\\ani_y%d.dat", plogo_data->cur_frame);
		eLIBs_sprintf(cname, "f:\\ani_c%d.dat", plogo_data->cur_frame);

		yfile=eLIBs_fopen(yname,"wb");
		if(yfile)
		{
		  __log("Create y%d.dat successed\n",plogo_data->cur_frame);
		  eLIBs_fwrite((void *)plogo_data->jpeg_info->y_buf,1,plogo_data->jpeg_info->pic_width * plogo_data->jpeg_info->pic_height/2,yfile);
		  eLIBs_fclose(yfile);
		}
		cfile=eLIBs_fopen(cname,"wb");
		if(cfile)
		{
		  __log("Create c%d.dat successed\n",plogo_data->cur_frame);
		  eLIBs_fwrite((void *)plogo_data->jpeg_info->c_buf,1,plogo_data->jpeg_info->pic_width * plogo_data->jpeg_info->pic_height/2,cfile);
		  eLIBs_fclose(cfile);
		}
	}
	#endif
	    logo_layer_para.fb.format        = plogo_data->jpeg_info->format;
	    logo_layer_para.fb.seq           = DISP_SEQ_UVUV;
	    logo_layer_para.fb.mode          = DISP_MOD_MB_UV_COMBINED;
	    logo_layer_para.fb.br_swap       = 1;
	    logo_layer_para.fb.cs_mode      = DISP_YCC;
	    logo_layer_para.mode 			= DISP_LAYER_WORK_MODE_SCALER;
	    logo_layer_para.pipe             = 0;
	    logo_layer_para.prio             = 0xFF;
	    logo_layer_para.alpha_en         = 0;
	    logo_layer_para.alpha_val        = 0;
	    logo_layer_para.ck_enable        = 0;
	    logo_layer_para.src_win.x        = 0;
	    logo_layer_para.src_win.y        = 0;
	    logo_layer_para.src_win.width    = plogo_data->jpeg_info->pic_width;
	    logo_layer_para.src_win.height   = plogo_data->jpeg_info->pic_height;
	    logo_layer_para.scn_win.x        = (disp_w - scn_w) >> 1;
	    logo_layer_para.scn_win.y        = (disp_h - scn_h) >> 1;
	    logo_layer_para.scn_win.width    = scn_w;
	    logo_layer_para.scn_win.height   = scn_h;
	    logo_layer_para.fb.addr[0]       = (__u32)plogo_data->jpeg_info->y_buf;
	    logo_layer_para.fb.addr[1]       = (__u32)plogo_data->jpeg_info->c_buf;
	    logo_layer_para.fb.addr[2]       = NULL;
	    logo_layer_para.fb.size.width = plogo_data->jpeg_info->pic_width;
	    logo_layer_para.fb.size.height = plogo_data->jpeg_info->pic_height;
	    arg[0] = plogo_data->logo_layer;
	    arg[1] = (__u32)&logo_layer_para;
	    arg[2] = 0;
	    esFSYS_fioctrl(logo_p_disp, DISP_CMD_LAYER_SET_PARA, 0, (void *)arg);
	    esFSYS_fioctrl(logo_p_disp, DISP_CMD_LAYER_OPEN, 0, (void *)arg);

		if (plogo_data->inter_time)
		{
			esKRNL_TimeDly(plogo_data->inter_time);
		}

		if (plogo_data->carback_en && plogo_data->b_carback)
		{
			arg[0] = plogo_data->logo_layer;
			arg[1] = 0;
			arg[2] = 0;
			esFSYS_fioctrl(logo_p_disp, DISP_CMD_LAYER_CLOSE, 0, (void *)arg);
			esFSYS_fioctrl(logo_p_disp, DISP_CMD_LAYER_RELEASE, 0, (void *)arg);

			esKRNL_SemPost(plogo_data->cvbs_sem);
			esKRNL_SemPend(plogo_data->anim_sem, 0, &err);
		    if (OS_NO_ERR != err)
		    {
		        __err("anim_sem pend fail, err=%d", err);
		    }

			arg[0] = DISP_LAYER_WORK_MODE_SCALER;
		    arg[1] = 0;
		    arg[2] = 0;
		    plogo_data->logo_layer = esFSYS_fioctrl(logo_p_disp, DISP_CMD_LAYER_REQUEST, 0, (void *)arg);
		    if (plogo_data->logo_layer == 0)
		    {
		        __err("request logo_layer fail");
				goto EXIT_TASK;
		    }
		}

		plogo_data->cur_frame++;
		__msg("cur_frame=%d, total_frame=%d\n", plogo_data->cur_frame, plogo_data->total_frame);
		if (plogo_data->cur_frame > plogo_data->total_frame)
		{
				break;
		}
		esKRNL_TimeDly(1);

		if(plogo_data->frame_addr)
		{
	     	esMEMS_Pfree((void *)plogo_data->frame_addr, ((plogo_data->frame_size + 1023) >> 10));
			plogo_data->frame_addr = NULL;
			plogo_data->frame_size = 0;
		}

		eLIBs_sprintf(path, LOGO_PATH"logo%d.bin", plogo_data->cur_frame);
		LoadDataFromFile(path, &plogo_data->frame_addr, &plogo_data->frame_size);
	    plogo_data->jpeg_info->jpegData = plogo_data->frame_addr;
		plogo_data->jpeg_info->jpegData_len = plogo_data->frame_size;

    }

	EXIT_TASK:
	plogo_data->b_animation = 0;
	if(plogo_data->frame_addr)
	{
		eLIBs_free(plogo_data->frame_addr);
		plogo_data->frame_addr = NULL;
		plogo_data->frame_size = 0;
	}

	if(vcoder)
	{
		esMODS_MClose(vcoder);
		vcoder = NULL;
	}
	if (vcoder_mod_id)
	{
		esMODS_MUninstall(vcoder_mod_id);
		vcoder_mod_id = 0;
	}

    esKRNL_TDel(EXEC_prioself);
}

__s32 close_bmp_logo(void)
{
	__u32 arg[3] = {0};
	__hdle logo_p_disp = NULL;

	logo_p_disp = esFSYS_fopen("b:\\DISP\\DISPLAY", "r+");
    if (logo_p_disp == NULL)
    {
    	__err("open disp failed.\n");
        return -1;
    }

	// not close this layer, and background receive this layer
	//if(plogo_data->b_stop != 1)
	{
		arg[0] = plogo_data->logo_layer;
	    arg[1] = 0;
	    arg[2] = 0;
	    esFSYS_fioctrl(logo_p_disp, DISP_CMD_LAYER_CLOSE, 0, (void *)arg);
		esFSYS_fioctrl(logo_p_disp, DISP_CMD_LAYER_RELEASE, 0, (void *)arg);
	}

	if (plogo_data->picture)
    {
        if (plogo_data->picture->Buffer)
        {
        	esMEMS_Pfree(plogo_data->picture->Buffer, ((plogo_data->picture->BufferSize + 1023) >> 10));
			plogo_data->picture->Buffer = NULL;
        }
        eLIBs_free(plogo_data->picture);
        plogo_data->picture = NULL;
    }

	esFSYS_fclose(logo_p_disp);
	return 0;
}


__s32 close_jpg_logo(void)
{
	__u32 arg[3] = {0};
	__hdle logo_p_disp = NULL;

	logo_p_disp = esFSYS_fopen("b:\\DISP\\DISPLAY", "r+");
    if (logo_p_disp == NULL)
    {
    	__err("open disp failed.\n");
        return -1;
    }
	// not close this layer, and background release this layer
	//if(plogo_data->b_stop != 1)
	{
		arg[0] = plogo_data->logo_layer;
	    arg[1] = 0;
	    arg[2] = 0;
	    esFSYS_fioctrl(logo_p_disp, DISP_CMD_LAYER_CLOSE, 0, (void *)arg);
		esFSYS_fioctrl(logo_p_disp, DISP_CMD_LAYER_RELEASE, 0, (void *)arg);
	}

	if (plogo_data->jpeg_info)
    {
        if (plogo_data->jpeg_info->y_buf && plogo_data->jpeg_info->c_buf)
        {
            esMEMS_Pfree((void *)plogo_data->jpeg_info->y_buf, ((plogo_data->jpeg_yuv_size + 1023) >> 10));
            esMEMS_Pfree((void *)plogo_data->jpeg_info->c_buf, ((plogo_data->jpeg_yuv_size + 1023) >> 10));
            plogo_data->jpeg_info->y_buf = NULL;
            plogo_data->jpeg_info->c_buf = NULL;
        }
        esMEMS_Pfree(plogo_data->jpeg_info,sizeof(_jpeg_frame_info));
        plogo_data->jpeg_info = NULL;
    }

	esFSYS_fclose(logo_p_disp);
	return 0;
}



__s32 show_picture(void)
{
	if (plogo_data->ptype == JPG)
	{
		show_jpg_logo();
	}
	else if(plogo_data->ptype == BMP)
	{
		show_bmp_logo();
	}

	return 0;
}

__s32 stop_picture(void)
{
	if (plogo_data->ptype == JPG)
	{
		close_jpg_logo();
	}
	else if(plogo_data->ptype == BMP)
	{
		close_bmp_logo();
	}
	return 0;
}


__s32 close_jpg_animation(void)
{
	__u32 arg[3] = {0};
	__hdle logo_p_disp = NULL;

	logo_p_disp = esFSYS_fopen("b:\\DISP\\DISPLAY", "r+");
    if (logo_p_disp == NULL)
    {
    	__log("open disp failed.\n");
        return -1;
    }

	//if(plogo_data->b_stop != 1)
	{
		arg[0] = plogo_data->logo_layer;
	    arg[1] = 0;
	    arg[2] = 0;
	    esFSYS_fioctrl(logo_p_disp, DISP_CMD_LAYER_CLOSE, 0, (void *)arg);
		esFSYS_fioctrl(logo_p_disp, DISP_CMD_LAYER_RELEASE, 0, (void *)arg);
	}

	if (plogo_data->jpeg_info)
    {
        if (plogo_data->jpeg_info->y_buf || plogo_data->jpeg_info->c_buf)
        {
            esMEMS_Pfree((void *)plogo_data->jpeg_info->y_buf, ((plogo_data->jpeg_yuv_size + 1023) >> 10));
            esMEMS_Pfree((void *)plogo_data->jpeg_info->c_buf, ((plogo_data->jpeg_yuv_size + 1023) >> 10));
            plogo_data->jpeg_info->y_buf = NULL;
            plogo_data->jpeg_info->c_buf = NULL;
        }
        esMEMS_Pfree(plogo_data->jpeg_info,sizeof(_jpeg_frame_info));
        plogo_data->jpeg_info = NULL;
    }

	esFSYS_fclose(logo_p_disp);
	return 0;
}

__s32 close_bmp_animation(void)
{
	__u32 arg[3] = {0};
	__hdle logo_p_disp = NULL;

	logo_p_disp = esFSYS_fopen("b:\\DISP\\DISPLAY", "r+");
    if (logo_p_disp == NULL)
    {
    	__err("open disp failed.\n");
        return -1;
    }

	//if(plogo_data->b_stop != 1)
	{
		arg[0] = plogo_data->logo_layer;
	    arg[1] = 0;
	    arg[2] = 0;
	    esFSYS_fioctrl(logo_p_disp, DISP_CMD_LAYER_CLOSE, 0, (void *)arg);
		esFSYS_fioctrl(logo_p_disp, DISP_CMD_LAYER_RELEASE, 0, (void *)arg);
	}

	if (plogo_data->picture)
    {
        if (plogo_data->picture->Buffer)
        {
        	esMEMS_Pfree(plogo_data->picture->Buffer, ((plogo_data->picture->BufferSize + 1023) >> 10));
			plogo_data->picture->Buffer = NULL;
        }
        eLIBs_free(plogo_data->picture);
        plogo_data->picture = NULL;
    }

	esFSYS_fclose(logo_p_disp);
	return 0;
}

static void __animation_task(void *p_arg)
{
	if (plogo_data->ptype == JPG)
	{
		__jpg_animation();
	}
	else if(plogo_data->ptype == BMP)
	{
		__bmp_animation(plogo_data);
	}
}

static void stop_animation(void)
{

	if (plogo_data->t_animation_task)
	{
		while (1)
		{
			if (esKRNL_TDelReq(plogo_data->t_animation_task) == OS_TASK_NOT_EXIST)
			{
				__log("task animation not exist\n");
				break;
			}
			esKRNL_TimeDly(1);
		}
		plogo_data->t_animation_task = 0;
	}
	if (plogo_data->ptype == JPG)
	{
		close_jpg_animation();
	}
	else if(plogo_data->ptype == BMP)
	{
		close_bmp_animation();
	}


}

static void open_lcd_disp(void)
{
	ES_FILE      *p_disp;

	p_disp = eLIBs_fopen("b:\\DISP\\DISPLAY", "r+");
	if(!p_disp)
	{
		__log("open display device fail!\n");
		return;
	}

	eLIBs_fioctrl(p_disp, DISP_CMD_LCD_ON, 0, 0);

	eLIBs_fclose(p_disp);


	return;
}

static __u32 mixture_check_io(void)
{
    __u8   byte;
    __u32  ret;
    __hdle hPins;
	__s32   io_used;
	__s32   io_data;

	user_gpio_set_t gpio_set;

	if(esCFG_GetKeyValue("mixture_para","carback_io_used",&io_used,1) != EPDK_OK)
	{
		eLIBs_printf("get back_io_used failed!\n");
		io_used=0;
	}

	if(esCFG_GetKeyValue("mixture_para","carback_io_data",&io_data,1) != EPDK_OK)
	{
		eLIBs_printf("get back_io_data failed!\n");
		io_data=0;
	}

	if(io_used == 0)
	{
		__wrn("io_used is invalid!\n");
		return -1;
	}

    ret = esCFG_GetGPIOSecData("carback_input_io", (void *)&gpio_set, 1);
	hPins = esPINS_PinGrpReq(&gpio_set,1);

	esPINS_SetPinIO(hPins,0,NULL);
	esPINS_SetPinPull(hPins,1,NULL);


	byte = 0;

	//for(i=0;i<8;i++)
	//{
		ret = esPINS_ReadPinData(hPins,0);

		if(io_data == 1)
		{
			if(ret == 0)
			{
				byte = 1;
			}
		}
		else
		{
			if(ret == 1)
			{
				byte = 1;
			}
		}

	//}

	if(byte == 0)
	{
		ret = esPINS_PinGrpRel(hPins, 0);
//		__log("av in singal is checked xx\n");
		return 0;
    }
	else
	{
		ret = esPINS_PinGrpRel(hPins, 0);
//		__log("av in singal is not checked bb\n");
		return -1;
	}

}
static __mp *mod_video_play;
static __u8 mid_video_play;

static __s32 carback_video_init(void)
{
	__s32 index = 0;
	mid_video_play = esMODS_MInstall("c:\\mod\\video_play.mod", 0);
	if(!mid_video_play)
	{
		__wrn("install video_play mod fail!\n");
		return EPDK_FAIL;
	}
	if(esCFG_GetKeyValue("kernel_cvbs_para","select_tvd_uvc",&index,1) != EPDK_OK)
	{
		index = 0;
	}
	mod_video_play = esMODS_MOpen(mid_video_play, index);
	if(!mod_video_play)
	{
		__wrn("video_play mod failed!\n");
		return EPDK_FAIL;
	}
  	return EPDK_OK;
}

static __s32 carback_video_open(void)
{
    __s32 channel_select = 0, dir = 0;

	if(mod_video_play)
	{
        if (esCFG_GetKeyValue("mixture_para", "channel_select", &channel_select, 1) != EPDK_OK)
        {
            channel_select = 0;
        }
        if (esCFG_GetKeyValue("mixture_para", "dir", &dir, 1) != EPDK_OK)
        {
            dir = 0;
        }
		esMODS_MIoctrl(mod_video_play, VIDEO_PLAY_SET_ROTATE_ANGLE, dir, 0);
		esMODS_MIoctrl(mod_video_play, VIDEO_PLAY_SET_CHANNEL, channel_select, 0);
		return esMODS_MIoctrl(mod_video_play, VIDEO_PLAY_START, 0, 0);
	}
  	return EPDK_FAIL;
}

static __s32 carback_video_get_status(void)
{
	if(mod_video_play)
	{
		return esMODS_MIoctrl(mod_video_play, VIDEO_PLAY_GET_SIGNALE_DECT, 0, 0);
	}
  	return EPDK_FAIL;
}


static __s32 carback_video_exit(void)
{
	if(mod_video_play)
	{
		esMODS_MClose(mod_video_play);
	}
	if(mid_video_play)
	{
		esMODS_MUninstall(mid_video_play);
	}

    return EPDK_OK;
}

static __s32 carback_video_close(void)
{
	if(mod_video_play)
	{
		return esMODS_MIoctrl(mod_video_play, VIDEO_PLAY_STOP, 0, 0);
	}
  	return EPDK_FAIL;
}
static __s32 __close_car_nosignal_disp(void)
{
	ES_FILE      * p_disp;
    __u32 arg[3];

	/*open display driver handle*/
	p_disp = eLIBs_fopen("b:\\DISP\\DISPLAY", "r+");
	if(!p_disp)
	{
		__err("open display device fail!\n");
		return EPDK_FAIL;
	}
	if(nosi_layer)
	{
		//close logo
		arg[0] = nosi_layer;
	    arg[1] = 0;
	    arg[2] = 0;
	    eLIBs_fioctrl(p_disp,DISP_CMD_LAYER_CLOSE,0,(void*)arg);
		eLIBs_fioctrl(p_disp,DISP_CMD_LAYER_RELEASE,0,(void*)arg);
		eLIBs_fclose(p_disp);
	    nosi_layer = NULL;
	}

    if(!nosi_layer)
    {
    	__err("err nosi_layer still exist!\n");
        return -1;
    }

	if(picture_nosi != NULL)
	{
		if(picture_nosi->Buffer != NULL)
		{
			esMEMS_Bfree(picture_nosi->Buffer,picture_nosi->BufferSize);
			picture_nosi->Buffer = NULL;
			picture_nosi->BufferSize = 0;
		}
		eLIBs_free(picture_nosi->Buffer);
		picture_nosi = NULL;
	}

	return EPDK_OK;
}

static __s32 __open_car_nosignal_disp(void)
{

	ES_FILE      * p_disp;
	__s32		width, height;
	__disp_layer_info_t layer_para;
    __u32 arg[3];
    __s32 ret;

	picture_nosi = (Picture_t *)eLIBs_malloc(sizeof(Picture_t));
	if(picture_nosi == NULL)
	{
		__log("malloc logo bmp buffer failed!\n");
		return EPDK_FAIL;
	}
    eLIBs_memset(picture_nosi, 0, sizeof(Picture_t));
	ret = Parse_Pic_BMP_ByPath("c:\\res\\nosignal.bmp", picture_nosi, NULL);
	if(-1 == ret)
	{
		__log("get nosingal bmp failed!\n");
		return -1;
	}

	/*open display driver handle*/
	p_disp = eLIBs_fopen("b:\\DISP\\DISPLAY", "r+");
	if(!p_disp)
	{
		__log("open display device fail!\n");
		return EPDK_FAIL;
	}

	width  = eLIBs_fioctrl(p_disp, DISP_CMD_SCN_GET_WIDTH, 0, 0);
	height = eLIBs_fioctrl(p_disp, DISP_CMD_SCN_GET_HEIGHT, 0, 0);

	__msg("width = %d, height = %d\n", width, height);
#if LOGO_USE_SCLAER_MODE
	arg[0] = DISP_LAYER_WORK_MODE_SCALER;
#else
    arg[0] = DISP_LAYER_WORK_MODE_NORMAL;
#endif
	arg[1] = 0;
    arg[2] = 0;
    nosi_layer = eLIBs_fioctrl(p_disp, DISP_CMD_LAYER_REQUEST, 0, (void*)arg);

#if LOGO_USE_SCLAER_MODE
	layer_para.mode = DISP_LAYER_WORK_MODE_SCALER;
#else
    layer_para.mode = DISP_LAYER_WORK_MODE_NORMAL;
#endif


    layer_para.fb.addr[0]       = (__u32)picture_nosi->Buffer;
    layer_para.fb.size.width    =  picture_nosi->Width;
    layer_para.fb.size.height    = picture_nosi->Height;
    layer_para.fb.mode          = DISP_MOD_INTERLEAVED;
    layer_para.fb.format        = DISP_FORMAT_ARGB8888;
    layer_para.fb.br_swap       = 0;
    layer_para.fb.seq           = DISP_SEQ_ARGB;
    layer_para.ck_enable        = 0;
    layer_para.alpha_en         = 1;
    layer_para.alpha_val        = 0xff;
    layer_para.pipe             = 0;
    layer_para.src_win.x        = 0;
    layer_para.src_win.y        = 0;
    layer_para.src_win.width    = picture_nosi->Width;
	layer_para.src_win.height   = picture_nosi->Height;


#if LOGO_USE_SCLAER_MODE
    layer_para.scn_win.x        = 0;
    layer_para.scn_win.y        = 0;
    layer_para.scn_win.width    = width;
    layer_para.scn_win.height   = height;
#else
    layer_para.scn_win.x        = (width-picture_nosi->Width)>>1;
    layer_para.scn_win.y        = (height-picture_nosi->Height)>>1;
    layer_para.scn_win.width    = picture_nosi->Width;
    layer_para.scn_win.height   = picture_nosi->Height;

#endif


	__msg("picture_nosi->Width = %d, picture_nosi->Height = %d\n", picture_nosi->Width, picture_nosi->Height);


	arg[0] = nosi_layer;
    arg[1] = (__u32)&layer_para;
    arg[2] = 0;
    eLIBs_fioctrl(p_disp,DISP_CMD_LAYER_SET_PARA,0,(void*)arg);

    arg[0] = nosi_layer;
    arg[1] = 0;
    arg[2] = 0;
	eLIBs_fioctrl(p_disp,DISP_CMD_LAYER_TOP,0,(void*)arg);
    eLIBs_fioctrl(p_disp,DISP_CMD_LAYER_OPEN,0,(void*)arg);
	eLIBs_fclose(p_disp);
}


static void __carback_task(void *p_arg)
{
	__u8 err;
	__s32 nosignal_pic_enable = 0;
	__s32 video_status = 0;
	__s32 nosignal_pic_showed = 0;
	ES_FILE *fp = NULL;

	if (esCFG_GetKeyValue("mixture_para", "nosignal_pic_enable", &nosignal_pic_enable, 1) != EPDK_OK)
    {
        nosignal_pic_enable = 0;
    }
	__log("nosignal_pic_enable=%d\n", nosignal_pic_enable);

    if (mixture_check_io() != 0)
    {
        __log("not det carback\n");
		 goto EXIT_TASK;
    }
	// waiting for mount part D: plugin
	while((fp = eLIBs_fopen("c:\\mod\\video_play.mod", "rb")) == NULL)
	{
		esKRNL_TimeDly(1);
	}
	eLIBs_fclose(fp);

	__log("enter carback!\n");
	plogo_data->b_carback = 1;
	if(plogo_data->stype == STATIC_LOGO || plogo_data->stype == CHANGE_LOGO)
	{
		stop_picture();
	}
	else if (plogo_data->stype == ANIMATION)
	{
	    esKRNL_SemPend(plogo_data->cvbs_sem, 0, &err);
	    if (OS_NO_ERR != err)
	    {
	        __log("cvbs pend fail, err=%d\n", err);
	    }
	}

	carback_video_init();
    carback_video_open();

	while (1)
    {
    	#if 0
    	debug_count++;
		if(debug_count >= 500)
		{
			if (nosignal_pic_enable == 1)
			{
				if(nosignal_pic_showed == 1)
				{
					__log("close nosignal picture\n");
					close_nosignal_bmp_picture();
					nosignal_pic_showed = 0;
				}
			}
			break;
		}
		#endif

		if (mixture_check_io() != 0)
		{
			if (nosignal_pic_enable == 1)
			{
				if(nosignal_pic_showed == 1)
				{
					__log("close nosignal picture\n");
					__close_car_nosignal_disp();
					nosignal_pic_showed = 0;
				}
			}
			break;
		}

		if (nosignal_pic_enable == 1)
		{
			video_status = carback_video_get_status();
			// nosignal show a bmp picture
			if (video_status == 0)
			{
				if(nosignal_pic_showed == 0)
				{
					//__log("show nosignal picture\n");
					__open_car_nosignal_disp();
					nosignal_pic_showed = 1;
				}
			}
			else
			{
				if(nosignal_pic_showed == 1)
				{
					//__log("close nosignal picture\n");
					__open_car_nosignal_disp();
					nosignal_pic_showed = 0;
				}
			}
		}

		esKRNL_TimeDly(10);
    }

	carback_video_close();
	carback_video_exit();
	if(plogo_data->stype == STATIC_LOGO || plogo_data->stype == CHANGE_LOGO)
	{
		show_picture();
	}
	else if (plogo_data->stype == ANIMATION)
	{
		esKRNL_SemPost(plogo_data->anim_sem);
	}
	esKRNL_TimeDly(100);
	plogo_data->b_carback = 0;
	__log("exit carback!\n");

	EXIT_TASK:
    esKRNL_TDel(EXEC_prioself);
}
//----------------------------------------------------------------------------------------------

__s32 MIXTURE_MInit(void)
{
	__inf("mixture install !\n");

	return EPDK_OK;
}

__s32 MIXTURE_MExit(void)
{
		__inf("mixture uinstall !\n");
	return EPDK_OK;
}

__mp * MIXTURE_MOpen(__u32 mid, __u32 mode)
{
	__inf("mixture open !\n");
	if(plogo_data != NULL)
	{
		__log("the mod aready insmod...\n");
		return (__mp *)plogo_data;

	}
	plogo_data = (mod_logo_data_t *)eLIBs_malloc(sizeof(mod_logo_data_t));
	if(plogo_data == NULL)
	{
		__err("malloc fail...\n");
		return (__mp *)0;
	}
	eLIBs_memset(plogo_data, 0, sizeof(mod_logo_data_t));

	plogo_data->mid = mid;
	plogo_data_init();
	return (__mp *)plogo_data;
}


__s32 MIXTURE_MClose(__mp* mp)
{
	__inf("mixture close !\n");
	plogo_data_uninit();
	if (plogo_data)
	{
		eLIBs_free(plogo_data);
		plogo_data  = NULL;
	}
	return EPDK_OK;
}



__u32 MIXTURE_MRead(void *pdata, __u32 size, __u32 n, __mp *mp)
{
		__inf("mixture read !\n");
	return EPDK_OK;
}


__u32 MIXTURE_MWrite(const void *pdata, __u32 size, __u32 n, __mp *mp)
{
		__inf("mixture write !\n");
	return EPDK_OK;
}


__s32 MIXTURE_MIoctrl(__mp *mp, __u32 cmd, __s32 aux, void *pbuffer)
{
    __s32 retVal = EPDK_OK;
    switch (cmd)
    {
        case MOD_MIXTURE_START:
        {
			plogo_data->b_stop = 0;
			if(plogo_data->stype == STATIC_LOGO || plogo_data->stype == CHANGE_LOGO)
			{
				show_picture();
			}
			else if(plogo_data->stype == ANIMATION)
			{
				plogo_data->t_animation_task = esKRNL_TCreate(__animation_task, NULL, 0x4000,( EPOS_curid<<8)|KRNL_priolevel6);//
//				__log("t_animation_task = %x\n",plogo_data->t_animation_task);
				esKRNL_TimeDly(1);
			}
			open_lcd_disp();

			if (plogo_data->carback_en)
			{
				plogo_data->t_carback_task = esKRNL_TCreate(__carback_task, NULL, 0x4000, ( EPOS_curid<<8)|KRNL_priolevel5);
				esKRNL_TimeDly(1);
			}
           break;
        }

        case MOD_MIXTURE_STOP:
        {
			plogo_data->b_stop = 1;
			if(plogo_data->stype == STATIC_LOGO || plogo_data->stype == CHANGE_LOGO)
			{
				stop_picture();
			}
			else if(plogo_data->stype == ANIMATION)
			{
				stop_animation();
			}

			if (plogo_data->carback_en)
			{
				if (plogo_data->t_carback_task)
			    {
			        while (1)
			        {
			            if (esKRNL_TDelReq(plogo_data->t_carback_task) == OS_TASK_NOT_EXIST)
			            {
			                break;
			            }
			            esKRNL_TimeDly(1);
			        }
			        plogo_data->t_carback_task = 0;
			    }
			}
            break;
        }
		case MOD_MIXTURE_QURY_FINISH:
		{
			__inf("MOD_MIXTURE_QURY_FINISH\n");
			if (plogo_data->b_carback == 0 && plogo_data->b_animation == 0)
			{
				retVal = 1;
			}
			else
			{
				retVal = 0;
			}
			break;
		}
        default:
        {
            retVal = EPDK_FAIL;
            break;
        }
    }

    return retVal;
}

