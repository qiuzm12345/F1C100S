/*
*********************************************************************************************************
*                                                    MELIS
*                                    the Easy Portable/Player Develop Kits
*                                                 TVD Driver
*
*                                    (c) Copyright 2012-2016, Kingvan.Tong China
*                                             All Rights Reserved
*
* File    : drv_tvd.h
* By      : Kingvan
* Version : v1.0
* Date    : 2012-9-27
* Descript:
* Update  : date                auther         ver     notes
*           2012-9-27 11:09:13  Kingvan.Tong   2.0     build the file.
*********************************************************************************************************
*/

#include "dev_tvd_i.h"


static __tvd_dev_t     *pTvdDevNode = NULL;
static __tvd_di_mode_t *pTvdDiMode	=NULL;

static __hdle			tvd_outclk = 0;//mclk配置句柄

static __u32			first_flag=0;
static __u32			pts=0;
static __u32			valid_mode_idx=0;
static __s32   			lost_frame_num = 0;
static __u32 			tvd_mclk_freq=27;//MHz
static __u32   			first_skip_frm_num = 0;
void* p3D_buf = NULL ;

#ifdef AUTO_CHANGE_SYSTEM_EN
static __u32   			IsCaptureOn = 0;
#endif

//#define WRITE_DATA_TO_FILE

/*******************************************************************************
Function name: generate_frame_id
Description:
	1。只用低8bit，因为display_info的top_index是__u8类型
Parameters:

Return:

Time: 2010/7/13
*******************************************************************************/
__s32 translate_frame_id_to_index(__s32 frame_id)
{
	return (frame_id & 0x0F);
}

__s32 verify_frame_id(__s32 frame_id)
{
	__s32 prefix = (pTvdDevNode->tvd_frame[0].frame_id>>4)&0x0F;
	__s32 frame_prefix = (frame_id>>4)&0x0F;
	if(prefix!=frame_prefix)
	{
		__wrn("frameid[%x] changed, check: prev prefix[%x], cur[%x]\n", frame_id, frame_prefix, prefix);
		return EPDK_FAIL;
	}
	else
	{
		return EPDK_OK;
	}
}
#ifdef AUTO_CHANGE_SYSTEM_EN
static void   tvd_status_task (void * p_arg)
{
	__s32 system;
	__s32 tempsys,counti ,i,inser;
	__s32 frame_id;
    __s32 index;//index切切不要用全局变量
	system = pTvdDevNode->system;
	counti=0;
	while (1)
	{
		if(esKRNL_TDelReq(EXEC_prioself) == OS_TASK_DEL_REQ)
		{
			goto EXIT_TASK;
		}

		esKRNL_TimeDly(5);

		tempsys=BSP_TVD_get_status(0);
		inser=tempsys;
		tempsys=(tempsys>>4)&0x01;

		if((tempsys!=system)&&(inser&(1<<0)))
		{
			counti++;
		}
		else
		{
			counti=0;
		}

		if(4==counti)
		{
		//	eLIBs_printf("chance  pal or NTSC\n");
			BSP_TVD_capture_off(pTvdDevNode->tvd_id);
			if( pTvdDevNode->filter_3D_en && p3D_buf)
			{
				esMEMS_Pfree(p3D_buf, 4<<10);
				p3D_buf = NULL;
				BSP_TVD_3D_COMB_Filter(0,0);
			}
			eLIBs_printf("stop tvd irq \n");
			esKRNL_TimeDly(5);
			system=tempsys;
			pTvdDevNode->system=tempsys;

			counti=0;

			switch(system)
			{
				case TVD_SOURCE_NTSC:
						eLIBs_printf("chance for TVD_SOURCE_NTSC\n");
						break;
				case TVD_SOURCE_PAL:
						 eLIBs_printf("chance for TVD_SOURCE_PAL\n");
						 break;
				default:
						break;
			}
			tvd_dev_init(pTvdDevNode->interface, pTvdDevNode->system, pTvdDevNode->format,pTvdDevNode->x_off,pTvdDevNode->y_off);
			BSP_TVD_set_fmt(0,pTvdDevNode->format);
			BSP_TVD_config(pTvdDevNode->interface, pTvdDevNode->system,pTvdDevNode->format,pTvdDevNode->x_off,pTvdDevNode->y_off);
			BSP_TVD_input_select(pTvdDevNode->tvd_id);
/***********************************************************************************/
			BSP_TVD_y_peak(1);
			BSP_TVD_c_peak(1);

			 if (tvd_check_mode_valid()!=EPDK_OK)
			 {
                eLIBs_printf("tvd mode invalid!\n");
            
            }
            else
        	{
        		tvd_dev_set_mode(valid_mode_idx); //设置模式
        	}

            pTvdDevNode->pts = 0;
            
            pTvdDevNode->full2->initial(pTvdDevNode->full2, TVD_LISTTYPE_FULL);
            pTvdDevNode->free2->initial(pTvdDevNode->free2, TVD_LISTTYPE_FREE);
            for (i=0; i<pTvdDevNode->tvd_frame_num; i++)
            {

            	pTvdDevNode->tvd_frame[i].bProgressiveSrc   = 0;//bProgressiveSrc;
            	pTvdDevNode->tvd_frame[i].bTopFieldFirst    = 1;//bTopFieldFirst;
            	pTvdDevNode->tvd_frame[i].eAspectRatio      = 1000;//eAspectRatio;
				pTvdDevNode->tvd_frame[i].color_format      = tvd_mode.color_format;
				pTvdDevNode->tvd_frame[i].src_rect.width    = pTvdDevNode->tvd_frame[i].dst_rect.width = tvd_mode.size.width;			
				pTvdDevNode->tvd_frame[i].src_rect.height    = pTvdDevNode->tvd_frame[i].dst_rect.height = tvd_mode.size.height;
				pTvdDevNode->tvd_frame[i].frame_rate        = tvd_mode.frame_rate;
				pTvdDevNode->tvd_frame[i].uPts              = pTvdDevNode->pts;
				pTvdDevNode->tvd_frame[i].bPtsValid         = 1;
				pTvdDevNode->tvd_frame[i].component_seq     = tvd_mode.component_seq;
				pTvdDevNode->tvd_frame[i].store_mode        = tvd_mode.store_mode;

				if(EPDK_OK != pTvdDevNode->free2->insert_element(pTvdDevNode->free2, pTvdDevNode->tvd_frame[i].frame_id))
                {
                    DebugPrintf("impossible free2_insert fail,check code![%d]\n",i);
                }
            }
            pTvdDevNode->tvd_mode_last = tvd_mode;
        	 
            frame_id = pTvdDevNode->free2->delete_element(pTvdDevNode->free2);
            if (frame_id != -1)
            {
            	//在free中请求buffer成功
				index = translate_frame_id_to_index(frame_id);

				BSP_TVD_set_addr_y(pTvdDevNode->tvd_id, (__u32)esMEMS_VA2PA((void *)pTvdDevNode->tvd_frame[index].addr[0]));
				BSP_TVD_set_addr_c(pTvdDevNode->tvd_id, (__u32)esMEMS_VA2PA((void *)pTvdDevNode->tvd_frame[index].addr[1]));

				pTvdDevNode->frame_id_last = frame_id;
                
            }
            else
            {
                __wrn("tvd no buffer!\n");
            }
/***********************************************************************************/
			if(IsCaptureOn == EPDK_TRUE)
			{
				BSP_TVD_capture_on(pTvdDevNode->tvd_id);
			}
			if(pTvdDevNode->filter_3D_en)
			{
				p3D_buf = esMEMS_Palloc(4<<10,0);
				BSP_TVD_3D_COMB_Filter(1,(__u32)esMEMS_VA2PA(p3D_buf));
			}
		}


	}
EXIT_TASK:

	esKRNL_TDel(EXEC_prioself);
}
#endif
static void __di_task(void * p_arg)
{
	__s32	frame_idx,diframe_idx;
	__tvd_frame_t   frame[2] = {0}; // 0 存放previous frame, 1 存放cur frame
	__u32			IsFirstFrm = 0 ;
	__s32 index,di_index;

	IsFirstFrm = 0 ;

	__here__;
	while(1)
	{
		if(esKRNL_TDelReq(EXEC_prioself) == OS_TASK_DEL_REQ)
		{
			goto EXIT_TASK;
		}

		esKRNL_SchedLock();
		diframe_idx = pTvdDiMode->di_free->delete_element(pTvdDiMode->di_free);
		esKRNL_SchedUnlock();
		if(diframe_idx==-1)
		{
			//eLIBs_printf("di task running too quickly , there is no free frame \n");
			esKRNL_TimeDly(1);
			continue;
		}
		di_index = translate_frame_id_to_index(diframe_idx);

		esKRNL_SchedLock();
		frame_idx = pTvdDevNode->full2->delete_element(pTvdDevNode->full2);
		esKRNL_SchedUnlock();
		if(frame_idx==-1)
		{
			__wrn("get tvd buffer fail\n");
			esKRNL_SchedLock();
			pTvdDiMode->di_free->insert_element(pTvdDiMode->di_free,diframe_idx);
			esKRNL_SchedUnlock();
			esKRNL_TimeDly(1);
			continue;
		}
		index = translate_frame_id_to_index(frame_idx);
		if( IsFirstFrm == 0)
		{
			frame[0].addr[0] = (__u32)pTvdDevNode->tvd_frame[index].addr[0];
			frame[0].addr[1] = (__u32)pTvdDevNode->tvd_frame[index].addr[1];
			frame[0].frame_id = frame_idx;
			IsFirstFrm = 1 ;
			continue;
		}
		frame[1].addr[0] = pTvdDevNode->tvd_frame[index].addr[0];
		frame[1].addr[1] = pTvdDevNode->tvd_frame[index].addr[1];
		frame[1].frame_id = frame_idx;

		pTvdDiMode->DI_Fb_Addr.pre_frame_buf.ch0_addr = frame[0].addr[0];
		pTvdDiMode->DI_Fb_Addr.pre_frame_buf.ch1_addr = frame[0].addr[1];
		pTvdDiMode->DI_Fb_Addr.cur_frame_buf.ch0_addr = frame[1].addr[0];
		pTvdDiMode->DI_Fb_Addr.cur_frame_buf.ch1_addr = frame[1].addr[1];
		pTvdDiMode->DI_Fb_Addr.out_frame_buf.ch0_addr = pTvdDiMode->di_frame[di_index].addr[0];
		pTvdDiMode->DI_Fb_Addr.out_frame_buf.ch1_addr = pTvdDiMode->di_frame[di_index].addr[1];
		pTvdDiMode->di_frame[di_index].uPts = pTvdDevNode->tvd_frame[index].uPts ;

#ifdef AUTO_CHANGE_SYSTEM_EN
		if( tvd_mode.store_mode == YUV_MOD_UV_MB_COMBINED)
		{
			pTvdDiMode->DI_Source_Config.type.mod = DI_MB_UVCOMBINE;
		}
		else if(tvd_mode.store_mode == YUV_MOD_UV_NON_MB_COMBINED)
		{

			pTvdDiMode->DI_Source_Config.type.mod = DI_NON_MB_UVCOMBINE;
		}
		pTvdDiMode->DI_Source_Config.src_width = pTvdDevNode->tvd_frame[0].src_rect.width;
		pTvdDiMode->DI_Source_Config.src_height = pTvdDevNode->tvd_frame[0].src_rect.height;
		pTvdDiMode->DI_Source_Config.type.ps = 0 ;
		eLIBs_fioctrl(pTvdDiMode->fp_di,DI_CMD_CONFIG_SRC,0,(void*)(&pTvdDiMode->DI_Source_Config));
#endif
		eLIBs_fioctrl(pTvdDiMode->fp_di,DI_CMD_SET_FB_ADDR,0,(void*)(&pTvdDiMode->DI_Fb_Addr));
		eLIBs_fioctrl(pTvdDiMode->fp_di,DI_CMD_START,0,0);
		eLIBs_memcpy((void*)&frame[0],(void*)&frame[1],sizeof(__tvd_frame_t));
//		eLIBs_printf("frame[0] .frame_id is %x\n",frame[0].frame_id);
//		eLIBs_printf("diframe_idx is %x\n",diframe_idx);

		esKRNL_SchedLock();
		pTvdDiMode->di_full->insert_element(pTvdDiMode->di_full,pTvdDiMode->di_frame[di_index].frame_id);
		pTvdDevNode->free2->insert_element(pTvdDevNode->free2,frame[0].frame_id);
		esKRNL_SchedUnlock();

		//esKRNL_TimeDly(1);


	}


EXIT_TASK:
	__here__;
	esKRNL_TDel(EXEC_prioself);

}


#define	FIFO_ERROR 	((0x0f<<28)|(0x3f<<0))
static __s32  tvd_irq_handle(void *arg)
{
	__s32 frame_id;//index切切不要用全局变量
	__u32 reg_val;

	//__msg("TVD IRQ STATUS:0x%x\n", BSP_TVD_irq_status_get(pTvdDevNode->tvd_id, TVD_FRAME_DONE));
	//__log("tvd  irq\n");

	//eLIBs_printf("tvd_irq_handle...\n");

	if(first_flag==0)
	{
		first_flag=1;
		__msg("tvd first irq\n");
		frame_id = pTvdDevNode->free2->delete_element(pTvdDevNode->free2);
		if (frame_id != -1){//在free中请求buffer成功

			__s32 index = translate_frame_id_to_index(frame_id);

			BSP_TVD_set_addr_y(pTvdDevNode->tvd_id, (__u32)esMEMS_VA2PA((void *)pTvdDevNode->tvd_frame[index].addr[0]));
			BSP_TVD_set_addr_c(pTvdDevNode->tvd_id, (__u32)esMEMS_VA2PA((void *)pTvdDevNode->tvd_frame[index].addr[1]));

			pTvdDevNode->frame_id_last_b = frame_id;
		}
		else
		{
			__wrn("tvd no buffer!\n");
		}

		goto done;
	}

	if(first_skip_frm_num <= 8)
	{
		first_skip_frm_num++;
		goto done;
	}

	if (pTvdDevNode->pts_flag==0)
	{
		pTvdDevNode->pts += (__s64)(tvd_mode.frame_period);
	}
	else if(pTvdDevNode->pts_flag == 1)
	{
		if(pTvdDevNode->CB_GetPts)
		{
			tvd_CallBack(pTvdDevNode->CB_GetPts, (void*)&pTvdDevNode->pts);

			if((__u32)(pTvdDevNode->pts)-pts>tvd_mode_all.tvd_mode[valid_mode_idx].frame_period*1.2)
				__wrn("frame period not match, delta = %d\n",(__u32)(pTvdDevNode->pts)-pts);
			pts = (__u32)(pTvdDevNode->pts);
		}
		else
		{
			//__wrn("CB_GetPts callback is not set!\n");
			pTvdDevNode->pts = 0;
		}
	}
	else
	{
		pTvdDevNode->pts = 0;
	}

	frame_id = pTvdDevNode->free2->delete_element(pTvdDevNode->free2);
//    __msg("frame_id=%x\n",frame_id);
	if (frame_id != -1)//在free中请求buffer成功
	{

		__s32 index = translate_frame_id_to_index(frame_id);

		BSP_TVD_set_addr_y(pTvdDevNode->tvd_id, (__u32)esMEMS_VA2PA((void *)pTvdDevNode->tvd_frame[index].addr[0]));
		BSP_TVD_set_addr_c(pTvdDevNode->tvd_id, (__u32)esMEMS_VA2PA((void *)pTvdDevNode->tvd_frame[index].addr[1]));

		index = translate_frame_id_to_index(pTvdDevNode->frame_id_last);
		pTvdDevNode->tvd_frame[index].uPts = pTvdDevNode->pts;//

		pTvdDevNode->full2->insert_element(pTvdDevNode->full2, pTvdDevNode->frame_id_last);
		pTvdDevNode->frame_id_last = pTvdDevNode->frame_id_last_b;
		pTvdDevNode->frame_id_last_b = frame_id;
	}
	else
	{
	//    eLIBs_printf("****tvd lost frame %d****\n", lost_frame_num++);
	}
#if 1
	reg_val = *((volatile __u32 *)0xf1c0b094 );
	if(reg_val & FIFO_ERROR)
	{
		eLIBs_printf("tvd fifo error reg value = %x\n",reg_val);
	}
	if( 0 == (reg_val & (1<<24)))
	{
		eLIBs_printf("tvd error happened reg value = %x\n",reg_val);
	}
#endif
done:
	BSP_TVD_irq_status_clear(pTvdDevNode->tvd_id, TVD_FRAME_DONE);

	return EPDK_OK;
}

__s32 tvd_check_mode_valid(void)
{
	__u32 i;
	for (i=0;i<tvd_mode_all.number;i++)
	{
		__inf("mode%d:%dx%d@%d#color_fmt=%d buf_scmode=%d\n",i, tvd_mode_all.tvd_mode[i].size.width, tvd_mode_all.tvd_mode[i].size.height, tvd_mode_all.tvd_mode[i].frame_rate, (__u32)tvd_mode_all.tvd_mode[i].color_format, tvd_mode_all.tvd_mode[i].tvd_buf_scrab_mode);
		if ((tvd_mode_all.tvd_mode[i].color_format == tvd_mode.color_format)&&
			(tvd_mode_all.tvd_mode[i].color_space == tvd_mode.color_space)&&
			(tvd_mode_all.tvd_mode[i].component_seq == tvd_mode.component_seq)&&
			(tvd_mode_all.tvd_mode[i].frame_rate == tvd_mode.frame_rate)&&
			(tvd_mode_all.tvd_mode[i].frame_period == tvd_mode.frame_period)&&
			(tvd_mode_all.tvd_mode[i].store_mode == tvd_mode.store_mode)&&
			(tvd_mode_all.tvd_mode[i].size.width == tvd_mode.size.width)&&
			(tvd_mode_all.tvd_mode[i].size.height   == tvd_mode.size.height)&&
			(tvd_mode_all.tvd_mode[i].tvd_buf_scrab_mode    == tvd_mode.tvd_buf_scrab_mode) )  {
			__inf("tvd_check_mode_valid:%d\n",i);
			//tvd_dev_set_mode(i); //设置模式
			valid_mode_idx = i;
			return EPDK_OK;
		}
	}
	return EPDK_FAIL;
}

/*
**********************************************************************************************************************
*                                               FUNCTION
*
* Description:
*
* Arguments  :
*
* Returns    :
*
* Notes      :
*
**********************************************************************************************************************
*/
static void TVD_OpLock(void)
{
	__u8  err;

	tvd_SemPend(pTvdDevNode->tvd_lock, 0, &err);
}
/*
**********************************************************************************************************************
*                                               FUNCTION
*
* Description:
*
* Arguments  :
*
* Returns    :
*
* Notes      :
*
**********************************************************************************************************************
*/
static void TVD_OpUnlock(void)
{
	tvd_SemPost(pTvdDevNode->tvd_lock);
}
/*
****************************************************************************************************
*
*             DEV_TVD_Open
*
*  Description:
*       DEV_TVD_Open
*
*  Parameters:
*
*  Return value:
*       EPDK_OK
*       EPDK_FAIL
****************************************************************************************************
*/
__hdle DEV_TVD_Open(void * open_arg, __u32 mode)
{
	return (__hdle)&(pTvdDevNode);
}
/*
****************************************************************************************************
*
*             DEV_TVD_Close
*
*  Description:
*       DEV_TVD_Close
*
*  Parameters:
*
*  Return value:
*       EPDK_OK
*       EPDK_FAIL
****************************************************************************************************
*/
__s32 DEV_TVD_Close(__hdle htvd)
{
	__inf("DEV_TVD_Close\n");


	return EPDK_OK;
}
/*
****************************************************************************************************
*
*             DEV_TVD_Read
*
*  Description:
*       DEV_TVD_Read
*
*  Parameters:
*
*  Return value:
*       size*n
*
****************************************************************************************************
*/
__u32 DEV_TVD_Read(void *pdata, __u32 size, __u32 n, __hdle hPower)
{
	return 0;
}
/*
****************************************************************************************************
*
*             DEV_TVD_Write
*
*  Description:
*       DEV_TVD_Write
*
*  Parameters:
*
*  Return value:
*       size*n
*
****************************************************************************************************
*/
__u32 DEV_TVD_Write(const void *pdata, __u32 size, __u32 n, __hdle hPower)
{
	return size * n;
}

__u32 di_init()
{
	__u32 i = 0;
	if( pTvdDiMode == NULL )
	{
		pTvdDiMode = (__tvd_di_mode_t *)tvd_malloc(sizeof(__tvd_di_mode_t));
		if(pTvdDiMode == NULL)
		{
			pTvdDevNode->diftion = 0;
			DebugPrintf("di dev malloc fail\n");
			return EPDK_FAIL;
		}

		tvd_memset(pTvdDiMode, 0, sizeof(__tvd_di_mode_t));
		pTvdDiMode->fp_di = eLIBs_fopen("b:\\USER\\DI", "r+");//"USER", "DI"
		if(pTvdDiMode->fp_di == NULL)
		{
			DebugPrintf("open di fail\n");
			pTvdDevNode->diftion=0;
			return EPDK_FAIL;
		}
		pTvdDiMode->di_full = tvd_linklist_manager_init();
		pTvdDiMode->di_free = tvd_linklist_manager_init();

		pTvdDiMode->di_full->initial(pTvdDiMode->di_full, TVD_LISTTYPE_FULL);
		pTvdDiMode->di_free->initial(pTvdDiMode->di_free, TVD_LISTTYPE_FREE);

		pTvdDiMode->size = tvd_mode.size.width*tvd_mode.size.height;

		if( tvd_mode.store_mode == YUV_MOD_UV_MB_COMBINED)
		{
			pTvdDiMode->DI_Source_Config.type.mod = DI_MB_UVCOMBINE;
		}
		else if(tvd_mode.store_mode == YUV_MOD_UV_NON_MB_COMBINED)
		{

			pTvdDiMode->DI_Source_Config.type.mod = DI_NON_MB_UVCOMBINE;
		}
		else
		{
			__err("di format not support\n");
		}

		pTvdDiMode->DI_Source_Config.src_width = pTvdDevNode->tvd_frame[i].src_rect.width;
		pTvdDiMode->DI_Source_Config.src_height = pTvdDevNode->tvd_frame[i].src_rect.height;
		pTvdDiMode->DI_Source_Config.type.ps = 0 ;
		DebugPrintf("DI_Source_Config.src_width  is %d\n",pTvdDiMode->DI_Source_Config.src_width);
		DebugPrintf("DI_Source_Config.src_height is %d\n",pTvdDiMode->DI_Source_Config.src_height);

		eLIBs_fioctrl(pTvdDiMode->fp_di,DI_CMD_CONFIG_SRC,0,(void*)(&pTvdDiMode->DI_Source_Config));
		for(i=0; i<DI_BUFFER_NUM ; i++)
		{
			tvd_memcpy(&pTvdDiMode->di_frame[i], &pTvdDevNode->tvd_frame[0], sizeof(__tvd_frame_t));
			pTvdDiMode->di_frame[i].addr[0]=(__u32)esMEMS_Palloc(((pTvdDiMode->size+ 1023)>>10), MEMS_PALLOC_MODE_BND_NONE | MEMS_PALLOC_MODE_BNK_NONE);
			if(pTvdDiMode->di_frame[i].addr[0]==NULL)
			{
				DebugPrintf("di buff malloc0 fail\n");
				return EPDK_FAIL;
			}
			pTvdDiMode->di_frame[i].addr[1]=(__u32)esMEMS_Palloc(((pTvdDiMode->size/2 + 1023)>>10), MEMS_PALLOC_MODE_BND_NONE | MEMS_PALLOC_MODE_BNK_NONE);
			if(pTvdDiMode->di_frame[i].addr[1]==NULL)
			{
				DebugPrintf("di buff malloc 0,fail\n");
				return EPDK_FAIL;
			}
			pTvdDiMode->di_frame[i].frame_id = i ;
			if(EPDK_OK != pTvdDiMode->di_free->insert_element(pTvdDiMode->di_free,pTvdDiMode->di_frame[i].frame_id))
			{
				DebugPrintf("impossible di_free insert_element fail,check code![%d]\n",i);
			}

			pTvdDiMode->p_di_frame[i] = &pTvdDiMode->di_frame[i];
		}
		pTvdDiMode->di_task = esKRNL_TCreate(__di_task, NULL, 0x8000, KRNL_priolevel3);
		DebugPrintf("esKRNL_TCreate di_task pTvdDiMode->di_task=%d\n",pTvdDiMode->di_task);
	}
}
__u32 di_exit()
{
	__s32 i;
	if(pTvdDiMode)
	{
		while(esKRNL_TDelReq(pTvdDiMode->di_task) != OS_TASK_NOT_EXIST)
		{
			esKRNL_TimeDlyResume(pTvdDiMode->di_task);
			__here__;
			esKRNL_TimeDly(1);
		}

		pTvdDiMode->di_task = NULL ;
__here__;
		if(pTvdDiMode->fp_di)
		{
			eLIBs_fclose(pTvdDiMode->fp_di);
			pTvdDiMode->fp_di = NULL ;
		}
		__here__;

		for(i=0; i<DI_BUFFER_NUM; i++)
		{
			if(pTvdDiMode->di_frame[i].addr[0])
			{
				 esMEMS_Pfree((void*)pTvdDiMode->di_frame[i].addr[0],(pTvdDiMode->size+ 1023)>>10);
				 pTvdDiMode->di_frame[i].addr[0] = NULL ;
			}
			if(pTvdDiMode->di_frame[i].addr[1])
			{
				esMEMS_Pfree((void*)pTvdDiMode->di_frame[i].addr[1],(pTvdDiMode->size/2+ 1023)>>10);
				pTvdDiMode->di_frame[i].addr[1] = NULL ;
			}
__here__;
		}
		if(pTvdDiMode->di_free)
		{
			pTvdDiMode->di_free->exit(pTvdDiMode->di_free);
			pTvdDiMode->di_free = NULL ;
		}
		__here__;
		if(pTvdDiMode->di_full)
		{
			pTvdDiMode->di_full->exit(pTvdDiMode->di_full);
			pTvdDiMode->di_full = NULL ;
		}
__here__;
		tvd_memset(pTvdDiMode, 0, sizeof(__tvd_di_mode_t));
		tvd_free(pTvdDiMode);
		pTvdDiMode = NULL ;
	}

	return EPDK_OK ;
}

__s32 DEV_TVD_Ioctrl(__hdle hPower, __u32 cmd, __s32 aux, void *pbuffer)
{
	__s32                ret;
	__s32 i;

	//__inf("DEV_TVD_Ioctrl\n");

	ret = EPDK_FAIL;

	TVD_OpLock();

	switch(cmd)
	{
		case DRV_TVD_CMD_SEL_CHANNEL:
		{
			if( (__drv_TVD_sel_channel)aux < TVD_SEL_CHANNEL_MAX )
			{
				pTvdDevNode->tvd_id		= aux;
				ret = EPDK_OK;
			}
			else
			{
				ret = EPDK_FAIL;
				__msg("DRV_TVD_CMD_SEL_CHANNEL FAIL!\n");
			}
			break;
		}
		case DRV_TVD_CMD_CHANGE_CHANNEL:
		{
			if( (__drv_TVD_sel_channel)aux < TVD_SEL_CHANNEL_MAX )
			{
				if( pTvdDevNode->tvd_id!= aux )
				{
					__log("start to change tvd channel to %d\n",aux);
					BSP_TVD_capture_off(pTvdDevNode->tvd_id);
					pTvdDevNode->tvd_id		= aux;
					BSP_TVD_input_select(pTvdDevNode->tvd_id);
					BSP_TVD_capture_on(pTvdDevNode->tvd_id);
				}
				ret = EPDK_OK;
			}
			else
			{
				ret = EPDK_FAIL;
				__msg("DRV_TVD_CMD_CHANGE_CHANNEL FAIL!\n");
			}
			break;
		}
		case DRV_TVD_CMD_SEL_SOURCE:
		{
			if( (__drv_TVD_sel_source)aux < TVD_SEL_SOURCE_MAX )
			{
				pTvdDevNode->interface = aux;
				ret = EPDK_OK;
			}
			else
			{
				ret = EPDK_FAIL;
				__msg("DRV_TVD_CMD_SEL_SOURCE FAIL!\n");
			}
			break;
		}
		case DRV_TVD_CMD_PAL_NTSC:
		{
			if( (__drv_TVD_system)aux < TVD_SYSTEM_FORMAT_MAX )
			{
				pTvdDevNode->system		= aux;
				ret = EPDK_OK;
			}
			else
			{
				ret = EPDK_FAIL;
				__msg("DRV_TVD_CMD_PAL_NTSC FAIL!\n");
			}
			break;
		}
		case DRV_TVD_CMD_YPbPr_SIZE:
		{
			if( (__drv_TVD_YPbPr_size)aux < TVD_YPbPr_SIZE_MAX )
			{
				pTvdDevNode->system		= aux;
				ret = EPDK_OK;
			}
			else
			{
				ret = EPDK_FAIL;
				__msg("DRV_TVD_CMD_YPbPr_SIZE FAIL!\n");
			}
			break;
		}
		case DRV_TVD_CMD_SEL_FORMAT:
		{
			if( (__drv_TVD_mod_fmt_t)aux < TVD_MOD_FMT_MAX )
			{
				__u32 format = TVD_PL_YUV420;
				if(TVD_UV_NON_MB_COMBINED_YUV422==aux)
					format = TVD_PL_YUV422;
				else if(TVD_UV_NON_MB_COMBINED_YUV420==aux)
					format = TVD_PL_YUV420;
				else if(TVD_UV_MB_COMBINED_YUV420==aux)
					format = TVD_MB_YUV420;
				pTvdDevNode->format = format;
				ret = EPDK_OK;
			}
			else
			{
				ret = EPDK_FAIL;
				__msg("DRV_TVD_CMD_SEL_FORMAT FAIL!\n");
			}
			break;
		}
		case DRV_TVD_CMD_INIT:
		{

			__inf("tvd buffer number = %d\n", TVD_BUFFER_NUM);
			for (i=0; i<TVD_BUFFER_NUM; i++)
			{
				pTvdDevNode->p_tvd_frame[i] = &pTvdDevNode->tvd_frame[i];
			}
			if( aux>=0 && aux<TVD_SEL_CHANNEL_MAX )
			{
				pTvdDevNode->tvd_id = aux;
				ret = EPDK_OK;
			}
			else
			{
				ret = EPDK_FAIL;
				__wrn("tvd_id is a invalid data!\n");
				break;
			}

			BSP_TVD_irq_enable(pTvdDevNode->tvd_id, TVD_FRAME_DONE);
			esINT_InsISR(INTC_IRQNO_TVDEC, (__pISR_t)tvd_irq_handle, NULL);
			esINT_EnableINT(INTC_IRQNO_TVDEC);

			__inf("DRV_TVD_CMD_INIT\n");
			ret = EPDK_OK;
			break;
		}
		case DRV_TVD_CMD_CONFIG:
		{
			__tvd_config_para_t* config_para = (__tvd_config_para_t*)pbuffer;
			if(config_para)
			{
				if( config_para->tvd_channel < TVD_SEL_CHANNEL_MAX )
				{
					pTvdDevNode->tvd_id = config_para->tvd_channel;
				}
				if(config_para->format < TVD_MOD_FMT_MAX)
				{
					__u32 format = TVD_PL_YUV420;
					if(TVD_UV_NON_MB_COMBINED_YUV422 == config_para->format)
						format = TVD_PL_YUV422;
					else if(TVD_UV_NON_MB_COMBINED_YUV420 == config_para->format)
						format = TVD_PL_YUV420;
					else if( TVD_UV_MB_COMBINED_YUV420 == config_para->format)
						format = TVD_MB_YUV420;
					pTvdDevNode->format = format;
				}
				if(config_para->system < TVD_SYSTEM_FORMAT_MAX)
				{
					pTvdDevNode->system = config_para->system;
				}
				pTvdDevNode->filter_3D_en = config_para->filter_3D_en;
			}

			__inf("***********************************************\n");
			__inf("interface:%d, system:%d, format:%d\n", pTvdDevNode->interface, pTvdDevNode->system, pTvdDevNode->format);
			__inf("***********************************************\n");

			tvd_dev_init(pTvdDevNode->interface, pTvdDevNode->system, pTvdDevNode->format,pTvdDevNode->x_off,pTvdDevNode->y_off);
			BSP_TVD_set_fmt(0,pTvdDevNode->format);
			BSP_TVD_config(pTvdDevNode->interface, pTvdDevNode->system,pTvdDevNode->format,pTvdDevNode->x_off,pTvdDevNode->y_off);
			if(pTvdDevNode->filter_3D_en)
			{
				p3D_buf = esMEMS_Palloc(4<<10,0);
				BSP_TVD_3D_COMB_Filter(1,(__u32)esMEMS_VA2PA(p3D_buf));
			}
			//esKRNL_TimeDly(10);
			BSP_TVD_y_peak(1);
			BSP_TVD_c_peak(1);
			BSP_TVD_input_select(pTvdDevNode->tvd_id);

#ifdef AUTO_CHANGE_SYSTEM_EN
			pTvdDevNode->status_task_id=esKRNL_TCreate(tvd_status_task, NULL, 0x8000, KRNL_priolevel4);
#endif

			ret = EPDK_OK;
			break;
		}
		case DRV_TVD_CMD_EXIT:
		{
			tvd_dev_exit();

			BSP_TVD_irq_disable(pTvdDevNode->tvd_id, TVD_FRAME_DONE);
			esINT_UniISR(INTC_IRQNO_TVDEC, (__pISR_t)tvd_irq_handle);
			esINT_DisableINT(INTC_IRQNO_TVDEC);

#ifdef AUTO_CHANGE_SYSTEM_EN
			while(esKRNL_TDelReq(pTvdDevNode->status_task_id) != OS_TASK_NOT_EXIST)
			{
				esKRNL_TimeDlyResume(pTvdDevNode->status_task_id);
				__here__;
				esKRNL_TimeDly(1);
			}
#endif

			if( pTvdDevNode->filter_3D_en && p3D_buf)
			{
				esMEMS_Pfree(p3D_buf, 4<<10);
				p3D_buf = NULL;
				BSP_TVD_3D_COMB_Filter(0,0);
				pTvdDevNode->filter_3D_en =  0 ;
			}
			if( pTvdDevNode->diftion==1)
			{
				di_exit();
				pTvdDevNode->diftion = 0 ;
			}

			ret = EPDK_OK;
			break;
		}
		case DRV_TVD_CMD_SET_MODE:
		{
			__tvd_mode_t *p=pbuffer;
			tvd_mode = *p;

			__inf("DRV_TVD_CMD_SET_MODE\n");
			ret = EPDK_OK;
			break;
		}
		case DRV_TVD_CMD_GET_MODE:
		{
			__tvd_mode_t *p=pbuffer;
			*p = tvd_mode;

			__inf("DRV_TVD_CMD_GET_MODE\n");
			ret = EPDK_OK;
			break;
		}
		case DRV_TVD_CMD_GET_MODE_ALL:
		{
			__tvd_mode_all_t *p = pbuffer;
			*p = tvd_mode_all;

			__inf("DRV_TVD_CMD_GET_MODE_ALL\n");
			ret = EPDK_OK;
			break;
		}
		case DRV_TVD_CMD_SET_FRAME_QUEUE:
		{
			__tvd_frame_queue_t *pFrameQueue = (__tvd_frame_queue_t*)pbuffer;

			if(pFrameQueue->num != TVD_BUFFER_NUM)
			{
				__wrn("careful! num[%d] != TVD_BUFFER_NUM[%d]\n", pFrameQueue->num, TVD_BUFFER_NUM);
				//return EPDK_FAIL;
			}
			else
			{
				__wrn("tvd_frame_num[%d]\n", pFrameQueue->num);
			}
			if(pFrameQueue->num > TVD_BUFFER_NUM)
			{
				__wrn("fatal error, num[%d] > TVD_BUFFER_NUM[%d]\n", pFrameQueue->num, TVD_BUFFER_NUM);
				return EPDK_FAIL;
			}

			pTvdDevNode->tvd_frame_num = pFrameQueue->num;
			for(i=0; i<pFrameQueue->num; i++)   //现在num就等于TVD_BUFFER_NUM，为下一步修改做准备
			{
				tvd_memcpy(&pTvdDevNode->tvd_frame[i], &pFrameQueue->tvd_frame_array[i], sizeof(__tvd_frame_t));
			}

			ret = EPDK_OK;
			break;
		}
		case DRV_TVD_CMD_CAPTURE_ON:
		{
			__s32 frame_id;
			__s32 index;//index切切不要用全局变量

			//first_skip_frm_num = 0 ;
			if (tvd_check_mode_valid()!=EPDK_OK){
				__wrn("tvd mode invalid!\n");
				break;
			}
			else
			{
				tvd_dev_set_mode(valid_mode_idx); //设置模式
			}

			pTvdDevNode->pts = 0;

			pTvdDevNode->full2->initial(pTvdDevNode->full2, TVD_LISTTYPE_FULL);
			pTvdDevNode->free2->initial(pTvdDevNode->free2, TVD_LISTTYPE_FREE);

			for (i=0; i<pTvdDevNode->tvd_frame_num; i++)
			{

				pTvdDevNode->tvd_frame[i].bProgressiveSrc   = 0;//bProgressiveSrc;
				pTvdDevNode->tvd_frame[i].bTopFieldFirst    = 1;//bTopFieldFirst;
				pTvdDevNode->tvd_frame[i].eAspectRatio      = 1000;//eAspectRatio;
				pTvdDevNode->tvd_frame[i].color_format      = tvd_mode.color_format;
				pTvdDevNode->tvd_frame[i].src_rect.width    = pTvdDevNode->tvd_frame[i].dst_rect.width = tvd_mode.size.width;
				pTvdDevNode->tvd_frame[i].frame_rate        = tvd_mode.frame_rate;
				pTvdDevNode->tvd_frame[i].uPts              = pTvdDevNode->pts;
				pTvdDevNode->tvd_frame[i].bPtsValid         = 1;
				pTvdDevNode->tvd_frame[i].component_seq     = tvd_mode.component_seq;
				pTvdDevNode->tvd_frame[i].store_mode        = tvd_mode.store_mode;

				if(EPDK_OK != pTvdDevNode->free2->insert_element(pTvdDevNode->free2, pTvdDevNode->tvd_frame[i].frame_id))
				{
					DebugPrintf("impossible free2_insert fail,check code![%d]\n",i);
				}
			}
			pTvdDevNode->tvd_mode_last = tvd_mode;

			frame_id = pTvdDevNode->free2->delete_element(pTvdDevNode->free2);
			if (frame_id != -1)
			{
				//在free中请求buffer成功
				index = translate_frame_id_to_index(frame_id);

				BSP_TVD_set_addr_y(pTvdDevNode->tvd_id, (__u32)esMEMS_VA2PA((void *)pTvdDevNode->tvd_frame[index].addr[0]));
				BSP_TVD_set_addr_c(pTvdDevNode->tvd_id, (__u32)esMEMS_VA2PA((void *)pTvdDevNode->tvd_frame[index].addr[1]));

				pTvdDevNode->frame_id_last = frame_id;

			}
			else
			{
				__wrn("tvd no buffer!\n");
			}

			if( pTvdDevNode->format == TVD_MB_YUV420 )
				pTvdDevNode->diftion = 0 ;

			if(pTvdDevNode->diftion == 1)
			{
				di_init();
			}
			BSP_TVD_capture_on(pTvdDevNode->tvd_id);
#ifdef AUTO_CHANGE_SYSTEM_EN
			IsCaptureOn = EPDK_TRUE ;
#endif
			__log("DRV_TVD_CMD_CAPTURE_ON\n");
			ret = EPDK_OK;
			break;
		}
		case DRV_TVD_CMD_CAPTURE_OFF:
		{
#ifdef AUTO_CHANGE_SYSTEM_EN
			IsCaptureOn = EPDK_FALSE;
#endif
			BSP_TVD_capture_off(pTvdDevNode->tvd_id);//关中断发生器
			//first_skip_frm_num = 0 ;
			first_flag=0;
			lost_frame_num=0;

			ret = EPDK_OK;
			esKRNL_TimeDly(4);  //确保最后一个中断处理程序被执行。所以delay 40ms

			if(pTvdDevNode->diftion == 1)
			{
				di_exit();
			}
			pTvdDevNode->full2->initial(pTvdDevNode->full2, TVD_LISTTYPE_FULL);
			pTvdDevNode->free2->initial(pTvdDevNode->free2, TVD_LISTTYPE_FREE);

			__log("DRV_TVD_CMD_CAPTURE_OFF\n");

			break;
		}
		case DRV_TVD_CMD_ENABLE_DI_FUNTION:
		{
			pTvdDevNode->diftion = aux;
			__inf("DRV_TVD_CMD_SET_DI_FUNTION\n");
			ret = EPDK_OK;
			break;
		}

		case DRV_TVD_CMD_SET_PTS:
		{
			pTvdDevNode->pts = aux;
			__inf("DRV_TVD_CMD_SET_PTS\n");
			ret = EPDK_OK;
			break;
		}
		case DRV_TVD_CMD_GET_PTS:
		{
			ret = pTvdDevNode->pts;
			__inf("DRV_TVD_CMD_GET_PTS\n");
			ret = EPDK_OK;
			break;
		}
		case DRV_TVD_CMD_REQUEST_FRAME:
		{
			__s32 index;
			__s32 frame_id;//index切切不要用全局变量

#ifdef WRITE_DATA_TO_FILE
			static __s32 frame_counter=0,file_index=0;

#endif

			if(pTvdDevNode->diftion == 1)
			{
				frame_id = pTvdDiMode->di_full->delete_element(pTvdDiMode->di_full);
				if (frame_id != -1)
				{
					__tvd_frame_t **pp = (__tvd_frame_t ** )pbuffer;
					index = translate_frame_id_to_index(frame_id);
					*pp = pTvdDiMode->p_di_frame[index];
					ret = EPDK_OK;
					#ifdef WRITE_DATA_TO_FILE
					frame_counter++;
					if( frame_counter>=30)
					{
						ES_FILE* fp ;
						char path[1024];
						eLIBs_sprintf(path,"f:\\yuv420uvcombine-y%d.dat",file_index);
						fp = eLIBs_fopen(path, "w") ;
						if(fp)
						{
							eLIBs_fwrite((void*)pTvdDiMode->p_di_frame[index]->addr[0],pTvdDiMode->p_di_frame[index]->src_rect.width*pTvdDiMode->p_di_frame[index]->src_rect.height,1,fp);
							eLIBs_fclose( fp ) ;
						}
						eLIBs_sprintf(path,"f:\\yuv420uvcombine-uv%d.dat",file_index);
						fp = eLIBs_fopen(path, "w") ;
						if(fp)
						{
							eLIBs_fwrite((void*)pTvdDiMode->p_di_frame[index]->addr[1],pTvdDiMode->p_di_frame[index]->src_rect.width*pTvdDiMode->p_di_frame[index]->src_rect.height/2,1,fp);
							eLIBs_fclose( fp ) ;
						}
						frame_counter = 0;
						file_index++;
					}

					#endif

				 }
			}
			else
			{
				frame_id = pTvdDevNode->full2->delete_element(pTvdDevNode->full2);
				if (frame_id != -1)
				{
					__tvd_frame_t **pp = (__tvd_frame_t ** )pbuffer;
					index = translate_frame_id_to_index(frame_id);
					*pp = pTvdDevNode->p_tvd_frame[index];

					ret = EPDK_OK;
				 }
			}

			break;
		}
		case DRV_TVD_CMD_RELEASE_FRAME:
		{
			if(pTvdDevNode->diftion==1)
			{
				pTvdDiMode->di_free->insert_element(pTvdDiMode->di_free,aux);
			}
			else
			{
				pTvdDevNode->free2->insert_element(pTvdDevNode->free2, aux);
			}
			ret = EPDK_OK;
			break;
		}
		case DRV_TVD_CMD_SET_PTS_MODE:
		{
			pTvdDevNode->pts_flag = aux;
			ret = EPDK_OK;
			break;
		}
		case DRV_TVD_CMD_INSTALL_CALLBACK_GET_PTS:
		{
			pTvdDevNode->CB_GetPts = (__pCBK_t)pbuffer;
			ret = EPDK_OK;
			break;
		}
		case DRV_TVD_CMD_SET_COLOR_EFFECT:
		{
			ret=EPDK_FAIL;
			break;
		}
		case DRV_TVD_CMD_GET_COLOR_EFFECT:
		{
			ret=EPDK_FAIL;
			break;
		}
		case DRV_TVD_CMD_SET_AWB:
		{
			ret=EPDK_FAIL;
			break;
		}
		case DRV_TVD_CMD_GET_AWB:
		{
			ret=EPDK_FAIL;
			break;
		}
		case DRV_TVD_CMD_SET_AE:
		{
			ret=EPDK_FAIL;
			break;
		}
		case DRV_TVD_CMD_GET_AE:
		{
			ret=EPDK_FAIL;
			break;
		}
		case DRV_TVD_CMD_SET_BRIGHT:
		{
			ret=EPDK_FAIL;
			break;
		}
		case DRV_TVD_CMD_GET_BRIGHT:
		{
			ret=EPDK_FAIL;
			break;
		}
		case DRV_TVD_CMD_SET_CONTRAST:
		{
			ret=EPDK_FAIL;
			break;
		}
		case DRV_TVD_CMD_GET_CONTRAST:
		{
			ret=EPDK_FAIL;
			break;
		}
		case DRV_TVD_CMD_SET_BAND:
		{
			ret=EPDK_FAIL;
			break;
		}
		case DRV_TVD_CMD_GET_BAND:
		{
			ret=EPDK_FAIL;
			break;
		}
		case DRV_TVD_CMD_GET_PROGRSSV_INFO:
		{
			ret = 0;
			__inf("DRV_TVD_CMD_GET_PROGRSSV_INFO\n");
			break;
		}
		case DRV_TVD_CMD_GET_ADC_STATUS:
		{
			ret = BSP_TVD_get_status(aux);
			break;

		}
		case DRV_TVD_CMD_SET_TV_SEL:
		{
			BSP_TVD_input_select(aux);
			break;
		}
		default:
		{
			__wrn("Unkonwn Command...\n");
			ret=EPDK_FAIL;
			break;
		}
	}
	//if( ret == EPDK_FAIL )
		//__inf("TVD drv CMD:%d FAIL\n", cmd);

	TVD_OpUnlock();

	return ret;
}

static  __s32   tvd_clk_init(void)
{
	__u32 temp_rd,mclk_div;
//ahb bus clock
	pTvdDevNode->tvd_ahbclk = tvd_OpenMclk(CSP_CCM_MOD_CLK_AHB_TVD);
	if(!pTvdDevNode->tvd_ahbclk)
	{
		__err("tvd open ahb clock fail\n");
		return EPDK_FAIL;
	}
//to sdram clock
	pTvdDevNode->tvd_sdramclk = tvd_OpenMclk(CSP_CCM_MOD_CLK_SDRAM_TVD);
	if(!pTvdDevNode->tvd_sdramclk)
	{
		__err("tvd open sdram clock fail\n");
		return EPDK_FAIL;
	}
//output clock
	tvd_outclk = pTvdDevNode->tvd_outclk = tvd_OpenMclk(CSP_CCM_MOD_CLK_TVD_CLK1);
	if(!pTvdDevNode->tvd_outclk)
	{
		__err("tvd open out clock fail\n");
		return EPDK_FAIL;
	}
//output clock set to 297000000
	tvd_SetMclkSrc(tvd_outclk,CSP_CCM_SYS_CLK_VIDEO_PLL_1X);
	temp_rd=tvd_GetSrcFreq(CSP_CCM_SYS_CLK_VIDEO_PLL_1X);
	mclk_div = temp_rd/(tvd_mclk_freq*1000000);
	tvd_SetMclkDiv(tvd_outclk,mclk_div);
	__msg("output clock: %d\n", temp_rd);


	tvd_MclkReset(pTvdDevNode->tvd_outclk,0);
	//open clock at last
	tvd_MclkOnOff(pTvdDevNode->tvd_ahbclk, CLK_ON);
	tvd_MclkOnOff(pTvdDevNode->tvd_sdramclk, CLK_ON);
	tvd_MclkOnOff(pTvdDevNode->tvd_outclk, CLK_ON);
	//*((volatile __u32*)(0xf1c20100)) |= (1<<3) ;
	return EPDK_OK;
}

static  __s32   tvd_clk_exit(void)
{
//tvd ahb clock
	if(pTvdDevNode->tvd_ahbclk)
	{
		tvd_MclkOnOff(pTvdDevNode->tvd_ahbclk, CLK_OFF);
		tvd_CloseMclk(pTvdDevNode->tvd_ahbclk);
		pTvdDevNode->tvd_ahbclk =NULL;
	}

//sdram to tvd clock
	if(pTvdDevNode->tvd_sdramclk)
	{
		tvd_MclkOnOff(pTvdDevNode->tvd_sdramclk, CLK_OFF);
		tvd_CloseMclk(pTvdDevNode->tvd_sdramclk);
		pTvdDevNode->tvd_sdramclk = NULL;
	}

//tvd output clock
	if(pTvdDevNode->tvd_outclk)
	{
		//tvd_SetMclkSrc(pTvdDevNode->tvd_outclk, CSP_CCM_SYS_CLK_VIDEO_PLL_1X);//default//CSP_CCM_SYS_CLK_VIDEO_PLL_1X ==> note
		tvd_MclkOnOff(pTvdDevNode->tvd_outclk, CLK_OFF);
		tvd_MclkReset(pTvdDevNode->tvd_outclk,1);
		tvd_CloseMclk(pTvdDevNode->tvd_outclk);
		pTvdDevNode->tvd_outclk = NULL;
		tvd_outclk = NULL;
	}

	return EPDK_OK;
}
//=========================================================================================

/*******************************************************************************
Function name: TVD_DEV_NODE_Init_Part1
Description:
	1.初始化分多个阶段，在不同的时机调用.此为第一阶段.
Parameters:

Return:
	EPDK_OK/EPDK_FAIL
Time: 2010/1/4
*******************************************************************************/
__s32 TVD_DEV_NODE_Init_Part1()
{
	__u8    err;
	__u32	x_off, y_off;
	if(pTvdDevNode)
	{
		__wrn("tvd device node resource has been requested already!\n");
		return EPDK_OK;
	}
	pTvdDiMode = NULL ;
	pTvdDevNode = (__tvd_dev_t*)tvd_malloc(sizeof(__tvd_dev_t));
	if(!pTvdDevNode)
	{
		__wrn("request memory for tvd device handle failed!\n");
		return EPDK_FAIL;
	}
	tvd_memset(pTvdDevNode, 0, sizeof(__tvd_dev_t));



	pTvdDevNode->x_off = 0 ;
	pTvdDevNode->y_off = 0 ;
	pTvdDevNode->tvd_id    = TVD_CHANNEL_0;
	pTvdDevNode->interface = TVD_SOURCE_CVBS;
	pTvdDevNode->system    = TVD_SOURCE_NTSC;
	pTvdDevNode->format    = TVD_PL_YUV420 ;
	pTvdDevNode->tvd_lock = tvd_SemCreate(1);
	if(NULL == pTvdDevNode->tvd_lock)
	{
		__wrn("create semaphore tvd_lock fail\n");
		goto __err0;
	}
	pTvdDevNode->full2 = tvd_linklist_manager_init();
	pTvdDevNode->free2 = tvd_linklist_manager_init();
	if(NULL==pTvdDevNode->full2 || NULL==pTvdDevNode->free2)
	{
		goto __err1;
	}
	pTvdDevNode->full2->initial(pTvdDevNode->full2, TVD_LISTTYPE_FULL);
	pTvdDevNode->free2->initial(pTvdDevNode->free2, TVD_LISTTYPE_FREE);
	return EPDK_OK;
__err1:
	if(pTvdDevNode->full2)
	{
		pTvdDevNode->full2->exit(pTvdDevNode->full2);
		pTvdDevNode->full2 = NULL;
	}
	if(pTvdDevNode->free2)
	{
		pTvdDevNode->free2->exit(pTvdDevNode->free2);
		pTvdDevNode->free2 = NULL;
	}
	tvd_SemDel(pTvdDevNode->tvd_lock, OS_DEL_ALWAYS, &err);
	pTvdDevNode->tvd_lock = NULL;
__err0:
	tvd_free(pTvdDevNode);
	pTvdDevNode = NULL;
	return EPDK_FAIL;
}
__s32 TVD_DEV_NODE_Init_Part2(__u32 tvd_channle,__u32 system)
{
	__s32   ret;
	if(NULL == pTvdDevNode)
	{
		__wrn("fatal error!, check pTvdDevNode == NULL\n");
		return EPDK_FAIL;
	}

	//add your code here
	ret = tvd_clk_init();
	if(ret != EPDK_OK)
	{
		goto _err0;
	}
	if( (__drv_TVD_sel_channel)tvd_channle < TVD_SEL_CHANNEL_MAX )
	{
		pTvdDevNode->tvd_id		= tvd_channle;
	}
	if( (__drv_TVD_system)system < TVD_SYSTEM_FORMAT_MAX )
	{
		pTvdDevNode->system	   = system;
	}
	BSP_TVD_init();
	BSP_TVD_config(pTvdDevNode->interface, pTvdDevNode->system,pTvdDevNode->format,pTvdDevNode->x_off,pTvdDevNode->y_off);

	return EPDK_OK;
_err0:
	tvd_clk_exit();
	return EPDK_FAIL;

}

__s32 TVD_DEV_NODE_Exit()
{
	__u8    err;
	if(NULL == pTvdDevNode)
	{
		return EPDK_OK;
	}
	if(pTvdDevNode->full2)
	{
		pTvdDevNode->full2->exit(pTvdDevNode->full2);
		pTvdDevNode->full2 = NULL;
	}
	if(pTvdDevNode->free2)
	{
		pTvdDevNode->free2->exit(pTvdDevNode->free2);
		pTvdDevNode->free2 = NULL;
	}
	if(pTvdDevNode->tvd_lock)
	{
		tvd_SemDel(pTvdDevNode->tvd_lock, OS_DEL_ALWAYS, &err);
		pTvdDevNode->tvd_lock = NULL;
	}
	tvd_clk_exit();
	tvd_free(pTvdDevNode);
	pTvdDevNode = NULL;
	return EPDK_OK;
}

void tvd_mclk_on_off(__bool para)
{
	if (para==0)
	{
		tvd_MclkOnOff(pTvdDevNode->tvd_outclk, CLK_OFF);
		//*((volatile __u32*)(0xf1c20124)) &= ~(1<<31) ;
	}

	else if(para==1)
	{
		tvd_MclkOnOff(pTvdDevNode->tvd_outclk, CLK_ON);
		//*((volatile __u32*)(0xf1c20124)) |= (1<<31) ;
	}
}



