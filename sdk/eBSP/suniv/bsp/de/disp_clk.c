#include "disp_display_i.h"
#include "disp_display.h"
#include "disp_clk.h"


#define CLK_ON 1
#define CLK_OFF 0
#define RST_INVAILD 0
#define RST_VAILD   1

#define CLK_DEBE_AHB_ON		0x00000001
#define CLK_DEBE_MOD_ON 	0x00000002
#define CLK_DEBE_DRAM_ON	0x00000004
#define CLK_DEFE_AHB_ON		0x00000100
#define CLK_DEFE_MOD_ON 	0x00000200
#define CLK_DEFE_DRAM_ON	0x00000400
#define CLK_LCDC_AHB_ON		0x00010000
#define CLK_LCDC_MOD_ON  	0x00020000
#define CLK_TVE_AHB_ON		0x01000000	
#define CLK_TVE_MOD1X_ON 	0x02000000
#define CLK_LVDS_MOD_ON 	0x10000000

#define CLK_DEBE_AHB_OFF	(~(CLK_DEBE_AHB_ON	))												
#define CLK_DEBE_MOD_OFF 	(~(CLK_DEBE_MOD_ON 	))												
#define CLK_DEBE_DRAM_OFF	(~(CLK_DEBE_DRAM_ON	))																							
#define CLK_DEFE_AHB_OFF	(~(CLK_DEFE_AHB_ON	))												
#define CLK_DEFE_MOD_OFF 	(~(CLK_DEFE_MOD_ON 	))												
#define CLK_DEFE_DRAM_OFF	(~(CLK_DEFE_DRAM_ON	))															
#define CLK_LCDC_AHB_OFF	(~(CLK_LCDC_AHB_ON	))												
#define CLK_LCDC_MOD_OFF  	(~(CLK_LCDC_MOD_ON ))																																		
#define CLK_TVE_AHB_OFF		(~(CLK_TVE_AHB_ON   ))												
#define CLK_TVE_MOD1X_OFF 	(~(CLK_TVE_MOD1X_ON ))												
#define CLK_LVDS_MOD_OFF 	(~(CLK_LVDS_MOD_ON 	))												

__hdle h_debeahbclk,h_debemclk,h_debedramclk;
__hdle h_defeahbclk,h_defemclk,h_defedramclk;
__hdle h_tveahbclk,h_tvemclk1x;
__hdle h_lcdahbclk,h_lcdmclk;
__hdle h_lvdsmclk;

__u32 g_clk_status = 0x0;

#define RESET_OSAL 
extern __panel_para_t       gpanel_info[2];

__disp_clk_tab clk_tab = //record tv/vga/hdmi mode clock requirement
{
	//TV mode and HDMI mode	
//     TVE_CLK   ,        PRE_SCALE,       PLL_CLK    , PLLX2 req      //       TV_VGA_MODE                     //INDEX, FOLLOW enum order
   {{27000000    ,  2   ,   297000000   ,   0   },   //    DISP_TV_MOD_480I                //0x0       
    {27000000    ,  2   ,   297000000   ,   0   },   //    DISP_TV_MOD_576I                //0x1   
    {54000000    ,  2   ,   297000000   ,   0   },   //    DISP_TV_MOD_480P                //0x2   
    {54000000    ,  2   ,   297000000   ,   0   },   //    DISP_TV_MOD_576P                //0x3   
    {74250000    ,  1   ,   297000000   ,   0   },   //    DISP_TV_MOD_720P_50HZ           //0x4   
    {74250000    ,  1   ,   297000000   ,   0   },   //    DISP_TV_MOD_720P_60HZ           //0x5   
    {74250000    ,  1   ,   297000000   ,   0   },   //    DISP_TV_MOD_1080I_50HZ          //0x6   
    {74250000    ,  1   ,   297000000   ,   0   },   //    DISP_TV_MOD_1080I_60HZ          //0x7   
    {74250000    ,  1   ,   297000000   ,   0   },   //    DISP_TV_MOD_1080P_24HZ          //0x8   
    {148500000   ,  1   ,   297000000   ,   0   },   //    DISP_TV_MOD_1080P_50HZ          //0x9   
    {148500000   ,  1   ,   297000000   ,   0   },   //    DISP_TV_MOD_1080P_60HZ          //0xa 
    {27000000    ,  2   ,   297000000   ,   0   },   //    DISP_TV_MOD_PAL                 //0xb 
    {27000000    ,  2   ,   297000000   ,   0   },   //    DISP_TV_MOD_PAL_SVIDEO          //0xc 
    {27000000    ,  2   ,   297000000   ,   0   },   //    DISP_TV_MOD_PAL_CVBS_SVIDEO     //0xd 
    {27000000    ,  2   ,   297000000   ,   0   },   //    DISP_TV_MOD_NTSC                //0xe 
    {27000000    ,  2   ,   297000000   ,   0   },   //    DISP_TV_MOD_NTSC_SVIDEO         //0xf
    {27000000    ,  2   ,   297000000   ,   0   },   //    DISP_TV_MOD_NTSC_CVBS_SVIDEO    //0x10
    {27000000    ,  2   ,   297000000   ,   0   },   //    DISP_TV_MOD_PAL_M               //0x11
    {27000000    ,  2   ,   297000000   ,   0   },   //    DISP_TV_MOD_PAL_M_SVIDEO        //0x12
    {27000000    ,  2   ,   297000000   ,   0   },   //    DISP_TV_MOD_PAL_M_CVBS_SVIDEO   //0x13
    {27000000    ,  2   ,   297000000   ,   0   },   //    DISP_TV_MOD_PAL_NC              //0x14
    {27000000    ,  2   ,   297000000   ,   0   },   //    DISP_TV_MOD_PAL_NC_SVIDEO       //0x15
    {27000000    ,  2   ,   297000000   ,   0   },   //    DISP_TV_MOD_PAL_NC_CVBS_SVIDEO  //0x16       
    {       0    ,  1   ,   0           ,   0   },   //    reserved                        //0x17                                                                        
    {       0    ,  1   ,   0           ,   0   },   //    reserved                        //0x18                                                          
    {       0    ,  1   ,   0           ,   0   },   //    reserved                        //0x19                                                           
    {       0    ,  1   ,   0           ,   0   },   //    reserved                        //0x1a                                                                   
    {       0    ,  1   ,   0           ,   0   },   //    reserved                        //0x1b     
    {       0    ,  1   ,   0           ,   0   },   //    reserved                        //0x1c     
    {       0    ,  1   ,   0           ,   0   }},  //    reserved                        //0x1d                                                                      
    //VGA mode
   {{147000000   ,  1   ,   294000000   ,   0   },   //    DISP_VGA_H1680_V1050            // 0X0
    {106800000   ,  1   ,   267000000   ,   1   },   //    DISP_VGA_H1440_V900             // 0X1
    {86000000    ,  1   ,   258000000   ,   0   },   //    DISP_VGA_H1360_V768             // 0X2
    {108000000   ,  1   ,   270000000   ,   1   },   //    DISP_VGA_H1280_V1024            // 0X3
    {65250000    ,  1   ,   261000000   ,   0   },   //    DISP_VGA_H1024_V768             // 0X4
    {39857143    ,  1   ,   279000000 	,   0   },   //    DISP_VGA_H800_V600              // 0X5
    {25090909    ,  1   ,   276000000 	,   0   },   //    DISP_VGA_H640_V480              // 0X6
    {       0    ,  1   ,   0           ,   0   },   //    DISP_VGA_H1440_V900_RB          // 0X7
    {       0    ,  1   ,   0           ,   0   },   //    DISP_VGA_H1680_V1050_RB         // 0X8
    {138000000   ,  1   ,   276000000   ,   0   },   //    DISP_VGA_H1920_V1080_RB         // 0X9
    {148500000   ,  1   ,   297000000   ,   0   },   //    DISP_VGA_H1920_V1080            // 0xa   
	{       0    ,  1   ,   0           ,   0   }}   //   reserved				  //0xb
};



//===================DISP_CLK_INIT===================//
//description: open AHB clock for display devices
//===================================================//
__s32 disp_clk_init(void)
{
   h_debeahbclk = OSAL_CCMU_OpenMclk(CSP_CCM_MOD_CLK_AHB_DE_BE);
   h_defeahbclk = OSAL_CCMU_OpenMclk(CSP_CCM_MOD_CLK_AHB_DE_FE);
   h_tveahbclk	 = OSAL_CCMU_OpenMclk(CSP_CCM_MOD_CLK_AHB_TVE);
   h_lcdahbclk  = OSAL_CCMU_OpenMclk(CSP_CCM_MOD_CLK_AHB_LCDC);
   
   OSAL_CCMU_MclkOnOff(h_debeahbclk, CLK_ON);
   OSAL_CCMU_MclkOnOff(h_defeahbclk, CLK_ON);
   OSAL_CCMU_MclkOnOff(h_tveahbclk	, CLK_ON);
   OSAL_CCMU_MclkOnOff(h_lcdahbclk , CLK_ON);

	g_clk_status |= CLK_DEBE_AHB_ON;
	g_clk_status |= CLK_DEFE_AHB_ON;
	g_clk_status |= CLK_TVE_AHB_ON;
	g_clk_status |= CLK_LCDC_AHB_ON;
	
   	return DIS_SUCCESS;
}

__s32 image_clk_init(__u32 sel)
{
	if(sel == 0 || sel == 1)
	{
		h_debeahbclk = OSAL_CCMU_OpenMclk(CSP_CCM_MOD_CLK_AHB_DE_BE);
		h_debemclk = OSAL_CCMU_OpenMclk(CSP_CCM_MOD_CLK_DE_BE);
		h_debedramclk = OSAL_CCMU_OpenMclk(CSP_CCM_MOD_CLK_SDRAM_DE_BE);

		//NEW OSAL_clk reset
#ifdef RESET_OSAL
	OSAL_CCMU_MclkReset(h_debemclk, RST_INVAILD);
#endif	
		OSAL_CCMU_SetMclkSrc(h_debemclk, CSP_CCM_SYS_CLK_VIDEO_PLL_1X);	//FIX CONNECT TO VIDEO PLL0
		OSAL_CCMU_SetMclkDiv(h_debemclk, 2);

		OSAL_CCMU_MclkOnOff(h_debeahbclk, CLK_ON);
		OSAL_CCMU_MclkOnOff(h_debemclk, CLK_ON);

		g_clk_status |= CLK_DEBE_AHB_ON;

	}
	return DIS_SUCCESS;

}
      

__s32 image_clk_exit(__u32 sel)
{	
	if(sel == 0 || sel == 1)
	{	
#ifdef RESET_OSAL
		OSAL_CCMU_MclkReset(h_debemclk, RST_VAILD);
#endif	
		OSAL_CCMU_MclkOnOff(h_debeahbclk, CLK_OFF);
		OSAL_CCMU_MclkOnOff(h_debedramclk, CLK_OFF);
		OSAL_CCMU_MclkOnOff(h_debemclk, CLK_OFF);
		OSAL_CCMU_CloseMclk(h_debeahbclk);
		OSAL_CCMU_CloseMclk(h_debedramclk);		
		OSAL_CCMU_CloseMclk(h_debemclk);

		g_clk_status &= (CLK_DEBE_AHB_OFF & CLK_DEBE_MOD_OFF & CLK_DEBE_DRAM_OFF);
	}
	
    return DIS_SUCCESS;
}

__s32 image_clk_on(__u32 sel)
{
	if(sel == 0 || sel == 1)
	{
		OSAL_CCMU_MclkOnOff(h_debedramclk, CLK_ON);
		//*((volatile __u32*)(0xf1c20100)) |= 1<<26 ; 
		g_clk_status |= CLK_DEBE_DRAM_ON;
	}
	return  DIS_SUCCESS;
}

__s32 image_clk_off(__u32 sel)
{
	if(sel == 0 || sel == 1)
	{
		OSAL_CCMU_MclkOnOff(h_debedramclk, CLK_OFF);
		g_clk_status &= CLK_DEBE_DRAM_OFF;
	}
	return  DIS_SUCCESS;
}

__s32 scaler_clk_init(__u32 sel)
{
    if(sel == 0 || sel == 1)
   	{
   		h_defeahbclk = OSAL_CCMU_OpenMclk(CSP_CCM_MOD_CLK_AHB_DE_FE);
		h_defedramclk = OSAL_CCMU_OpenMclk(CSP_CCM_MOD_CLK_SDRAM_DE_FE);
		h_defemclk = OSAL_CCMU_OpenMclk(CSP_CCM_MOD_CLK_DE_FE);
#ifdef RESET_OSAL
		OSAL_CCMU_MclkReset(h_defemclk, RST_INVAILD);
#endif

		OSAL_CCMU_SetMclkSrc(h_defemclk, CSP_CCM_SYS_CLK_VIDEO_PLL_1X);
		OSAL_CCMU_SetMclkDiv(h_defemclk, 1);

		OSAL_CCMU_MclkOnOff(h_defeahbclk, CLK_ON);

		g_clk_status |= CLK_DEFE_AHB_ON;
	}
	return DIS_SUCCESS;	
}

__s32 scaler_clk_exit(__u32 sel)
{		
	if(sel == 0 || sel == 1)
	{
#ifdef RESET_OSAL

		OSAL_CCMU_MclkReset(h_defemclk, RST_VAILD);
#endif
		OSAL_CCMU_MclkOnOff(h_defeahbclk, CLK_OFF);
		OSAL_CCMU_MclkOnOff(h_defedramclk, CLK_OFF);
		OSAL_CCMU_MclkOnOff(h_defemclk, CLK_OFF);
		OSAL_CCMU_CloseMclk(h_defeahbclk);
		OSAL_CCMU_CloseMclk(h_defedramclk);		
		OSAL_CCMU_CloseMclk(h_defemclk);

		g_clk_status &= (CLK_DEFE_AHB_OFF & CLK_DEFE_MOD_OFF & CLK_DEFE_DRAM_OFF);
		
	}
	
    return DIS_SUCCESS;
}

__s32 scaler_clk_on(__u32 sel)
{
	if(sel == 0 || sel == 1)
	{
		OSAL_CCMU_MclkOnOff(h_defemclk, CLK_ON);
		OSAL_CCMU_MclkOnOff(h_defedramclk, CLK_ON);
		//*((volatile __u32*)(0xf1c20100)) |= 1<<24 ; 

		g_clk_status |= ( CLK_DEFE_MOD_ON | CLK_DEFE_DRAM_ON);
	}
	return  DIS_SUCCESS;

}

__s32 scaler_clk_off(__u32 sel)
{
	if(sel == 0 || sel == 1)
	{
		OSAL_CCMU_MclkOnOff(h_defemclk, CLK_OFF);
		OSAL_CCMU_MclkOnOff(h_defedramclk, CLK_OFF);

		g_clk_status &= ( CLK_DEFE_MOD_OFF & CLK_DEFE_DRAM_OFF);
	}

	return	DIS_SUCCESS;

}

__s32 lcdc_clk_init(__u32 sel)
{
	if(sel == 0 || sel == 1)
 	{
		h_lcdahbclk = OSAL_CCMU_OpenMclk(CSP_CCM_MOD_CLK_AHB_LCDC);
		h_lcdmclk = OSAL_CCMU_OpenMclk(CSP_CCM_MOD_CLK_LCDC);

		OSAL_CCMU_SetMclkSrc(h_lcdmclk, CSP_CCM_SYS_CLK_VIDEO_PLL_1X);  //ONLY CAN BE Video Pll
		OSAL_CCMU_SetMclkDiv(h_lcdmclk, 1);  //ONLY CAN BE Video pll/1
		OSAL_CCMU_MclkOnOff(h_lcdahbclk, CLK_ON);
#ifdef RESET_OSAL
	OSAL_CCMU_MclkReset(h_lcdmclk, RST_INVAILD);
#endif	

		g_clk_status |= (CLK_LCDC_AHB_ON | CLK_LCDC_MOD_ON);
	}
	return DIS_SUCCESS; 

}

__s32 lcdc_clk_exit(__u32 sel)
{
   	if(sel == 0 || sel == 1)
	{
		OSAL_CCMU_MclkOnOff(h_lcdahbclk, CLK_OFF);
		OSAL_CCMU_MclkOnOff(h_lcdmclk, CLK_OFF);
		OSAL_CCMU_CloseMclk(h_lcdahbclk);
		OSAL_CCMU_CloseMclk(h_lcdmclk);		
#ifdef RESET_OSAL
	OSAL_CCMU_MclkReset(h_lcdmclk, RST_VAILD);
#endif	

		g_clk_status &= (CLK_LCDC_AHB_OFF & CLK_LCDC_MOD_OFF);
	}
    return DIS_SUCCESS;
}

__s32 lcdc_clk_on(__u32 sel)
{
	if(sel == 0 || sel == 1)
	{
		OSAL_CCMU_MclkOnOff(h_lcdmclk, CLK_ON);
		g_clk_status |= (CLK_LCDC_MOD_ON );
	}
	return  DIS_SUCCESS;

}

__s32 lcdc_clk_off(__u32 sel)
{
    if(sel == 0 || sel == 1)
	{
		OSAL_CCMU_MclkOnOff(h_lcdmclk, CLK_OFF);
		g_clk_status &= (CLK_LCDC_MOD_OFF);
	}
	return	DIS_SUCCESS;
	
}

__s32 tve_clk_init(void)
{
	h_tveahbclk = OSAL_CCMU_OpenMclk(CSP_CCM_MOD_CLK_AHB_TVE);
	h_tvemclk1x = OSAL_CCMU_OpenMclk(CSP_CCM_MOD_CLK_TVE_CLK1);
#ifdef RESET_OSAL
	OSAL_CCMU_MclkReset(h_tvemclk1x, RST_INVAILD);
#endif	
	OSAL_CCMU_SetMclkSrc(h_tvemclk1x, CSP_CCM_SYS_CLK_VIDEO_PLL_1X);	
	OSAL_CCMU_MclkOnOff(h_tveahbclk, CLK_ON);

	g_clk_status |= CLK_TVE_AHB_ON;
	
	return DIS_SUCCESS;
}

__s32 tve_clk_exit(void)
{
	OSAL_CCMU_MclkOnOff(h_tveahbclk, CLK_OFF);
	OSAL_CCMU_MclkOnOff(h_tvemclk1x, CLK_OFF);
#ifdef RESET_OSAL
	OSAL_CCMU_MclkReset(h_tvemclk1x, RST_VAILD);
#endif	
	OSAL_CCMU_CloseMclk(h_tveahbclk);
	OSAL_CCMU_CloseMclk(h_tvemclk1x);		

	g_clk_status &= (CLK_TVE_AHB_OFF & CLK_TVE_MOD1X_OFF);

    return DIS_SUCCESS;
}


__s32 tve_clk_on(void)
{
	OSAL_CCMU_MclkOnOff(h_tvemclk1x, CLK_ON);
	g_clk_status |= CLK_TVE_MOD1X_ON;
	*((volatile __u32*)(0xf1c20120)) = 0x8000810a;

	return DIS_SUCCESS;
}

__s32 tve_clk_off(void)
{
	OSAL_CCMU_MclkOnOff(h_tvemclk1x, CLK_OFF);
	g_clk_status &=  CLK_TVE_MOD1X_OFF;
	*((volatile __u32*)(0xf1c20120)) = 0;
	return DIS_SUCCESS;
}

__s32 disp_pll_init(void)
{
	OSAL_CCMU_SetSrcFreq(CSP_CCM_SYS_CLK_VIDEO_PLL_1X, 297000000);	
	//*((volatile __u32*)(0xf1c20000+0x10)) = 0x83006207 ;	//enable video pll
	//h_tvemclk1x = OSAL_CCMU_OpenMclk(CSP_CCM_MOD_CLK_TVE_CLK1);
	//OSAL_CCMU_SetMclkSrc(h_tvemclk1x, CSP_CCM_SYS_CLK_VIDEO_PLL_DIV2);
	//OSAL_CCMU_MclkOnOff(h_tvemclk1x, CLK_ON);

	return DIS_SUCCESS;
}
static __s32 LCD_PLL_Calc(__u32 sel, __ebios_panel_para_t * info, __u32 *divider)	//所有屏的	pll频率计算，包括HV，LVDS。。
{
	__u32 lcd_dclk_freq;	//Hz
	__u32 pll_fac;
	__u32 pll_freq;
	lcd_dclk_freq = info->lcd_dclk_freq * 1000000;
	if (info->lcd_if == 0 || info->lcd_if == 1 ||info->lcd_if == 2)// hv panel , CPU panel and  ttl panel
	{
		if (lcd_dclk_freq > 2000000 && lcd_dclk_freq <= 300000000) //MHz 
		{
			*divider = 297000000/(lcd_dclk_freq);	//divider for dclk in tcon0
			pll_freq = 297000000;//((lcd_dclk_freq * (*divider) + 1500000)/3000000)*3000000;
			__log("*divider=%d\n",*divider);
			#ifdef FPGA_PLATFORM
			*divider = 4 ;
			#endif
			if(info->tcon_index == 0)
			{
				TCON0_set_dclk_div(sel, *divider);
			}
		}
		else 
		{
			return -1;
		}
		
	}
	else if(info->lcd_if == 3) // lvds panel
	{
		if (lcd_dclk_freq > 2000000 && lcd_dclk_freq <= 94000000) //pixel clk
		{
			pll_fac = (lcd_dclk_freq * 7 + 3000000)/6;	//divider for tve_clkx 
			pll_freq = pll_fac * 6;
		}
		else
		{
			return -1;
		}
	}
	return pll_freq;
}



__s32 disp_clk_cfg(__u32 sel, __u32 type, __u8 mode)
{	
	__u32 pll_freq, tve_freq = 27000000;
	
	__s32 videopll_sel, pre_scale = 1;
	__u32 lcd_clk_div;
	if(type == DISP_OUTPUT_TYPE_TV )
	{
		pll_freq = clk_tab.tv_clk_tab[mode].pll_clk;
		tve_freq = clk_tab.tv_clk_tab[mode].tve_clk;
		pre_scale = clk_tab.tv_clk_tab[mode].pre_scale;
	}
	else if(type == DISP_OUTPUT_TYPE_VGA)
	{
		pll_freq = clk_tab.vga_clk_tab[mode].pll_clk;
		tve_freq = clk_tab.vga_clk_tab[mode].tve_clk;
		pre_scale = clk_tab.vga_clk_tab[mode].pre_scale;
	}
	else if(type == DISP_OUTPUT_TYPE_LCD)//297 000 000 / 75 *1000000 取整为3，TCON clk寄存器无法设置3这个值
	{
		pll_freq = LCD_PLL_Calc(sel, (__ebios_panel_para_t*)&gpanel_info[sel], &lcd_clk_div);
		if (gpanel_info[sel].lcd_if == 3)	//lvds panel , dont support in 19'
		{
			tve_freq = pll_freq/14;
		}
	}
	else if(type == DISP_OUTPUT_TYPE_HDMI)
	{
		pll_freq = clk_tab.tv_clk_tab[mode].pll_clk;
		tve_freq = clk_tab.tv_clk_tab[mode].tve_clk;
		pre_scale = clk_tab.tv_clk_tab[mode].pre_scale;
		TCON0_set_dclk_div(sel, pll_freq/tve_freq);
	}

	if ( (videopll_sel = disp_pll_assign(sel, pll_freq)) == -1)
	{
		return DIS_FAIL;
	}
	disp_pll_set(sel, videopll_sel, pll_freq, tve_freq, pre_scale, lcd_clk_div, type);
	gdisp.screen[sel].pll_use_status |= VIDEO_PLL_USED;
	
	return DIS_SUCCESS;
}

__s32 disp_pll_assign(__u32 sel, __u32 pll_clk)
{
	__u32 pll_use_status;
	pll_use_status = gdisp.screen[sel].pll_use_status;
	
	if(pll_clk >= 270000000 && pll_clk <= 300000000)
	{
		if(!(pll_use_status & VIDEO_PLL_USED))	//no one use video pll
		{
			return 0;	//Video pll assign
		}
		else if(OSAL_CCMU_GetSrcFreq(CSP_CCM_SYS_CLK_VIDEO_PLL_1X) == pll_clk)	//PLL used by lcdc, but freq equal to what you want to set
		{
			return 0;	//Video pll assign
		}
		else	//Normally wont go here, unless opening lcdc when it was open but not close
		{
			DE_WRN("Can't assign Video PLL for this device\n");	
			return -1;	//fail to assign
		}
	}
	else		//if pll clk can't assign in range of 270~300MHz, fail to assign
	{
		return -1;
	}
}

__s32 disp_pll_set(__u32 sel, __s32 videopll_sel, __u32 pll_freq, __u32 tve_freq, __s32 pre_scale, __u32 lcd_clk_div, __u32 type)
{
	__u32 tveclk;
	
	tveclk = (pre_scale == 2) ? CSP_CCM_MOD_CLK_TVE_CLK2: CSP_CCM_MOD_CLK_TVE_CLK1;
		
	OSAL_CCMU_SetSrcFreq(CSP_CCM_SYS_CLK_VIDEO_PLL_1X,pll_freq);	//Set related Video Pll Frequency
		
	if(type != DISP_OUTPUT_TYPE_LCD && type !=DISP_OUTPUT_TYPE_HDMI)
	{
		OSAL_CCMU_SetMclkSrc(h_tvemclk1x, tveclk);
		OSAL_CCMU_SetMclkDiv(h_tvemclk1x, pll_freq/tve_freq);
	}
	
	return DIS_SUCCESS;
}

__s32 BSP_disp_clk_on(void)
{
	//AHB CLK
	if((g_clk_status & CLK_DEFE_AHB_ON) == CLK_DEFE_AHB_ON)
	{
		OSAL_CCMU_MclkOnOff(h_defeahbclk, CLK_ON);
	}
	if((g_clk_status & CLK_DEBE_AHB_ON) == CLK_DEBE_AHB_ON)
	{
		OSAL_CCMU_MclkOnOff(h_debeahbclk, CLK_ON);
	}

	//OSAL_CCMU_MclkOnOff(h_lcdahbclk, CLK_ON);
	//OSAL_CCMU_MclkOnOff(h_lcd1ahbclk, CLK_ON);
	//OSAL_CCMU_MclkOnOff(h_tveahbclk, CLK_ON);
	
	//DRAM CLK
	if((g_clk_status & CLK_DEFE_DRAM_ON) == CLK_DEFE_DRAM_ON)
	{
		OSAL_CCMU_MclkOnOff(h_defedramclk, CLK_ON);
	}
	if((g_clk_status & CLK_DEBE_DRAM_ON) == CLK_DEBE_DRAM_ON)
	{
		OSAL_CCMU_MclkOnOff(h_debedramclk, CLK_ON);
	}
	
	//MODULE CLK
	if((g_clk_status & CLK_DEFE_MOD_ON) == CLK_DEFE_MOD_ON)
	{
		OSAL_CCMU_MclkOnOff(h_defemclk, CLK_ON);
	}
	if((g_clk_status & CLK_DEBE_MOD_ON) == CLK_DEBE_MOD_ON)
	{
		OSAL_CCMU_MclkOnOff(h_debemclk, CLK_ON);
	}
	if((g_clk_status & CLK_LCDC_MOD_ON) == CLK_LCDC_MOD_ON)
	{
		OSAL_CCMU_MclkOnOff(h_lcdmclk, CLK_ON);
	}
	if((g_clk_status & CLK_TVE_MOD1X_ON) == CLK_TVE_MOD1X_ON)
	{
		OSAL_CCMU_MclkOnOff(h_tvemclk1x, CLK_ON);
	}

	return DIS_SUCCESS;
}

__s32 BSP_disp_clk_off(void)
{		
	//AHB CLK
	if((g_clk_status & CLK_DEFE_AHB_ON) == CLK_DEFE_AHB_ON)
	{
		OSAL_CCMU_MclkOnOff(h_defeahbclk, CLK_OFF);
	}
	if((g_clk_status & CLK_DEBE_AHB_ON) == CLK_DEBE_AHB_ON)
	{
		OSAL_CCMU_MclkOnOff(h_debeahbclk, CLK_OFF);
	}
	//OSAL_CCMU_MclkOnOff(h_lcdahbclk, CLK_OFF);
	//OSAL_CCMU_MclkOnOff(h_lcd1ahbclk, CLK_OFF);
	//OSAL_CCMU_MclkOnOff(h_tveahbclk, CLK_OFF);
	
	//DRAM CLK
	if((g_clk_status & CLK_DEFE_DRAM_ON) == CLK_DEFE_DRAM_ON)
	{
		OSAL_CCMU_MclkOnOff(h_defedramclk, CLK_OFF);
	}
	if((g_clk_status & CLK_DEBE_DRAM_ON) == CLK_DEBE_DRAM_ON)
	{
		OSAL_CCMU_MclkOnOff(h_debedramclk, CLK_OFF);
	}
	
	//MODULE CLK
	if((g_clk_status & CLK_DEFE_MOD_ON) == CLK_DEFE_MOD_ON)
	{
		OSAL_CCMU_MclkOnOff(h_defemclk, CLK_OFF);
	}
	if((g_clk_status & CLK_DEBE_MOD_ON) == CLK_DEBE_MOD_ON)
	{
		OSAL_CCMU_MclkOnOff(h_debemclk, CLK_OFF);
	}
	if((g_clk_status & CLK_LCDC_MOD_ON) == CLK_LCDC_MOD_ON)
	{
		OSAL_CCMU_MclkOnOff(h_lcdmclk, CLK_OFF);
	}
	if((g_clk_status & CLK_TVE_MOD1X_ON) == CLK_TVE_MOD1X_ON)
	{
		OSAL_CCMU_MclkOnOff(h_tvemclk1x, CLK_OFF);
	}

	return DIS_SUCCESS;
}

