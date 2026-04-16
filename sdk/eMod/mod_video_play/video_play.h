
#ifndef _VIDEO_PLY_H_
#define _VIDEO_PLY_H_

#include "epdk.h"
#include "video_linklist_manager.h"
typedef enum
{
	VIDEO_TYPE_CSI,
	VIDEO_TYPE_TVD,

}video_source_e ;


typedef struct __VPLY_FRM_Q
{
    __tvd_frame_t      frame[VPLY_FRM_Q_SIZE];             /* video_plybk自己的图象帧对列                           */
    __s32               isShown[VPLY_FRM_Q_SIZE];          /* 图象的状态，0为已设进DE_DRV(SetFB)，1为还未设进DE_DRV   */
    __u8                curShow;                                /* 存放当前正在播放的图象帧的数组pic_frm[]元素的下标,              */
    __u8                nextReq;                                /* 存放下一次要申请的图象帧的数组pic_frm[]元素的下标               */
    __u8                nextRel;                                /* 存放下一次要释放的图象帧的数组pic_frm[]元素的下标               */
    __s32               frmNum;                                 /* 装了显示帧的元素个数,初始值为0，每申请到一帧的时候加1，释放掉一帧的时候减1*/

} __vply_frm_q_t;

typedef enum
{
	MP_FMAT_YUV_420,
	MP_FMAT_YUV_411,
	MP_FMAT_YUV_422,
	MP_FMAT_ARGB
}mp_format_t;

typedef enum
{
	MP_ANG_NONE,
	MP_ANG_RIGHT_90,
	MP_ANG_RIGHT_180,
	MP_ANG_RIGHT_270,
	MP_ANG_FLIP_HOR,
	MP_ANG_FLIP_VER
}mp_angle_t;

typedef struct
{
	__u32				rot_src_y;
	__u32				rot_src_c;
	__u32				rot_dst_y;
	__u32				rot_dst_c;
	__u32				src_width;
	__u32				src_height;
	mp_format_t				rot_format;
	mp_angle_t				rot_angle;
}mp_rotate_mirror;

typedef struct 
{
	__u32 Yptr;
	__u32 uvptr;
	__s32 size;
	__s32 width;
	__s32 height; 
}__yuv_format;

typedef enum
{
	TVD_MODE=0,
	UVC_MODE=1,
	CSI_MODE=2,
	NULL_MODE=3,

}video_mode;



typedef struct com_video_s
{
	__u8						mid;
	__u8						mode;	
	__u8						proc_task;
	__u8						play_task;
	ES_FILE*					pvideo_dev ;
	__disp_layer_info_t 		layer_para;
	__u32						layer_top;
	__vply_frm_q_t 				FrameQueue;
	__tvd_frame_queue_t 		TvdFrameQueue;
	__u32 						video_src_size ;
	ES_FILE  					*fp_di;
	DI_Fb_Addr_t 				DI_Fb_Addr ;
	DI_Source_Config_t 			DI_Source_Config;
	ES_FILE 					* disphd ;
	__u32						h_lyr ;
	__video_linklist_manager_t	*full ;
	__video_linklist_manager_t	*free ;
	ES_FILE 					*g_fs_mp;

	ES_FILE 					*uvc_dev;
	__webcam_mode_t 			webcam_mode;
	__webcam_frame_queue_t 		WebcamFrameQueue;


	__u32 						frmcnt;
	__u32						ftime;
	__u32						ltime;
	__tvd_mode_t 				tvd_mode;
    __yuv_format			    g_disp_yuvbuff;

	__s32 				        channel ;
	__s32 				        index ;
	__s32 				        enable_3d ;
	__s32 				        system ;
	__s32 				        dir ;

	__u32 						jpeg_mod;
	__mp 					   *jpeg_mid;

	
}__com_video_ctrl_t ;


#if 0
#define VideoPrintf(...) (eLIBs_printf("L%d(%s):", __LINE__, __FILE__),  eLIBs_printf(__VA_ARGS__) )
#else
#define VideoPrintf(...) 
#endif



#endif  /* _VIDEO_PLY_H_ */

