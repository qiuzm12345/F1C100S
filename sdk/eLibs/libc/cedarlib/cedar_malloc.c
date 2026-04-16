/*
*********************************************************************************************************
*                                                    eMOD
*                                   the Easy Portable/Player Operation System
*                                               mod_mmp sub-system
*                                               cedar malloc module
*
*                                    (c) Copyright 2008-2009, kevin.z China
*                                              All Rights Reserved
*
* File   : cedar_malloc.c
* Version: V1.0
* By     : kevin
* Date   : 2008-11-20 16:08
* Note   : this module is for algorithm lib, because they need request memory resource in there,
*          module, but when the task is killed by otherone, not themselves, the memory resource
*          will be lost. so, we need record the memory request, and when kill the task, we can
*          check which memory was not release, we can release it forcibly.
*********************************************************************************************************
*/
//#include "common_s.h"
#include "cedar_malloc.h"

#define MALLOC(x)                       esMEMS_Malloc(0, x)
#define malloc(x)                       esMEMS_Malloc(0, x)
#define FREE(x)                         esMEMS_Mfree(0, x)
#define free(x)                         esMEMS_Mfree(0, x)


#define RECORD_MOD_HEAP_SIZE        (0)

typedef struct __CEDAR_BUF_NODE
{
    __u32       addr;       //the address of the buffer malloc from system heap
    __u32       size;       //the size of the memory block

    struct __CEDAR_BUF_NODE  *prev;     //prev pointer, point to front node
    struct __CEDAR_BUF_NODE  *next;     //next pointer, point to next node

} __cedar_buf_node_t;

static __u8 moduleName[32] = {0};
static __cedar_buf_node_t      CedarHeapHead;       //heap header
static __cedar_buf_node_t      CedarPhyHeapHead;    //physic heap header


#if(RECORD_MOD_HEAP_SIZE)
__s32   maxHeapSize = 0;
__s32   curCurHeapSize = 0;
#endif

#define bGarbage 0xA3
//#define CEDAR_DEBUG

__s32 CEDAR_SetModuleName(__u8 *name)
{
    if (name)
    {
        __wrn("Old module name[%s]\n", moduleName);
        eLIBs_memset(moduleName, 0, sizeof(moduleName));
        eLIBs_strncpy(moduleName, name, (sizeof(moduleName) - 1));   
        __wrn("Set module name[%s]\n", moduleName);
    }

    return EPDK_OK;
}

/*
*********************************************************************************************************
*                           INIT CEDAR PHYSIC HEAP
*
* Description: init cedar heap;
*
* Arguments  : none;
*
* Returns    : EPDK_OK/FAIL
*********************************************************************************************************
*/
__s32 CEDAR_InitHeap(void)
{
    CedarHeapHead.addr = 0;
    CedarHeapHead.size = 0;
    CedarHeapHead.prev = &CedarHeapHead;    //prev pointer point to the last node
    CedarHeapHead.next = 0;

#if(RECORD_MOD_HEAP_SIZE)
    maxHeapSize = 0;
    curCurHeapSize = 0;
#endif

    return EPDK_OK;
}

/*
*********************************************************************************************************
*                           INIT CEDAR PHYSIC HEAP
*
* Description: init cedar physic heap;
*
* Arguments  : none;
*
* Returns    : EPDK_OK/FAIL
*********************************************************************************************************
*/
__s32 CEDAR_InitPhyHeap(void)
{
    CedarPhyHeapHead.addr = 0;
    CedarPhyHeapHead.size = 0;
    CedarPhyHeapHead.prev = &CedarPhyHeapHead; //prev pointer point to the last node
    CedarPhyHeapHead.next = 0;

    return EPDK_OK;
}

/*
*********************************************************************************************************
*                           EXIT CEDAR PHYSIC HEAP
*
* Description: exit cedar heap;
*
* Arguments  : none;
*
* Returns    : EPDK_OK/FAIL
*********************************************************************************************************
*/
__s32 CEDAR_ExitHeap(void)
{
    __cedar_buf_node_t      *tmpBufNode = CedarHeapHead.next;
    __cedar_buf_node_t      *tmpFreeNode;

    while(tmpBufNode)
    {
        #if 0
        {
            __u32       fcseid;
	        __asm
	        {
	        	mrc p15, 0, fcseid, c13, c0, 0
            };
            __wrn("Some memory(addr:%x, size:%x) request by malloc has not been free, (mod:%x, pid:%d)!\n",
                tmpBufNode->addr, tmpBufNode->size, &CEDAR_ExitPhyHeap, (fcseid>>25)&0xff);
        }
        #else
        __log("Some memory(addr:%x, size:%x, module name:%s) request by malloc has not been free!\n",
            tmpBufNode->addr, tmpBufNode->size, moduleName);
        #endif

        //free the memory
        FREE((void *)tmpBufNode->addr);

        //process the pointer
        tmpFreeNode = tmpBufNode;
        tmpBufNode = tmpBufNode->next;
        CedarHeapHead.next = tmpBufNode;

        //free the node
        FREE((void *)tmpFreeNode);
    }

    return EPDK_OK;
}


/*
*********************************************************************************************************
*                           EXIT CEDAR PHYSIC HEAP
*
* Description: exit cedar physic heap;
*
* Arguments  : none;
*
* Returns    : EPDK_OK/FAIL
*********************************************************************************************************
*/
__s32 CEDAR_ExitPhyHeap(void)
{
    __cedar_buf_node_t      *tmpBufNode = CedarPhyHeapHead.next;
    __cedar_buf_node_t      *tmpFreeNode;

    while(tmpBufNode)
    {
        #if 0
        {
            __u32       fcseid;
	        __asm
	        {
	        	mrc p15, 0, fcseid, c13, c0, 0
            };
            __wrn("Some memory(addr:%x, size:%x) request by palloc has not been free, (mod:%x, pid:%d)!\n",
                tmpBufNode->addr, tmpBufNode->size, &CEDAR_ExitPhyHeap, (fcseid>>25)&0xff);
        }
        #else
        __log("Some memory(addr:%x, size:%#x, module name:%s) request by palloc has not been free!\n",
            tmpBufNode->addr, tmpBufNode->size, moduleName);
        #endif

        //free the memory
        esMEMS_Pfree((void *)tmpBufNode->addr, tmpBufNode->size);

        //process the pointer
        tmpFreeNode = tmpBufNode;
        tmpBufNode = tmpBufNode->next;
        CedarPhyHeapHead.next = tmpBufNode;

        //free the node
        FREE((void *)tmpFreeNode);
    }

#if(RECORD_MOD_HEAP_SIZE)
    __wrn("======================================================\n");
    __wrn("-------------------MAX HEAP SIZE:%x ------------------\n", maxHeapSize);
    __wrn("======================================================\n");
#endif

    return EPDK_OK;
}


/*
*********************************************************************************************************
*                       REQUEST MEMORY FROM CEDAR HEAP
*
* Description: Request memory from cedar heap;
*
* Arguments  : size     the size of memory request;
*
* Returns    : buffer pointer
*                   != 0, request memory successed, return buffer address;
*                    = 0, request memroy failed, return NULL;
*********************************************************************************************************
*/
void *CEDAR_malloc(__s32 size)
{
    __cedar_buf_node_t      *tmpBufNode;
    __cedar_buf_node_t      *tmpRequestNode;

    //create a buffer node to record the buffer request
    tmpRequestNode = (__cedar_buf_node_t *)MALLOC(sizeof(__cedar_buf_node_t));
    if(!tmpRequestNode)
    {
        __log("Request memory for buffer node failed!\n");
        return 0;
    }
    //clear the node
    tmpRequestNode->addr = 0;
    tmpRequestNode->size = 0;
    tmpRequestNode->prev = 0;
    tmpRequestNode->next = 0;

    //request memory for user
    tmpRequestNode->addr = (__u32)MALLOC(size);
    if(!tmpRequestNode->addr)
    {
        __log("Request memory(size:%#xB, modName:%s) for user failed!\n", size, moduleName);
        //release buffer node
        FREE((void *)tmpRequestNode);
        return 0;
    }
#ifdef CEDAR_DEBUG
    memset(tmpRequestNode->addr, bGarbage, size);
#endif
    tmpRequestNode->size = size;

    //__log("malloc (addr:%p size:%#xB, modName:%s)\n", tmpRequestNode->addr, size, moduleName);
    //add buffer node to node list, modify global variable, need protect
    esKRNL_SchedLock();
    tmpBufNode = CedarHeapHead.prev;
    tmpRequestNode->prev = tmpBufNode;
    tmpBufNode->next = tmpRequestNode;
    CedarHeapHead.prev = tmpRequestNode;
    esKRNL_SchedUnlock();

#if(RECORD_MOD_HEAP_SIZE)
    curCurHeapSize += size;
    if(maxHeapSize < curCurHeapSize)
    {
        maxHeapSize = curCurHeapSize;
    }
#endif

    return (void *)tmpRequestNode->addr;
}


/*
*********************************************************************************************************
*                       FREE MEMORY TO CEDAR HEAP
*
* Description: free memory to cedar heap, the memory should be requesed from cedar heap;
*
* Arguments  : pbuf     buffer address which need be free;
*
* Returns    : result
*                   = EPDK_OK, free memory to cedar heap successed;
*                   = EPDK_FAIL, free memory to cedar heap failed;
*********************************************************************************************************
*/
__s32 CEDAR_free(void *pbuf)
{
    __cedar_buf_node_t      *tmpReleaseNode, *tmpBufNode;

    esKRNL_SchedLock();

    tmpReleaseNode = CedarHeapHead.next;

    //look for the buffer node by the buffer address
    while(tmpReleaseNode)
    {
        //find the buffer node, free the memory and the buffer node
        if(tmpReleaseNode->addr == (__u32)pbuf)
        {
            //delete the node from the buffer node list
            tmpBufNode = tmpReleaseNode->prev;
            tmpBufNode->next = tmpReleaseNode->next;
            tmpBufNode = tmpReleaseNode->next;
            if(tmpBufNode)
            {
                tmpBufNode->prev = tmpReleaseNode->prev;
            }
            else
            {
                //reach the list tail, modify header pointer
                CedarHeapHead.prev = tmpReleaseNode->prev;
            }
            //__log("Free malloc(addr:%p size:%#xB module name:%s)\n", tmpReleaseNode->addr, tmpReleaseNode->size, moduleName);

#if(RECORD_MOD_HEAP_SIZE)
            curCurHeapSize -= tmpReleaseNode->size;
#endif
           //free memory requested by user
            FREE((void *)tmpReleaseNode->addr);
            //free buffer node
            FREE((void *)tmpReleaseNode);

            esKRNL_SchedUnlock();
            return EPDK_OK;
        }

        tmpReleaseNode = tmpReleaseNode->next;
    }

    esKRNL_SchedUnlock();

    __log("Free malloc memory(addr:%p size:%#xB module name:%s) failed!\n", pbuf, (tmpReleaseNode ? tmpReleaseNode->size : 0), moduleName);
    return EPDK_FAIL;
}



/*
*********************************************************************************************************
*                       REQUEST MEMORY FROM CEDAR PHYSIC HEAP
*
* Description: Request memory from cedar physic heap;
*
* Arguments  : size     the size of memory request;
*              align    align size for physic malloc
*
* Returns    : buffer pointer
*                   != 0, request memory successed, return buffer address;
*                    = 0, request memroy failed, return NULL;
*********************************************************************************************************
*/
void *CEDAR_phymalloc(__s32 size, __s32 align)
{
    __s32                   tmpPageSize;
    __cedar_buf_node_t      *tmpBufNode;
    __cedar_buf_node_t      *tmpRequestNode;

    //create a buffer node to record the buffer request
    tmpRequestNode = (__cedar_buf_node_t *)MALLOC(sizeof(__cedar_buf_node_t));
    if(!tmpRequestNode)
    {
        __log("Request memory for buffer node failed!\n");
        return 0;
    }
    //clear the node
    tmpRequestNode->addr = 0;
    tmpRequestNode->size = 0;
    tmpRequestNode->prev = 0;
    tmpRequestNode->next = 0;

    //calculate buffer size for page alloc
    tmpPageSize = (size + 1023) / 1024;
//#if (defined(EPDK_ARCH_SUNI) && (EPDK_ARCH==EPDK_ARCH_SUNI))
            //request memory for user, 1k byte align, low 32M area
//    tmpRequestNode->addr = (__u32)esMEMS_Palloc(tmpPageSize,    \
//                                MEMS_PALLOC_MODE_BND_NONE       \
//                              | MEMS_PALLOC_MODE_BNK_NONE       \
//                              | MEMS_PALLOC_MODE_AREA_32M);
//#else
    //#error "ARCH is not support!"
    //request memory for user, 1k byte align
    tmpRequestNode->addr = (__u32)esMEMS_Palloc(tmpPageSize,    \
                                MEMS_PALLOC_MODE_BND_NONE       \
                              | MEMS_PALLOC_MODE_BNK_NONE       \
                              | MEMS_PALLOC_MODE_AREA_NONE);
//#endif
        
    if(!tmpRequestNode->addr)
    {
        __log("Request memory(size:%#x, modName:%s) by palloc for user failed!\n", size, moduleName);
        //release buffer node
        FREE((void *)tmpRequestNode);
        return 0;
    }
#ifdef CEDAR_DEBUG
    memset(tmpRequestNode->addr, bGarbage, size);
#endif
    tmpRequestNode->size = tmpPageSize;
    //__log("palloc (addr:%p size:%#xKB, modName:%s)\n", tmpRequestNode->addr, size, moduleName);

    //add buffer node to node list
    esKRNL_SchedLock();
    tmpBufNode = CedarPhyHeapHead.prev;
    tmpRequestNode->prev = tmpBufNode;
    tmpBufNode->next = tmpRequestNode;
    CedarPhyHeapHead.prev = tmpRequestNode;
    esKRNL_SchedUnlock();

    return (void *)tmpRequestNode->addr;
}


/*
*********************************************************************************************************
*                       FREE MEMORY TO CEDAR PHYSIC HEAP
*
* Description: free memory to cedar physic heap, the memory should be requesed from cedar physic heap;
*
* Arguments  : pbuf     buffer address which need be free;
*
* Returns    : result
*                   = EPDK_OK, free memory to cedar heap successed;
*                   = EPDK_FAIL, free memory to cedar heap failed;
*********************************************************************************************************
*/
__s32 CEDAR_phyfree(void *pbuf)
{
    __cedar_buf_node_t      *tmpReleaseNode, *tmpBufNode;

    esKRNL_SchedLock();
    tmpReleaseNode = CedarPhyHeapHead.next;

    //look for the buffer node by the buffer address
    while(tmpReleaseNode)
    {
        //find the buffer node, free the memory and the buffer node
        if(tmpReleaseNode->addr == (__u32)pbuf)
        {
            //delete the node from the buffer node list
            tmpBufNode = tmpReleaseNode->prev;
            tmpBufNode->next = tmpReleaseNode->next;
            tmpBufNode = tmpReleaseNode->next;
            if(tmpBufNode)
            {
                tmpBufNode->prev = tmpReleaseNode->prev;
            }
            else
            {
                //reach the list tail, modify header pointer
                CedarPhyHeapHead.prev = tmpReleaseNode->prev;
            }
            //__log("Free palloc(addr:%p size:%#xKB, module name:%s)\n", tmpReleaseNode->addr, tmpReleaseNode->size, moduleName);
            //free memory requested by user
            esMEMS_Pfree((void *)tmpReleaseNode->addr, tmpReleaseNode->size);

            //free buffer node
            FREE((void *)tmpReleaseNode);
            esKRNL_SchedUnlock();
            return EPDK_OK;
        }

        tmpReleaseNode = tmpReleaseNode->next;
    }
    esKRNL_SchedUnlock();

    __log("Free palloc(addr:%p size:%#xKB, module name:%s)  failed!\n", tmpReleaseNode->addr, (tmpReleaseNode ? tmpReleaseNode->size : 0), moduleName);
    return EPDK_FAIL;
}

void *GINKGO_malloc(__s32 size)
{
    return CEDAR_malloc(size);
}

__s32 GINKGO_free(void *pbuf)
{
    return CEDAR_free(pbuf);
}


