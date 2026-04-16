#ifndef _GSLX680_DEVICE_H_DEF_
#define _GSLX680_DEVICE_H_DEF_


#include "epdk.h"
#include "touchpanel_main.h"
#include "tp_bus_interface.h"

struct fw_data
{
	u32 offset : 8;
	u32 : 0;
	u32 val;
};

extern struct fw_data *Get_GSLX680_FW(void);
extern __u32 GetSize_GSLX680_FW(void);

#endif

