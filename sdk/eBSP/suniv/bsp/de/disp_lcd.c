#include "disp_lcd.h"
#include "disp_display.h"
#include "disp_event.h"
#include "disp_de.h"
#include "disp_clk.h"


static __lcd_flow_t         open_flow[2];
static __lcd_flow_t         close_flow[2];
__panel_para_t       gpanel_info[2];
static __lcd_panel_fun_t    lcd_panel_fun[2];
static __hdle gpio_hdl[4];
static __hdle dma_hdl;

__s32 Display_LCD_Dma_Request(void);
__s32  Display_LCD_Dma_Release(void);
extern void LCD_get_panel_funs_0(__lcd_panel_fun_t * fun);
extern void LCD_get_panel_funs_1(__lcd_panel_fun_t * fun);
extern void Lcd_cpuisr_proc(void);

static void panel_tcon_sel(__panel_para_t *panel_info)
{
	if(panel_info->lcd_x > 2048 || panel_info->lcd_y > 2048)	//19 tcon0 support  2048x2048
	{
		DE_WRN("lcd size is too big to be set, don't support!\n");
	}
	else
	{
		panel_info->tcon_index = 0;
	}
}


void LCD_delay(__u32 count)
{
    __u32 i;

    for(i = 0;i < count;i++)
    ;
}

void LCD_get_init_para(__lcd_panel_init_para_t *para)
{
	para->base_lcdc0 = gdisp.init_para.base_lcdc0;
	para->base_lcdc1 = gdisp.init_para.base_lcdc1;
	para->base_pioc = gdisp.init_para.base_pioc;
	para->base_ccmu = gdisp.init_para.base_ccmu;
	para->base_timer = gdisp.init_para.base_timer;
	para->power_on = gdisp.init_para.power_on;
	para->power_off = gdisp.init_para.power_off;
}

void LCD_OPEN_FUNC(__u32 sel, LCD_FUNC func, __u32 delay)
{
    open_flow[sel].func[open_flow[sel].func_num].func = func;
    open_flow[sel].func[open_flow[sel].func_num].delay = delay;
    open_flow[sel].func_num++;
}


void LCD_CLOSE_FUNC(__u32 sel, LCD_FUNC func, __u32 delay)
{
    close_flow[sel].func[close_flow[sel].func_num].func = func;
    close_flow[sel].func[close_flow[sel].func_num].delay = delay;
    close_flow[sel].func_num++;
}

void TCON_open(__u32 sel)
{    
    if(gpanel_info[sel].tcon_index == 0)
    {
        TCON0_open(sel);
        gdisp.screen[sel].lcdc_status |= LCDC_TCON0_USED;
    }
    else
    {
        TCON1_open(sel);
        gdisp.screen[sel].lcdc_status |= LCDC_TCON1_USED;
    }
    
}

void TCON_close(__u32 sel)
{    
    if(gpanel_info[sel].tcon_index == 0)
    {
        TCON0_close(sel);
        gdisp.screen[sel].lcdc_status &= LCDC_TCON0_USED_MASK;
    }
    else
    {
        TCON1_close(sel);
        gdisp.screen[sel].lcdc_status &= LCDC_TCON1_USED_MASK;
    }
}
__s32 LCD_POWER_EN(__u32 sel, __bool b_en)
{
    __lcd_panel_init_para_t para;
    char primary_key[20];
    int  value;
    int  ret;
    
    HLID_ASSERT(sel, 1);             /*only sel=0 is valid*/
    
    strcpy(primary_key,"lcd0_para");
    ret = OSAL_Script_FetchParser_Data(primary_key, "lcd_power_used", &value, 1);
	__log("lcd_power_used=%d ret=%d\n",value,ret);
    if(ret < 0)
    {
        DE_WRN("fetch script data %s.lcd_power_used fail\n", primary_key);
    }
    else
    {
        DE_INF("%s.lcd_power_used=%d\n",primary_key,value);
    }

    if((ret < 0) || (1 != value))
    {
        LCD_get_init_para(&para);
        if(b_en)
        {
            para.power_on(sel);
        }
        else
        {
            para.power_off(sel);		
        }
    }
    else
    {
        __hdle hdl;
        user_gpio_set_t  gpio_info[1];
        
        ret = OSAL_Script_FetchParser_Data(primary_key,"lcd_power", (int *)gpio_info, sizeof(user_gpio_set_t)/sizeof(int));
        if(ret < 0)
        {
            DE_WRN("fetch script data %s.%s fail\n",primary_key, "lcd_power");
            return DIS_FAIL;
        }
        else
        {
            DE_INF("disp_lcd:%s.%s gpio_port=%d,gpio_port_num:%d, mul_sel:%d\n",primary_key, "lcd_power", gpio_info->port, gpio_info->port_num, gpio_info->mul_sel);
        }
		
		if ( (ret < 0) || (gpio_info->port == 0xffff) )		//调用PMU接口控制
		{
					LCD_get_init_para(&para);
	        if(b_en)
	        {
	            para.power_on(sel);
	        }
	        else
	        {
	            para.power_off(sel);		
	        }
		}
		else
		{
	        if(!b_en)
	        {
	            gpio_info->data ^= 1;
	        }
			__log("power %s lcd power pin cfg %d %d %d\n",b_en?"on":"off",gpio_info[0].data,gpio_info[0].port,gpio_info[0].port_num);
	        hdl = OSAL_GPIO_Request(gpio_info, 1);
	        OSAL_GPIO_Release(hdl, 2);
		}
    }

    return 0;
}
__s32 LCD_PWM_EN(__u32 sel, __bool b_en)
{
    __u32 tmp;
    __lcd_panel_init_para_t para;
    
    HLID_ASSERT(sel, 1);                /*only sel=0 is valid*/
    LCD_get_init_para(&para);
    if(b_en)
    {
        tmp = sys_get_wvalue(para.base_timer+0x00);
        tmp |= (1<<4);
        sys_put_wvalue(para.base_timer+0x00,tmp);
    }
    else
    {
        tmp = sys_get_wvalue(para.base_timer+0x00);
        tmp &= (~(1<<4));
        sys_put_wvalue(para.base_timer+0x00,tmp);
    }
    
    return 0;
}

__s32 LCD_BL_EN(__u32 sel, __bool b_en)
{
    user_gpio_set_t  gpio_info[1];
    __hdle hdl;
    int  value;
    int  ret;
    char primary_key[20];

    HLID_ASSERT(sel, 1);             /*only sel=0 is valid*/
    strcpy(primary_key,"lcd0_para");
    ret = OSAL_Script_FetchParser_Data(primary_key, "lcd_bl_en_used", &value, 1);
    if(ret < 0)
    {
        DE_WRN("fetch script data %s.lcd_bl_en_used fail\n", primary_key);
        return -1;
    }
    else
    {
        DE_INF("%s.lcd_bl_en_used=%d\n",primary_key,value);
    }

    if(value == 1)
    {
        ret = OSAL_Script_FetchParser_Data(primary_key,"lcd_bl_en", (int *)gpio_info, sizeof(user_gpio_set_t)/sizeof(int));
        if(ret < 0)
        {
            DE_WRN("fetch script data %s.lcd_bl_en fail\n", primary_key);
            return -1;
        }
        else
        {
            DE_INF("%s.lcd_bl_en gpio_port=%d,gpio_port_num:%d, data:%d\n",primary_key, gpio_info->port, gpio_info->port_num, gpio_info->data);
        }

        if(!b_en)
        {
            gpio_info->data = (gpio_info->data==0)?1:0;
        }

        hdl = OSAL_GPIO_Request(gpio_info, 1);
        OSAL_GPIO_Release(hdl, 2);
    }

    return 0;
}

__s32 Disp_pwm_cfg(__u32 sel)
{
    __u32 tmp;
    __u32 pwm_freq = gpanel_info[sel].lcd_pwm_freq;
    __u32 PWM_SOUCE_FREQ = 24000;	/*	The source clock of pwm is 24M osc , the unit here is K*/

	__u32 entire_cycles;
	__u32 active_cycles;
    user_gpio_set_t  gpio_info[1];
    __hdle hdl;
    int  value,ret;
    char primary_key[20];
    
    HLID_ASSERT(sel, 1);             /*only sel=0 is valid*/


	entire_cycles = PWM_SOUCE_FREQ/pwm_freq;
	active_cycles = entire_cycles/2;
	
	//eLIBs_printf("pwm_freq = %d\n",pwm_freq);

	//eLIBs_printf("entire_cycles = %d\n",entire_cycles);
	//eLIBs_printf("active_cycles = %d\n",active_cycles);
	
	

    tmp = sys_get_wvalue(gdisp.init_para.base_timer + 0x00);
    tmp &= 0xfffffff0;      //clear default pwm_pre_scale 
    //bit6:gatting the special clock for pwm0
    //bit5:pwm channel0  active state is high level
    tmp |= ((1<<6) | (1<<5) | 0xf);
    sys_put_wvalue(gdisp.init_para.base_timer+0x00,tmp);
	tmp = (entire_cycles<<16) | (active_cycles<<0);
    sys_put_wvalue(gdisp.init_para.base_timer+0x04,tmp);

    tmp = sys_get_wvalue(gdisp.init_para.base_timer + 0x00);
    tmp &= ~(1<<4);
    sys_put_wvalue(gdisp.init_para.base_timer+0x00,tmp);

    strcpy(primary_key,"lcd0_para");
    ret = OSAL_Script_FetchParser_Data(primary_key, "lcd_pwm_used", &value, 1);
    if(ret < 0)
    {
        DE_WRN("fetch script data %s.lcd_pwm_used fail\n", primary_key);
    }
    else
    {
        DE_INF("%s.lcd_pwm_used=%d\n",primary_key,value);
    }

    if(value == 1)
    {
        ret = OSAL_Script_FetchParser_Data(primary_key,"lcd_pwm", (int *)gpio_info, sizeof(user_gpio_set_t)/sizeof(int));
        if(ret < 0)
        {
            DE_WRN("fetch script data %s.lcd_pwm fail\n", primary_key);
            return -1;
        }
        else
        {
            DE_INF("%s.lcd_pwm gpio_port=%d,gpio_port_num:%d, data:%d\n",primary_key, gpio_info->port, gpio_info->port_num, gpio_info->data);
        }

        hdl = OSAL_GPIO_Request(gpio_info, 1);
        OSAL_GPIO_Release(hdl, 2);
    }
       
    return DIS_SUCCESS;
}

//lcd pin:
//pD0~pD27; 2:lcd0
//pwm pin
//pB2: 2:pwm0
//pI3:  2:pwm1
__s32 Disp_lcdc_pin_cfg(__u32 sel, __disp_output_type_t out_type, __u32 bon)
{   
    int  i,ret;
    char primary_key[20];
    __hdle lcd_pin_hdl;
    user_gpio_set_t  gpio_info[1];
    char sub_name[28][20] = {"lcdd0", "lcdd1", "lcdd2", "lcdd3", "lcdd4", "lcdd5", "lcdd6", "lcdd7", "lcdd8", "lcdd9", "lcdd10", "lcdd11", 
                             "lcdd12", "lcdd13", "lcdd14", "lcdd15", "lcdd16", "lcdd17", "lcdd18", "lcdd19", "lcdd20", "lcdd21", "lcdd22",
                             "lcdd23", "lcdclk", "lcdde", "lcdhsync", "lcdvsync"};
    
    HLID_ASSERT(sel, 1);             /*only sel=0 is valid*/

    strcpy(primary_key,"lcd0_para");
    if((out_type == DISP_OUTPUT_TYPE_LCD)
		|| (out_type == DISP_OUTPUT_TYPE_HDMI))
    {
        for(i=0; i<28; i++)
        {
            eLIBs_memset(gpio_info, 0, sizeof(user_gpio_set_t));
            ret = OSAL_Script_FetchParser_Data(primary_key,sub_name[i], (int *)gpio_info, sizeof(user_gpio_set_t)/sizeof(int));
            if(ret < 0)
            {
                DE_WRN("fetch script data %s.%s fail\n",primary_key, sub_name[i]);
                continue;
            }
            else
            {
                DE_INF("%s.%s gpio_port=%d,gpio_port_num:%d, mul_sel:%d\n",primary_key, sub_name[i], gpio_info->port, gpio_info->port_num, gpio_info->mul_sel);
            }
            if(!bon)
            {
                gpio_info->mul_sel = 0;
            }
            lcd_pin_hdl = OSAL_GPIO_Request(gpio_info, 1);
            OSAL_GPIO_Release(lcd_pin_hdl, 2);
        }
    }
    
    return DIS_SUCCESS;
}

__s32 LCD_GPIO_request(__u32 sel, __u32 io_index)
{
    user_gpio_set_t  gpio_info[1];
    int  ret;
    char primary_key[20],gpio_name[20];
    char tmp[2];
    tmp[1] = 0x00;
    
    HLID_ASSERT(sel, 1);             /*only sel=0 is valid*/
    tmp[0] = (char)io_index + 0x30;
    strcpy(primary_key,"lcd0_para");
    strcpy(gpio_name,"lcd_gpio_");
    strcat(gpio_name,tmp);
   /*
    eLIBs_printf(primary_key, "lcd%d_para", sel);
    eLIBs_printf(gpio_name, "lcd_gpio_%d", io_index);
   */
    ret = OSAL_Script_FetchParser_Data(primary_key,gpio_name, (int *)gpio_info, sizeof(user_gpio_set_t)/sizeof(int));
    if(ret < 0)
    {
        DE_WRN("fetch script data %s.%s fail\n",primary_key, gpio_name);
        return -1;
    }
    else
    {
        DE_INF("%s.%s gpio_port=%d,gpio_port_num:%d, data:%d\n",primary_key, gpio_name,gpio_info->port, gpio_info->port_num, gpio_info->data);
    }

    gpio_info->mul_sel = 0;
    gpio_hdl[io_index] = OSAL_GPIO_Request(gpio_info, 1);
    
    return 0;
}

__s32 LCD_GPIO_release(__u32 sel,__u32 io_index)
{
    user_gpio_set_t  gpio_info[1];
    int  ret;
    char primary_key[20],gpio_name[20];
    char tmp[2];
    tmp[1] = 0x00;
    
    HLID_ASSERT(sel, 1);             /*only sel=0 is valid*/
    tmp[0] = (char)io_index + 0x30;
    strcpy(primary_key,"lcd0_para");
    strcpy(gpio_name,"lcd_gpio_");
    strcat(gpio_name,tmp);
    ret = OSAL_Script_FetchParser_Data(primary_key,gpio_name, (int *)gpio_info, sizeof(user_gpio_set_t)/sizeof(int));
    if(ret < 0)
    {
        DE_WRN("fetch script data %s.%s fail\n",primary_key, gpio_name);
        return -1;
    }
    else
    {
        DE_INF("%s.%s gpio_port=%d,gpio_port_num:%d, data:%d\n",primary_key, gpio_name,gpio_info->port, gpio_info->port_num, gpio_info->data);
    }

    OSAL_GPIO_Release(gpio_hdl[io_index], 2);
    
    return 0;
}

__s32 LCD_GPIO_set_attr(__u32 sel,__u32 io_index, __bool b_output)
{
    char gpio_name[20];
    char tmp[2];
    tmp[1] = 0x00;
    
    HLID_ASSERT(sel, 1);             /*only sel=0 is valid*/
    tmp[0] = (char)io_index + 0x30;
    strcpy(gpio_name,"lcd_gpio_");
    strcat(gpio_name,tmp);
    return  OSAL_GPIO_DevSetONEPIN_IO_STATUS(gpio_hdl[io_index], b_output, gpio_name);
}

__s32 LCD_GPIO_read(__u32 sel,__u32 io_index)
{
    char gpio_name[20];
    char tmp[2];
    tmp[1] = 0x00;
    
    HLID_ASSERT(sel, 1);             /*only sel=0 is valid*/
    tmp[0] = (char)io_index + 0x30;
    strcpy(gpio_name,"lcd_gpio_");
    strcat(gpio_name,tmp);
    return OSAL_GPIO_DevREAD_ONEPIN_DATA(gpio_hdl[io_index], gpio_name);
}

__s32 LCD_GPIO_write(__u32 sel,__u32 io_index, __u32 data)
{
    char gpio_name[20];
    char tmp[2];
    tmp[1] = 0x00;
    
    HLID_ASSERT(sel, 1);             /*only sel=0 is valid*/
    tmp[0] = (char)io_index + 0x30;
    strcpy(gpio_name,"lcd_gpio_");
    strcat(gpio_name,tmp);
    return OSAL_GPIO_DevWRITE_ONEPIN_DATA(gpio_hdl[io_index], data, gpio_name);
}

void LCD_CPU_register_irq(__u32 sel, void (*Lcd_cpuisr_proc) (void))
{
    gdisp.screen[sel].LCD_CPUIF_ISR = Lcd_cpuisr_proc;
}

void LCD_cpu_register_irq(__u32 sel, void (*Lcd_cpuisr_proc) (void))
{
	gdisp.screen[sel].LCD_CPUIF_ISR = Lcd_cpuisr_proc;

	return;
}

#ifdef __MELIS_OSAL__
__s32 Disp_lcdc_event_proc(void *parg)
#endif
#ifdef __LINUX_OSAL__
__s32 Disp_lcdc_event_proc(int irq, void *parg)
#endif
{
    __u8  lcdc_flags;
    __u32 sel = (__u32)parg;

    lcdc_flags=LCDC_query_int(sel);   
	
    if(lcdc_flags & VBI_LCD)
    {
        LCDC_clear_int(sel,VBI_LCD);
        LCD_vbi_event_proc(sel);
    }
    if(lcdc_flags & VBI_HD)
    {
        LCDC_clear_int(sel,VBI_HD);
        LCD_vbi_event_proc(sel);
    }
    if(lcdc_flags & LINE_TRG_LCD)
    {
        LCDC_clear_int(sel,LINE_TRG_LCD);
        LCD_line_event_proc(sel);
    }
    if(lcdc_flags & LINE_TRG_HD)
    {
        LCDC_clear_int(sel,LINE_TRG_HD);
        LCD_line_event_proc(sel); 
    }

    return OSAL_IRQ_RETURN;
}


__s32 Disp_lcdc_init(__u32 sel)
{
    lcdc_clk_init(sel);
    lcdc_clk_on(sel);	//??need to be open
    LCDC_init(sel);
    lcdc_clk_off(sel);
    
    if(sel == 0)
    {
        LCD_get_panel_funs_0(&lcd_panel_fun[sel]);
        OSAL_RegISR(INTC_IRQNO_LCDC0,0,Disp_lcdc_event_proc,(void*)sel,0,0);
#ifdef __MELIS_OSAL__
        OSAL_InterruptEnable(INTC_IRQNO_LCDC0);
#endif
    }
//    else
//    {
//        LCD_get_panel_funs_1(&lcd_panel_fun[sel]);
//        OSAL_RegISR(INTC_IRQNO_LCDC1,0,Disp_lcdc_event_proc,(void*)sel,0,0);
//#ifdef __MELIS_OSAL__
//        OSAL_InterruptEnable(INTC_IRQNO_LCDC1);
//#endif
//    }
    lcd_panel_fun[sel].cfg_panel_info(&gpanel_info[sel]);
    panel_tcon_sel(&gpanel_info[sel]);
    Disp_pwm_cfg(sel);
    dma_hdl = NULL;
    
    return DIS_SUCCESS;
}


__s32 DISP_switch2lcd_panel_funs_0(__u8 sel)
{
	LCD_get_panel_funs_0(&lcd_panel_fun[sel]);

    lcd_panel_fun[sel].cfg_panel_info(&gpanel_info[sel]);
    panel_tcon_sel(&gpanel_info[sel]);
    Disp_pwm_cfg(sel);	

}

__s32 DISP_switch2hdmi_panel_funs_1(__u8 sel)
{
	LCD_get_panel_funs_1(&lcd_panel_fun[sel]);

    lcd_panel_fun[sel].cfg_panel_info(&gpanel_info[sel]);
    panel_tcon_sel(&gpanel_info[sel]);
    Disp_pwm_cfg(sel);	

}


__s32 Disp_lcdc_exit(__u32 sel)
{	
    if(sel == 0)
    {
        OSAL_InterruptDisable(INTC_IRQNO_LCDC0);
        OSAL_UnRegISR(INTC_IRQNO_LCDC0,Disp_lcdc_event_proc,(void*)sel);
    }
    else if(sel == 1)
    {
        OSAL_InterruptDisable(INTC_IRQNO_LCDC1);
        OSAL_UnRegISR(INTC_IRQNO_LCDC1,Disp_lcdc_event_proc,(void*)sel);
    }

    LCDC_exit(sel);

    lcdc_clk_exit(sel);
		Display_LCD_Dma_Release();
    return DIS_SUCCESS;
}

static __u32 tv_mode_to_width(__disp_tv_mode_t mode)
{
    __u32 width = 0;

    switch(mode)
    {
        case DISP_TV_MOD_480I:
        case DISP_TV_MOD_576I:
        case DISP_TV_MOD_480P:
        case DISP_TV_MOD_576P:
        case DISP_TV_MOD_PAL:
        case DISP_TV_MOD_NTSC:
        case DISP_TV_MOD_PAL_SVIDEO:
        case DISP_TV_MOD_NTSC_SVIDEO:
        case DISP_TV_MOD_PAL_CVBS_SVIDEO:
        case DISP_TV_MOD_NTSC_CVBS_SVIDEO:
        case DISP_TV_MOD_PAL_M:
        case DISP_TV_MOD_PAL_M_SVIDEO:
        case DISP_TV_MOD_PAL_M_CVBS_SVIDEO:
        case DISP_TV_MOD_PAL_NC:
        case DISP_TV_MOD_PAL_NC_SVIDEO:
        case DISP_TV_MOD_PAL_NC_CVBS_SVIDEO:
            width = 720;
            break;
        case DISP_TV_MOD_720P_50HZ:
        case DISP_TV_MOD_720P_60HZ:
            width = 1280;
            break;
        case DISP_TV_MOD_1080I_50HZ:
        case DISP_TV_MOD_1080I_60HZ:
        case DISP_TV_MOD_1080P_24HZ:
        case DISP_TV_MOD_1080P_50HZ:
        case DISP_TV_MOD_1080P_60HZ:
            width = 1920;
            break;
        default:
            width = 0;
            break;
    }

    return width;
}


static __u32 tv_mode_to_height(__disp_tv_mode_t mode)
{
    __u32 height = 0;

    switch(mode)
    {
        case DISP_TV_MOD_480I:
        case DISP_TV_MOD_480P:
        case DISP_TV_MOD_NTSC:
        case DISP_TV_MOD_NTSC_SVIDEO:
        case DISP_TV_MOD_NTSC_CVBS_SVIDEO:
        case DISP_TV_MOD_PAL_M:
        case DISP_TV_MOD_PAL_M_SVIDEO:
        case DISP_TV_MOD_PAL_M_CVBS_SVIDEO:
            height = 480;
            break;
        case DISP_TV_MOD_576I:
        case DISP_TV_MOD_576P:
        case DISP_TV_MOD_PAL:
        case DISP_TV_MOD_PAL_SVIDEO:
        case DISP_TV_MOD_PAL_CVBS_SVIDEO:
        case DISP_TV_MOD_PAL_NC:
        case DISP_TV_MOD_PAL_NC_SVIDEO:
        case DISP_TV_MOD_PAL_NC_CVBS_SVIDEO:
            height = 576;
            break;
        case DISP_TV_MOD_720P_50HZ:
        case DISP_TV_MOD_720P_60HZ:
            height = 720;
            break;
        case DISP_TV_MOD_1080I_50HZ:
        case DISP_TV_MOD_1080I_60HZ:
        case DISP_TV_MOD_1080P_24HZ:
        case DISP_TV_MOD_1080P_50HZ:
        case DISP_TV_MOD_1080P_60HZ:
            height = 1080;
            break;
        default:
            height = 0;
            break;
    }

    return height;
}

static __u32 vga_mode_to_width(__disp_vga_mode_t mode)
{
    __u32 width = 0;

    switch(mode)
    {
    	case DISP_VGA_H1680_V1050:
    		width = 1680;
            break;
    	case DISP_VGA_H1440_V900:
    		width = 1440;
            break;
    	case DISP_VGA_H1360_V768:
    		width = 1360;
            break;
    	case DISP_VGA_H1280_V1024:
    		width = 1280;
            break;
    	case DISP_VGA_H1024_V768:
    		width = 1024;
            break;
    	case DISP_VGA_H800_V600:
    		width = 800;
            break;
    	case DISP_VGA_H640_V480:
    		width = 640;
            break;
    	case DISP_VGA_H1440_V900_RB:
    		width = 1440;
            break;
    	case DISP_VGA_H1680_V1050_RB:
    		width = 1680;
            break;
    	case DISP_VGA_H1920_V1080_RB:
    	case DISP_VGA_H1920_V1080:
    		width = 1920;
            break;
    	default:
    		width = 0;
            break;
    }

    return width;
}


static __u32 vga_mode_to_height(__disp_vga_mode_t mode)
{
    __u32 height = 0;

    switch(mode)
    {
    case DISP_VGA_H1680_V1050:
        height = 1050;
        break;
    case DISP_VGA_H1440_V900:
        height = 900;
        break;
    case DISP_VGA_H1360_V768:
        height = 768;
        break;
    case DISP_VGA_H1280_V1024:
        height = 1024;
        break;
    case DISP_VGA_H1024_V768:
        height = 768;
        break;
    case DISP_VGA_H800_V600:
        height = 600;
        break;
    case DISP_VGA_H640_V480:
        height = 480;
        break;
    case DISP_VGA_H1440_V900_RB:
        height = 1440;
        break;
    case DISP_VGA_H1680_V1050_RB:
        height = 1050;
        break;
    case DISP_VGA_H1920_V1080_RB:
    case DISP_VGA_H1920_V1080:
        height = 1080;
        break;
    default:
        height = 0;
        break;
    }

    return height;
}

__u32 Disp_get_screen_scan_mode(__u32 sel,	__disp_output_scan_mode_t *ret)
{
	__disp_screen_t *screen;
	
	screen = &(gdisp.screen[sel]);
		
	if(screen->output_type == DISP_OUTPUT_TYPE_TV)
	{
		switch(screen->tv_mode)
		{
			case DISP_TV_MOD_480I:
			case DISP_TV_MOD_NTSC:
			case DISP_TV_MOD_NTSC_SVIDEO:
			case DISP_TV_MOD_NTSC_CVBS_SVIDEO:
			case DISP_TV_MOD_PAL_M:
			case DISP_TV_MOD_PAL_M_SVIDEO:
			case DISP_TV_MOD_PAL_M_CVBS_SVIDEO:
			case DISP_TV_MOD_576I:
			case DISP_TV_MOD_PAL:
			case DISP_TV_MOD_PAL_SVIDEO:
			case DISP_TV_MOD_PAL_CVBS_SVIDEO:
			case DISP_TV_MOD_PAL_NC:
			case DISP_TV_MOD_PAL_NC_SVIDEO:
			case DISP_TV_MOD_PAL_NC_CVBS_SVIDEO:
			case DISP_TV_MOD_1080I_50HZ:	
			case DISP_TV_MOD_1080I_60HZ:
			*ret = DISP_OUTPUT_SCAN_MODE_INTERLACED;
			break;

			default:
			*ret = DISP_OUTPUT_SCAN_MODE_PROGRESSIVE;
			break;
		}
	}
	else if(screen->output_type == DISP_OUTPUT_TYPE_HDMI)
	{
		switch(screen->hdmi_mode)
		{
			case DISP_TV_MOD_480I:
			case DISP_TV_MOD_576I:
			case DISP_TV_MOD_1080I_50HZ:	
			case DISP_TV_MOD_1080I_60HZ:
			*ret = DISP_OUTPUT_SCAN_MODE_INTERLACED;
			break;

			default:
			*ret = DISP_OUTPUT_SCAN_MODE_PROGRESSIVE;
			break;
		}
	}
	else if(screen->output_type == DISP_OUTPUT_TYPE_LCD)
	{
			if(gpanel_info[sel].interlace_en)
				*ret = DISP_OUTPUT_SCAN_MODE_INTERLACED;
			else
				*ret = DISP_OUTPUT_SCAN_MODE_PROGRESSIVE;
	}
	else	//vga/ other progress hdmi and tv devices
	{
			*ret = DISP_OUTPUT_SCAN_MODE_PROGRESSIVE;
	}
	//__log("gpanel_info[%d].interlace_en=%d ret=%d\n",sel,gpanel_info[sel].interlace_en,*ret);
	return DIS_SUCCESS;
}

__s32 BSP_disp_get_screen_width(__u32 sel)
{    
	__u32 width = 0;
	
    if(gdisp.screen[sel].output_type == DISP_OUTPUT_TYPE_HDMI)
    {
    	width = tv_mode_to_width(gdisp.screen[sel].hdmi_mode);
    }
    else if(gdisp.screen[sel].output_type == DISP_OUTPUT_TYPE_TV)
    {
    	width = tv_mode_to_width(gdisp.screen[sel].tv_mode);
    }
    else if(gdisp.screen[sel].output_type == DISP_OUTPUT_TYPE_VGA)
    {
    	width = vga_mode_to_width(gdisp.screen[sel].vga_mode);
    }
    else
    {
    	width = gpanel_info[sel].lcd_x;
    }

    return width;
}
 
__s32 BSP_disp_get_screen_height(__u32 sel)
{    
	__u32 height = 0;
	
    if(gdisp.screen[sel].output_type == DISP_OUTPUT_TYPE_HDMI)
    {
    	height = tv_mode_to_height(gdisp.screen[sel].hdmi_mode);
    }
    else if(gdisp.screen[sel].output_type == DISP_OUTPUT_TYPE_TV)
    {
    	height = tv_mode_to_height(gdisp.screen[sel].tv_mode);
    }
    else if(gdisp.screen[sel].output_type == DISP_OUTPUT_TYPE_VGA)
    {
    	height = vga_mode_to_height(gdisp.screen[sel].vga_mode);
    }
    else
    {
    	height = gpanel_info[sel].lcd_y;
		if(gpanel_info[sel].interlace_en)
			height *= 2 ;
    }

    return height;
}

__s32 BSP_disp_get_output_type(__u32 sel)
{
	if(gdisp.screen[sel].status & TV_ON)
	{
	    return (__s32)DISP_OUTPUT_TYPE_TV;
	}

	if(gdisp.screen[sel].status & LCD_ON)
	{
		return (__s32)DISP_OUTPUT_TYPE_LCD;
	}

	if(gdisp.screen[sel].status & HDMI_ON)
	{
		return (__s32)DISP_OUTPUT_TYPE_HDMI;
	}

	if(gdisp.screen[sel].status & VGA_ON)
	{
		return (__s32)DISP_OUTPUT_TYPE_VGA;
	}

	return (__s32)DISP_OUTPUT_TYPE_NONE;
}

__s32 BSP_disp_lcd_open_before(__u32 sel)
{    
	disp_clk_cfg(sel, DISP_OUTPUT_TYPE_LCD, DIS_NULL);
    lcdc_clk_on(sel);
    image_clk_on(sel);
	Image_open(sel);//set image normal channel start bit , because every de_clk_off( )will reset this bit
    Disp_lcdc_pin_cfg(sel, DISP_OUTPUT_TYPE_LCD, 1);


    if(gpanel_info[sel].tcon_index == 0)
    {
        TCON0_cfg(sel,(__ebios_panel_para_t*)&gpanel_info[sel]);
    }
    else
    {
        TCON1_cfg_ex(sel,(__ebios_panel_para_t*)&gpanel_info[sel]);
    }

    BSP_disp_set_yuv_output(sel, FALSE);
    BSP_disp_enhance_enable(sel, FALSE);
	disp_de_flicker_enable(sel, FALSE);
	
    open_flow[sel].func_num = 0;
    lcd_panel_fun[sel].cfg_open_flow(sel);

    return DIS_SUCCESS;
}

__s32 BSP_disp_lcd_open_after(__u32 sel)
{	    
    //esMEM_Switch__msgWorkMode(__msg_WORK_MODE_LCD);
    gdisp.screen[sel].status |= LCD_ON;
    gdisp.screen[sel].output_type = DISP_OUTPUT_TYPE_LCD;

    return DIS_SUCCESS;
}


__s32 BSP_disp_hdmi_open_before(__u32 sel , __u8 mode)
{    
	__msg("==================sel=%d \n",sel);
	disp_clk_cfg(sel, DISP_OUTPUT_TYPE_HDMI, mode);
    lcdc_clk_on(sel);
    image_clk_on(sel);
	Image_open(sel);//set image normal channel start bit , because every de_clk_off( )will reset this bit
    Disp_lcdc_pin_cfg(sel, DISP_OUTPUT_TYPE_LCD, 1);


    if(gpanel_info[sel].tcon_index == 0)
    {
        TCON0_cfg(sel,(__ebios_panel_para_t*)&gpanel_info[sel]);
    }
    else
    {
        TCON1_cfg_ex(sel,(__ebios_panel_para_t*)&gpanel_info[sel]);
    }

    BSP_disp_set_yuv_output(sel, FALSE);
    BSP_disp_enhance_enable(sel, FALSE);
	disp_de_flicker_enable(sel, FALSE);
	
    open_flow[sel].func_num = 0;
    lcd_panel_fun[sel].cfg_open_flow(sel);

    return DIS_SUCCESS;
}



__lcd_flow_t * BSP_disp_lcd_get_open_flow(__u32 sel)
{    
    return (&open_flow[sel]);
}

__s32 BSP_disp_lcd_close_befor(__u32 sel)
{    
	close_flow[sel].func_num = 0;
	lcd_panel_fun[sel].cfg_close_flow(sel);

	Disp_lcdc_pin_cfg(sel, DISP_OUTPUT_TYPE_LCD, 0);

	return DIS_SUCCESS;
}


__s32 BSP_disp_hdmi_close_befor(__u32 sel)
{    
	close_flow[sel].func_num = 0;
	lcd_panel_fun[sel].cfg_close_flow(sel);

	Disp_lcdc_pin_cfg(sel, DISP_OUTPUT_TYPE_HDMI, 0);

	return DIS_SUCCESS;
}


__s32 BSP_disp_lcd_close_after(__u32 sel)
{    
	image_clk_off(sel);
	lcdc_clk_off(sel);

	gdisp.screen[sel].status &= LCD_OFF;
	gdisp.screen[sel].output_type = DISP_OUTPUT_TYPE_NONE;
	gdisp.screen[sel].pll_use_status &= VIDEO_PLL_USED_MASK;
	return DIS_SUCCESS;
}

__lcd_flow_t * BSP_disp_lcd_get_close_flow(__u32 sel)
{    
    return (&close_flow[sel]);
}

__s32 BSP_disp_lcd_xy_switch(__u32 sel, __s32 mode)
{       
    if(gdisp.screen[sel].LCD_CPUIF_XY_Swap != NULL)
    {
       LCD_CPU_AUTO_FLUSH(sel,0);
       LCD_XY_SWAP(sel);
       (*gdisp.screen[sel].LCD_CPUIF_XY_Swap)(mode);
       LCD_CPU_AUTO_FLUSH(sel,1);
    }      	 
    
    return DIS_SUCCESS;
}
 //setting:  0,       1,      2,....  14,   15
//pol==0:  1,       2,      3,....  15,   0
//pol==1:  0,     15,    14, ...    2,   1
__s32 BSP_disp_lcd_set_bright(__u32 sel, __disp_lcd_bright_t  bright)
{	    
    //if(gdisp.screen[sel].status & LCD_ON) //PWM????????
    {
        __u32 value = 0;
        __u32    tmp;
  			//__u32 j;
	__u32 entire_cycles = 0;
	__u32 active_cycles = 0;
    entire_cycles = sys_get_wvalue(gdisp.init_para.base_timer+0x04);
    entire_cycles = entire_cycles >> 16;
        if(gpanel_info[sel].lcd_pwm_pol == 0)
        {
            if(bright == DISP_LCD_BRIGHT_LEVEL15)
            {
                value = 0;
            }
            else
            {
                value = (15 - bright)*(entire_cycles/15);
            }
        }
        else
        {
            if(bright == DISP_LCD_BRIGHT_LEVEL0)
            {
                value = 0;
            }
            else
            {
                value = bright*(entire_cycles/15);

            }
        }
        
    	tmp = sys_get_wvalue(gdisp.init_para.base_timer+0x04);
		 // for(j=0; j<1000000; j++)
		//  {
		//	}
        sys_put_wvalue(gdisp.init_para.base_timer+0x04,(tmp & 0xffff0000) | value);
		//	for(j=0; j<1000000; j++)
		//	{
		//	}
    }

    return DIS_SUCCESS;
}

__s32 BSP_disp_lcd_get_bright(__u32 sel)
{
    __s32	bright = 0;
    __u32   value  = 0;
	__u32 entire_cycles = 0;
	__u32 active_cycles = 0;
    entire_cycles = sys_get_wvalue(gdisp.init_para.base_timer+0x04);
    entire_cycles = entire_cycles >> 16;
    
    active_cycles = sys_get_wvalue(gdisp.init_para.base_timer+0x04);
    active_cycles = active_cycles & 0x0000ffff;
#if 0
	eLIBs_printf("entire_cycles = %x\n",entire_cycles);
	eLIBs_printf("entire_cycles = %x\n",entire_cycles);
	eLIBs_printf("active_cycles = %x\n",active_cycles);
	eLIBs_printf("active_cycles = %x\n",active_cycles);
#endif
	value = active_cycles*15/entire_cycles;
#if 0 
	eLIBs_printf("get value = %x\n",value);
	eLIBs_printf("get value = %x\n",value);
#endif

    if(gpanel_info[sel].lcd_pwm_pol == 0)
    {
        if(value == 0)
        {
            bright = DISP_LCD_BRIGHT_LEVEL15;
        }
        else
        {
            bright = 15 - value;
        }
    }
    else
    {
        if(value == 0)
        {
            bright = DISP_LCD_BRIGHT_LEVEL0;
        }
        else
        {
            bright = value;
        }
    }

    return bright;	
}

__s32 BSP_disp_set_panel_frame(__u32 sel,__panel_para_t *info)
{
	__u32 div;
	div = (TCON0_get_dclk_div(sel) & 0xff);
	OSAL_CCMU_SetSrcFreq(CSP_CCM_SYS_CLK_VIDEO_PLL_1X,div * info->lcd_dclk_freq);
	TCON0_set_ht_vt(sel,info->lcd_ht,info->lcd_vt);
    return 0;
}

__s32 BSP_disp_set_gamma_table(__u32 sel, __u32 *gamtbl_addr,__u32 gamtbl_size)
{    
    if((gamtbl_addr == NULL) || (gamtbl_size>1024))
    {
        DE_WRN("para invalid in BSP_disp_set_gamma_table\n");
        return DIS_FAIL;
    }
    
    TCON1_set_gamma_table(sel,(__u32)(gamtbl_addr),gamtbl_size);

    return DIS_SUCCESS;
}

__s32 BSP_disp_gamma_correction_enable(__u32 sel)
{    
	TCON1_set_gamma_Enable(sel,TRUE);
	
	return DIS_SUCCESS;
}

__s32 BSP_disp_gamma_correction_disable(__u32 sel)
{    
	TCON1_set_gamma_Enable(sel,FALSE);
	
	return DIS_SUCCESS;
}

__s32 BSP_disp_lcd_set_src(__u32 sel, __disp_lcdc_src_t src)
{
    switch (src)
    {
        case DISP_LCDC_SRC_DE_CH1:
            TCON0_select_src(sel, SRC_DE_CH1);
            break;

        case DISP_LCDC_SRC_DE_CH2:
            TCON0_select_src(sel, SRC_DE_CH2);
            break;

        case DISP_LCDC_SRC_DMA:
            TCON0_select_src(sel, SRC_DMA);
            break;

        case DISP_LCDC_SRC_WHITE:
            TCON0_select_src(sel, SRC_WHITE);
            break;
            
        case DISP_LCDC_SRC_BLACK:
            TCON0_select_src(sel, SRC_BLACK);
            break;

        default:
            DE_WRN("not supported lcdc src:%d in BSP_disp_tv_set_src\n", src);
            return DIS_NOT_SUPPORT;
    }
    return DIS_SUCCESS;
}

__s32 BSP_disp_lcd_set_mode(__u32 sel)
{
    gdisp.screen[sel].output_type = DISP_OUTPUT_TYPE_LCD;
    return DIS_SUCCESS;
}
//*********lcd dma
__s32 BSP_disp_lcd_dma_start(__u32 sel,__u32  addr, __u32 size)   //size:in byte
{
		CSP_dma_config_t dma_param;

		__u32 addr_tmp;
		
    if(gdisp.screen[sel].LCD_CPUIF_ISR)
    {
    	(*gdisp.screen[sel].LCD_CPUIF_ISR)();
    }	
		  
   	//addr = DE_VA2PA(addr);	
   		addr_tmp = OSAL_VAtoPA((void*)addr);
   		
		dma_param.src_drq_type = 1;
		dma_param.src_addr_type = 0;
		dma_param.src_burst_length = 1;
		dma_param.src_data_width   =2;
		dma_param.dst_drq_type     =2; //源地址存储类型，如__msg, SPI,NAND等，根据选择NDMA或者DDMA, 选择 __ndma_drq_type_t或者 __ddma_dst_type_t
		dma_param.dst_addr_type    =0; //原地址类型 NDMA下 0:递增模式  1:保持不变  DDMA下 0:递增模式  1:保持不变  2:H模式  3:V模式
		dma_param.dst_burst_length =1; //发起一次burst宽度 填0对应于1，填1对应于4,
		dma_param.dst_data_width   =2; //数据传输宽度，0:一次传输8bit，1:一次传输16bit，2:一次传输32bit，3:保留
		dma_param.wait_state       =0; //等待时钟个数 选择范围从0-7，只对NDMA有效
		dma_param.continuous_mode  =0;
		
		esDMA_Setting(dma_hdl,&dma_param);
		esDMA_Start(dma_hdl, addr_tmp, 0, size);
		
		return DIS_SUCCESS;
}

__s32 BSP_disp_lcd_query_dma_status(__u32 sel)
{
    __s32 ret = 0;

    ret = esDMA_QueryStat(dma_hdl);

    if(ret == 0)
    {
        return 1;//finish
    }
    else
    {
        return 0;
    }
}

__s32 Display_LCD_Dma_Request(void)
{
	  dma_hdl = esDMA_Request("lcd",1);
    if(dma_hdl == NULL)
    {   
        __wrn("request lcd dma fail!\n");
        return DIS_FAIL;
    }
    return DIS_SUCCESS;
}

__s32  Display_LCD_Dma_Release(void)
{
			if(dma_hdl != NULL)
			{
					esDMA_Release(dma_hdl);
					dma_hdl = NULL;
			}
			return DIS_SUCCESS;
}


__s32 BSP_disp_lcd_dma_set_src(__u32 sel, __u32 in_src)
{     
    if(in_src == 1)					// 1为DMA
    {
        //BSP_disp_lcd_set_src(sel, DISP_LCDC_SRC_DMA);
        //gdisp.screen[sel].tcon_src[0]= 2;
				TCON0_select_src(sel,2);
        LCD_CPU_AUTO_FLUSH(sel,0);
        LCD_CPU_DMA_FLUSH(sel,1);
 //     LCD_CPU_MODE(4);
 //     LCDC_DisableINT(0,LCD_VBIE);
  			LCDC_enable_int(sel, VBI_LCD_EN);
  			Display_LCD_Dma_Request();
    }
    else
    {
        //BSP_disp_lcd_set_src(sel, DISP_LCDC_SRC_DE_CH1);
        //gdisp.screen[sel].tcon_src[0]= 0;
				TCON0_select_src(sel,0);
        LCD_CPU_DMA_FLUSH(sel,0);  
        LCD_CPU_AUTO_FLUSH(sel,1);
//      LCD_CPU_MODE(0);
//      LCDC_EnableINT(0, LCD_VBIE, 0);
   			LCDC_enable_int(sel, VBI_LCD_EN);
   			Display_LCD_Dma_Release();
    }
 //   gdisp_dev.out_manage.lcd_manage.lcd_src = (__u16)in_src;

    return DIS_SUCCESS;
}

__s32 BSP_disp_lcd_user_defined_func(__u32 sel, __u32 para1, __u32 para2, __u32 para3)
{
    return lcd_panel_fun[sel].lcd_user_defined_func(sel, para1, para2, para3);
}
