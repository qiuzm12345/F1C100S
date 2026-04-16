//*****************************************************************************
//  All Winner Micro, All Right Reserved. 2006-2013 Copyright (c)
//
//  File name   :        di.c
//
//  Description :  de-interlacr registers and interface functions define
//     
//  History     :
//                2013/10/21      Vito       v0.1    Initial version for aw1663
//******************************************************************************

#include "di_i.h"
#include "di.h"

#define MAX_SIZE_IN_HORIZONAL	736
#define MAX_SIZE_IN_VERTICAL	288
#define PIXELS_PER_WORLD		16		/* 对于 flag memory 每个pixel 用两个bit  来表示，因此一个word 能表示16 个pixel 的信息*/

static volatile __di_reg_t *di_dev;	//Hardware register
static volatile __di_reg_t di_reg;  //Software register

//#define 	DEBUG_PRINT_REG

typedef struct __DI_MODULE_S
{
	__di_init_para_t init_para ;
	__u32 Src_Ps ;
	void* pflag_addr ;

	__hdle  		di_ahbclk;
    __hdle  		di_sdramclk;
    __hdle  		di_mclk;

}__DI_MODULE_t;

static __DI_MODULE_t* di_ctl ;


//*********************************************************************************************
// function         : DI_Set_Reg_Base(__u32 base)
// description      : Set DIT register base
// parameters       :
//                 	  base  <register base>
// return           : 0
//***********************************************************************************************
__s32 DI_Set_Reg_Base(__u32 base)
{
	di_dev = (__di_reg_t *)base;

	return 0;
}

//*********************************************************************************************
// function         : DI_Get_Reg_Base(void)
// description      : Get DIT register base
// parameters       :
// return           : reg base
//***********************************************************************************************
__u32 DI_Get_Reg_Base(void)
{
	__u32 ret = 0;
	
	ret = (__u32)di_dev;
	
	return ret;
}

//*********************************************************************************************
// function         : DI_isr(void)
// description      : stop di process and clear int status register
// parameters       :
// return           : 0
//***********************************************************************************************
static __bool DI_isr( void* pArg)
{
	if(di_dev->status.bits.finish_sts)
	{
		__inf("DI finish isr comming .........\n");
		di_dev->status.bits.finish_sts = 1 ;	// clear int finish status
		di_ctl->init_para.di_finish();
	}
	return 0;

}
//*********************************************************************************************
// function         : DI_Init(void)
// description      : Set DIT initial register
// parameters       :
// return           : 0
//***********************************************************************************************
__s32 DI_Init( __di_init_para_t* para)
{
	di_ctl = (__DI_MODULE_t*)esMEMS_Malloc(0,sizeof(__DI_MODULE_t));
	if(!di_ctl)
	{
		__wrn("malloc fail...........\n");
		goto __err ;
	}
	eLIBs_memset( (void*)di_ctl, 0, sizeof(__DI_MODULE_t));
	eLIBs_memcpy( (void*)(&di_ctl->init_para), (void*)para, sizeof(__di_init_para_t));
	
	di_ctl->di_ahbclk = esCLK_OpenMclk(CSP_CCM_MOD_CLK_AHB_DEINTERLACE);
    if(!di_ctl->di_ahbclk)
    {
   	 	__log("open di_ctl->di_ahbclk fail...........\n");
        goto __err ;
    }
    di_ctl->di_sdramclk = esCLK_OpenMclk(CSP_CCM_MOD_CLK_SDRAM_DEINTERLACE);
	//*((volatile __u32*)(0xf1c20100)) |= 1<<2 ; 
    if(!di_ctl->di_sdramclk)
    {
       	__log("open di_ctl->di_sdramclk fail...........\n");
        goto __err ;
    }
 	di_ctl->di_mclk = esCLK_OpenMclk(CSP_CCM_MOD_CLK_DEINTERLACE);
    if(!di_ctl->di_mclk)
    {
        __log("open di_ctl->di_mclk fail...........\n");
        goto __err ;
    }
	esCLK_MclkReset(di_ctl->di_mclk,0);

	//output clock set to 297000000
	esCLK_SetMclkSrc(di_ctl->di_mclk,CSP_CCM_SYS_CLK_VIDEO_PLL_1X);
	esCLK_SetMclkDiv(di_ctl->di_mclk,0x0b);
    esCLK_MclkOnOff(di_ctl->di_ahbclk, CLK_ON);
    esCLK_MclkOnOff(di_ctl->di_sdramclk, CLK_ON);
	esCLK_MclkReset(di_ctl->di_mclk,0);
    esCLK_MclkOnOff(di_ctl->di_mclk, CLK_ON);
	
	DI_Set_Reg_Base(para->di_base);
	di_reg.para.dwval = 0x100a0614;//0x050a0609 (tvin use 0x100a0614 , local video 0x050a0609 );	//default parameters
	di_dev->para.dwval = di_reg.para.dwval ;
	di_reg.intr.dwval = 0;	//dont use interrupt

	// reset di module 
	di_dev->ctrl.bits.reset = 1;
	while(di_dev->ctrl.bits.reset);
	
	//enable de-interlacing finish interrupt
	di_reg.intr.bits.int_en = 1;

	esINT_InsISR(INTC_IRQNO_DEINTERLACE, DI_isr, NULL);
	esINT_EnableINT(INTC_IRQNO_DEINTERLACE);

	return 0;
__err:
	if(di_ctl)
	{
		esMEMS_Mfree(0,di_ctl);
		di_ctl = NULL ;
	}
	return -1;

}
//*********************************************************************************************
// function         : DI_unInit(void)
// description      : Set DIT initial register
// parameters       :
// return           : 0
//***********************************************************************************************
__s32 DI_unInit( void)
{
	if(!di_ctl)
	{
		return 0 ;
	}

	esINT_UniISR(INTC_IRQNO_DEINTERLACE, NULL);
	esINT_DisableINT(INTC_IRQNO_DEINTERLACE);
    esCLK_MclkOnOff(di_ctl->di_ahbclk, CLK_OFF);
	esCLK_CloseMclk(di_ctl->di_ahbclk);
    esCLK_MclkOnOff(di_ctl->di_sdramclk, CLK_OFF);
	esCLK_CloseMclk(di_ctl->di_sdramclk);
	esCLK_MclkReset(di_ctl->di_mclk,1);
    esCLK_MclkOnOff(di_ctl->di_mclk, CLK_OFF);
	esCLK_CloseMclk(di_ctl->di_mclk);
	eLIBs_memset((void*)di_ctl,0,sizeof(__DI_MODULE_t));
	esMEMS_Mfree(0,(void*)di_ctl);
	di_ctl = NULL; 
	return 0;

}

//*********************************************************************************************  
// function         : DI_Set_Fb_Addr(__scal_buf_addr_t *cur_frame_buf, __scal_buf_addr_t *pre_frame_buf, __scal_buf_addr_t *out_frame_buf)
// description      : DIT Source buffer, Output buffer address setting
// parameters       :                                                                            
//                 	  cur_frame_buf	<current frame source buffer start address>
//                 	  pre_frame_buf <pre-frame source buffer start address>
//					  out_frame_buf <de-interlaced output frame buffer start address>	      
// return           : 0                                                                           
// note				: All source buffer address are source buffer, but not the display start address              		                                                                         
//***********************************************************************************************
__s32 DI_Set_Fb_Addr(__di_buf_addr_t *cur_frame_buf, __di_buf_addr_t *pre_frame_buf, __di_buf_addr_t *out_frame_buf)
{
	di_reg.curadd0.dwval = ((__u32)(esMEMS_VA2PA((void*)cur_frame_buf->ch0_addr))) & 0xfffffffc;
	di_reg.curadd1.dwval = ((__u32)(esMEMS_VA2PA((void*)cur_frame_buf->ch1_addr))) & 0xfffffffc;
	di_reg.preadd0.dwval = ((__u32)(esMEMS_VA2PA((void*)pre_frame_buf->ch0_addr))) & 0xfffffffc;
	di_reg.preadd1.dwval = ((__u32)(esMEMS_VA2PA((void*)pre_frame_buf->ch1_addr))) & 0xfffffffc;	
	di_reg.outadd0.dwval = ((__u32)(esMEMS_VA2PA((void*)out_frame_buf->ch0_addr))) & 0xfffffffc;		
	di_reg.outadd1.dwval = ((__u32)(esMEMS_VA2PA((void*)out_frame_buf->ch1_addr))) & 0xfffffffc;
	
	return 0;
}

//*********************************************************************************************  
// function         : DI_Set_Config_Src(__u32 src_width, __u32 src_height, __scal_src_type_t *type)
// description      : DIT Source framebuffer size and format setting
// parameters       :                                                                            
//                 	  src_width	<source frame buffer width>
//                 	  src_height <source frame buffer height>
//					  type <source frame buffer format>	      
// return           : 0                                                                           
// note				: Src_width must be 2 pixel aligned
//					  src_height must be 4 pixel aligned             
//					  type->byte_seq must be 0; 		                                                                         
//***********************************************************************************************
__s32 DI_Set_Config_Src(__u32 src_width, __u32 src_height, __di_src_type_t *type)
{
	__u32 src_width_lmt, src_height_lmt;
	
	src_width_lmt = src_width & 0xfffffffe;
	src_height_lmt = src_height & 0xfffffffc;
	di_reg.size.bits.width = src_width_lmt - 1;
	di_reg.size.bits.height = src_height_lmt - 1;
	
	di_reg.fmt.bits.fmt = ((type->mod==DI_NON_MB_UVCOMBINE)?0:1);
	di_reg.fmt.bits.ps_rev = 0;	//default input ps equal to output ps
	
	if(type->mod == DI_NON_MB_UVCOMBINE)
	{
		di_reg.inls0.bits.ls = (src_width+0x3)>>2;		//(word) 4 byte 
		di_reg.inls1.bits.ls = ((src_width>>1)+0x1)>>1;	//(word) 4 byte
	}
	else if(type->mod == DI_MB_UVCOMBINE)
	{
		di_reg.inls0.bits.ls = ((((src_width+0x1f)>>5)<<5)-0x1f)<<0x3;	//32 byte
		di_reg.inls1.bits.ls = (((((src_width>>1)+0xf)>>4)<<5)-0x1f)<<0x3;	//32 byte
	}
	
	//set output linestirde
	di_reg.outls0.bits.ls = (src_width+0x3)>>2;		// (word) 4byte 
	di_reg.outls1.bits.ls = ((src_width>>1)+0x1)>>1;	// (word)4 byte
	
	di_ctl->Src_Ps = type->ps;
	return 0;
}

//*********************************************************************************************
// function         : DI_Get_Output_Info(__u32 *stride0, __u32 *stride1, __scal_src_type_t *type)
// description      : Get DIT output buffer 
// parameters       :
// return           : 0
// note             : Size of output frame is the same as source one
//***********************************************************************************************
__s32 DI_Get_Output_Info(__u32 *stride0, __u32 *stride1, __di_src_type_t *type)
{
	*stride0 = di_reg.outls0.bits.ls;
	*stride1 = di_reg.outls1.bits.ls;
	type->mod = DI_NON_MB_UVCOMBINE;
	type->ps = di_ctl->Src_Ps;
	
	return 0;
}

//*********************************************************************************************
// function         : DI_Start(void)
// description      : Start one frame de-interlacing
// parameters       :
// return           : 0
//***********************************************************************************************
__s32 DI_Start(void)
{
	//write register
	eLIBs_memcpy((void*)di_dev, (void*)(&di_reg), sizeof(__di_reg_t)-4);
#ifdef DEBUG_PRINT_REG
	{
		__u32 i;
		__u32* reg_base = (__u32*)di_dev ;
		for( i=0; i<sizeof(__di_reg_t)/4;i++ )
		{
			__log("di reg[%d]=%x\n",i,*(reg_base+i));
		}
	}
#endif
#if 0
	{
		__u32 debug = 0x55 ;;
		while(debug==0x55)
			;
	}
#endif
	//write start register
	di_dev->ctrl.bits.start = 1;
	di_ctl->init_para.di_begin();

	return 0;
}

//*********************************************************************************************
// function         : DI_Get_Status(void)
// description      : Get DIT status
// parameters       :
// return           : 0---OK
//					  -1---FAIL
//***********************************************************************************************
__s32 DI_Get_Status(void)
{
	__u32 status = 0;
	status = di_dev->status.bits.finish_sts;
	
	if(status == 1)
	{
		di_dev->status.bits.finish_sts = 1;		//clear stauts
		return 0;
	}
	else
	{
		di_dev->ctrl.bits.reset = 1;	//reset module
		return -1;
	}
}
//*********************************************************************************************
// function         : DI_init_flag_addr(void)
// description      :malloc memory size for flag address
// parameters       :
// return           : 0---OK
//					  -1---FAIL
//***********************************************************************************************
__s32 DI_init_flag_addr(void)
{
	di_ctl->pflag_addr = esMEMS_Palloc( (MAX_SIZE_IN_HORIZONAL*MAX_SIZE_IN_VERTICAL/4 + 1023)>>10, 0);
	if( !di_ctl->pflag_addr )
	{
		__err("palloc memory for DI flag addr fail\n");
		return -1 ;
	}
	eLIBs_memset((void*)di_ctl->pflag_addr,0x00,((MAX_SIZE_IN_HORIZONAL*MAX_SIZE_IN_VERTICAL/4 + 1023)>>10)<<10);
	eLIBs_FlushDCacheRegion((void*)di_ctl->pflag_addr,((MAX_SIZE_IN_HORIZONAL*MAX_SIZE_IN_VERTICAL/4 + 1023)>>10)<<10);
	di_reg.flagls.bits.ls = MAX_SIZE_IN_HORIZONAL/PIXELS_PER_WORLD;
	di_reg.flagadd.dwval = ((__u32)(esMEMS_VA2PA((void*)di_ctl->pflag_addr)));

	return 0 ;
}
//*********************************************************************************************
// function         : DI_deinit_flag_addr(void)
// description      :free memory size of flag address
// parameters       :
// return           : 0---OK
//					  -1---FAIL
//***********************************************************************************************
__s32 DI_deinit_flag_addr(void)
{
	if(di_ctl->pflag_addr)
	{
		esMEMS_Pfree(di_ctl->pflag_addr,( MAX_SIZE_IN_HORIZONAL*MAX_SIZE_IN_VERTICAL/4 + 1023)>>10);
		di_ctl->pflag_addr = NULL ;
	}
	return 0 ;
}


