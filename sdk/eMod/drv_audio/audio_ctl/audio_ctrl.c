/*
*********************************************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*                                             audio driver Module
*
*                                    (c) Copyright 2008-2009, kevin China
*                                             All Rights Reserved
*
* File    : audio_ctrl.c
* By      : kevin
* Version : V1.0
* Date    : 2009-4-7 14:51
*********************************************************************************************************
*/
#include "audio_ctrl_i.h"
#include "audio_inc\audio_play.h"
#include "audio_inc\audio_record.h"


__audio_ctrl_dev_t          *g_pCtrlDev;

static __audio_ctrl_dev_t   _ctrlDev;



static __s32 _do_with_IO_cmd_CHANGE_IF(__s32 AUDIO_IF ) 
{



    switch(AUDIO_IF)
    {
    case AUDIO_DEV_IF_NONE:
    case AUDIO_DEV_IF_CODEC:
    case AUDIO_DEV_IF_IIS:
    case AUDIO_DEV_IF_SPDIF:
        {



		
            if(g_drvAudio->rawdata_used)
            {
                __msg("SPDIF RAWDATA is used by someone, can't change if\n");

                return EPDK_FAIL;
            }


	    
            //if(g_pCtrlDev->interface != AUDIO_IF)
            {
                //send message to audio sub-devices, wait sub-device hangup
                if((g_drvAudio->device_flag & AUDIO_BSP_DEV_TYPE_PLAY)||(g_drvAudio->device_flag & AUDIO_BSP_DEV_TYPE_FM))
                {
                	eLIBs_printf("chance audio driver interface begain....\n");
                    AUDIO_PLAY_SendMsg((void *)AUDIO_USR_MSG_SWITCH_IF);
                }
                if(g_drvAudio->device_flag & AUDIO_BSP_DEV_TYPE_REC)
                {
                    AUDIO_REC_SendMsg((void *)AUDIO_USR_MSG_SWITCH_IF);
                }
                //delay 1 tick to wait audio sub-device response
                esKRNL_TimeDly(1);


                if(AUDIO_PHY_SwitchInterface(AUDIO_IF) != EPDK_OK)
                {
                    __wrn("switch audio interface failed!\n");
                    return EPDK_FAIL;
                }


                eLIBs_printf("Succeed to switch interface to %d!\n", AUDIO_IF);
                g_pCtrlDev->interface = AUDIO_IF;
                g_drvAudio->devIF = AUDIO_IF;

                //send message to audio sub-devices, wake up device
                if((g_drvAudio->device_flag & AUDIO_BSP_DEV_TYPE_PLAY)||(g_drvAudio->device_flag & AUDIO_BSP_DEV_TYPE_FM))
                {
				    eLIBs_printf("device_flag end....\n");
                    AUDIO_PLAY_SendMsg((void *)AUDIO_USR_MSG_SWITCH_IF_DONE);
                }
                if(g_drvAudio->device_flag & AUDIO_BSP_DEV_TYPE_REC)
                {
                    AUDIO_REC_SendMsg((void *)AUDIO_USR_MSG_SWITCH_IF_DONE);
                }
               
            }

            break;
        }

    default:
        {
            __wrn("Failed to change to Undefined interface %d !\n", AUDIO_IF);
            return EPDK_FAIL;
        }
    }

    return EPDK_OK;
}

static __s32 _do_with_IO_cmd_SET_VOLUME( const __s32 volume, const __u32 audioDevType) 
{

    if((volume<AUDIO_DEVICE_VOLUME_MIN) || (volume>AUDIO_DEVICE_VOLUME_MAX))
    {
        __msg("user volume [%d] is out of range[%d,%d]!\n", volume, AUDIO_DEVICE_VOLUME_MIN, AUDIO_DEVICE_VOLUME_MAX);
        if(AUDIO_DEV_REC == audioDevType)
        {
            return g_drvAudio->recvolume;
        }
        else
        {
            return g_drvAudio->playvolume;
        }
    }

    if(AUDIO_DEV_REC == audioDevType)
    {
        //set audio record volume
         if(AUDIO_PHY_SetVolume(AUDIO_BSP_DEV_TYPE_REC, volume) != EPDK_OK)
         {
             return g_drvAudio->recvolume;
         }
         g_drvAudio->recvolume = volume;
         __inf("Set audio record volume(%d)\n", volume);
 
         //send message to other device that volume has been set
         if(g_drvAudio->device_flag & AUDIO_BSP_DEV_TYPE_REC)
         {
             AUDIO_REC_SendMsg((void *)AUDIO_USR_MSG_ADJUST_VOLUME);
         }
 
         return g_drvAudio->recvolume;
    }
    else
    {
        //set audio play volume
        if(AUDIO_PHY_SetVolume(AUDIO_BSP_DEV_TYPE_PLAY, volume) != EPDK_OK)
        {
            return g_drvAudio->playvolume;
        }
        g_drvAudio->playvolume = volume;
        DebugPrintf("Set audio play volume(%d)\n", volume);

        //send message to other device that volume has been set
        if(g_drvAudio->device_flag & AUDIO_BSP_DEV_TYPE_PLAY)
        {
            AUDIO_PLAY_SendMsg((void *)AUDIO_USR_MSG_ADJUST_VOLUME);
        }

        return g_drvAudio->playvolume;
    }
}

static __s32 _do_with_IO_cmd_GET_VOLUME( const __u32 audioDevType ) 
{
    __s32 curVolume = 0;

    curVolume = AUDIO_PHY_GetVolume(audioDevType);
    
    __msg("Get audio play volume(%d)\n", curVolume);
    return curVolume;
}

static __s32 _do_with_IO_cmd_SET_CHANNEL_MODE(const __audio_dev_chan_mode_t channelMode) 
{
    void*       msg         = NULL;

    __inf("Set audio channel mode!\n");
    if (!(g_drvAudio->device_flag & AUDIO_BSP_DEV_TYPE_PLAY)){
        __msg("only the player can change channel mode!!\n");
        return EPDK_FAIL;
    }
    switch(channelMode)
    {
    case AUDIO_DEV_CHANNEL_STEREO:
        msg = (void*)AUDIO_USR_MSG_SET_CHAN_STEREO;
        break;//end case

    case AUDIO_DEV_CHANNEL_LEFT:
        msg = (void*)AUDIO_USR_MSG_SET_CHAN_LEFT;
        break;//end case

    case AUDIO_DEV_CHANNEL_RIGHT:
        msg = (void*)AUDIO_USR_MSG_SET_CHAN_RIGHT;
        break;//end case

    default:
        __msg("Channel mode is invalid!\n");
        return EPDK_FAIL;
    }

    //send message to set audio channel mode/////////////////////////////////
    AUDIO_PLAY_SendMsg(msg);

    return EPDK_OK;
}

static __s32 _do_with_IO_cmd_CLOSE_DEV(const __s32 devType) 
{
    __s32       cpu_sr;

    ENTER_CRITICAL(cpu_sr);
    switch(devType)
    {
    case AUDIO_DEV_PLAY:
        {
            AUDIO_PHY_Close(AUDIO_BSP_DEV_TYPE_PLAY);
            break;
        }
    case AUDIO_DEV_REC:
        {
            AUDIO_PHY_Close(AUDIO_BSP_DEV_TYPE_REC);
            break;
        }
    case AUDIO_DEV_FM:
        {
            AUDIO_PHY_Close(AUDIO_BSP_DEV_TYPE_FM);
            break;
        }
    default:
        {
            __msg("Unknown device type when close audio device!\n");
            break;
        }
    }
    EXIT_CRITICAL(cpu_sr);

    return EPDK_OK;
}

/*
*********************************************************************************************************
*                           AUDIO CONTROL DEVICE INIT
*
*Description: audio control device init.
*
*Arguments  : none;
*
*Return     : result;
*               EPDK_OK,    audio control device init successed;
*               EPDK_FAIL,  audio control device init failed;
*********************************************************************************************************
*/
__s32 AUDIO_CTRL_MInit(void)
{

    //eLIBs_printf("AUDIO_CTRL_MInit\n");    
    
    g_pCtrlDev = &_ctrlDev;
    eLIBs_memset(g_pCtrlDev, 0, sizeof(__audio_ctrl_dev_t));
    g_pCtrlDev->interface = AUDIO_DEV_IF_CODEC;

    return EPDK_OK;
}


/*
*********************************************************************************************************
*                           AUDIO CONTROL DEVICE EXIT
*
*Description: audio control device exit.
*
*Arguments  : none;
*
*Return     : result;
*               EPDK_OK,    exit audio control device successed;
*               EPDK_FAIL,  exit audio control device failed;
*********************************************************************************************************
*/
__s32 AUDIO_CTRL_MExit(void)
{
    g_pCtrlDev = 0;

    return EPDK_OK;
}


/*
*********************************************************************************************************
*                           AUDIO CONTROL DEVICE MODULE OPEN
*
*Description: audio control device module open.
*
*Arguments  : open_arg  audio device type;
*             mode      not care.
*
*Return     : hanle of audio play device;
*               0,  open audio control device failed;
*              !0,  open audio control device successed.
*********************************************************************************************************
*/
__hdle AUDIO_CTRL_MOpen(void * open_arg, __u32 mode)
{
    if(!g_pCtrlDev)
    {
        __msg("audio control device has not init!\n");
        return 0;
    }
    g_pCtrlDev->usr_cnt++;
    return (__hdle)g_pCtrlDev;
}


/*
*********************************************************************************************************
*                           AUDIO CONTROL DEVICE MODULE CLOSE
*
*Description: audio control device module close.
*
*Arguments  : mp    the handle of audio control device.
*
*Return     : result.
*               EPDK_OK,    close audio control device successed;
*               EPDK_FAIL,  close audio control device failed;
*********************************************************************************************************
*/
__s32 AUDIO_CTRL_MClose(__hdle hAudio)
{
    if(!g_pCtrlDev)
    {
        __msg("audio control device has not init!\n");
        return EPDK_FAIL;
    }

    if(hAudio != (__hdle)g_pCtrlDev)
    {
        __msg("audio control device handle is invalid!\n");
        return EPDK_FAIL;
    }

    g_pCtrlDev->usr_cnt--;
    return EPDK_OK;
}


/*
*********************************************************************************************************
*                           AUDIO CONTROL DEVICE MODULE READ
*
*Description: audio control device module read.
*
*Arguments  : pdata     user buffer address;
*             size      size of the one block;
*             n         block count;
*             hAudio    audio play device handle;
*
*Return     : size of data read actully;
*
*Note       : do nothing for audio control device;
*********************************************************************************************************
*/
__u32 AUDIO_CTRL_MRead(void *pdata, __u32 size, __u32 n, __hdle hAudio)
{
    return 0;
}


/*
*********************************************************************************************************
*                           AUDIO CONTROL DEVICE MODULE WRITE
*
*Description: audio control device module write.
*
*Arguments  : pdata     user buffer address;
*             size      size of the one block;
*             n         block count;
*             hAudio    audio play device handle;
*
*Return     : size of data write to buffer actully;
*
*Note       : it's no use for audio control device
*********************************************************************************************************
*/
__u32 AUDIO_CTRL_MWrite(const void *pdata, __u32 size, __u32 n, __hdle hAudio)
{
    return 0;
}

/*
*********************************************************************************************************
*                           AUDIO CONTROL DEVICE MODULE IO/CONTROL
*
*Description: audio control device module io/control.
*
*Arguments  : mp        handle of audio play device;
*             cmd       command for audio play device;
*             aux       user define;
*             pbuffer   user define;
*
*Return     : user define;
*********************************************************************************************************
*/
__s32 AUDIO_CTRL_MIoctrl(__hdle  hAudio, __u32 cmd, __s32 aux, void *pbuffer)
{
    //check if user is valid
    if(!hAudio || (hAudio != (__hdle)g_pCtrlDev))
    {
        __msg("audio control device handle is invaid!\n");
        return EPDK_FAIL;
    }

    switch(cmd)
    {
    case AUDIO_DEV_CMD_CHANGE_IF:
    	
	
        return _do_with_IO_cmd_CHANGE_IF(aux);

    case AUDIO_DEV_CMD_SET_VOLUME:
        return _do_with_IO_cmd_SET_VOLUME(aux, (__u32)pbuffer);

    case AUDIO_DEV_CMD_GET_VOLUME:
        return _do_with_IO_cmd_GET_VOLUME((__u32)pbuffer);

    case AUDIO_DEV_CMD_SET_PROTECT_VOL:
        {
            AUDIO_PHY_SetVolume(0xff, aux);
            return AUDIO_PHY_GetVolume(0xff);
        }

    case AUDIO_DEV_CMD_GET_PROTECT_VOL:
        {
            return AUDIO_PHY_GetVolume(0xff);
        }

    case AUDIO_DEV_CMD_SET_CHAN_MODE://set channel mode
        return _do_with_IO_cmd_SET_CHANNEL_MODE((__audio_dev_chan_mode_t)aux);

    case AUDIO_DEV_CMD_GET_CHAN_MODE:
        {
            if(g_drvAudio->device_flag & AUDIO_BSP_DEV_TYPE_PLAY)
            {
                return AUDIO_PLAY_SendMsg((void *)AUDIO_USR_MSG_GET_CHAN_MODE);
            }
            return AUDIO_DEV_CHANNEL_STEREO;
        }

    case AUDIO_DEV_CMD_CLOSE_DEV:
        return _do_with_IO_cmd_CLOSE_DEV(aux);

    case AUDIO_DEV_CMD_ENTER_STANDBY:
        {
            __inf("audio device enter standby!\n");
            AUDIO_PHY_SetVolume(AUDIO_BSP_DEV_TYPE_PLAY, 0);
            AUDIO_PHY_EnterStandby();
            esKRNL_TimeDly(50);
            return EPDK_OK;
        }

    case AUDIO_DEV_CMD_EXIT_STANDBY:
        {
            __inf("audio device exit standby!\n");
            AUDIO_PHY_ExitStandby();
            AUDIO_PHY_SetVolume(AUDIO_BSP_DEV_TYPE_PLAY, g_drvAudio->playvolume);
            return EPDK_OK;
        }

    case AUDIO_DEV_CMD_REG_CALLBACK:
        __wrn("Cmd reg_callBack is not supported in this driver.\n");
        break;

    case AUDIO_DEV_CMD_UNREG_CALLBACK:
        __wrn("Cmd Unreg_callBack is not supported in this driver.\n");
        break;

    case AUDIO_DEV_CMD_GET_INTERFACE:
        {
            return  g_drvAudio->devIF;
        }

    case AUDI_DEV_CMD_SET_HPCOM_DRIVE_MODE:
        {
            return BSP_ADDA_set_headPhone_drive_mode(aux);
        }
       
    case  AUDIO_DEV_CMD_SWAP_OUTPUT_CHANNELS:
        {
            return BSP_ADDA_DAC_output_channel_swap((__bool)aux);
        }

    case AUDIO_DEV_CMD_SET_SW_VOL_MAX:
        return AUDIO_PHY_set_sw_volume_max_value(aux);
    case AUDIO_DEV_CMD_GET_SW_VOL_MAX:
        return AUDIO_PHY_get_sw_volume_max_value();

    case AUDIO_DEV_CMD_SET_DAC_MAX_GAIN:
        return AUDIO_PHY_set_play_hw_Pa_volume_max_value(aux);
    case AUDIO_DEV_CMD_GET_DAC_MAX_GAIN:
        return AUDIO_PHY_get_play_hw_Pa_volume_max_value();

	case AUDIO_DEV_CD_SET_USE_USER_VOLUME_MAP:
	{
		return  AUDIO_PHY_set_user_volume_map((__u32*)pbuffer);
	}



    case AUDIO_DEV_CMD_MUTE:
    {        
        BSP_ADDA_Mute_OnOff(aux);
        return EPDK_OK;
    }

    case AUDIO_DEV_CMD_GET_MUTE:
    {
        __s32 ret;
        
        ret = BSP_ADDA_Mute_Get_OnOff();
        return ret;
    }
    

    default:
        {
            __msg("Unknown audio play device command(%x)!\n", cmd);
            break;
        }
    }

    return EPDK_FAIL;
}

