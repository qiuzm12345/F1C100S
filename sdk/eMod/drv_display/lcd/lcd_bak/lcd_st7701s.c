/*
*********************************************************************************************************
*                            sys_config.fex 配置示例
lcd_bl_en_used           = 0
lcd_bl_en                = 0

lcd_power_used           = 1
lcd_power                = port:Ph27<1><1><1><0>

lcd_pwm_used             = 1
lcd_pwm                  = port:PE6<3><default><default><default>
*********************************************************************************************************
*/
#include "lcd_panel_cfg.h"

static __hdle hdl_1, hdl_2, hdl_3, hdl_4, hdl_5;

static void LCD_cfg_panel_info(__panel_para_t * info)
{
    eLIBs_memset(info,0,sizeof(__panel_para_t));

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
    info->lcd_hbp           = 215;
    info->lcd_ht            = 1055;
    info->lcd_vbp           = 34;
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
    info->lcd_frm 			 = 1;	//0: disable; 1: enable rgb666 dither; 2:enable rgb656 dither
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


////////////////////////////////////////   IO   ////////////////////////////////////////////////////////////////////

static void MPIO1_OUTEN(void)
{   //PE5 LCD_RST_N
	__u32 is_output = 1;

    OSAL_GPIO_Set_One_PIN_IO_Status(hdl_1, is_output, 0);

    LCD_delay(400);
}

static void MPIO1_OUTVALUE(__u32 value)
{   //PE5 LCD_RST_N
    OSAL_GPIO_Write_One_PIN_Value(hdl_1, value & 0x01, 0);
    LCD_delay(400);
}

static void MPIO2_OUTEN(void)
{   //PE6 LCD_PWM1
	__u32 is_output = 1;

	OSAL_GPIO_Set_One_PIN_IO_Status(hdl_2, is_output, 0);

    LCD_delay(400);
}

static void MPIO2_OUTVALUE(__u32 value)
{   //PE6 LCD_PWM1
    OSAL_GPIO_Write_One_PIN_Value(hdl_2, value & 0x01, 0);
    LCD_delay(400);
}

static void MPIO3_OUTEN(void)
{   //PE7 SPI1_CS
	__u32 is_output = 1;

	OSAL_GPIO_Set_One_PIN_IO_Status(hdl_3, is_output, 0);

    LCD_delay(400);
}

static void MPIO3_OUTVALUE(__u32 value)
{   //PE7 SPI1_CS
    OSAL_GPIO_Write_One_PIN_Value(hdl_3, value & 0x01, 0);
    LCD_delay(400);
}

static void MPIO4_OUTEN(void)
{   //PE8 SPI1_MOSI
	__u32 is_output = 1;

	OSAL_GPIO_Set_One_PIN_IO_Status(hdl_4, is_output, 0);

    LCD_delay(400);
}

static void MPIO4_OUTVALUE(__u32 value)
{   //PE8 SPI1_MOSI
    OSAL_GPIO_Write_One_PIN_Value(hdl_4, value & 0x01, 0);
    LCD_delay(400);
}

static void MPIO5_OUTEN(void)
{   //PE9 SPI1_CLK
	__u32 is_output = 1;

	OSAL_GPIO_Set_One_PIN_IO_Status(hdl_5, is_output, 0);

    LCD_delay(400);
}

static void MPIO5_OUTVALUE(__u32 value)
{   //PE9 SPI1_CLK
    OSAL_GPIO_Write_One_PIN_Value(hdl_5, value & 0x01, 0);
    LCD_delay(400);
}


////////////////////////////////////////HV PARALLEL:ST7701S 800_480 ////////////////////////////////////////////////////////////////////
#define LCD_RST_N_1    MPIO1_OUTVALUE(1) 
#define LCD_PWM1_1    MPIO2_OUTVALUE(1) 
#define SPI1_CS_1    MPIO3_OUTVALUE(1) 
#define SPI1_MOSI_1   MPIO4_OUTVALUE(1) 
#define SPI1_CLK_1   MPIO5_OUTVALUE(1) 

#define LCD_RST_N_0    MPIO1_OUTVALUE(0) 
#define LCD_PWM1_0    MPIO2_OUTVALUE(0) 
#define SPI1_CS_0    MPIO3_OUTVALUE(0)                 
#define SPI1_MOSI_0   MPIO4_OUTVALUE(0)         
#define SPI1_CLK_0   MPIO5_OUTVALUE(0)         

static void spi_st7701s_SendData(unsigned char i)
{
    unsigned char n;
    for(n = 0; n < 8; n++) 
    { 
        if(i & 0x80) 
        {
            SPI1_MOSI_1;
        } 
        else 
        {
            SPI1_MOSI_0;
        }
        i<<= 1;
        SPI1_CLK_0;
        LCD_delay(120);
        SPI1_CLK_1;
        LCD_delay(120);
    }
}

static void SPI_WriteComm( unsigned char i)
{
    SPI1_CS_0;
    SPI1_MOSI_0;
    SPI1_CLK_0;
    LCD_delay(120);
    SPI1_CLK_1;
    LCD_delay(120);
    spi_st7701s_SendData(i);
    SPI1_CS_1;
}

static void SPI_WriteData( unsigned char i)
{
    SPI1_CS_0;
    SPI1_MOSI_1;
    SPI1_CLK_0;
    LCD_delay(120);
    SPI1_CLK_1;
    LCD_delay(120);
    spi_st7701s_SendData(i);
    SPI1_CS_1;
}

//申请IO,设置IO状态为输出HIGHT
static void  LCD_io_init(__u32 sel)
{	
	user_gpio_set_t  gpio_set[5];
    //PE5 LCD_RST_N
    gpio_set[0].port = 5;
    gpio_set[0].port_num = 5;
    gpio_set[0].mul_sel = 1;
    gpio_set[0].pull = 1;
    gpio_set[0].drv_level = 1;
    gpio_set[0].data = 0;
    hdl_1 = OSAL_GPIO_Request(&gpio_set[0], 1);
    //PE6 LCD_PWM1
#if(DEF_LCD_PWM1==1)
    gpio_set[1].port = 5;
    gpio_set[1].port_num = 6;
    gpio_set[1].mul_sel = 1;
    gpio_set[1].pull = 1;
    gpio_set[1].drv_level = 1;
    gpio_set[1].data = 0;
    hdl_2 = OSAL_GPIO_Request(&gpio_set[1], 1);
#endif    
    //PE7 SPI1_CS
    gpio_set[2].port = 5;
    gpio_set[2].port_num = 7;
    gpio_set[2].mul_sel = 1;
    gpio_set[2].pull = 1;
    gpio_set[2].drv_level = 1;
    gpio_set[2].data = 0;
    hdl_3 = OSAL_GPIO_Request(&gpio_set[2], 1);
    //PE8 SPI1_MOSI
    gpio_set[2].port = 5;
    gpio_set[2].port_num = 7;
    gpio_set[2].mul_sel = 1;
    gpio_set[2].pull = 1;
    gpio_set[2].drv_level = 1;
    gpio_set[2].data = 0;
    hdl_4 = OSAL_GPIO_Request(&gpio_set[3], 1);
    //PE9 SPI1_CLK
    gpio_set[2].port = 5;
    gpio_set[2].port_num = 7;
    gpio_set[2].mul_sel = 1;
    gpio_set[2].pull = 1;
    gpio_set[2].drv_level = 1;
    gpio_set[2].data = 0;
    hdl_5 = OSAL_GPIO_Request(&gpio_set[4], 1);

	MPIO1_OUTEN();
#if(DEF_LCD_PWM1==1)
	MPIO2_OUTEN();
	MPIO2_OUTVALUE(1);
#endif
	MPIO3_OUTEN();
	MPIO4_OUTEN();
	MPIO5_OUTEN();
	
	MPIO1_OUTVALUE(1);
	MPIO3_OUTVALUE(1);
	MPIO4_OUTVALUE(1);
	MPIO5_OUTVALUE(1);
}

//设置IO状态为输出LOW,释放IO
static void LCD_io_exit(__u32 sel)
{
	MPIO1_OUTVALUE(0);
#if(DEF_LCD_PWM1==1)
	MPIO2_OUTVALUE(0);
    OSAL_GPIO_Release(hdl_2, 0);
#endif
	MPIO3_OUTVALUE(0);
	MPIO4_OUTVALUE(0);
	MPIO5_OUTVALUE(0);

    OSAL_GPIO_Release(hdl_1, 0);
    OSAL_GPIO_Release(hdl_3, 0);
    OSAL_GPIO_Release(hdl_4, 0);
    OSAL_GPIO_Release(hdl_5, 0);
}

static void  LCD_open_cmd(__u32 sel)
{
    LCD_RST_N_1;
    //--------------100ms
    LCD_delay(60000);   //10ms
    LCD_delay(60000);
    LCD_delay(60000);
    LCD_delay(60000);
    LCD_delay(60000);
    LCD_delay(60000);
    LCD_delay(60000);
    LCD_delay(60000);
    LCD_delay(60000);
    LCD_delay(60000);
    //--------------
    LCD_RST_N_0;
    //--------------100ms
    LCD_delay(60000);
    LCD_delay(60000);
    LCD_delay(60000);
    LCD_delay(60000);
    LCD_delay(60000);
    LCD_delay(60000);
    LCD_delay(60000);
    LCD_delay(60000);
    LCD_delay(60000);
    LCD_delay(60000);
    //--------------100ms
    LCD_delay(60000);
    LCD_delay(60000);
    LCD_delay(60000);
    LCD_delay(60000);
    LCD_delay(60000);
    LCD_delay(60000);
    LCD_delay(60000);
    LCD_delay(60000);
    LCD_delay(60000);
    LCD_delay(60000);
    //--------------
    SPI_WriteComm(0xFF);
    SPI_WriteData(0x77);
    SPI_WriteData(0x01);
    SPI_WriteData(0x00);
    SPI_WriteData(0x00);
    SPI_WriteData(0x10);

    SPI_WriteComm(0xC0);
    SPI_WriteData(0x3B);//屏的分辨率   
    SPI_WriteData(0x00);

    SPI_WriteComm(0xC1);
    SPI_WriteData(0x0B);    //VBP 如果配置为>0B屏幕上边有黑边显示不完整
    SPI_WriteData(0x02);   

    SPI_WriteComm(0xC2);
    SPI_WriteData(0x07);
    SPI_WriteData(0x02);
    
    SPI_WriteComm(0xC3);  //配置工作模式为DE模式，供应商给的驱动源码并没有设置该 地址 。
    SPI_WriteData(0x0C);
    SPI_WriteData(0x02);
    SPI_WriteData(0x00);

    SPI_WriteComm(0xCC);
    SPI_WriteData(0x10);

    SPI_WriteComm(0xCD);//RGB format
    SPI_WriteData(0x08);        //用565时屏蔽    666打开

    SPI_WriteComm(0xB0); // IPS   
    SPI_WriteData(0x00); // 255 
    SPI_WriteData(0x11); // 251    
    SPI_WriteData(0x16); // 247  down
    SPI_WriteData(0x0e); // 239    
    SPI_WriteData(0x11); // 231    
    SPI_WriteData(0x06); // 203    
    SPI_WriteData(0x05); // 175 
    SPI_WriteData(0x09); // 147    
    SPI_WriteData(0x08); // 108    
    SPI_WriteData(0x21); // 80  
    SPI_WriteData(0x06); // 52   
    SPI_WriteData(0x13); // 24    
    SPI_WriteData(0x10); // 16    
    SPI_WriteData(0x29); // 8    down
    SPI_WriteData(0x31); // 4    
    SPI_WriteData(0x18); // 0   

    SPI_WriteComm(0xB1);//  IPS       
    SPI_WriteData(0x00);//  255 
    SPI_WriteData(0x11);//  251
    SPI_WriteData(0x16);//  247   down
    SPI_WriteData(0x0e);//  239
    SPI_WriteData(0x11);//  231
    SPI_WriteData(0x07);//  203    
    SPI_WriteData(0x05);//  175
    SPI_WriteData(0x09);//  147  
    SPI_WriteData(0x09);//  108  
    SPI_WriteData(0x21);//  80 
    SPI_WriteData(0x05);//  52   
    SPI_WriteData(0x13);//  24 
    SPI_WriteData(0x11);//  16 
    SPI_WriteData(0x2a);//  8  down 
    SPI_WriteData(0x31);//  4  
    SPI_WriteData(0x18);//  0  

    SPI_WriteComm(0xFF);
    SPI_WriteData(0x77);
    SPI_WriteData(0x01);
    SPI_WriteData(0x00);
    SPI_WriteData(0x00);
    SPI_WriteData(0x11);

    SPI_WriteComm(0xB0);  //VOP  3.5375+ *x 0.0125
    SPI_WriteData(0x6d);  //5D
     
    SPI_WriteComm(0xB1);     //VCOM amplitude setting  
    SPI_WriteData(0x37);  //
      
    SPI_WriteComm(0xB2);     //VGH Voltage setting  
    SPI_WriteData(0x81);    //12V

    SPI_WriteComm(0xB3);
    SPI_WriteData(0x80);

    SPI_WriteComm(0xB5);     //VGL Voltage setting  
    SPI_WriteData(0x43);    //-8.3V

    SPI_WriteComm(0xB7);
    SPI_WriteData(0x85);

    SPI_WriteComm(0xB8);
    SPI_WriteData(0x20);

    SPI_WriteComm(0xC1);
    SPI_WriteData(0x78);

    SPI_WriteComm(0xC2);
    SPI_WriteData(0x78);

    SPI_WriteComm(0xD0);
    SPI_WriteData(0x88);

    SPI_WriteComm(0xE0);
    SPI_WriteData(0x00);
    SPI_WriteData(0x00);
    SPI_WriteData(0x02);

    SPI_WriteComm(0xE1);
    SPI_WriteData(0x03);    
    SPI_WriteData(0xA0);
    SPI_WriteData(0x00);    
    SPI_WriteData(0x00);
    SPI_WriteData(0x04);    
    SPI_WriteData(0xA0);
    SPI_WriteData(0x00);    
    SPI_WriteData(0x00);    
    SPI_WriteData(0x00);
    SPI_WriteData(0x20);
    SPI_WriteData(0x20);

    SPI_WriteComm(0xE2);
    SPI_WriteData(0x00);    
    SPI_WriteData(0x00);      
    SPI_WriteData(0x00);    
    SPI_WriteData(0x00);    
    SPI_WriteData(0x00);    
    SPI_WriteData(0x00);    
    SPI_WriteData(0x00);    
    SPI_WriteData(0x00);    
    SPI_WriteData(0x00);    
    SPI_WriteData(0x00);    
    SPI_WriteData(0x00);    
    SPI_WriteData(0x00);    
    SPI_WriteData(0x00);

    SPI_WriteComm(0xE3);
    SPI_WriteData(0x00);
    SPI_WriteData(0x00);
    SPI_WriteData(0x11);
    SPI_WriteData(0x00);

    SPI_WriteComm(0xE4);
    SPI_WriteData(0x22);
    SPI_WriteData(0x00);

    SPI_WriteComm(0xE5);        
    SPI_WriteData(0x05);    
    SPI_WriteData(0xEC);    
    SPI_WriteData(0xA0);
    SPI_WriteData(0xA0);
    SPI_WriteData(0x07);    
    SPI_WriteData(0xEE);    
    SPI_WriteData(0xA0);
    SPI_WriteData(0xA0);
    SPI_WriteData(0x00);
    SPI_WriteData(0x00);    
    SPI_WriteData(0x00);
    SPI_WriteData(0x00);
    SPI_WriteData(0x00);
    SPI_WriteData(0x00);    
    SPI_WriteData(0x00);
    SPI_WriteData(0x00);

    SPI_WriteComm(0xE6);
    SPI_WriteData(0x00);
    SPI_WriteData(0x00);
    SPI_WriteData(0x11);
    SPI_WriteData(0x00);

    SPI_WriteComm(0xE7);
    SPI_WriteData(0x22);
    SPI_WriteData(0x00);

    SPI_WriteComm(0xE8);        
    SPI_WriteData(0x06);    
    SPI_WriteData(0xED);    
    SPI_WriteData(0xA0);
    SPI_WriteData(0xA0);
    SPI_WriteData(0x08);    
    SPI_WriteData(0xEF);    
    SPI_WriteData(0xA0); 
    SPI_WriteData(0xA0);
    SPI_WriteData(0x00);    
    SPI_WriteData(0x00);    
    SPI_WriteData(0x00);
    SPI_WriteData(0x00);
    SPI_WriteData(0x00);    
    SPI_WriteData(0x00);    
    SPI_WriteData(0x00);
    SPI_WriteData(0x00);

    SPI_WriteComm(0xEB);
    SPI_WriteData(0x00);     
    SPI_WriteData(0x00);
    SPI_WriteData(0x40);
    SPI_WriteData(0x40);
    SPI_WriteData(0x00);
    SPI_WriteData(0x00);
    SPI_WriteData(0x00);  

    SPI_WriteComm(0xED);  
    SPI_WriteData(0xFF); 
    SPI_WriteData(0xFF);  
    SPI_WriteData(0xFF);     
    SPI_WriteData(0xBA);         
    SPI_WriteData(0x0A);     
    SPI_WriteData(0xBF);     
    SPI_WriteData(0x45);     
    SPI_WriteData(0xFF); 
    SPI_WriteData(0xFF);  
    SPI_WriteData(0x54);     
    SPI_WriteData(0xFB);     
    SPI_WriteData(0xA0);     
    SPI_WriteData(0xAB);     
    SPI_WriteData(0xFF); 
    SPI_WriteData(0xFF); 
    SPI_WriteData(0xFF); 

    SPI_WriteComm(0xEF);
    SPI_WriteData(0x10); 
    SPI_WriteData(0x0D); 
    SPI_WriteData(0x04); 
    SPI_WriteData(0x08); 
    SPI_WriteData(0x3F); 
    SPI_WriteData(0x1F);

    SPI_WriteComm(0xFF);
    SPI_WriteData(0x77);
    SPI_WriteData(0x01);
    SPI_WriteData(0x00);
    SPI_WriteData(0x00);
    SPI_WriteData(0x13);

    SPI_WriteComm(0xEF);
    SPI_WriteData(0x08);

    SPI_WriteComm(0xFF);
    SPI_WriteData(0x77);
    SPI_WriteData(0x01);
    SPI_WriteData(0x00);
    SPI_WriteData(0x00);
    SPI_WriteData(0x00);

    SPI_WriteComm(0x11);
    

    //--------------120ms
    LCD_delay(60000);   //10ms
    LCD_delay(60000);
    LCD_delay(60000);
    LCD_delay(60000);
    LCD_delay(60000);
    LCD_delay(60000);
    LCD_delay(60000);
    LCD_delay(60000);
    LCD_delay(60000);
    LCD_delay(60000);
    LCD_delay(60000);
    LCD_delay(60000);
    //--------------
    
    //SPI_WriteComm(0x23);

    SPI_WriteComm(0x29);

    SPI_WriteComm(0x36);
    SPI_WriteData(0x08);

    SPI_WriteComm(0x3A);
    SPI_WriteData(0x66);  //55/50=16bit(RGB565);66=18bit(RGB666);77或默认不写3AH是=24bit(RGB888)  
    
    //printk("st7701s init finished!!!");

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

