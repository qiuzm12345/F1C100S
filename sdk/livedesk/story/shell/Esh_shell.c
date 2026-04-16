/*
*********************************************************************************************************
*											        ePDK
*						            the Easy Portable/Player Develop Kits
*									          shell application
*
*						        (c) Copyright 2006-2007, Steven.ZGJ China
*											All	Rights Reserved
*
* File    : Esh_shell.c
* By      : sunny
* Version : V2.0                                                            2009.3.2
*********************************************************************************************************
*/

#include    "Esh_shell_private.h"

__hdle logo_layer = NULL;
__bool pass_flag = EPDK_FALSE;
Picture_t * picture = NULL;
#define LOGO_USE_SCLAER_MODE	1
//#define TEST_CSI

static void __Esh_Begin_Info(void)
{
	__inf("&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&\n");
	__inf("&                                                                                                                   &\n");
	__inf("&                                                      FFBBEE                                                       &\n");
	__inf("&                          I BBBBBBBBBBBB            I BBBB                            MMI         BBLL             &\n");
	__inf("&                    BBBBB@STEVEN@BMMBBBBBB          BBBBI                           BBBBFF      BBBBFF             &\n");
	__inf("&                  BBBBBBBBMMBBBBBBMMEEBBLL        BBBBBB                          BBBBBB::    BBBBBB..             &\n");
	__inf("&                BBBBBBBBBB        LLBB.         BBBBBB                          BBBB  BB    EEBB  BB               &\n");
	__inf("&                BBBB..          BB            I BBBB.                           BBI FFLL    BB..FFFF               &\n");
	__inf("&              I BBFF                          BBBBLL                          BBBB  BB    BBBB  BB                 &\n");
	__inf("&              ::BBBBBB                      BBBBBB    BB          BBBBBBBB    BBLLBB::    BBLLBB::                 &\n");
	__inf("&                LLBBBBBBBBBB              FFBBBB  . BBBBBB    . BBBB  BBFF  BBBBBBEE    BBBBBBBB                   &\n");
	__inf("&                      BBBBBBEEBB          BBBB  LLBBBBBB      BBBB  EEBB    BBBBBB      BBBBBB                     &\n");
	__inf("&                              BBBB::    BBBB. EEBBI BB      BBBB  BBEE    . BBBB      . BBBB                       &\n");
	__inf("&                                BBBB    MMBBLLBB  BBLL    ..BBBBBB        I BB::      BBBB.       ..               &\n");
	__inf("&                              BBBBBB    BBEEBB::LLBB    BBFFBBEE      LLBBEEBB::    BBBBBB..    BB                 &\n");
	__inf("&          BB::          BBBBBBBBBBFF    BBBBFF  BBBBBBBB  I BBBB    BBBB  I BBBB::BB::FFBBBB..BB..                 &\n");
	__inf("&        BBBBBBBBMMBBBBBBBBMMMMBBBB      BBBB    BBBBBB      BBBBBBBBBB      BBBBBBI     BBBBBBI                    &\n");
	__inf("&        BBBB@V1.0@BBMMBBBBBBBB                                BBBB            BB          BB                       &\n");
	__inf("&            ::BBBBMMBB                                                                                             &\n");
	__inf("&                                                                                                                   &\n");
	__inf("&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&\n");

	__inf("-----Please input cmd after \"work_dir>:\"-----------------------------------------------------------------------------\n");
	__inf("-----Input \"help\" command for more information!----------------------------------------------------------------------\n");
	__inf("-----Give your requirement or sugguestion to sunny for improvement---------------------------------------------------\n");
	__inf("---------------------------------------------------------------------------------------------------------------------\n");
	__inf("\n");
}


static __s32 __show_logo(void)
{
	ES_FILE      * p_disp;
	__s32		width, height;
	__disp_layer_info_t layer_para;
	__u32 arg[3];
	__s32 ret;

	//parse logo bmp
	picture = (Picture_t *)eLIBs_malloc(sizeof(Picture_t));
	if(picture == NULL)
	{
		__wrn("malloc logo bmp buffer failed!\n");
		return EPDK_FAIL;
	}
	eLIBs_memset(picture, 0, sizeof(Picture_t));

	ret = Parse_Pic_BMP_ByPath(BEETLES_APP_ROOT"res\\boot_ui\\logo.bmp", picture, NULL);
	if(-1 == ret)
	{
		return -1;
	}

	/*open display driver handle*/
	p_disp = eLIBs_fopen("b:\\DISP\\DISPLAY", "r+");
	if(!p_disp)
	{
		Esh_Wrn("open display device fail!\n");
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
	logo_layer = eLIBs_fioctrl(p_disp, DISP_CMD_LAYER_REQUEST, 0, (void*)arg);

#if LOGO_USE_SCLAER_MODE
	layer_para.mode = DISP_LAYER_WORK_MODE_SCALER;
#else
	layer_para.mode = DISP_LAYER_WORK_MODE_NORMAL;
#endif
	layer_para.fb.addr[0]       = (__u32)picture->Buffer;
	layer_para.fb.size.width    =  picture->Width;
	layer_para.fb.size.height    = picture->Height;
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
	layer_para.src_win.width    = picture->Width;
	layer_para.src_win.height   = picture->Height;
#if LOGO_USE_SCLAER_MODE
	layer_para.scn_win.x        = 0;
	layer_para.scn_win.y        = 0;
	layer_para.scn_win.width    = width;
	layer_para.scn_win.height   = height;
#else
	layer_para.scn_win.x        = (width-picture->Width)>>1;
	layer_para.scn_win.y        = (height-picture->Height)>>1;
	layer_para.scn_win.width    = picture->Width;
	layer_para.scn_win.height   = picture->Height;
#endif

	__msg("scn_win.x = %d, scn_win.y = %d\n", layer_para.scn_win.x, layer_para.scn_win.y);
	__msg("picture->Width = %d, picture->Height = %d\n", picture->Width, picture->Height);
	arg[0] = logo_layer;
	arg[1] = (__u32)&layer_para;
	arg[2] = 0;
	eLIBs_fioctrl(p_disp,DISP_CMD_LAYER_SET_PARA,0,(void*)arg);

	arg[0] = logo_layer;
	arg[1] = 0;
	arg[2] = 0;
	eLIBs_fioctrl(p_disp,DISP_CMD_LAYER_OPEN,0,(void*)arg);

	eLIBs_fioctrl(p_disp, DISP_CMD_LCD_ON, 0, 0);

	eLIBs_fclose(p_disp);

	return EPDK_OK;
}

static __s32 __key_graber(void *packet)
{
	__u32 i;
	__input_event_packet_t *pPacket;
	__input_event_t        *pEventFrame;

	if (packet == NULL)
	{
		__msg("invalid argument for call back\n");
		return EPDK_FAIL;
	}

	//dump packet events
	pPacket = (__input_event_packet_t *)packet;
	if (pPacket->event_cnt > INPUT_MAX_EVENT_NR)
	{
		__msg("invalid event count number\n");
		return EPDK_FAIL;
	}
	__msg("------------------------------------------------\n");
	for (i = 0; i < pPacket->event_cnt; i++)
	{
		pEventFrame = &(pPacket->events[i]);
		__msg("Event %d: type = %d, code = %d, value = %d\n", i + 1,
																 pEventFrame->type,
																 pEventFrame->code,
																 pEventFrame->value
																 );
		if(pEventFrame->type == EV_KEY)
		{
			pass_flag = EPDK_TRUE;
		}
	}
	__msg("------------------------------------------------\n");

	return EPDK_OK;
}


static __s32 __show_tv_logo( void )
{
	ES_FILE      * p_disp;
	__disp_layer_info_t layer_para;
	__mp_rotate_mirror_t	mp_ratate_para ;
	__u32 arg[3];

	//parse logo bmp
	picture = (Picture_t *)eLIBs_malloc(sizeof(Picture_t));
	if(picture == NULL)
	{
		__wrn("malloc logo bmp buffer failed!\n");
		return EPDK_FAIL;
	}

	Parse_Pic_BMP_ByPath("d:\\res\\boot_ui\\logo.bmp", picture, NULL) ;

	/*open display driver handle*/
	p_disp = eLIBs_fopen("b:\\DISP\\DISPLAY", "r+");
	if(!p_disp)
	{
		Esh_Wrn("open display device fail!\n");
		return EPDK_FAIL;
	}

	// 设置DAC0 的source 为0 ,表示 cvbs (具体跟电路图相关)
	arg[0] = 0;
	arg[1] = 0;
	arg[2] = 0;
	eLIBs_fioctrl(p_disp, DISP_CMD_TV_SET_DAC_SOURCE, 0, (void *)arg);

	arg[0] = DISP_TV_MOD_NTSC;
	arg[1] = 0;
	arg[2] = 0;
	eLIBs_fioctrl(p_disp, DISP_CMD_TV_SET_MODE, 0, (void *)arg);
	eLIBs_fioctrl(p_disp, DISP_CMD_TV_ON, 0, 0);

	arg[0] = DISP_LAYER_WORK_MODE_SCALER;
	arg[1] = 0;
	arg[2] = 0;
	logo_layer = eLIBs_fioctrl(p_disp, DISP_CMD_LAYER_REQUEST, 0, (void*)arg);

	layer_para.mode = DISP_LAYER_WORK_MODE_SCALER;
	layer_para.fb.addr[0]       = (__u32)picture->Buffer;
	layer_para.fb.size.width    = picture->Width;
	layer_para.fb.size.height   = picture->Height;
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
	layer_para.src_win.width    = picture->Width;
	layer_para.src_win.height   = picture->Height;

	if( layer_para.mode == DISP_LAYER_WORK_MODE_NORMAL)
	{
		layer_para.scn_win.x        = (eLIBs_fioctrl(p_disp, DISP_CMD_SCN_GET_WIDTH, 0, NULL) - picture->Width) / 2;
		layer_para.scn_win.y        = (eLIBs_fioctrl(p_disp, DISP_CMD_SCN_GET_HEIGHT, 0, NULL) - picture->Height) / 2;
		layer_para.scn_win.width    = picture->Width;
		layer_para.scn_win.height   = picture->Height;
	}
	else
	{
		layer_para.scn_win.x        = 0;
		layer_para.scn_win.y        = 0;
		layer_para.scn_win.width    = eLIBs_fioctrl(p_disp, DISP_CMD_SCN_GET_WIDTH, 0, NULL);
		layer_para.scn_win.height   = eLIBs_fioctrl(p_disp, DISP_CMD_SCN_GET_HEIGHT, 0, NULL);
	}

	arg[0] = logo_layer;
	arg[1] = (__u32)&layer_para;
	arg[2] = 0;
	eLIBs_fioctrl(p_disp,DISP_CMD_LAYER_SET_PARA,0,(void*)arg);

	arg[0] = logo_layer;
	arg[1] = 0;
	arg[2] = 0;
	eLIBs_fioctrl(p_disp,DISP_CMD_LAYER_OPEN,0,(void*)arg);

	eLIBs_fclose(p_disp);

	return EPDK_OK;
}

void open_hwsc(void)
{
	ES_FILE		*pHwsc;
	ES_DIR		*P_dir = NULL;

	pHwsc = eLIBs_fopen("b:\\HWSC\\hwsc", "rb+");
	if(pHwsc)
	{
		eLIBs_fioctrl(pHwsc, DEV_IOC_USR_HWSC_ENABLE_MONITOR, 0, NULL);
		eLIBs_fclose(pHwsc);
		__inf(".start device monitor .......................................\n");
	}
	else
	{
		__err("try to open b:\\HWSC\\hwsc failed!\n");
	}

	do{
		P_dir = eLIBs_opendir("F:");
		esKRNL_TimeDly(100);
		__log("please insert card\n");
	}while(P_dir == NULL);
	eLIBs_closedir(P_dir);
	esKRNL_TimeDly(20);
}
#define DEBUG_MY_PROGRESS_FROM_CARD	0
__s32 shellmain(void *p_arg)
{
	__s32 logo_used = 0;
	__target_para_t target;
	//esKSRV_Reset();
#if 1
	esDEV_Plugin("\\drv\\webcam.drv", 0, 0, 1);
#endif
	
	eLIBs_printf("shell main enter.\n");
#if DEBUG_MY_PROGRESS_FROM_CARD
	{
		__u32        mid_disp = 0;
		__mp        *mod_disp = NULL;

		open_hwsc();

		mid_disp = esMODS_MInstall( "f:\\drv\\display.drv", 0 );
		if(mid_disp == NULL)
		{
			__log( "install display fail\n" );
			esKRNL_TimeDly(100);
			esKSRV_Reset();
			while(1){}
		}
		mod_disp = esMODS_MOpen(mid_disp, 0);
		if(mod_disp == NULL)
		{
			__log( "open display fail\n" );
			esMODS_MUninstall(mid_disp);
			esKRNL_TimeDly(100);
			esKSRV_Reset();
			while(1){}
		}
		esMODS_MIoctrl(mod_disp, DRV_CMD_PLUGIN, 0, 0);
	}
#else
	//esDEV_Plugin("\\drv\\display.drv", 0, 0, 1);
#endif
	#ifndef TEST_CSI
		if(esCFG_GetKeyValue("kernel_logo_para","logo_enable",&logo_used,1) != EPDK_OK) 
		{
			logo_used = 0;
		}
		if(logo_used == 0)
		{
			__show_logo();
		}
	#else
		esEXEC_PCreate("d:\\apps\\test_app.axf", NULL, EXEC_CREATE_WAIT_RET, NULL);
		while(1)
		{
			esKRNL_TimeDly(100);
		}
	#endif
	//__show_tv_logo();
	__msg(".Display Device Installed!...........................................................................................\n");

	esKSRV_GetTargetPara(&target);
	if(target.debugenable == EPDK_TRUE)
	{
		esDEV_Plugin("drv\\sdmmc.drv", 0, 0, 1);  //112350 如果是调试，则加载sdmmc
	}

	/* print shell begin information */

	Esh_printf(".....................................................................................................................\n");
	Esh_printf(".Please press enter key(keypad or irkey) to continue!\n..............................................................\n");
	Esh_printf(".....................................................................................................................\n");
	if(1)
    {
        ES_FILE     *pHwsc;

        pHwsc = eLIBs_fopen("b:\\HWSC\\hwsc", "rb+");
        if(pHwsc)
        {
            eLIBs_fioctrl(pHwsc, DEV_IOC_USR_HWSC_ENABLE_MONITOR, 0, NULL);
            eLIBs_fclose(pHwsc);
            __log(".start device monitor .......................................\n");
        }
        else
        {
            __log("try to open b:\\HWSC\\hwsc failed!\n");
        }
    }
	if(1)
	{
		ES_DIR *pdir = NULL;
		do
		{
			pdir = eLIBs_opendir("f:\\");
			if(pdir!=NULL)
			{
				eLIBs_closedir(pdir);
				__log("===========open f: OK!=============\n");
				break;
			}
			esKRNL_TimeDly(10);
		}while(1);
	}

	esKSRV_GetTargetPara(&target);

	__msg("target.debugenable == %d\n", target.debugenable);

	if(target.debugenable == EPDK_TRUE)
	{
		__hdle  		h_keyGraber;
		//esDEV_Plugin("\\drv\\ir.drv", 0, 0, 1);
		//enable device monitor
		if(0)
		{
			ES_FILE     *pHwsc;

			pHwsc = eLIBs_fopen("b:\\HWSC\\hwsc", "rb+");
			if(pHwsc)
			{
				eLIBs_fioctrl(pHwsc, DEV_IOC_USR_HWSC_ENABLE_MONITOR, 0, NULL);
				eLIBs_fclose(pHwsc);
				__inf(".start device monitor .......................................\n");
			}
			else
			{
				__err("try to open b:\\HWSC\\hwsc failed!\n");
			}
		}

		{
			h_keyGraber = esINPUT_LdevGrab(INPUT_LKEYBOARD_DEV_NAME, (__pCBK_t)__key_graber, 0, 0);
			if (h_keyGraber == NULL)
			{
				eLIBs_printf("shell grab logical keyboard failed\n");
			}
		}

		while(1)
		{
			if(pass_flag)
			{
				if (h_keyGraber)
				{
					esINPUT_LdevRelease(h_keyGraber);
				}

				break;
			}
			esKRNL_TimeDly(10);
		}
	}

	/* Eshell initialize  */
	__log("Esh_init = %p\n",Esh_init);
	if(Esh_init)
		Esh_init();
	if ( ESH_FAILED == Esh_init() )
	{
		Esh_Error("Eshell initialize failed\n");
		return ESH_FAILED;
	}
	/* execute setup first */
	Esh_StartUp();

	//if(target.debugenable == EPDK_TRUE)
	{
		/* loop read commands, execute commands */
		Esh_ReaderLoop();
	}

	/* Eshell exit */
	Esh_exit();

	/* kill shell self */
	esEXEC_PDel(EXEC_pidself);

	/* del shell main thread */
	Esh_Msg("shell main thread: Bye Bye!\n");
	esKRNL_TDel(OS_PRIO_SELF);
	esKRNL_TimeDly(1000);

	return ESH_SUCCEED;
}
