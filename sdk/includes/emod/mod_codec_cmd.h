#ifndef  __MOD_CODEC_CMD_
#define  __MOD_CODEC_CMD_

typedef struct JPEG_FRAME_INFO_
{
	void* jpegData;
	__u32 jpegData_len;

	__s32 pic_width;
	__s32 pic_height;
	__u32 format;
	__u8* y_buf;
	__u8* c_buf;

}_jpeg_frame_info;



typedef enum __MOD_CODEC_CMD_E
{
	MPEJ_CODEC_CMD_INIT,
	MPEJ_CODEC_CMD_ENCODER,
	MPEJ_CODEC_CMD_DECODER,
	
	MPEJ_CODEC_CMD_,
}_mod_codec_cmd_e;

#endif

