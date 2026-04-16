#include "drv_di_i.h"

static __u32    di_ext_hd;

__hdle DEV_DI_MOpen(void * open_arg, __u32 mode)
{
    return (__hdle)&di_ext_hd;
}

__s32 DEV_DI_MClose(__hdle     hdev)
{
    return EPDK_OK;
}

__u32 DEV_DI_MRead(void *pBuffer, __u32 size, __u32 count, __hdle hdev)
{
    return EPDK_OK;
}

__u32 DEV_DI_MWrite(const void *pBuffer, __u32 size, __u32 count, __hdle hdev)
{
    return EPDK_OK;
}

__s32 DEV_DI_MIoctrl(__hdle hDev, __u32 cmd, __s32 aux, void *pbuffer)
{
	__s32 ret = EPDK_FAIL ;
	
    switch(cmd)
	{
    	case DI_CMD_START:
			ret = DI_Start();
			break ;

		case DI_CMD_SET_FB_ADDR:
		{
			DI_Fb_Addr_t* buf = (DI_Fb_Addr_t*)pbuffer ;
			ret = DI_Set_Fb_Addr( &buf->cur_frame_buf, &buf->pre_frame_buf, &buf->out_frame_buf);
			break ;
		}		
    	case DI_CMD_CONFIG_SRC:
		{
			DI_Source_Config_t* psrc_config = (DI_Source_Config_t*)pbuffer ;
			ret = DI_Set_Config_Src(psrc_config->src_width, psrc_config->src_height, &psrc_config->type);
			break ;
    	}
	    default:
	    	break ;
	       
	}

	 return ret;
}

__dev_devop_t didev_ops =
{
    DEV_DI_MOpen,
    DEV_DI_MClose,
    DEV_DI_MRead,
    DEV_DI_MWrite,
    DEV_DI_MIoctrl
};
