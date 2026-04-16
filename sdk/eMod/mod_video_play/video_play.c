/*
********************************************************************************
*                                    eMOD
*                   the Easy Portable/Player Develop Kits
*                               mod_herb sub-system
*
*          (c) Copyright 2009-2010, Allwinner Microelectronic Co., Ltd.
*                              All Rights Reserved
*
* File   : video_plybk.c
* Version: V1.0
* By     : Eric_wang
* Date   : 2010-1-12
* Description:
********************************************************************************
*/
#include "video_play.h"

__com_video_ctrl_t video_ctrl ;

/*
*********************************************************************************************************
*                                     MInit
*
* Description: module init function,
*
* Arguments  : void
*
* Returns    : if success return EPDK_OK
*               esle return EPDK_FAIL
*********************************************************************************************************
*/
__s32 Video_Play_MInit(void)
{
	VideoPrintf("Video_Play_MInit\n");
	return EPDK_OK;
}
/*
*********************************************************************************************************
*                                     MExit
*
* Description: module exit function,
*
* Arguments  : p_arg    cedar handler
*
* Returns    : void
*
*********************************************************************************************************
*/
__s32 Video_Play_MExit(void)
{
	VideoPrintf("Video_Play_MExit\n");

    return EPDK_OK;
}
/*
*********************************************************************************************************
*                                     MOpen
*
* Description: module open function
*
* Arguments  : mid£¬ mod
*
* Returns    : module handle
*
*********************************************************************************************************
*/
__mp *Video_Play_MOpen(__u32 mid, __u32 mode)
{
	VideoPrintf("Video_Play_MOpen\n");

	eLIBs_memset((void*)&video_ctrl, 0 , sizeof(__com_video_ctrl_t) );	
    video_ctrl.mid = mid;
    video_ctrl.mode = mode;	

	if(video_ctrl.mode==TVD_MODE)
	{
		esDEV_Plugin("\\drv\\tvd.drv", 0, 0, 1);
		esDEV_Plugin("\\drv\\di.drv", 0, 0, 1);
		esDEV_Plugin("\\drv\\mp.drv", 0, 0, 1);
	}
	else if(video_ctrl.mode==UVC_MODE)
	{
		video_ctrl.jpeg_mod = esMODS_MInstall("d:\\mod\\vcoder.mod", 0); 
		video_ctrl.jpeg_mid = esMODS_MOpen(video_ctrl.jpeg_mod, 0);
	}
	
    return (__mp *)&video_ctrl;
}


/*
*********************************************************************************************************
*                                     MClose
*
* Description: main task of module cedar
*
* Arguments  : mp   module handle
*
* Returns    : if success return EPDK_OK
*               esle return EPDK_FAIL
*********************************************************************************************************
*/
__s32 Video_Play_MClose(__mp* mp)
{
	VideoPrintf("Video_Play_MClose\n");

	if(video_ctrl.mode==TVD_MODE)
	{
		esDEV_Plugout("\\drv\\tvd.drv", 0);
		esDEV_Plugout("\\drv\\di.drv", 0);
		esDEV_Plugout("\\drv\\mp.drv", 0);	
	}
	else if(video_ctrl.mode==UVC_MODE)
	{
		esMODS_MClose(video_ctrl.jpeg_mid);
		esMODS_MUninstall(video_ctrl.jpeg_mod);		
	}
	
	eLIBs_memset((void*)&video_ctrl, 0 , sizeof(__com_video_ctrl_t) );	
    return EPDK_OK;
}


/*
*********************************************************************************************************
*                                     vply_MRead
*
* Description: do nothing
*
* Arguments  : none
*
* Returns    : n
*
*********************************************************************************************************
*/
__u32 Video_Play_MRead(void *pdata, __u32 size, __u32 n, __mp *mp)
{
    return n;
}


/*
*********************************************************************************************************
*                                     vply_MWrite
*
* Description: do nothing
*
* Arguments  : none
*
* Returns    : n
*
*********************************************************************************************************
*/
__u32 Video_Play_MWrite(const void *pdata, __u32 size, __u32 n, __mp *mp)
{
    return n;
}


/*
*********************************************************************************************************
*                                     MIoctrl
*
* Description: module control
*
* Arguments  : mp           module handle
*              cmd
*              aux
*              pbuffer
*
* Returns    : ?
*
*********************************************************************************************************
*/
__s32 Video_Play_MIoctrl(__mp *mp, __u32 cmd, __s32 aux, void *pbuffer)
{
    __s32               retVal = EPDK_OK;

    __u32 para0=0, para1=0;
    __u32 para2=0, para3=0;
	
    switch(cmd)
    {
        case VIDEO_PLAY_START:
        {
			VideoPrintf("VIDEO_PLAY_START mode=%d\n",video_ctrl.mode);

			if(video_ctrl.mode==TVD_MODE)
			{
				retVal = video_tvd_start();
			}
			else if(video_ctrl.mode==UVC_MODE)
			{
				retVal = video_uvc_start();
			}
			break;
        }
		case VIDEO_PLAY_STOP:
		{
			VideoPrintf("VIDEO_PLAY_STOP mode=%d\n",video_ctrl.mode);
	
			if(video_ctrl.mode==TVD_MODE)
			{
				retVal = video_tvd_stop();
			}
			else if(video_ctrl.mode==UVC_MODE)
			{
				retVal = video_uvc_stop();
			}

            break;
        }	
		case VIDEO_PLAY_SET_ROTATE_ANGLE:
        {
      		video_ctrl.dir = aux;
            break;
        }
		case VIDEO_PLAY_GET_ROTATE_ANGLE:
        {
      		retVal =  video_ctrl.dir ;
            break;
        }
		case VIDEO_PLAY_SET_CHANNEL:
        {
       		video_ctrl.channel = aux;
      		video_tvd_set_chan(aux);
            break;
        }
		case VIDEO_PLAY_GET_CHANNEL:
        {
      		retVal = video_ctrl.channel;
            break;
        }
		case VIDEO_PLAY_GET_SYSTEM:
        {
			retVal = video_tvd_get_system();
			//VideoPrintf("VIDEO_PLAY_GET_SYSTEM retVal=%d\n",retVal);
            break;
        }
		case VIDEO_PLAY_GET_SIGNALE_DECT:
        {
			retVal = video_tvd_get_status();
			//VideoPrintf("VIDEO_PLAY_GET_SIGNALE_DECT retVal=%d\n",retVal);			
            break;
        }
		case VIDEO_PLAY_SET_LAYER_TOP:
        {
			video_ctrl.layer_top=1;
			VideoPrintf("VIDEO_PLAY_SET_LAYER_T MEANS TO TOP \n");			
            break;
        }
		case VIDEO_PLAY_SET_LAYER_BOTTOM:
        {
			video_ctrl.layer_top=0;			
			VideoPrintf("VIDEO_PLAY_SET_LAYER_B MEANS TO BOTTOM \n");			
            break;
        }
		case VIDEO_PLAY_SET_DEST_RECT:
		{
			if(pbuffer != NULL)
		    {
		        para0 = *((__u32*)((__u32)pbuffer+0));
		        para1 = *((__u32*)((__u32)pbuffer+4));
		        para2 = *((__u32*)((__u32)pbuffer+8));
		        para3 = *((__u32*)((__u32)pbuffer+12));

				VideoPrintf("SET_DEST_RECT para0:%d,para1:%d,para2:%d,para3:%d\n",para0,para1,para2,para3);
			    video_ctrl.layer_para.scn_win.x        = para0;
			    video_ctrl.layer_para.scn_win.y        = para1;
			    video_ctrl.layer_para.scn_win.width    = para2;
			    video_ctrl.layer_para.scn_win.height   = para3;						
		    }
			
			break;
		}
		case VIDEO_PLAY_GET_DEST_RECT:
		{
			if(pbuffer != NULL)
			{
				VideoPrintf("GET_DEST_RECT para0:%d,para1:%d,para2:%d,para3:%d\n",	\
					video_ctrl.layer_para.scn_win.x,video_ctrl.layer_para.scn_win.y,	\
					video_ctrl.layer_para.scn_win.width,video_ctrl.layer_para.scn_win.height);
				*((__u32*)((__u32)pbuffer+0))=video_ctrl.layer_para.scn_win.x;
				*((__u32*)((__u32)pbuffer+4))=video_ctrl.layer_para.scn_win.y;
				*((__u32*)((__u32)pbuffer+8))=video_ctrl.layer_para.scn_win.width;
				*((__u32*)((__u32)pbuffer+12))=video_ctrl.layer_para.scn_win.height;
			}
			break;
		}
		case VIDEO_PLAY_SET_SOURCE_RECT:
		{
			if(pbuffer != NULL)
		    {
		        para0 = *((__u32*)((__u32)pbuffer+0));
		        para1 = *((__u32*)((__u32)pbuffer+4));
		        para2 = *((__u32*)((__u32)pbuffer+8));
		        para3 = *((__u32*)((__u32)pbuffer+12));

				VideoPrintf("SET_SOURCE_RECT para0:%d,para1:%d,para2:%d,para3:%d\n",para0,para1,para2,para3);
			    video_ctrl.layer_para.src_win.x        = para0;
			    video_ctrl.layer_para.src_win.y        = para1;
			    video_ctrl.layer_para.src_win.width    = para2;
			    video_ctrl.layer_para.src_win.height   = para3;						
		    }
			
			break;
		}
		case VIDEO_PLAY_GET_SOURCE_RECT:
		{
			if(pbuffer != NULL)
			{
				VideoPrintf("GET_SOURCE_RECT para0:%d,para1:%d,para2:%d,para3:%d\n",	\
					video_ctrl.layer_para.src_win.x,video_ctrl.layer_para.src_win.y,	\
					video_ctrl.layer_para.src_win.width,video_ctrl.layer_para.src_win.height);
				*((__u32*)((__u32)pbuffer+0))=video_ctrl.layer_para.src_win.x;
				*((__u32*)((__u32)pbuffer+4))=video_ctrl.layer_para.src_win.y;
				*((__u32*)((__u32)pbuffer+8))=video_ctrl.layer_para.src_win.width;
				*((__u32*)((__u32)pbuffer+12))=video_ctrl.layer_para.src_win.height;
			}
			break;
		}
		case VIDEO_PLAY_SET_BLUE_MODE:
		{
			VideoPrintf("SET_BLUE_MODE aux:%d\n",aux);
			if(aux>=0&&aux<=3)
			{
				video_tvd_set_blue_mode(aux);
			}	
			break;
		}
		case VIDEO_PLAY_SET_CONTRAST:
		{
			video_tvd_set_contrast(aux);
			break;
		}	
		case VIDEO_PLAY_SET_BRIGHT:
		{
			video_tvd_set_bright(aux);
			break;
		}	
		case VIDEO_PLAY_SET_SATURATION:
		{
			video_tvd_set_saturation(aux);
			break;
		}
		case VIDEO_PLAY_SET_HUE:
		{
			video_tvd_set_hue();
			break;
		}	
		default:
        {
            retVal = EPDK_FAIL;
            break;
        }
    }
    return retVal;
}


