#include "drv_hdmi_i.h"

typedef struct
{
    __u32            mid;
    __u32            used;
    __u32            status;
    
}__hdmi_drv_t;

static __hdmi_drv_t    hdmi_ext_hd;

__mp * DRV_HDMI_MOpen(__u32 mid, __u32 mode)
{
    hdmi_ext_hd.mid = mid;
    hdmi_ext_hd.used = 1;
    
    return (__mp *)&hdmi_ext_hd;
}
 
__s32 DRV_HDMI_MClose(__mp * pDrv)
{
    return EPDK_OK;
}
__u32 DRV_HDMI_MRead(void *pBuffer, __u32 size, __u32 count, __mp * pdev)
{
    return EPDK_OK;
}
__u32 DRV_HDMI_MWrite(const void *pBuffer, __u32 size, __u32 count, __mp * pdev)
{
    return EPDK_OK;
}

__s32 DRV_HDMI_MIoctrl(__mp* pDev, __u32 cmd, __s32 aux, void *pbuffer)
{ 
    return EPDK_OK;;
}

__s32 DRV_HDMI_MInit(void)
{
    __hdle hReg;
	
    Hdmi_init();

   	hReg = esDEV_DevReg("BUS", "HDMI", &hdmidev_ops, 0);
    if(!hReg)
    {
        __inf("hdmi esDEV_DevReg() fail!\n");
    	return EPDK_FAIL;
    }
    return EPDK_OK;        
}

__s32 DRV_HDMI_MExit(void)
{        
    Hdmi_exit();
    return EPDK_OK;
} 

 
