//*****************************************************************************
//  All Winner Micro, All Right Reserved. 2006-2011 Copyright (c)
//
//  File name   :        de_fe.c
//
//  Description :  display engine scaler base functions implement for aw1619
//     
//  History     :
//                2010/06/26      zchmin       v0.1    Initial version for aw1617
//                2010/10/25      vito		   v0.2	   aw1619 Initial version  
//				  2011/01/17	  vito		   v0.3    aw1619 modify version 
//******************************************************************************



#include "de_fe.h"

static __u32 de_scal_ch0_offset;
static __u32 de_scal_ch1_offset;
static __u32 de_scal_ch2_offset;

static volatile __de_scal_dev_t *scal_dev[2];


//*********************************************************************************************
// function         : DE_SCAL_Set_Reg_Base(__u8 sel, __u32 base)
// description      : set scale reg base
// parameters       :
//                 		sel <scaler select>
//                 		base  <reg base>
// return           : 
//               success
//***********************************************************************************************
__s32 DE_SCAL_Set_Reg_Base(__u8 sel, __u32 base)
{
	scal_dev[sel] = (__de_scal_dev_t *)base;

	return 0;
}

//*********************************************************************************************
// function         : DE_SCAL_Get_Reg_Base(__u8 sel)
// description      : get scale reg base
// parameters       :
//                 		sel <scaler select>
// return           : 
//               reg base
//***********************************************************************************************
__u32 DE_SCAL_Get_Reg_Base(__u8 sel)
{
	__u32 ret = 0;
	
	ret = (__u32)(scal_dev[sel]);
	
	return ret;
}

//*********************************************************************************************
// function         : DE_SCAL_Config_Src(__u8 sel, __scal_buf_addr_t *addr, __scal_src_size_t *size,
//                                       __scal_src_type_t *type, __u8 field, __u8 dien)
// description      : scaler source concerning parameter configure
// parameters       :
//                 		sel <scaler select>
//                 		addr		<frame buffer address for 3 channel, 32 bit absolute address>
//                 		size 	<scale region define,  src size, offset, scal size>
//                 		type 	<src data type, include byte sequence, mode, format, pixel sequence>
//                	 	field	<input frame/field data get>
//						dien	<de-interlaced enable> disable in aw1619
// return           : 
//               success
//***********************************************************************************************
__s32 DE_SCAL_Config_Src(__u8 sel, __scal_buf_addr_t *addr, __scal_src_size_t *size,
                         __scal_src_type_t *type, __u8 field, __u8 dien)

{
    __u8 w_shift, h_shift;
	__u32 image_w0, image_w1;
	__u32 x_off0, y_off0, x_off1, y_off1;
	__u32 in_w0, in_h0, in_w1;


	image_w0 = size->src_width;
	in_w0 = size->scal_width;
	in_h0 = size->scal_height;
	x_off0 = size->x_off;
	y_off0 = (field) ? (size->y_off & 0xfffffffe) : size->y_off;  //scan mod enable , odd dy un-support

	//size vs format
	if(sel == 0)   //scaler 0
	{
		if(type->fmt == DE_SCAL_INYUV422 || type->fmt == DE_SCAL_INYUV420)
		{
		    w_shift = 1;
		    image_w0 &= 0xfffffffe;
		    in_w0 &= 0xfffffffe;
		    x_off0 &= 0xfffffffe;
			image_w1 = (image_w0 + 0x1)>>w_shift;
			in_w1 = (in_w0 + 0x1)>>w_shift;
			x_off1 = (x_off0)>>w_shift;
		}
		else if(type->fmt == DE_SCAL_INYUV411)
		{
		    w_shift = 2;
		    image_w0 &= 0xfffffffc;
		    in_w0 &= 0xfffffffc;
		    x_off0 &= 0xfffffffc;
			image_w1 = (image_w0 + 0x3)>>w_shift;
			in_w1 = (in_w0 + 0x3)>>w_shift;
			x_off1 = (x_off0)>>w_shift;
		}
		else
		{
		    w_shift = 0;
			image_w1 = image_w0;
			in_w1 = in_w0;
			x_off1 = x_off0;
		}
		if(type->fmt == DE_SCAL_INYUV420 || type->fmt == DE_SCAL_INCSIRGB)
		{
		    h_shift = 1;
		    in_h0 &= (0xfffffffe<<field);
		    y_off0 &= (0xfffffffe<<field);
			y_off1 = (y_off0)>>h_shift;
		}
		else
		{
			h_shift = 0;
			in_h0 &= (0xffffffff<<field);
		    y_off0 &= (0xffffffff<<field);;
			y_off1 = y_off0;
		}
	}
	else		   //scaler 1 , actually same as scaler0 for aw1619
	{
		if(type->fmt == DE_SCAL_INYUV422 || type->fmt == DE_SCAL_INYUV420)
		{
		    w_shift = 1;
		    image_w0 &= 0xfffffffe;
		    in_w0 &= 0xfffffffe;
		    x_off0 &= 0xfffffffe;
			image_w1 = (image_w0 + 0x1)>>w_shift;
			in_w1 = (in_w0 + 0x1)>>w_shift;
			x_off1 = (x_off0)>>w_shift;
		}
		else if(type->fmt == DE_SCAL_INYUV411)
		{
		    w_shift = 2;
		    image_w0 &= 0xfffffffc;
		    in_w0 &= 0xfffffffc;
		    x_off0 &= 0xfffffffc;
			image_w1 = (image_w0 + 0x3)>>w_shift;
			in_w1 = (in_w0 + 0x3)>>w_shift;
			x_off1 = (x_off0)>>w_shift;
		}
		else
		{
		    w_shift = 0;
			image_w1 = image_w0;
			in_w1 = in_w0;
			x_off1 = x_off0;
		}
		if(type->fmt == DE_SCAL_INYUV420 || type->fmt == DE_SCAL_INCSIRGB)
		{
		    h_shift = 1;
		    in_h0 &= (0xfffffffe<<field);
		    y_off0 &= (0xfffffffe<<field);
			y_off1 = (y_off0)>>h_shift;
		}
		else
		{
			h_shift = 0;
			in_h0 &= (0xffffffff<<field);
		    y_off0 &= (0xffffffff<<field);
			y_off1 = y_off0;
		}
	}
		
	//size vs mode
	if(type->mod == DE_SCAL_PLANNAR)
	{
	    scal_dev[sel] ->stride[0] = image_w0;
		scal_dev[sel] ->stride[1] = image_w1;
		scal_dev[sel] ->stride[2] = image_w1;

        de_scal_ch0_offset = image_w0 * y_off0 + x_off0;
        de_scal_ch1_offset = image_w1 * y_off1 + x_off1;
        de_scal_ch2_offset = image_w1 * y_off1 + x_off1;
        
		scal_dev[sel] ->buf_addr[0] = addr->ch0_addr+ de_scal_ch0_offset;
		scal_dev[sel] ->buf_addr[1] = addr->ch1_addr+ de_scal_ch1_offset;
		scal_dev[sel] ->buf_addr[2] = addr->ch2_addr+ de_scal_ch2_offset;
	}
	else if(type->mod == DE_SCAL_INTER_LEAVED)
	{
	    scal_dev[sel] ->stride[0] = image_w0<<(0x2 - w_shift);
		scal_dev[sel] ->stride[1] = 0x0;
		scal_dev[sel] ->stride[2] = 0x0;

        de_scal_ch0_offset = ((image_w0 * y_off0 + x_off0)<<(0x2 - w_shift));
        de_scal_ch1_offset = 0x0;
        de_scal_ch2_offset = 0x0;
        
		scal_dev[sel] ->buf_addr[0] = addr->ch0_addr+ de_scal_ch0_offset;
		scal_dev[sel] ->buf_addr[1] = addr->ch1_addr;
		scal_dev[sel] ->buf_addr[2] = addr->ch2_addr;
	}
	else if(type->mod == DE_SCAL_UVCOMBINED)
	{
	    scal_dev[sel] ->stride[0] = image_w0;
		scal_dev[sel] ->stride[1] = image_w1<<1;
		scal_dev[sel] ->stride[2] = 0x0;

        de_scal_ch0_offset = image_w0 * y_off0 + x_off0;
        de_scal_ch1_offset = (((image_w1) * (y_off1) + (x_off1))<<1);
        de_scal_ch2_offset = 0x0;
        
		scal_dev[sel] ->buf_addr[0] = addr->ch0_addr+ de_scal_ch0_offset;
		scal_dev[sel] ->buf_addr[1] = addr->ch1_addr+ de_scal_ch1_offset;
		scal_dev[sel] ->buf_addr[2] = addr->ch2_addr;
	}
	else if(type->mod == DE_SCAL_PLANNARMB)
	{
	    image_w0 = (image_w0 + 0xf)&0xfff0;
        image_w1 = (image_w1 + (0xf>>w_shift)) & (~(0xf>>w_shift));
		
        //block offset
        scal_dev[sel] ->mb_off[0].xoffset0 = (x_off0 & 0x0f);
        scal_dev[sel] ->mb_off[0].yoffset0 = (y_off0 & 0x0f);
        scal_dev[sel] ->mb_off[0].xoffset1 = (((x_off0 & 0x0f) & (0x0f)) + in_w0 + 0x0f) & 0x0f;
        scal_dev[sel] ->mb_off[1].xoffset0 = ((x_off1)&(0x0f>>w_shift));
        scal_dev[sel] ->mb_off[1].yoffset0 = ((y_off1)&(0x0f>>h_shift));
        scal_dev[sel] ->mb_off[1].xoffset1 = ((((x_off1)&(0x0f>>w_shift)) & (0x0f>>w_shift)) + (in_w1) + (0x0f>>w_shift))&(0x0f>>w_shift);
		scal_dev[sel] ->mb_off[2].xoffset0 = scal_dev[sel] ->mb_off[1].xoffset0;
		scal_dev[sel] ->mb_off[2].yoffset0 = scal_dev[sel] ->mb_off[1].yoffset0;
		scal_dev[sel] ->mb_off[2].xoffset1 = scal_dev[sel] ->mb_off[1].xoffset1;

		scal_dev[sel] ->stride[0] = (image_w0 - 0xf)<<4;
		scal_dev[sel] ->stride[1] = ((image_w1) <<(0x04-h_shift)) - ((0xf>>h_shift)<<(0x04-w_shift));
		scal_dev[sel] ->stride[2] = scal_dev[sel] ->stride[1];

        de_scal_ch0_offset = ((image_w0 + 0x0f)&0xfff0) * (y_off0&0xfff0) + ((y_off0&0x00f)<<4) + ((x_off0&0xff0)<<4);
        de_scal_ch1_offset = (((image_w1) + (0x0f>>w_shift)) &(0xfff0>>w_shift)) * ((y_off1) & (0xfff0>>h_shift)) + 
                             ((((y_off1) & (0x00f>>h_shift))<<(0x4 - w_shift))) + (((x_off1) & (0xfff0>>w_shift))<<(0x4 - h_shift));
        de_scal_ch2_offset = de_scal_ch1_offset;
        
		scal_dev[sel] ->buf_addr[0] = addr->ch0_addr+ de_scal_ch0_offset;
		scal_dev[sel] ->buf_addr[1] = addr->ch1_addr+ de_scal_ch1_offset;
		scal_dev[sel] ->buf_addr[2] = addr->ch2_addr+ de_scal_ch2_offset;
	}
	else if(type->mod == DE_SCAL_UVCOMBINEDMB)		
	{
	    image_w0 = (image_w0 + 0x1f)&0xffffffe0;
		image_w1 = (image_w1 + 0x0f)&0xfffffff0;
		//block offset
		scal_dev[sel] ->mb_off[0].xoffset0 = (x_off0 & 0x1f);
        scal_dev[sel] ->mb_off[0].yoffset0 = (y_off0 & 0x1f);
		scal_dev[sel] ->mb_off[0].xoffset1 = (((x_off0 & 0x1f) & 0x1f) + in_w0 + 0x1f) &0x1f;
		scal_dev[sel] ->mb_off[1].xoffset0 = (((x_off1)<<1)&0x1f);
        scal_dev[sel] ->mb_off[1].yoffset0 = ((y_off1)&0x1f);
        scal_dev[sel] ->mb_off[1].xoffset1 = (((((x_off1)<<1)&0x1f) & 0x1e) + ((in_w1)<<1) + 0x1f) & 0x1f; 

		scal_dev[sel] ->stride[0] = (((image_w0 + 0x1f)&0xffe0) - 0x1f)<<0x05;
        scal_dev[sel] ->stride[1] = (((((image_w1)<<1)+0x1f)&0xffe0) - 0x1f) << 0x05;
        scal_dev[sel] ->stride[2] = 0x00;

        de_scal_ch0_offset = ((image_w0 + 0x1f) &0xffe0) * (y_off0& 0xffe0) + ((y_off0& 0x01f)<<5) + ((x_off0& 0xffe0)<<5);
        de_scal_ch1_offset = (((image_w1<< 0x01)+0x1f)&0xffe0) * ((y_off1) & 0xffe0) + (((y_off1) & 0x01f)<<5) + (((x_off1<<0x01) & 0xffe0)<<5);
        de_scal_ch2_offset = 0x0;
		scal_dev[sel] ->buf_addr[0] = addr->ch0_addr+ de_scal_ch0_offset;
        scal_dev[sel] ->buf_addr[1] = addr->ch1_addr+ de_scal_ch1_offset;
        scal_dev[sel] ->buf_addr[2] = 0x0; 
	}
	
	scal_dev[sel] ->input_fmt.byte_seq = type->byte_seq;
	scal_dev[sel] ->input_fmt.data_mod = type->mod;
	scal_dev[sel] ->input_fmt.data_fmt = type->fmt;
	scal_dev[sel] ->input_fmt.data_ps = type->ps;

	scal_dev[sel] ->ch0_in_size.width = in_w0 - 1;
	scal_dev[sel] ->ch0_in_size.height = in_h0 - 1;
//	scal_dev[sel] ->ch12_in_size.width = in_w1 - 1;
//	scal_dev[sel] ->ch12_in_size.height = in_h1 - 1;

	
    return 0;
}


//*********************************************************************************************
// function         : DE_SCAL_Set_Fb_Addr(__u8 sel, __scal_buf_addr_t *addr)
// description      : scaler change frame buffer address, only change start address parameters
// parameters       :
//                 		sel <scaler select>
//                 		addr  <frame buffer address for 3 channel, 32 bit absolute address>
// return           : 
//               success
//***********************************************************************************************
__s32 DE_SCAL_Set_Fb_Addr(__u8 sel, __scal_buf_addr_t *addr)

{
    scal_dev[sel] ->buf_addr[0] = addr->ch0_addr+ de_scal_ch0_offset;
    scal_dev[sel] ->buf_addr[1] = addr->ch1_addr+ de_scal_ch1_offset;
    scal_dev[sel] ->buf_addr[2] = addr->ch2_addr+ de_scal_ch2_offset; 
	
    return 0;
}

//**********************************************************************************
// function         : DE_SCAL_Set_Filter_Coeff(__u8 sel, __u8 dir, __u8 ch_num, __u32 fir_coef_addr, __u32 init_phase)
// description   : display engine front-end scaler filter coefficients set
// parameters  :
//               sel <scaler select>              
//               dir <0,1> 
//               |    0  horizontal direction
//               |    1  vertical direction
//               ch_num(0, 1)
//               |    0  channel 0
//               |    1  channel 1 or 2
//               fir_coef_addr  <offset index of fir_tab ,which saved color space convert coef>
//               init_phase<the locatio between uv with y component> ()
//               |    8'b1xxvvvvv :  uv at the left/top side of y,  vvvvv means the offset value, 0~31 
//               |    8'b0xxvvvvv :  uv at the right/bottom side of y, vvvvv means the offset value, 0~31
// return           : success
//***********************************************************************************
__u8 DE_SCAL_Set_Filter_Coeff(__u8 sel, __u8 dir, __u8 ch_num,  __u32 fir_coef_addr, __u32 init_phase)
{
    __s32 i;
    __u8 phase_polarity;
    __u8 phase;
    __u32 temp;
    __u32 coef_temp[32];

    phase_polarity = (init_phase&0x80)>>7;
    phase =  (init_phase & 0x1f);
    
	if(phase_polarity == 0)
	{
		for(i=0; i<(0x20-phase); i++)
		{	
			coef_temp[i] = fir_tab[fir_coef_addr + ((i + phase)&0x1f)];
		}
		
		for(i=0; i<phase; i++)
		{
			__u8 tap3,tap2;
			temp = fir_tab[fir_coef_addr + i];
			tap3 = temp>>24;
			tap2 = (temp&0x00ff0000)>>16;
			tap3 += tap2;
			coef_temp[i + (0x20-phase)] = ((temp<<8)&0x00ffff00)|(tap3<<24);
		}
	}
	else
	{
		for(i=0; i<phase;i++)
		{
			__u8 tap1,tap0;
			temp = fir_tab[fir_coef_addr + (32 - phase + i )&0x1f];
			tap1 = (temp&0x0000ff00)>>8;
			tap0 = temp&0xff;
			tap0 += tap1;
			coef_temp[i] = (((temp>>8)&0x00ffff00)|tap0);
		}
		for(i=0;i<(0x20-phase);i++)
		{
			coef_temp[i + phase] = fir_tab[fir_coef_addr + i];
		}
	}
	
	if (ch_num == 0)
	{
		if (dir == 0)
		{
			for(i=0; i<32; i++)
			{
				scal_dev[sel]->ch0_h_fir_coef[i] = coef_temp[i];
			}
		}
		else
		{
			for(i=0; i<32; i++)
			{
				scal_dev[sel]->ch0_v_fir_coef[i] = coef_temp[i];
			}
		}
	}
	else
	{
		if (dir == 0)
		{
			for(i=0; i<32; i++)
			{
				scal_dev[sel]->ch12_h_fir_coef[i] = coef_temp[i];
			}
		}
		else
		{
			for(i=0; i<32; i++)
			{
				scal_dev[sel]->ch12_v_fir_coef[i] = coef_temp[i];
			}
		}
	}

    return 0;
}

//*********************************************************************************************
// function         : DE_SCAL_Set_Init_Phase(__u8 sel, __scal_scan_mod_t *in_scan, __scal_src_size_t *in_size,
//                                           __scal_src_type_t *in_type, __scal_scan_mod_t *out_scan,
//                                           __scal_out_size_t *out_size, __scal_out_type_t *out_type, __u8 dien)
// description     : set scaler init phase according to in/out information
// parameters    :
//                 sel <scaler select>
//                 in_scan <scale src data scan mode, if deinterlaceing open, the scan mode is progressive for scale>
//                 in_size <scale region define,  src size, offset, scal size>
//                 in_type <src data type>
//                 out_scan <scale output data scan mode>
//                 out_size <scale out size>
//                 out_type <output data format>
//                 dien <deinterlace enable>	//disable in aw1619 
// return           : 
//               success
//***********************************************************************************************
__s32 DE_SCAL_Set_Init_Phase(__u8 sel, __scal_scan_mod_t *in_scan, __scal_src_size_t *in_size,
                             __scal_src_type_t *in_type, __scal_scan_mod_t *out_scan,
                             __scal_out_size_t *out_size, __scal_out_type_t *out_type, __u8 dien)

{
	__u32 initphase0=0, initphase1=0;
     //set register value
     scal_dev[sel]->output_fmt.scan_mod = out_scan->field;
     scal_dev[sel]->input_fmt.scan_mod = out_scan->field ? 0x0 : in_scan->field;  //out scan and in scan are not valid at the same time
     scal_dev[sel]->field_ctrl.field_loop_mod = 0x0;
     scal_dev[sel]->field_ctrl.valid_field_cnt = 0x1-0x1;
     scal_dev[sel]->field_ctrl.field_cnt = in_scan->bottom;
	 
	 if((in_scan->field == 0x1)&&(in_scan->bottom == 0x1))   //bottom field
	 {
		 initphase0 = 0x80 | 0x10;
		 initphase1 = 0x80 | 0x8;

		 //cpu access fir coefficients ram 
		 scal_dev[sel] ->frm_ctrl.fir_acs_ctrl = 0x1;
		 
		 DE_SCAL_Set_Filter_Coeff(sel, 0x01, 0x00, 0, initphase0); //for channel 0 vertical
		 DE_SCAL_Set_Filter_Coeff(sel, 0x01, 0x01, 0, initphase1); //for channel 1,2 vertical
		 DE_SCAL_Set_Filter_Coeff(sel, 0x00, 0x00, 0, 0); //for channel 0 horizontal
		 DE_SCAL_Set_Filter_Coeff(sel, 0x00, 0x01, 0, 0); //for channel 1,2 horizontal
		 
		 //cpu access fir coefficients ram 
		scal_dev[sel] ->frm_ctrl.fir_acs_ctrl = 0x0;
	 }

	return 0;
}

//*********************************************************************************************
// function         : DE_SCAL_Set_Scaling_Factor(__u8 sel, __scal_scan_mod_t *in_scan, __scal_src_size_t *in_size,
//                                               __scal_src_type_t *in_type, __scal_scan_mod_t *out_scan, 
//                                               __scal_out_size_t *out_size, __scal_out_type_t *out_type)
// description      : set scaler scaling factor, modify algorithm and tape offset
// parameters       :
//                 		sel <scaler select>                 
//               	 	in_scan <scale src data scan mode, if deinterlaceing open, the scan mode is progressive for scale>
//               	 	in_size <scale region define,  src size, offset, scal size>
//               	 	in_type <src data type>
//               		out_scan <scale output data scan mode>
//             		    out_size <scale out size>
//             		    out_type <output data format>
// return           : 
//               success
//***********************************************************************************************                                   
__s32 DE_SCAL_Set_Scaling_Factor(__u8 sel, __scal_scan_mod_t *in_scan, __scal_src_size_t *in_size,
                                 __scal_src_type_t *in_type, __scal_scan_mod_t *out_scan, 
                                 __scal_out_size_t *out_size, __scal_out_type_t *out_type)

{
    __s32 in_w0, in_h0,out_w0, out_h0;
    __s32 ch0_hstep, ch0_vstep;
    
    in_w0 = in_size->scal_width;
    in_h0 = in_size->scal_height;

    out_w0 = out_size->width;
    out_h0 = out_size->height;

    //scale region size limitation
    if(in_type->fmt == DE_SCAL_INYUV422 || in_type->fmt == DE_SCAL_INYUV420)
	{
	    in_w0 &= 0xfffffffe;
	}
	else if(in_type->fmt == DE_SCAL_INYUV411)
	{
	    in_w0 &= 0xfffffffc;
	}

	if(in_type->fmt == DE_SCAL_INYUV420 || in_type->fmt == DE_SCAL_INCSIRGB)
	{
	    in_h0 &= (0xfffffffe<<(in_scan->field));
	}
	else
	{
		in_h0 &= (0xffffffff<<(in_scan->field));
	}
    
    //scaler output size limitation
    if(out_type->fmt == DE_SCAL_OUTPYUV422 || out_type->fmt == DE_SCAL_OUTPYUV420)
    {
        out_w0 &= 0xfffffffe;
    }
	else if(out_type->fmt == DE_SCAL_OUTPYUV411)
    {
        out_w0 &= 0xfffffffc;
    }

    if(out_type->fmt == DE_SCAL_OUTPYUV420)
    {
        out_h0 &= 0xfffffffe;
    }
    else
    {
    	out_h0 &= (0xffffffff<<(out_scan->field));
    	//out_h0 = (out_h0 + 0x01*(out_scan->field)) & (0xffffffff<<(out_scan->field));
    }

    //step factor
    ch0_hstep = (in_w0<<16)/out_w0;
    ch0_vstep = ((in_h0>>in_scan->field)<<16)/(out_h0);

    scal_dev[sel] ->ch0_h_factor.factor = ch0_hstep;
    scal_dev[sel] ->ch0_v_factor.factor = ch0_vstep<<(out_scan->field);
    
	return 0;
}

//*********************************************************************************************
// function         : DE_SCAL_Set_Algorithm(__u8 sel, __u32 alg)
// description  	: set scaler algorithm 
// parameters  		:
//						sel <scaler select>
//                 	 	alg <0, 1, 2> 
//                 	  	|    0  4 taps in horizontal and vertical directions
//                   	|    1  4 taps in horizontal and 2 tap in vertical direction
//                  	|    2  4 taps in horizontal and 1 tap in vertical direction
// return           : success
//*********************************************************************************************
__s32 DE_SCAL_Set_Algorithm(__u8 sel, __u32 alg)
{
	scal_dev[sel] ->agth_sel.agth_sel = alg;
	
	return 0;
}

//*********************************************************************************************
// function         : DE_SCAL_Set_Scaling_Coef(__u8 sel, __scal_scan_mod_t in_scan, __scal_src_size_t in_size,
//                                             	__scal_src_type_t in_type, __scal_scan_mod_t out_scan, 
//                                            	__scal_out_size_t out_size, __scal_out_type_t out_type, 
//								  				__u32 alg, __u32 smth_mode)
// description      : set scaler scaling filter coefficients
// parameters       :
//						sel <scaler select>               
//                 		in_scan <scale src data scan mode, if deinterlaceing open, the scan mode is progressive for scale>
//                 		in_size <scale region define,  src size, offset, scal size>
//                 		in_type <src data type>
//                 		out_scan <scale output data scan mode>
//                 		out_size <scale out size>
//                 		out_type <output data format>
//				   		alg		<scaling algorithm selection: 0:4x4; 1:4x2; 2:4x1 (Horizontal x Vertical>
//                 		smth_mode <scaler filter effect select>
// return           : 
//               success
//***********************************************************************************************                                        
__s32 DE_SCAL_Set_Scaling_Coef(__u8 sel, __scal_scan_mod_t *in_scan, __scal_src_size_t *in_size,
                               __scal_src_type_t *in_type, __scal_scan_mod_t *out_scan, 
                               __scal_out_size_t *out_size, __scal_out_type_t *out_type, __u8 smth_mode)
{
    __s32 in_w0, in_h0, in_w1, in_h1, out_w0, out_h0, out_w1, out_h1;
    __s32 ch0h_smth_level, ch0v_smth_level, ch1h_smth_level, ch1v_smth_level;
    __u32 int_part, float_part;
    __u32 zoom0_size, zoom1_size, zoom2_size, zoom3_size, zoom4_size, zoom5_size, al1_size, al2_size;
    __u32 ch0h_sc, ch0v_sc, ch1h_sc, ch1v_sc;
    __u32 ch0v_fir_coef_addr, ch0h_fir_coef_addr, ch1v_fir_coef_addr, ch1h_fir_coef_addr;
    __u32 ch0v_fir_coef_ofst, ch0h_fir_coef_ofst, ch1v_fir_coef_ofst, ch1h_fir_coef_ofst;
    __s32 fir_ofst_tmp;
    __u32 i;
    __u32 alg = 0;
    
    in_w0 = in_size->scal_width;
    in_h0 = in_size->scal_height;

    out_w0 = out_size->width;
    out_h0 = out_size->height;

    zoom0_size = 1;
    zoom1_size = 8;
    zoom2_size = 4;
    zoom3_size = 1;
    zoom4_size = 1;
    zoom5_size = 1;
    al1_size = zoom0_size + zoom1_size + zoom2_size + zoom3_size + zoom4_size + zoom5_size;
	al2_size = 4;
    
    //scale region size limitation
    //scale region width limitation
    if(in_type->fmt == DE_SCAL_INYUV422 || in_type->fmt == DE_SCAL_INYUV420)
	{
	    in_w0 &= 0xfffffffe;
		in_w1 = (in_w0 + 0x1)>>0x1;
	}
	else if(in_type->fmt == DE_SCAL_INYUV411)
	{
	    in_w0 &= 0xfffffffc;
		in_w1 = (in_w0 + 0x3)>>0x2;
	}
	else
	{
		in_w1 = in_w0;
	}
	
    //scale region height limitation
	if(in_type->fmt == DE_SCAL_INYUV420 || in_type->fmt == DE_SCAL_INCSIRGB)
	{
	    in_h0 &= (0xfffffffe<<(in_scan->field));
		in_h1 = (in_h0 + 0x1)>>0x1;	//
	}
	else
	{
		in_h0 &= (0xffffffff<<(in_scan->field));
		in_h1 = in_h0;
	}
    
    //scaler output size limitation
    //output width limitation
    if(out_type->fmt == DE_SCAL_OUTPYUV422 || out_type->fmt == DE_SCAL_OUTPYUV420)
    {
        out_w0 &= 0xfffffffe;
        out_w1 = (out_w0 + 0x1)>>0x1;
    }
	else if(out_type->fmt == DE_SCAL_OUTPYUV411)
    {
        out_w0 &= 0xfffffffc;
        out_w1 = (out_w0 + 0x3)>>0x2;
    }
    else
    {
		out_w1 = out_w0;
	}    

	//output height limitation
    if(out_type->fmt == DE_SCAL_OUTPYUV420)
    {
        out_h0 &= 0xfffffffe;
        out_h1 = (out_h0+ 0x1)>>0x1;
    }
    else
    {
    	out_h0 &= (0xffffffff<<(out_scan->field));
        out_h1 = out_h0;
    }

    //smooth level for channel 0,1 in vertical and horizontal direction
    ch0h_smth_level = (smth_mode&0x40)  ?  0 - (smth_mode&0x3f) : smth_mode&0x3f;
    ch0v_smth_level = ch0h_smth_level;
    if((smth_mode>>7) &0x01)  
    {
      ch0v_smth_level = (smth_mode&0x4000) ? 0 - ((smth_mode&0x3f00)>>8) : ((smth_mode&0x3f00)>>8);
    }
    if((smth_mode>>31)&0x01)
    {
      ch1h_smth_level = (smth_mode&0x400000) ? 0 - ((smth_mode&0x3f0000)>>16) : ((smth_mode&0x3f0000)>>16);
      ch1v_smth_level = ch1h_smth_level;
      if((smth_mode >> 23)&0x1)
      {
        ch1v_smth_level = (smth_mode&0x40000000) ? 0 - ((smth_mode&0x3f000000)>>24) : ((smth_mode&0x3f000000)>>24);
      }
    }
    //
    ch0h_sc = (in_w0<<3)/out_w0;
    ch0v_sc = ((in_h0>>in_scan->field)<<3)/(out_h0);
    ch1h_sc = (in_w1<<3)/out_w1;
    ch1v_sc = ((in_h1>>in_scan->field)<<3)/(out_h1);

    //modify ch1 smooth level according to ratio to ch0
    if(((smth_mode>>31)&0x01)==0x0)
    {
      if(!ch1h_sc)
      {
        ch1h_smth_level = 0;
      }
      else
      {
        ch1h_smth_level = ch0h_smth_level>>(ch0h_sc/ch1h_sc);
      }

      if(!ch1v_sc)
      {
        ch1v_smth_level = 0;
      }
      else
      {
        ch1v_smth_level = ch0v_smth_level>>(ch0v_sc/ch1v_sc);
      }
    }
      
      //comput the fir coefficient offset in coefficient table
      int_part = ch0v_sc>>3;
      float_part = (alg==0x0) ? (ch0v_sc & 0x7) : 0x0;
      ch0v_fir_coef_ofst = (int_part==0)  ? zoom0_size : 
                           (int_part==1)  ? zoom0_size + float_part :
                           (int_part==2)  ? zoom0_size + zoom1_size + (float_part>>1) : 
                           (int_part==3)  ? zoom0_size + zoom1_size + zoom2_size : 
                           (int_part==4)  ? zoom0_size + zoom1_size + zoom2_size +zoom3_size : 
                           zoom0_size + zoom1_size + zoom2_size + zoom3_size + zoom4_size;
      int_part = ch0h_sc>>3;
      float_part = (alg==0x0) ? (ch0h_sc & 0x7) : 0x0;
      ch0h_fir_coef_ofst = (int_part==0)  ? zoom0_size : 
                           (int_part==1)  ? zoom0_size + float_part :
                           (int_part==2)  ? zoom0_size + zoom1_size + (float_part>>1) : 
                           (int_part==3)  ? zoom0_size + zoom1_size + zoom2_size : 
                           (int_part==4)  ? zoom0_size + zoom1_size + zoom2_size +zoom3_size : 
                           zoom0_size + zoom1_size + zoom2_size + zoom3_size + zoom4_size;
      int_part = ch1v_sc>>3;
      float_part = (alg==0x0) ? (ch1v_sc & 0x7) : 0x0;
      ch1v_fir_coef_ofst = (int_part==0)  ? zoom0_size : 
                           (int_part==1)  ? zoom0_size + float_part :
                           (int_part==2)  ? zoom0_size + zoom1_size + (float_part>>1) : 
                           (int_part==3)  ? zoom0_size + zoom1_size + zoom2_size : 
                           (int_part==4)  ? zoom0_size + zoom1_size + zoom2_size +zoom3_size : 
                           zoom0_size + zoom1_size + zoom2_size + zoom3_size + zoom4_size;
      int_part = ch1h_sc>>3;
      float_part = (alg==0x0) ? (ch1h_sc & 0x7) : 0x0;
      ch1h_fir_coef_ofst = (int_part==0)  ? zoom0_size : 
                           (int_part==1)  ? zoom0_size + float_part :
                           (int_part==2)  ? zoom0_size + zoom1_size + (float_part>>1) : 
                           (int_part==3)  ? zoom0_size + zoom1_size + zoom2_size : 
                           (int_part==4)  ? zoom0_size + zoom1_size + zoom2_size +zoom3_size : 
                           zoom0_size + zoom1_size + zoom2_size + zoom3_size + zoom4_size;
    //added smooth level for each channel in horizontal and vertical direction
    fir_ofst_tmp = ch0v_fir_coef_ofst + ch0v_smth_level;
    ch0v_fir_coef_ofst = (fir_ofst_tmp<0) ? 0 : fir_ofst_tmp;
    fir_ofst_tmp = ch0h_fir_coef_ofst + ch0h_smth_level;
    ch0h_fir_coef_ofst = (fir_ofst_tmp<0) ? 0 : fir_ofst_tmp;
    fir_ofst_tmp = ch1v_fir_coef_ofst + ch1v_smth_level;
    ch1v_fir_coef_ofst = (fir_ofst_tmp<0) ? 0 : fir_ofst_tmp;
    fir_ofst_tmp = ch1h_fir_coef_ofst + ch1h_smth_level;
    ch1h_fir_coef_ofst = (fir_ofst_tmp<0) ? 0 : fir_ofst_tmp;
    //modify coefficient offset
      ch0v_fir_coef_ofst = (alg==0x0) ? ((ch0v_fir_coef_ofst>(al1_size - 1)) ? (al1_size - 1) : ch0v_fir_coef_ofst) : \
                           ((alg==0x1) ? (ch0v_fir_coef_ofst>(al2_size - 1) ? al1_size + (al2_size - 1) : al1_size + ch0v_fir_coef_ofst) : (al1_size + al2_size));
      ch1v_fir_coef_ofst = (alg==0x0) ? ((ch1v_fir_coef_ofst>(al1_size - 1)) ? (al1_size - 1) : ch1v_fir_coef_ofst) : \
                           ((alg==0x1) ? (ch1v_fir_coef_ofst>(al2_size - 1) ? al1_size + (al2_size - 1) : al1_size + ch1v_fir_coef_ofst) : (al1_size + al2_size));
      ch0h_fir_coef_ofst = (ch0h_fir_coef_ofst > (al1_size - 1)) ? (al1_size - 1) : ch0h_fir_coef_ofst; 
      ch1h_fir_coef_ofst = (ch1h_fir_coef_ofst > (al1_size - 1)) ? (al1_size - 1) : ch1h_fir_coef_ofst;                                          
    
    //compute the fir coeficient address for each channel in horizontal and vertical direction
    ch0v_fir_coef_addr =  (ch0v_fir_coef_ofst<<7);
    ch0h_fir_coef_addr =  (ch0h_fir_coef_ofst<<7);
    ch1v_fir_coef_addr =  (ch1v_fir_coef_ofst<<7);
    ch1h_fir_coef_addr =  (ch1h_fir_coef_ofst<<7);

    //cpu access fir coefficients ram 
    scal_dev[sel] ->frm_ctrl.fir_acs_ctrl = 0x1;
    
    for(i=0; i<32; i++)
    {
        scal_dev[sel]->ch0_h_fir_coef[i] = fir_tab[(ch0h_fir_coef_addr>>2) + i];
        scal_dev[sel]->ch0_v_fir_coef[i] = fir_tab[(ch0v_fir_coef_addr>>2) + i];
        scal_dev[sel]->ch12_h_fir_coef[i] = fir_tab[(ch1h_fir_coef_addr>>2) + i];
        scal_dev[sel]->ch12_v_fir_coef[i] = fir_tab[(ch1v_fir_coef_addr>>2) + i];    
    }
	//scaler access fir coefficients ram 
    scal_dev[sel] ->frm_ctrl.fir_acs_ctrl = 0x0;
      
    return 0;
}


//*********************************************************************************************
// function         : DE_SCAL_Set_CSC_Coef(__u8 sel, __u8 in_csc_mode, __u8 out_csc_mode, __u8 incs, __u8 outcs)
// description      : set scaler input/output color space convert coefficients
// parameters       :
//                 		sel <scaler select>
//                 		in_csc_mode <color space select, bt601, bt709, ycc, xycc>
//                 		out_csc_mode <color space select, bt601, bt709, ycc, xycc>
//                 		incs <source color space>
//                 		|    0  rgb
//                 		|    1  yuv
//                 		outcs <destination color space>
//                 		|    0  rgb
//                 		|    1  yuv
// return           : 
//               success
//*********************************************************************************************** 
__s32 DE_SCAL_Set_CSC_Coef(__u8 sel, __u8 in_csc_mode, __u8 out_csc_mode, __u8 incs, __u8 outcs)                                                                
{
    __u8  csc_pass;
    __u32 csc_coef_addr;
    __u32 i;

    //compute csc bypass enable
    if(incs == 0x0)  //rgb 
    {
        if(outcs == 0x0) //rgb
        {
            csc_pass = 0x01;
            csc_coef_addr = (((in_csc_mode&0x7)<<7) + ((in_csc_mode&0x7)<<6)) + 0x60;
        }
        else
        {
            csc_pass = 0x0;
            csc_coef_addr = (((in_csc_mode&0x7)<<7) + ((in_csc_mode&0x7)<<6)) + 0x60 + 0x30;
        }
    }
    else
    {
        if(outcs == 0x0)
        {
            csc_pass = 0x00;
            csc_coef_addr = (((in_csc_mode&0x7)<<7) + ((in_csc_mode&0x7)<<6));
        }
        else
        {
            csc_pass = 0x01;
            csc_coef_addr = (((in_csc_mode&0x7)<<7) + ((in_csc_mode&0x7)<<6)) + 0x30;
        }
    }

	if(in_csc_mode == DISP_MONO)
    {
    	scal_dev[sel]->bypass.csc_bypass_en = 0;
    	csc_pass = 0x0;
    }
    else
    {
    	scal_dev[sel]->bypass.csc_bypass_en = csc_pass;
    	//csc_pass = csc_pass;
    }
    
    if(!csc_pass)
    {
      for(i=0; i<12; i++)
        {
            scal_dev[sel]->csc_coef[i]= csc_tab[(csc_coef_addr>>2) + i];
        }
    }
    
    return 0;
}


//*********************************************************************************************
// function         : DE_SCAL_Set_Out_Format(__u8 sel, __scal_out_type_t out_type)
// description      : set scaler set output format
// parameters       :
//						sel <scaler select>
//                 		out_type <output data format>
// return           : 
//               success
//*********************************************************************************************** 
__s32 DE_SCAL_Set_Out_Format(__u8 sel, __scal_out_type_t *out_type)

{
    scal_dev[sel] ->output_fmt.byte_seq = out_type->byte_seq;
    scal_dev[sel] ->output_fmt.data_fmt = out_type->fmt;
    return 0;
}


//*********************************************************************************************
// function         : DE_SCAL_Set_Out_Size(__u8 sel, __scal_scan_mod_t *out_scan, __scal_out_type_t out_type, __scal_out_size_t out_size)
// description      : set scaler set output size
// parameters       :
//						sel <scaler select>                 
//                 		out_type <output data format>
//                		out_size <scale out size>
// return           : 
//               success
//*********************************************************************************************** 
__s32 DE_SCAL_Set_Out_Size(__u8 sel, __scal_scan_mod_t *out_scan, __scal_out_type_t *out_type, __scal_out_size_t *out_size)
{
    __u32 out_w0, out_h0;
    out_w0 = out_size->width;
    out_h0 = out_size->height;
    
    //scaler output size limitation
    if(out_type->fmt == DE_SCAL_OUTPYUV422 || out_type->fmt == DE_SCAL_OUTPYUV420)
    {
        out_w0 &= 0xfffffffe;
    }
	else if(out_type->fmt == DE_SCAL_OUTPYUV411)
    {
        out_w0 &= 0xfffffffc;
    }

    if(out_type->fmt == DE_SCAL_OUTPYUV420)
    {
        out_h0 &= 0xfffffffe;
    }
    else
    {
    	out_h0 &= (0xffffffff<<(out_scan->field));
    }

    scal_dev[sel] ->ch0_out_size.height = (out_h0>>(out_scan->field)) - 1;  
    scal_dev[sel] ->ch0_out_size.width = out_w0 - 1;
    return 0;
}


//*********************************************************************************************
// function         : DE_SCAL_Set_Trig_Line(__u8 sel, __u32 line)
// description      : set scaler output trigger line 
// parameters       :
//                 	 //un support
//						sel <scaler select>
//                 		line <line number, only valid for scaler output to display>
// return           : 
//               success
//*********************************************************************************************** 
__s32 DE_SCAL_Set_Trig_Line(__u8 sel, __u32 line)

{
    scal_dev[sel] ->line_int_ctrl.field_sel = 0x0;
    scal_dev[sel] ->line_int_ctrl.trig_line = line;
    return 0;
}

//*********************************************************************************************
// function         : DE_SCAL_Set_Int_En(__u8 sel, __u32 int_num)
// description      : set scaler interrupt enable bit
// parameters       :
//                  //un support
//						sel <scaler select>
//                 		int_num <7, 9, 10>
//                 		|    7   write back interrupt
//                 		|    9   line interrupt
//                 		|    10  register ready load interrupt
// return           : 
//               success
//*********************************************************************************************** 
__s32 DE_SCAL_Set_Int_En(__u8 sel, __u32 int_num)

{
    if(int_num == 7)
    {
        scal_dev[sel] ->int_en.wb_en = 0x1;
    }
    else if(int_num == 9)
    {
        scal_dev[sel] ->int_en.line_en = 0x1;
    }
    else if(int_num == 10)
    {
        scal_dev[sel] ->int_en.load_en = 0x1;
    }
    
    return 0;
}

//**********************************************************************************
// function         : DE_SCAL_Start(__u8 sel )
// description      : scaler module start set
// parameters       :
//						sel <scaler select>           
// return           : success
//***********************************************************************************
__s32 DE_SCAL_Start(__u8 sel )
{
    scal_dev[sel] ->frm_ctrl.frm_start = 0x1;
    
    return 0;
}


//**********************************************************************************
// function         : DE_SCAL_Set_Reg_Rdy(__u8 sel)
// description      : scaler configure registers set ready
// parameters       :
//						sel <scaler select>                              
// return           : success
//***********************************************************************************
__s32 DE_SCAL_Set_Reg_Rdy(__u8 sel)

{
    scal_dev[sel] ->frm_ctrl.reg_rdy_en = 0x1;
    
    return 0;
}

//**********************************************************************************
// function         : DE_SCAL_Reset(__u8 sel)
// description      : scaler module reset(reset module status machine)
// parameters       :
//						sel <scaler select>                 
// return            : success
//***********************************************************************************
__s32 DE_SCAL_Reset(__u8 sel)

{
    scal_dev[sel] ->frm_ctrl.frm_start = 0x0;
    
    return 0;
}


//**********************************************************************************
// function         : DE_SCAL_Output_Select(__u8 sel)
// description      : scaler output select
// parameters       :
//                 sel <scaler select>
//                 out<0:be0; 1:be1; 2:me; 3:writeback>
// return            : success
//***********************************************************************************
__s32 DE_SCAL_Output_Select(__u8 sel, __u8 out)
{
    if(out == 3)//write back
    {
        scal_dev[sel]->frm_ctrl.out_ctrl = 1;//disable scaler output to be
    }
    else if(out == 0)
    {
        scal_dev[sel]->frm_ctrl.out_ctrl = 0;//enable scaler output to be
    }
    
    return 0;
}

//**********************************************************************************
// function         : DE_SCAL_Writeback_Enable(__u8 sel)
// description      : scaler write back enable 
// parameters       :
//						sel <scaler select>                 
// return           : success
//***********************************************************************************
__s32 DE_SCAL_Writeback_Enable(__u8 sel)

{
    scal_dev[sel] ->frm_ctrl.wb_en = 0x1;
    
    return 0;
}

//**********************************************************************************
// function         : DE_SCAL_Writeback_Disable(__u8 sel)
// description      : scaler write back disable 
// parameters       :
//						sel <scaler select>
// return           : success
//***********************************************************************************
__s32 DE_SCAL_Writeback_Disable(__u8 sel)

{
	scal_dev[sel] ->frm_ctrl.wb_en = 0x0;
	
	return 0;
}

//**********************************************************************************
// function         : DE_SCAL_Enable(__u8 sel)
// description      : scaler module enable
// parameters       :
//						sel <scaler select>
// return           : success
//***********************************************************************************
__s32 DE_SCAL_Enable(__u8 sel)

{
    scal_dev[sel] ->modl_en.en = 0x1;

    return 0;
}

//**********************************************************************************
// function         : DE_SCAL_Disable(__u8 sel)
// description      : scaler module disable
// parameters       :
//						sel <scaler select>               
// return           : success
//***********************************************************************************
__s32 DE_SCAL_Disable(__u8 sel)

{
    scal_dev[sel] ->modl_en.en = 0x0;
    
    return 0;
}

//**********************************************************************************
// function         : DE_SCAL_Init(__u8 sel)
// description      : scaler module initial, switch bist rom to scaler
// parameters       :
//						sel <scaler select>               
// return           : success
//***********************************************************************************
__s32 DE_SCAL_Init(__u8 sel)

{
    scal_dev[sel]->modl_en.reserved0 = 0;
    
    return 0;
}

//**********************************************************************************
// function         : DE_SCAL_Set_Writeback_Addr(__u8 sel, __u32 addr)
// description      : scaler write back address set, only one channal once for aw1619.
//					  for PLANNAR output writeback, work together with Writeback_Chnl() to wb 3 channal 
// parameters       :                 
//						sel <scaler select>
//                 		addr <address for wb>
// return           : success
//***********************************************************************************
__s32 DE_SCAL_Set_Writeback_Addr(__u8 sel, __u32 addr)

{
    scal_dev[sel] ->wb_addr = addr;

    return 0;
}

//**********************************************************************************
// function         : DE_SCAL_Set_Writeback_Chnl(__u8 sel, __u32 channel)
// description      : scaler write back channel selection
// parameters       :
//						sel <scaler select>                 
//                 		channel <channel for wb>
//						|		0/1	:	Y/G channel
//						|		2	:	U/R channel
//						|		3	:	V/B channel
// return           : success
//***********************************************************************************
__s32 DE_SCAL_Set_Writeback_Chnl(__u8 sel, __u32 channel)

{
    if(channel == 0)
    {
        scal_dev[sel] ->output_fmt.wb_chsel = 0;
    }
    else if(channel == 1)
    {
        scal_dev[sel] ->output_fmt.wb_chsel = 2;
    }
    else if(channel == 2)
    {
        scal_dev[sel] ->output_fmt.wb_chsel = 3;
    }

    return 0;
}


//*********************************************************************************
// function         : DE_SCAL_Get_Input_Format(__u8 sel)
// description      : scaler input format get
// parameters       :
//						sel <scaler select>                
// return           : 
//               		format<0,1,2,3,4,5>
//                		|    0  yuv444
//                		|    1  yuv422
//                		|    2  yuv420
//                		|    3  yuv411
//                		|    4  csirgb
//                		|    5  rgb888
//*********************************************************************************
__u8 DE_SCAL_Get_Input_Format(__u8 sel)

{
    __u8 fmt_ret;
    fmt_ret = scal_dev[sel] ->input_fmt.data_fmt;
    
    return fmt_ret;
}

//*********************************************************************************
// function         : DE_SCAL_Get_Input_Mode(__u8 sel)
// description      : scaler input mode get
// parameters       :
//						sel <scaler select>                
// return           : 
//                 		mode<0,1,2,3,4>
//                 		|    0  non-macro block plannar data
//                 		|    1  interleaved data
//                 		|    2  non-macro block uv combined data
//                 		|    3  macro block plannar data
//                 		|    4  macro block uv combined data
//*********************************************************************************
__u8 DE_SCAL_Get_Input_Mode(__u8 sel)

{
    __u8 mode_ret;
    mode_ret = scal_dev[sel] ->input_fmt.data_mod;
    
    return mode_ret;
}

//**********************************************************************************
// function         : DE_SCAL_Get_Output_Format(__u8 sel)
// description      : display engine front-end output data format get
// parameters       :
//						sel <scaler select>                
// return           :
//                		format  <0, 1, 4, 5, 6, 7>
//                		|    0  plannar rgb output
//                		|    1  interleaved argb ouptut
//                		|    4  planar yuv444
//                		|    5  planar yuv420
//                		|    6  planar yuv422
//                		|    7  planar yuv411
//***********************************************************************************
__u8 DE_SCAL_Get_Output_Format(__u8 sel)

{
    __u8 fmt_ret;
    fmt_ret = scal_dev[sel] ->output_fmt.data_fmt;
    
    return fmt_ret;
}


//*********************************************************************************
// function         : DE_SCAL_Get_Input_Width(__u8 sel)
// description      : scaler input width get
// parameters       :
//						sel <scaler select>              
// return            :
//                		width  <8~8192>
//*********************************************************************************
__u16 DE_SCAL_Get_Input_Width(__u8 sel)

{
    __u16 in_w;
    in_w = scal_dev[sel] ->ch0_in_size.width + 0x1;
    
    return in_w;
}

//*********************************************************************************
// function         : DE_SCAL_Get_Input_Height(__u8 sel)
// description      : scaler input height get
// parameters       :
//						sel <scaler select>          
// return           :
//                 		height  <8~8192>
//*********************************************************************************
__u16 DE_SCAL_Get_Input_Height(__u8 sel)

{
    __u16 in_h;
    in_h = scal_dev[sel] ->ch0_in_size.height + 0x1;
    
    return in_h;
}

//*********************************************************************************
// function         : DE_SCAL_Get_Output_Width(__u8 sel)
// description      : scaler output width get
// parameters       :
//                
// return           :
//                width  <8~1280>
//*********************************************************************************
__u16 DE_SCAL_Get_Output_Width(__u8 sel)

{
  __u16 out_w;
  out_w = scal_dev[sel] ->ch0_out_size.width + 0x1;
  
  return out_w;
}

//*********************************************************************************
// function         : DE_SCAL_Get_Output_Height(__u8 sel)
// description      : scaler output height get
// parameters       :
//						sel <scaler select>
// return           :
//                		height  <8~2048>
//*********************************************************************************
__u16 DE_SCAL_Get_Output_Height(__u8 sel)

{
   __u16 out_h;
    out_h = scal_dev[sel] ->ch0_out_size.height + 0x1;
    
    return out_h;
}

//**********************************************************************************
// function         : DE_SCAL_Get_Start_Status(__u8 sel)
// description      : scaler start status get
// parameters       :
//						sel <scaler select>
// return           : 
//                 		0  scaler enable
//                 		-1 scaler disable
//***********************************************************************************
__s32 DE_SCAL_Get_Start_Status(__u8 sel)
{
     if(scal_dev[sel] ->modl_en.en  && scal_dev[sel] ->frm_ctrl.frm_start)
     {
         return 0;
     }
     else
     {
         return -1;
     }
}

//**********************************************************************************
// function         : DE_SCAL_Get_Field_Status(__u8 sel)
// description      : lcd field status
// parameters       :
//                		sel <scaler select>
// return           : 
//                 		0  top field
//                 		1  bottom field
//***********************************************************************************
__s32 DE_SCAL_Get_Field_Status(__u8 sel)
{
	return scal_dev[sel]->status.lcd_field;
}


//*********************************************************************************************
// function         : iDE_SCAL_Matrix_Mul(__scal_matrix4x4 in1, __scal_matrix4x4 in2, __scal_matrix4x4 *result)
// description      : matrix multiple of 4x4, m1 * m2
// parameters       :
//                 		in1/in2 <4x4 matrix>
//                 		result <>
// return           : 
//               		success
//*********************************************************************************************** 
__s32 iDE_SCAL_Matrix_Mul(__scal_matrix4x4 in1, __scal_matrix4x4 in2, __scal_matrix4x4 *result)
{
	__scal_matrix4x4 tmp;

	tmp.x00 = (in1.x00 * in2.x00 + in1.x01 * in2.x10 + in1.x02 * in2.x20 + in1.x03 * in2.x30) >> 10;
	tmp.x01 = (in1.x00 * in2.x01 + in1.x01 * in2.x11 + in1.x02 * in2.x21 + in1.x03 * in2.x31) >> 10;
	tmp.x02 = (in1.x00 * in2.x02 + in1.x01 * in2.x12 + in1.x02 * in2.x22 + in1.x03 * in2.x32) >> 10;
	tmp.x03 = (in1.x00 * in2.x03 + in1.x01 * in2.x13 + in1.x02 * in2.x23 + in1.x03 * in2.x33) >> 10;
	tmp.x10 = (in1.x10 * in2.x00 + in1.x11 * in2.x10 + in1.x12 * in2.x20 + in1.x13 * in2.x30) >> 10;
	tmp.x11 = (in1.x10 * in2.x01 + in1.x11 * in2.x11 + in1.x12 * in2.x21 + in1.x13 * in2.x31) >> 10;
	tmp.x12 = (in1.x10 * in2.x02 + in1.x11 * in2.x12 + in1.x12 * in2.x22 + in1.x13 * in2.x32) >> 10;
	tmp.x13 = (in1.x10 * in2.x03 + in1.x11 * in2.x13 + in1.x12 * in2.x23 + in1.x13 * in2.x33) >> 10;
	tmp.x20 = (in1.x20 * in2.x00 + in1.x21 * in2.x10 + in1.x22 * in2.x20 + in1.x23 * in2.x30) >> 10;
	tmp.x21 = (in1.x20 * in2.x01 + in1.x21 * in2.x11 + in1.x22 * in2.x21 + in1.x23 * in2.x31) >> 10;
	tmp.x22 = (in1.x20 * in2.x02 + in1.x21 * in2.x12 + in1.x22 * in2.x22 + in1.x23 * in2.x32) >> 10;
	tmp.x23 = (in1.x20 * in2.x03 + in1.x21 * in2.x13 + in1.x22 * in2.x23 + in1.x23 * in2.x33) >> 10;
	tmp.x30 = (in1.x30 * in2.x00 + in1.x31 * in2.x10 + in1.x32 * in2.x20 + in1.x33 * in2.x30) >> 10;
	tmp.x31 = (in1.x30 * in2.x01 + in1.x31 * in2.x11 + in1.x32 * in2.x21 + in1.x33 * in2.x31) >> 10;
	tmp.x32 = (in1.x30 * in2.x02 + in1.x31 * in2.x12 + in1.x32 * in2.x22 + in1.x33 * in2.x32) >> 10;
	tmp.x33 = (in1.x30 * in2.x03 + in1.x31 * in2.x13 + in1.x32 * in2.x23 + in1.x33 * in2.x33) >> 10;
	
	
	*result = tmp;

	return 0;
}


//*********************************************************************************************
// function         : iDE_SCAL_Csc_Lmt(__s32 *value, __s32 min, __s32 max, __s32 shift, __s32 validbit)
// description      : csc coefficient and constant limited
// parameters       :
//                		value<coefficient or constant>
//               	 	min/max <limited range>
// return           : 
//               		success
//*********************************************************************************************** 
__s32 iDE_SCAL_Csc_Lmt(__s32 *value, __s32 min, __s32 max, __s32 shift, __s32 validbit)
{
    __s32 tmp;
    tmp = (*value)>>shift;
   if(tmp < min)
    *value = min & validbit;
   else if(tmp > max)
     *value = max & validbit;
   else
     *value = tmp & validbit;

   return 0;
}


//*********************************************************************************************
// function         : DE_SCAL_Set_CSC_Coef_Enhance(__u8 sel, __u8 in_csc_mode, __u8 out_csc_mode, __u8 incs, __u8 outcs, 
//                                                                __s32  bright, __s32 contrast, __s32 saturaion, __s32 hue)
// description      : set scaler input/output color space convert coefficients
// parameters       :
//                 		sel <scaler select>
//                 		in_csc_mode <color space select, bt601, bt709, ycc, xycc>
//                 		out_csc_mode <color space select, bt601, bt709, ycc, xycc>
//                 		incs <source color space>
//                 		|    0  rgb
//                 		|    1  yuv
//                 		outcs <destination color space>
//                 		|    0  rgb
//                 		|    1  yuv
//                 		brightness<0  ~ 63>  default 32
//                 		contrast <0 ~ 63> (0.0 ~ 2.0)*32, default 32
//                 		saturation<0~ 63> (0.0 ~ 2.0)*32, default 32
//                 		hue <0 ~ 63>  default 32
// return           : 
//               		success
//*********************************************************************************************** 
__s32 DE_SCAL_Set_CSC_Coef_Enhance(__u8 sel, __u8 in_csc_mode, __u8 out_csc_mode, __u8 incs, __u8 outcs,
                                   __s32  bright, __s32 contrast, __s32 saturaion, __s32 hue)
{
	__scal_matrix4x4 matrixEn;
	__scal_matrix4x4 matrixconv, *ptmatrix;
	__scal_matrix4x4 matrixresult;
    __s32 *pt;
	__u32 i;
	__s32 sinv, cosv;   //sin_tab: 7 bit fractional
	
	sinv = image_enhance_tab[8*12 + (hue&0x3f)];
	cosv = image_enhance_tab[8*12 + 8*8 + (hue&0x3f)];
	
	matrixEn.x00 = contrast << 5;
	matrixEn.x01 = 0;
	matrixEn.x02 = 0;
	matrixEn.x03 = (((bright - 32) + 16) <<10) - ( contrast << 9);
	matrixEn.x10 = 0;
	matrixEn.x11 = (contrast * saturaion * cosv) >> 7;
	matrixEn.x12 = (contrast * saturaion * sinv) >> 7;
	matrixEn.x13 = (1<<17) - ((matrixEn.x11 + matrixEn.x12)<<7);
	matrixEn.x20 = 0;
	matrixEn.x21 = (-contrast * saturaion * sinv)>>7;
	matrixEn.x22 = (contrast * saturaion * cosv) >> 7;
	matrixEn.x23 = (1<<17) - ((matrixEn.x22 + matrixEn.x21)<<7);
	matrixEn.x30 = 0;
	matrixEn.x31 = 0;
	matrixEn.x32 = 0;
	matrixEn.x33 = 1024;

	if((incs == 0) && (outcs == 0))  //rgb to rgb
	{
		ptmatrix = (__scal_matrix4x4 *)((__u32)image_enhance_tab + (in_csc_mode<<7));
		iDE_SCAL_Matrix_Mul(matrixEn, *ptmatrix, &matrixconv);
		ptmatrix = (__scal_matrix4x4 *)((__u32)image_enhance_tab + (in_csc_mode<<7) + 0x40);
		iDE_SCAL_Matrix_Mul(*ptmatrix, matrixconv, &matrixconv);
        matrixresult.x00 = matrixconv.x11;  matrixresult.x01 = matrixconv.x10;
        matrixresult.x02 = matrixconv.x12;  matrixresult.x03 = matrixconv.x13;
        matrixresult.x10 = matrixconv.x01;  matrixresult.x11 = matrixconv.x00;
        matrixresult.x12 = matrixconv.x02;  matrixresult.x13 = matrixconv.x03;
        matrixresult.x20 = matrixconv.x21;  matrixresult.x21 = matrixconv.x20;
        matrixresult.x22 = matrixconv.x22;  matrixresult.x23 = matrixconv.x23;
        matrixresult.x30 = matrixconv.x31;  matrixresult.x31 = matrixconv.x30;
        matrixresult.x32 = matrixconv.x32;  matrixresult.x33 = matrixconv.x33;
        
	}
	else if((incs == 1) && (outcs == 0)) //yuv to rgb
	{
		ptmatrix = (__scal_matrix4x4 *)((__u32)image_enhance_tab + (in_csc_mode<<7) + 0x40);
		iDE_SCAL_Matrix_Mul(*ptmatrix, matrixEn, &matrixconv);
        matrixresult.x00 = matrixconv.x10;  matrixresult.x01 = matrixconv.x11;
        matrixresult.x02 = matrixconv.x12;  matrixresult.x03 = matrixconv.x13;
        matrixresult.x10 = matrixconv.x00;  matrixresult.x11 = matrixconv.x01;
        matrixresult.x12 = matrixconv.x02;  matrixresult.x13 = matrixconv.x03;
        matrixresult.x20 = matrixconv.x20;  matrixresult.x21 = matrixconv.x21;
        matrixresult.x22 = matrixconv.x22;  matrixresult.x23 = matrixconv.x23;
        matrixresult.x30 = matrixconv.x30;  matrixresult.x31 = matrixconv.x31;
        matrixresult.x32 = matrixconv.x32;  matrixresult.x33 = matrixconv.x33;
        
	}
	else if((incs == 0) && (outcs == 1)) //rgb to yuv
	{
		ptmatrix = (__scal_matrix4x4 *)((__u32)image_enhance_tab + (in_csc_mode<<7));
		iDE_SCAL_Matrix_Mul(matrixEn, *ptmatrix, &matrixconv);
        matrixresult.x00 = matrixconv.x01;  matrixresult.x01 = matrixconv.x00;
        matrixresult.x02 = matrixconv.x02;  matrixresult.x03 = matrixconv.x03;
        matrixresult.x10 = matrixconv.x11;  matrixresult.x11 = matrixconv.x10;
        matrixresult.x12 = matrixconv.x12;  matrixresult.x13 = matrixconv.x13;
        matrixresult.x20 = matrixconv.x21;  matrixresult.x21 = matrixconv.x20;
        matrixresult.x22 = matrixconv.x22;  matrixresult.x23 = matrixconv.x23;
        matrixresult.x30 = matrixconv.x31;  matrixresult.x31 = matrixconv.x30;
        matrixresult.x32 = matrixconv.x32;  matrixresult.x33 = matrixconv.x33;
	}
	else  //yuv to yuv
	{
		matrixresult = matrixEn;
	}

    //data bit convert, 1 bit  sign, 2 bit integer, 10 bits fractrional for coefficient; 1 bit sign,9 bit integer, 4 bit fractional for constant
    //range limited
    iDE_SCAL_Csc_Lmt(&matrixresult.x00, -4095, 4095, 0, 8191);
    iDE_SCAL_Csc_Lmt(&matrixresult.x01, -4095, 4095, 0, 8191);
    iDE_SCAL_Csc_Lmt(&matrixresult.x02, -4095, 4095, 0, 8191);
    iDE_SCAL_Csc_Lmt(&matrixresult.x03, -8191, 8191, 6, 16383);
    iDE_SCAL_Csc_Lmt(&matrixresult.x10, -4095, 4095, 0, 8191);
    iDE_SCAL_Csc_Lmt(&matrixresult.x11, -4095, 4095, 0, 8191);
    iDE_SCAL_Csc_Lmt(&matrixresult.x12, -4095, 4095, 0, 8191);
    iDE_SCAL_Csc_Lmt(&matrixresult.x13, -8191, 8191, 6, 16383);
    iDE_SCAL_Csc_Lmt(&matrixresult.x20, -4095, 4095, 0, 8191);
    iDE_SCAL_Csc_Lmt(&matrixresult.x21, -4095, 4095, 0, 8191);
    iDE_SCAL_Csc_Lmt(&matrixresult.x22, -4095, 4095, 0, 8191);
    iDE_SCAL_Csc_Lmt(&matrixresult.x23, -8191, 8191, 6, 16383);

    //write csc register
    pt = &(matrixresult.x00);
    for(i=0;i<12;i++)
    {
        scal_dev[sel]->csc_coef[i]= *(pt + i);
    }
    scal_dev[sel]->bypass.csc_bypass_en = 0;
    
	return 0;
}

__s32 DE_SCAL_EnableINT(__u8 sel,__u32 irqsrc)
{
	if(irqsrc & DE_WB_END_IE)
	{
		scal_dev[sel]->int_en.wb_en = 1;
	}
	
	return 0;
}

__s32 DE_SCAL_DisableINT(__u8 sel, __u32 irqsrc)
{
	if(irqsrc & DE_WB_END_IE)
	{
		scal_dev[sel]->int_en.wb_en = 0;
	}
	return 0;
}

__u32 DE_SCAL_QueryINT(__u8 sel)
{	
	__u32 ret = 0;

	ret |= (scal_dev[sel]->int_status.wb_sts ==1)?DE_WB_END_IE:0;
	
	return ret;
}

__u32 DE_SCAL_ClearINT(__u8 sel,__u32 irqsrc)
{
	if(irqsrc & DE_WB_END_IE)
	{
		scal_dev[sel]->int_status.wb_sts = 0;
	}
	return 0;
}
