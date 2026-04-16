#include "beetles_app.h"
//#include "gw_menu.h"

#define FRAME_BUFFER_SIZE (1*64*1024)
#define TEST_H264_FILE__ "d:\\XXX.H264"

__s32 video_decode_file_multiframe(void)
{
	static __s32 count=0;
	__u32 uFreeMemSize=0; 
	ES_FILE* 	fp_video = NULL;
	__s32 		copy_size = 0;
	__u8 	 	num[4]=0;
	__u32 		buffer_len=0;
    robin_open_arg_t arg;
	__s32 ret;
	__u8 i;
	__cedar_media_file_inf * pbuffer;
	__cedar_media_file_inf * pbuffer_backup;
	__u32 cur_file_pos = 0;
	
	__s32 screen_width, screen_height;
	RECT vedio_rect;
	__s32 hvedio_lyr;
	ES_FILE* hdisp;
    __u32 lenth = 0;
/*----------------------------------------------------- */
	hdisp = eLIBs_fopen("b:\\DISP\\DISPLAY", "r");
	if (!hdisp)
	{
		eLIBs_printf("open disp fail...\n");
	}
	eLIBs_printf("open disp success...\n");
    arg.reserve_mem_size = 750*1024;
	ret = robin_open(ROBIN_MODE_VIDEO_MAX, &arg);
	if(EPDK_OK != ret)
	{
		eLIBs_printf("robin_open fail...\n");
		if (hdisp)
		{
			eLIBs_fclose(hdisp);
			hdisp = NULL;
		}	
		return EPDK_FAIL;
	}
	dsk_display_get_size(&screen_width, &screen_height);		
	vedio_rect.x = 0;
	vedio_rect.y = 0;
	vedio_rect.width = screen_width;
	vedio_rect.height = screen_height;
	eLIBs_printf("vedio screen=%d %d %d %d", vedio_rect.x, vedio_rect.y, vedio_rect.width, vedio_rect.height);
	
	hvedio_lyr = robin_request_video_layer(&vedio_rect, 0, 0xff);
	if (!hvedio_lyr)
	{
		eLIBs_printf("robin_request_vedio_layer fail...\n");
		goto l_decode_exit;
		//return EPDK_FAIL;
	}
	
	eLIBs_printf("robin_request_vedio_layer success...\n");
	{
		__s32 ret;
		__u32 arg[3]={0};

		arg[0] = hvedio_lyr;
		ret = eLIBs_fioctrl(hdisp, DISP_CMD_LAYER_BOTTOM, 0, (void*)arg);
		if (0 != ret)
		{
			eLIBs_printf("DISP_CMD_LAYER_BOTTOM fail...\n");
		}
		else
		{
			eLIBs_printf("DISP_CMD_LAYER_BOTTOM success...\n");
		}		
	}
	__here__;
	eLIBs_printf("here");
	/*----------------------------------------------------- */	
	
#if 1	

    //esKRNL_TimeDly(1500);
	eLIBs_printf("open %s\n", TEST_H264_FILE__);
	fp_video = eLIBs_fopen(TEST_H264_FILE__, "rb");
	if(!fp_video)
	{
		eLIBs_printf("=======open logo file fail=========\n");
		//return -1;
		goto l_decode_exit;
	}
	copy_size = eLIBs_fread(num, 1,4, fp_video);
	eLIBs_printf("copy_size=%d\n", copy_size);
	//先读取4个字节startcode 0x00000001
	if(copy_size!=4)
	{
		eLIBs_fclose(fp_video);
		fp_video = 0;
		eLIBs_printf("copy size =%d\n",copy_size);
		goto l_decode_exit;
		//return 0;
	}

	//search next startcode
	{
		__u8 c, c0, c1, c2, c3 , c4= 0;
		while(c != ES_EOF)
		{
			c = eLIBs_fgetc(fp_video);
			c0 = c1;
			c1 = c2;
			c2 = c3;
			c3 = c4;
            c4 = c;
			if(((c0 == 0x00) && (c1== 0x00) && (c2 == 0x00) && (c3 == 0x01)) && (c4 == 0x67 || c4 == 0x41))
			{
				buffer_len = eLIBs_ftell(fp_video) - 5;	//get frame length
				eLIBs_fseek(fp_video, 0, SEEK_SET);
				break;
			}
		}
		if(c == ES_EOF)
		{
			eLIBs_fclose(fp_video);
			fp_video = 0;
			eLIBs_printf("copy size =%d\n",copy_size);
			goto l_decode_exit;
		}
		//return 0;
	}
	eLIBs_printf("buffer_len=0x%x\n", buffer_len);
	
	pbuffer=(__cedar_media_file_inf*)esMEMS_Malloc(0, sizeof(__cedar_media_file_inf));
	eLIBs_printf("pbuffer=%d\n", pbuffer);
	if(pbuffer == 0)
	{
		eLIBs_printf("pbuffer malloc failed\n");
		//return EPDK_FAIL;
		goto l_decode_exit;
	}
	pbuffer->stream_buf_inf.buffer = (__u8 *)esMEMS_Malloc(0, FRAME_BUFFER_SIZE);
	eLIBs_printf("pbuffer->stream_buf_inf.buffer=%d\n", pbuffer->stream_buf_inf.buffer);
	if(!pbuffer->stream_buf_inf.buffer)
	{
		eLIBs_printf("pbuffer->stream_buf_inf.buffer malloc failed\n");
		//return -1;
		goto l_decode_exit;
	}
	eLIBs_memset(pbuffer->stream_buf_inf.buffer,0,FRAME_BUFFER_SIZE);

	pbuffer->stream_buf_inf.buffer[0] = buffer_len & 0x000000ff;//num[0];
	pbuffer->stream_buf_inf.buffer[1] = (buffer_len & 0x0000ff00) >> 8;//num[1];
	pbuffer->stream_buf_inf.buffer[2] = (buffer_len & 0x00ff0000) >> 16;//num[2];
	pbuffer->stream_buf_inf.buffer[3] = (buffer_len & 0xff000000) >> 24;//num[3];
	copy_size = eLIBs_fread(pbuffer->stream_buf_inf.buffer + 4, 1,buffer_len, fp_video);
	eLIBs_printf("copy_size=%d\n", copy_size);
	if(copy_size!=buffer_len)
	{
		eLIBs_fclose(fp_video);
		fp_video = 0;
		esMEMS_Mfree(0, pbuffer->stream_buf_inf.buffer);
		esMEMS_Mfree(0, pbuffer);
		eLIBs_printf("copy_size!=buffer_len\n");
		//return 0;
		goto l_decode_exit;
	}
#endif
	eLIBs_memcpy(pbuffer->file_path, "XXX.H264", 9);
	pbuffer->tag_inf_validflag = 0;
	pbuffer->stream_buf_inf.buffer_len = buffer_len + 4;
	pbuffer->stream_inf.frame_rate = 10000;
	eLIBs_printf("file_path=%s,buffer=0x%x,len=0x%x\n", pbuffer->file_path,pbuffer->stream_buf_inf.buffer,pbuffer->stream_buf_inf.buffer_len);

	robin_set_mediafile(pbuffer);

	eLIBs_printf("before robin_set_play\n");

	robin_set_play();
	pbuffer_backup = pbuffer;
	
	while(1)
	{
		ret = robin_query_buffer();
		if(ret <=0)
		{
			eLIBs_printf("	**********robin_query_buffer failed**************\n");
			esKRNL_TimeDly(1);
			continue;
		}	
		if(buffer_len > ret)
		{
			eLIBs_printf("buffer_len=%d > ret:%d\n",buffer_len,ret);
			eLIBs_printf("	**********robin_query_buffer failed**************\n");
		}
		if(!(count++%30))
		{
			eLIBs_printf("ringbuffer freesize=0x%x(%d)\n",ret,ret);// printf  ringbuffer memory left size
			//uFreeMemSize = esMEMS_FreeMemSize();
			//__msg("left memory=0x%x(%d)\n",uFreeMemSize,uFreeMemSize);//printf system memory left size
		}
		//eLIBs_printf("count = %d\n", count);
		if(ret  < FRAME_BUFFER_SIZE)
		{
		    eLIBs_printf("ringbuffer freesize=0x%x(%d)\n",ret,ret);
			esKRNL_TimeDly(1);
			continue;
		}

        esKRNL_TimeDly(1);
        lenth += pbuffer->stream_buf_inf.buffer_len;
       // eLIBs_printf("lenth = %u\n", lenth);
		if( pbuffer->stream_buf_inf.buffer_len <= FRAME_BUFFER_SIZE ) {
			ret = robin_write_buffer(pbuffer->stream_buf_inf.buffer_len, pbuffer->stream_buf_inf.buffer);
		}
		else {
			eLIBs_printf("frame lenth(%d) large then %d, skip this frame\n", buffer_len, FRAME_BUFFER_SIZE);
		}

//        if(count == 580)
//        {
//            count = 0;
//            eLIBs_fseek(fp_video, 0, SEEK_SET);
//        }

		copy_size = eLIBs_fread(num, 1,4, fp_video);//跳过前面的startcode
		if(copy_size!=4)
		{
			eLIBs_printf("**************copy size =%d**************\n",copy_size);
            
			eLIBs_fclose(fp_video);
			fp_video = 0;
			esMEMS_Mfree(0, pbuffer->stream_buf_inf.buffer);
			pbuffer->stream_buf_inf.buffer = 0;
			esMEMS_Mfree(0, pbuffer);
			pbuffer = 0;
			break;
			//return 0;
		}

		cur_file_pos = eLIBs_ftell(fp_video);
		{
			__u8 c, c0, c1, c2, c3, c4= 0;
			while(c != ES_EOF)
			{
				c = eLIBs_fgetc(fp_video);
				c0 = c1;
				c1 = c2;
				c2 = c3;
				c3 = c4;
                c4 = c;
				if(((c0 == 0x00) && (c1== 0x00) && (c2 == 0x00) && (c3 == 0x01)) && (c4 == 0x67 || c4 == 0x41))
				{
				    //eLIBs_printf("**c0 = 0x%x  c1 = 0x%x  c2 = 0x%x  c3 = 0x%x  c4 = 0x%x *************\n", c0, c1, c2, c3, c4);
					buffer_len = eLIBs_ftell(fp_video)  -cur_file_pos -1;	//get frame length
					eLIBs_fseek(fp_video, cur_file_pos-5, SEEK_SET);
					break;
				}
			}
			if(c == ES_EOF)
			{

                eLIBs_printf("************** c == ES_EOF *************\n");
				eLIBs_fclose(fp_video);
				fp_video = 0;
				esMEMS_Mfree(0, pbuffer->stream_buf_inf.buffer);
				pbuffer->stream_buf_inf.buffer = 0;
				esMEMS_Mfree(0, pbuffer);
				pbuffer = 0;
				break;
			}
			//return 0;
		}
		//eLIBs_printf("buffer_len=0x%x\n", buffer_len);
		//buffer_len = num[0]&0xff|(num[1]&0xff)<<8|(num[2]&0xff)<<16|(num[3]&0xff)<<24;
		if( buffer_len > FRAME_BUFFER_SIZE ) {
			eLIBs_printf(" frame lenth(%d) learge then %d\n", buffer_len, FRAME_BUFFER_SIZE);
			continue;
		}
		eLIBs_memset(pbuffer->stream_buf_inf.buffer,0,FRAME_BUFFER_SIZE);


		pbuffer->stream_buf_inf.buffer[0] = buffer_len & 0x000000ff;//num[0];
		pbuffer->stream_buf_inf.buffer[1] = (buffer_len & 0x0000ff00) >> 8;//num[1];
		pbuffer->stream_buf_inf.buffer[2] = (buffer_len & 0x00ff0000) >> 16;//num[2];
		pbuffer->stream_buf_inf.buffer[3] = (buffer_len & 0xff000000) >> 24;//num[3];
		copy_size = eLIBs_fread(pbuffer->stream_buf_inf.buffer+4, 1,buffer_len, fp_video);
		if(copy_size!=buffer_len)
		{
			eLIBs_printf("**************copy_size!=buffer_len**************\n");
            
			eLIBs_fclose(fp_video);
			fp_video = 0;
			esMEMS_Mfree(0, pbuffer->stream_buf_inf.buffer);
			pbuffer->stream_buf_inf.buffer = 0;
			esMEMS_Mfree(0, pbuffer);
			pbuffer = 0;
			break;
			//return 0;
		}
		pbuffer->stream_buf_inf.buffer_len = buffer_len + 4;
	}
	__here__;
l_decode_exit:	
	esKRNL_TimeDly(200);

	robin_set_stop();
	//robin_close();
	
	if(pbuffer->stream_buf_inf.buffer)
	{
		esMEMS_Mfree(0, pbuffer->stream_buf_inf.buffer);
		pbuffer->stream_buf_inf.buffer = NULL;

	}
	if( pbuffer ) 
	{
		esMEMS_Mfree(0, pbuffer);
		pbuffer = NULL;
	}
	if (hvedio_lyr)
	{   
		robin_release_video_layer(hvedio_lyr);
		hvedio_lyr = NULL;
	}
	if (hdisp)
	{
		eLIBs_fclose(hdisp);
		hdisp = NULL;
	}	
	if(fp_video)
	{
		eLIBs_fclose(fp_video);
		fp_video = NULL;
	}
	__here__;

	return 0;

}

void video_decode_file_entry(void)
{
	esKRNL_TCreate(video_decode_file_multiframe, NULL, 0x8000, KRNL_priolevel3);
}