/*
*********************************************************************************************************
*                                                    MELIS
*                                    the Easy Portable/Player Develop Kits
*                                            Spinor Driver Module
*
*                                 (c) Copyright 2006-2010, All winners Co,Ld.
*                                             All Rights Reserved
*
* File    : mbr.h
* By      : james
* Version : 1.0.0
* Date    : 2011-05-24
* Descript:
* Update  : date              author         version   notes
*           2011-05-24        james deng     1.0.0     build the file.
*********************************************************************************************************
*/

#ifndef _MBR_H_
#define _MBR_H_

#include "epdk.h"


#define MAX_PART_COUNT    5
#define MBR_COPY_NUM      1
#define MBR_START_ADDRESS 0x00
#define MBR_SIZE          1024
//#define MBR_RESERVED      940 /* MBR_SIZE - 20 - (MAX_PART_COUNT * 64) */
#define MBR_RESERVED        (MBR_SIZE - 20 - (MAX_PART_COUNT * sizeof(PARTITION)))

/* part info */
typedef struct tag_PARTITION
{
	__u32 addrhi;        /* start address high 32 bit */
	__u32 addrlo;        /* start address low 32 bit */
	__u32 lenhi;         /* size high 32 bit */
	__u32 lenlo;         /* size low 32 bit */
	__u8  classname[12]; /* major device name */
	__u8  name[12];      /* minor device name */
	__u8  res[24];       /* reserved */
} PARTITION;

/* mbr info */
typedef struct tag_MBR
{
	__u32     crc32;                  /* crc, from byte 4 to mbr tail  (put it first and don't change it )*/
	__u32     version;                /* version */
	__u8      magic[8];               /* magic number */
	__u8      copy;                   /* mbr backup count */
	__u8      index;                  /* current part no */
	__u16     part_count;             /* part counter */
	PARTITION array[MAX_PART_COUNT];  /* part info */
	__u8      ressrved[MBR_RESERVED]; /* reserved space */
} MBR;

#endif /* _MBR_H_ */
