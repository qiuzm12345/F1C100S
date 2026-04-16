#include "disp_de.h"
#include "disp_display.h"
#include "disp_event.h"
#include "disp_scaler.h"
#include "disp_clk.h"
#include "disp_lcd.h"

#ifdef __MELIS_OSAL__
__s32 Image_event_proc(void *parg)
#endif
#ifdef __LINUX_OSAL__
__s32 Image_event_proc(int irq, void *parg)
#endif
{
    __u8 img_intflags;
    __u32 sel = (__u32)parg;

    img_intflags = DE_BE_QueryINT(sel);
    if(img_intflags & DE_IMG_IRDY_IE)		
    {
		DE_BE_ClearINT(sel,DE_IMG_IRDY_IE);
		//if(gdisp.scaler[sel].b_cfg_reg)
		//{   
		//    gdisp.init_para.disp_int_process(sel);
		//}
    }
    return OSAL_IRQ_RETURN;
}

__s32 Image_init(__u32 sel)
{
    
    image_clk_init(sel);
	image_clk_on(sel);	//when access image registers, must open MODULE CLOCK of image
	DE_BE_Reg_Init(sel);
    if(sel == 0)
    {
        BSP_disp_sprite_init(sel);
    }
    DE_BE_enhance_enable(sel, 1);
    BSP_disp_set_yuv_output(sel, FALSE);
    BSP_disp_enhance_enable(sel, FALSE);
    Image_open(sel);

    return DIS_SUCCESS;
}
      
__s32 Image_exit(__u32 sel)
{    
    DE_BE_DisableINT(sel, DE_IMG_IRDY_IE);
    if(sel == 0)
    {
        BSP_disp_sprite_exit(sel);
    }
    image_clk_exit(sel);
        
    return DIS_SUCCESS;
}

__s32 Image_open(__u32  sel)
{
   DE_BE_Enable(sel);
      
   return DIS_SUCCESS;
}
      

__s32 Image_close(__u32 sel)
{
   DE_BE_Disable(sel);
   
   gdisp.screen[sel].status &= IMAGE_USED_MASK;
   
   return DIS_SUCCESS;
}


__s32 BSP_disp_set_bright(__u32 sel, __u32 bright)
{
    if(sel == 0)
    {    	
    	if(gdisp.screen[sel].enhance_en == 1)
    	{
        	Be_Set_Enhance(sel, gdisp.screen[sel].bout_yuv, bright, gdisp.screen[sel].contrast, gdisp.screen[sel].saturation, gdisp.screen[sel].hue);
        }  
        gdisp.screen[sel].bright = bright;
        
        return DIS_SUCCESS;
    }
    return DIS_NOT_SUPPORT;
}

__s32 BSP_disp_get_bright(__u32 sel)
{
    if(sel == 0)
    {
        return gdisp.screen[sel].bright;
    }
    return DIS_NOT_SUPPORT;
}

__s32 BSP_disp_set_contrast(__u32 sel, __u32 contrast)
{
    if(sel == 0)
    {    	
    	if(gdisp.screen[sel].enhance_en == 1)
    	{
			Be_Set_Enhance(sel, gdisp.screen[sel].bout_yuv, gdisp.screen[sel].bright, contrast, gdisp.screen[sel].saturation, gdisp.screen[sel].hue);
    	}
        gdisp.screen[sel].contrast = contrast;
        
        return DIS_SUCCESS;
    }
    return DIS_NOT_SUPPORT;
}

__s32 BSP_disp_get_contrast(__u32 sel)
{
    if(sel == 0)
    {
        return gdisp.screen[sel].contrast;
    }
    return DIS_NOT_SUPPORT;
}

__s32 BSP_disp_set_saturation(__u32 sel, __u32 saturation)
{
    if(sel == 0)
    {
    	if(gdisp.screen[sel].enhance_en == 1)
    	{	
        	Be_Set_Enhance(sel, gdisp.screen[sel].bout_yuv, gdisp.screen[sel].bright, gdisp.screen[sel].contrast, saturation, gdisp.screen[sel].hue);
		}
		gdisp.screen[sel].saturation = saturation;
        return DIS_SUCCESS;
    }
    return DIS_NOT_SUPPORT;
}

__s32 BSP_disp_get_saturation(__u32 sel)
{
    if(sel == 0)
    {
        return gdisp.screen[sel].saturation;
    }
    return DIS_NOT_SUPPORT;
}

__s32 BSP_disp_set_hue(__u32 sel, __u32 hue)
{
    if(sel == 0)
    {    	
    	if(gdisp.screen[sel].enhance_en == 1)
    	{
        	Be_Set_Enhance(sel, gdisp.screen[sel].bout_yuv, gdisp.screen[sel].bright, gdisp.screen[sel].contrast, gdisp.screen[sel].saturation, hue);
        }  
        gdisp.screen[sel].hue = hue;
        
        return DIS_SUCCESS;
    }
    return DIS_NOT_SUPPORT;
}

__s32 BSP_disp_get_hue(__u32 sel)
{
    if(sel == 0)
    {
        return gdisp.screen[sel].hue;
    }
    return DIS_NOT_SUPPORT;
}

__s32 BSP_disp_set_yuv_output(__u32 sel, __bool bout_yuv)
{
    if(sel == 0)
    {
        gdisp.screen[sel].bout_yuv = bout_yuv;
        //Be_Set_Enhance(sel, gdisp.screen[sel].bout_yuv, gdisp.screen[sel].bright, gdisp.screen[sel].contrast, gdisp.screen[sel].saturation);
        return DIS_SUCCESS;
    }
    return DIS_NOT_SUPPORT;
}

__s32 disp_de_flicker_enable(__u32 sel, __u32 enable )
{
	__disp_output_scan_mode_t scan_mode;
	
	if(sel == 0)
	{
		if(enable == TRUE)
		{
			if(gdisp.screen[sel].de_flicker_status & DE_FLICKER_REQUIRED)
			{
				Disp_get_screen_scan_mode(sel, &scan_mode);
				if(scan_mode == DISP_OUTPUT_SCAN_MODE_INTERLACED)
				{
					if(gdisp.scaler[0].status & SCALER_USED)	//in aw1619 de-flicker and scaler0 use same hw resource
					{
						DE_WRN("de: CANNOT OPEN de-flicker due to scaler using!\n");
						DE_WRN("de: Will OPEN de-flicker when scaler disable automatic!\n");
					}
					else // scaler0 not using
					{
						DE_BE_de_flicker_enable(sel, TRUE);
						gdisp.screen[sel].de_flicker_status |= DE_FLICKER_USED;
					}
				}
			}
		}
		else
		{
			DE_BE_de_flicker_enable(sel, FALSE);
			gdisp.screen[sel].de_flicker_status &= DE_FLICKER_USED_MASK;
		}
		return DIS_SUCCESS;
	}
	return DIS_NOT_SUPPORT;
}

__s32 BSP_disp_set_de_flicker(__u32 sel, __bool enable)
{
	if(sel == 0)
	{
		if(enable == TRUE)
		{
			gdisp.screen[sel].de_flicker_status |= DE_FLICKER_REQUIRED;
		}
		else if(enable == FALSE)
		{
			gdisp.screen[sel].de_flicker_status &= DE_FLICKER_REQUIRED_MASK;
		}
		disp_de_flicker_enable(sel, enable);
		return DIS_SUCCESS;
	}
	return DIS_NOT_SUPPORT;
}

__s32 BSP_disp_get_de_flicker(__u32 sel)
{
	if(sel == 0)
	{
		if(gdisp.screen[sel].de_flicker_status & DE_FLICKER_REQUIRED)
		{	
			return TRUE;
		}
		else 
		{
			return FALSE;
		}
	}
		 return FALSE;
}

__s32 BSP_disp_enhance_enable(__u32 sel, __bool enable)
{
    if(sel == 0)
    {
    	if(enable)
    	{
        	Be_Set_Enhance(sel, gdisp.screen[sel].bout_yuv, gdisp.screen[sel].bright, gdisp.screen[sel].contrast, gdisp.screen[sel].saturation, gdisp.screen[sel].hue);
       	}
       	else
       	{
       		Be_Set_Enhance(sel, gdisp.screen[sel].bout_yuv, 50, 50, 50, 50);
       	}
        gdisp.screen[sel].enhance_en = enable;
        return DIS_SUCCESS;
    }
    return DIS_NOT_SUPPORT;
}

__s32 BSP_disp_get_enhance_enable(__u32 sel)
{
    if(sel == 0)
    {
        return gdisp.screen[sel].enhance_en;
    }
    return DIS_NOT_SUPPORT;
}

