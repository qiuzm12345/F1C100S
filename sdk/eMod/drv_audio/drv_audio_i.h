/*
********************************************************************************
*                                                    Melis
*                                    the Easy Portable/Player Develop Kits
*
*                                     (c) Copyright 2008-2009, Kevin China
*                                             				All Rights Reserved
*
* File    : drv_audio_i.h
* By      : Sam.Wu
* Version : V1.00
* Date    : 2010/12/12 14:23 
* Description :  common dependent declarations for the project drv_audio
* Update   :  date      author      version     notes    
********************************************************************************
*/
#ifndef _DRV_AUDIO_I_H_
#define _DRV_AUDIO_I_H_

#include "epdk.h"

typedef __s32  (*audio_callback)(void *buff);

#include "audio_bsp.h"

#define DEFAULT_PLAY_VOLUME     (15)
#define DEFAULT_REC_VOLUME      (15)

#define AUDIO_MAX_CALLBACK_COUNT (16)


#define DISABLE_OS_TASK_SWITCH()        esKRNL_SchedLock()
#define ENABLE_OS_TASK_SWITCH()         esKRNL_SchedUnlock()

#define AUDIO_DEV_DMA_HALF_INT      (1<<0)      //audio play dma half interrupt
#define AUDIO_DEV_DMA_END_INT       (1<<1)      //audio play dma end interrupt

#define AUDIO_DEV_DMA_HALF_ISR      (1<<0)      //audio play dma half isr flag
#define AUDIO_DEV_DMA_END_ISR       (1<<1)      //audio play dma end isr flag


typedef enum __AUDIO_USR_MSG_TYPE
{
    AUDIO_USR_MSG_NONE = 0,     //none message

    AUDIO_USR_MSG_START,        //user start audio device
    AUDIO_USR_MSG_STOP,         //user stop audio device
    AUDIO_USR_MSG_PAUS,         //user pause audio device
    AUDIO_USR_MSG_CONTI,        //user continue device

    AUDIO_USR_MSG_FLUSH_BUF,    //user flush audio data in buffer
    AUDIO_USR_MSG_SWITCH_IF,        //switch audio hardware interface
    AUDIO_USR_MSG_SWITCH_IF_DONE,   //switch audio hardware interface done
    AUDIO_USR_MSG_ADJUST_VOLUME,    //adjust audio device volume
    AUDIO_USR_MSG_RESTORE_FS,       //restore sample rate

    AUDIO_USR_MSG_SET_CHAN_STEREO,  //set audio channel mode to stereo
    AUDIO_USR_MSG_SET_CHAN_LEFT,    //set audio channel mode to left
    AUDIO_USR_MSG_SET_CHAN_RIGHT,   //set audio channel mode to right
    AUDIO_USR_MSG_GET_CHAN_MODE,    //get current audio channel mode

    AUDIO_USR_MSG_

} __audio_usr_msg_type_t;


typedef enum __AUDIO_DEV_DMA_STAT
{
    AUDIO_DEV_DMA_IDLE = 0,
    AUDIO_DEV_DMA_RUN,

    AUDIO_DEV_DMA_

} __audio_dev_dma_stat_t;

typedef enum __AUDIO_DEV_DMA_WORKMODE
{
    DMA_WORKMODE_NONE = 0,
    DMA_WORKMODE_UNLOOP,
    DMA_WORKMODE_LOOP,

    DMA_WORKMODE_

} __audio_dev_dma_workmode_t;

typedef enum __AUDIO_DEV_STAT
{
    AUDIO_DEV_STAT_IDLE = 0,
    AUDIO_DEV_STAT_RUN,
    AUDIO_DEV_STAT_PAUS,

    AUDIO_DEV_STAT_

} __audio_dev_stat_t;


typedef struct __AUDIO_DEV_DMA_PARA
{
    __u32           hDma;           //dma handle, request from dma driver
    __hdle          hDramUsrHdl;    //dram user handle, for access dram
    //__u32           uDmaIntNo;      //dma interrupt number
    __u8            status;         //dma status
    __u8            uWorkMode;      //dma work mode, loop or unloop
    __u8*           pBuf;           //dma cache
    __u32           uBufSize;       //dma cache size

    __u8            *next_data;     //next transfer buffer
    __u32           next_data_size; //next transfer data size

} __audio_dev_dma_para_t;



typedef struct __AUDIO_DRV
{
    __u32       mod_id;//first field must be a mod id to be a Melis module
    __u32       used;
    __u32       boardver;
    __u32       devIF;//CODEC/IIS/SPDIF
    __s32       rawdata_used;     //audio spidf模式下，RAWDATA是否有被使用过

    __u32       playvolume;
    __u32       recvolume;

    __u8        device_flag;
    __u8        hw_init_flag;

    __hdle      ctrl_dev_hdl;
    __hdle      play_dev_hdl;
    __hdle      play0_dev_hdl;
    __hdle      rec_dev_hdl;
    __hdle      fm_dev_hdl;

    audio_callback  audio_ctrl_callback[AUDIO_MAX_CALLBACK_COUNT];

    __dev_devop_t   ctrl_dev_entry;   //HDMI device operation entry
    __dev_devop_t   play_dev_entry;   //audio play device operation entry--Player
    __dev_devop_t   rec_dev_entry;    //audio recored device operation entry--Recorder
    __dev_devop_t   fm_dev_entry;     //FM device operation entry

    __u8        recUsrMode;

    __s32       mute_flag;//0: not mute, 1:mute default 0, avoid output any data when mute

}__drv_audio_t;

extern __drv_audio_t*   g_drvAudio ;

#endif //#ifndef _DRV_AUDIO_I_H_


