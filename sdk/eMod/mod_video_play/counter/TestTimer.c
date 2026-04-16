/*
*********************************************************************************************************
*                                                    ePDK
*                                   the Easy Portable/Player Development Kit
*                                               test timer tool
*
*                                    (c) Copyright 2010-2012, Sunny China
*                                              All Rights Reserved
*
* File    : TestTimer.c
* By      : Sunny
* Version : V1.00
* Date    : 2010-5-20 22:10:21
*********************************************************************************************************
*/

#include "epdk.h"
#include "TestTimer.h"

__u32   StartTime   =   0;
__u32   FinishTime  =   0;
__u32   otherStartTime   =   0;
__u32   otherFinishTime  =   0;
#define timer_debug 0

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

void __usdelay(__u32 us)
{
#if timer_debug
	__u32 t1, t2;
	__u32 *base;
	
	//get the counter
	base=(__u32 *)(0xf1c20c00+0x84);
    t1 = *base<<1;
	
	t2 = t1 + us;
	do
	{
		t1 = *base<<1;
	}
	while(t2 >= t1);
	return ;
#endif
}

void other_Avsc_init(void)
{
#if timer_debug

	__u32 *base;
	base=(__u32 *)(0x01c20000+0x144);
	SET_BIT(*(__u32 *)base,31);
    /* set counter prescale : source counter preacale depend on platform */
	base=(__u32 *)(0x01c20c00+0x8c);
	SET_BITS(*(__u32 *)base,0,12,23);
	//enable the counter
	base=(__u32 *)(0x01c20c00+0x80);
	SET_BIT(*(__u32 *)base,0);
	return ;

#endif	
	
}

void other_Avsc_exit(void)
{
#if timer_debug

	__u32 *base;
	//disable the counter
	base=(__u32 *)(0x01c20c00+0x80);
	CLEAR_BIT(*(__u32 *)base,0);
	base=(__u32 *)(0x01c20c00+0x8c);
	SET_BITS(*(__u32 *)base,0,12,0x5db);	
	base=(__u32 *)(0x01c20000+0x144);
	CLEAR_BIT(*(__u32 *)base,31);
	//clear the counter
	base=(__u32 *)(0x01c20c00+0x84);
	*base=0;
	return ;
	
#endif	
	
}

void other_Avsc_start(void)
{
#if timer_debug

	__u32 *base;
	//get the counter
	base=(__u32 *)(0xf1c20c00+0x84);
    otherStartTime = *base;
	otherStartTime=otherStartTime<<1;
	return ;

#endif	
}

void other_Avsc_stop(char *s,int num)
{
#if timer_debug
	__u32 *base;
	//get the counter
	base=(__u32 *)(0xf1c20c00+0x84);
    otherFinishTime = *base;
	otherFinishTime=FinishTime<<1;
	
#endif
}

void other_Avsc_print()
{
#if timer_debug
    __u32 ElapsedTime;
	
    ElapsedTime = otherFinishTime - otherStartTime;
    eLIBs_printf("elapsed time [%d.",ElapsedTime/1000000);
    {
	    __u32 j;
	    __u32 precision = ElapsedTime % 1000000;
        for(j = 0; j < 6; j++) {
            precision *= 10;
            eLIBs_printf("%d", precision / 1000000);
            precision %= 1000000;
        }
        eLIBs_printf("]\n");
    }
	return ;
	
#endif
}




void Avsc_init(void)
{
#if timer_debug

	__u32 *base;
	base=(__u32 *)(0xf1c20000+0x144);
	SET_BIT(*(__u32 *)base,31);
    /* set counter prescale : source counter preacale depend on platform */
	base=(__u32 *)(0xf1c20c00+0x8c);
	SET_BITS(*(__u32 *)base,0,12,23);
	//enable the counter
	base=(__u32 *)(0xf1c20c00+0x80);
	SET_BIT(*(__u32 *)base,0);
	return ;

#endif	
	
}

void Avsc_exit(void)
{
#if timer_debug

	__u32 *base;
	//disable the counter
	base=(__u32 *)(0xf1c20c00+0x80);
	CLEAR_BIT(*(__u32 *)base,0);
	base=(__u32 *)(0xf1c20c00+0x8c);
	SET_BITS(*(__u32 *)base,0,12,0x5db);	
	base=(__u32 *)(0xf1c20000+0x144);
	CLEAR_BIT(*(__u32 *)base,31);
	//clear the counter
	base=(__u32 *)(0xf1c20c00+0x84);
	*base=0;
	return ;
	
#endif	
	
}

void Avsc_start(void)
{
#if timer_debug

	__u32 *base;
	//get the counter
	base=(__u32 *)(0xf1c20c00+0x84);
    StartTime = *base;
	StartTime=StartTime<<1;
	return ;

#endif	
}

void Avsc_stop(char *s,int num)
{
#if timer_debug
    __u32 ElapsedTime;
	__u32 *base;
	//get the counter
	base=(__u32 *)(0xf1c20c00+0x84);
    FinishTime = *base;
	FinishTime=FinishTime<<1;
	
    ElapsedTime = FinishTime - StartTime;
    eLIBs_printf("file is %s,line num is %d. elapsed time [%d.", s,num, ElapsedTime/1000000);
    {
	    __u32 j;
	    __u32 precision = ElapsedTime % 1000000;
        for(j = 0; j < 6; j++) {
            precision *= 10;
            eLIBs_printf("%d", precision / 1000000);
            precision %= 1000000;
        }
        eLIBs_printf("]\n");
    }
	return ;
	
#endif
}
