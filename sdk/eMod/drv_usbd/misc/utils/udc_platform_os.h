/*
**************************************************************************************************
*                                                                                                *
* MMMMMMMM  MMMMMMM    MMMMMMM  MMMMMMMM    MMMMMMMM       MM      MM    MMMMMMMMMMMMM           *
*    MMM      MMM        MMM      MMM          MM      MM        . MM        MMM        MM       *
*    MMM      MMM        MMM      MMM          MM      MM          MM        MMM        MM.      *
*    MMM      MMM        MMM      MMM          MM    . MM          MM        MMM        MMMM     *
*    MMM      MMM        MMM      MMM          MM      MMMM                  MMM        MM       *
*    MMMMMMMMMMMM        MMM      MMM          MM          MMMM              MMMMMMMMMMM         *
*    MMM      MMM        MMM      MMM          MM              MMMM          MMM          .      *
*    MMM      MMM        MMM      MMM          MM                . MM        MMM          MM     *
*    MMM      MMM        MMM      MMM          .     MM            MMMM      MMM          MMMM   *
*    MMM      MMM        MM        MM                MM            MM.       MMM          MM     *
*    MMM      MMM  .     MM        MM.               MMMM          MM        MMM          MM     *
* MMMMMMMM  MMMMMMM  MM.                MMMMM         MM      MMMM        MMMMMMMMMMMMM.         *
*                                                                                                *
**************************************************************************************************
*/

/*
*******************************************************************************
*                                            Aone project ---- usb peripheral module
*
* File Name : 	udc_platform_os.h
*
* Author : 		javen & HoLi
*
* Version : 	1.0
*
* Date :    	2008.11.24
*
* Description : os function define
*
* History :
*
*
********************************************************************************************************************
*/
#ifndef	__UDC_PLATFORM_OS_H__
#define	__UDC_PLATFORM_OS_H__


#include  "usb_base_types.h"
#include  "usb_config.h"


#define	USB_OS_LONG_LONG		int

/* 字符串操作 */
#define  USB_OS_STRLEN(str)	                            eLIBs_strlen(str)
#define  USB_OS_STRCPY(pdest, psrc)                     eLIBs_strcpy(pdest, psrc)
#define  USB_OS_STRNCPY(pdest, psrc, len_max)           eLIBs_strncpy(pdest, psrc, len_max)
#define  USB_OS_STRCAT(pdest, pstr_cat)                 eLIBs_strcat(pdest, pstr_cat)
#define  USB_OS_STRNCAT(pdest, pstr_cat, len_max)       eLIBs_strncat(pdest, pstr_cat, len_max)
#define  USB_OS_STRCMP(p1_str, p2_str)	                eLIBs_strcmp(p1_str, p2_str)
#define  USB_OS_STRNCMP(p1_str, p2_str, len_max)        eLIBs_strncmp(p1_str, p2_str, len_max)
#define  USB_OS_STRCHR(pstr, srch_char)                 eLIBs_strchr(pstr, srch_char)
#define  USB_OS_STRNCHR(pstr, len_max, srch_char)	    eLIBs_strnchr(pstr, len_max, srch_char)
#define  USB_OS_STRCHRLAST(pstr, srch_char)	            eLIBs_strchrlast(pstr, srch_char)
#define  USB_OS_STRSTR(pstr, srch_str)	                eLIBs_strstr(pstr, srch_str)

#define  USB_OS_eLIBs_int2str_dec(input, str)			eLIBs_int2str_dec(input, str)
#define  USB_OS_eLIBs_int2str_hex(input, str, hex_flag)	eLIBs_int2str_hex(input, str, hex_flag)
#define  USB_OS_eLIBs_uint2str_dec(input, str)			eLIBs_uint2str_dec(input, str)
#define  USB_OS_eLIBs_ramdom(max)						eLIBs_ramdom(max)

#define  USB_OS_ENTER_CRITICAL(sr)		                ENTER_CRITICAL(sr)
#define  USB_OS_CPU_SR_Restore(sr)		                EXIT_CRITICAL(sr)

//==mem===================
//普通分配
#define  USB_OS_MALLOC(size)                            (esMEMS_Malloc(0 , size))
#define  USB_OS_FREE(addr )                             (esMEMS_Mfree(0 ,(void *)addr ))

//物理连续,npage为多少个1k page
#define  USB_OS_PAGE_MALLOC(npage)                      (esMEMS_Palloc(npage,1))
#define  USB_OS_PAGE_FREE(addr , npage)                 (esMEMS_Pfree((void *)addr , (__u32)npage))

#define  USB_OS_MEMSET(addr , value , size)       		eLIBs_memset(addr , value , size)
#define  USB_OS_MEMCPY(dest , source , count)     		eLIBs_memcpy(dest , source ,count)

#define  USB_OS_SEMI_DEL_NO_PEND     					OS_DEL_NO_PEND
#define  USB_OS_SEMI_DEL_ALWAYS      					OS_DEL_ALWAYS
#define	 USB_OS_KERNEL_EVENT						    __krnl_event_t
#define	 USB_OS_KERNEL_SOFT_TIMER					    __krnl_stmr_t

#define  USB_OS_SemCreate(x)         					esKRNL_SemCreate(x)
#define  USB_OS_SemDel(x,opt,err)    					esKRNL_SemDel(x,opt,err)
#define  USB_OS_SemPend(x,y,z)       					esKRNL_SemPend(x,y,z)
#define  USB_OS_SemPost(x)           					esKRNL_SemPost(x)
#define  USB_OS_SemQuery      		  					esKRNL_SemQuery

//进程管理
#define  USB_OS_THREAD_CREATE(thread_proc , proc_para , stack_size , id_priolevel)	 esKRNL_TCreate(thread_proc , proc_para , stack_size , id_priolevel)
#define  USB_OS_THREAD_DELETE(p)         				esKRNL_TDel(p)

#define  USB_OS_esKRNL_TaskDelReq(p)     				esKRNL_TaskDelReq(p)
#define  USB_OS_esEXEC_PDel(p)           				esEXEC_PDel(p)
#define  USB_OS_esKRNL_TimeDly(time)     				esKRNL_TimeDly(time)

//===================
//irq,   return 全为u32
#define  USB_OS_ISR_INSTALL(irq_nr_u8 ,p_isr , p_arg)	esINT_InsISR(irq_nr_u8, p_isr, p_arg)
#define  USB_OS_ISR_UNINSTALL(irq_nr_u8 ,p_isr )      	esINT_UniISR(irq_nr_u8, p_isr)
#define  USB_OS_ISR_ENABLE_INT(irq_nr_u8)           	esINT_EnableINT(irq_nr_u8)
#define  USB_OS_ISR_DISABLE_INT(irq_nr_u8)           	esINT_DisableINT(irq_nr_u8)

//cache
#define  USB_OS_CLEAN_DCACHE(addr, len)     			eLIBs_CleanDCacheRegion(addr, len)
#define  USB_OS_FLUSH_DCACHE(addr, len)     			eLIBs_FlushDCacheRegion(addr, len)

//dma
#define  USB_OS_DMA_Request(user, type)                 esDMA_Request(user, type)
#define  USB_OS_DMA_Release(dma)                        esDMA_Release(dma)
#define  USB_OS_DMA_Setting(dma, pArg)                  esDMA_Setting(dma, pArg)
#define  USB_OS_DMA_Start(dma, saddr, daddr, len)       esDMA_Start(dma, saddr, daddr, len)
#define  USB_OS_DMA_Stop(dma)                           esDMA_Stop(dma)
#define  USB_OS_DMA_Restart(dma)                        esDMA_Restart(dma)
#define  USB_OS_DMA_QueryStat(dma)                      esDMA_QueryStat(dma)
#define  USB_OS_DMA_QuerySrc(dma)                       esDMA_QuerySrc(dma)
#define  USB_OS_DMA_QueryDst(dma)                       esDMA_QueryDst(dma)
#define  USB_OS_DMA_EnableINT(dma, type)                esDMA_EnableINT(dma, type)
#define  USB_OS_DMA_DisableINT(dma, type)               esDMA_DisableINT(dma, type)
#define  USB_OS_DMA_QueryRestCount(dma)                 esDMA_QueryRestCount(dma)
#define  USB_OS_DMA_ChangeMode(dma, mode)               esDMA_ChangeMode(dma, mode)
#define  USB_OS_DMA_RegDmaHdler(dma, type, hdler, arg)  esDMA_RegDmaHdler(dma, type, hdler, arg)
#define  USB_OS_DMA_UnregDmaHdler(dma, type, hdler)     esDMA_UnregDmaHdler(dma, type, hdler)
#define  USB_OS_DMA_Information(void)                   esDMA_Information(void)

#define  USB_OS_VA2PA(addr)                        	    esMEMS_VA2PA(addr)

//file system
#define  USB_FSYS_FOPEN(filename, pMode)                esFSYS_fopen(filename, pMode)
#define  USB_FSYS_FCLOSE(hFile)                         esFSYS_fclose(hFile)
#define  USB_FSYS_FREAD(pdata, size, n, hFile)          esFSYS_fread(pdata, size, n, hFile)
#define  USB_FSYS_FWRITE(pdata, size, n, hFile)         esFSYS_fwrite(pdata, size, n, hFile)

//分区操作
#define  USB_STRORAGE_DEVICE_INFO                       __dev_blkinfo_t
#define  USB_FSYS_POPEN(partname, pMode)                esFSYS_popen(partname, pMode)
#define  USB_FSYS_PCLOSE(hPart)                         esFSYS_pclose(hPart)
#define  USB_FSYS_PREAD(pdata, size, n, pPart)          esFSYS_pread(pdata, size, n, pPart)
#define  USB_FSYS_PWRITE(pdata, size, n, pPart)         esFSYS_pwrite(pdata, size, n, pPart)
#define  USB_FSYS_PIOCTRL(pPart, cmd, aux, pbuffer)     esFSYS_pioctrl(pPart, cmd, aux, pbuffer)

//时钟管理
#define  USB_esCLK_Open(mclkno)        				    esCLK_OpenMclk(mclkno)
#define  USB_esCLK_Close(hMclk)                         esCLK_CloseMclk(hMclk)
#define  USB_esCLK_OnOff(hMclk, onoff)                  esCLK_MclkOnOff(hMclk, onoff)


//注册一个设备
#define  USB_OS_DEV_DEVOPS								    __dev_devop_t
#define  USB_OS_DEV_REG(node_class, name, dev_ops, p_arg)	esDEV_DevReg(node_class, name, dev_ops, p_arg)
#define  USB_OS_DEV_UNREG(dev_handle)				   		esDEV_DevUnreg(dev_handle)

#define  USB_OS_EPDK_SUCCESS            0	//EPDK_SUCCESS
#define  USB_OS_NO_ERR		            OS_NO_ERR


/*
***********************************************
* 读取内存的内容
*
***********************************************
*/
static  int  USB_INLINE usb_atomic_read32(int * addr)
{
	int sr = 0 ;
	int ret = 0;

	USB_OS_ENTER_CRITICAL(sr);
	ret = *addr;
	USB_OS_CPU_SR_Restore(sr);
	return ret;
}

/*
***********************************************
* 将值写入内存
*
***********************************************
*/
static  void  USB_INLINE usb_atomic_write32(int * addr ,int value)
{
	int sr = 0 ;

	USB_OS_ENTER_CRITICAL(sr);
	*addr = value;
	USB_OS_CPU_SR_Restore(sr);
}

/*
***********************************************
* 将操作数的某位置1
*
***********************************************
*/
static  void  USB_INLINE usb_atomic_set_bit(int bit_nr, volatile u32 * addr)
{
	int sr = 0 ;
	int	mask;

	mask = 1 << (bit_nr & 0x1f);
	USB_OS_ENTER_CRITICAL(sr);
	(*addr) |= mask;
	USB_OS_CPU_SR_Restore(sr);
}

/*
***********************************************
* 将操作数的某位清零
*
***********************************************
*/
static  void  USB_INLINE usb_atomic_clear_bit(int bit_nr, volatile u32 * addr)
{
	int sr = 0 ;
	int	mask;

	mask = 1 << (bit_nr & 0x1f);
	USB_OS_ENTER_CRITICAL(sr);
	*addr &= ~mask;
	USB_OS_CPU_SR_Restore(sr);
}

/*
***********************************************
* 将操作数的某位清零
*
***********************************************
*/
static int  USB_INLINE  usb_atomic_test_and_clear_bit(int bit_nr, volatile u32 * addr)
{
	int	mask, retval;
	int sr = 0 ;

	mask = 1 << (bit_nr & 0x1f);
	USB_OS_ENTER_CRITICAL(sr);
	retval = ((mask & *addr) != 0);
	*addr &= ~mask;
	USB_OS_CPU_SR_Restore(sr);

	return retval;
}

unsigned short le16_to_cpu(unsigned short x);
#define cpu_to_le16(x) le16_to_cpu((x))

#define USB_MIN(x,y) 	((x) < (y) ? (x) : (y))
#define USB_MAX(x,y)	((x > (y)) ? (x) : (y))


//------------------------------------------------------
//   线程管理
//------------------------------------------------------
__u8  UsbCreateThread(void * Thd, void * p_arg, __u32 stksz, __u16 plvl);
__s32 UsbThreadWakeUp(USB_OS_KERNEL_EVENT *ThreadSemi);
__s32 UsbThreadSleep(USB_OS_KERNEL_EVENT *ThreadSemi);
void KillThreadSelf(void);
void TryToKillThreadSelf(char *ThrdName);
void UsbKillThread(__u8 ThreadId, USB_OS_KERNEL_EVENT *ThreadSemi);

//------------------------------------------------------
//  互斥锁
//------------------------------------------------------
static USB_INLINE void UsbLock(USB_OS_KERNEL_EVENT *Lock)
{
	__u8 err = 0;

	if(Lock == NULL){
		DMSG_PANIC("ERR: input error\n");
		return ;
	}

	USB_OS_SemPend(Lock, 0, &err);
	if(err != USB_OS_NO_ERR){
		DMSG_PANIC("ERR: USB_OS_SEMI_PEND failed\n");
		return ;
	}

	return ;
}

static USB_INLINE void UsbUnLock(USB_OS_KERNEL_EVENT *Lock)
{
	if(Lock){
		USB_OS_SemPost(Lock);
	}else{
		DMSG_PANIC("ERR: semi is NULL\n");
	}
}

#endif	//end __UDC_PLATFORM_OS_H__
