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
********************************************************************************************
*                                            Aone project ---- usb peripheral module
*
*                             Copyright(C), 2006-2008, SoftWinners Co., Ltd.
*											       All Rights Reserved
*
* File Name : 	usb_base_types.h
*
* Author : 		javen & HoLi
*
* Version : 	1.0
*
* Date :    	2008.11.24
*
* Description : type define, and error code define
*
* History :
*
*
********************************************************************************************************************
*/
#ifndef	_USB_BASE_TYPES_H_
#define	_USB_BASE_TYPES_H_

typedef signed char s8;
typedef signed short s16;
typedef signed int s32;

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

typedef signed char __s8;
typedef signed short __s16;
typedef signed int __s32;

typedef unsigned char __u8;
typedef unsigned short __u16;
typedef unsigned int __u32;

#define	USB_INLINE	__inline
#define inline __inline

#define set_bit( value, bit )      		    ( (value) |=  ( 1U << (bit) ) )
#define clear_bit( value, bit )    			( (value) &= ~( 1U << (bit) ) )
#define test_bit( value, bit )     			( (value)  &  ( 1U << (bit) ) )

#define min( x, y )          ( (x) < (y) ? (x) : (y) )
#define max( x, y )          ( (x) > (y) ? (x) : (y) )



//#define NULL ((void *)0)
#define readb(reg)	(*(volatile unsigned char *)(reg))
#define readw(reg)	(*(volatile unsigned short *)(reg))
#define readl(reg)	(*(volatile unsigned long *)(reg))

#define writeb(value,reg)	(*(volatile unsigned char *)(reg) = (value))
#define writew(value,reg)	(*(volatile unsigned short *)(reg) = (value))
#define writel(value,reg)	(*(volatile unsigned long *)(reg) = (value))

//===
#define set_bit_b(reg , mask) 		(writeb((readb(reg) | mask) , reg))
#define set_bit_w(reg , mask) 		(writew((readw(reg) | mask) , reg))
#define clear_bit_b(reg , mask) 	(writeb((readb(reg) & (~ mask)) , reg))
#define clear_bit_w(reg , mask) 	(writew((readw(reg) & (~ mask)) , reg))



#define ESUCCESS     0  /* success */
#define	EPERM		 1	/* Operation not permitted */
#define	ENOENT		 2	/* No such file or directory */
#define	ESRCH		 3	/* No such process */
#define	EINTR		 4	/* Interrupted system call */
#define	EIO		 	 5	/* I/O error */
#define	ENXIO		 6	/* No such device or address */
#define	E2BIG		 7	/* Argument list too long */
#define	ENOEXEC		 8	/* Exec format error */
#define	EBADF		 9	/* Bad file number */
#define	ECHILD		10	/* No child processes */
#define	EAGAIN		11	/* Try again */
#define	ENOMEM		12	/* Out of memory */
#define	EACCES		13	/* Permission denied */
#define	EFAULT		14	/* Bad address */
#define	ENOTBLK		15	/* Block device required */
#define	EBUSY		16	/* Device or resource busy */
#define	EEXIST		17	/* File exists */
#define	EXDEV		18	/* Cross-device link */
#define	ENODEV		19	/* No such device */
#define	ENOTDIR		20	/* Not a directory */
#define	EISDIR		21	/* Is a directory */
#define	EINVAL		22	/* Invalid argument */
#define	ENFILE		23	/* File table overflow */
#define	EMFILE		24	/* Too many open files */
#define	ENOTTY		25	/* Not a typewriter */
#define	ETXTBSY		26	/* Text file busy */
#define	EFBIG		27	/* File too large */
#define	ENOSPC		28	/* No space left on device */
#define	ESPIPE		29	/* Illegal seek */
#define	EROFS		30	/* Read-only file system */
#define	EMLINK		31	/* Too many links */
#define	EPIPE		32	/* Broken pipe */
#define	EDOM		33	/* Math argument out of domain of func */
#define	ERANGE		34	/* Math result not representable */
#define EFIFO       35  /* operation fifo failed */

#define	EL2HLT		51	/* Level 2 halted */
#define	ESHUTDOWN	58	/* No send after transport endpoint shutdown */
#define	EOVERFLOW	75	/* Value too large for defined data type */
#define	EOPNOTSUPP	95	/* Operation not supported on transport endpoint */
#define	ECONNRESET	104	/* Connection reset by peer */
#define	EINPROGRESS	115	/* Operation now in progress */

#define ENOTSUPP	524	/* Operation is not supported */

#endif
