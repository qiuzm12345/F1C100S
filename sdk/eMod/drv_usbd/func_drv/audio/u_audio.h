/*
*************************************************************************************
*                         			      Melis
*					         USB Audio class function driver
*
*				        (c) Copyright 2006-2011, All winners Co,Ld.
*							       All Rights Reserved
*
* File Name 	: u_audio.h
*
* Author 		: javen
*
* Description 	: audio interface for usb
*
* History 		:
*      <author>    		<time>       	<version >    		<desc>
*       javen     	  2011-10-25           1.0          create this file
*
*************************************************************************************
*/
#ifndef  __U_AUDIO_H__
#define  __U_AUDIO_H__

//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------
#define  U_AUDIO_CHANNEL_NUM        2
#define  U_AUDIO_RATE_RANG          6
#define  U_AUDIO_WIDTH_RANG         3

struct audio_play{
	ES_FILE * h_audio;

	u32	channels;	/* 通道个数 */
};

struct audio_control{
	ES_FILE * h_audio;

	u32	rate[U_AUDIO_RATE_RANG];        /* 采样频率 */
	u32	width[U_AUDIO_WIDTH_RANG];      /* 位宽 */

    u8  mute_current;                   /* flag. 当前的静音状态 */

	u16	volume_max;                     /* 最大音量 */
	u16 volume_min;                     /* 最小音量 */
	u16 volume_current;                 /* 当前音量 */
	u16 volume_resolution;              /* 音量调整步调 */

	u32	sampling_frequency_max;         /* 采样率 */
	u32 sampling_frequency_min;
	u32 sampling_frequency_current;
	u32 sampling_frequency_resolution;

    /* 待处理 */
    u8  mute_unprocess;
	u16 volume_unprocess;
	u32 sampling_frequency_unprocess;

};

//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------
struct u_audio{
	//struct uac_dev uac_dev;

	/* ALSA sound device interfaces */
	struct audio_control control;
	struct audio_play play;
};


//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------

u32 u_audio_get_play_channels(struct u_audio *audio);
u32 u_audio_get_play_rate(struct u_audio *audio);
s32 u_audio_get_volume(struct u_audio *audio);
s32 u_audio_set_volume(struct u_audio *audio, u32 volume);
s32 u_audio_set_mute(struct u_audio *audio, u32 mute);
u32 u_audio_query_mute(struct u_audio *audio);
u32 u_audio_get_sampling_frequency(struct u_audio *audio);
s32 u_audio_set_sampling_frequency(struct u_audio *audio, u32 SampleFreq);
s32 u_audio_start(struct u_audio *audio);
s32 u_audio_stop(struct u_audio *audio);
s32 u_audio_pause(struct u_audio *audio);
s32 u_audio_continue(struct u_audio *audio);
s32 u_audio_play(struct u_audio *audio, void *buffer, u32 buffer_size);
s32 u_audio_init(struct u_audio *audio);
s32 u_audio_exit(struct u_audio *audio);


#endif   //__U_AUDIO_H__

