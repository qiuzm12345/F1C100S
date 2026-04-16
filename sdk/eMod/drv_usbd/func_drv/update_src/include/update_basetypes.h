
#ifndef	_UPDATE_BASETYPE_H_
#define	_UPDATE_BASETYPE_H_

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


#define set_bit( x, y )      ( (x) |=  ( 1U << (y) ) )
#define clear_bit( x, y )    ( (x) &= ~( 1U << (y) ) )
#define reverse_bit( x, y )  ( (x) ^=  ( 1U << (y) ) )
#define test_bit( x, y )     ( (x)  &  ( 1U << (y) ) )

#define min( x, y )          ( (x) < (y) ? (x) : (y) )
#define max( x, y )          ( (x) > (y) ? (x) : (y) )

#define readb(reg)	(*(volatile unsigned char *)(reg))
#define readw(reg)	(*(volatile unsigned short *)(reg))
#define readl(reg)	(*(volatile unsigned long *)(reg))

#define writeb(value,reg)	(*(volatile unsigned char *)(reg) = (value))
#define writew(value,reg)	(*(volatile unsigned short *)(reg) = (value))
#define writel(value,reg)	(*(volatile unsigned long *)(reg) = (value))


#endif
