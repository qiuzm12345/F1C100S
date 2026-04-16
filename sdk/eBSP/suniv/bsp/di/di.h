//*****************************************************************************
//  All Winner Micro, All Right Reserved. 2006-2013 Copyright (c)
//
//  File name   :        di.h
//
//  Description :  de-interlacr registers and interface functions define
//     
//  History     :
//                2013/10/21      Vito       v0.1    Initial version for aw1663
//******************************************************************************
#ifndef __DI_H
#define __DI_H__

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////
//////						__di_reg_t                           /////////
//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////
typedef union
{
	__u32 dwval;
	struct
	{
		__u32 start             :  1 ;    // Default: 0x0; 
		__u32 res0              : 30 ;    // Default: ; 
		__u32 reset             :  1 ;    // Default: 0x0; 
	} bits;
} DI_CTRL_REG;

typedef union
{
	__u32 dwval;
	struct
	{
		__u32 int_en            :  1 ;    // Default: 0x0; 
		__u32 res0				: 31 ;    // Default: ;
	} bits;
} DI_INT_CTRL_REG;

typedef union
{
	__u32 dwval;
	struct
	{
		__u32 finish_sts        :  1 ;    // Default: 0x0; 
		__u32 res0				:  7 ;    // Default: ;
		__u32 busy		        :  1 ;    // Default: 0x0; 
		__u32 res1				:  7 ;    // Default: ;
		__u32 line_cnt	        : 10 ;    // Default: 0x0; 
		__u32 res2				:  6 ;    // Default: ;
	} bits;
} DI_STATUS_REG;

typedef union
{
	__u32 dwval;
	struct
	{
		__u32 width		        : 10 ;    // Default: 0x0; 
		__u32 res0				:  6 ;    // Default: ;
		__u32 height	        : 10 ;    // Default: 0x0; 
		__u32 res1				:  6 ;    // Default: ;
	} bits;
} DI_SIZE_REG;

typedef union
{
	__u32 dwval;
	struct
	{
		__u32 fmt		        :  2 ;    // Default: 0x0; (Input format 0:Non-tile-based, 1:Tile-based)
		__u32 res0				:  2 ;    // Default: ;
		__u32 ps_rev	        :  1 ;    // Default: 0x0; (Pixel sequence reversion enable: 0 disable, 1 enable)
		__u32 res1				: 27 ;    // Default: ;
	} bits;
} DI_FORMAT_REG;

typedef union
{
	__u32 dwval;
	struct
	{
		__u32 ls				: 16 ;    // Default: 0x0; 
		__u32 res0				: 16 ;    // Default: ;
	} bits;
} DI_LS_REG;

typedef union
{
	__u32 dwval;
	struct
	{
		__u32 addr		        : 31 ;    // Default: 0x0; 
	} bits;
} DI_ADD_REG;

typedef union
{
	__u32 dwval;
	struct
	{
		__u32 minlumath		    :  8 ;    // Default: 0x9; 
		__u32 avglumashifter	:  8 ;    // Default: 0x6;
		__u32 spatial_th2	    :  8 ;    // Default: 0xa; 
		__u32 chromadiffth		:  8 ;    // Default: 0x5;
	} bits;
} DI_PARA_REG;

typedef struct
{
	DI_CTRL_REG         ctrl   		;	//0x0000
	DI_INT_CTRL_REG		intr		;	//0x0004
	DI_STATUS_REG		status		;	//0x0008
	__u32				res0		;	//0x000c
	DI_SIZE_REG			size		;	//0x0010
	DI_FORMAT_REG		fmt			;	//0x0014
	__u32               res1[2]		;	//0x0018-1c
	DI_LS_REG			inls0		;	//0x0020
	DI_LS_REG			inls1		;	//0x0024
	DI_LS_REG			outls0		;	//0x0028
	DI_LS_REG			outls1		;	//0x002C
	DI_LS_REG			flagls		;	//0x0030
	__u32               res2[3]		;	//0x0034-3c
	DI_ADD_REG			curadd0		;	//0x0040
	DI_ADD_REG			curadd1		;	//0x0044
	__u32				res3[2]		;	//0x0048-4c
	DI_ADD_REG			preadd0		;	//0x0050
	DI_ADD_REG			preadd1		;	//0x0054
	__u32				res4[2]		;	//0x0058-5c
	DI_ADD_REG			outadd0		;	//0x0060
	DI_ADD_REG			outadd1		;	//0x0064
	__u32				res5[2]		;	//0x0068-6c
	DI_ADD_REG			flagadd		;	//0x0070
	__u32				res6[3]		;	//0x0074-7c
	DI_PARA_REG			para		;	//0x0080
}__di_reg_t;


#endif
