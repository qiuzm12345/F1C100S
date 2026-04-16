

#include "drv_hdmi_i.h"

#pragma arm section rodata="MAGIC"

const __mods_mgsec_t modinfo =
{
    {'e','P','D','K','.','m','o','d'},		//.magic
    0x01000000,                				//.version
    EMOD_TYPE_DRV_HDMI,                     //.type
    0xF0000,                                //.heapaddr
    0x400,                      			//.heapsize
	{                                       //.mif
	    &DRV_HDMI_MInit,
	    &DRV_HDMI_MExit,
	    &DRV_HDMI_MOpen,
	    &DRV_HDMI_MClose,
	    &DRV_HDMI_MRead,
    	&DRV_HDMI_MWrite,
	    &DRV_HDMI_MIoctrl
	}
};
#pragma arm section
