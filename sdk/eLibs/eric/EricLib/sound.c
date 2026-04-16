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
#include "layer.h"
#if OS_SYS_PLATFORM == OS_WINDOWS
#include <SDL.h>
#elif OS_SYS_PLATFORM == OS_MELIS
static ES_FILE* 			dac_file = NULL;
static __s16* g_pcmbuf = NULL;
#endif


static pmspu g_sounds = NULL; 

static void MSPU_SoundCallback(void *data, __u8 *stream, __s32 len)
{
	__s32 si = 0, pi = 0;
	__s32 pcm = 0;
	__s16 *destPCM;
	__s32 destPCMLen;
		
	if( g_sounds->num == 0 )
		return;
	
	for( si = 0; si < g_sounds->num; si++ )
	{
		g_sounds->sounds[si]->curIndex_temp = g_sounds->sounds[si]->curIndex;
		g_sounds->sounds[si]->play_temp = g_sounds->sounds[si]->play;
	}

	destPCM = (__s16 *)stream;
	destPCMLen = len/2;
	for( pi = 0; pi < destPCMLen; pi++ )
	{
		pcm = 0;
		for( si = 0; si < g_sounds->num; si++ )
		{
			if( g_sounds->sounds[si]->play )
			{
				pcm += g_sounds->sounds[si]->sBuf[g_sounds->sounds[si]->curIndex++];
				if( g_sounds->sounds[si]->curIndex >= g_sounds->sounds[si]->size )
				{
					if( g_sounds->sounds[si]->loop )
						g_sounds->sounds[si]->curIndex = 0;
					else
						g_sounds->sounds[si]->play = 0;
				}
			}
		}
		destPCM[pi] = pcm/g_sounds->num;
	}
}

static void MSPU_SoundsReset(__s32 len)
{
	__s32 si = 0;
	__s32 destPCMLen;

	if( g_sounds->num == 0 )
		return;

	for( si = 0; si < g_sounds->num; si++ )
	{
		g_sounds->sounds[si]->curIndex = g_sounds->sounds[si]->curIndex_temp;
		g_sounds->sounds[si]->play = g_sounds->sounds[si]->play_temp;
	}

	destPCMLen = len/2;
	for( si = 0; si < g_sounds->num; si++ )
	{
		if( g_sounds->sounds[si]->play )
		{
			g_sounds->sounds[si]->curIndex += destPCMLen;
			if( g_sounds->sounds[si]->curIndex >= g_sounds->sounds[si]->size )
			{
				if( g_sounds->sounds[si]->loop )
					g_sounds->sounds[si]->curIndex = g_sounds->sounds[si]->curIndex%g_sounds->sounds[si]->size;
				else
					g_sounds->sounds[si]->play = 0;
			}
		}
	}
}

static __s32 MSPU_RegSound(sound_handle handle)
{
	sound_handle sounds[MSPU_SOUND_MAX] = {0};
	__s32 i = 0, i_temp = 0;

	if( g_sounds == NULL )
	{
		eric_dbg("MSPU_RegSound fail, g_sounds == NULL\n");
		return -1;
	}

	for( i = 0; i < MSPU_SOUND_MAX; i++ )
	{
		if( g_sounds->sounds[i] )
		{
			sounds[i_temp] = g_sounds->sounds[i];
			i_temp++;
		}
	}
	if( i_temp == MSPU_SOUND_MAX )
	{
		eric_dbg("MSPU_RegSound fail, sounds over %d\n", MSPU_SOUND_MAX);
		return -1;
	}
	sounds[i_temp] = handle;

	eric_memcpy(g_sounds->sounds, sounds, sizeof(sound_handle)*MSPU_SOUND_MAX);
	g_sounds->num = i_temp+1;

	return i_temp;
}

static void MSPU_UnregSound(sound_handle handle)
{
	sound_handle sounds[MSPU_SOUND_MAX] = {0};
	__s32 i = 0, i_temp = 0;

	if( g_sounds == NULL )
	{
		eric_dbg("MSPU_UnregSound fail, g_sounds == NULL\n");
		return;
	}

	for( i = 0; i < MSPU_SOUND_MAX; i++ )
	{
		if( g_sounds->sounds[i] && g_sounds->sounds[i] != handle )
		{
			sounds[i_temp] = g_sounds->sounds[i];
			i_temp++;
		}
	}

	eric_memcpy(g_sounds->sounds, sounds, sizeof(sound_handle)*MSPU_SOUND_MAX);
	g_sounds->num = i_temp;
}

__s32 MSPU_SoundInit(void)
{	
#if OS_SYS_PLATFORM == OS_WINDOWS
	SDL_AudioSpec audio;
#elif OS_SYS_PLATFORM == OS_MELIS
	__audio_dev_para_t	adev_para;
#endif

	g_sounds =(pmspu) eric_balloc(sizeof(mspu));
	if( g_sounds == NULL )
	{
		eric_dbg("MSPU_SoundInit eric_balloc fail\n");
		return -1;
	}
	eric_memset(g_sounds, 0, sizeof(mspu));

#if OS_SYS_PLATFORM == OS_WINDOWS
	audio.freq = 22050;
	audio.format = AUDIO_S16SYS;
	audio.channels = 2;
	audio.samples = 22050 / 60;
	audio.callback = MSPU_SoundCallback;
	audio.userdata = NULL;

	if(SDL_OpenAudio(&audio, NULL))
	{
		eric_dbg("Failed to open audio: %s\n", SDL_GetError());
		eric_bfree(g_sounds, sizeof(mspu));
		g_sounds = NULL;
		return -1;
	}

	SDL_PauseAudio(0);
#elif OS_SYS_PLATFORM == OS_MELIS

	g_pcmbuf = (__s16*)eric_malloc(((1*22050)*2*2)/2/*OS_GetHZ()*/);
	if(g_pcmbuf == NULL)
	{
		eric_dbg("MSPU_SoundInit() eric_malloc fail!\n");
		eric_bfree(g_sounds, sizeof(mspu));
		g_sounds = NULL;
		return -1;
	}
	eric_memset(g_pcmbuf, 0, ((1*22050)*2*2)/2/*OS_GetHZ()*/);

	dac_file = eLIBs_fopen("b:\\AUDIO\\PLAY0", "r+");
	if(!(dac_file))
	{
		eric_dbg("MSPU_SoundInit() fail!\n");
		eric_bfree(g_sounds, sizeof(mspu));
		g_sounds = NULL;
		eric_free(g_pcmbuf);
		g_pcmbuf = NULL;
		return -1;
	}

	adev_para.chn = 2;//音频通道数
	adev_para.bps = 16;//音频采样点位宽
	adev_para.fs = 22050;//音频采样频率
	eLIBs_fioctrl(dac_file, AUDIO_DEV_CMD_SET_PARA, 0, (void *)&adev_para);

	//register audio play master mode
	eLIBs_fioctrl(dac_file, AUDIO_DEV_CMD_REG_USERMODE, AUDIO_PLAY_USR_NONE, 0);
	eLIBs_fioctrl(dac_file, AUDIO_DEV_CMD_SET_PLAYMODE, AUDIO_DEV_SPDIF_RAWDATAPLAY, 0);
	eLIBs_fioctrl(dac_file, AUDIO_DEV_CMD_FLUSH_BUF, 0, 0);
	eLIBs_fioctrl(dac_file, AUDIO_DEV_CMD_START, 0, 0);

	//eLIBs_fioctrl(dac_file, AUDIO_DEV_CMD_SET_VOLUME, 25, (void*)AUDIO_DEV_PLAY);//demo
#endif
	
	return 0;
}

void MSPU_SoundUninit(void)
{
	if( g_sounds )
	{
#if OS_SYS_PLATFORM == OS_WINDOWS
		SDL_CloseAudio();
#elif OS_SYS_PLATFORM == OS_MELIS
	    if(dac_file)
	    {
	    	eLIBs_fioctrl(dac_file, AUDIO_DEV_CMD_STOP, 0, 0);
	        eLIBs_fclose(dac_file);
	        dac_file = 0;
	    }
		eric_free(g_pcmbuf);
		g_pcmbuf = NULL;
#endif
		eric_bfree(g_sounds, sizeof(mspu));
		g_sounds = NULL;
	}
}

sound_handle MSPU_CreateSound(char* sName)
{
	mspu_sound* handle = NULL;
	mspu_sound_type *sndT;
	__u8* sBuf;

	sBuf = (__u8*)MRES_getResBuf(sName);

	if( sBuf == NULL )
	{
		eric_dbg("MSPU_CreateSound fail sBuf == NULL\n");
		return NULL;
	}
	
	sndT = (mspu_sound_type*)sBuf;

	handle = (mspu_sound*)eric_balloc(sizeof(mspu_sound));
	if( handle == NULL )
	{
		eric_dbg("MSPU_CreateSound eric_balloc fail 1\n");
		MRES_freeResBuf(sBuf);
		return NULL;
	}
	eric_memset(handle, 0, sizeof(mspu_sound));
	
	handle->sBuf = (__s16*)(sBuf+sizeof(mspu_sound_type));
	handle->size = (sndT->size-4)/2;
	handle->play = 0;
	handle->curIndex = 0;
	handle->loop = 0;
	handle->clone = 0;

	if( -1 == MSPU_RegSound(handle) )
	{
		MRES_freeResBuf(sBuf);
		eric_bfree(handle, sizeof(mspu_sound));
		return NULL;
	}

	return handle;
}

sound_handle MSPU_CloneSound(sound_handle cloneSnd)
{
	mspu_sound* handle = NULL;

	if( cloneSnd == NULL )
		return NULL;
	
	handle = (mspu_sound*)eric_balloc(sizeof(mspu_sound));
	if( handle == NULL )
	{
		eric_dbg("MSPU_CreateSound eric_balloc fail 1\n");
		return NULL;
	}
	eric_memset(handle, 0, sizeof(mspu_sound));

	handle->sBuf = cloneSnd->sBuf;
	handle->size = cloneSnd->size;
	handle->play = 0;
	handle->curIndex = 0;
	handle->loop = 0;
	handle->clone = 1;

	if( -1 == MSPU_RegSound(handle) )
	{
		eric_bfree(handle, sizeof(mspu_sound));
		return NULL;
	}

	return handle;
}

void MSPU_DestorySound(sound_handle handle)
{
	if( handle )
	{
		MSPU_UnregSound(handle);
		if( handle->clone == 0 )
			MRES_freeResBuf(((__u8*)handle->sBuf)-sizeof(mspu_sound_type));
		eric_bfree(handle, sizeof(mspu_sound));
	}
}

void MSPU_SoundPlay(sound_handle handle, __s32 isLoop)
{
	if( handle )
	{
		handle->curIndex = 0;
		handle->loop = isLoop;
		handle->play = 1;
	}
}

void MSPU_SoundStop(sound_handle handle)
{
	if( handle )
	{
		handle->play = 0;
		handle->curIndex = 0;
		handle->loop = 0;
	}
}

void MSPU_PlayAudio(void)
{
#if OS_SYS_PLATFORM == OS_MELIS
	int pcmwrite = 0;
	int pcmleft;
	__s16 *pcmptr;
	
	pcmptr = g_pcmbuf;
	pcmleft = ((1*22050)*2*2)/2/*OS_GetHZ()*/;
	MSPU_SoundCallback(NULL, (__u8*)pcmptr, pcmleft);
	pcmwrite = eLIBs_fioctrl(dac_file, AUDIO_DEV_CMD_WRITE_DATA, pcmleft, pcmptr);
	if(pcmleft != pcmwrite)
	{
		MSPU_SoundsReset(pcmwrite);
	}
#endif
}


