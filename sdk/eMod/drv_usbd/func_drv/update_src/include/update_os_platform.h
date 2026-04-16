/*===============================================================================================*
*
*                                            Aone project ---- update subsystem
*
*                             Copyright(C), 2006-2009, SoftWinners Microelectronic Co., Ltd.
*											       All Rights Reserved
*
* File Name : 	update_os_platform.h
*				为了赶进度，临时拼凑的一个restore，虽然都是按照通信协议做的，但是没有按照架构做
* Author 	:  
*				holigun(glhuang)
* Version 	: 
*				v1.0
* Date 		: 
*				2009.02.25
* Desc		: 
*				
* History 	:
* [Author]		[version]		[time]             [description]
*
* holi			1.0				2009.02.25         create this file
*	
*================================================================================================
*/

#ifndef	_UPDATE_OS_PLATFORM_H_
#define	_UPDATE_OS_PLATFORM_H_

#include 	"epdk.h"

void 	no_os_memcpy(void* desti_buffer, const void* source_buffer,  u32 buffer_size);
void 	no_os_memset(void* Buf, unsigned char Value, u32  Length);
s32		no_os_memcmp(const void * cs,const void * ct,u32 count);


//void   *UPDATE_OS_MALLOC(u32 size);
//void 	UPDATE_OS_FREE(void * addr );



#define		UPDATE_OS_EPDK_SUCCESS		0	//EPDK_SUCCESS



#define		UPDATE_OS_MEMSET(addr , value , size)		no_os_memset(addr , value , size)
#define 	UPDATE_OS_MEMCPY(dest , source , count)		no_os_memcpy(dest , source ,count)	
#define 	UPDATE_OS_MEM_CMP(dest , source , count)	no_os_memcmp(dest , source ,count)

#define	    UPDATE_OS_MALLOC(size)     (esMEMS_Malloc(0 , size))
#define	    UPDATE_OS_FREE(addr )      (esMEMS_Mfree(0 ,(void *)addr ))

//物理连续,npage为多少个1k page
#define	  	UPDATE_OS_PAGE_MALLOC(npage)         (esMEMS_Palloc(npage,1))
#define	  	UPDATE_OS_PAGE_FREE(addr , npage)    (esMEMS_Pfree((void *)addr , (__u32)npage))


#define  	UPDATE_OS_SEMI_DEL_NO_PEND 		0
#define  	UPDATE_OS_SEMI_DEL_ALWAYS		1


#define		UPDATE_OS_KERNEL_EVENT						__krnl_event_t

//semi
#define		UPDATE_OS_SEMI_CREATE(x)						esKRNL_SemCreate(x)
#define		UPDATE_OS_SEMI_DELETE(x,err)					esKRNL_SemDel(x,UPDATE_OS_SEMI_DEL_ALWAYS,err)
#define		UPDATE_OS_SEMI_PEND(x,timeout,perr_u8)			esKRNL_SemPend(x,timeout,perr_u8)	
#define		UPDATE_OS_SEMI_POST(x)							esKRNL_SemPost(x)		//

//complete
#define		UPDATE_OS_COMPLETE_CREATE(cnt)						esKRNL_SemCreate(cnt)	// return == NULL ，失败
#define		UPDATE_OS_COMPLETE_DELETE(pevnet,err)			esKRNL_SemDel(pevnet,UPDATE_OS_SEMI_DEL_ALWAYS,err)
#define		UPDATE_OS_COMPLETE_PEND(pevent,timeout,perror)	esKRNL_SemPend(pevent,timeout,perror)	//
#define		UPDATE_OS_COMPLETE_POST(pevnet)					esKRNL_SemPost(pevnet)		//


//进程管理
#define	  	UPDATE_OS_THREAD_CREATE(thread_proc , proc_para , stack_size , id_priolevel)	 esKRNL_TCreate(thread_proc , proc_para , stack_size , id_priolevel)
#define	  	UPDATE_OS_THREAD_DELETE(p)         esKRNL_TDel(p)

#define	  	UPDATE_OS_esKRNL_TaskDelReq(p)     esKRNL_TaskDelReq(p)
#define	  	UPDATE_OS_esEXEC_PDel(p)           esEXEC_PDel(p)
#define	  	UPDATE_OS_esKRNL_TimeDly(time)     esKRNL_TimeDly(time)
#endif      //_UPDATE_OS_PLATFORM_H_
