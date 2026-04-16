/*
*********************************************************************************************************
*                                                    MELIS
*                                    the Easy Portable/Player Develop Kits
*                                                 eBoot Module
*
*                                 (c) Copyright 2006-2010, All winners Co,Ld.
*                                             All Rights Reserved
*
* File    : update_nor.c
* By      : james
* Version : 1.0.0
* Date    : 2011-08-23
* Descript: 
* Update  : date              author         version   notes
*           2011-08-23        james deng     1.0.0     build the file.
*********************************************************************************************************
*/

#include "update_nor.h"
#include "image/image.h"

#define FIX_HIGH_CAPACITY_NO_MEMORY_UPDATE
//#define DEBUG_UPDATE_BURN_NOR
typedef struct __mod_update
{
    __u8 mid;
    __u8 used;
	__u8 mtsk;
    __u8 reserved;
} __mod_update_t;

static __mod_update_t  *mod_update;
static __update_info_t update_info={0};
	
extern __s32 DISK_Clear(void);
extern __s32 DISK_Burn(char * data, __u32 start, __u32 len);
extern __s32 DISK_Read(char *data, __u32 start, __u32 len);
extern __s32 FW_GetClear(const char *fw_name, __update_info_t *info);
extern __s32 FW_GetClear_new(const char *fw_name, __update_info_t *info);
extern void FW_Clear(void);
extern void FW_Clear_buf(void);
/*
*********************************************************************************************************
* Function   : burn_tsk
*              
* Description: 
*              
* Arguments  : 
*              
* Return     : 
*              
* Notes      : 
*              
*********************************************************************************************************
*/
extern 	HIMAGE g_h_img;
extern 	HIMAGEITEM g_h_item;


/*
************************************************************************************************************
*
*                                             function
*
*    name          :
*
*    parmeters     :
*
*    return        :
*
*    note          :
*
*
************************************************************************************************************
*/
static __u32 add_sum(void *buffer, __u32 length)
{
	unsigned int *buf;
	unsigned int count;
	unsigned int sum;

	count = length >> 2;                         // 以 字（4bytes）为单位计数
	sum = 0;
	buf = (unsigned int *)buffer;
	while(count--)
	{
		sum += *buf++;                         // 依次累加，求得校验和
	};

	switch(length & 0x03)
	{
		case 0:
			return sum;
		case 1:
			sum += (*buf & 0x000000ff);
			break;
		case 2:
			sum += (*buf & 0x0000ffff);
			break;
		case 3:
			sum += (*buf & 0x00ffffff);
			break;
	}

	return sum;
}

static void burn_tsk(void *arg){
	__u32 i = 0;
	__u32 read_sum=0;
	__u32 burn_unit = (update_info.len /UPDATE_BURN_STEP);//以扇区为单位，512B为一个扇区

    __msg("begin to burn\n");
	while (1)
	{
		if ( esKRNL_TDelReq(OS_PRIO_SELF) == OS_TASK_DEL_REQ ){
			break;
		}

		if (i < UPDATE_BURN_STEP){
			//modify by hot.lee
			//分16次读，每次512K
			//Img_ReadItemData(g_h_img,g_h_item, update_info.data, (update_info.len<<9)>>4);
			//DISK_Burn(update_info.data + i * burn_unit * 512, i * burn_unit, burn_unit);
			char *pbuf = (char *)((__u32)update_info.data+i * burn_unit*512);
			DISK_Burn(pbuf, i * burn_unit, burn_unit);

			eLIBs_printf("write================================\n");			 
			{
				__u32 j;
				__u8   *pbuf=(__u8 *)((__u32)update_info.data+i * burn_unit*512);

				eLIBs_printf("k=%d================================\n",i);
				for(j=0; j<16; j++)
				{
					eLIBs_printf("%2x ",pbuf[j]);
				}
				eLIBs_printf("\n");
				eLIBs_printf("================================\n");
			}	

#if 1
			//eLIBs_printf("read back================================\n");
			eLIBs_memset(update_info.data,0,burn_unit*512);
			DISK_Read(update_info.data, i * burn_unit, burn_unit);
			{
				__u32 j;
				__u8   *pbuf=(__u8 *)(update_info.data);

				//eLIBs_printf("k=%d================================\n",i);
				//for(j=0; j<16; j++)
				//{
				//	eLIBs_printf("%2x ",pbuf[j]);
				//}
				//eLIBs_printf("\n");
				//eLIBs_printf("================================\n");
				}
			{
				read_sum+=add_sum(update_info.data,burn_unit*512);
			}
#endif

			if(++i == UPDATE_BURN_STEP)
				update_info.burn_prog = 100;
			else
				update_info.burn_prog += 6;
		}

		esKRNL_TimeDly(10);
	}

	if(read_sum != update_info.verify_value)
	{
		update_info.burn_ok = -1;
		while(1)
		{
			eLIBs_printf("======================================================\n");
			eLIBs_printf("burn fail................\n");
			eLIBs_printf("pc crc=%08x................\n",update_info.verify_value);
			eLIBs_printf("nor crc=%08x................\n",read_sum);
			eLIBs_printf("======================================================\n");
			esKRNL_TimeDly(100);
		}
	}
	{
		eLIBs_printf("======================================================\n");
		eLIBs_printf("burn OK................\n");
		eLIBs_printf("pc crc=%08x................\n",update_info.verify_value);
		eLIBs_printf("nor crc=%08x................\n",read_sum);
		eLIBs_printf("======================================================\n");
		esKRNL_TimeDly(100);
	}
	//FW_Clear(); //add by hot.lee
	FW_Clear_buf();
	esKRNL_TDel(OS_PRIO_SELF);
}
/*shiqingli 20190730 add:为大容量flash升级，固件太大，原来的方案会申请较大内存
可能会失败，这个函数兼容了原来8M的固件，按逻辑来说，不管
固件多大，使用这个函数都能升级成功*/
static void burn_tsk_new(void *arg)
{
	__u32 Buff_Index = 0, Write_Index = 0;
	__u32 read_sum=0;
	__u32 burn_unit = 8*1024*2/UPDATE_BURN_STEP;//以扇区为单位，512B为一个扇区
	__u32 burned_length = 0;
	
#ifdef 	DEBUG_UPDATE_BURN_NOR		
    __msg("begin to burn\n");
	eLIBs_printf("update_info.len:%d\n", update_info.len);
	eLIBs_printf("burn_unit:%d\n", burn_unit);
#endif
	update_info.burn_prog = 0;
	Buff_Index = 0;
	while (1)
	{
		if ( esKRNL_TDelReq(OS_PRIO_SELF) == OS_TASK_DEL_REQ ){
			break;
		}
#ifdef 	DEBUG_UPDATE_BURN_NOR		
		eLIBs_printf("Buff_Index:%d\n", Buff_Index);
		eLIBs_printf("Write_Index:%d\n", Write_Index);
#endif
		if (Buff_Index < UPDATE_BURN_STEP) {
			char *pbuf = (char *)((__u32)update_info.data + Buff_Index*burn_unit*512);
			DISK_Burn(pbuf, Write_Index*burn_unit, burn_unit);
#ifdef 	DEBUG_UPDATE_BURN_NOR		
			eLIBs_printf("write:\n================================\n");	
			{
				__u32 j;
				__u8   *pbuf=(__u8 *)((__u32)update_info.data + Buff_Index*burn_unit*512);

				for(j=0; j<16; j++)
				{
					eLIBs_printf("%2x ", pbuf[j]);
				}
				eLIBs_printf("\n");
				eLIBs_printf("================================\n");
			}	
#endif
			eLIBs_memset(update_info.data, 0, burn_unit*512);
			DISK_Read(update_info.data, Write_Index*burn_unit, burn_unit);
#ifdef DEBUG_UPDATE_BURN_NOR	
			eLIBs_printf("read back:\n================================\n");
			{
				__u32 j;
				__u8   *pbuf=(__u8 *)(update_info.data);

				for(j=0; j<16; j++)
				{
					eLIBs_printf("%2x ",pbuf[j]);
				}
				eLIBs_printf("\n");
				eLIBs_printf("================================\n");
			}
#endif
			read_sum += add_sum(update_info.data, burn_unit*512);
			burned_length += burn_unit*512;
			update_info.burn_prog = burned_length*100/(update_info.len<<9);
			Buff_Index++;
			Write_Index++;
			eLIBs_printf("%s %d %s burn_prog:%d\n", __FILE__, __LINE__, __func__, update_info.burn_prog);
		}
		else if (burned_length < update_info.len<<9){
			Buff_Index = 0;
			eLIBs_memset(update_info.data, 0, 8*1024*1024);
#ifdef DEBUG_UPDATE_BURN_NOR	
			eLIBs_printf("update_info.len:%d\n", update_info.len<<9);
#endif
			Img_ReadItemData(g_h_img, g_h_item, update_info.data, 8*1024*1024);
		}else {
			update_info.burn_prog = 100;
			eLIBs_printf("%s %d %s burn_prog:%d\n", __FILE__, __LINE__, __func__, update_info.burn_prog);
		}
		esKRNL_TimeDly(10);
	}

	if(read_sum != update_info.verify_value)
	{
		update_info.burn_ok = -1;
		while(1)
		{
			eLIBs_printf("======================================================\n");
			eLIBs_printf("burn fail................\n");
			eLIBs_printf("pc crc=%08x................\n",update_info.verify_value);
			eLIBs_printf("nor crc=%08x................\n",read_sum);
			eLIBs_printf("======================================================\n");
			esKRNL_TimeDly(100);
		}
	}
	else
	{
		eLIBs_printf("======================================================\n");
		eLIBs_printf("burn OK................\n");
		eLIBs_printf("pc crc=%08x................\n",update_info.verify_value);
		eLIBs_printf("nor crc=%08x................\n",read_sum);
		eLIBs_printf("======================================================\n");
		esKRNL_TimeDly(100);
	}
	FW_Clear(); //add by hot.lee
	esKRNL_TDel(OS_PRIO_SELF);
}
/*
*********************************************************************************************************
* Function   : update_fw_start
*              
* Description: 
*              
* Arguments  : 
*              
* Return     : 
*              
* Notes      : 
*              
*********************************************************************************************************
*/
#ifndef FIX_HIGH_CAPACITY_NO_MEMORY_UPDATE
static __s32 update_fw_start(const char *fw_name)
{
	eLIBs_memset(&update_info, 0, sizeof(update_info));
    
    __msg("get clear firmware\n");
	/* get clear fw */
	if (FW_GetClear(fw_name,&update_info) == EPDK_FAIL )
	{
		return EPDK_FAIL;
	}
    
	__msg("erase spinor\n");
	/* erase spinor */
	if (DISK_Clear())
	{
	    __wrn("erase spinor failed\n");
	    return EPDK_FAIL;
	}
	
	__msg("create burn thread\n");
	/* burn fw into spinor */
	mod_update->mtsk = esKRNL_TCreate(burn_tsk, 0, 0x400, (mod_update->mid << 8) | KRNL_priolevel4);
	if (!mod_update->mtsk)
	{
		__wrn("create burn thread fail\n");
		return EPDK_FAIL;
	}

	return EPDK_OK;
}
#else
/*shiqingli 20190730 add:为大容量flash升级，固件太大，原来的方案会申请较大内存
可能会失败，这个函数兼容了原来8M的固件，按逻辑来说，不管
固件多大，使用这个函数都能升级成功*/
static __s32 update_fw_start(const char *fw_name)
{
	eLIBs_memset(&update_info, 0, sizeof(update_info));
    __msg("get clear firmware\n");
	/* get clear fw */
	if (FW_GetClear_new(fw_name,&update_info) == EPDK_FAIL )
	{
		return EPDK_FAIL;
	}
    
	__msg("erase spinor\n");
	/* erase spinor */
	if (DISK_Clear())
	{
	    __wrn("erase spinor failed\n");
	    return EPDK_FAIL;
	}
	
	__msg("create burn thread\n");
	/* burn fw into spinor */
	mod_update->mtsk = esKRNL_TCreate(burn_tsk_new, 0, 0x400, (mod_update->mid << 8) | KRNL_priolevel4);
	if (!mod_update->mtsk)
	{
		__wrn("create burn thread fail\n");
		return EPDK_FAIL;
	}

	return EPDK_OK;
}
#endif
static __s32 update_fw_start_with_buffer(const __u8 * Image_buffer)
{
	eLIBs_memset(&update_info, 0, sizeof(update_info));

    __msg("get clear firmware\n");
	/* get clear fw */
	if (FW_GetClear_with_buffer(Image_buffer,&update_info) == EPDK_FAIL )
	{
		return EPDK_FAIL;
	}
    
	eLIBs_printf("erase spinor\n");
	/* erase spinor */
	if (DISK_Clear())
	{
	    __wrn("erase spinor failed\n");
	    return EPDK_FAIL;
	}
	
	eLIBs_printf("create burn thread\n");
	/* burn fw into spinor */
	mod_update->mtsk = esKRNL_TCreate(burn_tsk, 0, 0x400, (mod_update->mid << 8) | KRNL_priolevel4);
	if (!mod_update->mtsk)
	{
		__wrn("create burn thread fail\n");
		return EPDK_FAIL;
	}

	return EPDK_OK;
}

/*
****************************************************************************************************
*Name        : update_display_off
*Prototype   : __s32  update_display_off( void )
*Arguments   : void
*Return      : EPDK_OK    succeed
*              EPDK_FAIL  fail
*Description : close the current display output.
*Other       :
****************************************************************************************************
*/
#define DISP_DRV_PATH		"b:\\DISP\\DISPLAY"
static __s32  update_display_off( void )
{
	ES_FILE 			 *p_disp = NULL;
	__disp_output_type_t  output;
	
	/* open display driver */
	p_disp = eLIBs_fopen(DISP_DRV_PATH, "r+");
	if( p_disp == NULL )
	{
	    __err("Error in opening display driver.\n");
	    return EPDK_FAIL;
	}
	
	/* get current display output type */
	output  = (__disp_output_type_t)eLIBs_fioctrl(p_disp, DISP_CMD_GET_OUTPUT_TYPE, 0, 0);
	
	if(output == DISP_OUTPUT_TYPE_LCD)
	{		
	    eLIBs_fioctrl(p_disp, DISP_CMD_LCD_OFF, 0, 0);  
	}
	else if(output == DISP_OUTPUT_TYPE_TV)
	{		
		eLIBs_fioctrl(p_disp, DISP_CMD_TV_OFF, 0, 0);
	}
	else if(output == DISP_OUTPUT_TYPE_VGA)
	{
		//eLIBs_fioctrl(p_disp, DISP_CMD_VGA_OFF, 0, 0);
	}
	else if(output == DISP_OUTPUT_TYPE_HDMI)
	{		
		//eLIBs_fioctrl(p_disp, DISP_CMD_HDMI_OFF, 0, 0);	
	}	
	
	/* close display driver */
	eLIBs_fclose(p_disp);
	p_disp = NULL;
	
	return EPDK_OK;
}


/*
*********************************************************************************************************
* Function   : update_fw_stop
*              
* Description: 
*              
* Arguments  : 
*              
* Return     : 
*              
* Notes      : 
*              
*********************************************************************************************************
*/
static __s32 update_fw_stop(void)
{
	__u32 reset=0, poweroff=0;
	__s32 ret;
    __msg("begin to stop burn thread\n");
	while ( esKRNL_TDelReq( mod_update->mtsk ) != OS_TASK_NOT_EXIST )
		esKRNL_TimeDly(5);
	
	if (update_info.data)
		esMEMS_Pfree(update_info.data,(update_info.len>>1)/UPDATE_BURN_STEP);
	
	ret = esCFG_GetKeyValue("modupdate","reset",&reset,1);
	if(EPDK_FAIL == ret)
	{
		reset = 0;
	}
	ret = esCFG_GetKeyValue("modupdate","poweroff",&poweroff,1);
	if(EPDK_FAIL == ret)
	{
		poweroff = 0;
	}
	if((0 == reset) && (0 == poweroff))//直接拉死，不复位
	{
		while(1)
		{
			eLIBs_printf("wait reset....\n");
			esKRNL_TimeDly(100);
		}
	}
	else if(1 == reset)/*no metter poweroff equals 0 or equals 1*/
	{
		/* reset */
		update_display_off();
		eLIBs_printf("restart system now\n");			
		esKSRV_Reset();
	}
	else if((0 == reset) && (1 == poweroff))
	{
		/* power off */
		update_display_off();
		eLIBs_printf("power off system now\n");			
		esKSRV_PowerOff();
	}
	else
	{
		while(1)
		{
			eLIBs_printf("update fw stop out of logic");
			esKRNL_TimeDly(100);
		}
	}

	return 0;
}

static __s32 get_update_prog(void)
{
	return update_info.burn_prog;
}

/*
*********************************************************************************************************
* Function   : UPDATE_MInit
*              
* Description: 
*              
* Arguments  : 
*              
* Return     : 
*              
* Notes      : 
*              
*********************************************************************************************************
*/
__s32 UPDATE_MInit(void)
{
    __msg("update module init\n");
    return EPDK_OK;
}

/*
*********************************************************************************************************
* Function   : UPDATE_MExit
*              
* Description: 
*              
* Arguments  : 
*              
* Return     : 
*              
* Notes      : 
*              
*********************************************************************************************************
*/
__s32 UPDATE_MExit(void)
{
    __msg("update module exit\n");
    return EPDK_OK;
}

/*
*********************************************************************************************************
* Function   : UPDATE_MOpen
*              
* Description: 
*              
* Arguments  : 
*              
* Return     : 
*              
* Notes      : 
*              
*********************************************************************************************************
*/
__mp* UPDATE_MOpen(__u32 mid, __u32 mode)
{
    __msg("update module mid is %x\n", mid);

    mod_update = esMEMS_Malloc(0, sizeof(__mod_update_t));
    mod_update->mid  = mid;

    return  (__mp *)mod_update;
}

/*
*********************************************************************************************************
* Function   : UPDATE_MClose
*              
* Description: 
*              
* Arguments  : 
*              
* Return     : 
*              
* Notes      : 
*              
*********************************************************************************************************
*/
__s32 UPDATE_MClose(__mp *mp)
{
    esMEMS_Mfree(0, mod_update);

    return EPDK_OK;
}

/*
*********************************************************************************************************
* Function   : UPDATE_MRead
*              
* Description: 
*              
* Arguments  : 
*              
* Return     : 
*              
* Notes      : 
*              
*********************************************************************************************************
*/
__u32 UPDATE_MRead(void* pdata, __u32 size, __u32 n, __mp* mp)
{
    return n;
}

/*
*********************************************************************************************************
* Function   : UPDATE_MWrite
*              
* Description: 
*              
* Arguments  : 
*              
* Return     : 
*              
* Notes      : 
*              
*********************************************************************************************************
*/
__u32 UPDATE_MWrite(const void* pdata, __u32 size, __u32 n, __mp* mp)
{
    return n;
}

/*
*********************************************************************************************************
* Function   : UPDATE_MIoctrl
*              
* Description: 
*              
* Arguments  : 
*              
* Return     : 
*              
* Notes      : 
*              
*********************************************************************************************************
*/
	//#define  COMPANY_IS	"qinqi_company" //秦齐
    #define  COMPANY_IS   "yunsheng_company" //云盛
	//#define  COMPANY_IS	"cuilinhaishi_company" //翠林海视 门铃+车载
	//#define  COMPANY_IS	"hanxinno_company" //汉欣诺
	//#define  COMPANY_IS	"congcheng_company" //崇城
	//#define  COMPANY_IS	"lingzhi_company" //凌志
	//#define  COMPANY_IS	"lianjuxing_company" //联巨兴
	
	static void record_company(void)
	{
		ES_FILE *pfile=NULL;
		char tmp[256];
	
		pfile = eLIBs_fopen("f:\\aw_winner_fix.txt","rb");
		if(pfile)
		{
			eLIBs_fclose(pfile);
			pfile = NULL;
	
			eLIBs_strcpy(tmp,COMPANY_IS);
			pfile = eLIBs_fopen("f:\\aw_winner_company.txt","wb+");
			if(pfile)
			{
				eLIBs_fwrite(tmp,1,sizeof(tmp),pfile);
				eLIBs_fsync(pfile);
				eLIBs_fclose(pfile);
				pfile = NULL;
			}
		}
	}

__s32 UPDATE_MIoctrl(__mp *mp, __u32 cmd, __s32 aux, void *pbuffer)
{
    __s32 ret = EPDK_FAIL;

    switch(cmd)
    {
        case UPDATE_CMD_START:
			//record_company();
			if(0 == aux)
			{
            	ret = update_fw_start((const char *)pbuffer);
			}
			else if(1 == aux)
			{
				ret = update_fw_start_with_buffer((const __u8 *)pbuffer);
			}
			else
			{
				
			}
            break;

		case UPDATE_CMD_STOP:
			ret = update_fw_stop();
			break;
		case UPDATE_CMD_STATUS:
		{
			return update_info.burn_ok;
		}
			
		case UPDATE_CMD_CHECK_PROG:
			ret = get_update_prog();
			break;
			
        default:
            __wrn("this command is not support\n");
            break;
    }

    return ret;
}
	
