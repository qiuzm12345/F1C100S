
#include "beetles_app.h"

#if 0
#undef __here__
#undef __msg
#define __msg(...)		do{}while(0)
#define __here__				do{}while(0)
#endif



//#define FRAME_BUFFER_SIZE (3*512*1024)
//#define FRAME_BUFFER_SIZE (512*1024)

#define FRAME_BUFFER_SIZE (64*1024)

#define TEST_H264_FILE__ "f:\\test.h264"
//#define TEST_H264_FILE__ "d:\\mytest.h264"	//

extern void com_print_buf_data(void *buf,__u32 len);
extern __s32  robin_set_mediafile( __cedar_media_file_inf *pbuffer );
extern __s32 robin_set_play(void);
extern __s32 robin_set_stop(void);
extern __s32 robin_query_buffer(void);
extern __s32 robin_write_buffer(__u32 buffer_len, __u8 * buffer);
extern __s32 robin_resize_buffer(void);
extern __s32 robin_set_stream_info(__stream_inf_t* streaminf);
extern __s32 robin_set_stream_media_mode(__u8 tvmode);
extern void robin_set_avs_time(__u32 video_pts);
extern void robin_reset_sys_time(void);

__s32 video_decode_init(void);
__s32 video_decode_exit(void);


__s32 screen_width, screen_height;
RECT vedio_rect;
__hdle hvedio_lyr;
ES_FILE* hdisp;
__cedar_media_file_inf *pbuffer=NULL;
__bool f_h264_playing = 0;
__u32 video_buf_max=0;
__u32 size_mem[20]={0};


__s32 video_decode_init(void)
{
	__s32 ret;
	robin_open_arg_t arg1;
	__msg("%s()\n",__func__);
	hdisp = eLIBs_fopen("b:\\DISP\\DISPLAY", "r");
	if (!hdisp)
	{
		__log("open disp fail...\n");
	}
	__log("open disp success...\n");
	arg1.reserve_mem_size = 750*1024;
	ret = robin_open(ROBIN_MODE_VIDEO_MAX, &arg1);
	if(EPDK_OK != ret)
	{
		__msg("robin_open fail...\n");
		if (hdisp)
		{
			eLIBs_fclose(hdisp);
			hdisp = NULL;
		}
		return EPDK_FAIL;
	}
	//robin_set_rotate_mode(r); 
	dsk_display_get_size(&screen_width, &screen_height);
	vedio_rect.x = 0;
	vedio_rect.y = 0;
	vedio_rect.width = screen_width;
	vedio_rect.height = screen_height;
	__log("vedio screen=%d %d %d %d\n", vedio_rect.x, vedio_rect.y, vedio_rect.width, vedio_rect.height);

	hvedio_lyr = robin_request_video_layer(&vedio_rect, 0, 0xff);
	if (!hvedio_lyr)
	{
		__log("robin_request_vedio_layer fail...\n");
		//goto l_decode_exit;
		return EPDK_FAIL;
	}
	__log("robin_request_vedio_layer success...\n");
	{
		__s32 ret;
		__u32 arg2[3]={0};

		arg2[0] = (__u32)hvedio_lyr;
		ret = eLIBs_fioctrl(hdisp, DISP_CMD_LAYER_BOTTOM, 0, (void*)arg2);
		if (0 != ret)
		{
			__msg("DISP_CMD_LAYER_BOTTOM fail...\n");
		}
		else
		{
			__msg("DISP_CMD_LAYER_BOTTOM success...\n");
		}
	}
	/*----------------------------------------------------- */

	pbuffer=(__cedar_media_file_inf*)esMEMS_Malloc(0, sizeof(__cedar_media_file_inf));
	if(pbuffer == 0)
	{
		__log("pbuffer malloc failed\n");
		return EPDK_FAIL;
	}
	eLIBs_memcpy(pbuffer->file_path, "XXX.H264", 9);
	pbuffer->tag_inf_validflag = 0;
	//pbuffer->stream_buf_inf.frame_rate = 30;
	__here__;
	robin_set_mediafile(pbuffer);
	//robin_set_rotate_mode(r);
	__here__;
	ret = robin_set_play();
	__here__;
	//robin_set_cmd_play();
	__here__;
	esKRNL_TimeDly(10);
	video_buf_max=0;
	eLIBs_memset(size_mem, 0, sizeof(size_mem));
	__here__;
	return EPDK_OK;
}



__s32 video_decode_play(__u8 *buf, __u32 size, __u32 w, __u32 h, __u32 r)
{
	__s32 ret;
	__u8 *head = NULL;
	__u8  *file_buf = NULL;
	eLIBs_printf("P-V: %d\n", size);

	file_buf = esMEMS_Malloc(0, 1*1024*1024);
	if(file_buf == NULL)
	{
       __log("error file_buf == NULL\n"); 
	}
	eLIBs_memset(file_buf, 0x0, 1*1024*1024);

    while(1)
    {
        ret = robin_query_buffer();
        //__msg("ret==0x%x==%d\n", ret, ret);
        //if(ret >= (len+4))
        if(ret <= 10)
        {
            break;
        }
        __log(" **********robin_query_buffer failed**************\n");
        esKRNL_TimeDly(2);
    }

	head = (__u8*)&size;
	memcpy(file_buf,head,4);
	memcpy(file_buf+4,buf,size);
    ret = robin_write_buffer(size+4, file_buf);
    //__log("app time[%d]\n", esKRNL_TimeGet()*10);
    //esKRNL_TimeDly(5);
    esMEMS_Mfree(0, file_buf);

	return EPDK_OK;
}

__s32 video_decode_exit(void)
{
	__msg("%s()\n",__func__);
	while(f_h264_playing)
	{
		esKRNL_TimeDly(10);
	}

	__here__;
	robin_set_stop();
	__here__;
	if(pbuffer )
	{
		esMEMS_Mfree(0, pbuffer);
		pbuffer = NULL;
	}
	__here__;
	robin_set_cmd_stop();
	__here__;
	if(hvedio_lyr)
	{
		robin_release_video_layer(hvedio_lyr);
		hvedio_lyr = NULL;
	}
	__here__;
	if(hdisp)
	{
		eLIBs_fclose(hdisp);
		hdisp = NULL;
	}
	__here__;
	robin_close();
	__here__;
	return 0;
}

__s32 video_decode_file(void)
{
	__u8 times, head[4], *file_buf;
	__s32 ret;
	__u32 file_len, read_len, len,buffer_len;
	ES_FILE *fp_video = NULL;
	__msg("%s()\n\n", __func__);
	__log("open %s\n", TEST_H264_FILE__);
	fp_video = eLIBs_fopen(TEST_H264_FILE__, "rb");
	if(!fp_video)
	{
		__msg("H264 file fail!!!\n");
		return EPDK_FAIL;
	}
	eLIBs_fseek(fp_video, 0, SEEK_END);
	file_len = eLIBs_ftell(fp_video);
	__log("file_len==%d\n", file_len);
	eLIBs_fseek(fp_video, 0, SEEK_SET);
	read_len = 0;
	file_buf = esMEMS_Malloc(0, 1*1024*1024);
	if(file_buf == NULL)
	{
       __log("error file_buf == NULL\n"); 
	}
	eLIBs_memset(file_buf, 0x0, 1*1024*1024);
	times = 0;
	while(read_len < file_len)
	{
		//__here__;
		//__msg("times==%d\n", times);
		//__msg("to read 4B\n");
		
		//eLIBs_fread(head, 1,4, fp_video);
		eLIBs_fread(file_buf, 1,4, fp_video);
		read_len += 4;
		len = file_buf[0]&0xff|(file_buf[1]&0xff)<<8|(file_buf[2]&0xff)<<16|(file_buf[3]&0xff)<<24;
		//len = *(__u32*)head;
		//__log("len==0x%x,buffer_len:0x%x\n", len, buffer_len);
		if((read_len+len) > file_len)
		{
			break;
		}
		//__msg("to read %dB\n", len);
		//eLIBs_fread(file_buf, 1, len, fp_video);
		eLIBs_fread(file_buf+4, 1, len, fp_video);
		//__msg("got %dB from file\n",len);
		while(1)
		{
			ret = robin_query_buffer();
			//__msg("ret==0x%x==%d\n", ret, ret);
			//if(ret >= (len+4))
			if(ret <= 10)
			{
				break;
			}
			__log("	**********robin_query_buffer failed**************\n");
			esKRNL_TimeDly(2);
		}
		//__msg("to write decoder buffer 4B\n");
		//ret = robin_write_buffer(4, head);
		//__msg("\n to write decoder buffer %dB\n", len);
		ret = robin_write_buffer(len+4, file_buf);
		read_len += len;
		__msg("\n read_len==%d\n", read_len);
		//__log("app time[%d]\n", esKRNL_TimeGet()*10);
		//esKRNL_TimeDly(5);
		eLIBs_memset(file_buf, 0x0, 1*1024*1024);
		times ++;
	}
	__msg("decode file end\n");
	esMEMS_Mfree(0, file_buf);
	return EPDK_OK;
}
