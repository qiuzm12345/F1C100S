
#include "drv_di_i.h"


typedef struct
{
    __u32		mid;
    __u32		used;
    __u32		status;
	__hdle		hReg;
}__di_drv_t;

static __di_drv_t  di_ext_hd;

static __krnl_event_t * di_finished_sem;

void DRV_di_begin(void)
{
    __u8 err;

    esKRNL_SemPend(di_finished_sem,0x50,&err);
	if( OS_NO_ERR!= err)
	{
		__log("di module pend semphore fail, err=%d\n",err);
	}
}

void DRV_di_finish(void)
{
    esKRNL_SemPost(di_finished_sem);
}

__mp * DRV_DI_MOpen(__u32 mid, __u32 mode)
{
    di_ext_hd.mid = mid;
    di_ext_hd.used = 1;
    
    return (__mp *)&di_ext_hd;
}
 
__s32 DRV_DI_MClose(__mp * pDrv)
{
    di_ext_hd.used = 0;
    return EPDK_OK;
}
__u32 DRV_DI_MRead(void *pBuffer, __u32 size, __u32 count, __mp * pdev)
{
    return EPDK_OK;
}
__u32 DRV_DI_MWrite(const void *pBuffer, __u32 size, __u32 count, __mp * pdev)
{
    return EPDK_OK;
}

__s32 DRV_DI_MIoctrl(__mp* pDev, __u32 cmd, __s32 aux, void *pbuffer)
{
	__s32 ret = EPDK_OK;
	
	switch(cmd)
    {
		case DRV_CMD_PLUGIN:
		{  
			__di_init_para_t para;

			__inf("DRV_CMD_PLUGIN\n");

			di_finished_sem = esKRNL_SemCreate(0);
			if(!di_finished_sem)
			{
				__wrn("create di_finished_sem fail!\n");
				return EPDK_FAIL;
			}    

		    para.di_base = 0xf1e70000;
		    para.di_begin= DRV_di_begin;
		    para.di_finish= DRV_di_finish;
		    DI_Init(&para);
			DI_init_flag_addr();
		   	di_ext_hd.hReg = esDEV_DevReg("USER", "DI", &didev_ops, 0);
		    if(!di_ext_hd.hReg)
		    {
		        __err("esDEV_DevReg() fail!\n");
		    	return EPDK_FAIL;
		    }
			di_ext_hd.status = DRV_STA_BUSY ;
            break;
		}
    	case DRV_CMD_PLUGOUT:
    	{
		    __u8 err;
		    esKRNL_SemDel(di_finished_sem, OS_DEL_ALWAYS, &err);
			if(di_ext_hd.hReg)
			{
				esDEV_DevUnreg(di_ext_hd.hReg);
				di_ext_hd.hReg = NULL ;
			}
			DI_deinit_flag_addr();
			DI_unInit();
			di_ext_hd.status = DRV_STA_FREE;
    		break;
    	}
    	case DRV_CMD_GET_STATUS:
    	{
    		ret = di_ext_hd.status;
    		break;
    	}
    	default:
    	{
    		ret = EPDK_FAIL;
    		__wrn("unknown command!\n");
    		break;
    	}
    }

    return  ret;
}

__s32 DRV_DI_MInit(void)
{
    __inf("DRV_DI_MInit\n");
    return EPDK_OK;        
}

__s32 DRV_DI_MExit(void)
{     
    __msg("DRV_DI_MExit\n");
    return EPDK_OK;
} 
