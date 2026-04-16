/*
*********************************************************************************************************
*                                                    MELIS
*                                    the Easy Portable/Player Develop Kits
*                                                 TVD Driver
*
*                                    (c) Copyright 2012-2016, Kingvan.Tong China
*                                             All Rights Reserved
*
* File    : drv_tvd.h
* By      : Kingvan
* Version : v1.0
* Date    : 2012-9-27
* Descript:
* Update  : date                auther         ver     notes
*           2012-9-27 11:09:13  Kingvan.Tong   2.0     build the file.
*********************************************************************************************************
*/
#ifndef _DRV_TVD_CFG_H_
#define _DRV_TVD_CFG_H_

#include "epdk.h"

#define NEW_SDK 1//1=new sdk, other old sdk=>GPIO_define differ


////==============================================================================
////                              READ/WRITE DATA DEFINE
////==============================================================================

#ifdef W
#undef W
#endif

#ifdef R
#undef R
#endif

#ifdef S
#undef S
#endif

#ifdef C
#undef C
#endif

#define W(offset,value)          (*((volatile __u32 *)(offset))=(value))    //
#define R(offset)                (*((volatile __u32 *)(offset)))            //
#define S(offset,bit)            (*((volatile __u32 *)(offset)) |=(bit))    //
#define C(offset,bit)            (*((volatile __u32 *)(offset)) &=(~(bit)))   //


////==============================================================================
////                              MEMORY MANAGEMENT REDEFINE
////==============================================================================
//#ifdef MALLOC
//#undef MALLOC
//#endif
#ifdef tvd_malloc
#undef tvd_malloc
#endif
//#ifdef FREE
//#undef FREE
//#endif
#ifdef tvd_free
#undef tvd_free
#endif
//#ifdef PHY_MALLOC
//#undef PHY_MALLOC
//#endif
//#ifdef PHY_FREE
//#undef PHY_FREE
//#endif
//#ifdef MEM_SET
//#undef MEM_SET
//#endif
#ifdef tvd_memset
#undef tvd_memset
#endif
//#ifdef MEM_CPY
//#undef MEM_CPY
//#endif
#ifdef tvd_memcpy
#undef tvd_memcpy
#endif

#define tvd_malloc(size)                    eLIBs_malloc(size)
#define tvd_free(pbuf)                      eLIBs_free(pbuf)
//#define PHY_MALLOC(size, align)         cedarlib_phymalloc(size, align)
//#define PHY_FREE(pbuf)                  cedarlib_phyfree(pbuf)
#define tvd_memset(buf, val, size)          eLIBs_memset(buf, val, size)
#define tvd_memcpy(dst, src, size)          eLIBs_memcpy(dst, src, size)
//#define MALLOC                          tvd_malloc
//#define FREE                            tvd_free
//#define MEM_SET                         tvd_memset
//#define MEM_CPY                         tvd_memcpy

////==============================================================================
////                              FILE SYSTEM ADAPT MODULE
////==============================================================================
//#ifdef FOPEN
//#undef FOPEN
//#endif
#ifdef tvd_fopen
#undef tvd_fopen
#endif
//#ifdef FCLOSE
//#undef FCLOSE
//#endif
#ifdef tvd_fclose
#undef tvd_fclose
#endif
//#ifdef FREAD
//#undef FREAD
//#endif
#ifdef tvd_fread
#undef tvd_fread
#endif
//#ifdef FSEEK
//#undef FSEEK
//#endif
#ifdef tvd_fseek
#undef tvd_fseek
#endif
//#ifdef FTELL
//#undef FTELL
//#endif
#ifdef tvd_ftell
#undef tvd_ftell
#endif

#ifdef tvd_fioctrl
#undef tvd_fioctrl
#endif



#define tvd_fopen(name, mode)               eLIBs_fopen((name),(mode))
#define tvd_fclose(fptr)                    eLIBs_fclose((fptr))
#define tvd_fread(buf,unit,size,fptr)       eLIBs_fread((buf),(unit),(size),(fptr))
#define tvd_fseek(fptr,offset,origin)       eLIBs_fseek((fptr),(offset),(origin))
#define tvd_ftell(fptr)                     eLIBs_ftell((fptr))
#define tvd_fioctrl(fptr,cmd,aux,pbuf)      eLIBs_fioctrl((fptr), (cmd), (aux), (pbuf))


//#define FOPEN                           tvd_fopen
//#define FCLOSE                          tvd_fclose
//#define FREAD                           tvd_fread
//#define FSEEK                           tvd_fseek
//#define FTELL                           tvd_ftell


//==============added by zly@2011-9-16 13:30:47============================================

////==============================================================================
////                              esMEM DEFINE
////==============================================================================

#ifdef tvd_pa2va
#undef tvd_pa2va
#endif

#ifdef tvd_va2pa
#undef tvd_va2pa
#endif

#define tvd_pa2va(pa, aux)             esMEMS_GetIoVAByPA((pa), (aux))

#define tvd_va2pa(va)                  esMEMS_VA2PA((va))

////==============================================================================
////                              KRNL DEFINE
////==============================================================================

#ifdef tvd_SemPend
#undef tvd_SemPend
#endif

#ifdef tvd_SemPost
#undef tvd_SemPost
#endif

#ifdef tvd_SemCreate
#undef tvd_SemCreate
#endif

#ifdef tvd_SemDel
#undef tvd_SemDel
#endif

#ifdef tvd_CallBack
#undef tvd_CallBack
#endif

#ifdef tvd_delay
#undef tvd_delay
#endif

#define tvd_SemPend(hdl, para, pErr)        esKRNL_SemPend((hdl), (para), (pErr))
#define tvd_SemPost(hdl)                    esKRNL_SemPost(hdl)
#define tvd_SemCreate(para)                 esKRNL_SemCreate(para)
#define tvd_SemDel(hdl, para, pErr)         esKRNL_SemDel((hdl), (para), (pErr))
#define tvd_CallBack(src, dst)              esKRNL_CallBack((src), (dst))
#define tvd_delay(para)                     esKRNL_TimeDly(para)
////==============================================================================
////                              CLK MNG DEFINE
////==============================================================================

#ifdef tvd_OpenMclk
#undef tvd_OpenMclk
#endif

#ifdef tvd_CloseMclk
#undef tvd_CloseMclk
#endif

#ifdef tvd_SetMclkSrc
#undef tvd_SetMclkSrc
#endif

#ifdef tvd_GetSrcFreq
#undef tvd_GetSrcFreq
#endif

#ifdef tvd_SetMclkDiv
#undef tvd_SetMclkDiv
#endif

#ifdef tvd_MclkOnOff
#undef tvd_MclkOnOff
#endif

#define tvd_OpenMclk(name)                  esCLK_OpenMclk(name)
#define tvd_CloseMclk(hdl)                  esCLK_CloseMclk(hdl)
#define tvd_SetMclkSrc(hdl, name)           esCLK_SetMclkSrc((hdl), (name))
#define tvd_GetSrcFreq(name)                esCLK_GetSrcFreq(name)
#define tvd_SetMclkDiv(hdl, div)            esCLK_SetMclkDiv((hdl), (div))
#define tvd_MclkOnOff(hdl, state)           esCLK_MclkOnOff((hdl), (state))
#define tvd_MclkReset(hdl, bReset)			esCLK_MclkReset((hdl),(bReset))

////==============================================================================
////                              GPIO&PIN MNG DEFINE
////==============================================================================

#ifdef tvd_GetPinInfo
#undef tvd_GetPinInfo
#endif

#ifdef tvd_pinRequest
#undef tvd_pinRequest
#endif

#ifdef tvd_PinGrpRel
#undef tvd_PinGrpRel
#endif

#ifdef tvd_GetPinStat
#undef tvd_GetPinStat
#endif

#ifdef tvd_SetPinStat
#undef tvd_SetPinStat
#endif

#if NEW_SDK == 1
#define tvd_GetPinInfo(name, pin_strc, size)               esCFG_GetGPIOSecData((name),(pin_strc),(size))
#define tvd_PinGrpReq(pin_strc, size)                      esPINS_PinGrpReq((pin_strc),(size))
#define tvd_PinGrpRel(hpin, bRestore)                      esPINS_PinGrpRel((hpin), (bRestore))
#define tvd_GetPinStat(hpin, pPinStat, name, bHW)          esPINS_GetPinStat(hpin, pPinStat, name, bHW)
#define tvd_SetPinStat(hpin, pPinStat, name, stat)         esPINS_SetPinStat(hpin, pPinStat, name, stat)
#define tvd_SetPinIO(hPin, bOut, name)                     esPINS_SetPinIO(hPin, bOut, name)
#define tvd_SetPinDrive(hPin, drive, name)                 esPINS_SetPinDrive(hPin, drive, name)
#define tvd_ReadPinData(hPin, name)                        esPINS_ReadPinData(hPin, name)
#define tvd_WritePinData(hPin, value, name)                esPINS_WritePinData(hPin, value, name)

#else
#define tvd_GetPinInfo(name, pin_strc, size)               esKSRV_Script_FetchMainKey_GPIO_Data((name),(pin_strc),(size))
#define tvd_PinGrpReq(pin_strc, size)                      esPINS_DevPinsReq((pin_strc),(size))
#define tvd_PinGrpRel(hpin, bRestore)                      esPINS_DevPinsRel((hpin), (bRestore))
#define tvd_GetPinStat(hpin, pPinStat, name, bHW)          esPINS_DevGetONEPins_Status(hpin, pPinStat, name, bHW)
#define tvd_SetPinStat(hpin, pPinStat, name, stat)         esPINS_DevSetONEPin_Status(hpin, pPinStat, name, stat)
#define tvd_SetPinIO(hPin, bOut, name)                     esPINS_DevSetONEPIN_IO_STATUS(hPin, bOut, name)
#define tvd_SetPinDrive(hPin, drive, name)                 esPINS_DevSetONEPIN_DRIVER_LEVEL_STATUS(hPin, drive, name)
#define tvd_ReadPinData(hPin, name)                        esPINS_DevREAD_ONEPIN_DATA(hPin, name)
#define tvd_WritePinData(hPin, value, name)                esPINS_DevWRITE_ONEPIN_DATA(hPin, value, name)
#endif



#endif  /* _DRV_TVD_CFG_H_ */

