/*
************************************************************************************************************************
*                                                          lcd
*
*                                  Copyright(C), 2006-2010, AllWinner Technology Co., Ltd.
*											       All Rights Reserved
*
* File Name   : dsk_display_lcd.c
*
* Author      : Gary.Wang
*
* Version     : 1.0
*
* Date        : 2010.09.02
*
* Description :
* 
* Others      : None at present.
*
*
* History     :
*
*  <Author>        <time>       <version>      <description>
*
* Gary.Wang      2010.09.02        1.0         build the file
*
************************************************************************************************************************
*/
#ifndef  __DSK_DISPLAY_LCD_C__
#define  __DSK_DISPLAY_LCD_C__


#include "dsk_display_i.h"


/*
****************************************************************************************************
*Name        : dsk_display_lcd_on
*Prototype   : __s32 dsk_display_lcd_on(void)
*Arguments   : void
*Return      : EPDK_OK     succeed
*              EPDK_FAIL   fail
*Description : open the LCD display.
*Other       :
****************************************************************************************************
*/
__s32 dsk_display_lcd_on(void)
{
    __disp_output_type_t  	output;
	ES_FILE      		   *p_disp = NULL;
    
	/* open display driver */
	p_disp = eLIBs_fopen(DISP_DRV_PATH, "r+");
	if( p_disp == NULL )
	{
	    __err("Error in opening display driver.\n");
	    goto error;
	}

    /* get output type and format */
    
    output = (__disp_output_type_t)eLIBs_fioctrl(p_disp, DISP_CMD_GET_OUTPUT_TYPE, 0, 0);
   
	if( output == DISP_OUTPUT_TYPE_NONE )
	{
		eLIBs_fioctrl(p_disp, DISP_CMD_LCD_ON, 0, 0);	
	}
    
	/* close display driver */
    eLIBs_fclose(p_disp);
    p_disp = NULL;
    
    return EPDK_OK;
    
error:
    if( p_disp != NULL )
    {
        eLIBs_fclose(p_disp);
        p_disp = NULL;
    }
    return EPDK_FAIL;
}

/*
****************************************************************************************************
*Name        : dsk_display_lcd_off
*Prototype   : __s32 dsk_display_lcd_off(void)
*Arguments   : void
*Return      : EPDK_OK     succeed
*              EPDK_FAIL   fail
*Description : close the LCD display.
*Other       :
****************************************************************************************************
*/
__s32 dsk_display_lcd_off(void)
{
    __disp_output_type_t  	output;
	ES_FILE      		   *p_disp = NULL;
    
	/* open display driver */
	p_disp = eLIBs_fopen(DISP_DRV_PATH, "r+");
	if( p_disp == NULL )
	{
	    __err("Error in opening display driver.\n");
	    goto error;
	}

    /* get output type and format */
    
    output = (__disp_output_type_t)eLIBs_fioctrl(p_disp, DISP_CMD_GET_OUTPUT_TYPE, 0, 0);
    
	if( output == DISP_OUTPUT_TYPE_LCD )
	{		
		eLIBs_fioctrl(p_disp, DISP_CMD_LCD_OFF, 0, 0);	// note: Õâ¾äÓÐÑÓÊ±
	}
    
	/* close display driver */
    eLIBs_fclose(p_disp);
    p_disp = NULL;
    
    return EPDK_OK;
    
error:
    if( p_disp != NULL )
    {
        eLIBs_fclose(p_disp);
        p_disp = NULL;
    }
    return EPDK_FAIL;
}


/*
****************************************************************************************************
*Name        : dsk_display_set_lcd_bright
*Prototype   : __s32 dsk_display_set_lcd_bright(__LION_BRIGHT_t level)
*Arguments   : level       input. bright level.
*Return      : EPDK_OK     succeed
*              EPDK_FAIL   fail
*Description : set the bright level of the LCD.
*Other       :
****************************************************************************************************
*/
__s32 dsk_display_set_lcd_bright(__lion_bright_t level)
{
    __disp_output_type_t  	output;
	ES_FILE      		   *p_disp = NULL;
	__disp_lcd_bright_t  	lcd_bright;
    __u32 arg[3];
	
	/* open display driver */
	p_disp = eLIBs_fopen(DISP_DRV_PATH, "r+");
	if( p_disp == NULL )
	{
	    __err("Error in opening display driver.\n");
	    goto error;
	}

    /* get output type and format */
    
    output = (__disp_output_type_t)eLIBs_fioctrl(p_disp, DISP_CMD_GET_OUTPUT_TYPE, 0, 0);
    
	if( output == DISP_OUTPUT_TYPE_LCD )
	{		
        switch(level)
    	{
    		case LION_BRIGHT_LEVEL1:
    			lcd_bright = DISP_LCD_BRIGHT_LEVEL0;
    			break;

    		case LION_BRIGHT_LEVEL2:
    			lcd_bright = DISP_LCD_BRIGHT_LEVEL1;
    			break;

    		case LION_BRIGHT_LEVEL3:
    			lcd_bright = DISP_LCD_BRIGHT_LEVEL2;
    			break;

    		case LION_BRIGHT_LEVEL4:
    			lcd_bright = DISP_LCD_BRIGHT_LEVEL3;
    			break;

    		case LION_BRIGHT_LEVEL5:
    			lcd_bright = DISP_LCD_BRIGHT_LEVEL4;
    			break;
    		
    		case LION_BRIGHT_LEVEL6:
    			lcd_bright = DISP_LCD_BRIGHT_LEVEL5;
    			break;
    		
    		case LION_BRIGHT_LEVEL7:
    			lcd_bright = DISP_LCD_BRIGHT_LEVEL6;
    			break;
    		
    		case LION_BRIGHT_LEVEL8:
    			lcd_bright = DISP_LCD_BRIGHT_LEVEL7;
    			break;
    		
    		case LION_BRIGHT_LEVEL9:
    			lcd_bright = DISP_LCD_BRIGHT_LEVEL8;
    			break;
    		
    		case LION_BRIGHT_LEVEL10:
    			lcd_bright = DISP_LCD_BRIGHT_LEVEL9;
    			break;
    		
    		case LION_BRIGHT_LEVEL11:
    			lcd_bright = DISP_LCD_BRIGHT_LEVEL10;
    			break;
    		
    		case LION_BRIGHT_LEVEL12:
    			lcd_bright = DISP_LCD_BRIGHT_LEVEL11;
    			break;
    		
    		case LION_BRIGHT_LEVEL13:
    			lcd_bright = DISP_LCD_BRIGHT_LEVEL12;
    			break;
    			
    		case LION_BRIGHT_LEVEL14:
    			lcd_bright = DISP_LCD_BRIGHT_LEVEL13;
    			break;
    			
    		case LION_BRIGHT_LEVEL15:
    			lcd_bright = DISP_LCD_BRIGHT_LEVEL14;
    			break;
    			
    		case LION_BRIGHT_LEVEL16:
    			lcd_bright = DISP_LCD_BRIGHT_LEVEL15;
    			break;
    			
    		default:
    			lcd_bright = DISP_LCD_BRIGHT_LEVEL11;
    			break;
    	}
		
		arg[0] = lcd_bright;
		arg[1] = 0;
		arg[2] = 0;
		eLIBs_fioctrl(p_disp, DISP_CMD_LCD_SET_BRIGHTNESS, 0, (void *)arg);		
    	
	}
    
	/* close display driver */
    eLIBs_fclose(p_disp);
    p_disp = NULL;
    
    return EPDK_OK;
    
error:
    if( p_disp != NULL )
    {
        eLIBs_fclose(p_disp);
        p_disp = NULL;
    }
    return EPDK_FAIL;
}


/*
****************************************************************************************************
*Name        : dsk_display_get_lcd_bright
*Prototype   : __LION_BRIGHT_t dsk_display_get_lcd_bright( void )
*Arguments   : void
*Return      : the bright level of the LCD.
*Description : get the bright level of the LCD.
*Other       :
****************************************************************************************************
*/
__lion_bright_t dsk_display_get_lcd_bright( void )
{
    __disp_output_type_t  	output;
	ES_FILE      		   *p_disp = NULL;
	__lion_bright_t			level;
	__disp_lcd_bright_t  	lcd_bright;
    
	/* open display driver */
	p_disp = eLIBs_fopen(DISP_DRV_PATH, "r+");
	if( p_disp == NULL )
	{
	    __err("Error in opening display driver.\n");
	    goto error;
	}

    /* get output type and format */
    level = LION_BRIGHT_LEVEL1;
    
    output = (__disp_output_type_t)eLIBs_fioctrl(p_disp, DISP_CMD_GET_OUTPUT_TYPE, 0, 0);
    
	if( output == DISP_OUTPUT_TYPE_LCD )
	{		
		lcd_bright = (__disp_lcd_bright_t)eLIBs_fioctrl(p_disp, DISP_CMD_LCD_GET_BRIGHTNESS, 0, 0);	
		switch(lcd_bright)
    	{
    		case DISP_LCD_BRIGHT_LEVEL0:
    			level = LION_BRIGHT_LEVEL1;
    			break;

    		case DISP_LCD_BRIGHT_LEVEL1:
    			level = LION_BRIGHT_LEVEL2;
    			break;

    		case DISP_LCD_BRIGHT_LEVEL2:
    			level = LION_BRIGHT_LEVEL3;
    			break;

    		case DISP_LCD_BRIGHT_LEVEL3:
    			level = LION_BRIGHT_LEVEL4;
    			break;

    		case DISP_LCD_BRIGHT_LEVEL4:
    			level = LION_BRIGHT_LEVEL5;
    			break;
    		
    		case DISP_LCD_BRIGHT_LEVEL5:
    			level = LION_BRIGHT_LEVEL6;
    			break;
    		
    		case DISP_LCD_BRIGHT_LEVEL6:
    			level = LION_BRIGHT_LEVEL7;
    			break;
    		
    		case DISP_LCD_BRIGHT_LEVEL7:
    			level = LION_BRIGHT_LEVEL8;
    			break;
    		
    		case DISP_LCD_BRIGHT_LEVEL8:
    			level = LION_BRIGHT_LEVEL9;
    			break;
    		
    		case DISP_LCD_BRIGHT_LEVEL9:
    			level = LION_BRIGHT_LEVEL10;
    			break;
    		
    		case DISP_LCD_BRIGHT_LEVEL10:
    			level = LION_BRIGHT_LEVEL11;
    			break;
    		
    		case DISP_LCD_BRIGHT_LEVEL11:
    			level = LION_BRIGHT_LEVEL12;
    			break;
    		
    		case DISP_LCD_BRIGHT_LEVEL12:
    			level = LION_BRIGHT_LEVEL13;
    			break;
    			
    		case DISP_LCD_BRIGHT_LEVEL13:
    			level = LION_BRIGHT_LEVEL14;
    			break;
    			
    		case DISP_LCD_BRIGHT_LEVEL14:
    			level = LION_BRIGHT_LEVEL15;
    			break;
    			
    		case DISP_LCD_BRIGHT_LEVEL15:
    			level = LION_BRIGHT_LEVEL16;
    			break;
    			
    		default:
    			level = LION_BRIGHT_;
    			break;
    	}
    			
	}
    
	/* close display driver */
    eLIBs_fclose(p_disp);
    p_disp = NULL;
    
    return level;
    
error:
    if( p_disp != NULL )
    {
        eLIBs_fclose(p_disp);
        p_disp = NULL;
    }
    return LION_BRIGHT_;
}




/*********************************************************************************************************
2018/10/12 add
*********************************************************************************************************/

static 	ES_FILE*                p_disp;

/*********************************************************************************************************
*                           
*Description: open handle of display module
*
*Arguments  : None.
*
*Return     : result.
*               EPDK_OK,    open  handle successed;
*               EPDK_FAIL,  open  handle failed;
*********************************************************************************************************/
__s32 display_module_init(void)
{
	p_disp = eLIBs_fopen("b:\\DISP\\DISPLAY", "r+");
	if(p_disp == NULL)
	{
		__wrn(" Display cannot be open !\n");
		return EPDK_FAIL;		
	} 
	//set_display_lcd_bright(DISP_LCD_BRIGHT_LEVEL12);
	return EPDK_OK;
}


/*********************************************************************************************************
*                           
*Description: close handle of display module
*
*Arguments  : None.
*
*Return     : result.
*               EPDK_OK,    close  display handle successed;
*               EPDK_FAIL,  close  display handle failed;
*********************************************************************************************************/
__s32 display_module_exit(void)
{
	if(p_disp )
	{
		eLIBs_fclose(p_disp);
		p_disp = NULL ;
	} 
	return EPDK_OK;
}

/*********************************************************************************************************
*                           
*Description: close display
*
*Arguments  : None.
*
*Return     : display output type closed  
*                   
*********************************************************************************************************/
__disp_output_type_t   set_display_off(void)
{
	__disp_output_type_t    output;
	display_module_init();
	output  = (__disp_output_type_t)eLIBs_fioctrl(p_disp, DISP_CMD_GET_OUTPUT_TYPE, 0, 0);
	if(output == DISP_OUTPUT_TYPE_LCD)
	{		
	    eLIBs_fioctrl(p_disp, DISP_CMD_LCD_OFF, 0, 0);  
	}
	else if(output == DISP_OUTPUT_TYPE_TV)
	{		
		eLIBs_fioctrl(p_disp, DISP_CMD_TV_OFF, 0, 0);
	}
	else if(output == DISP_OUTPUT_TYPE_VGA)
	{
		eLIBs_fioctrl(p_disp, DISP_CMD_VGA_OFF, 0, 0);
	}
	else if(output == DISP_OUTPUT_TYPE_HDMI)
	{		
		eLIBs_fioctrl(p_disp, DISP_CMD_HDMI_OFF, 0, 0);	
	}	
	
	display_module_exit();
	return output;
}


/*********************************************************************************************************
*                           
*Description: open display
*
*Arguments  : display output type select --> LCD TV VGA or HDMI 
*			  enum __disp_output_type_t
*				
*Return     : result. EPDK_OK:  open display successed
*                   
*********************************************************************************************************/
__s32   set_display_on(__disp_output_type_t output)
{
    __s32           ret;
	
	display_module_init();
	if(output == DISP_OUTPUT_TYPE_LCD)
	{	
	    ret = eLIBs_fioctrl(p_disp, DISP_CMD_LCD_ON, 0, 0);  
	}
	else if(output == DISP_OUTPUT_TYPE_TV)
	{   
		ret = eLIBs_fioctrl(p_disp, DISP_CMD_TV_ON, 0, 0);
	}
	else if(output == DISP_OUTPUT_TYPE_VGA)
	{	
		ret = eLIBs_fioctrl(p_disp, DISP_CMD_VGA_ON, 0, 0);
	}
	else if(output == DISP_OUTPUT_TYPE_HDMI)
	{	
		ret = eLIBs_fioctrl(p_disp, DISP_CMD_HDMI_ON, 0, 0);	
	}	
	display_module_exit();	
	return ret;
}


/*********************************************************************************************************
*                           
*Description: set TV display format
*
*Arguments  : TV display format  
*			  enum  __disp_tv_mode_t
*
*Return     : result. EPDK_OK:  set mode successed
*                   
*********************************************************************************************************/
__s32   display_set_tv_format(__disp_tv_mode_t tv_mode)
{
    __s32           ret;
	__u32           arg[3];
	
	display_module_init();
	arg[0] = tv_mode;
	arg[1] = 0;
	arg[2] = 0;
    ret = eLIBs_fioctrl(p_disp, DISP_CMD_TV_SET_MODE, 0, (void *)arg);
	display_module_exit();

    return ret;
}


/*********************************************************************************************************
*                           
*Description: set VGA display format
*
*Arguments  : VGA display format  selected 
*			  enum  __disp_vga_mode_t
*
*Return     : result. EPDK_OK:  set format successed
*                   
*********************************************************************************************************/
__s32   display_set_vga_format(__disp_vga_mode_t vga_mode)
{
    __s32           ret;
	__u32           arg[3];

	display_module_init();
	arg[0] = vga_mode;
	arg[1] = 0;
	arg[2] = 0;
    ret = eLIBs_fioctrl(p_disp, DISP_CMD_VGA_SET_MODE, 0, (void *)arg);
	display_module_exit();
    
    return ret;
}

/*********************************************************************************************************
*                           
*Description: set HDMI display format
*
*Arguments  : HDMI display format  selected
*			  enum  __disp_tv_mode_t
*
*Return     : result. EPDK_OK:  set format successed
*                   
*********************************************************************************************************/
__s32   display_set_hdmi_format(__disp_tv_mode_t tv_mode)
{
    __s32           ret;
	__u32           arg[3];
	
	display_module_init();
	arg[0] = tv_mode;
	arg[1] = 0;
	arg[2] = 0;
    ret = eLIBs_fioctrl(p_disp, DISP_CMD_HDMI_SET_MODE, 0, (void *)arg);
    display_module_exit();
    return ret;
}

/*********************************************************************************************************
*                           
*Description: get display output type
*
*Arguments  : None
*			  
*
*Return     : display output type: LCD VGA HDMI or TV
*             enum __disp_output_type_t      
*********************************************************************************************************/
__s32   display_get_output_type(void)
{
	__disp_output_type_t  	output;
	
	display_module_init();
	output = (__disp_output_type_t)eLIBs_fioctrl(p_disp, DISP_CMD_GET_OUTPUT_TYPE, 0, 0);
	display_module_exit();
	return output;
}


/*********************************************************************************************************
*                           
*Description: set LCD display backlight level
*
*Arguments  : LCD display backlight level selected :LEVEL0 ~ LEVEL15
*			  enum  __disp_lcd_bright_t
*
*Return     : result. EPDK_OK:  set backlight level successed
*                   
*********************************************************************************************************/
__s32   display_set_lcd_bright(__disp_lcd_bright_t level)
{
	__u32                   arg[3];
	__disp_output_type_t  	output;

	display_module_init();
	output = (__disp_output_type_t)eLIBs_fioctrl(p_disp, DISP_CMD_GET_OUTPUT_TYPE, 0, 0);
	
	if(output == DISP_OUTPUT_TYPE_LCD)
	{	
        arg[0] = level;
        arg[1] = 0;
        arg[2] = 0;
		eLIBs_fioctrl(p_disp, DISP_CMD_LCD_SET_BRIGHTNESS, 0, (void *)arg);
	}
	
	display_module_exit();
	return EPDK_OK;
}


/*********************************************************************************************************
*                           
*Description: get LCD display backlight level
*
*Arguments  : None.
*			  
*
*Return     : LCD backlight level:LEVEL0 ~ LEVEL15
*                   
*********************************************************************************************************/
__disp_lcd_bright_t   display_get_lcd_bright(void)
{
	__disp_output_type_t  	output;
	__disp_lcd_bright_t  	lcd_bright;

	display_module_init();
	output = (__disp_output_type_t)eLIBs_fioctrl(p_disp, DISP_CMD_GET_OUTPUT_TYPE, 0, 0);
	
	if(output == DISP_OUTPUT_TYPE_LCD)
	{	
		lcd_bright = eLIBs_fioctrl(p_disp, DISP_CMD_LCD_GET_BRIGHTNESS, 0, 0);
	}
	
	display_module_exit();
	return lcd_bright;
}

/*********************************************************************************************************
*                           
*Description: enable display enhance (change bright¡¢contrast¡¢saturation¡¢hue£¬etc.)
*
*Arguments  : None
*			  
*
*Return     : result:  DIS_NOT_SUPPORT    enhance not support
*                      DIS_SUCCESS        enhance set successed
*********************************************************************************************************/
__s32   display_enhance_on(void)
{
	__s32  ret;
	display_module_init();
	ret =  eLIBs_fioctrl(p_disp, DISP_CMD_ENHANCE_ON, 0, 0);
	display_module_exit();
	return ret;
}


/*********************************************************************************************************
*                           
*Description: disable display enhance 
*			  and set bright¡¢contrast¡¢saturation¡¢hue to default :50
*Arguments  : None
*			  
*
*Return     : result:  DIS_NOT_SUPPORT    enhance not support
*                      DIS_SUCCESS        enhance set successed
*********************************************************************************************************/
__s32   display_enhance_off(void)
{
	__s32 ret;
	display_module_init();
	ret =  eLIBs_fioctrl(p_disp, DISP_CMD_ENHANCE_OFF, 0, 0);
	display_module_exit();
	return ret;
}


/*********************************************************************************************************
*                           
*Description: get display contrast
*
*Arguments  : None
*			  
*
*Return     : display contrast in range of 0 to 100
*                  
*********************************************************************************************************/
__s32   display_get_contrast(void)
{
	__s32 ret;
	display_module_init();
	ret =  eLIBs_fioctrl(p_disp, DISP_CMD_GET_CONTRAST, 0, 0);
	display_module_exit();
	return ret;
}


/*********************************************************************************************************
*                           
*Description: set display contrast
*
*Arguments  : contrast value in 0~100 
*			  
*
*Return     : DIS_SUCCESS :set contrast successed
*                   
*********************************************************************************************************/
__s32   display_set_contrast(__u32 value)
{
	__u32	arg[3] ;
	__s32   ret;
	display_module_init();
	arg[0] = value ;
    arg[1] = 0;
    arg[2] = 0;
	ret =  eLIBs_fioctrl(p_disp, DISP_CMD_SET_CONTRAST, 0, (void *)arg);
	display_module_exit();
	return ret;
}


/*********************************************************************************************************
*                           
*Description: get display saturation
*
*Arguments  : None
*			  
*
*Return     : display saturation in range of 0 to 100
*                   
*********************************************************************************************************/
__s32   display_get_saturation(void)
{
	__s32 ret;
	display_module_init();
	ret =  eLIBs_fioctrl(p_disp, DISP_CMD_GET_SATURATION, 0, 0);
	display_module_exit();
	return ret;
}


/*********************************************************************************************************
*                           
*Description: set display saturation
*
*Arguments  : saturation value in 0~100 
*			  
*
*Return     : DIS_SUCCESS: set saturation successed
*                   
*********************************************************************************************************/
__s32   display_set_saturation(__u32 value)
{
	__u32	arg[3] ;
	__s32   ret;
	display_module_init();
	arg[0] = value ;
    arg[1] = 0;
    arg[2] = 0;
	ret =  eLIBs_fioctrl(p_disp, DISP_CMD_SET_SATURATION, 0, (void *)arg);
	display_module_exit();
	return ret;
}


/*********************************************************************************************************
*                           
*Description: get display hue value
*
*Arguments  : None
*			  
*
*Return     : display hue value in range of 0~100
*                   
*********************************************************************************************************/
__s32   display_get_hue(void)
{
	__s32 ret;
	display_module_init();
	ret =  eLIBs_fioctrl(p_disp, DISP_CMD_GET_HUE, 0, 0);
	display_module_exit();
	return ret;
}


/*********************************************************************************************************
*                           
*Description: set display hue value
*
*Arguments  : hue value in 0~100
*			  
*
*Return     : DIS_SUCCESS: set saturation successed
*                   
*********************************************************************************************************/
__s32   display_set_hue(__u32 value)
{
	__u32	arg[3] ;
	 __s32  ret;
	display_module_init();
	arg[0] = value ;
    arg[1] = 0;
    arg[2] = 0;
	ret =  eLIBs_fioctrl(p_disp, DISP_CMD_SET_HUE, 0, (void *)arg);
	display_module_exit();
	return ret;
}


/*********************************************************************************************************
*                           
*Description: get display bright in color domain (not backlight)
*
*Arguments  : None.
*			  
*
*Return     : display bright in range of 0~100 
*                   
*********************************************************************************************************/
__s32   display_get_bright(void)
{
	__s32 ret;
	display_module_init();
	ret =  eLIBs_fioctrl(p_disp, DISP_CMD_GET_BRIGHT, 0, 0);
	display_module_exit();
	return ret;
}

/*********************************************************************************************************
*                           
*Description: set display bright in color domain (not backlight)
*
*Arguments  : bright value in 0~100
*			  
*
*Return     : DIS_SUCCESS: set saturation successed
*                   
*********************************************************************************************************/
__s32   display_set_bright(__u32 value)
{
	__u32	arg[3] ;
	__s32	ret;
	display_module_init();
	arg[0] = value ;
    arg[1] = 0;
    arg[2] = 0;
	ret =  eLIBs_fioctrl(p_disp, DISP_CMD_SET_BRIGHT, 0, (void *)arg);
	display_module_exit();
	return ret;
}




#endif     //  ifndef __DSK_DISPLAY_LCD_C__

/* end of dsk_display_lcd.c */
