/*
*************************************************************************************
*                         			      Linux
*					                 USB Host Driver
*
*				        (c) Copyright 2006-2011, All winners Co,Ld.
*							       All Rights Reserved
*
* File Name 	: usbd_misc.c
*
* Author 		: javen
*
* Description 	:
*
* History 		:
*      <author>    		<time>       	<version >    		<desc>
*       javen     	  2011-11-7            1.0          create this file
*
*************************************************************************************
*/

#include "epdk.h"

#include "usb_base_types.h"
#include "usb_config.h"
#include "usb_list.h"

/*
*******************************************************************************
*                     usbd_dump_mem
*
* Description:
*    dump memory data
*
* Parameters:
*    startaddr  :   address of data in memory to dump
*    size       :   Byte size to dump
*    showaddr   :   memory address to display
*    show_bytes :   how many byte to display once a time
*
* Return value:
*    void
*
* note:
*    void
*
*******************************************************************************
*/
#if 0
void usbd_dump_mem(void *startaddr, int size, unsigned int showaddr, int show_bytes)
{
	int i = 0, count = 0, count_per_line = 0;
	void *addr = startaddr;


	if (show_bytes != 1 && show_bytes != 2 && show_bytes != 4) {
		DMSG_PANIC("dump_mem: not support mode\n");
		return;
	}

	if (((unsigned int)startaddr & (show_bytes -1)) ||((unsigned int)size & (show_bytes -1))) {
		DMSG_PANIC("dump_mem: startaddr must be align by %d bytes!\n", show_bytes);
		return;
	}


	count = size / show_bytes;
	count_per_line = 16 / show_bytes;	// 16 bytes per line

	DMSG_INFO("startaddr %p, size %d, count %d, count_per_line %d\n",
		startaddr, size, count, count_per_line);

	i = 0;
	while(i < count) {
		if (!(i % count_per_line)) {
			if(i !=0 ){
				DMSG_INFO("\n");
			}

			DMSG_INFO("%x: ", showaddr + (i / count_per_line) * 16);
		}

		switch (show_bytes) {
			case 1:
				DMSG_INFO("%02x ", *((unsigned char *)addr + i));
			break;

			case 2:
				DMSG_INFO("%04x ", *((unsigned short *)addr + i));
			break;

			case 4:
				DMSG_INFO("%x ", *((unsigned int *)addr + i));
			break;

			default:
				DMSG_INFO("dump_mem: not support mode\n");
				return;
		}

		i++;
	}

	DMSG_INFO("\n\n");

	return;
}
#else
void usbd_dump_mem(void *startaddr, int size, unsigned int showaddr, int show_bytes)
{
	DMSG_INFO("%02x, %02x\n", ((u8 *)startaddr)[0], ((u8 *)startaddr)[size-1]);
}
#endif

