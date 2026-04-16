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
**********************************************************************************************************************
*									               USB Device Driver
*
* File        :  usbd_sys_regs.h
* Version     :  V1.0
* By          :  javen
* Data        :  2008-08-25
* description :  usb register define
* histoy      :  none
**********************************************************************************************************************
*/
#ifndef	_USBD_SYS_REGS_H_
#define	_USBD_SYS_REGS_H_

/*---------------------------------------------------------*/

#define   USB_DMA   0x4
#define   MEM_DMA   0x1   //SDRAM

#define   USB_Width   0x2    //0-8bit; 1-16bit; 2-32bit
#define   MEM_Width   0x2
#define   USB_Burst   0x1    //0-Single; 1-Burst 4
#define   MEM_Burst   0x1

#define   USB_DMA_CONFIG   ((USB_Width<<8)|(USB_Burst<<7)|0x10|USB_DMA)
#define   MEM_DMA_CONFIG   ((MEM_Width<<8)|(MEM_Burst<<7)|0x00|MEM_DMA)

#define   MEM2USB_CONFIG   (0x80000000|(USB_DMA_CONFIG<<16)|MEM_DMA_CONFIG)
#define   USB2MEM_CONFIG   (0x80000000|(MEM_DMA_CONFIG<<16)|USB_DMA_CONFIG)

#define   USBD_DDMA_BUSY_STATUS      (1 << 30)


#endif   //_USBD_SYS_REGS_H_

