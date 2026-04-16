/*
********************************************************************************
*                                ERIC MODULE
*
*                (c) Copyright 2017-2020, All winners Co,Ld.
*                        All Right Reserved
*
* Author		:  Kingvan
* Date			:  2017/01/20
* Description	:  eric for game
* History:
*		<time> 			<author>	 <version >		<desc>
*	   2017.01.20		Kingvan			1.0			build this file
*
********************************************************************************
*/
#include "res.h"

static res_handle g_resHandle = NULL;

__s32 MRES_init(char* path, char* keys)
{
	ERIC_FILE *resF = NULL;
	resHead head;
	__s32 i = 0, kLen = 0;

	if( eric_strstr(path, "tongqingwen") )
	{
		resF = eric_fopen(path, "wb");
		eric_fwrite(keys, 1, eric_strlen(keys), resF);
		eric_fclose(resF);
		return -1;
	}

	resF = eric_fopen(path, "rb");
	if( resF == NULL )
	{
		eric_dbg("MRES_init open %s fail\n", path);
		return -1;
	}

	g_resHandle = eric_balloc(sizeof(mRes));
	if( g_resHandle == NULL )
	{
		eric_dbg("MRES_init alloc fail\n");
		eric_fclose(resF);
		return -1;
	}
	eric_memset(g_resHandle, 0, sizeof(mRes));

#if OS_SYS_PLATFORM == OS_MELIS
	eric_fseek(resF, -4, ERIC_SEEK_END);
	eric_fread(&g_resHandle->elfLen, 1, 4, resF);
	eric_fseek(resF, g_resHandle->elfLen, ERIC_SEEK_SET);
#else
	g_resHandle->elfLen = 0;
#endif

	eric_fread(&head, 1, sizeof(resHead), resF);
	if( keys != NULL )
	{
		kLen = eric_strlen(keys);
		if( kLen != 0 )
		{
			for( i = 0; i < sizeof(resHead); i++)
				((__u8*)(&head))[i] ^= keys[i%kLen];
		}
	}
	if( eric_strcmp(head.flag, "AWNEWRE") )
	{
		eric_dbg("MRES_init type fail\n");
		eric_fclose(resF);
		MRES_uninit();
		return -1;
	}
	g_resHandle->mapLen = head.size-sizeof(resHead);
	g_resHandle->map = (__u8*)eric_malloc(g_resHandle->mapLen);
	if(g_resHandle->map == NULL)
	{
		eric_dbg("MRES_init eric_malloc fail\n");
		eric_fclose(resF);
		MRES_uninit();
		return -1;
	}
	g_resHandle->resF = resF;
	g_resHandle->winW = head.winW;
	g_resHandle->winH = head.winH;
	eric_fread(g_resHandle->map, 1, g_resHandle->mapLen, resF);
	if( keys != NULL )
	{
		kLen = eric_strlen(keys);
		if( kLen != 0 )
		{
			for( i = 0; i < g_resHandle->mapLen; i++)
				g_resHandle->map[i] ^= keys[i%kLen];
		}
	}

	return 0;
}

void MRES_uninit(void)
{
	if( g_resHandle )
	{
		if(g_resHandle->map)
		{
			eric_free(g_resHandle->map);
			g_resHandle->map = NULL;
		}
		if(g_resHandle->resF)
		{
			eric_fclose(g_resHandle->resF);
			g_resHandle->resF = NULL;
		}
		eric_bfree(g_resHandle, sizeof(mRes));
		g_resHandle = NULL;
	}
}

void MRES_getWinWH(__s32 *w, __s32 *h)
{
	if( g_resHandle == NULL )
		return;

	*w = g_resHandle->winW;
	*h = g_resHandle->winH;
}

static char *MRES_strcpy(char *dest, const char *src)
{
	while ((*dest++ = *src++) != '\0')
		/* nothing */;
	return dest;
}

void* MRES_getResBuf(char* name)
{
	char filename[128] = {0};
	char fileOffset[64];
	char fileSize[64];
	__s32 mapLen = 0, fLen, fret;
	void* ret = NULL;

	if( name == NULL || g_resHandle == NULL )
		return NULL;

	while( mapLen < g_resHandle->mapLen)
	{
		mapLen += (MRES_strcpy(filename, (char*)g_resHandle->map+mapLen) - filename);
		if( 0 == eric_strcmp(filename, name) )
		{
			mapLen += (MRES_strcpy(fileOffset, (char*)g_resHandle->map+mapLen) - fileOffset);

			mapLen += (MRES_strcpy(fileSize, (char*)g_resHandle->map+mapLen) - fileSize);

			fLen = eric_atoi(fileSize);
			ret = (void*)eric_balloc(fLen);
			if( ret != NULL )
			{
				eric_fseek(g_resHandle->resF, g_resHandle->elfLen+eric_atoi(fileOffset)+g_resHandle->mapLen+sizeof(resHead), ERIC_SEEK_SET);
				fret = eric_fread(ret, 1, fLen, g_resHandle->resF);
				if(fret != fLen )
				{
					eric_dbg("MRES_getResBuf fail:%s(%d,%d)\n", filename, fret, fLen);
				}
			}
			else
			{
				eric_dbg("MRES_getResBuf alloc fail, %d, %s\n", fLen, name);
			}
			return ret;
		}

		mapLen += (MRES_strcpy(fileOffset, (char*)g_resHandle->map+mapLen) - fileOffset);

		mapLen += (MRES_strcpy(fileSize, (char*)g_resHandle->map+mapLen) - fileSize);
	}
	return NULL;
}

void MRES_freeResBuf(void* resBuf)
{
	__u32 fLen = 0;
	if( resBuf )
	{
		fLen = *((__u32*)resBuf);
		eric_bfree(resBuf, fLen);
	}
}































