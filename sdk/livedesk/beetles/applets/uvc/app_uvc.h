

#ifndef __APP_UVC_H__
#define	__APP_UVC_H__


#include "beetles_app.h"


typedef struct tag_uvc_ctrl
{
	H_WIN				frm;

	__u32	 			root_type;
	__u32	 			root_type_ch;
	__bool				bIsFMRecord;
	H_LYR				layer;
	GUI_FONT 			*pfont;

	ES_FILE             *h_uvc;

	__krnl_event_t *sem;
	
}uvc_ctrl_t, *puvc_ctrl_t;

extern __s32 app_uvc_create(root_para_t  *para);


#endif//__APP_ADB_H__
