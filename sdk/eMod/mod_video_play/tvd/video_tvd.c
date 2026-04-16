#include "video_tvd.h"

extern __com_video_ctrl_t video_ctrl ;

//tvd_channel: tv0/tv1
__s32 video_tvd_set_chan(__s32 chn)
{
	if(video_ctrl.pvideo_dev == NULL)
	{
		VideoPrintf("open tvd failed!.\n");
		return -1;
	}
	video_ctrl.channel = chn;
	eLIBs_fioctrl(video_ctrl.pvideo_dev , DRV_TVD_CMD_SET_TV_SEL, chn, 0);//更新寄存器设置
	eLIBs_fioctrl(video_ctrl.pvideo_dev , DRV_TVD_CMD_CHANGE_CHANNEL, chn, 0);//更新全局结构体
    return EPDK_OK;
}


///flag: 0: 取消蓝屏，检测无信号也照样不蓝屏  1:直接输出蓝屏，不检测信号， 2:有信号则正常显示，无信号显示蓝屏
__s32 video_tvd_set_blue_mode(__s32 mode)
{
	__u32 v = REG_RD32(TVD_REGS_BASE+0xf14);
	VideoPrintf("1 we set it,blue mode:%x,reg:%x,(mode<<4):%x\n",mode,v,(mode<<4));
  v &= ~(0x3<<4);
	VideoPrintf("2 we set it,blue mode:%x,reg:%x,(mode<<4):%x\n",mode,v,(mode<<4));
  v |= (mode<<4);
	VideoPrintf("3 we set it,blue mode:%x,reg:%x,(mode<<4):%x\n",mode,v,(mode<<4));
  REG_WR32(TVD_REGS_BASE+0xf14, v);
    
  return EPDK_OK;
}


//0<=val<=255 默认128
__s32 video_tvd_set_contrast(__s32 val)
{
    __u32 v = REG_RD32(TVD_REGS_BASE+0x00c);
    
    v &= ~(0xff<<0);

    val &= 0xff;
    v |= (val<<0);
    REG_WR32(TVD_REGS_BASE+0x00c, v);
    
    return EPDK_OK;
}

//0<=val<=255 默认32 ,val必须是32的整数倍
__s32 video_tvd_set_bright(__s32 val)
{
    __u32 v = REG_RD32(TVD_REGS_BASE+0x00c);
    
    v &= ~(0xff<<8);

    val &= 0xff;
    v |= (val<<8)|(1<<16);
    REG_WR32(TVD_REGS_BASE+0x00c, v);
    
    return EPDK_OK;
}

//0<=val<=255 默认128
__s32 video_tvd_set_saturation(__s32 val)
{
    __u32 v = REG_RD32(TVD_REGS_BASE+0x010);
    
    v &= ~(0xff<<0);

    val &= 0xff;
    v |= (val<<0);
    REG_WR32(TVD_REGS_BASE+0x010, v);
    
    return EPDK_OK;
}

//0<=val<=255 默认0
__s32 video_tvd_set_hue(__s32 val)
{
    __u32 v = REG_RD32(TVD_REGS_BASE+0x010);
    
    v &= ~(0xff<<8);

    val &= 0xff;
    v |= (val<<8);
    REG_WR32(TVD_REGS_BASE+0x010, v);
    
    return EPDK_OK;
}

//返回1代表有信号，返回0代表无信号
__s32 video_tvd_get_status(void)
{
    __s32 ret=0;

	if(video_ctrl.pvideo_dev == NULL)
	{
		VideoPrintf("open tvd failed!.\n");
		return -1;
	}
	ret = eLIBs_fioctrl(video_ctrl.pvideo_dev, DRV_TVD_CMD_GET_ADC_STATUS, 0, 0);
	ret &= 0x01;
    
    return ret;
}

//返回1代表P制，返回0代表N制, -1获取失败
__s32 video_tvd_get_system(void)
{
	__s32 ret=0;

	if(video_ctrl.pvideo_dev == NULL)
	{
		VideoPrintf("open tvd failed!.\n");
		return -1;
	}
	ret = eLIBs_fioctrl(video_ctrl.pvideo_dev, DRV_TVD_CMD_GET_ADC_STATUS, 0, 0);
	ret &= 0x01;
	if(ret == 0)
	{
		return -1;
	}
	
	ret = eLIBs_fioctrl(video_ctrl.pvideo_dev, DRV_TVD_CMD_GET_ADC_STATUS, 0, 0);
	
    ret >>= 4;
    
    ret &= 0x01;
	
    return ret;
}

// value from 00~ff
__s32 video_tvd_set_chrom_gain(__s32 val)
{
    __u32 v = REG_RD32(TVD_REGS_BASE+0x0f1c);
    
    v &= ~(0xff<<16);

    val &= 0xff;
    v |= (val<<16);
    REG_WR32(TVD_REGS_BASE+0x0f1c, v);
    
    return EPDK_OK;
}

__s32	video_tvd_printf_all_tvd_reg(void)
{
	volatile __u32	addr ;
	volatile __u32 reg_vule ;
	for(addr=0xf1c0b000 ; addr <=(0xf1c0b000+0xfc) ; addr = addr+4 )
	{
		reg_vule = *(volatile __u32*)addr ;
		eLIBs_printf("tvd reg[%x]=%x\n",addr,reg_vule);
	}
	for(addr=0xf1c0be00 ; addr <=(0xf1c0be00+0xfc) ; addr = addr+4 )
	{
		reg_vule = *(volatile __u32*)addr ;
		eLIBs_printf("tvd reg[%x]=%x\n",addr,reg_vule);
	}
}

static __s32 __generate_frame_id(__s32 index)
{
    __s32 prefix = 0xff%16;
    __s32 frame_id;
    frame_id = (prefix<<4 | index);
    return frame_id;
}

static __s32 yuv420sp2mb32(unsigned char* src_y, unsigned char* src_c, 
        unsigned int src_width, unsigned int src_height,
        unsigned int  start_x,  unsigned int  start_y,
        unsigned int dst_width, unsigned int dst_height,
        unsigned char* dest_y,   unsigned char* dest_c)
{
  int i,j,k,tmp_h;
	unsigned char* psrc_y_tmp, * psrc_c_tmp ;
  unsigned char* psrc_y_start, * psrc_c_start ;

  psrc_y_start = src_y + start_y*src_width + start_x ;
  psrc_c_start = src_c + (start_y/2)*src_width + start_x ;
#if 0
  for(i = 0; i < height; i+=32)
    {
    for(j = 0; j < width; j+=32)
    {
      psrc_y_tmp = src_y + i*width + j;
      for(k = 0; k < 32; k++)
      {
        memcpy(dest_y,psrc_y_tmp,32);
        psrc_y_tmp += width ;
        dest_y += 32 ;
      }
    }
    }

  tmp_h = height/2 ;
  for(i = 0; i < tmp_h; i+=32)
    {
    for(j = 0; j < width; j+=32)
    {
      psrc_c_tmp = src_c + i*width + j;
      for(k = 0; k < 32; k++)
      {
        if( i+k < tmp_h )
        {
          memcpy(dest_c,psrc_c_tmp,32);
          psrc_c_tmp += width ;
        }
        dest_c += 32 ;
      }
    }
    }
#endif
  for(i = 0; i < dst_height; i+=32)
    {
    for(j = 0; j < dst_width; j+=32)
    {
      psrc_y_tmp = psrc_y_start + i*src_width + j;
      for(k = 0; k < 32; k++)
      {
        memcpy(dest_y,psrc_y_tmp,32);
        psrc_y_tmp += src_width ;
        dest_y += 32 ;
      }
    }
    }

  tmp_h = dst_height/2 ;
  for(i = 0; i < tmp_h; i+=32)
    {
    for(j = 0; j < dst_width; j+=32)
    {
      psrc_c_tmp = psrc_c_start + i*src_width + j;
      for(k = 0; k < 32; k++)
      {
        if( i+k < tmp_h )
        {
          memcpy(dest_c,psrc_c_tmp,32);
          psrc_c_tmp += src_width ;
        }
        dest_c += 32 ;
      }
    }
    }
  return EPDK_OK ;
}


static void video_tvd_proc_task(void * p_arg)
{
	__s32	frame_idx;
	__tvd_frame_t *p_display_buf;
	__tvd_frame_t   frame[2] = {0}; // 0 存放previous frame, 1 存放cur frame
	__u32			IsFirstFrm = 0 ;
	mp_rotate_mirror g_mp_rotate={0};
	__s32 old_dir = -1;
	__tvd_config_para_t config_para;
	__s32 i;
	__u32 mod_num=0;
	__tvd_mode_all_t tvd_mode_all;
	__s32 old_height = video_ctrl.tvd_mode.size.height;

	while(1)
	{
		if(esKRNL_TDelReq(EXEC_prioself) == OS_TASK_DEL_REQ)
		{
   		goto EXIT_TASK;
		}
		//try to get video frame from tvd module
		if( EPDK_OK != eLIBs_fioctrl(video_ctrl.pvideo_dev, DRV_TVD_CMD_REQUEST_FRAME, 0, &p_display_buf)) 
        {
        	//__msg("request tvd frame fail\n");
            esKRNL_TimeDly(1);
            continue;
        }
/********************************************************************************/
	
		if(old_height != p_display_buf->src_rect.height)	
		{	
			old_height = p_display_buf->src_rect.height;
			switch(old_height)
			{
				case 576:
					video_ctrl.system = TVD_SOURCE_PAL;
					break;
				case 448:
					video_ctrl.system = TVD_SOURCE_NTSC;
					break;
				default: break;
			}
			eLIBs_fioctrl(video_ctrl.pvideo_dev, DRV_TVD_CMD_GET_MODE_ALL, 0, &tvd_mode_all);//获取所有模式

			for(i = 0; i<tvd_mode_all.number; i++)
			{
				VideoPrintf("#########################\n");
				VideoPrintf("### mode %d ###\n", i);
				VideoPrintf("# size: %dx%d\n", 			tvd_mode_all.tvd_mode[i].size.width, tvd_mode_all.tvd_mode[i].size.height);
				VideoPrintf("# frame_rate: %d\n", 		tvd_mode_all.tvd_mode[i].frame_rate);
				VideoPrintf("# color_format: %d\n", 	tvd_mode_all.tvd_mode[i].color_format);
				VideoPrintf("# frame_period: %d\n", 	tvd_mode_all.tvd_mode[i].frame_period);
				VideoPrintf("# component_seq: %d\n", 	tvd_mode_all.tvd_mode[i].component_seq);
				VideoPrintf("# store_mode: %d\n", 		tvd_mode_all.tvd_mode[i].store_mode);
				VideoPrintf("# color_space: %d\n", 		tvd_mode_all.tvd_mode[i].color_space);
				VideoPrintf("#########################\n");
			}

			mod_num = 0;
			eLIBs_fioctrl(video_ctrl.pvideo_dev, DRV_TVD_CMD_SET_MODE, 0, &(tvd_mode_all.tvd_mode[mod_num]));//更新tvd_mode结构体
			eLIBs_fioctrl(video_ctrl.pvideo_dev, DRV_TVD_CMD_GET_MODE, 0, &video_ctrl.tvd_mode);//更新video_ctrl结构体
			video_tvd_disp_init_part_2();//重新设置显示参数
			
			video_ctrl.DI_Source_Config.src_width = video_ctrl.tvd_mode.size.width;
			video_ctrl.DI_Source_Config.src_height = video_ctrl.tvd_mode.size.height; 	
			video_ctrl.DI_Source_Config.type.mod = DI_MB_UVCOMBINE;
			video_ctrl.DI_Source_Config.type.ps = 0 ;
			eLIBs_fioctrl(video_ctrl.fp_di,DI_CMD_CONFIG_SRC,0,(void*)(&video_ctrl.DI_Source_Config)); 
			
			eLIBs_fioctrl(video_ctrl.pvideo_dev, DRV_TVD_CMD_RELEASE_FRAME,p_display_buf->frame_id, NULL);
			continue;
		}
/***********************************************************************************************************/
		if( IsFirstFrm == 0)
		{
			eLIBs_memcpy((void*)&frame[0],(void*)p_display_buf,sizeof(__tvd_frame_t));
			IsFirstFrm = 1 ;
			continue ;
		}
		
		esKRNL_SchedLock();
		frame_idx = video_ctrl.free->delete_element(video_ctrl.free);
		esKRNL_SchedUnlock();
     	if ( frame_idx != -1 )
		{
			eLIBs_memcpy((void*)&frame[1],(void*)p_display_buf,sizeof(__tvd_frame_t));
		
			video_ctrl.DI_Fb_Addr.pre_frame_buf.ch0_addr = frame[0].addr[0];
			video_ctrl.DI_Fb_Addr.pre_frame_buf.ch1_addr = frame[0].addr[1];
			video_ctrl.DI_Fb_Addr.cur_frame_buf.ch0_addr = frame[1].addr[0];
			video_ctrl.DI_Fb_Addr.cur_frame_buf.ch1_addr = frame[1].addr[1];
			video_ctrl.DI_Fb_Addr.out_frame_buf.ch0_addr = video_ctrl.FrameQueue.frame[frame_idx].addr[0];
			video_ctrl.DI_Fb_Addr.out_frame_buf.ch1_addr = video_ctrl.FrameQueue.frame[frame_idx].addr[1];

			//VideoPrintf("di video_ctrl.FrameQueue.frame[%x].addr[0]=%x\n",frame_idx,video_ctrl.FrameQueue.frame[frame_idx].addr[0]);
			//VideoPrintf("di video_ctrl.FrameQueue.frame[%x].addr[1]=%x\n",frame_idx,video_ctrl.FrameQueue.frame[frame_idx].addr[1]);
			eLIBs_fioctrl(video_ctrl.fp_di,DI_CMD_SET_FB_ADDR,0,(void*)(&video_ctrl.DI_Fb_Addr));
			eLIBs_fioctrl(video_ctrl.fp_di,DI_CMD_START,0,0);

			eLIBs_fioctrl(video_ctrl.pvideo_dev, DRV_TVD_CMD_RELEASE_FRAME,frame[0].frame_id, NULL);
			
			//VideoPrintf("di frame_idx=%x \n",frame_idx);
			eLIBs_memcpy((void*)&frame[0],(void*)&frame[1],sizeof(__tvd_frame_t));
			
			/**************************************************************************/
			yuv420sp2mb32((void *)(__u32)video_ctrl.FrameQueue.frame[frame_idx].addr[0] ,
						  (void *)(__u32)video_ctrl.FrameQueue.frame[frame_idx].addr[1] ,
						  video_ctrl.tvd_mode.size.width,
						  video_ctrl.tvd_mode.size.height,
					      0,
						  0,
						  video_ctrl.tvd_mode.size.width,
						  video_ctrl.tvd_mode.size.height,
						  (void *)(__u32)video_ctrl.g_disp_yuvbuff.Yptr,
						  (void *)(__u32)video_ctrl.g_disp_yuvbuff.uvptr);
										
							if(old_dir != video_ctrl.dir)
							{
								VideoPrintf("run to change dir\n");
						   	    old_dir = video_ctrl.dir;
								video_tvd_disp_init_part_2();//重新设置显示参数
							}			
						  eLIBs_CleanDCacheRegion((void *)(__u32)video_ctrl.g_disp_yuvbuff.Yptr ,video_ctrl.tvd_mode.size.width*video_ctrl.tvd_mode.size.height);			
						  eLIBs_CleanDCacheRegion((void *)(__u32)video_ctrl.g_disp_yuvbuff.uvptr,video_ctrl.tvd_mode.size.width*video_ctrl.tvd_mode.size.height/2); 		
						
						  g_mp_rotate.src_width=video_ctrl.tvd_mode.size.width;  
						  g_mp_rotate.src_height=video_ctrl.tvd_mode.size.height;
						  g_mp_rotate.rot_format=MP_FMAT_YUV_420;
						  g_mp_rotate.rot_angle=video_ctrl.dir;		
						  g_mp_rotate.rot_dst_y=(__u32)video_ctrl.FrameQueue.frame[frame_idx].addr[0] ;
						  g_mp_rotate.rot_dst_c=(__u32)video_ctrl.FrameQueue.frame[frame_idx].addr[1] ;
						  g_mp_rotate.rot_src_y=(__u32)video_ctrl.g_disp_yuvbuff.Yptr;
						  g_mp_rotate.rot_src_c=(__u32)video_ctrl.g_disp_yuvbuff.uvptr;
					      eLIBs_fioctrl(video_ctrl.g_fs_mp, MP_CMD_ROTATE , 0, (void*)&g_mp_rotate ); 
						  eLIBs_CleanDCacheRegion((void *)video_ctrl.FrameQueue.frame[frame_idx].addr[0], video_ctrl.tvd_mode.size.width*video_ctrl.tvd_mode.size.height);			
						  eLIBs_CleanDCacheRegion((void *)video_ctrl.FrameQueue.frame[frame_idx].addr[1], video_ctrl.tvd_mode.size.width*video_ctrl.tvd_mode.size.height/2);		
		#if  0
		{
			static __s32 frame_counter=0,file_index=0;
			frame_counter++;
			if( frame_counter>=10)
			{
				ES_FILE* fp ;
				char path[1024];
				eLIBs_sprintf(path,"f:\\yuv420uvcombine-y%d.dat",file_index);
				fp = eLIBs_fopen(path, "w") ;
				if(fp)
				{
					eLIBs_fwrite((void*)video_ctrl.FrameQueue.frame[frame_idx].addr[0],video_ctrl.tvd_mode.size.width*video_ctrl.tvd_mode.size.height,1,fp);
					eLIBs_fclose( fp ) ;
				}
				eLIBs_sprintf(path,"f:\\yuv420uvcombine-uv%d.dat",file_index);
				fp = eLIBs_fopen(path, "w") ;
				if(fp)
				{
					eLIBs_fwrite((void*)video_ctrl.FrameQueue.frame[frame_idx].addr[1],video_ctrl.tvd_mode.size.width*video_ctrl.tvd_mode.size.height/2,1,fp);
					eLIBs_fclose( fp ) ;
				}
					frame_counter = 0;
					file_index++;
			}
		}
		#endif
		/**************************************************************************/
			esKRNL_SchedLock();
			video_ctrl.full->insert_element(video_ctrl.full, frame_idx);
			esKRNL_SchedUnlock();
		}
		else
		{
			eLIBs_fioctrl(video_ctrl.pvideo_dev, DRV_TVD_CMD_RELEASE_FRAME,p_display_buf->frame_id, NULL);
		}
		
		esKRNL_TimeDly(1);

	}


EXIT_TASK:   
		
	//TestTimerExit();

	esKRNL_TDel(EXEC_prioself);   
	
}
static void video_tvd_play_task(void * p_arg)
{
	__u32 arg[3]={0};
	__disp_video_fb_t video_fb ;
    __s32	cur_show_frame_id ;
	__s32	frame_idx ;
	__tvd_frame_t *p_tmp_buf;
	__vply_frm_q_t	frmQueue;
	__u8 open_disp_f = 0;
	__u32 g_FirstFrm;
	__tvd_frame_t *p_display_buf;
	


	__tvd_frame_t   frame[2] = {0}; // 0 存放previous frame, 1 存放cur frame
	__u32			IsFirstFrm = 0 ;

	g_FirstFrm = 0;
	
	eLIBs_memset((void *)&video_fb,0,sizeof(__disp_video_fb_t));
	eLIBs_memset((void *)&frmQueue,0,sizeof(__vply_frm_q_t));

	arg[0] = video_ctrl.h_lyr;
    arg[1] = 0;
    arg[2] = 0;

   //eLIBs_fioctrl(video_ctrl.disphd,DISP_CMD_LAYER_BOTTOM,0,(void*)arg);
   // eLIBs_fioctrl(video_ctrl.disphd,DISP_CMD_LAYER_OPEN,0,(void*)arg);
   // eLIBs_fioctrl(video_ctrl.disphd,DISP_CMD_VIDEO_START,0,(void*)arg);

	while(1)
	{
		if(esKRNL_TDelReq(EXEC_prioself) == OS_TASK_DEL_REQ)
		{
   			goto EXIT_TASK;
		}
		
		if(frmQueue.frmNum < 2) 
		{
			esKRNL_SchedLock();
			frame_idx = video_ctrl.full->delete_element(video_ctrl.full);
			esKRNL_SchedUnlock();
			if( frame_idx == -1)
			{
				esKRNL_TimeDly(1);
				continue ;
			}	
			eLIBs_memcpy((void*)&frmQueue.frame[frmQueue.nextReq],(void*)&video_ctrl.FrameQueue.frame[frame_idx],sizeof(__tvd_frame_t));
            //frmQueue.frame[frmQueue.nextReq].frame_id = frame_idx ;// record the frame_idx for release
			frmQueue.curShow = frmQueue.nextReq;
            frmQueue.isShown[frmQueue.curShow] = EPDK_FALSE;
            frmQueue.nextReq = (frmQueue.nextReq + 1) % VPLY_FRM_Q_SIZE;
            frmQueue.frmNum++;
		}

		if(frmQueue.isShown[frmQueue.curShow] == EPDK_FALSE)  //如果当前帧未显示，就设给DE
        {
			p_tmp_buf = &frmQueue.frame[frmQueue.curShow];
			
			//video_fb.addr[0] = p_tmp_buf->addr[0];
			//video_fb.addr[1] = p_tmp_buf->addr[1];		

			video_ctrl.layer_para.fb.addr[0]       = p_tmp_buf->addr[0];
            video_ctrl.layer_para.fb.addr[1]       = p_tmp_buf->addr[1];
						
			if(open_disp_f == 0) //开启的早了进入avin会花屏
			{
				eLIBs_fioctrl(video_ctrl.disphd,DISP_CMD_LAYER_OPEN,0,(void*)arg);
				//eLIBs_fioctrl(video_ctrl.disphd,DISP_CMD_VIDEO_START,0,(void*)arg);
				open_disp_f++;
			}

			//video_fb.id = p_tmp_buf->frame_id ;

			//arg[0] = video_ctrl.h_lyr;
	        //arg[1] = (__u32)&video_fb;

			if(video_ctrl.frmcnt==0)
			{
				video_ctrl.ftime=video_ctrl.ltime=esKRNL_TimeGet();
				video_ctrl.frmcnt++;
			}
			else
			{				
				video_ctrl.ltime=esKRNL_TimeGet();
				video_ctrl.frmcnt++;
				if(video_ctrl.ltime-video_ctrl.ftime>=100)
				{
					VideoPrintf("time=%d,cnt=%d\n",video_ctrl.ltime-video_ctrl.ftime,video_ctrl.frmcnt);
					video_ctrl.frmcnt=0;
				}
			}
			
		    arg[0] = video_ctrl.h_lyr;
		    arg[1] = (__u32)&video_ctrl.layer_para;
		    arg[2] = 0;
	
			//eLIBs_fioctrl(video_ctrl.disphd,DISP_CMD_VIDEO_SET_FB,0,(void*)arg);
			eLIBs_fioctrl(video_ctrl.disphd,DISP_CMD_LAYER_SET_PARA,0,(void*)arg);
            frmQueue.isShown[frmQueue.curShow] = EPDK_TRUE;

        }

		//VideoPrintf("before display..\n");	
		//cur_show_frame_id = eLIBs_fioctrl(video_ctrl.disphd,DISP_CMD_VIDEO_GET_FRAME_ID,0,(void*)arg) ;
		//if( p_tmp_buf->frame_id != cur_show_frame_id )
		//{
			//VideoPrintf("p_tmp_buf->frame_id:%x cur_show_frame_id:%x \n",p_tmp_buf->frame_id,cur_show_frame_id);
		//	esKRNL_TimeDly(1);
		//	continue ;
		//}

		if(frmQueue.frmNum < 2)
		{ 
            esKRNL_TimeDly(1);
            continue;
        }
		esKRNL_SchedLock();
		video_ctrl.free->insert_element(video_ctrl.free, frmQueue.frame[frmQueue.nextRel].frame_id);
		esKRNL_SchedUnlock();
		//VideoPrintf("rel frame id =%x\n",frmQueue.frame[frmQueue.nextRel].frame_id);
		frmQueue.nextRel = (frmQueue.nextRel + 1) % VPLY_FRM_Q_SIZE;
		frmQueue.frmNum--;

        esKRNL_TimeDly(1);   			
             
	}
	
EXIT_TASK:        
    
   	esKRNL_TDel(EXEC_prioself);   
}

__s32 video_tvd_disp_init_part_1(void)
{
    __u32 arg[3]={0};
	
    video_ctrl.disphd = eLIBs_fopen("b:\\DISP\\DISPLAY", "r+");
    if(!video_ctrl.disphd)
    {
        VideoPrintf("open display device fail!\n");
        goto error;
    }
        
    video_ctrl.layer_para.fb.addr[0]       = video_ctrl.TvdFrameQueue.tvd_frame_array[0].addr[0];
    video_ctrl.layer_para.fb.addr[1]       = video_ctrl.TvdFrameQueue.tvd_frame_array[0].addr[1];
  
    if(video_ctrl.dir == 0 || video_ctrl.dir == 2 || video_ctrl.dir == 4 || video_ctrl.dir == 6)
    {
    	video_ctrl.layer_para.fb.size.width    = video_ctrl.tvd_mode.size.width;	
		video_ctrl.layer_para.fb.size.height   = video_ctrl.tvd_mode.size.height;
		
    }
	else if(video_ctrl.dir == 1 || video_ctrl.dir == 3 || video_ctrl.dir == 5 || video_ctrl.dir == 7)
	{
    	video_ctrl.layer_para.fb.size.width    = video_ctrl.tvd_mode.size.height;	
		video_ctrl.layer_para.fb.size.height   = video_ctrl.tvd_mode.size.width;

	}
		
	video_ctrl.layer_para.fb.mode          = DISP_MOD_MB_UV_COMBINED;
    video_ctrl.layer_para.fb.format        = DISP_FORMAT_YUV420;
    video_ctrl.layer_para.fb.br_swap       = 0;
    video_ctrl.layer_para.fb.seq           = DISP_SEQ_UVUV;
    video_ctrl.layer_para.ck_enable        = 0;
    video_ctrl.layer_para.alpha_en         = 1;
    video_ctrl.layer_para.alpha_val        = 0xff;
    video_ctrl.layer_para.pipe             = 0;

	//设置原图片宽高
	if(video_ctrl.system == TVD_SOURCE_PAL)
	{
   		if(video_ctrl.dir == 0 || video_ctrl.dir == 2 || video_ctrl.dir == 4 || video_ctrl.dir == 6)
		{
			video_ctrl.layer_para.src_win.x        = 2;
			video_ctrl.layer_para.src_win.y        = 2;
			video_ctrl.layer_para.src_win.width    = video_ctrl.tvd_mode.size.width-(video_ctrl.layer_para.src_win.x<<1);//tvd_mode.size.width;
	    	video_ctrl.layer_para.src_win.height   = video_ctrl.tvd_mode.size.height-(video_ctrl.layer_para.src_win.y<<1);//tvd_mode.size.height;		
	   
		}
		else if(video_ctrl.dir == 1 || video_ctrl.dir == 3 || video_ctrl.dir == 5 || video_ctrl.dir == 7)
		{
			video_ctrl.layer_para.src_win.x		  =	2;
			video_ctrl.layer_para.src_win.y		  =	2;
			video_ctrl.layer_para.src_win.width	  = video_ctrl.tvd_mode.size.height-(video_ctrl.layer_para.src_win.x<<1);
			video_ctrl.layer_para.src_win.height  = video_ctrl.tvd_mode.size.width-(video_ctrl.layer_para.src_win.y<<1);	
		}
	}
	else if(video_ctrl.system == TVD_SOURCE_NTSC)
	{
    if(video_ctrl.dir == 0 || video_ctrl.dir == 2 || video_ctrl.dir == 4 || video_ctrl.dir == 6)
		{
	   		video_ctrl.layer_para.src_win.x        = 0;
	    	video_ctrl.layer_para.src_win.y        = 0;
	    	video_ctrl.layer_para.src_win.width    = video_ctrl.tvd_mode.size.width;//tvd_mode.size.width;
	    	video_ctrl.layer_para.src_win.height   = video_ctrl.tvd_mode.size.height;//tvd_mode.size.height;		 
		}
	else if(video_ctrl.dir == 1 || video_ctrl.dir == 3 || video_ctrl.dir == 5 || video_ctrl.dir == 7)
		{
			video_ctrl.layer_para.src_win.x		  =0;
			video_ctrl.layer_para.src_win.y		  =0;
			video_ctrl.layer_para.src_win.width	  = video_ctrl.tvd_mode.size.height;
			video_ctrl.layer_para.src_win.height   = video_ctrl.tvd_mode.size.width;	
		}
	}

	if(video_ctrl.layer_para.scn_win.width==0&&video_ctrl.layer_para.scn_win.height==0)
	{
		VideoPrintf("The rect of layer is default\n");
		//设置屏幕宽高
	    video_ctrl.layer_para.scn_win.x        = 0;
	    video_ctrl.layer_para.scn_win.y        = 0;
	    video_ctrl.layer_para.scn_win.width    = eLIBs_fioctrl(video_ctrl.disphd, DISP_CMD_SCN_GET_WIDTH, 0, 0);
	    video_ctrl.layer_para.scn_win.height   = eLIBs_fioctrl(video_ctrl.disphd, DISP_CMD_SCN_GET_HEIGHT, 0, 0);		
	}
	VideoPrintf("The rect of layer is %d,%d,%d,%d\n",\
		video_ctrl.layer_para.scn_win.x,video_ctrl.layer_para.scn_win.y,\
		video_ctrl.layer_para.scn_win.width,video_ctrl.layer_para.scn_win.height);


	//layer0
    arg[0] = DISP_LAYER_WORK_MODE_SCALER;
    arg[1] = 0;
    arg[2] = 0;
    video_ctrl.h_lyr = eLIBs_fioctrl(video_ctrl.disphd, DISP_CMD_LAYER_REQUEST, 0, (void*)arg);
    if(video_ctrl.h_lyr == NULL)
    {
        goto error;
    }
    video_ctrl.layer_para.mode = DISP_LAYER_WORK_MODE_SCALER;
    video_ctrl.layer_para.pipe = 0;
    arg[0] = video_ctrl.h_lyr;
    arg[1] = (__u32)&video_ctrl.layer_para;
    arg[2] = 0;
    eLIBs_fioctrl(video_ctrl.disphd,DISP_CMD_LAYER_SET_PARA,0,(void*)arg);
    eLIBs_fioctrl(video_ctrl.disphd,DISP_CMD_LAYER_CLOSE,0,(void*)arg);
	if(video_ctrl.layer_top==1)
	{
		VideoPrintf("Set the layer to top\n");
		eLIBs_fioctrl(video_ctrl.disphd,DISP_CMD_LAYER_TOP,0,(void*)arg);
	}
	else
	{
		VideoPrintf("Set the layer to bottom\n");
		eLIBs_fioctrl(video_ctrl.disphd,DISP_CMD_LAYER_BOTTOM,0,(void*)arg);
	}
    return EPDK_OK;

	error:
	video_tvd_disp_exit();
    return EPDK_OK;
	
		
}

__s32 video_tvd_disp_exit(void)
{	
    __u32 arg[3]={0};

	if(video_ctrl.h_lyr)
	{
		arg[0] = video_ctrl.h_lyr;
	    arg[1] = 0;
	    arg[2] = 0;
	    //eLIBs_fioctrl(video_ctrl.disphd, DISP_CMD_VIDEO_STOP, 0, (void*)arg);
	    eLIBs_fioctrl(video_ctrl.disphd, DISP_CMD_LAYER_CLOSE, 0, (void*)arg);
	    eLIBs_fioctrl(video_ctrl.disphd, DISP_CMD_LAYER_RELEASE, 0, (void*)arg);	
	}	

    if(video_ctrl.disphd)
    {
        eLIBs_fclose(video_ctrl.disphd);
        video_ctrl.disphd = NULL;
    }

	
}

// system:是否自动识别TVD_SYSTEM_FORMAT_MAX : 是； 其它:否
__s32 video_tvd_dev_init(void)
{
    __s32 i;
    __u32 mod_num=0;
    __tvd_mode_all_t tvd_mode_all;
	__tvd_config_para_t config_para;


    
	video_ctrl.pvideo_dev = eLIBs_fopen("b:\\USER\\TVD", "r+");
	if(video_ctrl.pvideo_dev == NULL)
	{
		VideoPrintf("tvd driver open failed\n");
		goto error;
	}

	video_ctrl.g_fs_mp = eLIBs_fopen("b:\\MP\\MIXER", "r+");
	if(!video_ctrl.g_fs_mp){
		
		VideoPrintf("open mp fail\n");
		goto error;
	}

	video_ctrl.fp_di = eLIBs_fopen("b:\\USER\\DI", "r+");
	if(video_ctrl.fp_di == NULL)
	{
		VideoPrintf("di driver open failed\n");
		goto error;
	}

#if 0
	if(VIDEO_TYPE_TVD == video_source)
	{
		com_video_set_blue_flag(1);
	}
#endif

    //先初始化
    //设置默认值
	video_ctrl.system = 1;      //这里强制设置制式为PAL，切换制式时将不再申请资源。
	video_ctrl.enable_3d = 1;   //使能3D滤波
	video_ctrl.layer_top = 1;   //置顶
    eLIBs_fioctrl(video_ctrl.pvideo_dev, DRV_TVD_CMD_INIT, 0, 0);

	if(video_ctrl.system == 0)	//0代表ntsc, 1代表pal
	{
		config_para.system  = TVD_SOURCE_NTSC;
	}
	else
	{
		config_para.system  = TVD_SOURCE_PAL;
	}

	config_para.tvd_channel = video_ctrl.channel;
	config_para.format		= TVD_UV_MB_COMBINED_YUV420;
	config_para.filter_3D_en = video_ctrl.enable_3d;
    eLIBs_fioctrl(video_ctrl.pvideo_dev, DRV_TVD_CMD_CONFIG, 0, (void *)&config_para);


	//获取所有模式
    eLIBs_fioctrl(video_ctrl.pvideo_dev, DRV_TVD_CMD_GET_MODE_ALL, 0, &tvd_mode_all);

    for (i = 0; i<tvd_mode_all.number; i++){
        VideoPrintf("#########################\n");
        VideoPrintf("### mode %d ###\n", i);
        VideoPrintf("# size: %dx%d\n", 				tvd_mode_all.tvd_mode[i].size.width, tvd_mode_all.tvd_mode[i].size.height);
        VideoPrintf("# frame_rate: %d\n", 		tvd_mode_all.tvd_mode[i].frame_rate);
        VideoPrintf("# color_format: %d\n", 	tvd_mode_all.tvd_mode[i].color_format);
        VideoPrintf("# frame_period: %d\n", 	tvd_mode_all.tvd_mode[i].frame_period);
        VideoPrintf("# component_seq: %d\n", 	tvd_mode_all.tvd_mode[i].component_seq);
        VideoPrintf("# store_mode: %d\n", 		tvd_mode_all.tvd_mode[i].store_mode);
        VideoPrintf("# color_space: %d\n", 		tvd_mode_all.tvd_mode[i].color_space);
        VideoPrintf("#########################\n");
    }

    mod_num = 0;
    eLIBs_fioctrl(video_ctrl.pvideo_dev, DRV_TVD_CMD_SET_MODE, 0, &(tvd_mode_all.tvd_mode[mod_num]));

    //取得当前模式
    eLIBs_fioctrl(video_ctrl.pvideo_dev, DRV_TVD_CMD_GET_MODE, 0, &video_ctrl.tvd_mode);
    VideoPrintf("color_fmt=%d:%dx%d@%d\n",video_ctrl.tvd_mode.color_format, video_ctrl.tvd_mode.size.width, video_ctrl.tvd_mode.size.height, video_ctrl.tvd_mode.frame_rate);

    video_ctrl.TvdFrameQueue.num = TVD_BUFFER_NUM; 
	
    video_ctrl.video_src_size = video_ctrl.tvd_mode.size.width*video_ctrl.tvd_mode.size.height;//for YUV422(/420)_UV_CB
    VideoPrintf("video_ctrl.video_src_size=%dkByte\n",video_ctrl.video_src_size/1024);

    for (i=0;i<video_ctrl.TvdFrameQueue.num;i++)
  	{
	    //address 0
	    if((video_ctrl.TvdFrameQueue.tvd_frame_array[i].addr[0] = (__u32)esMEMS_Palloc(((video_ctrl.video_src_size + 1023)>>10), (MEMS_PALLOC_MODE_BNK_NONE | MEMS_PALLOC_MODE_BND_2K)))==NULL)
	    {
	    	VideoPrintf("Failed to malloc!\n");
            goto error;
	    }
	    eLIBs_memset((__u8 *)video_ctrl.TvdFrameQueue.tvd_frame_array[i].addr[0], 0, video_ctrl.video_src_size);
	    eLIBs_CleanFlushDCacheRegion((void *)video_ctrl.TvdFrameQueue.tvd_frame_array[i].addr[0], video_ctrl.video_src_size);

	    //address 1
	    if((video_ctrl.TvdFrameQueue.tvd_frame_array[i].addr[1] = (__u32)esMEMS_Palloc(((video_ctrl.video_src_size/2 + 1023)>>10), (MEMS_PALLOC_MODE_BNK_NONE | MEMS_PALLOC_MODE_BND_2K)))==NULL)
	    {
	    	VideoPrintf("Failed to malloc!\n");
			goto error;
	    }
	    eLIBs_memset((__u8 *)video_ctrl.TvdFrameQueue.tvd_frame_array[i].addr[1], 0, video_ctrl.video_src_size/2);
	    eLIBs_CleanFlushDCacheRegion((void *)video_ctrl.TvdFrameQueue.tvd_frame_array[i].addr[1], video_ctrl.video_src_size/2);

	    video_ctrl.TvdFrameQueue.tvd_frame_array[i].frame_id = __generate_frame_id(i);
	    VideoPrintf("request frame id %d = %x\n",i,video_ctrl.TvdFrameQueue.tvd_frame_array[i].frame_id );
	    video_ctrl.TvdFrameQueue.tvd_frame_array[i].bProgressiveSrc = 0; //bProgressiveSrc;  值由csidrv决定，这里随便赋值
	    video_ctrl.TvdFrameQueue.tvd_frame_array[i].bTopFieldFirst = 0;   //bTopFieldFirst;
	    video_ctrl.TvdFrameQueue.tvd_frame_array[i].eAspectRatio = 0;     //eAspectRatio;
	    video_ctrl.TvdFrameQueue.tvd_frame_array[i].color_format = video_ctrl.tvd_mode.color_format;
	    video_ctrl.TvdFrameQueue.tvd_frame_array[i].src_rect.width = video_ctrl.TvdFrameQueue.tvd_frame_array[i].dst_rect.width = video_ctrl.tvd_mode.size.width;
	    video_ctrl.TvdFrameQueue.tvd_frame_array[i].src_rect.height = video_ctrl.TvdFrameQueue.tvd_frame_array[i].dst_rect.height = video_ctrl.tvd_mode.size.height;
	    video_ctrl.TvdFrameQueue.tvd_frame_array[i].frame_rate = video_ctrl.tvd_mode.frame_rate;
	    video_ctrl.TvdFrameQueue.tvd_frame_array[i].uPts = 0;   //pts;
	    video_ctrl.TvdFrameQueue.tvd_frame_array[i].bPtsValid = 1;
	    video_ctrl.TvdFrameQueue.tvd_frame_array[i].component_seq = video_ctrl.tvd_mode.component_seq;;
	    video_ctrl.TvdFrameQueue.tvd_frame_array[i].store_mode = video_ctrl.tvd_mode.store_mode;
	    VideoPrintf("buffer%d:%x,%x,%x\n",0, video_ctrl.TvdFrameQueue.tvd_frame_array[i].addr[0],video_ctrl.TvdFrameQueue.tvd_frame_array[i].addr[1],video_ctrl.TvdFrameQueue.tvd_frame_array[i].addr[2]);	    

	}

    eLIBs_fioctrl(video_ctrl.pvideo_dev, DRV_TVD_CMD_SET_FRAME_QUEUE, 0, &video_ctrl.TvdFrameQueue);

	video_ctrl.full = video_linklist_manager_init();
    video_ctrl.free = video_linklist_manager_init();
    video_ctrl.full->initial(video_ctrl.full, LISTTYPE_FULL);
    video_ctrl.free->initial(video_ctrl.free, LISTTYPE_FREE);



	{
		video_ctrl.g_disp_yuvbuff.size = video_ctrl.tvd_mode.size.width*video_ctrl.tvd_mode.size.height;
		video_ctrl.g_disp_yuvbuff.Yptr=(__u32 )esMEMS_Palloc( ((video_ctrl.g_disp_yuvbuff.size + 1023)>>10), (MEMS_PALLOC_MODE_BNK_NONE | MEMS_PALLOC_MODE_BND_2K));
		if(video_ctrl.g_disp_yuvbuff.Yptr==NULL)
		{
			VideoPrintf("g_disp_yuvbuff.Yptr fail\n");
			goto error;
		}
		 eLIBs_memset((__u8 *)video_ctrl.g_disp_yuvbuff.Yptr, 0,video_ctrl.g_disp_yuvbuff.size);
		 eLIBs_CleanFlushDCacheRegion((void *)video_ctrl.g_disp_yuvbuff.Yptr, video_ctrl.g_disp_yuvbuff.size);
		 
		video_ctrl.g_disp_yuvbuff.uvptr=(__u32 )esMEMS_Palloc( ((video_ctrl.g_disp_yuvbuff.size/2 + 1023)>>10), (MEMS_PALLOC_MODE_BNK_NONE | MEMS_PALLOC_MODE_BND_2K));
		if(video_ctrl.g_disp_yuvbuff.uvptr==NULL)
		{

			VideoPrintf("g_disp_yuvbuff.uvptr\n");
			goto error;
		}
		eLIBs_memset((__u8 *)video_ctrl.g_disp_yuvbuff.uvptr, 0,video_ctrl.g_disp_yuvbuff.size/2);
		eLIBs_CleanFlushDCacheRegion((void *)video_ctrl.g_disp_yuvbuff.uvptr, video_ctrl.g_disp_yuvbuff.size/2);

	}


    for (i=0;i<VPLY_FRM_Q_SIZE;i++)
  	{
	    //address 0
	    if((video_ctrl.FrameQueue.frame[i].addr[0] = (__u32)esMEMS_Palloc(((video_ctrl.video_src_size + 1023)>>10), (MEMS_PALLOC_MODE_BNK_NONE | MEMS_PALLOC_MODE_BND_2K)))==NULL)
	    {
	    	VideoPrintf("Failed to malloc!\n");
            goto error;
	    }
	    eLIBs_memset((__u8 *)video_ctrl.FrameQueue.frame[i].addr[0], 0, video_ctrl.video_src_size);
	    eLIBs_CleanFlushDCacheRegion((void *)video_ctrl.FrameQueue.frame[i].addr[0], video_ctrl.video_src_size);

	    //address 1
	    if((video_ctrl.FrameQueue.frame[i].addr[1] = (__u32)esMEMS_Palloc(((video_ctrl.video_src_size/2 + 1023)>>10), (MEMS_PALLOC_MODE_BNK_NONE | MEMS_PALLOC_MODE_BND_2K)))==NULL)
	    {
	    	VideoPrintf("Failed to malloc!\n");
			goto error;
	    }
	    eLIBs_memset((__u8 *)video_ctrl.FrameQueue.frame[i].addr[1], 0, video_ctrl.video_src_size/2);
	    eLIBs_CleanFlushDCacheRegion((void *)video_ctrl.FrameQueue.frame[i].addr[1], video_ctrl.video_src_size/2);

		//VideoPrintf("vplaybak buffer[%d]:%x,%x\n",i,video_ctrl.FrameQueue.frame[i].addr[0],video_ctrl.FrameQueue.frame[i].addr[1]);	    
		video_ctrl.FrameQueue.frame[i].frame_id = i;
		//VideoPrintf("video_ctrl.FrameQueue.frame[%d].frame_id=%x\n",i,video_ctrl.FrameQueue.frame[i].frame_id);
		video_ctrl.free->insert_element(video_ctrl.free,i);

	}
     
	video_tvd_disp_init_part_1();
	
	video_ctrl.DI_Source_Config.src_width = video_ctrl.tvd_mode.size.width;
	video_ctrl.DI_Source_Config.src_height = video_ctrl.tvd_mode.size.height; 	
	video_ctrl.DI_Source_Config.type.mod = DI_MB_UVCOMBINE;
	video_ctrl.DI_Source_Config.type.ps = 0 ;

	eLIBs_fioctrl(video_ctrl.fp_di,DI_CMD_CONFIG_SRC,0,(void*)(&video_ctrl.DI_Source_Config));  
	eLIBs_fioctrl(video_ctrl.pvideo_dev, DRV_TVD_CMD_CAPTURE_ON, 0, 0);	   

	video_ctrl.proc_task = esKRNL_TCreate(video_tvd_proc_task, NULL, 0x8000, KRNL_priolevel3);
	VideoPrintf("proc task:%x,%x\n",KRNL_priolevel3,video_ctrl.proc_task);	
	if(video_ctrl.proc_task == 0)
	{
		VideoPrintf("create video_proc_task failed!\n");
		goto error;
	}	
	
    video_ctrl.play_task = esKRNL_TCreate(video_tvd_play_task, NULL, 0x8000, KRNL_priolevel4);
	VideoPrintf("video task:%x,%x\n",KRNL_priolevel4,video_ctrl.play_task);
	if(video_ctrl.play_task == 0)
	{
		VideoPrintf("create video_play_task failed!\n");
		goto error;
	}
	
    return EPDK_OK;

	error:
	video_tvd_dev_exit();
    return EPDK_OK;
	
}




__s32 video_tvd_dev_exit(void)
{
	__u32 arg[3] ;
	__u32 i ;

	if(video_ctrl.play_task)
    {	
		while(1)
		{
			if(esKRNL_TDelReq(video_ctrl.play_task ) == OS_TASK_NOT_EXIST)
		    {
				break;
			}
			esKRNL_TimeDly(1);
		}
		video_ctrl.play_task = 0;
	}  

	if(video_ctrl.proc_task)
    {	
		while(1)
		{
			if(esKRNL_TDelReq(video_ctrl.proc_task ) == OS_TASK_NOT_EXIST)
		    {
				break;
			}
			esKRNL_TimeDly(1);
		}
		video_ctrl.proc_task = 0;
	} 

	if(video_ctrl.free)
	{
		video_ctrl.free->exit(video_ctrl.free);
	}
    if(video_ctrl.full)
    {
    	video_ctrl.full->exit(video_ctrl.full);
    }
    

	if(video_ctrl.pvideo_dev)
	{
	    eLIBs_fioctrl(video_ctrl.pvideo_dev, DRV_TVD_CMD_CAPTURE_OFF, 0, 0);
	    eLIBs_fioctrl(video_ctrl.pvideo_dev, DRV_TVD_CMD_EXIT, 0, 0);//应用程序退出必须调用此步，否则内存没有释放		
	}

	video_tvd_disp_exit();

    for (i = 0 ; i < video_ctrl.TvdFrameQueue.num ; i++)
  	{
        if(video_ctrl.TvdFrameQueue.tvd_frame_array[i].addr[0]&&video_ctrl.video_src_size)
        {
            esMEMS_Pfree((void*)(video_ctrl.TvdFrameQueue.tvd_frame_array[i].addr[0]), (video_ctrl.video_src_size+1023)>>10);
            video_ctrl.TvdFrameQueue.tvd_frame_array[i].addr[0] = NULL;
        }
        if(video_ctrl.TvdFrameQueue.tvd_frame_array[i].addr[1]&&video_ctrl.video_src_size)
        {
            esMEMS_Pfree((void*)(video_ctrl.TvdFrameQueue.tvd_frame_array[i].addr[1]), (video_ctrl.video_src_size/2+1023)>>10);
            video_ctrl.TvdFrameQueue.tvd_frame_array[i].addr[1] = NULL;
        }
    }
    eLIBs_memset(&video_ctrl.TvdFrameQueue, 0, sizeof(__tvd_frame_queue_t));
	
    for (i = 0 ; i < VPLY_FRM_Q_SIZE ; i++)
  	{
        if(video_ctrl.FrameQueue.frame[i].addr[0]&&video_ctrl.video_src_size)
        {
            esMEMS_Pfree((void*)(video_ctrl.FrameQueue.frame[i].addr[0]), (video_ctrl.video_src_size+1023)>>10);
            video_ctrl.FrameQueue.frame[i].addr[0] = NULL;
        }
        if(video_ctrl.FrameQueue.frame[i].addr[1]&&video_ctrl.video_src_size)
        {
            esMEMS_Pfree((void*)(video_ctrl.FrameQueue.frame[i].addr[1]), (video_ctrl.video_src_size/2+1023)>>10);
            video_ctrl.FrameQueue.frame[i].addr[1] = NULL;
        }
    }

	if(video_ctrl.g_disp_yuvbuff.Yptr&&video_ctrl.g_disp_yuvbuff.uvptr)
	{
		esMEMS_Pfree((void *)video_ctrl.g_disp_yuvbuff.Yptr,(video_ctrl.g_disp_yuvbuff.size + 1023)>>10);
		esMEMS_Pfree((void *)video_ctrl.g_disp_yuvbuff.uvptr,(video_ctrl.g_disp_yuvbuff.size/2 + 1023)>>10);

	}
	
    eLIBs_memset(&video_ctrl.FrameQueue, 0, sizeof(__vply_frm_q_t));

	video_ctrl.video_src_size = 0;

  	if(video_ctrl.pvideo_dev)
  	{
  		eLIBs_fclose(video_ctrl.pvideo_dev);
		video_ctrl.pvideo_dev = NULL;
  	}

	if(video_ctrl.fp_di)
	{
		eLIBs_fclose(video_ctrl.fp_di);
		video_ctrl.fp_di = NULL;
	}

	if(video_ctrl.g_fs_mp)
	{
		eLIBs_fclose(video_ctrl.g_fs_mp);
		video_ctrl.g_fs_mp = NULL;
	}

}
//ev_index:0 for csi, 1 for tv in
//tvd_channel: tv0/tv1
//P、N制式由软件自己获取
// system:是否自动识别TVD_SYSTEM_FORMAT_MAX : 是； 其它:否

__s32 video_tvd_in_open(void)
{
	//esMEM_RequestDramUsrMode(DRAM_USER_MODE_ENCODER);
	video_tvd_dev_init();
        
    return EPDK_OK;
}

__s32 video_tvd_in_close(void)
{
	video_tvd_dev_exit();
    VideoPrintf("com_video_in_close\n");	
	//esMEM_ReleaseDramUsrMode(DRAM_USER_MODE_ENCODER);

    return EPDK_OK;
}

__s32 video_tvd_start(void)
{
	video_tvd_in_open();	
	return EPDK_OK;	
}


__s32 video_tvd_stop(void)
{
	video_tvd_in_close();
	return EPDK_OK;
}



__s32 video_tvd_disp_init_part_2(void)
{
    __u32 arg[3]={0};
  
	if(video_ctrl.dir == 0 || video_ctrl.dir == 2 || video_ctrl.dir == 4 || video_ctrl.dir == 6)
	{
		video_ctrl.layer_para.fb.size.width    = video_ctrl.tvd_mode.size.width;	
		video_ctrl.layer_para.fb.size.height   = video_ctrl.tvd_mode.size.height;	
	}
	else if(video_ctrl.dir == 1 || video_ctrl.dir == 3 || video_ctrl.dir == 5 || video_ctrl.dir == 7)
	{
		video_ctrl.layer_para.fb.size.width    = video_ctrl.tvd_mode.size.height;	
		video_ctrl.layer_para.fb.size.height   = video_ctrl.tvd_mode.size.width;
	}

	//设置原图片宽高
	if(video_ctrl.system == TVD_SOURCE_PAL)
	{
   		if(video_ctrl.dir == 0 || video_ctrl.dir == 2 || video_ctrl.dir == 4 || video_ctrl.dir == 6)
		{
	    video_ctrl.layer_para.src_win.x        = 3;
	    video_ctrl.layer_para.src_win.y        = 3;
	    video_ctrl.layer_para.src_win.width    = video_ctrl.tvd_mode.size.width-10;//tvd_mode.size.width;
	    video_ctrl.layer_para.src_win.height   = video_ctrl.tvd_mode.size.height-10;//tvd_mode.size.height;		
	   
		}
		else if(video_ctrl.dir == 1 || video_ctrl.dir == 3 || video_ctrl.dir == 5 || video_ctrl.dir == 7)
		{
		video_ctrl.layer_para.src_win.x		  =3;
		video_ctrl.layer_para.src_win.y		  =3;
		video_ctrl.layer_para.src_win.width	  = video_ctrl.tvd_mode.size.height-10;
		video_ctrl.layer_para.src_win.height   = video_ctrl.tvd_mode.size.width-10;	
		}
	}
	else if(video_ctrl.system == TVD_SOURCE_NTSC)
	{
		if(video_ctrl.dir == 0 || video_ctrl.dir == 2 || video_ctrl.dir == 4 || video_ctrl.dir == 6)
		{
	    video_ctrl.layer_para.src_win.x        = 0;
	    video_ctrl.layer_para.src_win.y        = 0;
	    video_ctrl.layer_para.src_win.width    = video_ctrl.tvd_mode.size.width;//tvd_mode.size.width;
	    video_ctrl.layer_para.src_win.height   = video_ctrl.tvd_mode.size.height;//tvd_mode.size.height;		
	   
		}
		else if(video_ctrl.dir == 1 || video_ctrl.dir == 3 || video_ctrl.dir == 5 || video_ctrl.dir == 7)
		{
		video_ctrl.layer_para.src_win.x		  =0;
		video_ctrl.layer_para.src_win.y		  =0;
		video_ctrl.layer_para.src_win.width	  = video_ctrl.tvd_mode.size.height;
		video_ctrl.layer_para.src_win.height   = video_ctrl.tvd_mode.size.width;	
		}
	}
	
	VideoPrintf("The src of layer is %d,%d,%d,%d\n",\
	video_ctrl.layer_para.src_win.x,video_ctrl.layer_para.src_win.y,\
	video_ctrl.layer_para.src_win.width,video_ctrl.layer_para.src_win.height);


    arg[0] = video_ctrl.h_lyr;
    arg[1] = (__u32)&video_ctrl.layer_para;
    arg[2] = 0;
    eLIBs_fioctrl(video_ctrl.disphd,DISP_CMD_LAYER_SET_PARA,0,(void*)arg);
	if(video_ctrl.layer_top==1)
		{
			VideoPrintf("Set the layer to top\n");
			eLIBs_fioctrl(video_ctrl.disphd,DISP_CMD_LAYER_TOP,0,(void*)arg);
		}
		else
		{
			VideoPrintf("Set the layer to bottom\n");
			eLIBs_fioctrl(video_ctrl.disphd,DISP_CMD_LAYER_BOTTOM,0,(void*)arg);
	}

    return EPDK_OK;	
}

