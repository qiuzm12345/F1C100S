#ifndef __PAGE_H__
#define __PAGE_H__
#include "page_i.h"
#include "manager_config.h"

__s32 Page_Init(void);
__s32 Page_Exit(void);
__s32 Page_Reg(page_interface_t*page);
__s32 Page_Create(__u8 page_id);
__s32 Page_Destroy(__u8 page_id);




#endif


