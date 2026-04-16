
#ifndef __DISP_LCD_H__
#define __DISP_LCD_H__

#include "disp_display_i.h"

__s32 Disp_lcdc_init(__u32 sel);
__s32 Disp_lcdc_exit(__u32 sel);
__s32 Disp_lcdc_event_proc(void *parg);
__s32 Disp_lcdc_pin_cfg(__u32 sel, __disp_output_type_t out_type, __u32 bon);
__u32 Disp_get_screen_scan_mode(__u32 sel,	__disp_output_scan_mode_t *ret);


__s32 DISP_switch2lcd_panel_funs_0(__u8 sel);
__s32 DISP_switch2hdmi_panel_funs_1(__u8 sel);


#endif
