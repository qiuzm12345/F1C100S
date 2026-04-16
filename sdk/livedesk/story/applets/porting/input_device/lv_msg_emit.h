#ifndef __LV_MSG_EMIT_H__
#define __LV_MSG_EMIT_H__
#include "mod_orange.h"


typedef __s32 (*lv_cb_key_hook)(__gui_msg_t *msg);
typedef __s32 (*lv_cb_tp_hook)(__gui_msg_t *msg);
typedef __s32 (*lv_cb_init_hook)(__gui_msg_t *msg);
typedef __s32 (*lv_cb_tvout_tp_hook)(__gui_msg_t *msg);


typedef struct _memit_hook_t
{
	lv_cb_key_hook 	key_hook;
	lv_cb_tp_hook  	tp_hook;
	lv_cb_init_hook 	init_hook;     
}__lv_memit_hook_t;

__s32 lv_msg_emit_init(void);
__s32 lv_msg_emit_deinit(void);
__s32 lv_msg_emit_register_hook(__lv_memit_hook_t *hook);
__s32 lv_msg_emit_register_tvout_tp_hook(lv_cb_tvout_tp_hook hook);


#endif

