#include "fat_virtual_disk_media.h"
#ifdef USBD_VIRTUAL_ONE_DISK_LUN
#include "fat_virtual_disk.h"
#include "udc_platform_os.h"
__wave_header_t0 WavFileHdr;
virtual_disk_dev_buf_manager_t virtual_disk_CircleBuf;
#ifndef MEDIA_USE_APPLAYER_SEND_DATA
__u8 * media_buff = NULL;
static ES_FILE *p_hdl_audio = NULL;
#define FILE_BUF_SIZE	1024*1024
static __u8 RecMemTaskPrio = 0;
static __krnl_event_t *virtual_media_thread_sleep;
int audio_record_thread(void)
{
	__s32   ret = EPDK_FAIL;
	ret = eLIBs_fioctrl(p_hdl_audio, AUDIO_DEV_CMD_START, 0,0);
	if(EPDK_FAIL == ret)
	{ 
		__log("AUDIO_DEV_CMD_START failed====\n");
	}
	while(1)
	{ 
		__u8 err = 0;
        if(esKRNL_TDelReq(EXEC_prioself) == OS_TASK_DEL_REQ)
        {
            __log("delete audio decoder main task!\n");
			eLIBs_fioctrl(p_hdl_audio, AUDIO_DEV_CMD_STOP, 0, 0);
            goto task_exit;
        }
		/*1. certificate available length to output*/
		ret = eLIBs_fioctrl(p_hdl_audio, AUDIO_DEV_CMD_QUERY_BUFSIZE, AUDIO_DEV_QUERY_BUF_SIZE_DATA,0); 
		if( 0 == ret)
		{ 
			esKRNL_SemPend(virtual_media_thread_sleep, 2, &err);
			continue; 
		}
		//__log("data len =%d\n",ret);
		/*2.read data to audio buffer*/
		ret = eLIBs_fioctrl(p_hdl_audio, AUDIO_DEV_CMD_READ_DATA, ret, media_buff);		
		virtual_disk_CircleBufWrite(&virtual_disk_CircleBuf, media_buff, ret);
		esKRNL_SemPend(virtual_media_thread_sleep, 2, &err);
	}
task_exit:	
    esKRNL_TDel(EXEC_prioself);
}
static int virtual_disk_audio_init(void)
{
	static __u32 temp=0;
	__audio_dev_para_t ply_para	= {0};
	__s32   ret = EPDK_FAIL;
	int init = 0;

	p_hdl_audio = eLIBs_fopen("b:\\AUDIO\\REC", "r+");
	if(NULL == p_hdl_audio)
	{ 
		__log("AUDIO_REC open failed!!!!!!!!!!!!!\n");
		return -1; 
	}
	__log("AUDIO_REC open ok!!!!!!!!!!!!!\n");
	
	media_buff = (__u8 *)USB_OS_MALLOC(FILE_BUF_SIZE);
	if(NULL == media_buff)
	{ 
		if(p_hdl_audio)	
		{
		   eLIBs_fclose(p_hdl_audio);
		}
		__log("PCM file buffer request failed !!!!!!!!!!!!!\n");
		return -1; 
	}
	__log("PCM file buffer request ok !!!!!!!!!!!!!\n");

	ply_para.chn = 2;
	ply_para.bps = 16;
	ply_para.fs = 44100;
	
	ret = eLIBs_fioctrl(p_hdl_audio, AUDIO_DEV_CMD_SET_PARA, 0, &ply_para); 
	if(EPDK_FAIL == ret)
	{
		__log("AUDIO_DEV_CMD_SET_PARA failed1====\n"); 
		return -1;
	}

	ret = eLIBs_fioctrl(p_hdl_audio, AUDIO_DEV_CMD_REG_USERMODE, AUDIO_REC_USR_LINEIN,0); 

	eLIBs_fioctrl(p_hdl_audio, AUDIO_DEV_CMD_SET_SAMPCNT, 0,0);
	ret = eLIBs_fioctrl(p_hdl_audio, AUDIO_DEV_CMD_GET_VOLUME, 0,0);
	__log("GET_VOLUME = %d",ret);

	USB_OS_MEMSET(&WavFileHdr, 0x00, sizeof(WavFileHdr));
	WavFileHdr.uRiffFcc = ('R'<<0) | ('I'<<8) | ('F'<<16) | ('F'<<24);
	WavFileHdr.uFileLen = USBD_VIRTUAL_DEST_FILE_SIZE - 8;// sizeof(__wave_header_adpcm_t)??¡À?¡Á¡é¨°a¨°ao¨ª???y¦Ì?¡Á??¨²¨ºy¨°???2?DD,???¡ã¨®|??¨º?48¡Á??¨².¡À?D???¨¨£¤?a¨º?¦Ì?8¡Á??¨²; //512;512 - 464

	WavFileHdr.uWaveFcc = ('W'<<0) | ('A'<<8) | ('V'<<16) | ('E'<<24);
	WavFileHdr.uFmtFcc = ('f'<<0) | ('m'<<8) | ('t'<<16) | (' '<<24);
	WavFileHdr.uFmtDataLen = 16;
	WavFileHdr.uWavEncodeTag = 0x01;
	WavFileHdr.uChannels = ply_para.chn;
	WavFileHdr.uSampleRate = ply_para.fs;
	WavFileHdr.uBlockAlign = ply_para.chn*(ply_para.bps/8);
	WavFileHdr.uBitsPerSample = ply_para.bps;//ply_para.bps;//adpcm = 4

	WavFileHdr.uBytesPerSec = ply_para.fs * WavFileHdr.uBlockAlign;

	WavFileHdr.uDataFcc = ('d'<<0) | ('a'<<8) | ('t'<<16) | ('a'<<24);
	WavFileHdr.uSampDataSize = USBD_VIRTUAL_DEST_FILE_SIZE - sizeof(WavFileHdr);

	virtual_media_thread_sleep = esKRNL_SemCreate(0);
	virtual_disk_CircleBufCreate(&virtual_disk_CircleBuf, USBD_VIRTUAL_LOOP_BUFF_SIZE);
	RecMemTaskPrio = esKRNL_TCreate(audio_record_thread, 0, 0x800, (0x00 | 0x3));
	if(!RecMemTaskPrio)
	{
		__err("audio_rec_mem Create fail!!!!!!");
	}
	return 0;
}
static int virtual_disk_audio_get_data(unsigned char *buff, unsigned int size)
{
	__u8 err = 0;
	__u32 read_size = 0;
	read_size = virtual_disk_CircleBufRead(&virtual_disk_CircleBuf, buff, size);
	if (read_size != size)
	{
		esKRNL_SemPend(virtual_media_thread_sleep, 2, &err);
	}
	return read_size;
}
static int virtual_disk_audio_destory(void)
{
	__u8 err = 0;
    while(esKRNL_TDelReq(RecMemTaskPrio) != OS_TASK_NOT_EXIST)
    {
        //resume audio decode driver main task
         esKRNL_TimeDly(1);
    }
	RecMemTaskPrio = 0;	
	virtual_disk_CircleBufDestroy(&virtual_disk_CircleBuf);
	USB_OS_FREE(media_buff);
	eLIBs_fclose(p_hdl_audio);
	
}
#endif

int virtual_disk_media_init(void)
{
#ifndef MEDIA_USE_APPLAYER_SEND_DATA
	return virtual_disk_audio_init();	
#else
	__audio_dev_para_t ply_para	= {0};
	ply_para.chn = 2;
	ply_para.bps = 16;
	ply_para.fs = 44100;
	
	WavFileHdr.uRiffFcc = ('R'<<0) | ('I'<<8) | ('F'<<16) | ('F'<<24);
	WavFileHdr.uFileLen = USBD_VIRTUAL_DEST_FILE_SIZE - 8;// sizeof(__wave_header_adpcm_t)??¡À?¡Á¡é¨°a¨°ao¨ª???y¦Ì?¡Á??¨²¨ºy¨°???2?DD,???¡ã¨®|??¨º?48¡Á??¨².¡À?D???¨¨£¤?a¨º?¦Ì?8¡Á??¨²; //512;512 - 464

	WavFileHdr.uWaveFcc = ('W'<<0) | ('A'<<8) | ('V'<<16) | ('E'<<24);
	WavFileHdr.uFmtFcc = ('f'<<0) | ('m'<<8) | ('t'<<16) | (' '<<24);
	WavFileHdr.uFmtDataLen = 16;
	WavFileHdr.uWavEncodeTag = 0x01;
	WavFileHdr.uChannels = ply_para.chn;
	WavFileHdr.uSampleRate = ply_para.fs;
	WavFileHdr.uBlockAlign = ply_para.chn*(ply_para.bps/8);
	WavFileHdr.uBitsPerSample = ply_para.bps;//ply_para.bps;//adpcm = 4

	WavFileHdr.uBytesPerSec = ply_para.fs * WavFileHdr.uBlockAlign;

	WavFileHdr.uDataFcc = ('d'<<0) | ('a'<<8) | ('t'<<16) | ('a'<<24);
	WavFileHdr.uSampDataSize = USBD_VIRTUAL_DEST_FILE_SIZE - sizeof(WavFileHdr);

	virtual_disk_CircleBufCreate(&virtual_disk_CircleBuf, USBD_VIRTUAL_LOOP_BUFF_SIZE);
#endif
	return 0;
}
int virtual_disk_media_get_data(unsigned char *buff, unsigned int size)
{
#ifndef MEDIA_USE_APPLAYER_SEND_DATA
	return virtual_disk_audio_get_data(buff, size);
#else
	return virtual_disk_CircleBufRead(&virtual_disk_CircleBuf, buff, size);
#endif
}

int virtual_disk_media_destory(void)
{
#ifndef MEDIA_USE_APPLAYER_SEND_DATA
	virtual_disk_audio_destory();
#else
	virtual_disk_CircleBufDestroy(&virtual_disk_CircleBuf);
#endif
	return 0;
}
#endif
