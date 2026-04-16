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
* File Name 	:  usb_config.h
*
* Author		:  javen & HoLi
*
* Version 		:  1.0
*
* Date 			:  2008.03.xx
*
* Description 	:
*
* History :
*
*
********************************************************************************************************************
*/
#ifndef	_USB_SD_CONFIG_H_
#define	_USB_SD_CONFIG_H_

#include "epdk.h"

/*---------usb传输模式选择--------------------------------*/
#define  USB_MOV_DATA_BY_DMA        	//使用dma传输
#define  USB_DMA_CACHE              	//使用cache

#define  USBD_FIFO_NUM     			1	//使用双fifo

#define  USB_DOUBLE_MSC_BUFFER      	//使用软件双buffer
#define  USBD_BUFFERR_MANAGER       	//使用buffer管理
#define  USBD_PARTITION_MANAGER       	//使用buffer管理
#define  USBD_HS_TO_FS                  //高速跳全速
#define  USBD_UPDATE_MODE               //刷机模式

#define	 MSC_MAIN_THREAD_PID_PRIO_LEVEL	(0x00 | 0x1)	//线程的优先级
#define	 MSC_PART_THREAD_PID_PRIO_LEVEL	(0x00 | 0x3)	//线程的优先级

#define	 CONFIG_USB_GADGET_DUALSPEED   		//高速模式

//#define  USBD_TEST_MOV_DATA_FROM_DRAM   	//测试模式，只读写dram数据
//#define  USBD_TEST_EMPTY_LUN      		//usbd内部调试
//#define  USBD_TEST_ONE_LUN				//只汇报一个lun

//------------------------------------------------------------

#define DMSG_PRINT      __msg
#define DMSG_ERR        __wrn

#if  1
#define DMSG_UAC_DEBUG      DMSG_PRINT
#else
#define DMSG_UAC_DEBUG(...)
#endif

#if  0
#define DMSG_UDC_DEBUG      DMSG_PRINT
#else
#define DMSG_UDC_DEBUG(...)
#endif

#if  0
#define DMSG_TEST           DMSG_PRINT
#else
#define DMSG_TEST(...)
#endif

#if  0
#define DMSG_DEDUG          DMSG_PRINT
#else
#define DMSG_DEDUG(...)
#endif

#if  1
#define DMSG_WRN            DMSG_PRINT
#else
#define DMSG_WRN(...)
#endif

#if  1
#define DMSG_INFO           DMSG_PRINT
#else
#define DMSG_INFO(...)
#endif

#if	1
#define DMSG_PANIC          DMSG_ERR
#else
#define DMSG_PANIC(...)
#endif

#endif  //_USB_SD_CONFIG_H_








