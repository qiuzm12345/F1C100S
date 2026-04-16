#ifndef __HDMI_HAL_H__
#define __HDMI_HAL_H__

#include "epdk.h"

__s32 Hdmi_hal_set_display_mode(__u8 mode);
__s32 Hdmi_hal_mode_support(__u8 mode);
__s32 Hdmi_hal_audio_enable(__u8 mode, __u8 channel);
__s32 Hdmi_hal_set_audio_para(hdmi_audio_t * audio_para);
__s32 Hdmi_hal_get_HPD_status(__bool bopen);
__s32 Hdmi_hal_get_connection_status(void);
__s32 Hdmi_hal_standby_exit(void);
__s32 Hdmi_hal_main_task(void);
__s32 Hdmi_hal_init(void);
__s32 Hdmi_hal_exit(void);

void delay_ms(__u32 t);

#endif

