
#include  "csi_dev_i.h"


#if(CSI_DEV_TYPE == CSI_DEV_TYPE_GC0308)

#define MIRROR 0//0 = normal, 1 = mirror
#define FLIP   0//0 = normal, 1 = flip
//每个device私有特性的配置都在此文件完成
//包括reset pin，power down pin的操作
//mclk的配置
//各个模式下的i2c配置以及对应的csi配置
//思路如下：
//通常sensor的设置有
//1.初始化
//2.从任何模式到模式A
//3.从任何模式到模式B
//...
//因此定义几个参数表：reg_init， reg_A，reg_B，...
//在csi_dev_init函数中一次性配置reg_init
//在需要的时候可以多次配置reg_A或reg_B...

//每个模组必须要有这些参数
__bool              bProgressiveSrc= 1;    // Indicating the source is progressive or not
__bool              bTopFieldFirst= 0;     // VPO should check this flag when bProgressiveSrc is FALSE
__u16               eAspectRatio=1000;       //the source picture aspect ratio

__u32 csi_mclk=24;//MHz

__csi_mode_t csi_mode;//当前使用模式
__csi_mode_all_t csi_mode_all;//支持的模式集
__csi_conf_t conf;//csi配置参数
__csi_color_effect_t csi_color_effect = CSI_COLOR_EFFECT_NORMAL;   //当前的csi_color_effect
__csi_awb_t csi_awb = CSI_AWB_AUTO;   //当前的csi_awb
__csi_ae_t csi_ae = CSI_AE_0;   //当前的csi_ae
__csi_bright_t csi_bright = CSI_BRIGHT_0;	//当前的csi_bright
__csi_contrast_t csi_contrast = CSI_CONTRAST_0;   //当前的csi_contrast
__csi_band_t csi_band = CSI_BAND_50HZ;							//当前的csi_band
//==================================================================================

extern ES_FILE	 *fiic;//i2c句柄

//==================全局变量但仅在此文件中用到========================
__u32  last_mode_num = 0xff;
__buf_scrab_mode_t	last_buf_mode = CSI_SC_NA;//区分单双csi工作状态，last_buf_mode为双，切换不reset power，单->单不reset，单->双reset一次


static  __u8 da = 0x42>>1;//设备地址，为i2c写地址左移 1 bit
static __u32 reg_step=2;//一次写操作所包含的寄存器地址+寄存器值的byte数
static __u8 reg_init[]=
{
 	 0xfe,0x80, 	
	 0xfe,0x00,  // set page0
	
	 0xd2,0x10,  // close AEC
	 0x22,0x55,  // close AWB

	 0x03,0x03,                                 
	 0x04,0xc0,                                 
	 0x5a,0x56,
	 0x5b,0x40,
	 0x5c,0x4a,			

	 0x22,0x57,  // Open AWB

	
#if 0
      0x01,0x6a, 								  
	  0x02,0x70,								 
	  0x0f,0x00,								 
																   
	  0xe2,0x00,  //anti-flicker step [11:8]	 
	  0xe3,0x96,  //anti-flicker step [7:0] 	 
		  
	  0xe4,0x02,  //exp level 1  16.67fps		 
	  0xe5,0x58,								 
	  0xe6,0x02,  //exp level 2  12.5fps		 
	  0xe7,0x58,								 
	  0xe8,0x02,  //exp level 3  8.33fps		 
	  0xe9,0x58,								 
	  0xea,0x03,  //exp level 4  4.00fps		 
	  0xeb,0x20, 
#else
      0x01,0x32, 								  
	  0x02,0x70,								 
	  0x0f,0x01,								 
																   
	  0xe2,0x00,  //anti-flicker step [11:8]	 
	  0xe3,0x78,  //anti-flicker step [7:0] 	 
		  
	  0xe4,0x02,  //exp level 1  16.67fps		 
	  0xe5,0x58,								 
	  0xe6,0x03,  //exp level 2  12.5fps		 
	  0xe7,0xc0,								 
	  0xe8,0x05,  //exp level 3  8.33fps		 
	  0xe9,0xa0,								 
	  0xea,0x07,  //exp level 4  4.00fps		 
	  0xeb,0x80, 
#endif
	 0xec,0x20,
	 0x05,0x00,                                 
	 0x06,0x00,                                 
	 0x07,0x00,                                 
	 0x08,0x00,                                 
	 0x09,0x01,                                 
	 0x0a,0xe8,                                 
	 0x0b,0x02,                                 
	 0x0c,0x88,                                 
	 0x0d,0x02,                                 
	 0x0e,0x02,                                 
	 0x10,0x22,                                 
	 0x11,0xfd,                                 
	 0x12,0x2a,                                 
	 0x13,0x00,                                 
	 0x14,0x13, //0x10
	//-------------H_V_Switch(4)---------------//
	/*	1:  // normal
	 0x14,0x10,   		
	2:  // IMAGE_H_MIRROR
	 0x14,0x11,

	3:  // IMAGE_V_MIRROR
	 0x14,0x12,

	4:  // IMAGE_HV_MIRROR
	 0x14,0x13,*/			 
                           
	 0x15,0x0a,                                 
	 0x16,0x05,                                 
	 0x17,0x01,                                 
	 0x18,0x44,                                 
	 0x19,0x44,                                 
	 0x1a,0x1e,                                 
	 0x1b,0x00,                                 
	 0x1c,0xc1,                                 
	 0x1d,0x08,                                 
	 0x1e,0x60,                                 
	 0x1f,0x17,//0x03                                                                                                 
        
	 0x20,0xff,                                 
	 0x21,0xf8,                                 
	 0x22,0x57,                                 
	 0x24,0xa2,                                 
	 0x25,0x0f,                                 
  
	//output sync_mode                                               
	 0x26,0x02,  //0x03  20101016 zhj                 
            
	 0x2f,0x01,                                 
	 0x30,0xf7,                                 
	 0x31,0x50,
	 0x32,0x00,
	 0x39,0x04,
	 0x3a,0x18,
	 0x3b,0x20,                                 
	 0x3c,0x00,                                 
	 0x3d,0x00,                                 
	 0x3e,0x00,                                 
	 0x3f,0x00,                                 
	 0x50,0x10,                                 
	 0x53,0x82,                                 
	 0x54,0x80,                                 
	 0x55,0x80,                                 
	 0x56,0x82,                                 
	 0x8b,0x40,                                 
	 0x8c,0x40,                                 
	 0x8d,0x40,                                 
	 0x8e,0x2e,                                 
	 0x8f,0x2e,                                 
	 0x90,0x2e,                                 
	 0x91,0x3c,                                 
	 0x92,0x50,                                 
	 0x5d,0x12,                                 
	 0x5e,0x1a,                                 
	 0x5f,0x24,                                 
	 0x60,0x07,                                 
	 0x61,0x15,                                 
	 0x62,0x08,                                 
	 0x64,0x03,                                 
	 0x66,0xe8,                                 
	 0x67,0x86,                                 
	 0x68,0xa2,                                 
	 0x69,0x18,                                 
	 0x6a,0x0f,                                 
	 0x6b,0x00,                                 
	 0x6c,0x5f,                                 
	 0x6d,0x8f,                                 
	 0x6e,0x55,                                 
	 0x6f,0x38,                                 
	 0x70,0x15,                                 
	 0x71,0x33,                                 
	 0x72,0xdc,                                 
	 0x73,0x80,                                 
	 0x74,0x02,                                 
	 0x75,0x3f,                                 
	 0x76,0x02,                                 
	 0x77,0x45, //54                                
	 0x78,0x88,                                 
	 0x79,0x81,                                 
	 0x7a,0x81,                                 
	 0x7b,0x22,                                 
	 0x7c,0xff,                                 
	 0x93,0x48,//48                                 
	 0x94,0x00,                                 
	 0x95,0x06, //05                                
	 0x96,0xe8,                                 
	 0x97,0x3e, //40                                
	 0x98,0xf0,                                 
	 0xb1,0x38,                                 
	 0xb2,0x38,                                 
	 0xbd,0x08,  //38                               
	 0xbe,0x36,                                 
	 0xd0,0xc9,                                 
	 0xd1,0x10,                                 
	// 0xd2,0x90,                               
	 0xd3,0x80,                                 
	 0xd5,0xf2,                                 
	 0xd6,0x16,                                 
	 0xdb,0x92,                                 
	 0xdc,0xa5,                                 
	 0xdf,0x23,                                 
	 0xd9,0x00,                                 
	 0xda,0x00,                                 
	 0xe0,0x09,                                 
                               
	 0xed,0x04,                                 
	 0xee,0xa0,                                 
	 0xef,0x40,                                 
	 0x80,0x03,                                 
	 0x80,0x03,   

	
	 0x9F,0x10,
	 0xA0,0x24,
	 0xA1,0x3a,
	 0xA2,0x50,
	 0xA3,0x63,
	 0xA4,0x76,
	 0xA5,0x87,                                
	 0xA6,0xA2,                                 
	 0xA7,0xB8,                                 
	 0xA8,0xCA,                                 
	 0xA9,0xD8,                                 
	 0xAA,0xE3,                                 
	 0xAB,0xEB,                                 
	 0xAC,0xF0,                                 
	 0xAD,0xF8,                                 
	 0xAE,0xFD,                                 
	 0xAF,0xFF,                                 
/*GC0308_GAMMA_Select},{
1:                 //smallest gamma curve
	 0x9F,0x0B,
	 0xA0,0x16,
	 0xA1,0x29,
	 0xA2,0x3C,
	 0xA3,0x4F,
	 0xA4,0x5F,
	 0xA5,0x6F,
	 0xA6,0x8A,
	 0xA7,0x9F,
	 0xA8,0xB4,
	 0xA9,0xC6,
	 0xAA,0xD3,
	 0xAB,0xDD,
	 0xAC,0xE5,
	 0xAD,0xF1,
	 0xAE,0xFA,
	 0xAF,0xFF,	
	
2:			
	 0x9F,0x0E,
	 0xA0,0x1C,
	 0xA1,0x34,
	 0xA2,0x48,
	 0xA3,0x5A,
	 0xA4,0x6B,
	 0xA5,0x7B,
	 0xA6,0x95,
	 0xA7,0xAB,
	 0xA8,0xBF,
	 0xA9,0xCE,
	 0xAA,0xD9,
	 0xAB,0xE4,
	 0xAC,0xEC,
	 0xAD,0xF7,
	 0xAE,0xFD,
	 0xAF,0xFF,
	
3:
	 0x9F,0x10,
	 0xA0,0x20,
	 0xA1,0x38,
	 0xA2,0x4E,
	 0xA3,0x63,
	 0xA4,0x76,
	 0xA5,0x87,
	 0xA6,0xA2,
	 0xA7,0xB8,
	 0xA8,0xCA,
	 0xA9,0xD8,
	 0xAA,0xE3,
	 0xAB,0xEB,
	 0xAC,0xF0,
	 0xAD,0xF8,
	 0xAE,0xFD,
	 0xAF,0xFF,

4:
	 0x9F,0x14,
	 0xA0,0x28,
	 0xA1,0x44,
	 0xA2,0x5D,
	 0xA3,0x72,
	 0xA4,0x86,
	 0xA5,0x95,
	 0xA6,0xB1,
	 0xA7,0xC6,
	 0xA8,0xD5,
	 0xA9,0xE1,
	 0xAA,0xEA,
	 0xAB,0xF1,
	 0xAC,0xF5,
	 0xAD,0xFB,
	 0xAE,0xFE,
	 0xAF,0xFF,
	
5:								

//largest gamma curve
	 0x9F,0x15,
	 0xA0,0x2A,
	 0xA1,0x4A,
	 0xA2,0x67,
	 0xA3,0x79,
	 0xA4,0x8C,
	 0xA5,0x9A,
	 0xA6,0xB3,
	 0xA7,0xC5,
	 0xA8,0xD5,
	 0xA9,0xDF,
	 0xAA,0xE8,
	 0xAB,0xEE,
	 0xAC,0xF3,
	 0xAD,0xFA,
	 0xAE,0xFD,
	 0xAF,0xFF,*/
//-----------GAMMA Select End--------------//
	 0xc0,0x00,                                 
	 0xc1,0x10,                                 
	 0xc2,0x1C,                                 
	 0xc3,0x30,                                 
	 0xc4,0x43,                                 
	 0xc5,0x54,                                 
	 0xc6,0x65,                                 
	 0xc7,0x75,                                 
	 0xc8,0x93,                                 
	 0xc9,0xB0,                                 
	 0xca,0xCB,                                 
	 0xcb,0xE6,                                 
	 0xcc,0xFF,                                 
	 0xf0,0x02,                                 
	 0xf1,0x01,                                 
	 0xf2,0x01,                                 
	 0xf3,0x30,                                 
	 0xf9,0x9f,                                 
	 0xfa,0x78,                                 
//----------------------------
	 0xfe,0x01,// set page1                           
	 0x00,0xf5,                                 
	 0x02,0x1a,                                 
	 0x0a,0xa0,                                 
	 0x0b,0x60,                                 
	 0x0c,0x08,                                 
	 0x0e,0x4c,                                 
	 0x0f,0x39,                                 
	 0x11,0x3f,                                 
	 0x12,0x72,                                 
	 0x13,0x13,                                 
	 0x14,0x42,                                 
	 0x15,0x43,                                 
	 0x16,0xc2,                                 
	 0x17,0xa8,                                 
	 0x18,0x18,                                 
	 0x19,0x40,                                 
	 0x1a,0xd0,                                 
	 0x1b,0xf5,                                 
	 0x70,0x40,                                 
	 0x71,0x58,                                 
	 0x72,0x30,                                 
	 0x73,0x48,                                 
	 0x74,0x20,                                 
	 0x75,0x60,                                 
	 0x77,0x20,                                 
	 0x78,0x32,                                 
	 0x30,0x03,                                 
	 0x31,0x40,                                 
	 0x32,0xe0,                                 
	 0x33,0xe0,                                 
	 0x34,0xe0,                                 
	 0x35,0xb0,                                 
	 0x36,0xc0,                                 
	 0x37,0xc0,                                 
	 0x38,0x04,                                 
	 0x39,0x09,                                 
	 0x3a,0x12,                                 
	 0x3b,0x1C,                                 
	 0x3c,0x28,                                 
	 0x3d,0x31,                                 
	 0x3e,0x44,                                 
	 0x3f,0x57,                                 
	 0x40,0x6C,                                 
	 0x41,0x81,                                 
	 0x42,0x94,                                 
	 0x43,0xA7,                                 
	 0x44,0xB8,                                 
	 0x45,0xD6,                                 
	 0x46,0xEE,                                 
	 0x47,0x0d,                                 
	 0xfe,0x00,// set page0
	 
//-----------Update the registers 2010/07/06-----------
	//Registers of Page0
	 0xfe,0x00,// set page0
	 0x10,0x26,                                
	 0x11,0x0d, // fd},{modified by mormo 2010/07/06  
                         
	 0x1a,0x2a, // 1e},{modified by mormo 2010/07/06                
	 0x1c,0x49,// c1},{modified by mormo 2010/07/06   
	 0x1d,0x9a,// 08},{modified by mormo 2010/07/06                         
	 0x1e,0x61,// 60},{modified by mormo 2010/07/06   

	 0x3a,0x20,

	 0x50,0x14, // 10},{modified by mormo 2010/07/06                            
	 0x53,0x80,                                 
	 0x56,0x80,
	
	 0x8b,0x20,//LSC                                 
	 0x8c,0x20,                                 
	 0x8d,0x20,                                 
	 0x8e,0x14,                                 
	 0x8f,0x10,                                 
	 0x90,0x14,                                 

	 0x94,0x02,                                 
	 0x95,0x07,                                 
	 0x96,0xe0,                                 

	 0xb1,0x40,// YCPT                                
	 0xb2,0x38,//40                                 
	 0xb3,0x28,//30
	 0xb6,0xe0,

	 0xd0,0xcb,// AECT  c9},{modifed by mormo 2010/07/06                                
	 0xd3,0x48,// 80},{modified by mormor 2010/07/06                        

	 0xf2,0x02,                                 
	 0xf7,0x12,
	 0xf8,0x0a,

	//Registers of Page1
	 0xfe,0x01,// set page1    
	 0x02,0x20,
	 0x04,0x10,
	 0x05,0x08,
	 0x06,0x20,
	 0x08,0x0a,

	 0x0e,0x44,                                 
	 0x0f,0x32,
	 0x10,0x41,                                 
	 0x11,0x37,                                 
	 0x12,0x22,                                 
	 0x13,0x19,                                 
	 0x14,0x44,                                 
	 0x15,0x44, 
	
	 0x19,0x50,                                 
	 0x1a,0xd8,
	
	 0x32,0x10,
	 0x35,0x00,                                 
	 0x36,0x80,                                 
	 0x37,0x00,
	//-----------Update the registers end---------//
	 0xfe,0x00,// set page0
	 0xd2,0x90,
};
static __u8 reg_640_480_25000[]=
{
#if 0
	  0x01,0x6a, 								  
	  0x02,0x70,								 
	  0x0f,0x00,								 
																   
	  0xe2,0x00,  //anti-flicker step [11:8]	 
	  0xe3,0x96,  //anti-flicker step [7:0] 	 
		  
	  0xe4,0x02,  //exp level 1  16.67fps		 
	  0xe5,0x58,								 
	  0xe6,0x02,  //exp level 2  12.5fps		 
	  0xe7,0x58,								 
	  0xe8,0x02,  //exp level 3  8.33fps		 
	  0xe9,0x58,								 
	  0xea,0x03,  //exp level 4  4.00fps		 
	  0xeb,0x20, 
#else
	  0x01,0x32, 								  
	  0x02,0x70,								 
	  0x0f,0x01,								 
																   
	  0xe2,0x00,  //anti-flicker step [11:8]	 
	  0xe3,0x78,  //anti-flicker step [7:0] 	 
		  
	  0xe4,0x02,  //exp level 1  16.67fps		 
	  0xe5,0x58,								 
	  0xe6,0x03,  //exp level 2  12.5fps		 
	  0xe7,0xc0,								 
	  0xe8,0x05,  //exp level 3  8.33fps		 
	  0xe9,0xa0,								 
	  0xea,0x07,  //exp level 4  4.00fps		 
	  0xeb,0x80, 
	  0xec,0x20, 
 #endif
};

static __u8 reg_640_480_50000[]=
{
	 0x01,0x6a, 								  
	  0x02,0x70,								 
	  0x0f,0x00,								 
																   
	  0xe2,0x00,  //anti-flicker step [11:8]	 
	  0xe3,0x96,  //anti-flicker step [7:0] 	 
		  
	  0xe4,0x02,  //exp level 1  16.67fps		 
	  0xe5,0x58,								 
	  0xe6,0x02,  //exp level 2  12.5fps		 
	  0xe7,0x58,								 
	  0xe8,0x02,  //exp level 3  8.33fps		 
	  0xe9,0x58,								 
	  0xea,0x03,  //exp level 4  4.00fps		 
	  0xeb,0x20, 
	  0xec,0x20, 

};


static __u8 reg_band_50hz[]=
{
#if 0
	  0x01,0x6a, 								  
	  0x02,0x70,								 
	  0x0f,0x00,								 
																   
	  0xe2,0x00,  //anti-flicker step [11:8]	 
	  0xe3,0x96,  //anti-flicker step [7:0] 	 
		  
	  0xe4,0x02,  //exp level 1  16.67fps		 
	  0xe5,0x58,								 
	  0xe6,0x02,  //exp level 2  12.5fps		 
	  0xe7,0x58,								 
	  0xe8,0x02,  //exp level 3  8.33fps		 
	  0xe9,0x58,								 
	  0xea,0x03,  //exp level 4  4.00fps		 
	  0xeb,0x20, 
#else
	  0x01,0x32, 								  
	  0x02,0x70,								 
	  0x0f,0x01,								 
																   
	  0xe2,0x00,  //anti-flicker step [11:8]	 
	  0xe3,0x78,  //anti-flicker step [7:0] 	 
		  
	  0xe4,0x02,  //exp level 1  16.67fps		 
	  0xe5,0x58,								 
	  0xe6,0x03,  //exp level 2  12.5fps		 
	  0xe7,0xc0,								 
	  0xe8,0x05,  //exp level 3  8.33fps		 
	  0xe9,0xa0,								 
	  0xea,0x07,  //exp level 4  4.00fps		 
	  0xeb,0x80, 
	  0xec,0x20, 

#endif
};

static __u8 reg_band_60hz[]=
{
#if 0
	 0x01,0x6a, 								  
	  0x02,0x70,								 
	  0x0f,0x00,								 
																   
	  0xe2,0x00,  //anti-flicker step [11:8]	 
	  0xe3,0x96,  //anti-flicker step [7:0] 	 
		  
	  0xe4,0x02,  //exp level 1  16.67fps		 
	  0xe5,0x58,								 
	  0xe6,0x02,  //exp level 2  12.5fps		 
	  0xe7,0x58,								 
	  0xe8,0x02,  //exp level 3  8.33fps		 
	  0xe9,0x58,								 
	  0xea,0x03,  //exp level 4  4.00fps		 
	  0xeb,0x20, 
#else
      0x01,0x32, 								  
	  0x02,0x0c,								 
	  0x0f,0x01,								 
																   
	  0xe2,0x00,  //anti-flicker step [11:8]	 
	  0xe3,0x64,  //anti-flicker step [7:0] 	 
		  
	  0xe4,0x01,  //exp level 1  16.67fps		 
	  0xe5,0xf4,								 
	  0xe6,0x03,  //exp level 2  12.5fps		 
	  0xe7,0x20,								 
	  0xe8,0x04,  //exp level 3  8.33fps		 
	  0xe9,0xb0,								 
	  0xea,0x05,  //exp level 4  4.00fps		 
	  0xeb,0xdc, 
	  0xec,0x20, 

#endif

};


static __u8 reg_color_effect_normal[]=
{
	0x23,0x00,
	0x2d,0x0a, // 0x08
	0x20,0xff,
	0xd2,0x90,
	0x73,0x00,
	0x77,0x45,//54

	0xb3,0x28,
	0xb4,0x80,
	0xba,0x00,
	0xbb,0x00,
};
static __u8 reg_color_effect_grayscale[]=
{
	0x23,0x02,	
	0x2d,0x0a,  
	0x20,0xff,  
	0xd2,0x90,  
	0x73,0x00,  
	            
	0xb3,0x28,  
	0xb4,0x80,  
	0xba,0x00,  
	0xbb,0x00,	
};
static __u8 reg_color_effect_colorinv[]=
{
	0x23,0x01,	
	0x2d,0x0a,  
	0x20,0xff,  
	0xd2,0x90,  
	0x73,0x00,  
	            
	0xb3,0x28,  
	0xb4,0x80,  
	0xba,0x00,  
	0xbb,0x00,	
};
static __u8 reg_color_effect_sepia[]=
{
	0x23,0x02,	
	0x2d,0x0a,  
	0x20,0xff,  
	0xd2,0x90,  
	0x73,0x00,  
	            
	0xb3,0x28,  
	0xb4,0x80,  
	0xba,0xd0,  
	0xbb,0x28,	

};
static __u8 reg_color_effect_sepiagreen[]=
{
	0x23,0x02,	
	0x2d,0x0a,  
	0x20,0xff,  
	0xd2,0x90,  
	0x77,0x88,  
	            
	0xb3,0x28,  
	0xb4,0x80,  
	0xba,0xc0,  
	0xbb,0xc0,	

};
static __u8 reg_color_effect_sepiablue[]=
{
	0x23,0x02,	
	0x2d,0x0a,  
	0x20,0xff,  
	0xd2,0x90,  
	0x73,0x00,  
	            
	0xb3,0x28,  
	0xb4,0x80,  
	0xba,0x50,  
	0xbb,0xe0,  

};
static __u8 reg_color_effect_sepiared[]=
{
	0x23,0x02,	
	0x2d,0x0a,  
	0x20,0xbf,  
	0xd2,0x10,  
	0x73,0x01,  
	            
	0x51,0x40,  
	0x52,0x40,  
	            
	0xb3,0x28,  
	0xb4,0x80,  
	0xba,0x00,  
	0xbb,0x00,	

};
static __u8 reg_color_effect_sepiayellow[]=
{
	0x23,0x02,		
	0x2d,0x0a,    
	0x20,0xbf,    
	0xd2,0x10,    
	0x73,0x01,    
	              
	0x51,0x40,    
	0x52,0x40,    
              

};


static __u8 reg_awb_auto[]=
{
	0x5a,0x56, //for AWB can adjust back
	0x5b,0x40,
	0x5c,0x4a,			
	0x22,0x57,	 // Enable AWB
};
static __u8 reg_awb_daylight[]=//6500k
{
	0x22,0x55,   
	0x5a,0x74, 
	0x5b,0x52,
	0x5c,0x40,	
};
static __u8 reg_awb_fluorescent[]=//5000k
{
	0x22,0x55,   
	0x5a,0x40,
	0x5b,0x42,
	0x5c,0x50,
};
static __u8 reg_awb_cloudy[]=//7500k
{
	0x22,0x55,   // Disable AWB 
	0x5a,0x8c, //WB_manual_gain 
	0x5b,0x50,
	0x5c,0x40,
};
static __u8 reg_awb_tungsten[]=//
{
	0x22,0x55, 
	0x5a,0x40,
	0x5b,0x54,
	0x5c,0x70,

};

static __u8 reg_awb_night[]=//
{
	0x22,0x55, 
	0x5a,0x48,
	0x5b,0x40,
	0x5c,0x5c,
};

static __u8 reg_ae_n3[]=//-3
{
	0xb5, 0xd0,
	0xd3, 0x38,

};
static __u8 reg_ae_n2[]=//-2
{
	0xb5, 0xe0,
	0xd3, 0x40,

};
static __u8 reg_ae_n1[]=//-1
{
	0xb5, 0xf0,
	0xd3, 0x48,

};
static __u8 reg_ae_0[]=//0
{
	0xb5, 0x00,
	0xd3, 0x4b,


};
static __u8 reg_ae_p1[]=//1
{
	0xb5, 0x20,
	0xd3, 0x58,


};
static __u8 reg_ae_p2[]=//2
{
	0xb5, 0x30,
	0xd3, 0x60,


};
static __u8 reg_ae_p3[]=//3
{
	0xb5, 0x40,
	0xd3, 0x68,
};


__s32  csi_power_on(void)
{		
		
//	csi_pwdn(1);//pwdn=1
//	csi_rst(1);//rst=1
		
//	csi_pwren(0);//pwr=0
//	esKRNL_TimeDly(1);//shut sensor power first in case system already open power before pull pwdn and reset
//	csi_pwren(1);//pwr=1
	esKRNL_TimeDly(1);
	csi_pwdn(0);//pwdn=0
	esKRNL_TimeDly(1);
	csi_rst(1);//rst=1
	esKRNL_TimeDly(1);	
	csi_rst(0);//rst=0
	esKRNL_TimeDly(1);
	csi_rst(1);//rst=1

	return EPDK_OK;
}

__s32  csi_power_off(void)
{
	csi_pwdn(1);//pwdn=1 
	csi_rst(0);//rst=0
//	csi_pwren(0);//pwr=0
	esKRNL_TimeDly(1);	
	return EPDK_OK;
}

__s32  csi_clk_on(void)
{
	csi_mclk_on_off(1);
	return EPDK_OK;
}

__s32  csi_clk_off(void)
{
	csi_mclk_on_off(0);
	return EPDK_OK;
}

__s32 block_write(ES_FILE * hdl_iic, __u8 slv_addr, __u8 *reg, __u32 length)
{
	__u32 i=0;
	__s32 ret=EPDK_FAIL;
  
	for (i=0;i<length;i+=reg_step)
	{
		if(iic_write_8_8(hdl_iic,slv_addr,reg[i],reg[i+1])!= EPDK_OK)
		{
			__wrn("csi[0] iic write fail 0x%02X = 0x%02X\n",reg[i],reg[i+1]);
		}
		if (i==0)esKRNL_TimeDly(1);//must wait
		//__inf("csi iic write %d, %x = %x\n", ret, reg[i],reg[i+1]);
	}
  
	return ret;
}

//设备模式设置函数，配置设备，同时根据设备配置相应的csi设置
__s32 csi_dev_set_mode(__u32 mode)
{
	//__u32 i = 0;
	__u8 *reg_table;//根据sensor的iic宽度而定__u8还是__u16或其他
	__u32 reg_table_len;

  	__log("*********************************************\n");
	__log("***********SELECT CSI MODE %d *****************\n\n", mode);
	__log("**********************************************\n");

	if (last_mode_num==mode)
	{
		__inf("no need to change csi[0] mode!\n");
	}	
	else 
	{
		__inf("csi[0] csi_dev_set_mode[%d]!\n", mode);		   
		csi_mode = csi_mode_all.csi_mode[mode]; 

   	 	switch (mode){
        case 0:{    // for record 25bps
            reg_table = reg_640_480_25000;
            reg_table_len = sizeof(reg_640_480_25000);
            conf.input_fmt  = CSI_YUV422;
			conf.output_fmt = CSI_UV_CB_YUV420;//CSI_PLANAR_YUV420;//420 for encode;422 for picture
            conf.field_sel  = CSI_EVEN;
            conf.seq        = CSI_YUYV;
            conf.vref       = CSI_LOW;
            conf.href       = CSI_HIGH;
            conf.clock      = CSI_RISING;
			CSI_set_base((CSI_PORT==0x00)?0x00:0x01);
			CSI_configure(&conf);
            CSI_set_size(0, csi_mode.size.width*2, 0, csi_mode.size.height, csi_mode.size.width);
            break;
        }
        case 1:{    // for pc camera
            reg_table = reg_640_480_25000;
            reg_table_len = sizeof(reg_640_480_25000);
            conf.input_fmt  = CSI_RAW;
            conf.output_fmt = CSI_PASS_THROUTH;
            conf.field_sel  = CSI_EVEN;
            conf.seq        = CSI_YUYV;//根据实际修改
            conf.vref       = CSI_LOW;//根据实际修改
            conf.href       = CSI_HIGH;//根据实际修改
            conf.clock      = CSI_RISING;//根据实际修改
			CSI_set_base((CSI_PORT==0x00)?0x00:0x01);
            CSI_configure(&conf);
            CSI_set_size(0, csi_mode.size.width*2, 0, csi_mode.size.height, csi_mode.size.width*2);
            break;
        }
        default:{    // for take image
            reg_table = reg_640_480_25000;
            reg_table_len = sizeof(reg_640_480_25000);
            conf.input_fmt  = CSI_YUV422;
            conf.output_fmt = CSI_PLANAR_YUV422;
            conf.field_sel  = CSI_EVEN;
            conf.seq        = CSI_YUYV;//根据实际修改
            conf.vref       = CSI_LOW;//根据实际修改
            conf.href       = CSI_HIGH;//根据实际修改
            conf.clock      = CSI_RISING;//根据实际修改
            CSI_configure(&conf);
            csi_mode = csi_mode_all.csi_mode[mode];
            CSI_set_size(0, csi_mode.size.width*2, 0, csi_mode.size.height, csi_mode.size.width);
            break;            
        }
    }
	
		//设备的设置
		block_write(fiic,da,reg_table,reg_table_len);
	
		if(1)
		{
			csi_dev_set_color_effect(csi_color_effect);
			csi_dev_set_awb(csi_awb);
			csi_dev_set_ae(csi_ae);
			csi_dev_set_bright(csi_bright);
			csi_dev_set_contrast(csi_contrast);
			csi_dev_set_band(csi_band);
		}
		  
		last_buf_mode=csi_mode.csi_buf_scrab_mode;
		last_mode_num=mode;
		__inf("set mode %d finished! buf_scrab_mode=%d (0=CSI0, 2=01LR, 4=01UD, 5/7=TDM_2/4CH)\n", mode, last_buf_mode);
	}
	
	return EPDK_OK;
}

__s32  csi_dev_init(void)
{
	__u8 *reg_table;//根据sensor的iic宽度而定__u8还是__u16或其他
	__u32 reg_table_len;
	
	iic_set_clock(fiic, 200*1000);//200*1000=200kHz
  
	//=======针对5642，init中暂时只做mode structure的初始化，不配置sensor，电源、使能等操作全部在set_mode中配置========
	__inf("GC0308 csi_0_dev_init......\n");

	//填写本设备支持的模式
	csi_mode_all.number = 2;//所支持模式数量
	//这些设置都是指输出的数据参数，为了传递给显示或者编码时的帧参数
	//---------------only csi0 mode--------------------------
	//--------------------------------------------------------------------------------------------------------------
	//640*480@25#yuv420
	csi_mode_all.csi_mode[0].color_format = PIXEL_YUV420;
	csi_mode_all.csi_mode[0].component_seq = YUV_SEQ_UVUV;
	csi_mode_all.csi_mode[0].store_mode = YUV_MOD_UV_NON_MB_COMBINED;
	csi_mode_all.csi_mode[0].size.width = 640;
	csi_mode_all.csi_mode[0].size.height = 448;//480;此处修改为448，mp旋转要求
	csi_mode_all.csi_mode[0].frame_rate = 30000;
	csi_mode_all.csi_mode[0].frame_period = 33333;
	csi_mode_all.csi_mode[0].color_space = BT601;
	csi_mode_all.csi_mode[0].csi_buf_scrab_mode = CSI0_FULL;
	
	//=========================for pc cam=======================================
	//640*480@30#RAW//tmp change for pc cam csi0
	csi_mode_all.csi_mode[1].color_format = PIXEL_YUV422;//格式
	csi_mode_all.csi_mode[1].component_seq = YUV_SEQ_YUYV;//排列顺序
	csi_mode_all.csi_mode[1].store_mode = YUV_MOD_INTERLEAVED;//存储格式
	csi_mode_all.csi_mode[1].size.width = 640;//宽
	csi_mode_all.csi_mode[1].size.height = 480;//高
	csi_mode_all.csi_mode[1].frame_rate = 30000;//帧率，单位Hz
	csi_mode_all.csi_mode[1].frame_period = 33333;//帧长（=1/帧率，单位us）
	csi_mode_all.csi_mode[1].color_space = BT601;//色彩空间
	csi_mode_all.csi_mode[1].csi_buf_scrab_mode = CSI0_FULL;
	
	csi_clk_off();
	csi_power_off();
	esKRNL_TimeDly(1);
	
	csi_clk_on();
	csi_power_on();
	esKRNL_TimeDly(1);
	
	csi_clk_on();
	
	//-----------------------------------------------------------------------------------------------------------
	//配置设备的初始化设置
	// Debug sensor ID
	{
		__u8 reg_value ;
		__s32 ret ;
		ret = iic_read_8_8(fiic,da,0x00,&reg_value);	// read reg value 0x00(0X9b) to debug whether sensor is ready or not
		eLIBs_printf("ret=%d gc0308 sensor id is:%x\n",ret,reg_value);

	}	

    reg_table = reg_init;
	reg_table_len = sizeof(reg_init);
	block_write(fiic,da,reg_table,reg_table_len);

	csi_dev_set_mode(0);//不要忘记设置一个默认模式

	
	return EPDK_OK;
}

__s32  csi_dev_exit(void)
{
	__inf("GC0308 csi_dev_exit......\n");
	csi_clk_off();
	csi_power_off();

	return EPDK_OK;
}

//设备color effect设置函数
__s32 csi_dev_set_color_effect(__csi_color_effect_t color_effect)
{
    __u8 *reg_table;
    __u32 reg_table_len;
	
    switch (color_effect){
        case CSI_COLOR_EFFECT_NORMAL:{
            reg_table = reg_color_effect_normal;
            reg_table_len = sizeof(reg_color_effect_normal);
            break;
        }
        case CSI_COLOR_EFFECT_GRAYSCALE:{
            reg_table = reg_color_effect_grayscale;
            reg_table_len = sizeof(reg_color_effect_grayscale);
            break;
        }
        case CSI_COLOR_EFFECT_COLORINV:{
            reg_table = reg_color_effect_colorinv;
            reg_table_len = sizeof(reg_color_effect_colorinv);
            break;
        }
        case CSI_COLOR_EFFECT_SEPIA:{
            reg_table = reg_color_effect_sepia;
            reg_table_len = sizeof(reg_color_effect_sepia);
            break;
        }
        case CSI_COLOR_EFFECT_SEPIAGREEN:{
            reg_table = reg_color_effect_sepiagreen;
            reg_table_len = sizeof(reg_color_effect_sepiagreen);
            break;
        }
        case CSI_COLOR_EFFECT_SEPIABLUE:{
            reg_table = reg_color_effect_sepiablue;
            reg_table_len = sizeof(reg_color_effect_sepiablue);
            break;
        }
        case CSI_COLOR_EFFECT_SEPIARED:{
            reg_table = reg_color_effect_sepiared;
            reg_table_len = sizeof(reg_color_effect_sepiared);
            break;
        }
        case CSI_COLOR_EFFECT_SEPIAYELLOW:{
            reg_table = reg_color_effect_sepiayellow;
            reg_table_len = sizeof(reg_color_effect_sepiayellow);
            break;
        }
    }
	
	return EPDK_OK;
}
//设备awb设置函数
__s32 csi_dev_set_awb(__csi_awb_t awb)
{
    __u32 i = 0;
    __u8 *reg_table;
    __u32 reg_table_len;
	
    switch (awb){
        case CSI_AWB_AUTO:{
            reg_table = reg_awb_auto;
            reg_table_len = sizeof(reg_awb_auto);
            break;
        }
        case CSI_AWB_DAYLIGHT:{
            reg_table = reg_awb_daylight;
            reg_table_len = sizeof(reg_awb_daylight);
            break;
        }
        case CSI_AWB_FLUORESCENT:{
            reg_table = reg_awb_fluorescent;
            reg_table_len = sizeof(reg_awb_fluorescent);
            break;
        }
        case CSI_AWB_CLOUDY:{
            reg_table = reg_awb_cloudy;
            reg_table_len = sizeof(reg_awb_cloudy);
            break;
        }
        case CSI_AWB_TUNGSTEN:{
            reg_table = reg_awb_tungsten;
            reg_table_len = sizeof(reg_awb_tungsten);
            break;
        }
    }
	
	return EPDK_OK;
}
//设备ae设置函数
__s32 csi_dev_set_ae(__csi_ae_t ae)
{
    __u32 i = 0;
    __u8 *reg_table;
    __u32 reg_table_len;
	
    switch (ae){
        case CSI_AE_N3:{
            reg_table = reg_ae_n3;
            reg_table_len = sizeof(reg_ae_n3);
            break;
        }
        case CSI_AE_N2:{
            reg_table = reg_ae_n2;
            reg_table_len = sizeof(reg_ae_n2);
            break;
        }
        case CSI_AE_N1:{
            reg_table = reg_ae_n1;
            reg_table_len = sizeof(reg_ae_n1);
            break;
        }
        case CSI_AE_0:{
            reg_table = reg_ae_0;
            reg_table_len = sizeof(reg_ae_0);
            break;
        }
        case CSI_AE_P1:{
            reg_table = reg_ae_p1;
            reg_table_len = sizeof(reg_ae_p1);
            break;
        }
        case CSI_AE_P2:{
            reg_table = reg_ae_p2;
            reg_table_len = sizeof(reg_ae_p2);
            break;
        }
        case CSI_AE_P3:{
            reg_table = reg_ae_p3;
            reg_table_len = sizeof(reg_ae_p3);
            break;
        }
    }
	
	return EPDK_OK;
}

//设备bright设置函数
__s32 csi_dev_set_bright(__csi_bright_t bright)
{
	/*__u8 *reg_table;//根据sensor的iic宽度而定__u8还是__u16或其他
	__u32 reg_table_len;
	
	switch (bright){
		case CSI_BRIGHT_N3:{
			reg_table = reg_bright_n3;
			reg_table_len = sizeof(reg_bright_n3);
			break;
		}
		case CSI_BRIGHT_N2:{
			reg_table = reg_bright_n2;
			reg_table_len = sizeof(reg_bright_n2);
			break;
		}
		case CSI_BRIGHT_N1:{
			reg_table = reg_bright_n1;
			reg_table_len = sizeof(reg_bright_n1);
			break;
		}
		case CSI_BRIGHT_0:{
			reg_table = reg_bright_0;
			reg_table_len = sizeof(reg_bright_0);
			break;
		}
		case CSI_BRIGHT_P1:{
			reg_table = reg_bright_p1;
			reg_table_len = sizeof(reg_bright_p1);
			break;
		}
		case CSI_BRIGHT_P2:{
			reg_table = reg_bright_p2;
			reg_table_len = sizeof(reg_bright_p2);
			break;
		}
		case CSI_BRIGHT_P3:{
			reg_table = reg_bright_p3;
			reg_table_len = sizeof(reg_bright_p3);
			break;
		}
	}
	block_write(fiic,da,reg_table,reg_table_len);	*/
	return EPDK_OK;
}

//设备contrast设置函数
__s32 csi_dev_set_contrast(__csi_contrast_t contrast)
{
/*
	//__u32 i = 0;
	__u8 *reg_table;//根据sensor的iic宽度而定__u8还是__u16或其他
	__u32 reg_table_len;
	
	switch (contrast){
		case CSI_CONTRAST_N3:{
			reg_table = reg_contrast_n3;
			reg_table_len = sizeof(reg_contrast_n3);
			break;
		}
		case CSI_CONTRAST_N2:{
			reg_table = reg_contrast_n2;
			reg_table_len = sizeof(reg_contrast_n2);
			break;
		}
		case CSI_CONTRAST_N1:{
			reg_table = reg_contrast_n1;
			reg_table_len = sizeof(reg_contrast_n1);
			break;
		}
		case CSI_CONTRAST_0:{
			reg_table = reg_contrast_0;
			reg_table_len = sizeof(reg_contrast_0);
			break;
		}
		case CSI_CONTRAST_P1:{
			reg_table = reg_contrast_p1;
			reg_table_len = sizeof(reg_contrast_p1);
			break;
		}
		case CSI_CONTRAST_P2:{
			reg_table = reg_contrast_p2;
			reg_table_len = sizeof(reg_contrast_p2);
			break;
		}
		case CSI_CONTRAST_P3:{
			reg_table = reg_contrast_p3;
			reg_table_len = sizeof(reg_contrast_p3);
			break;
		}
	}
	block_write(fiic,da,reg_table,reg_table_len);
*/
	return EPDK_OK;
}


//设备band设置函数
__s32 csi_dev_set_band(__csi_band_t band)
{
	return EPDK_OK;
}

#endif

