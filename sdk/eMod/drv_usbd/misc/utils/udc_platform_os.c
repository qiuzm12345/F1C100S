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
* File Name : 	udc_platform_os.c
*
* Author : 		javen & HoLi
*
* Version : 	1.0
*
* Date :    	2008.11.24
*
* Description : operation partition
*
* History :
*
*
********************************************************************************************************************
*/
#include "usb_base_types.h"
#include "usb_config.h"
#include "udc_platform_os.h"
#include "usb_slave_msc.h"
#ifdef USBD_VIRTUAL_ONE_DISK_LUN
#include "fat_virtual_disk.h"
#endif
unsigned short le16_to_cpu(unsigned short x)
{
	//本cpu默认为le,所以不用换
	//return (((x & 0x00ff) << 8) | ((x & 0xff00) >> 8));
	return x;
}

#define    FS_BACKING_FILE_OFFSET    0x00
//#define    FS_BACKING_FILE_LEN       (0x2000000*16)	//512m
//#define    FS_BACKING_FILE_LEN       (0x2000000)	    //32m
//#define    FS_BACKING_FILE_LEN       (0x2000000 * 30)   //960m
#define    FS_BACKING_FILE_LEN       (0x2100000)
/*
*******************************************************************************
*                     open_backing_file
*
* Description:
*    打开设备
*
* Parameters:
*    curlun    :  设备
*    file_name :  即将打开的设备文件
*
* Return value:
*    0   :  成功
*    !1  :  失败
*
* note:
*    打开的设备文件,并且把信息记录到curlun结构中
*
*******************************************************************************
*/
int open_backing_file(struct lun *curlun,  char *file_name)
{
	__hdle nand_mp = NULL;
	__s32  ret = -1;
	__s64  partsize 	= 0;
	__u32  sector_szie 	= 0;

	//--<1>--打开nand设备文件
	DMSG_INFO("\n");
	DMSG_INFO("------------usbd open partion-----------------\n");
#ifdef USBD_VIRTUAL_ONE_DISK_LUN
	if (eLIBs_strcmp(file_name, USBD_VIRTUAL_DISK_NAME) != 0)
#endif
	{
		nand_mp = USB_FSYS_POPEN(file_name,"r+");
		if(nand_mp == NULL){
			DMSG_PANIC("PANIC : open_backing_file() failed, file_name = %s,mid = %d\n",
					   file_name, (int)nand_mp);
			return -1;
		}

	DMSG_INFO("usbd: open partion \"%s\" seccussful\n", file_name);

	//获得设备信息
	ret = USB_FSYS_PIOCTRL(nand_mp, PART_IOC_USR_GETPARTSIZE, 0, &partsize);
	if(ret != EPDK_OK){
		DMSG_PANIC("PANIC : get %s partsize failed \n", file_name);
		return -1;
	}

	ret = USB_FSYS_PIOCTRL(nand_mp, PART_IOC_USR_GETSCTSIZE, 0, &sector_szie);
	if(ret != EPDK_OK){
		DMSG_PANIC("PANIC : get %s sector_size failed \n", file_name);
		return -1;
	}

	DMSG_INFO("usbd: open device %s succeed, partsize=%x, sector_szie = %x\n", file_name, partsize, sector_szie);
	DMSG_INFO("\n");

	//获得设备文件句柄、设备大小
	curlun->filp 		= (int *)nand_mp;	//只要不等于0
	if(sector_szie == 0){
		curlun->sector_size = 512;
	}else{
		curlun->sector_size	= sector_szie;
	}
	curlun->num_sectors = (u32)partsize;
	curlun->file_length = curlun->num_sectors * curlun->sector_size;
	curlun->registered 	= 1;
	curlun->ro 			= 0;   //默认可读可写
	}
#ifdef USBD_VIRTUAL_ONE_DISK_LUN
	else
	{
		curlun->filp		= NULL;	//只要不等于0
		curlun->sector_size = 512;
		curlun->num_sectors = USBD_VIRTUAL_DISK_SECTOR_NUM;
//		curlun->num_sectors = virtual_disk_total_section_num;
		curlun->file_length = curlun->num_sectors * curlun->sector_size;
		curlun->registered	= 1;
		curlun->ro			= 0;   //默认可读可写
	}
#endif
	eLIBs_strcpy(curlun->name, file_name);
	return 0;
}


/*
*******************************************************************************
*                     close_backing_file
*
* Description:
*    关闭设备
*
* Parameters:
*    curlun    :  设备
*
* Return value:
*    无
*
* note:
*    无
*
*******************************************************************************
*/
int close_backing_file(struct lun *curlun)
{
	int ret = 0;

	if(curlun == NULL){
		DMSG_PANIC("usbd close part failed, because curlun == NULL \n");
		return -1;
	}

#ifdef USBD_VIRTUAL_ONE_DISK_LUN
	if (eLIBs_strcmp(curlun->name, USBD_VIRTUAL_DISK_NAME) == 0)
	{
		curlun->filp        = NULL;
		curlun->num_sectors = 0;
		curlun->sector_size = 0;
		curlun->file_length = 0;
		curlun->registered  = 0;
		curlun->ro          = 1;
	} else 
#endif
	if (curlun->filp) {
		ret = USB_FSYS_PCLOSE((__hdle)(curlun->filp));
		if(ret != EPDK_OK){
			DMSG_PANIC("usbd close part failed\n");
			return -1;
		}

		DMSG_INFO("\n");
		DMSG_INFO("--------usbd close partion successful------\n");
		DMSG_INFO("\n");

		//清除lun的参数
		curlun->filp        = NULL;
		curlun->num_sectors = 0;
		curlun->sector_size = 0;
		curlun->file_length = 0;
		curlun->registered  = 0;
		curlun->ro          = 1;

		return 0;
	}

	DMSG_PANIC("usbd close part failed, because file == NULL \n");

	return -1;
}

/*
*******************************************************************************
*                     USB_OS_READ
*
* Description:
*    设备读
*
* Parameters:
*    buff    :  存放读的结构
*    offset  :  读的起始地址,不是起始扇区
*    count   :  读的长度
*    fp      :  设备文件
*
* Return value:
*    返回读的大小
*
* note:
*    无
*
*******************************************************************************
*/
__u32 USB_OS_READ(void *buff, __u32 offset, __u32 count, void *fp)
{
	s32 read_result = 0;

	if((buff == NULL) || (fp == NULL)){
		return 0;
	}

	DMSG_TEST("nr: (%x, %x)\n", offset, count);

	//这里的接口的单位都为sector
#ifndef  USBD_TEST_MOV_DATA_FROM_DRAM
	read_result = USB_FSYS_PREAD(buff, offset, count, (__hdle)fp);
#else
	if(offset > 512){
		read_result = count;
	}else{
		read_result = USB_FSYS_PREAD(buff, offset, count, (__hdle)fp);
	}
#endif

	DMSG_TEST("nr: end\n");

	return read_result;
}

/*
*******************************************************************************
*                     USB_OS_WRITE
*
* Description:
*    设备写
*
* Parameters:
*    buff    :  存放读的结构
*    offset  :  读的起始地址,不是起始扇区
*    count   :  读的长度
*    fp      :  设备文件
*
* Return value:
*    返回读的大小
*
* note:
*    无
*
*******************************************************************************
*/
__u32 USB_OS_WRITE(void *buf, __u32 offset, __u32 count, void *fp)
{
	s32 write_result = 0;

	if((buf == NULL) || (fp == NULL)){
		return 0;
	}

	DMSG_TEST("nw: (%x, %x)\n", offset, count);

	//这里的接口的单位都为sector
#ifndef  USBD_TEST_MOV_DATA_FROM_DRAM
	write_result = USB_FSYS_PWRITE(buf, offset, count,(__hdle)fp);
#else
	write_result = count;
#endif

	DMSG_TEST("nw: end\n");

	return write_result;
}

#ifdef USBD_VIRTUAL_ONE_DISK_LUN
__u32 USB_OS_VIRTUAL_READ(void *buff, __u32 offset, __u32 count, void *fp)
{
	s32 read_result = 0;
	if(buff == NULL){
		return 0;
	}
	read_result = fat_virtual_disk_read((void *)buff, offset, count);
	return read_result;
}
__u32 USB_OS_VIRTUAL_WRITE(void *buf, __u32 offset, __u32 count, void *fp)
{
	if(buf == NULL){
		return 0;
	}


	return count;
}
#endif
//-------------------------------------
//  线程管理
//-------------------------------------


/* 创建线程 */
__u8 UsbCreateThread(void * Thd, void * p_arg, __u32 stksz, __u16 plvl)
{
	return USB_OS_THREAD_CREATE((__pTHD_t)Thd, p_arg, stksz, plvl);
}

/*

说明: 在某些应用里, 线程没有sleep, 而其他模块回去wake up线程, 这会造成OSCnt一直累加,
	  线程需要尝试很OSCnt次sleep，才会真正的睡眠状态。这样不能够真实的反映出程序的
	  执行情况，因此这里需要根据OSCnt的值，来判断线程是否真的需要睡眠。

*/
__s32 UsbThreadWakeUp(USB_OS_KERNEL_EVENT *ThreadSemi)
{
	OS_SEM_DATA sem_data;
	__u8 ret = 0;

	USB_OS_MEMSET(&sem_data, 0, sizeof(OS_SEM_DATA));

	//--<1>--获得信号量的计数
	ret = USB_OS_SemQuery(ThreadSemi, &sem_data);
	if(ret != USB_OS_NO_ERR){
		DMSG_PANIC("ERR: UsbThreadWakeUp: ret = %d\n", ret);
		return -1;
	}

	DMSG_DEDUG("UsbThreadWakeUp: OSCnt = %d\n", sem_data.OSCnt);

	//--<2>--OSCnt == 0，才能加1
	if(sem_data.OSCnt == 0){
		USB_OS_SemPost(ThreadSemi);
	}else{
		DMSG_WRN("Wrn: thread is not sleep, need not wake up. OSCnt = %d\n", sem_data.OSCnt);
	}

	return 0;
}


__s32 UsbThreadSleep(USB_OS_KERNEL_EVENT *ThreadSemi)
{
	__u8 err = 0;
	__u8 ret = 0;
	OS_SEM_DATA sem_data;

	USB_OS_MEMSET(&sem_data, 0, sizeof(OS_SEM_DATA));

	//--<1>--获得信号量的计数
	ret = USB_OS_SemQuery(ThreadSemi, &sem_data);
	if(ret != USB_OS_NO_ERR){
		DMSG_PANIC("ERR: UsbThreadWakeUp: ret = %d\n", ret);
		return -1;
	}

	DMSG_DEDUG("UsbThreadSleep: OSCnt = %d\n", sem_data.OSCnt);

	USB_OS_SemPend(ThreadSemi, 0, &err);
	if(err != USB_OS_NO_ERR){
		DMSG_PANIC("ERR: USB_OS_SemPend failed\n");
		return -1;
	}

	return 0;
}

void KillThreadSelf(void)
{
	USB_OS_THREAD_DELETE(OS_PRIO_SELF);
}

/* 请求杀死线程 */
void TryToKillThreadSelf(char *ThrdName)
{
	if(USB_OS_esKRNL_TaskDelReq(OS_PRIO_SELF) == OS_TASK_DEL_REQ){
		DMSG_INFO("[Thread]: \"%s\"thread kill itself\n", ThrdName);
		USB_OS_THREAD_DELETE(OS_PRIO_SELF);
	}
}

/* 杀死线程 */
void UsbKillThread(__u8 ThreadId, USB_OS_KERNEL_EVENT *ThreadSemi)
{
	/* kill thread */
	while(USB_OS_esKRNL_TaskDelReq(ThreadId) != OS_TASK_NOT_EXIST){
		if(ThreadSemi){
			UsbThreadWakeUp(ThreadSemi);
		}

		esKRNL_TimeDly(3);
	}
}



