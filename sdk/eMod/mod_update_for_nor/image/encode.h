/*
*********************************************************************************************************
*                                                    MELIS
*                                    the Easy Portable/Player Develop Kits
*                                                Update Module
*
*                                 (c) Copyright 2006-2010, All winners Co,Ld.
*                                             All Rights Reserved
*
* File    : encode.h
* By      : james
* Version : 1.0.0
* Date    : 2011-08-04
* Descript: 
* Update  : date              author         version   notes
*           2011-08-04        james deng     1.0.0     build the file.
*********************************************************************************************************
*/

#ifndef _ENCODE_H_
#define _ENCODE_H_

#include "typedef.h"

// 一次加密16个字节
#define ENCODE_LEN 16 

typedef void * HENCODE;

/*
*********************************************************************************************************
* Function   : Initial
*              
* Description: 
*              
* Arguments  : 
*              
* Return     : 
*              
* Notes      :
*              
*********************************************************************************************************
*/
HENCODE Initial(void *param0, void *param1, __u32 index);

#if 0
__s32 Encode(HENCODE hEncode, void *ibuf, void *obuf);
#endif

/*
*********************************************************************************************************
* Function   : Decode
*              
* Description: 
*              
* Arguments  : 
*              
* Return     : 
*              
* Notes      :
*              
*********************************************************************************************************
*/
__s32 Decode(HENCODE hEncode, void *ibuf, void *obuf);

/*
*********************************************************************************************************
* Function   : 
*              
* Description: 
*              
* Arguments  : 
*              
* Return     : 
*              
* Notes      :
*              
*********************************************************************************************************
*/
__s32 UnInitial(HENCODE hEncode);

typedef HENCODE (*pInitial)(void *param0, void *param1, __u32 index);
typedef __s32   (*pEnDecode)(HENCODE hEncode, void *ibuf, void *obuf);
typedef __s32   (*pUnInitial)(HENCODE hEncode);

typedef struct tag_RC_ENDECODE_IF
{
    HENCODE     handle;
    pInitial    Initial;
    pEnDecode   EnDecode;
    pUnInitial  UnInitial;
} RC_ENDECODE_IF_t;

#endif /* _ENCODE_H_ */
