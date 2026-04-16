/*
********************************************************************************
*                                                    Melis
*                                    the Easy Portable/Player Develop Kits
*
*                                     (c) Copyright 2008-2009, Kevin China
*                                             				All Rights Reserved
*
* File    : audio_fm.c
* By      : Sam.Wu
* Version : V1.00
* Date    : 2011/1/15 13:01 
* Description :  
* Update   :  date      author      version     notes    
********************************************************************************
*/
#include "audio_fm_i.h"

__hdle AUDIO_FM_MOpen(void * open_arg, __u32 mode)
{
    return g_drvAudio->fm_dev_hdl;
}

__s32  AUDIO_FM_MClose(__hdle hAudio)
{
    return EPDK_OK;
}

__u32  AUDIO_FM_MRead(void *pdata, __u32 size, __u32 n, __hdle hAudio)
{
    return 0;
}

__u32  AUDIO_FM_MWrite(const void *pdata, __u32 size, __u32 n, __hdle hAudio)
{
    return size * n;
}

__s32  AUDIO_FM_MIoctrl(__hdle  hAudio, __u32 cmd, __s32 aux, void *pbuffer)
{
    switch (cmd)
    {
    case AUDIO_DEV_CMD_START:
        {
            if (0xff != aux)//start fm
            {
                BSP_ADDA_FM_Init();
            }
            else//start line in
            {
                BSP_ADDA_LineIn_Init();
            }
        }
    	break;//end case
    
    case AUDIO_DEV_CMD_STOP:
        {
            if (0xff != aux){//stop fm
                BSP_ADDA_FM_Exit();
            }
            else{//stop line in
                BSP_ADDA_LineIn_Exit();
            }
        }
    	break;//end case
    
    default:
        __wrn("cmd[%d] is not supported for fm.\n", cmd);
        return EPDK_FAIL;
    }

    return EPDK_OK;
}

