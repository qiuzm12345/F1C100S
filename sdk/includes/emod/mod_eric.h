/*
*********************************************************************************************************
*											        eMOD
*						            the Easy Portable/Player Develop Kits
*									         mod_eric sub-system
*
*						        	(c) Copyright 2014-2016, Kingvan.Tong, China
*											 All Rights Reserved
*
* File    : eric.h
* By      : Kingvan.Tong  <kingvan@allwinnertech.com>
* Version : V1.00
* time    : 2017-02-19
*********************************************************************************************************
*/
#ifndef __ERIC_API_ENTRY_H__
#define __ERIC_API_ENTRY_H__


typedef struct ERIC_API_ENTRY
{
	__s32 (*peric_Init)(char* ericPath);
	void (*peric_Uninit)(void);
	void (*peric_KeyDown)(__u32 value);
	void (*peric_KeyUp)(__u32 value);
	void (*peric_TouchDown)(__s32 x, __s32 y);
	void (*peric_TouchMove)(__s32 x, __s32 y);
	void (*peric_TouchUp)(__s32 x, __s32 y);
	void (*peric_SysMsg)(__u32 value);

}eric_api_entry_t;


#ifndef USED_BY_ERICMOD	                        //not used by mod_eric module itsef

#define ERIC_ENTRY_TBL      			(0xe8600000   )     //this address is depended on the link address of mod_eric
#define ERIC_FUNC_ENTRY     			((eric_api_entry_t *)ERIC_ENTRY_TBL)

#define eric_Init						(ERIC_FUNC_ENTRY->peric_Init)
#define eric_Uninit						(ERIC_FUNC_ENTRY->peric_Uninit)
#define eric_KeyDown					(ERIC_FUNC_ENTRY->peric_KeyDown)
#define eric_KeyUp						(ERIC_FUNC_ENTRY->peric_KeyUp)
#define eric_TouchDown					(ERIC_FUNC_ENTRY->peric_TouchDown)
#define eric_TouchMove					(ERIC_FUNC_ENTRY->peric_TouchMove)
#define eric_TouchUp					(ERIC_FUNC_ENTRY->peric_TouchUp)
#define eric_SysMsg						(ERIC_FUNC_ENTRY->peric_SysMsg)



#endif

#endif      /* __ERIC_API_ENTRY_H__ */
