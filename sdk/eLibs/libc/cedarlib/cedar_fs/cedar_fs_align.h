/*
*********************************************************************************************************
*                                                    eMOD
*                                   the Easy Portable/Player Operation System
*                                              mod_mmp sub-system
*
*                                    (c) Copyright 2008-2009, Kevin.Z China
*                                              All Rights Reserved
*
* File   : cedar_fs_align.h
* Version: V1.0
* By     : kevin.z
* Date   : 2009-2-2 8:37
*********************************************************************************************************
*/
#ifndef _CEDAR_FS_ALIGN_H_
#define _CEDAR_FS_ALIGN_H_

#include "cedar_fs_base.h"
//#include "cedar_malloc.h"
//#include "mod_cedar_i.h"

//cedar_fs debug compile time option
//#define		CEDAR_FS_DEBUG

//#if(EPDK_ARCH == EPDK_ARCH_SUNII)
//#undef memcpy
//#undef MEM_CPY
//#define MEM_CPY(dst, src, size)     esKSRV_memcpy(dst, src, size)
//#define memcpy(dst, src, size)      esKSRV_memcpy(dst, src, size)
//#endif

typedef struct __CEDAR_AFILE_PTR
{
    FILE        *fp;        	//file pointer for read file
    
    //cache structure
    __u8        *cache;     	//buffer for cache file data, should be palloc
    __u32       cache_size;   	//size of cache buffer, user define, 一般是CEDAR_FS_CACHE_SIZE bytes
	__u32       cache_bits;   	//bits of cache buffer size, user define， 2的cache_bits次方 = CEDAR_FS_CACHE_SIZE
	__u32		cache_offset;	//cache offset position，即未读数据的起始位置在cache的偏移
	__u32		cache_left;		//cache left data size

	//sector structure
	__u32		sector_size;	//fs sector size
	__u32		sector_bits;	//fs sector bits
	
    __s64       file_pos;   	//file offset accessed by user，当前在文件系统中真实读到的位置
    __s64       file_size;		//file size
	
	//cache statistical parameters for optimize
	//cache maybe dynamicly adjust size
#ifdef	CEDAR_FS_DEBUG
	FILE		*log_fp;			//file pointer for log file
	__u32		cache_hits;			//record cache hit times，cache中保留有要读的数据的次数
	__u32		cache_discard_cnt;	//redord cache discard times，因为fseek而直接丢弃cache的次数
	__u32		direct_read_cnt;	//redord direct read times, cache no use，直接读取整数倍sector进buf的次数
	__u32		total_read_cnt;		//redord total read times，调用fread的次数
	__u32		total_read_size;	//redord total read size, 累计读取的字节数
	__u32		total_seek_cnt;		//redord total seek times,累计调用fseek的次数
#endif
} __cedar_afile_ptr_t;

//extern FILE     *CEDAR_afopen(const char *path, const char *mode);
//extern int      CEDAR_afclose(FILE *fp);
//extern int      CEDAR_afread(void *buf, int size, int count, FILE *fp);
//extern int      CEDAR_afseek(FILE *fp, __s64 offset, int origin);
//extern __s64    CEDAR_aftell(FILE *fp);

typedef struct tag_CEDARFSALIGN  //记录cedarfs工作模式和相关参数的struct
{
    CedarFS CedarFSBase;
    __cedar_afile_ptr_t AFilePtr;
}CedarFSAlign;
extern CedarFSAlign* newCedarFSAlign(void);
extern void deleteCedarFSAlign(CedarFSAlign *pCedarFSAlign);

#endif //_CEDAR_FS_ALIGN_H_

