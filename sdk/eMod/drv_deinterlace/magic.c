

#include "drv_di_i.h"

#pragma arm section rodata="MAGIC"

const __mods_mgsec_t modinfo =
{
    {'e','P','D','K','.','m','o','d'},		//.magic
    0x01000000,                				//.version
    EMOD_TYPE_DRV_DI,                     //.type
    0xF0000,                                //.heapaddr
    0x400,                      			//.heapsize
	{                                       //.mif
	    &DRV_DI_MInit,
	    &DRV_DI_MExit,
	    &DRV_DI_MOpen,
	    &DRV_DI_MClose,
	    &DRV_DI_MRead,
    	&DRV_DI_MWrite,
	    &DRV_DI_MIoctrl
	}
};
#pragma arm section
