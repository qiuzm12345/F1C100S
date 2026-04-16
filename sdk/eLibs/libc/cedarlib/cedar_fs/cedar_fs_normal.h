/*
*********************************************************************************************************
*                                                    eMOD
*                                   the Easy Portable/Player Operation System
*                                              mod_mmp sub-system
*
*                                    (c) Copyright 2008-2009, Kevin.Z China
*                                              All Rights Reserved
*
* File   : cedar_fs_normal.h
* Version: V1.0
* By     : kevin.z
* Date   : 2009-2-2 8:37
*********************************************************************************************************
*/
#ifndef _CEDAR_FS_NORMAL_H_
#define _CEDAR_FS_NORMAL_H_

#include "cedar_fs_base.h"

//#include "cedar_malloc.h"
//#include "mod_cedar_i.h"

//#if(EPDK_ARCH == EPDK_ARCH_SUNII)
//#undef memcpy
//#undef MEM_CPY
//#define MEM_CPY(dst, src, size)     esKSRV_memcpy(dst, src, size)
//#define memcpy(dst, src, size)      esKSRV_memcpy(dst, src, size)
//#endif

typedef struct __CEDAR_NFILE_PTR
{
    FILE        *fp;        //file pointer for read file

    __u8        *cache;     //buffer for cache file data, should be palloc
    __u32       buf_size;   //size of cache buffer, user define, CEDAR_FS_CACHE_SIZE

    __u8        *cur_ptr;   //current access pointer in the cache buffer,指向cachebuf中的当前的位置
    __u32       left_len;   //length of left data in the cache，剩余的有效数据

    __s64       cache_pst; //file offset accessed by user,用户读到的cache的地方在文件系统中的位置, 可以由left_len和file_pst推算出来
    __s64       file_pst;   //file offset accessed by cache fs，当前文件指针指向的地方
    __s64       file_size;  //文件总大小

} __cedar_nfile_ptr_t;


//extern FILE     *CEDAR_nfopen(const char *path, const char *mode);
//extern int      CEDAR_nfclose(FILE *fp);
//extern int      CEDAR_nfread(void *buf, int size, int count, FILE *fp);
//extern int      CEDAR_nfseek(FILE *fp, __s64 offset, int origin);
//extern __s64    CEDAR_nftell(FILE *fp);


typedef struct tag_CEDARFSNORMAL  //记录cedarfs工作模式和相关参数的struct, byte align,字节对齐
{
    CedarFS CedarFSBase;
    __cedar_nfile_ptr_t NFilePtr;
}CedarFSNormal;

extern CedarFSNormal* newCedarFSNormal(void);
extern void deleteCedarFSNormal(CedarFSNormal *pCedarFSNormal);

#endif //_CEDAR_FS_NORMAL_H_

