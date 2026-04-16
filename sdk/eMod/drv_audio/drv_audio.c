/*
*********************************************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*                                              dac driver module
*
*                                     (c) Copyright 2008-2009, Kevin China
*                                             All Rights Reserved
*
* File    : drv_audio.c
* By      : kevin.z
* Version : V1.00
* Date    : 2009-4-2 19:02
*********************************************************************************************************
*/
#include "drv_audio_i.h"

#include "audio_inc/audio_ctl.h"
#include "audio_inc/audio_fm.h"
#include "audio_inc/audio_play.h"
#include "audio_inc/audio_record.h"


__drv_audio_t       *g_drvAudio = 0;

__s32 _audio_mod_destroy(void) 
{
    if (!g_drvAudio){
        return EPDK_OK;
    }

    if (!g_drvAudio->device_flag){
        return EPDK_OK;
    }

    if(g_drvAudio->device_flag & AUDIO_BSP_DEV_TYPE_PLAY)
    {
        AUDIO_PLAY_MExit();
        g_drvAudio->device_flag &= ~AUDIO_BSP_DEV_TYPE_PLAY;
    }
    if(g_drvAudio->device_flag & AUDIO_BSP_DEV_TYPE_CTRL)
    {
        AUDIO_CTRL_MExit();
        g_drvAudio->device_flag &= ~AUDIO_BSP_DEV_TYPE_CTRL;
    }

    if(g_drvAudio->device_flag & AUDIO_BSP_DEV_TYPE_REC)
    {
        AUDIO_REC_MExit();
        g_drvAudio->device_flag &= ~AUDIO_BSP_DEV_TYPE_REC;
    }

    if(g_drvAudio->device_flag & AUDIO_BSP_DEV_TYPE_FM)
    {
        //AUDIO_FM_MExit();
        g_drvAudio->device_flag &= ~AUDIO_BSP_DEV_TYPE_FM;
    }

    if(g_drvAudio->hw_init_flag)
    {
        AUDIO_PHY_Exit();
        g_drvAudio->hw_init_flag = 0;
        g_drvAudio->devIF = AUDIO_DEV_IF_NONE;
    }

    esMEMS_Mfree(0, g_drvAudio);
    g_drvAudio = 0;

        return EPDK_OK;
}

/*
*********************************************************************************************************
*                           AUDIO DRIVER MODULE INIT
*
*Description: audio driver module init.Only called once by OS.
*
*Arguments  : None.
*
*Return     : result.
*               EPDK_OK,    audio driver module init successed;
*               EPDK_FAIL,  audio driver module init failed;
*********************************************************************************************************
*/
__s32 MInit(void)
{

    g_drvAudio = esMEMS_Malloc(0, sizeof(__drv_audio_t));
    if(!g_drvAudio)
    {
        __wrn("request memory for audio device handle failed!\n");
        _audio_mod_destroy();
        return EPDK_FAIL;
    }

    eLIBs_memset(g_drvAudio, 0, sizeof(__drv_audio_t));

    g_drvAudio->mute_flag = 0;

    //init volume
    g_drvAudio->playvolume = DEFAULT_PLAY_VOLUME;
    g_drvAudio->recvolume  = DEFAULT_REC_VOLUME;

    //init audio device interface
    if(AUDIO_PHY_Init() != EPDK_OK)
    {
        __wrn("Init audio device interface failed!\n");
        _audio_mod_destroy();
        return EPDK_FAIL;
    }
	
        

    g_drvAudio->hw_init_flag = 1;
    //default interface is CODEC
    g_drvAudio->devIF = AUDIO_DEV_IF_CODEC;
	

    //create audio control device
     if(AUDIO_CTRL_MInit() != EPDK_OK)
     {
         __wrn("Create audio ctrl device failed!\n");
         _audio_mod_destroy();
         return EPDK_FAIL;
     }
     //set audio play device function entry
     g_drvAudio->ctrl_dev_entry.Open  = AUDIO_CTRL_MOpen;
     g_drvAudio->ctrl_dev_entry.Close = AUDIO_CTRL_MClose;
     g_drvAudio->ctrl_dev_entry.Read  = AUDIO_CTRL_MRead;
     g_drvAudio->ctrl_dev_entry.Write = AUDIO_CTRL_MWrite;
     g_drvAudio->ctrl_dev_entry.Ioctl = AUDIO_CTRL_MIoctrl;
     g_drvAudio->device_flag |= AUDIO_BSP_DEV_TYPE_CTRL;

    //create audio play device/////////////////////////////////
    if(AUDIO_PLAY_MInit() != EPDK_OK)
    {
        __wrn("Create audio play device failed!\n");
        _audio_mod_destroy();
        return EPDK_FAIL;
    }
	__wrn("read PLL audio codc ctrl  0x0008 regiser0is 0x%x!\n",
		(*(volatile unsigned long *)(0xf1c20000+0x0008)));
    //set audio play device function entry
    g_drvAudio->play_dev_entry.Open  = AUDIO_PLAY_MOpen;
    g_drvAudio->play_dev_entry.Close = AUDIO_PLAY_MClose;
    g_drvAudio->play_dev_entry.Read  = AUDIO_PLAY_MRead;
    g_drvAudio->play_dev_entry.Write = AUDIO_PLAY_MWrite;
    g_drvAudio->play_dev_entry.Ioctl = AUDIO_PLAY_MIoctrl;
    g_drvAudio->device_flag |= AUDIO_BSP_DEV_TYPE_PLAY;

    //create audio record device/////////////////////////////////
    if(AUDIO_REC_MInit() != EPDK_OK)
    {
        __wrn("Create audio record device failed!\n");
        _audio_mod_destroy();
        return EPDK_FAIL;
    }
    //set audio record device function entry
    g_drvAudio->rec_dev_entry.Open  = AUDIO_REC_MOpen;
    g_drvAudio->rec_dev_entry.Close = AUDIO_REC_MClose;
    g_drvAudio->rec_dev_entry.Read  = AUDIO_REC_MRead;
    g_drvAudio->rec_dev_entry.Write = AUDIO_REC_MWrite;
    g_drvAudio->rec_dev_entry.Ioctl = AUDIO_REC_MIoctrl;
    g_drvAudio->device_flag |= AUDIO_BSP_DEV_TYPE_REC;

    //create fm device
    //set audio fm device function entry
    g_drvAudio->fm_dev_entry.Open  = AUDIO_FM_MOpen;
    g_drvAudio->fm_dev_entry.Close = AUDIO_FM_MClose;
    g_drvAudio->fm_dev_entry.Read  = AUDIO_FM_MRead;
    g_drvAudio->fm_dev_entry.Write = AUDIO_FM_MWrite;
    g_drvAudio->fm_dev_entry.Ioctl = AUDIO_FM_MIoctrl;
    g_drvAudio->device_flag |= AUDIO_BSP_DEV_TYPE_FM;

    g_drvAudio->recUsrMode = AUDIO_REC_MODE_MIC;//default is mic
    __wrn("read PLL audio codc ctrl  0x0008 regiser0is 0x%x!\n",
		(*(volatile unsigned long *)(0xf1c20000+0x0008)));

    return EPDK_OK;
}


/*
*********************************************************************************************************
*                           AUDIO DRIVER MODULE EXIT
*
*Description: audio driver module exit.
*
*Arguments  : None.
*
*Return     : result;
*               EPDK_OK,    audio driver exit successed;
*               EPDK_FAIL,  audio driver exit failed.
*********************************************************************************************************
*/
__s32 MExit(void)
{
    __msg("audio device exit!\n");

    _audio_mod_destroy();

    return EPDK_OK;
}


/*
*********************************************************************************************************
*                           OPEN AUDIO DEVICE
*
*Description: open audio device.
*
*Arguments  : None.
*
*Return     : result;
*               0,  open audio device failed;
*              !0,  open audio device successed.
*********************************************************************************************************
*/
__mp *MOpen(__u32 mid, __u32 mod)
{
    if(!g_drvAudio)
    {
        __wrn("audio device has not been init!\n");
        return 0;
    }

    g_drvAudio->mod_id = mid;

    return (__mp *)g_drvAudio;
}


/*
*********************************************************************************************************
*                           CLOSE AUDIO DEVICE
*
*Description: close audio device.
*
*Arguments  : None.
*
*Return     : result;
*               EPDK_OK,    close audio device successed;
*               EPDK_FAIL,  close audio device failed;
*********************************************************************************************************
*/
__s32 MClose(__mp *mp)
{
    if(!g_drvAudio)
    {
        __wrn("audio device handle is invalid when close audio device!\n");
        return EPDK_FAIL;
    }

    if(!g_drvAudio->used)
    {
        __wrn("audio device has been closed already!\n");
        return EPDK_FAIL;
    }

    return EPDK_OK;
}


/*
*********************************************************************************************************
*                           AUDIO DRIVER MODULE READ
*
*Description: audio driver module read, do nothing.
*
*Arguments  :
*
*Return     :
*
*Note       :
*********************************************************************************************************
*/
__u32 MRead(void *pdata, __u32 size, __u32 n, __mp *mp)
{
    return 0;
}
/*
*********************************************************************************************************
*                           AUDIO DRIVER MODULE WRITE
*
*Description: audio driver module write, do nothing.
*
*Arguments  :
*
*Return     :
*
*Note       :
*********************************************************************************************************
*/
__u32 MWrite(const void *pdata, __u32 size, __u32 n, __mp *mp)
{
    return 0;
}

/*
*********************************************************************************************************
*                           AUDIO DRIVER MODULE IO CONTROL
*
*Description: audio driver module IO control.
*
*Arguments  : mp        the handle of the dac driver module;
*             cmd       the command send to dac driver;
*             aux       user define;
*             pbuffer   user define;
*
*Return     : In Melis, a (device) file can only be open once, so we must
            create 2 play device file to support 2 users shared a hardware player.
*********************************************************************************************************
*/
__s32 MIoctrl(__mp *mp, __u32 cmd, __s32 aux, void *pbuffer)
{
    switch(cmd)
    {
    case DRV_CMD_PLUGIN:
        {
            //register audio device
            g_drvAudio->play_dev_hdl = esDEV_DevReg("AUDIO", "PLAY", &g_drvAudio->play_dev_entry, (void*)1);
            if(!g_drvAudio->play_dev_hdl)
            {
                __err("Register audio play device 0 failed!\n");
            }
            __msg("Register audio play device 0 successed!\n");

            //register audio device
            g_drvAudio->ctrl_dev_hdl = esDEV_DevReg("AUDIO", "CTRL", &g_drvAudio->ctrl_dev_entry, 0);
            if(!g_drvAudio->ctrl_dev_hdl)
            {
                __err("Register audio control device failed!\n");
            }
            __msg("Register audio control device successed!\n");


            g_drvAudio->play0_dev_hdl = esDEV_DevReg("AUDIO", "PLAY0", &g_drvAudio->play_dev_entry, 0);
            if(!g_drvAudio->play0_dev_hdl)
            {
                __err("Register audio play device 1 failed!\n");
            }
            __msg("Register audio play device 1 successed!\n");

            g_drvAudio->rec_dev_hdl = esDEV_DevReg("AUDIO", "REC", &g_drvAudio->rec_dev_entry, 0);
            if(!g_drvAudio->rec_dev_hdl)
            {
                __wrn("Register audio record device failed!\n");
            }
            __msg("Register audio record device successful!\n");

            g_drvAudio->fm_dev_hdl = esDEV_DevReg("AUDIO", "FM", &g_drvAudio->fm_dev_entry, 0);
            if(!g_drvAudio->fm_dev_hdl)
            {
                __wrn("Register fm device failed!\n");
            }
            __msg("Register fm device successed!\n");

            g_drvAudio->used ++;
            break;
        }

    case DRV_CMD_PLUGOUT:
        {
//unregister audio device
            if(g_drvAudio->play_dev_hdl)
            {
                esDEV_DevUnreg(g_drvAudio->play_dev_hdl);
                g_drvAudio->play_dev_hdl = 0;
            }
            if(g_drvAudio->ctrl_dev_hdl)
            {
                esDEV_DevUnreg(g_drvAudio->ctrl_dev_hdl);
                g_drvAudio->ctrl_dev_hdl = 0;
            }
            if(g_drvAudio->play0_dev_hdl)
            {
                esDEV_DevUnreg(g_drvAudio->play0_dev_hdl);
                g_drvAudio->play0_dev_hdl = 0;
            }
            if(g_drvAudio->rec_dev_hdl)
            {
                esDEV_DevUnreg(g_drvAudio->rec_dev_hdl);
                g_drvAudio->rec_dev_hdl = 0;
            }
            if(g_drvAudio->fm_dev_hdl)
            {
                esDEV_DevUnreg(g_drvAudio->fm_dev_hdl);
                g_drvAudio->play_dev_hdl = 0;
            }

            g_drvAudio->used--;

            break;
        }

    case DRV_CMD_GET_STATUS:
        {
            return g_drvAudio->used;
        }
    }

    return EPDK_OK;
}

