
#include "video_uvc.h"

extern __com_video_ctrl_t video_ctrl ;

static __s32 __generate_frame_id(__s32 index)
{
    __s32 prefix = 0xff%16;
    __s32 frame_id;
    frame_id = (prefix<<4 | index);
    return frame_id;
}

static void video_uvc_proc_task(void * p_arg)
{
	__s32 frame_idx;
	__webcam_frame_t *currframe;
	__s32 ret;

	_jpeg_frame_info jpeg_info;
	__u8 is_first_frame = 0;
	
	while(1)
	{
		if(esKRNL_TDelReq(EXEC_prioself) == OS_TASK_DEL_REQ)
		{
   			goto EXIT_TASK;
		}

		//try to get video frame from uvc module
        if( EPDK_OK != eLIBs_fioctrl(video_ctrl.uvc_dev, DRV_WEBCAM_CMD_REQUEST_FRAME, 0, &currframe)) 
        {
            esKRNL_TimeDly(1);
            continue;
        }

		jpeg_info.jpegData=(void *)currframe->addr[0];
		jpeg_info.jpegData_len=*(__u32 *)(currframe->addr[0]+640*480-4);

		//VideoPrintf("jpegData is %08x,jpegData_len is %d\n",
			//jpeg_info.jpegData,jpeg_info.jpegData_len);


		if(is_first_frame == 0)
		{
			ES_FILE *jpegfile;
			jpegfile=eLIBs_fopen("f:\\first.jpg","wb");
			if(jpegfile)
			{
				VideoPrintf("Create first.jpg successed\n");			
				eLIBs_fwrite(jpeg_info.jpegData,1,jpeg_info.jpegData_len,jpegfile);
				eLIBs_fclose(jpegfile);				
			}
			is_first_frame++;
		}
			
		//get frame from free FrameQuene
		esKRNL_SchedLock();
		frame_idx = video_ctrl.free->delete_element(video_ctrl.free);
		esKRNL_SchedUnlock();
		
     	if ( frame_idx != -1 )
		{

			jpeg_info.pic_height = 0;
			jpeg_info.pic_width = 0;

			jpeg_info.y_buf = (__u8*)video_ctrl.FrameQueue.frame[frame_idx].addr[0];
			jpeg_info.c_buf = (__u8*)video_ctrl.FrameQueue.frame[frame_idx].addr[1];


			//VideoPrintf("jpeg_info.y_buf is %08x\n",jpeg_info.y_buf);
			//VideoPrintf("jpeg_info.c_buf is %08x\n",jpeg_info.c_buf);

			ret = esMODS_MIoctrl(video_ctrl.jpeg_mid, MPEJ_CODEC_CMD_DECODER, 0, (void *)&jpeg_info);
			if(ret != EPDK_OK)
			{
				VideoPrintf("jpeg decode failed!\n");
				esKRNL_SchedLock();
				video_ctrl.free->insert_element(video_ctrl.free, frame_idx);
				esKRNL_SchedUnlock();
				eLIBs_fioctrl(video_ctrl.uvc_dev, DRV_WEBCAM_CMD_RELEASE_FRAME,currframe->frame_id, NULL);
	            esKRNL_TimeDly(1);
	            continue;
			}
			
			//VideoPrintf("height = %d, width = %d.\n", jpeg_info.pic_height, jpeg_info.pic_width);

			if(is_first_frame == 1)
			{
				ES_FILE *yfile;
				ES_FILE *uvfile;				
				yfile=eLIBs_fopen("f:\\y.dat","wb");
				if(yfile)
				{
					VideoPrintf("Create y.dat successed\n");			
					eLIBs_fwrite((void *)jpeg_info.y_buf,1,jpeg_info.pic_height*jpeg_info.pic_width,yfile);
					eLIBs_fclose(yfile);				
				}
				uvfile=eLIBs_fopen("f:\\uv.dat","wb");
				if(uvfile)
				{
					VideoPrintf("Create uv.dat successed\n");			
					eLIBs_fwrite((void *)jpeg_info.c_buf,1,jpeg_info.pic_height*jpeg_info.pic_width,uvfile);
					eLIBs_fclose(uvfile);				
				}				
				is_first_frame++;
			}
			

			//set frame to full FrameQuene
			esKRNL_SchedLock();
        	video_ctrl.full->insert_element(video_ctrl.full, frame_idx);
			esKRNL_SchedUnlock();
			//VideoPrintf("frame_idx is %d\n",frame_idx);
			
			eLIBs_fioctrl(video_ctrl.uvc_dev, DRV_WEBCAM_CMD_RELEASE_FRAME,currframe->frame_id, NULL);
		}
		else
		{
			eLIBs_fioctrl(video_ctrl.uvc_dev, DRV_WEBCAM_CMD_RELEASE_FRAME,currframe->frame_id, NULL);
		}
		esKRNL_TimeDly(1);

	}


EXIT_TASK:       
	esKRNL_TDel(EXEC_prioself);   
	
}
static void video_uvc_play_task(void * p_arg)
{
	__u32 arg[3]={0};
	__s32 frame_idx ;
	__tvd_frame_t *p_tmp_buf;
	__vply_frm_q_t frmQueue;
	__u8 open_disp_f = 0;
	
	eLIBs_memset((void *)&frmQueue,0,sizeof(__vply_frm_q_t));

	arg[0] = video_ctrl.h_lyr;
    arg[1] = 0;
    arg[2] = 0;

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
			//VideoPrintf("frame_idx is %d\n",frame_idx);

			if( frame_idx == -1)
			{
				esKRNL_TimeDly(1);
				continue ;
			}	
			eLIBs_memcpy((void*)&frmQueue.frame[frmQueue.nextReq],(void*)&video_ctrl.FrameQueue.frame[frame_idx],sizeof(__webcam_frame_t));
			frmQueue.curShow = frmQueue.nextReq;
            frmQueue.isShown[frmQueue.curShow] = EPDK_FALSE;
            frmQueue.nextReq = (frmQueue.nextReq + 1) % VPLY_FRM_Q_SIZE;
            frmQueue.frmNum++;
		}

		if(frmQueue.isShown[frmQueue.curShow] == EPDK_FALSE) 
        {
			p_tmp_buf = &frmQueue.frame[frmQueue.curShow];
			
			video_ctrl.layer_para.fb.addr[0]       = p_tmp_buf->addr[0];
            video_ctrl.layer_para.fb.addr[1]       = p_tmp_buf->addr[1];
			
			if(open_disp_f == 0) //开启的早了进入avin会花屏
			{
				eLIBs_fioctrl(video_ctrl.disphd,DISP_CMD_LAYER_OPEN,0,(void*)arg);
				open_disp_f++;
			}
			
			#if 0			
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
			#endif
			
		    arg[0] = video_ctrl.h_lyr;
		    arg[1] = (__u32)&video_ctrl.layer_para;
		    arg[2] = 0;
			eLIBs_fioctrl(video_ctrl.disphd,DISP_CMD_LAYER_SET_PARA,0,(void*)arg);
			
            frmQueue.isShown[frmQueue.curShow] = EPDK_TRUE;

        }

		if(frmQueue.frmNum < 2)
		{ 
            esKRNL_TimeDly(1);
            continue;
        }
		
		esKRNL_SchedLock();
		video_ctrl.free->insert_element(video_ctrl.free, frmQueue.frame[frmQueue.nextRel].frame_id);
		esKRNL_SchedUnlock();
		VideoPrintf("frame_idx is %d\n",frame_idx);
		
		frmQueue.nextRel = (frmQueue.nextRel + 1) % VPLY_FRM_Q_SIZE;
		frmQueue.frmNum--;

        esKRNL_TimeDly(1);   			
             
	}
	
EXIT_TASK:        
    
   	esKRNL_TDel(EXEC_prioself);   
}

__s32 video_uvc_disp_init(void)
{
    __u32 arg[3]={0};
	
    video_ctrl.disphd = eLIBs_fopen("b:\\DISP\\DISPLAY", "r+");
    if(!video_ctrl.disphd)
    {
        VideoPrintf("open display device fail!\n");
        goto error;
    }
        
    video_ctrl.layer_para.fb.addr[0]       = video_ctrl.WebcamFrameQueue.webcam_frame_array[0].addr[0];
    video_ctrl.layer_para.fb.addr[1]       = video_ctrl.WebcamFrameQueue.webcam_frame_array[0].addr[1];
  
    if(video_ctrl.dir == 0 || video_ctrl.dir == 2)
    {
    	video_ctrl.layer_para.fb.size.width    = video_ctrl.webcam_mode.size.width;	
		video_ctrl.layer_para.fb.size.height   = video_ctrl.webcam_mode.size.height;
		
    }
	else if(video_ctrl.dir == 1 || video_ctrl.dir == 3)
	{
    	video_ctrl.layer_para.fb.size.width    = video_ctrl.webcam_mode.size.height;	
		video_ctrl.layer_para.fb.size.height   = video_ctrl.webcam_mode.size.width;

	}
		
	video_ctrl.layer_para.fb.mode          = DISP_MOD_MB_UV_COMBINED;
    video_ctrl.layer_para.fb.format        = DISP_FORMAT_YUV422;
    video_ctrl.layer_para.fb.br_swap       = 0;
    video_ctrl.layer_para.fb.seq           = DISP_SEQ_UYVY;
    video_ctrl.layer_para.ck_enable        = 0;
    video_ctrl.layer_para.alpha_en         = 1;
    video_ctrl.layer_para.alpha_val        = 0xff;
    video_ctrl.layer_para.pipe             = 0;

	//设置原图片宽高
    if(video_ctrl.dir == 0 || video_ctrl.dir == 2)
	{
	    video_ctrl.layer_para.src_win.x        = 0;
	    video_ctrl.layer_para.src_win.y        = 0;
	    video_ctrl.layer_para.src_win.width    = video_ctrl.webcam_mode.size.width;//webcam_mode.size.width;
	    video_ctrl.layer_para.src_win.height   = video_ctrl.webcam_mode.size.height;//webcam_mode.size.height;		
	   
	}
	else if(video_ctrl.dir == 1 || video_ctrl.dir == 3)
	{
		video_ctrl.layer_para.src_win.x		  =0;
		video_ctrl.layer_para.src_win.y		  =0;
		video_ctrl.layer_para.src_win.width	  = video_ctrl.webcam_mode.size.height;
		video_ctrl.layer_para.src_win.height  = video_ctrl.webcam_mode.size.width;	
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
	video_uvc_disp_exit();
    return EPDK_OK;
	
		
}

__s32 video_uvc_disp_exit(void)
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
__s32 video_uvc_dev_init(void)
{
    __s32 i;
    __u32 mod_num=0;
    __webcam_mode_all_t uvc_mode_all;
	__tvd_config_para_t config_para;


    
	video_ctrl.uvc_dev = eLIBs_fopen("b:\\UVC\\WEBCAM","r+");
	if(video_ctrl.uvc_dev == NULL)
	{
		VideoPrintf("uvc driver open failed\n");
		goto error;
	}

    eLIBs_fioctrl(video_ctrl.uvc_dev, DRV_WEBCAM_CMD_INIT, 0, 0);
    eLIBs_fioctrl(video_ctrl.uvc_dev, DRV_WEBCAM_CMD_GET_MODE_ALL, 0, &uvc_mode_all);
    for (i = 0; i<uvc_mode_all.number; i++){
        VideoPrintf("#########################\n");
        VideoPrintf("### mode %d ###\n", i);
        VideoPrintf("# size: %dx%d\n", 				uvc_mode_all.webcam_mode[i].size.width, uvc_mode_all.webcam_mode[i].size.height);
        VideoPrintf("# frame_rate: %d\n", 		uvc_mode_all.webcam_mode[i].frame_rate);
        VideoPrintf("# color_format: %d\n", 	uvc_mode_all.webcam_mode[i].color_format);
        VideoPrintf("# frame_period: %d\n", 	uvc_mode_all.webcam_mode[i].frame_period);
        VideoPrintf("# component_seq: %d\n", 	uvc_mode_all.webcam_mode[i].component_seq);
        VideoPrintf("# store_mode: %d\n", 		uvc_mode_all.webcam_mode[i].store_mode);
        VideoPrintf("# color_space: %d\n", 		uvc_mode_all.webcam_mode[i].color_space);
        VideoPrintf("#########################\n");
    }
    mod_num = 0;
    eLIBs_fioctrl(video_ctrl.uvc_dev, DRV_WEBCAM_CMD_SET_MODE, 0, &(uvc_mode_all.webcam_mode[mod_num]));

    //取得当前模式
    eLIBs_fioctrl(video_ctrl.uvc_dev, DRV_WEBCAM_CMD_GET_MODE, 0, &video_ctrl.webcam_mode);
    VideoPrintf("color_fmt=%d:%dx%d@%d\n",video_ctrl.webcam_mode.color_format, video_ctrl.webcam_mode.size.width, video_ctrl.webcam_mode.size.height, video_ctrl.webcam_mode.frame_rate);


    video_ctrl.WebcamFrameQueue.num = WEBCAM_BUFFER_NUM; 
	
    video_ctrl.video_src_size = video_ctrl.webcam_mode.size.width*video_ctrl.webcam_mode.size.height;//for YUV422(/420)_UV_CB
    VideoPrintf("video_ctrl.video_src_size=%dkByte\n",video_ctrl.video_src_size/1024);

    for (i=0;i<video_ctrl.WebcamFrameQueue.num;i++)
  	{
	    //address 0
	    if((video_ctrl.WebcamFrameQueue.webcam_frame_array[i].addr[0] = (__u32)esMEMS_Palloc(((video_ctrl.video_src_size + 1023)>>10), (MEMS_PALLOC_MODE_BNK_NONE | MEMS_PALLOC_MODE_BND_2K)))==NULL)
	    {
	    	VideoPrintf("Failed to malloc!\n");
            goto error;
	    }
	    eLIBs_memset((__u8 *)video_ctrl.WebcamFrameQueue.webcam_frame_array[i].addr[0], 0, video_ctrl.video_src_size);
	    eLIBs_CleanFlushDCacheRegion((void *)video_ctrl.WebcamFrameQueue.webcam_frame_array[i].addr[0], video_ctrl.video_src_size);

	    //address 1
	    if((video_ctrl.WebcamFrameQueue.webcam_frame_array[i].addr[1] = (__u32)esMEMS_Palloc(((video_ctrl.video_src_size/2 + 1023)>>10), (MEMS_PALLOC_MODE_BNK_NONE | MEMS_PALLOC_MODE_BND_2K)))==NULL)
	    {
	    	VideoPrintf("Failed to malloc!\n");
			goto error;
	    }
	    eLIBs_memset((__u8 *)video_ctrl.WebcamFrameQueue.webcam_frame_array[i].addr[1], 0, video_ctrl.video_src_size/2);
	    eLIBs_CleanFlushDCacheRegion((void *)video_ctrl.WebcamFrameQueue.webcam_frame_array[i].addr[1], video_ctrl.video_src_size/2);

	    video_ctrl.WebcamFrameQueue.webcam_frame_array[i].frame_id = __generate_frame_id(i);
	    VideoPrintf("request frame id %d = %x\n",i,video_ctrl.WebcamFrameQueue.webcam_frame_array[i].frame_id );
	    video_ctrl.WebcamFrameQueue.webcam_frame_array[i].bProgressiveSrc = 0; //bProgressiveSrc;  值由csidrv决定，这里随便赋值
	    video_ctrl.WebcamFrameQueue.webcam_frame_array[i].bTopFieldFirst = 0;   //bTopFieldFirst;
	    video_ctrl.WebcamFrameQueue.webcam_frame_array[i].eAspectRatio = 0;     //eAspectRatio;
	    video_ctrl.WebcamFrameQueue.webcam_frame_array[i].color_format = video_ctrl.webcam_mode.color_format;
	    video_ctrl.WebcamFrameQueue.webcam_frame_array[i].src_rect.width = video_ctrl.WebcamFrameQueue.webcam_frame_array[i].dst_rect.width = video_ctrl.webcam_mode.size.width;
	    video_ctrl.WebcamFrameQueue.webcam_frame_array[i].src_rect.height = video_ctrl.WebcamFrameQueue.webcam_frame_array[i].dst_rect.height = video_ctrl.webcam_mode.size.height;
	    video_ctrl.WebcamFrameQueue.webcam_frame_array[i].frame_rate = video_ctrl.webcam_mode.frame_rate;
	    video_ctrl.WebcamFrameQueue.webcam_frame_array[i].uPts = 0;   //pts;
	    video_ctrl.WebcamFrameQueue.webcam_frame_array[i].bPtsValid = 1;
	    video_ctrl.WebcamFrameQueue.webcam_frame_array[i].component_seq = video_ctrl.webcam_mode.component_seq;;
	    video_ctrl.WebcamFrameQueue.webcam_frame_array[i].store_mode = video_ctrl.webcam_mode.store_mode;
	    VideoPrintf("buffer%d:%x,%x,%x\n",0, video_ctrl.WebcamFrameQueue.webcam_frame_array[i].addr[0],video_ctrl.WebcamFrameQueue.webcam_frame_array[i].addr[1],video_ctrl.WebcamFrameQueue.webcam_frame_array[i].addr[2]);	    

	}

    eLIBs_fioctrl(video_ctrl.uvc_dev, DRV_WEBCAM_CMD_SET_FRAME_QUEUE, 0, &video_ctrl.WebcamFrameQueue);

	video_ctrl.full = video_linklist_manager_init();
    video_ctrl.free = video_linklist_manager_init();
    video_ctrl.full->initial(video_ctrl.full, LISTTYPE_FULL);
    video_ctrl.free->initial(video_ctrl.free, LISTTYPE_FREE);


    for (i=0;i<VPLY_FRM_Q_SIZE;i++)
  	{
	    //address 0
	    if((video_ctrl.FrameQueue.frame[i].addr[0] = (__u32)esMEMS_Palloc(1280*800>>10, 0))==NULL)
	    {
	    	VideoPrintf("Failed to malloc!\n");
            goto error;
	    }
	    eLIBs_memset((__u8 *)video_ctrl.FrameQueue.frame[i].addr[0], 0, video_ctrl.video_src_size);
	    eLIBs_CleanFlushDCacheRegion((void *)video_ctrl.FrameQueue.frame[i].addr[0], video_ctrl.video_src_size);

	    //address 1
	    if((video_ctrl.FrameQueue.frame[i].addr[1] = (__u32)esMEMS_Palloc(1280*800>>10, 0))==NULL)
	    {
	    	VideoPrintf("Failed to malloc!\n");
			goto error;
	    }
	    eLIBs_memset((__u8 *)video_ctrl.FrameQueue.frame[i].addr[1], 0, video_ctrl.video_src_size);
	    eLIBs_CleanFlushDCacheRegion((void *)video_ctrl.FrameQueue.frame[i].addr[1], video_ctrl.video_src_size);

		//VideoPrintf("vplaybak buffer[%d]:%x,%x\n",i,video_ctrl.FrameQueue.frame[i].addr[0],video_ctrl.FrameQueue.frame[i].addr[1]);	    
		video_ctrl.FrameQueue.frame[i].frame_id = i;
		//VideoPrintf("video_ctrl.FrameQueue.frame[%d].frame_id=%x\n",i,video_ctrl.FrameQueue.frame[i].frame_id);
		video_ctrl.free->insert_element(video_ctrl.free,i);

	}
     
	video_uvc_disp_init();
 
	eLIBs_fioctrl(video_ctrl.uvc_dev, DRV_WEBCAM_CMD_CAPTURE_ON, 0, 0);	   

	video_ctrl.proc_task = esKRNL_TCreate(video_uvc_proc_task, NULL, 0x8000, KRNL_priolevel3);
	VideoPrintf("proc task:%x,%x\n",KRNL_priolevel3,video_ctrl.proc_task);	
	if(video_ctrl.proc_task == 0)
	{
		VideoPrintf("create video_proc_task failed!\n");
		goto error;
	}	
	
    video_ctrl.play_task = esKRNL_TCreate(video_uvc_play_task, NULL, 0x8000, KRNL_priolevel4);
	VideoPrintf("video task:%x,%x\n",KRNL_priolevel4,video_ctrl.play_task);
	if(video_ctrl.play_task == 0)
	{
		VideoPrintf("create video_play_task failed!\n");
		goto error;
	}
	
    return EPDK_OK;

	error:
	video_uvc_dev_exit();
    return EPDK_OK;
	
}

__s32 video_uvc_dev_exit(void)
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
    

	if(video_ctrl.uvc_dev)
	{
	    eLIBs_fioctrl(video_ctrl.uvc_dev, DRV_WEBCAM_CMD_CAPTURE_OFF, 0, 0);
	    eLIBs_fioctrl(video_ctrl.uvc_dev, DRV_WEBCAM_CMD_EXIT, 0, 0);//应用程序退出必须调用此步，否则内存没有释放		
	}

	video_uvc_disp_exit();

    for (i = 0 ; i < video_ctrl.WebcamFrameQueue.num ; i++)
  	{
        if(video_ctrl.WebcamFrameQueue.webcam_frame_array[i].addr[0]&&video_ctrl.video_src_size)
        {
            esMEMS_Pfree((void*)(video_ctrl.WebcamFrameQueue.webcam_frame_array[i].addr[0]), (video_ctrl.video_src_size+1023)>>10);
            video_ctrl.WebcamFrameQueue.webcam_frame_array[i].addr[0] = NULL;
        }
        if(video_ctrl.WebcamFrameQueue.webcam_frame_array[i].addr[1]&&video_ctrl.video_src_size)
        {
            esMEMS_Pfree((void*)(video_ctrl.WebcamFrameQueue.webcam_frame_array[i].addr[1]), (video_ctrl.video_src_size/2+1023)>>10);
            video_ctrl.WebcamFrameQueue.webcam_frame_array[i].addr[1] = NULL;
        }
    }
    eLIBs_memset(&video_ctrl.WebcamFrameQueue, 0, sizeof(__tvd_frame_queue_t));
	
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
	
    eLIBs_memset(&video_ctrl.FrameQueue, 0, sizeof(__vply_frm_q_t));

	video_ctrl.video_src_size = 0;

  	if(video_ctrl.uvc_dev)
  	{
  		eLIBs_fclose(video_ctrl.uvc_dev);
		video_ctrl.uvc_dev = NULL;
  	}


}

__s32 video_uvc_open(void)
{
    VideoPrintf("video_uvc_open\n");	
	video_uvc_dev_init();
    return EPDK_OK;
}

__s32 video_uvc_close(void)
{
	video_uvc_dev_exit();
    VideoPrintf("video_uvc_close\n");	
    return EPDK_OK;
}

__s32 video_uvc_start(void)
{
    VideoPrintf("video_uvc_start\n");	
	video_uvc_open();	
	return 0;	
}


__s32 video_uvc_stop(void)
{
    VideoPrintf("video_uvc_stop\n");	
	video_uvc_close();
	return 0;
}





