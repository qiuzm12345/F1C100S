/*
*********************************************************************************************************
*                            sys_config.fex 配置示例
lcd_bl_en_used           = 0
lcd_bl_en                = 0

lcd_power_used           = 0
lcd_power                = 0

lcd_pwm_used             = 1
lcd_pwm                  = port:PA08<2><0><default><default>
*********************************************************************************************************
*/
#include "lcd_panel_cfg.h"


static void LCD_cfg_panel_info(__panel_para_t * info)
{
    memset(info,0,sizeof(__panel_para_t));

    //屏的基本信息
    info->lcd_x                   = 800;
    info->lcd_y                   = 480;
    info->lcd_dclk_freq           = 33;  //MHz
    info->lcd_pwm_freq            = 1;  //KHz
    info->lcd_srgb                = 0x00202020;
    info->lcd_swap                = 0;
    
    //屏的接口配置信息
    info->lcd_if                  = 0;//0:HV , 1:8080 I/F, 2:TTL I/F, 3:LVDS
    
    //屏的HV模块相关信息
    info->lcd_hv_if               = 0;
    info->lcd_hv_hspw             = 0;
    info->lcd_hv_lde_iovalue      = 0;
    info->lcd_hv_lde_used         = 0;
    info->lcd_hv_smode            = 0;
    info->lcd_hv_syuv_if          = 0;
    info->lcd_hv_vspw             = 0;
        
    //屏的HV配置信息
    info->lcd_hbp           = 3;
    info->lcd_ht            = 960;
    info->lcd_vbp           = 3;
    info->lcd_vt            = (2 * 525);

    //屏的IO配置信息
    info->lcd_io_cfg0             = 0x00000000;
    info->lcd_io_cfg1             = 0x00000000;
    info->lcd_io_strength         = 0;

    //TTL屏幕的配置信息
    info->lcd_ttl_ckvd            = 0;
    info->lcd_ttl_ckvh            = 0;
    info->lcd_ttl_ckvt            = 0;
    info->lcd_ttl_datainv_en      = 0;
    info->lcd_ttl_datainv_sel     = 0;
    info->lcd_ttl_datarate        = 0;
    info->lcd_ttl_oehd            = 0;
    info->lcd_ttl_oehh            = 0;
    info->lcd_ttl_oevd            = 0;
    info->lcd_ttl_oevh            = 0;
    info->lcd_ttl_oevt            = 0;
    info->lcd_ttl_revd            = 0;
    info->lcd_ttl_revsel          = 0;
    info->lcd_ttl_sthd            = 0;
    info->lcd_ttl_sthh            = 0;
    info->lcd_ttl_stvdl           = 0;
    info->lcd_ttl_stvdp           = 0;
    info->lcd_ttl_stvh            = 0; 
        
    //cpu屏幕的配置信息
    info->lcd_frm 			 = 0;	//0: disable; 1: enable rgb666 dither; 2:enable rgb656 dither
}

#if 0
//__u32 TCON1_set_hdmi_mode(__u32 sel, __u8 mode)
{
	__tcon1_cfg_t          cfg;

	__msg("hdmi mode = %d\n",mode);
	switch(mode)
	{            
        case DISP_TV_MOD_480I:
        cfg.b_interlace   = 1;
        cfg.src_x       = 720;
        cfg.src_y       = 240;
        cfg.scl_x       = 720;
        cfg.scl_y       = 240;
        cfg.out_x       = 720;
        cfg.out_y       = 240;
        cfg.ht       = 857;
        cfg.hbp      = 118;
        cfg.vt       = 525;
        cfg.vbp      = 18-1;
        cfg.vspw     = 2;
        cfg.hspw     = 61; 
        cfg.io_pol      = 0x04000000;
        break;
     case DISP_TV_MOD_576I:
        cfg.b_interlace   = 1;
        cfg.src_x       = 720;
        cfg.src_y       = 288;
        cfg.scl_x       = 720;
        cfg.scl_y       = 288;
        cfg.out_x       = 720;
        cfg.out_y       = 288;
        cfg.ht       = 863;
        cfg.hbp      = 131;
        cfg.vt       = 625;
        cfg.vbp      = 22-1;
        cfg.vspw     = 2;
        cfg.hspw     = 62; 
        cfg.io_pol      = 0x04000000;
        break;
     case DISP_TV_MOD_480P:
        cfg.b_interlace   = 0;
        cfg.src_x       = 720;
        cfg.src_y       = 480;
        cfg.scl_x       = 720;
        cfg.scl_y       = 480;
        cfg.out_x       = 720;
        cfg.out_y       = 480;
        cfg.ht       = 857;
        cfg.hbp      = 121;
        cfg.vt       = 1050;
        cfg.vbp      = 42 - 6 -1;
        cfg.vspw     = 5;
        cfg.hspw     = 61; 
        cfg.io_pol      = 0x04000000;
        break;
     case DISP_TV_MOD_576P:
        cfg.b_interlace   = 0;
        cfg.src_x       = 720;
        cfg.src_y       = 576;
        cfg.scl_x       = 720;
        cfg.scl_y       = 576;
        cfg.out_x       = 720;
        cfg.out_y       = 576;
        cfg.ht       = 863;
        cfg.hbp      = 131;
        cfg.vt       = 1250;
        cfg.vbp      = 44 -1;
        cfg.vspw     = 4;
        cfg.hspw     = 63; 
        cfg.io_pol      = 0x04000000;
        break;       
    
    case DISP_TV_MOD_720P_50HZ:
        cfg.b_interlace   = 0;
        cfg.src_x      = 1280;
        cfg.src_y      = 720;
        cfg.scl_x      = 1280;
        cfg.scl_y      = 720;
        cfg.out_x      = 1280;
        cfg.out_y      = 720;
        cfg.ht       = 1979;
        cfg.hbp      = 259;
        cfg.vt       = 1500;
        cfg.vbp      = 25 -1;
        cfg.vspw     = 4;
        cfg.hspw     = 39; 
        cfg.io_pol      = 0x07000000;
        break;            
    case DISP_TV_MOD_720P_60HZ:
        cfg.b_interlace   = 0;
        cfg.src_x       = 1280;
        cfg.src_y       = 720;
        cfg.scl_x       = 1280;
        cfg.scl_y       = 720;
        cfg.out_x       = 1280;
        cfg.out_y       = 720;
        cfg.ht       = 1649;
        cfg.hbp      = 259;
        cfg.vt       = 1500;
        cfg.vbp      = 25 -1;
        cfg.vspw     = 4;
        cfg.hspw     = 39; 
        cfg.io_pol      = 0x07000000;
        break;    
    case DISP_TV_MOD_1080I_50HZ:
        cfg.b_interlace   = 1;
        cfg.src_x       = 1920;
        cfg.src_y       = 540;
        cfg.scl_x       = 1920;
        cfg.scl_y       = 540;
        cfg.out_x       = 1920;
        cfg.out_y       = 540;
        cfg.ht       = 2639;
        cfg.hbp      = 191;
        cfg.vt       = 1125;
        cfg.vbp      = 20 -1;
        cfg.vspw     = 4;
        cfg.hspw     = 43;
        cfg.io_pol      = 0x07000000;
        break;
    case DISP_TV_MOD_1080I_60HZ:
        cfg.b_interlace   = 1;
        cfg.src_x       = 1920;
        cfg.src_y       = 540;
        cfg.scl_x       = 1920;
        cfg.scl_y       = 540;
        cfg.out_x       = 1920;
        cfg.out_y       = 540;
        cfg.ht       = 2199;
        cfg.hbp      = 191;
        cfg.vt       = 1125;
        cfg.vbp      = 20 -1;
        cfg.vspw     = 4;
        cfg.hspw     = 43;
        cfg.io_pol      = 0x07000000;
        break;    
    case DISP_TV_MOD_1080P_24HZ:
		cfg.b_interlace   = 0;
        cfg.src_x       = 1920;
        cfg.src_y       = 1080;
        cfg.scl_x       = 1920;
        cfg.scl_y       = 1080;
        cfg.out_x       = 1920;
        cfg.out_y       = 1080;
        cfg.ht       = 2749;
        cfg.hbp      = 191;
        cfg.vt       = 2250;
        cfg.vbp      = 41 -1;
        cfg.vspw     = 4;
        cfg.hspw     = 43;
        cfg.io_pol      = 0x07000000;
        break;
     case DISP_TV_MOD_1080P_50HZ: 
        cfg.b_interlace   = 0;
        cfg.src_x       = 1920;
        cfg.src_y       = 1080;
        cfg.scl_x       = 1920;
        cfg.scl_y       = 1080;
        cfg.out_x       = 1920;
        cfg.out_y       = 1080;
        cfg.ht       = 2639;
        cfg.hbp      = 191;
        cfg.vt       = 2250;
        cfg.vbp      = 41 -1;
        cfg.vspw     = 4;
        cfg.hspw     = 43;
        cfg.io_pol      = 0x07000000; 
        break;  
     case DISP_TV_MOD_1080P_60HZ: 
        cfg.b_interlace   = 0;
        cfg.src_x       = 1920;
        cfg.src_y       = 1080;
        cfg.scl_x       = 1920;
        cfg.scl_y       = 1080;
        cfg.out_x       = 1920;
        cfg.out_y       = 1080;
        cfg.ht       = 2199;
        cfg.hbp      = 191;
        cfg.vt       = 2250;
        cfg.vbp      = 41 -1;
        cfg.vspw     = 4;
        cfg.hspw     = 43;
        cfg.io_pol      = 0x07000000;
        break;
	}
	cfg.io_out      = 0x00000000;
	cfg.b_rgb_internal_hd = 0;
	cfg.b_rgb_remap_io = 1;//rgb
	cfg.b_remap_if      = 1;
	TCON1_cfg(sel, &cfg);

    return 0;
}

#endif



static void LCD_cfg_panel_info1(__panel_para_t * info)
{
    memset(info,0,sizeof(__panel_para_t));

    //屏的基本信息
    info->lcd_x                   = 1280;
    info->lcd_y                   = 720;
    info->lcd_dclk_freq           = 75;  //MHz
    info->lcd_pwm_freq            = 1;  //KHz
    info->lcd_srgb                = 0x00202020;
    info->lcd_swap                = 0;
    
    //屏的接口配置信息
    info->lcd_if                  = 0;//0:HV , 1:8080 I/F, 2:TTL I/F, 3:LVDS
    
    //屏的HV模块相关信息
    info->lcd_hv_if               = 0;
    info->lcd_hv_hspw             = 39;
    info->lcd_hv_lde_iovalue      = 0;
    info->lcd_hv_lde_used         = 0;
    info->lcd_hv_smode            = 0;
    info->lcd_hv_syuv_if          = 0;
    info->lcd_hv_vspw             = 4;
        
    //屏的HV配置信息
    info->lcd_hbp           = 259;
    info->lcd_ht            = 1649;
    info->lcd_vbp           = 25 -1;
    info->lcd_vt            = (1500);

    //屏的IO配置信息
    info->lcd_io_cfg0             = 0x00000000;
    info->lcd_io_cfg1             = 0x00000000;
    info->lcd_io_strength         = 0;

    //TTL屏幕的配置信息
    info->lcd_ttl_ckvd            = 0;
    info->lcd_ttl_ckvh            = 0;
    info->lcd_ttl_ckvt            = 0;
    info->lcd_ttl_datainv_en      = 0;
    info->lcd_ttl_datainv_sel     = 0;
    info->lcd_ttl_datarate        = 0;
    info->lcd_ttl_oehd            = 0;
    info->lcd_ttl_oehh            = 0;
    info->lcd_ttl_oevd            = 0;
    info->lcd_ttl_oevh            = 0;
    info->lcd_ttl_oevt            = 0;
    info->lcd_ttl_revd            = 0;
    info->lcd_ttl_revsel          = 0;
    info->lcd_ttl_sthd            = 0;
    info->lcd_ttl_sthh            = 0;
    info->lcd_ttl_stvdl           = 0;
    info->lcd_ttl_stvdp           = 0;
    info->lcd_ttl_stvh            = 0; 
        
    //cpu屏幕的配置信息
    info->lcd_frm 			 = 0;	//0: disable; 1: enable rgb666 dither; 2:enable rgb656 dither
}


static __s32 LCD_open_flow(__u32 sel)
{
	LCD_OPEN_FUNC(sel, LCD_power_on	, 10); 	//打开LCD供电，并延时10ms
	LCD_OPEN_FUNC(sel, LCD_io_init	, 20); 	//申请和初始化IO，并延时20ms
	LCD_OPEN_FUNC(sel, TCON_open	, 200); //打开LCD控制器，并延时200ms
	LCD_OPEN_FUNC(sel, LCD_open_cmd	, 10); 	//通过IO配置LCD模组为工作模式，并延时10ms
	LCD_OPEN_FUNC(sel, LCD_bl_open	, 0); 	//打开背光，并延时0ms

	return 0;
}

static __s32 LCD_close_flow(__u32 sel)
{	
	LCD_CLOSE_FUNC(sel, LCD_bl_close    , 0); 	//关闭背光，并延时0ms
	LCD_CLOSE_FUNC(sel, LCD_close_cmd   , 0); 	//通过IO配置LCD模组为掉电/休眠模式，并延时0ms
	LCD_CLOSE_FUNC(sel, TCON_close	    , 0); 	//关闭LCD 控制器，并延时0ms
	LCD_CLOSE_FUNC(sel, LCD_io_exit	    , 0); 	//关屏时IO的状态并释放，并延时0ms
	LCD_CLOSE_FUNC(sel, LCD_power_off   , 1700); //关闭LCD供电，并延时1700ms

	return 0;
}


////////////////////////////////////////   POWER   ////////////////////////////////////////////////////////////////////
static void LCD_power_on(__u32 sel)//0 active
{
    LCD_POWER_EN(sel, 1);
}

static void LCD_power_off(__u32 sel)//0 active
{
    LCD_POWER_EN(sel, 0);
}

////////////////////////////////////////   back light   ////////////////////////////////////////////////////////////////////
static void LCD_bl_open(__u32 sel)
{
    LCD_BL_EN(sel, 1); 
    LCD_PWM_EN(sel, 1);
}

static void LCD_bl_close(__u32 sel)
{
    LCD_BL_EN(sel, 0); 
    LCD_PWM_EN(sel, 0);
}


//申请IO,设置IO状态为输出HIGHT
static void  LCD_io_init(__u32 sel)
{	
}

//设置IO状态为输出LOW,释放IO
static void LCD_io_exit(__u32 sel)
{
}

static void  LCD_open_cmd(__u32 sel)
{
}

static void  LCD_close_cmd(__u32 sel)
{
}

void LCD_get_panel_funs_0(__lcd_panel_fun_t * fun)
{
    fun->cfg_panel_info = LCD_cfg_panel_info;
    fun->cfg_open_flow = LCD_open_flow;
    fun->cfg_close_flow = LCD_close_flow;
}

void LCD_get_panel_funs_1(__lcd_panel_fun_t * fun)
{
    fun->cfg_panel_info = LCD_cfg_panel_info1;
    fun->cfg_open_flow = LCD_open_flow;
    fun->cfg_close_flow = LCD_close_flow;
}


#if 0
#elif 0
static void LCD_cfg_panel_info(__panel_para_t * info)
{//for HSD050IDW1-A10
	memset(info,0,sizeof(__panel_para_t));

	//屏的基本信息
	info->lcd_if                  = 0;//0:HV , 1:8080 I/F, 2:TTL I/F, 3:LVDS
	info->lcd_x			= 800;
	info->lcd_y			= 480;
	info->lcd_dclk_freq		= 33;  //MHz
	info->lcd_pwm_freq	= 1;  //KHz
	info->lcd_vt			= (2 * 525);
	info->lcd_ht			= 928;
	info->lcd_vbp			= 29;
	info->lcd_hbp			= 40;

	info->lcd_srgb			= 0x00202020;
	info->lcd_swap		= 0;

	//屏的HV模块相关信息
	info->lcd_hv_if		= 0;
	info->lcd_hv_smode	= 0;
	info->lcd_hv_syuv_if	= 0;
	info->lcd_hv_vspw		= 3;
	info->lcd_hv_hspw		= 48;
	info->lcd_hv_lde_iovalue	= 0;
	info->lcd_hv_lde_used		= 0;


	//屏的IO配置信息
	info->lcd_io_cfg0		= 0x00000000;
	info->lcd_io_cfg1		= 0x00000000;
	info->lcd_io_strength	= 0;

	//TTL屏幕的配置信息
	info->lcd_ttl_ckvd		= 0;
	info->lcd_ttl_ckvh		= 0;
	info->lcd_ttl_ckvt		= 0;
	info->lcd_ttl_datainv_en		= 0;
	info->lcd_ttl_datainv_sel	= 0;
	info->lcd_ttl_datarate        = 0;
	info->lcd_ttl_oehd            = 0;
	info->lcd_ttl_oehh            = 0;
	info->lcd_ttl_oevd            = 0;
	info->lcd_ttl_oevh            = 0;
	info->lcd_ttl_oevt            = 0;
	info->lcd_ttl_revd            = 0;
	info->lcd_ttl_revsel          = 0;
	info->lcd_ttl_sthd            = 0;
	info->lcd_ttl_sthh            = 0;
	info->lcd_ttl_stvdl           = 0;
	info->lcd_ttl_stvdp           = 0;
	info->lcd_ttl_stvh            = 0;

	//cpu屏幕的配置信息
	info->lcd_frm 			 = 0;	//0: disable; 1: enable rgb666 dither; 2:enable rgb656 dither
}
#elif 0
static void LCD_cfg_panel_info(__panel_para_t * info)
{//CCIR656
	memset(info,0,sizeof(__panel_para_t));

	//屏的基本信息
	info->lcd_if			= 0;//0:HV , 1:8080 I/F, 2:TTL I/F, 3:LVDS
	info->lcd_x			= 800;
	info->lcd_y			= 240;
	info->lcd_dclk_freq		= 28;  //MHz
	info->lcd_pwm_freq		= 30;  //KHz
	info->lcd_vt				= 525;
	info->lcd_ht				= 1790;
	info->lcd_vbp			= 13;
	info->lcd_hbp			= 172;

	info->lcd_srgb			= 0x00202020;
	info->lcd_swap			= 0;
	info->interlace_en			= 1 ;

	//屏的HV模块相关信息
	info->lcd_hv_if			= 1;//0 :24bit parallel mode  1: 8bit serial mode
	info->lcd_hv_smode		= 1;//0 : 8bit /3cycle RGB(RGB888)     1:8bit/2cycle YUV(CCIR656)
	info->lcd_hv_s888_if		= 1;
	info->lcd_hv_syuv_if		= 10;
	info->lcd_hv_vspw		= 6;
	info->lcd_hv_hspw		= 1;
	info->lcd_hv_lde_iovalue	= 0;
	info->lcd_hv_lde_used		= 0;


	//屏的IO配置信息
	info->lcd_io_cfg0             = 0x10000000;
	info->lcd_io_cfg1             = 0x00000000;
	info->lcd_io_strength         = 0;

	//TTL屏幕的配置信息
	info->lcd_ttl_ckvd            = 0;
	info->lcd_ttl_ckvh            = 0;
	info->lcd_ttl_ckvt            = 0;
	info->lcd_ttl_datainv_en      = 0;
	info->lcd_ttl_datainv_sel     = 0;
	info->lcd_ttl_datarate        = 0;
	info->lcd_ttl_oehd            = 0;
	info->lcd_ttl_oehh            = 0;
	info->lcd_ttl_oevd            = 0;
	info->lcd_ttl_oevh            = 0;
	info->lcd_ttl_oevt            = 0;
	info->lcd_ttl_revd            = 0;
	info->lcd_ttl_revsel          = 0;
	info->lcd_ttl_sthd            = 0;
	info->lcd_ttl_sthh            = 0;
	info->lcd_ttl_stvdl           = 0;
	info->lcd_ttl_stvdp           = 0;
	info->lcd_ttl_stvh            = 0;

	//cpu屏幕的配置信息
	info->lcd_cpu_if		=	6;
	info->lcd_frm			 = 2;	//0: disable; 1: enable rgb666 dither; 2:enable rgb656 dither
	__wrn("********LCD_cfg_panel_info*********\n");
}
#else
#endif
