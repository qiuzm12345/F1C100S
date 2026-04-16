/*
********************************************************************************
*                                CACTI MODULE
*
*                (c) Copyright 2014-2018, All winners Co,Ld.
*                        All Right Reserved
*
*
* Author		:  Kingvan
*
* Date			:  2014/08/05
*
* Description	:  config lwip for melis
*
* Others		:  NULL
*
* History:
*		<time> 			<author>	 <version >		<desc>
*	   2015.06.16		Kingvan			1.0			build this file
*
********************************************************************************
*/
#include "cacti_private.h"
#include "cacti/cacti_i.h"

static __krnl_event_t *g_cacti_sem = NULL;
__u8 g_isstopGet = 0;
__u8 g_isstopFilenet = 0;
__u8 g_iskeyOpen = 0;
#if 0
static cacti_socket_info* g_socket_info = NULL;
static __s32 g_socket_info_used = 0;
#endif

void cacti_lock(void)
{
   // __u8  err;
//
	//esKRNL_SemPend(g_cacti_sem, 0, &err);
	//if( OS_NO_ERR != err )
	//	CACTI_ERR_DEBUG("[CACTI]:cacti lock err!, %d\n", err);
}

void cacti_unlock(void)
{
	//__u8  err;
//
	//err = esKRNL_SemPost(g_cacti_sem);
	//if( OS_NO_ERR != err )
	//	CACTI_ERR_DEBUG("[CACTI]:cacti unlock err!, %d\n", err);
}

cacti_socket_info* cacti_alloc_socket_info(void)
{
#if 0
	if( g_socket_info_used == 1 )
	{
		CACTI_ERR_DEBUG("[CACTI]:cacti_alloc_socket_info, g_socket_info_used == 1 !\n");
		return NULL;;
	}
	if( g_socket_info != NULL )
	{
		eLIBs_memset(g_socket_info, 0, sizeof(cacti_socket_info));
		g_socket_info_used = 1;
	}
	return g_socket_info;
#else
	cacti_socket_info* ret;

	ret = malloc( sizeof(cacti_socket_info) );
	if( ret != NULL )
	{
		eLIBs_memset(ret, 0, sizeof(cacti_socket_info));

		ret->fwlan = eLIBs_fopen("b:\\RTL8188EU\\WLAN_2", "r+");
		//__log("open WLAN_2:%x\n", ret->fwlan);
	}

	return ret;
#endif
}

void cacti_free_socket_info( cacti_socket_info* info)
{
#if 0
	if( g_socket_info != info )
	{
		CACTI_ERR_DEBUG("[CACTI]:cacti_free_socket_info, %x!=%x\n", g_socket_info, info);
	}
	if( g_socket_info_used == 0 )
	{
		CACTI_ERR_DEBUG("[CACTI]:cacti_free_socket_info, logic err!\n");
	}
	g_socket_info_used = 0;

	return;
#else

	if( info != NULL )
	{
		if( info->fwlan )
		{
			//__log("close WLAN_2:%x\n", info->fwlan);
			eLIBs_fclose(info->fwlan);
		}
		free(info);
	}
#endif
}

void mod_cacti_Init()
{
	__log("mod_cacti_Init\n");
	g_isstopGet = 0;
	g_isstopFilenet = 0;

	g_cacti_sem = esKRNL_SemCreate(1);
	if( g_cacti_sem == NULL )
	{
		__log("esKRNL_SemCreate fail\n");
		return;
	}
#if 0
	g_socket_info = malloc( sizeof(cacti_socket_info) );
	if( g_socket_info == NULL )
	{
		CACTI_ERR_DEBUG("mod_cacti_Init malloc fail\n");
		return;
	}

	g_socket_info_used = 0;

	g_socket_info->fwlan = eLIBs_fopen("b:\\RTL8188EU\\WLAN_2", "r+");
#endif

}


void mod_cacti_Uninit(void)
{
	__u8 err;

	__log("mod_cacti_Uninit\n");

	if( g_cacti_sem != NULL)
	{
		esKRNL_SemDel(g_cacti_sem, OS_DEL_ALWAYS, &err);
		g_cacti_sem = NULL;
	}

#if 0
	if( g_socket_info->fwlan ) eLIBs_fclose(g_socket_info->fwlan);

	if( g_socket_info != NULL )
	{
		free(g_socket_info);
		g_socket_info = NULL;
	}
#endif
}




