/*
********************************************************************************
*                                USB UVC Driver
*
*                (c) Copyright 2010-2015, All winners Co,Ld.
*                        All Right Reserved
*
* FileName		:  assessibility.c
*
* Author		:  Kingvan.Tong
*
* Date			:  2013.03.26
*
* Description	:  USB Webcam
*
* Others		:  NULL
*
* History:
*		<time> 		<version >		<author>	 	    <desc>
*	   2013.03.26	   1.0			 Kingvan.Tong		build this file
*
********************************************************************************
*/
#include "assessibility.h"


__u32 strlcpy(char *dest, const char *src, __u32 size)
{
	__u32 ret = USB_OS_STRLEN(src);

	if (size) {
		__u32 len = (ret >= size) ? size - 1 : ret;
		USB_OS_MEMCPY(dest, src, len);
		dest[len] = '\0';
	}
	return ret;
}

__u32 strlcat(char *dest, const char *src, __u32 count)
{
	__u32 dsize = USB_OS_STRLEN(dest);
	__u32 len = USB_OS_STRLEN(src);
	__u32 res = dsize + len;

	/* This would be a bug */
	if(dsize >= count) DMSG_PANIC("strlcat err!\n");

	dest += dsize;
	count -= dsize;
	if (len >= count)
		len = count-1;
	USB_OS_MEMCPY(dest, src, len);
	dest[len] = 0;
	return res;
}

__u16 get_unaligned_le16( const void *p )
{
//	__u16 *ptr = (__u16 *)p;
//	return *ptr;

	__u8* data = (__u8*)p;
		
	return ((data[0])|(data[1]<<8));
}

__u32 get_unaligned_le32( const void *p )
{
//	__u32 *ptr = (__u32 *)p;
//	return *ptr;

	__u8* data = (__u8*)p;
		
	return ((data[0])|(data[1]<<8)|(data[2]<<16)|(data[3]<<24));

}
