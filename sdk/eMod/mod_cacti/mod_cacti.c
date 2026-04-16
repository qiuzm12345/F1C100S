/*
*********************************************************************************************************
*											        eMOD
*						            the Easy Portable/Player Develop Kits
*									         mod_cacti sub-system 
*
*						        	(c) Copyright 2013-2016, Kingvan.Tong, China
*											 All Rights Reserved
*
* File    : mod_cacti.c
* By      : Kingvan.Tong
* Version : V1.00
* time    : 2014-07-09
*********************************************************************************************************
*/

#include "mod_cacti.h"

mod_cacti_t   cacti;

/*
****************************************************************************************************
*
*             CACTI_MInit
*
*  Description:
*       CACTI_MInit
*
*  Parameters:
*  
*  Return value:
*       EPDK_OK
*       EPDK_FAIL
****************************************************************************************************
*/    
__s32 CACTI_MInit(void)
{
	return EPDK_OK;
}
/*
****************************************************************************************************
*
*             CACTI_MExit
*
*  Description:
*       CACTI_MExit
*
*  Parameters:
*  
*  Return value:
*       EPDK_OK
*       EPDK_FAIL
****************************************************************************************************
*/
__s32 CACTI_MExit(void)
{
    return EPDK_OK;
}
/*
****************************************************************************************************
*
*             CACTI_MOpen
*
*  Description:
*       CACTI_MOpen
*
*  Parameters:
*  
*  Return value:
*       EPDK_OK
*       EPDK_FAIL
****************************************************************************************************
*/
__mp *CACTI_MOpen(__u32 mid, __u32 mod)
{
    cacti.used = 1;
    cacti.mid = mid;   
    
    mod_cacti_Init();
    
    return (__mp *)&cacti;
}
/*
****************************************************************************************************
*
*             CACTI_MClose
*
*  Description:
*       CACTI_MClose
*
*  Parameters:
*  
*  Return value:
*       EPDK_OK
*       EPDK_FAIL
****************************************************************************************************
*/
__s32 CACTI_MClose(__mp *mp)
{
    mod_cacti_Uninit();
	
    return EPDK_OK;
}
/*
****************************************************************************************************
*
*             CACTI_MRead
*
*  Description:
*       CACTI_MRead
*
*  Parameters:
*  
*  Return value:
*       EPDK_OK
*       EPDK_FAIL
****************************************************************************************************
*/
__u32 CACTI_MRead(void *pdata, __u32 size, __u32 n, __mp *mp)
{
    return size * n;
}
/*
****************************************************************************************************
*
*             CACTI_MWrite
*
*  Description:
*       CACTI_MWrite
*
*  Parameters:
*  
*  Return value:
*       EPDK_OK
*       EPDK_FAIL
****************************************************************************************************
*/
__u32 CACTI_MWrite(const void *pdata, __u32 size, __u32 n, __mp *mp)
{
    return size * n;
}
/*
****************************************************************************************************
*
*             CACTI_MIoctrl
*
*  Description:
*       CACTI_MIoctrl
*
*  Parameters:
*  
*  Return value:
*       EPDK_OK
*       EPDK_FAIL
****************************************************************************************************
*/
__s32 CACTI_MIoctrl(__mp *mp, __u32 cmd, __s32 aux, void *pbuffer)
{
	return EPDK_OK;
}    
