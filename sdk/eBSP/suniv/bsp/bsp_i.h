/*
*********************************************************************************************************
*                                                    MELIS
*                                    the Easy Portable/Player Develop Kits
*                                                BSP libary
*
*                                    (c) Copyright 2011-2014, Sunny China
*                                             All Rights Reserved
*
* File    : bsp_i.h
* By      : Sunny
* Version : v1.0
* Date    : 2011-8-31
* Descript: bsp internal header file.
* Update  : date                auther      ver     notes
*           2011-8-31 14:45:21  Sunny       1.0     Create this file.
*********************************************************************************************************
*/

#ifndef __BSP_I_H__
#define __BSP_I_H__

#include "epdk.h"
#include "..\\osal\\osal.h"

//register operations
#define readb(reg)			(*(volatile unsigned char *)(reg))
#define readw(reg)			(*(volatile unsigned short *)(reg))
#define readl(reg)			(*(volatile unsigned long *)(reg))

#define writeb(value,reg)	(*(volatile unsigned char *)(reg) = (value))
#define writew(value,reg)	(*(volatile unsigned short *)(reg) = (value))
#define writel(value,reg)	(*(volatile unsigned long *)(reg) = (value))

#define __REG(x)            (*(volatile unsigned int   *)(x))
#define __REGw(x)           (*(volatile unsigned int   *)(x))
#define __REGhw(x)          (*(volatile unsigned short *)(x))

//bits operations
#define SET_BIT(regVal, bitPos)     ( (regVal) |= 1U<<(bitPos) )
#define CLEAR_BIT(regVal, bitPos)   ( (regVal) &= ~(1U<<(bitPos)) )
#define TEST_BIT(regVal, bitPos)    ( (regVal) & ( 1U<<(bitPos) ) )
#define BITS_MOD(Len)               ( ( 1U<<(Len) ) - 1 )
#define BITS_MASK(Len, _pos)        ( ~ ( BITS_MOD(Len)<<(_pos) ) )
#define CLEAR_BITS(regVal, _pos, Len)       (regVal) &= BITS_MASK(Len, _pos)
#define SET_BITS(regVal, _pos, Len, _val)   (regVal) = ( (regVal) & BITS_MASK(Len, _pos) ) | ( ( (_val) & BITS_MOD(Len) )<<(_pos) )
#define TEST_BITS(regVal, _pos, Len, _val)  ((regVal) & (~BITS_MASK(Len, _pos) ) ) == ( (_val)<<(_pos) )
#define GET_BITS_VAL(regVal, _pos, Len)     (( (regVal)>>(_pos) ) & BITS_MOD(Len) )


typedef unsigned int EBSP_CPSR_REG;

#define	INIT_CRITICAL(cpu_sr)	{cpu_sr = 0;}

/* OSAL提供的打印接口 */
extern  int  OSAL_printf( const char * str, ...);

#define bsp__msg(...)          (OSAL_printf(__VA_ARGS__))

#define bsp__wrn(...)    		(OSAL_printf("WRN:L%d(%s):", __LINE__, __FILE__),    \
								 OSAL_printf(__VA_ARGS__))

#define bsp__err(...)          (OSAL_printf("ERR:L%d(%s):", __LINE__, __FILE__),    \
								 OSAL_printf(__VA_ARGS__))

/* 编译打印开关，4个等级 */						     
#define EBASE_BSP_DEBUG_LEVEL  1

#if(EBASE_BSP_DEBUG_LEVEL == 0)
#define  MSG_DBG(...)
#define  MSG_WRN(...)
#define  MSG_ERR(...)
#elif(EBASE_BSP_DEBUG_LEVEL == 1)
#define  MSG_DBG(...)
#define  MSG_WRN(...)
#define  MSG_ERR	       	bsp__err
#elif(EBASE_BSP_DEBUG_LEVEL == 2)
#define  MSG_DBG(...)
#define  MSG_WRN			bsp__wrn
#define  MSG_ERR			bsp__err
#elif(EBASE_BSP_DEBUG_LEVEL == 3)
#define  MSG_DBG			bsp__msg
#define  MSG_WRN			bsp__wrn
#define  MSG_ERR	       	bsp__err
#endif


#endif //__BSP_I_H__

