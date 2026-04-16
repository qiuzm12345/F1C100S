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
* File Name : 	ep_auto_config.c
*
* Author : 		javen & HoLi
*
* Version : 	1.0
*
* Date :    	2008.11.24
*
* Description : dispose ep config
*
* History :
*
*
********************************************************************************************************************
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "usb_config.h"
#include "usb_base_types.h"
#include "usb_list.h"
#include "usb_ch9.h"
#include "usb_slave_interface.h"


static  u32  epnum;

#define             LONG_MAX     0x7FFFFFFF          /*0x7FFFFFFF*/
#define             LONG_MIN     -0x80000000    /*-0x80000000*/

static int _isdigit(char ch)
{
	return ((ch >= 0x30) && (ch <= 0x39)) ? 1 : 0;
}

/* string to long */
int my_strtol(const char *nptr, char **endptr, int base)
{

   const char *p = nptr;
   long ret;
   char ch;
   unsigned long Overflow;  //溢出
   int sign = 0, flag;


   if(base != 10){
	   DMSG_PANIC("PANIC: my_strtol: only support decimalist\n");
	   return 0;
   }

   /*跳过前面多余的空格，并判断正负符号。*/
   do{
	  ch = *p++;
   } while (ch == ' ');

   if (ch == '-'){
	  sign = 1;
	  ch = *p++;
   }

   Overflow = sign ? (unsigned long)(-LONG_MIN) : LONG_MAX;

   for (ret = 0, flag = 0;; ch = *p++)
   {
	  /*把当前字符转换为相应运算中需要的值。*/
	   if (_isdigit(ch)){
		   ch -= '0';
		   ret *= base;
		   ret += ch;
	   }else
		   break;

	   /*如果产生溢出，则置标志位，以后不再做计算。*/
	   if (ret > Overflow){
		   flag = -1;
	   }
   }

   /* 如果溢出，则返回相应的Overflow的峰值。没有溢出，如是符号位为负，则转换为负数。*/
   if (flag < 0){
	  ret = sign ? LONG_MIN : LONG_MAX;
   }else if (sign){
	  ret = -ret;
   }

   /*如字符串不为空，则*endptr等于指向nptr结束符的指针值；否则*endptr等于nptr的首地址。*/
   if (endptr != NULL){
	  *endptr = (char *)(flag ? (p - 1) : nptr);
   }

   return ret;

}

/*
 * This should work with endpoints from controller drivers sharing the
 * same endpoint naming convention.  By example:
 *
 *	- ep1, ep2, ... address is fixed, not direction or type
 *	- ep1in, ep2out, ... address and direction are fixed, not type
 *	- ep1-bulk, ep2-bulk, ... address and type are fixed, not direction
 *	- ep1in-bulk, ep2out-iso, ... all three are fixed
 *	- ep-* ... no functionality restrictions
 *
 * Type suffixes are "-bulk", "-iso", or "-int".  Numbers are decimal.
 * Less common restrictions are implied by gadget_is_*().
 *
 * NOTE:  each endpoint is unidirectional, as specified by its USB
 * descriptor; and isn't specific to a configuration or altsetting.
 */
/*
**********************************************************
* 将物理ep的ep->name(该name一般包含了一些type,direct信息)
* 与descriptor中的type,direct比较。如果匹配则将
* 物理ep的ep addr告诉descripter，让host知道
**********************************************************
*/

static int ep_matches (	struct usb_gadget *gadget,
						struct usb_ep *ep,
						struct usb_endpoint_descriptor *desc)
{
	u8		type;
	const char	*tmp;
	u16		max;

	/* endpoint already claimed? */
	if (0 != ep->driver_data)
		return 0;

	/* only support ep0 for portable CONTROL traffic */
	type = desc->bmAttributes & USB_ENDPOINT_XFERTYPE_MASK;
	if (USB_ENDPOINT_XFER_CONTROL == type)
		return 0;

	/* some other naming convention */
	if ('e' != ep->name[0])
		return 0;

	/* type-restriction:  "-iso", "-bulk", or "-int".
	 * direction-restriction:  "in", "out".
	 */

	//表示地址确定
	if ('-' != ep->name[2]) {
		//如果有'-'，则表示类型确定
		tmp = strrchr ((char *)ep->name, '-');
		if (tmp) {
			switch (type) {
				case USB_ENDPOINT_XFER_INT:
				/* bulk endpoints handle interrupt transfers,
				 * except the toggle-quirky iso-synch kind
				 */
					if ('s' == tmp[2])	// == "-iso"
						return 0;

					break;
				case USB_ENDPOINT_XFER_BULK:
					if ('b' != tmp[1])	// != "-bulk"
						return 0;
					break;
				case USB_ENDPOINT_XFER_ISOC:
					if ('s' != tmp[2])	// != "-iso"
						return 0;
					break;
			}
		} else {
			tmp =(char *)( ep->name) + strlen ((char *)(ep->name));
		}

		/* direction-restriction:  "..in-..", "out-.." */
		tmp--;
		if (!_isdigit (*tmp)) {
			if (desc->bEndpointAddress & USB_DIR_IN) {
				if ('n' != *tmp)
					return 0;
			} else {
				if ('t' != *tmp)
					return 0;
			}
		}
	}

	/* endpoint maxpacket size is an input parameter, except for bulk
	 * where it's an output parameter representing the full speed limit.
	 * the usb spec fixes high speed bulk maxpacket at 512 bytes.
	 */
	max = 0x7ff &  (desc->wMaxPacketSize);
	switch (type) {
		case USB_ENDPOINT_XFER_INT:
		/* INT:  limit 64 bytes full speed, 1024 high speed */
			if (!gadget->is_dualspeed && max > 64)
				return 0;
		/* FALLTHROUGH */
			break;

		case USB_ENDPOINT_XFER_ISOC:
		/* ISO:  limit 1023 bytes full speed, 1024 high speed */
			if (ep->maxpacket < max)
				return 0;
			if (!gadget->is_dualspeed && max > 1023)
				return 0;
			break;
	}

	/* report address */
	if (_isdigit (ep->name [2])) {
		u8	num = my_strtol(&ep->name [2], NULL, 10);

		desc->bEndpointAddress |= num;
	} else {
		if (++epnum > 15)
			return 0;
		desc->bEndpointAddress |= epnum;
	}

	return 1;
}

/*
将功能驱动的ep描述符与控制器驱动的实际ep配对
其实就是根据func驱动的desc中的类型和方向，
与物理gadget驱动的ep addr映射。
*/
struct usb_ep *  usb_ep_autoconfig (struct usb_gadget *gadget, struct usb_endpoint_descriptor *desc)
{
	struct usb_ep	 *ep = NULL;
	struct list_head * list = NULL;

	//match all ep
	list = gadget->ep_list;
	while(list && list->data){
		ep = (struct usb_ep *)(list->data);
		if (ep_matches (gadget, ep, desc)){
			return ep;
		}
		list = list->next;
	};
	return NULL;
}

/*
将ep的所有config清除
*/
void  usb_ep_autoconfig_reset (struct usb_gadget *gadget)
{
	struct usb_ep	*ep= NULL;
	struct list_head * list = NULL;

	list = gadget->ep_list;
	while(list && list->data){
		ep = (struct usb_ep *)(list->data);
		ep->driver_data = NULL;
		list = list->next;
		if(list == gadget->ep_list){
			break;
		}
	};

	epnum = 0;
}
