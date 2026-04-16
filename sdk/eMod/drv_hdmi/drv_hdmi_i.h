
#ifndef  _DRV_HDMI_I_H_
#define  _DRV_HDMI_I_H_

#include "epdk.h"
#include "string.h"
#include "hdmi_hal.h"


__s32 DRV_HDMI_MInit(void);
__s32 DRV_HDMI_MExit(void);
__mp* DRV_HDMI_MOpen(__u32 mid, __u32 mode);
__s32 DRV_HDMI_MClose(__mp *mp);
__u32 DRV_HDMI_MRead(void *pdata, __u32 size, __u32 n, __mp *mp); 
__u32 DRV_HDMI_MWrite(const void *pdata, __u32 size, __u32 n, __mp *mp);
__s32 DRV_HDMI_MIoctrl(__mp *mp, __u32 cmd, __s32 aux, void *pbuffer);

extern __dev_devop_t hdmidev_ops;


__s32 Hdmi_set_display_mode(__disp_tv_mode_t mode);
__s32 Hdmi_mode_support(__u8 mode);
__s32 Hdmi_get_HPD_status(void);
__s32 Hdmi_open(void);
__s32 Hdmi_close(void);
__s32 Hdmi_audio_enable(__u8 mode, __u8 channel);
__s32 Hdmi_set_audio_para(hdmi_audio_t * audio_para);
void Hdmi_run_thread(void *parg);
__s32 Hdmi_init(void);
__s32 Hdmi_exit(void);




#endif
