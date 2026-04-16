static __u8  volatile  mid_ced = 0;
__mp *   volatile  robin_hced       = NULL;
static ES_FILE  *volatile  robin_hdis       = NULL;
static ES_FILE		*p_dac;

static __s32 volume_module_init(void)
{
	p_dac = eLIBs_fopen("b:\\AUDIO\\CTRL", "r+");
	if(p_dac == NULL)
	{
		__wrn(" Power Driver cannot be open !\n");
		return EPDK_FAIL;
	}
	return EPDK_OK;
}

static __s32 volume_module_exit(void)
{
	if(p_dac )
	{
		eLIBs_fclose(p_dac);
		p_dac = NULL ;
	}
	return EPDK_OK;
}

static __s32   volume_set_volume(__audio_device_type_t type, __s32 volume)
{

	eLIBs_fioctrl(p_dac, AUDIO_DEV_CMD_SET_VOLUME, volume, (void*)type);

	return EPDK_FAIL;
}

static __s32 disp_open( void )
{
	if( robin_hdis == NULL )
	{
		robin_hdis = eLIBs_fopen( "b:\\DISP\\DISPLAY", "r+");
		if( robin_hdis == NULL)
		{
			__err("Error in opening disp!\n");
			return -1;
		}
	}

	return 0;
}

static void  disp_close( void )
{
	if( robin_hdis != NULL )
	{
		eLIBs_fclose( robin_hdis );
		robin_hdis = NULL;
	}
}

static __s32 cedar_open( void )
{
	if( robin_hced == NULL )
	{
		/* load cedar */
		mid_ced = esMODS_MInstall( "d:\\mod\\n_cedar.mod", 0 );
		if( mid_ced == 0 )
		{
			__err("Error in loading cedar module!\n");
			return -1;
		}

		robin_hced = esMODS_MOpen( mid_ced, 0 );
		if( robin_hced == NULL)
		{
			__err("Error in opening a handle of cedar!\n");
			esMODS_MUninstall( mid_ced );
			mid_ced = 0;
			return -1;
		}
	}

	return 0;
}

static void  cedar_close( void )
{
	if( robin_hced != NULL )
	{
		esMODS_MClose( robin_hced );
		robin_hced = NULL;
	}
	if( mid_ced != 0 )
	{
		esMODS_MUninstall( mid_ced );
		mid_ced = 0;
	}
}

static __s32 cedar_play_mp4(char* path)
{
	__s32 ret;
	__cedar_media_file_inf*  file_info;

	file_info = (__cedar_media_file_inf*)esMEMS_Malloc(0, sizeof(__cedar_media_file_inf));

	eLIBs_strcpy(file_info->file_path, path);
	file_info->tag_inf_validflag = 0;

	/* set new media file to be played */
	ret = esMODS_MIoctrl( robin_hced, CEDAR_CMD_SET_MEDIAFILE, 0, file_info );
	__log("CEDAR_CMD_SET_MEDIAFILE:%d\n", ret);

	/* send play command */
	ret = esMODS_MIoctrl( robin_hced, CEDAR_CMD_PLAY, 0, NULL );
	if( ret != EPDK_OK )
	{
		__log("Fail in setting play cmd.%d\n", ret);
		return -1;
	}
	else
	{
		__log("play ok.%d\n", ret);
	}

	return 0;
}

static __hdle  robin_request_video_layer( const RECT *rect_p, __s32 pipe, __s32 prio )
{
	__disp_layer_info_t     image_layer_info = {0};
	__disp_fb_t             image_fb_para = {0};
	RECT                    image_win;
	__hdle                  hlay = NULL;
	__u32 arg[3];

	if( rect_p == NULL )
		return NULL;

	image_fb_para.size.height      	= 0;                   // DONT'T CARE
	image_fb_para.size.width       	= 0;                   // DONT'T CARE
	image_fb_para.addr[0]          	= NULL;
	image_fb_para.format         	= DISP_FORMAT_RGB565;         // DONT'T CARE
	image_fb_para.seq     			= DISP_SEQ_ARGB;  	  // DONT'T CARE
	image_fb_para.mode      		= 0;                   // DONT'T CARE
	image_fb_para.br_swap       	= 0;                // DONT'T CARE
	image_fb_para.cs_mode 			= NULL;

	image_layer_info.mode			= DISP_LAYER_WORK_MODE_NORMAL;
    image_layer_info.pipe			= pipe;
    image_layer_info.prio			= prio;
    image_layer_info.alpha_en		= 0;
    image_layer_info.alpha_val		= 255;
    image_layer_info.ck_enable		= 0;
    image_layer_info.src_win.x      = 0;
	image_layer_info.src_win.y      = 0;
	image_layer_info.src_win.width  = rect_p->width ;
	image_layer_info.src_win.height = rect_p->height;
    image_layer_info.scn_win.x      = rect_p->x     ;
	image_layer_info.scn_win.y      = rect_p->y     ;
	image_layer_info.scn_win.width  = rect_p->width ;
	image_layer_info.scn_win.height = rect_p->height;
    image_layer_info.fb				= image_fb_para;

	arg[0] = DISP_LAYER_WORK_MODE_NORMAL;
	arg[1] = 0;
	arg[2] = 0;
	hlay = eLIBs_fioctrl( robin_hdis, DISP_CMD_LAYER_REQUEST, 0, (void *)arg );

	if( hlay == NULL )
	{
		__err("Error in applying for the video layer.\n");
		goto error;
	}

	arg[0] = hlay;
	arg[1] = (__u32)&image_layer_info;
	arg[2] = 0;
	eLIBs_fioctrl( robin_hdis, DISP_CMD_LAYER_SET_PARA, 0, (void *)arg );

	image_win.x      = rect_p->x;
    image_win.y      = rect_p->y;
    image_win.width  = rect_p->width ;
    image_win.height = rect_p->height;

	if(esMODS_MIoctrl(robin_hced, CEDAR_CMD_SET_VID_LAYERHDL, 0, (void *)hlay) != EPDK_OK)
    {
        __wrn("Fail in setting video layer handle to cedar!\n");
        goto error;
    }
    //set video window information to cedar
    if(esMODS_MIoctrl(robin_hced, CEDAR_CMD_SET_VID_WINDOW, 0, &image_win) != EPDK_OK)
    {
        __log("Fail in setting video window information to cedar!\n");
        goto error;
    }

	return hlay;

error:
	if( hlay != NULL )
	{
		arg[0] = hlay;
		arg[1] = 0;
		arg[2] = 0;
		eLIBs_fioctrl( robin_hdis, DISP_CMD_LAYER_RELEASE, 0, (void *)arg );
		hlay = NULL;
	}
	return NULL;
}

static void   robin_release_video_layer( __hdle hlay_video )
{
	if( hlay_video != NULL )
	{
		__u32 arg[3];
		arg[0] = hlay_video;
		arg[1] = 0;
		arg[2] = 0;
		eLIBs_fioctrl( robin_hdis, DISP_CMD_LAYER_RELEASE, 0, (void *)arg );
		hlay_video = NULL;
	}
}

__s32 test_video(void)
{
	RECT rect;
	__hdle video_layer;

    esDEV_Plugin("\\drv\\audio.drv", 0, 0, 1);
    esKRNL_TimeDly(100);
    volume_module_init();

	disp_open();
	__log("disp_open\n");
	cedar_open();
	__log("cedar_open\n");
    volume_set_volume(AUDIO_DEV_PLAY, 20);

	rect.x      = 0;
	rect.y      = 0;
	rect.width  = eLIBs_fioctrl(robin_hdis, DISP_CMD_SCN_GET_WIDTH, 0, NULL);
	rect.height = eLIBs_fioctrl(robin_hdis, DISP_CMD_SCN_GET_HEIGHT, 0, NULL);
	video_layer = robin_request_video_layer(&rect, 1, 0xff);
	if(video_layer == NULL)
	{
		__log("request video layer failed!\n");
    }
	else
	{
		__log("request video layer OK!\n");
	}
	//cedar_play_mp4("E:\\20000373.mp4");
	cedar_play_mp4("http://bbhlt.shoujiduoduo.com/bb/video/first/20000373.mp4");

	return 0;
}

__s32 link_wifi(void)
{
		ES_FILE* f = 0;
		int cmd, ret;
		char *ap_name, *ap_psk;
		struct wpa_scan_result* results;
		int* pnum;
		int up_a;
		WIFI_RET_STATUS sta;
		int i = 0;

		results = esMEMS_Malloc(0, 50*sizeof(struct wpa_scan_result));
		eLIBs_memset(results, 0, 50*sizeof(struct wpa_scan_result));

		pnum  = (int*)esMEMS_Malloc(0, 4);
		eLIBs_memset(pnum, 0, 4);

		ap_name = (char*)esMEMS_Malloc(0, 64);
		eLIBs_memset(ap_name, 0, 64);

		ap_psk	= (char*)esMEMS_Malloc(0, 64);
		eLIBs_memset(ap_psk, 0, 64);
			
		f = eLIBs_fopen("b:\\RTL8188EU\\WLAN_2", "r+");
		if( f == NULL )
		{
			__log("open b:\\RTL8188EU\\WLAN_2 fail!\n");
			return -1;
		}
		//USBH_WLAN_GET_SCAN_RESULTS


		sta = eLIBs_fioctrl(f, USBH_WLAN_OPEN,0 , 0);
		eLIBs_printf("sta:%d\n",sta);
		if( WIFI_RET_FAIL==sta)
		{	return EPDK_FAIL;}
		eLIBs_fioctrl(f, USBH_WLAN_GET_SCAN_RESULTS, (__s32)pnum, results);
		eLIBs_printf("pnum:%d\n",*pnum);
		for( i = 0; i < *pnum; i++ )
		{
			eLIBs_printf("(%d)%d:%s\n", results[i].is_open, results[i].qual_level, results[i].ssid);
		}
		//USBH_WLAN_SET_AP_NAME
		eLIBs_strcpy(ap_name, "melis");
		eLIBs_printf("name:%s\n", ap_name);
		eLIBs_fioctrl(f, USBH_WLAN_SET_AP_NAME, 0, ap_name);
		//USBH_WLAN_SET_AP_PSK
		eLIBs_strcpy(ap_psk, "12345678");
		eLIBs_printf("psk:%s\n", ap_psk);
		eLIBs_fioctrl(f, USBH_WLAN_SET_AP_PSK, 0, ap_psk);
		//USBH_WLAN_LINKER
		ret = eLIBs_fioctrl(f, USBH_WLAN_LINKER, 0, 0);
		eLIBs_printf("link ok, %d\n", ret);
	#if 0
		if( cmd == USBH_WLAN_OPEN )
		{
			if( args[2] != NULL )
			{
				eLIBs_strcpy(ap_name, args[2]);
				eLIBs_fioctrl(f, USBH_WLAN_SET_AP_NAME, 0, ap_name);
				if( args[3] != NULL )
				{
					eLIBs_strcpy(ap_psk, args[3]);
					eLIBs_fioctrl(f, USBH_WLAN_SET_AP_PSK, 0, ap_psk);
				}
			}
			ret = eLIBs_fioctrl(f, cmd, 0, 0);
			__log("open ok, %d\n", ret);
		}
		else if( cmd == USBH_WLAN_TRIG_SCAN )
		{
			ret = eLIBs_fioctrl(f, cmd, 0, 0);
			__log("trig scan ok, %d\n", ret);
		}
		else if( cmd == USBH_WLAN_GET_SCAN_RESULTS )
		{
			int i = 0;
			eLIBs_fioctrl(f, cmd, (__s32)pnum, results);
			for( i = 0; i < *pnum; i++ )
				__log("(%d)%d:%s\n", results[i].is_open, results[i].qual_level, results[i].ssid);
		}
		else if( cmd == USBH_WLAN_SET_AP_NAME )
		{
			eLIBs_strcpy(ap_name, args[2]);
			__log("name:%s\n", ap_name);
			eLIBs_fioctrl(f, cmd, 0, ap_name);
		}
		else if( cmd == USBH_WLAN_SET_AP_PSK )
		{
			eLIBs_strcpy(ap_psk, args[2]);
			__log("psk:%s\n", ap_psk);
			eLIBs_fioctrl(f, cmd, 0, ap_psk);
		}
		else if( cmd == USBH_WLAN_LINKER )
		{
			ret = eLIBs_fioctrl(f, cmd, 0, 0);
			__log("link ok, %d\n", ret);
		}
		else if( cmd == USBH_WLAN_UP_ACCELERATOR )
		{
			__log("aux:%d\n", args[2][0]-'0');
			eLIBs_fioctrl(f, cmd, args[2][0]-'0', 0);
		}
		else
		{
			__log("help:don't process this cmd(%d)\n", cmd);
		}
#endif
		esMEMS_Mfree(0, results);
		esMEMS_Mfree(0, pnum);
		esMEMS_Mfree(0, ap_name);
		esMEMS_Mfree(0, ap_psk);
		eLIBs_fclose(f);

		return EPDK_OK;
}
