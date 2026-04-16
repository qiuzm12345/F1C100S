/*
*************************************************************************************
*                         			      Melis
*					         USB Audio class function driver
*
*				        (c) Copyright 2006-2011, All winners Co,Ld.
*							       All Rights Reserved
*
* File Name 	: uac.h
*
* Author 		: javen
*
* Description 	: USB Audio definitions
*
* History 		:
*      <author>    		<time>       	<version >    		<desc>
*       javen     	  2011-10-25           1.0          create this file
*
*************************************************************************************
*/

#ifndef  __UAC_H__
#define  __UAC_H__

s32 uac_init(void);
s32 uac_exit(void);
s32 uac_ioctrl(__s32 cmd, __s32 aux, void *pbuffer);

#endif   //__UAC_H__

