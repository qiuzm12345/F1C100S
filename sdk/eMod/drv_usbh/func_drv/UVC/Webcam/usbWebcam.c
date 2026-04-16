/*
********************************************************************************
*                                USB UVC Driver
*
*                (c) Copyright 2010-2015, All winners Co,Ld.
*                        All Right Reserved 
*
* FileName		:  usbWebcam.h
*
* Author		:  Kingvan.Tong
*
* Date			:  2013.03.26
*
* Description	:  USB Webcam
*
* Others		:  NULL
*
* History:
*		<time> 		<version >		<author>	 	    <desc>
*	   2013.03.26	   1.0			 Kingvan.Tong		build this file
*
********************************************************************************
*/

#include  "usb_host_config.h"
#include  "usb_host_base_types.h"
#include  "usb_os_platform.h"
#include  "error.h"

#include  "misc_lib.h"

#include  "video.h"
#include  "uvcvideo.h"

#include  "usbWebcam.h"

static usbWebcam_t *g_usbWebcam = NULL;
typedef __s32 (*active_buf) (struct uvc_streaming *stream) ;

static active_buf p_func;

static __s32  transport(__u32 addr0, __u32 addr1, __u32 addr2)
{
    UVCDev_t *UVCDev = NULL;

	UVCDev = g_usbWebcam->UVCDev;

	__log("usb:(%x,%x,%x),(%x,%x,%x), %x,%x\n", addr0, addr1, addr2,
			UVCDev->frame_buf0, UVCDev->frame_buf1, UVCDev->frame_buf2, UVCDev->active_buf, g_usbWebcam->uvc_irq);
	if( addr0 != NULL )
	{
		UVCDev->frame_len  = 640*480;
		UVCDev->exchange_buf = g_usbWebcam->uvc_irq;

		UVCDev->frame_buf0		= addr0;
		UVCDev->frame_buf1		= NULL;
		UVCDev->frame_buf2		= NULL;

		if(UVCDev->active_buf==NULL)
		{
			//__log("UVCDev->active_buf==NULL p_func=%x\n",p_func);
			UVCDev->active_buf = p_func; 
		}
		UVCDev->active_buf(UVCDev->streams);
	}
	else
	{
		if(UVCDev->active_buf)
			p_func = UVCDev->active_buf ; 
		UVCDev->frame_len  		= 0;
		UVCDev->active_buf		= NULL;
		UVCDev->exchange_buf	= NULL;
		UVCDev->frame_buf0		= NULL;
		UVCDev->frame_buf1		= NULL;
		UVCDev->frame_buf2		= NULL;
		//__log("transport UVCDev->active_buf==NULL\n");
	}

	return 0;
}

__s32 usbWebcam_probe(UVCDev_t *UVCDev)
{
    usbWebcam_t *usbWebcam = NULL;
	__u8 err = 0;
	__s32 ret = 0;

	if(UVCDev == NULL || g_usbWebcam == NULL){
		DMSG_PANIC("ERR: usbWebcamProbe: input error, 0x%x,0x%x\n", UVCDev, g_usbWebcam);
		return -1;
	}
	usbWebcam = g_usbWebcam;

	usbWebcam->UVCDev = UVCDev;
	UVCDev->Extern = usbWebcam;

	
	usbWebcam->webcamHdl = eLIBs_fopen("b:\\UVC\\WEBCAM","r+");
	if( usbWebcam->webcamHdl == NULL )
		__log("don't fined drv_webcam\n");

	{
		__s32 i;

		for( i = 0; i < UVC_URBS; ++i )
		{
			UVCDev->urb_mem[i] = usbWebcam->urb_mem[i];
		}
	}

	usbWebcam_v4l2_init(UVCDev);

	ret = usbWebcam_v4l2_capture_on(UVCDev);

	if( usbWebcam->webcamHdl )
	{
		eLIBs_fioctrl(usbWebcam->webcamHdl, DRV_WENCAM_CMD_GET_IRQ_CB, 0, (void*)(&usbWebcam->uvc_irq));
		eLIBs_fioctrl(usbWebcam->webcamHdl, DRV_WENCAM_CMD_SET_TRANSPORT_CB, 0, (void*)transport);
		eLIBs_fioctrl(usbWebcam->webcamHdl, DRV_WENCAM_CMD_WEBCAM_INSERT, 0, 0);
	}

	/* Notice: 由于新的设备上来以后，系统的设备管理告知应用程序，因此只能由驱动告知应用程序 */
	USB_OS_esKSRV_SendMsg(KMSG_USR_SYSTEM_WEBCAM_PLUGIN, KMSG_PRIO_HIGH);
	__log("webcam plug in message...\n");

	return ret;
}

void* usbWebcam_init(void)
{
    usbWebcam_t *usbWebcam = NULL;
	__u8 err = 0;
	__s32 ret = 0;

    /* 创建一个Webcam设备，并且初始化 */
	usbWebcam = (usbWebcam_t *)USB_OS_MALLOC(sizeof(usbWebcam_t),
	                                       USB_MEM_FILE_TRIGGER,
	                                       USB_MEM_LINE_TRIGGER);
	if(usbWebcam == NULL){
		DMSG_PANIC("ERR: USB_OS_MALLOC failed\n");
		return NULL;
	}

	USB_OS_MEMSET(usbWebcam, 0, sizeof(usbWebcam_t));
	g_usbWebcam = usbWebcam;

	{
		__s32 i;

		for( i = 0; i < UVC_URBS; ++i )
		{
			usbWebcam->urb_mem[i] = (__u32)esMEMS_Palloc(UVC_MAX_PACKETS*3, 0);
			if (!usbWebcam->urb_mem[i])
				__log("esMEMS_Malloc fail\n");
		}
	}

    return (void*)usbWebcam;

}

__s32 usbWebcam_remove(UVCDev_t * UVCDev)
{
    usbWebcam_t *usbWebcam = NULL;
	
    if(UVCDev == NULL){
		DMSG_PANIC("ERR: usbWebcamRemove: input error\n");
		return -1;
	}

	usbWebcam = UVCDev->Extern;
	if(usbWebcam == NULL){
		DMSG_PANIC("ERR: usbWebcamRemove: usbWebcam == NULL\n");
		return -1;
	}

	if( usbWebcam->webcamHdl )
	{
		eLIBs_fioctrl(usbWebcam->webcamHdl, DRV_WENCAM_CMD_SET_TRANSPORT_CB, 0, 0);
		eLIBs_fioctrl(usbWebcam->webcamHdl, DRV_WENCAM_CMD_WEBCAM_MOVED, (__s32)UVCDev->frame_buf0, (void*)UVCDev->frame_buf1);
	}

	USB_OS_esKSRV_SendMsg(KMSG_USR_SYSTEM_WEBCAM_PLUGOUT, KMSG_PRIO_HIGH);
	__log("webcam plug out message...\n");

	usbWebcam->UVCDev = NULL;
	UVCDev->Extern = NULL;

	UVCDev->exchange_buf	= NULL;
	UVCDev->frame_buf0		= NULL;
	UVCDev->frame_buf1		= NULL;
	UVCDev->frame_buf2		= NULL;

	usbWebcam_v4l2_capture_off(UVCDev);//关中断发生器

	usbWebcam_v4l2_exit(UVCDev);

	if( usbWebcam->webcamHdl )
		eLIBs_fclose(usbWebcam->webcamHdl);

    return 0;
}

__s32 usbWebcam_exit(void* arg)
{
    usbWebcam_t *usbWebcam = (usbWebcam_t *)arg;
	__u8 err = 0;


	if(usbWebcam == NULL){
		DMSG_PANIC("ERR: usbWebcamRemove: usbWebcam == NULL\n");
		return -1;
	}

    {
		__s32 i;

		for (i = 0; i < UVC_URBS; ++i) {
			if (usbWebcam->urb_mem[i]) {
				esMEMS_Pfree((void*)usbWebcam->urb_mem[i], UVC_MAX_PACKETS*3);
				usbWebcam->urb_mem[i] = NULL;
			}
		}
    }

	USB_OS_FREE(usbWebcam);

    return 0;
}




