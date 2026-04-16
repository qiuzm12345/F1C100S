/*
*********************************************************************************************************
*                                                    ePDK
*                                    the Easy Portable/Player Develop Kits
*                                             audio driver Module
*
*                                    (c) Copyright 2008-2009, kevin China
*                                             All Rights Reserved
*
* File    : audio_play.c
* By      : kevin
* Version : V1.0
* Date    : 2009-4-2 22:24
*********************************************************************************************************
*/
#include "audio_play_i.h"
#include "audio_inc\audio_bsp.h"

__audio_play_dev_t      *pPlayDev = 0;
static s32*				*g_pganbuf=NULL;    

#define _PAGE_SZ        (1024)
#define read4(reg)			(*(volatile unsigned long *)(reg))
#define write4(value,reg)	(*(volatile unsigned long *)(reg) = (value))
typedef signed long long s64;

#define SHIFTNUM 15
//CHANNELNUM 0:left,1:right
#define CHANNELNUM 1
/*u32 gain_value[10]=
{
	0x00007215, 0x00007367, 0x000074bd, 0x00007617, 0x00007775,
	0x000078d7, 0x00007a3d, 0x00007ba8, 0x00007d16, 0x00007e89
};*/
s16 gain_value[10]=
{
	0x7215, 0x7367, 0x74bd, 0x7617, 0x7775,
	0x78d7, 0x7a3d, 0x7ba8, 0x7d16, 0x7e89
};

 void gaincut(s16* pdata,u32 len,int gain)
{
  u32 i;
  u32 samples = len>>1;//  2
  s32 temp = 0;
  s16 gainvale = gain_value[10+gain];

  for(i=0;i<samples;i++)
  {
    temp = (s32)pdata[(i<<1) + CHANNELNUM] * gainvale;
    pdata[(i<<1) + CHANNELNUM] = (s16)(temp>>SHIFTNUM);
  }
}
 void gaincut24bit(s32* pdata,u32 len,int gain)
{
  u32 i;
  u32 samples = len>>2;//len>>3;
  s64 temp = 0;
  s32 gainvale = gain_value[10+gain];
  for(i=0;i<samples;i++)
  {
    temp = (s64)pdata[(i<<1) + CHANNELNUM]* gainvale;
    pdata[(i<<1) + CHANNELNUM] = (s32)(temp>>SHIFTNUM);
  }
}
  static s32 set_mic_analog_channel(s32 flag )
 {
	 if(flag)
	 {
	 		(*(volatile __u32 *)(0xf1c23c00+0x20))|=(1<<28)|(1<<29);//enable analog output
	 		(*(volatile __u32 *)(0xf1c23c00+0x20))|=(1<<20)|(1<<12);//no mute the l and r channle mic
	 		
	 }
	 else 
	 {
	 		(*(volatile __u32 *)(0xf1c23c00+0x20))&=(~(1<<28)|~(1<<29));//disenable analog output
	 		(*(volatile __u32 *)(0xf1c23c00+0x20))&=(~(1<<20)|~(1<<12));// mute the l and r channle mic
	 }	 	
 	return flag;
}

//gain must between[-10,-1],db = gain/10;
/*static void gaincut(u32* pdata,u32 len,int gain)
{
  u32 i;
  u32 samples=len/2; //= len>>2;
  s32 temp = 0,datatemp;
  u16 *dataptr =(u16*)pdata;
  s16 gainvale = gain_value[10+gain];

  for(i=0;i<samples;i++)
  {
  	if(!(i%2))
	{
  	 	temp =(s32)((*dataptr)*gainvale);
	 		
	 	*dataptr=(s16)(temp>>15);
	}
	 dataptr++;
  }
}*/
static AudioCodeClk_t g_AudioCodecClk={0};
/*********************************************************************
* Method	 :    		cb_DramAccess
* Description: this method will be called by kernel before and after 
               sdram adjust clock rate.
* Parameters : 
	@__u32 cmd 
	@__s32 aux 
* Returns    :   epdk_ok/fail.
* Note       : this is a asynchronous call back method, so there is semaphore
*********************************************************************/
static __s32  cb_DramAccess(__u32 cmd, __s32 aux)
{
    #if AUDIO_PLAY_DMA_USE_SRAM
    return EPDK_OK;
    #else

    __u8    err = 0;
    __krnl_event_t* pSem4DramAccess = pPlayDev->pSemDram;

	DebugPrintf("cb_DramAccess............cmd=%d\n",cmd);
    switch(cmd)
    {
    case DRAM_ACCESS_DISABLE_REQ:
        {
            __audio_play_dev_usr_t* pActivePlayer = NULL;

            pActivePlayer = pPlayDev->usr + pPlayDev->activeUsrId;

            //request semaphore to access dram!!
            esKRNL_SemPend(pSem4DramAccess, 0, &err);

            if (AUDIO_DEV_STAT_RUN == pActivePlayer->status){
                //pause audio play device to avoid dram request when dram denies access
                AUDIO_PHY_Pause(AUDIO_BSP_DEV_TYPE_PLAY, AUDIO_DEV_STAT_PAUS);
            }
        }
        break;//end case

        case DRAM_ACCESS_DISABLE_CANCEL://dram manager allow to access dram
        {
            OS_SEM_DATA tmpSemDat = {0};
            __audio_play_dev_usr_t* pActivePlayer = NULL;

            pActivePlayer = pPlayDev->usr + pPlayDev->activeUsrId;

            esKRNL_SemQuery(pSem4DramAccess, &tmpSemDat);
            if ((OS_NO_ERR == err) && (!tmpSemDat.OSCnt)){
                esKRNL_SemPost(pSem4DramAccess);
            }
            if(AUDIO_DEV_STAT_RUN == pActivePlayer->status)
            {
                AUDIO_PHY_Pause(AUDIO_BSP_DEV_TYPE_PLAY, AUDIO_DEV_STAT_RUN);
            }
        }
        break;//end case

        default:
            __wrn("exception! undisposed command %d!\n", cmd);
            break;//end switch
    }

    return EPDK_OK;
#endif
}

__inline __s32 _play_dev_request_dma(void) 
{
    //request dma resource for audio play
    __audio_dev_dma_para_t* pDmaPara = NULL;
    __hdle hDma = NULL;
	u32 reg;
	
	g_AudioCodecClk.hDMACApbClk = esCLK_OpenMclk(CSP_CCM_MOD_CLK_AHB_DMAC);

	esCLK_MclkOnOff(g_AudioCodecClk.hDMACApbClk,1);
	esCLK_MclkReset(g_AudioCodecClk.hDMACApbClk,0);
	


/*	reg= read4(0xf1c20000+0x0060 );
	__wrn("read DMABUS CLOCK GATING is 0x%x\n",reg);
	if(!(reg&(1<<6)))
	{
		reg|=(1<<6);
		write4(reg,0xf1c20000+0x0060);
		reg= read4(0xf1c20000+0x0060 );
		__wrn("set BUS CLOCK GATING is 0x%x\n",reg);
		
	}	
	reg= read4(0xf1c20000+0x02c0 );
	__wrn("read BUS CLOCK reset is 0x%x\n",reg);
	if(!(reg&(1<<6)))
	{
		reg|=(1<<6);
		write4(reg,0xf1c20000+0x02c0);
		reg= read4(0xf1c20000+0x02c0 );
		__wrn("set BUS CLOCK reset is 0x%x\n",reg);
	}
*/

    pDmaPara = &(pPlayDev->dma);
    pDmaPara->hDma = esDMA_Request("audio_play", CSP_DMAC_DMATYPE_NORMAL);
    if(!pPlayDev->dma.hDma){
        __wrn("Request dma for play device failed!\n");
        return EPDK_FAIL;
    }
    hDma = pDmaPara->hDma;
    pDmaPara->status    = AUDIO_DEV_DMA_IDLE;
    pDmaPara->uWorkMode = DMA_WORKMODE_UNLOOP;
    pDmaPara->uBufSize  = AUDIO_PLAY_DMA_BUF_SIZE;

    //request memory for audio play dma to cache audio sample



    pDmaPara->pBuf = esMEMS_Palloc(pPlayDev->dma.uBufSize/_PAGE_SZ,  \
        MEMS_PALLOC_MODE_BND_NONE | MEMS_PALLOC_MODE_BNK_NONE);
    if(!pDmaPara->pBuf){
        __wrn("Palloc buffer for audio play dma buffer failed!\n");
        return EPDK_FAIL;
    }


    //register audio play dma isr
    esDMA_RegDmaHdler(hDma, CSP_DMA_TRANSFER_HALF_INT, player_dma_half_isr, 0);
    esDMA_RegDmaHdler(hDma, CSP_DMA_TRANSFER_END_INT, player_dma_end_isr, 0);
    esDMA_EnableINT(hDma, CSP_DMA_TRANSFER_END_INT);
    esDMA_EnableINT(hDma, CSP_DMA_TRANSFER_HALF_INT);

    return EPDK_OK;
}

__inline __s32 _play_dev_release_dma(void) 
{
    __audio_dev_dma_para_t* pDmaPara = NULL;
    __hdle hDma = NULL;
	u32 reg;



    pDmaPara = &(pPlayDev->dma);
    hDma     = pDmaPara->hDma;
    if (!hDma){
        return EPDK_OK;
    }
    
 //To release dma resource
    //uninstall dma isr
    esDMA_DisableINT(hDma, CSP_DMA_TRANSFER_HALF_INT);
    esDMA_DisableINT(hDma, CSP_DMA_TRANSFER_END_INT);
    esDMA_UnregDmaHdler(hDma, CSP_DMA_TRANSFER_HALF_INT, player_dma_half_isr);
    esDMA_UnregDmaHdler(hDma, CSP_DMA_TRANSFER_END_INT, player_dma_end_isr);

    //release dma buffer
    if (pDmaPara->pBuf){
//use dram as dma buffer
        esMEMS_Pfree(pDmaPara->pBuf, pDmaPara->uBufSize/_PAGE_SZ);
 // if AUDIO_PLAY_DMA_USE_SRAM
        pDmaPara->pBuf      = NULL;
        pDmaPara->uBufSize  = 0;
    }
    //release dma
    if (hDma){
        esDMA_Release(hDma);
        pDmaPara->hDma = hDma = NULL;
    }
	
/*	reg= read4(0xf1c20000+0x0060 );
	if(reg&(1<<6))
	{
		reg&=~(1<<6);
		write4(reg,0xf1c20000+0x0060);
		reg= read4(0xf1c20000+0x0060 );
		__wrn("close DMAC BUS CLOCK GATING is 0x%x\n",reg);
		
	}	
	reg= read4(0xf1c20000+0x02c0 );
	
	if(reg&(1<<6))
	{
		reg&=~(1<<6);
		write4(reg,0xf1c20000+0x02c0);
		reg= read4(0xf1c20000+0x02c0 );
		__wrn("set BUS CLOCK GATING is 0x%x\n",reg);
	}*/
	esCLK_MclkOnOff(g_AudioCodecClk.hDMACApbClk,0);//close DMAC CLK
	esCLK_MclkReset(g_AudioCodecClk.hDMACApbClk,1);

	reg= read4(0xf1c20000+0x0060 );
	__wrn("BUS DMACLOCK GATING is 0x%x\n",reg);

	reg= read4(0xf1c20000+0x02c0 );
	__wrn("BUS CLOCK reset is 0x%x\n",reg);
    return EPDK_OK;
}
/*
*********************************************************************************************************
*                           AUDIO PLAY DEVICE INIT
*
*Description: audio play device init.
*
*Arguments  : none;
*
*Return     : result;
*               EPDK_OK,    audio play device init successed;
*               EPDK_FAIL,  audio play device init failed;
*********************************************************************************************************
*/
__s32 AUDIO_PLAY_MInit(void)
{
    __s32       i;



    if(pPlayDev){
        __wrn("audio play device resource has been requested already!\n");
        return EPDK_OK;
    }

    //request memory for audio play device handle
    pPlayDev = esMEMS_Malloc(0, sizeof(__audio_play_dev_t));
    if(!pPlayDev){
        __wrn("request memory for audio play device handle failed!\n");
        return EPDK_FAIL;
    }
    eLIBs_memset(pPlayDev, 0, sizeof(__audio_play_dev_t));    
    
    //open audio play device physic interface
    if(AUDIO_PHY_Open(AUDIO_BSP_DEV_TYPE_PLAY) != EPDK_OK){
        __wrn("Open audio play device failed!\n");
        return EPDK_FAIL;
    }

    _play_dev_request_dma();

    //Register service to avoid dram access when dram deny access
	// pPlayDev->dma.hDramUsrHdl = esMEM_RegDramAccess(DRAM_DEVICE_DMA, cb_DramAccess);
    pPlayDev->dma.hDramUsrHdl = esMEM_RegDramAccess(DRAM_DEVICE_NDMA, cb_DramAccess);

//Semaphore 1: for wakeup task by isr or user task
    pPlayDev->pSemProc = esKRNL_SemCreate(0);
    if(!pPlayDev->pSemProc){
        __wrn("Create seamaphore for audio play device failed!\n");
        return EPDK_FAIL;
    }

//Semaphore 2:for protect hardware interface change
    pPlayDev->pSemIfChange = esKRNL_SemCreate(0);
    if(!pPlayDev->pSemIfChange){
        __wrn("Create seamaphore for audio play device failed!\n");
        return EPDK_FAIL;
    }

//Semaphore 3:for protect dram access
    pPlayDev->pSemDram = esKRNL_SemCreate(1);
    if(!pPlayDev->pSemDram){
        __wrn("Create semaphore for audio play device failed!\n");
        return EPDK_FAIL;
    }

//message queue: Queue messages from users to main task
    pPlayDev->msg = esKRNL_QCreate(AUDIO_PLAY_MSGQ_SIZE);
    if(!pPlayDev->msg){
        __wrn("Create message queue for audio play device failed!\n");
        return EPDK_FAIL;
    }

    //request resource init some parameter for user to play audio
    for(i=0; i<AUDIO_PLAY_USER_MAX; i++)
    {
        if(CircleBufCreate(&pPlayDev->usr[i].buf, AUDIO_PLAY_USER_BUF_SIZE) != EPDK_OK)
        {
            __wrn("Create circle buffer for audio play device failed!\n");
            return EPDK_FAIL;
        }

        pPlayDev->usr[i].used = 0;
        pPlayDev->usr[i].usrId = i;
    }
#if LRBALANCE
	pPlayDev->plrBuf = esMEMS_Palloc(AUDIO_LRBALANCE_BUF_SIZE/1024, \
                MEMS_PALLOC_MODE_BND_NONE | MEMS_PALLOC_MODE_BNK_NONE);
	if(!pPlayDev->plrBuf)
	{
		__wrn("AUDIO_LRBALANCE_BUF failed!\n");
		return EPDK_FAIL;
	}
#endif
//request buffer to cache sample data when re-sample
    pPlayDev->pResampleBuf = esMEMS_Palloc(AUDIO_RESAMPLE_BUF_SIZE/_PAGE_SZ,  \
                    MEMS_PALLOC_MODE_BND_NONE | MEMS_PALLOC_MODE_BNK_NONE);
    if(!pPlayDev->pResampleBuf){
        __wrn("Palloc buffer for cache resample audio sample buffer failed!\n");
        return EPDK_FAIL;
    }

    //create main task for audio play
    pPlayDev->playMainTaskPrio = esKRNL_TCreate( audio_play_main_task,/////////////////////////////////
                                                     0,
                                                     0x800,
                                                     KRNL_priolevel1);
    if(!pPlayDev->playMainTaskPrio){
        __wrn("create task for audio play device failed!\n");
        return EPDK_FAIL;
    }


    //pPlayDev->status = AUDIO_DEV_STAT_IDLE;
    pPlayDev->usrCnt = 0;
    pPlayDev->masterUsrId = INVALID_PLAY_USR_ID;
    pPlayDev->activeUsrId = INVALID_PLAY_USR_ID;
    g_drvAudio->playvolume = AUDIO_PHY_GetVolume(AUDIO_BSP_DEV_TYPE_PLAY);

    return EPDK_OK;
}

/*
*********************************************************************************************************
*                           AUDIO PLAY DEVICE EXIT
*
*Description: audio play device exit.
*
*Arguments  : none;
*
*Return     : result;
*               EPDK_OK,    exit audio play device successed;
*               EPDK_FAIL,  exit audio play device failed;
*********************************************************************************************************
*/
__s32 AUDIO_PLAY_MExit(void)
{
    __s32       i   = 0;
    __u8        err = 0;
    __u8        playTaskPrio = 0;

    if(!pPlayDev){
        return EPDK_OK;
    }

    playTaskPrio = pPlayDev->playMainTaskPrio;
    //if audio play main task has been created, delete it
    if(playTaskPrio)
    {
        i = 0;

        do {//wake up audio play device main task, and wait it exit
            esKRNL_TimeDlyResume(playTaskPrio);
            esKRNL_TimeDly(1);
            ++i;
            if(i == 10)
            {
                __wrn("wait audio play device main task exit failed, kill it!!\n");
                //wait audio play main task exit failed, kill it
                esKRNL_TDel(pPlayDev->playMainTaskPrio);
                pPlayDev->playMainTaskPrio = 0;
                break;/////////////////////////////////
            }

        } while (OS_TASK_NOT_EXIST != esKRNL_TDelReq(playTaskPrio));
    }

    //release memory resource
    for(i=0; i<AUDIO_PLAY_USER_MAX; i++)
    {
        CircleBufDestroy(&pPlayDev->usr[i].buf);
    }

    //delete semaphore
    if(pPlayDev->pSemProc){
        esKRNL_SemDel(pPlayDev->pSemProc, OS_DEL_ALWAYS, &err);
        pPlayDev->pSemProc = 0;
    }
    if(pPlayDev->pSemIfChange){
        esKRNL_SemDel(pPlayDev->pSemIfChange, OS_DEL_ALWAYS, &err);
        pPlayDev->pSemIfChange = 0;
    }
    if(pPlayDev->pSemDram){
        esKRNL_SemDel(pPlayDev->pSemDram, OS_DEL_ALWAYS, &err);
        pPlayDev->pSemDram = 0;
    }

    //delete message queue
    if(pPlayDev->msg){
        esKRNL_QDel(pPlayDev->msg, 0, &err);
        pPlayDev->msg = 0;
    }

    if(pPlayDev->pResampleBuf){
        esMEMS_Pfree(pPlayDev->pResampleBuf, AUDIO_RESAMPLE_BUF_SIZE/_PAGE_SZ);
        pPlayDev->pResampleBuf = 0;
    }
	#if LRBALANCE
	if(pPlayDev->plrBuf){
		esMEMS_Pfree(pPlayDev->plrBuf, AUDIO_LRBALANCE_BUF_SIZE/_PAGE_SZ);
		pPlayDev->plrBuf=0;
		}
	#endif 
    //unregister device from dram driver
    if(pPlayDev->dma.hDramUsrHdl){
        esMEM_UnRegDramAccess(pPlayDev->dma.hDramUsrHdl);
        pPlayDev->dma.hDramUsrHdl = 0;
    }

    _play_dev_release_dma();/////////////////////////////////


    //release handle
    if(pPlayDev)
    {
        esMEMS_Mfree(0, pPlayDev);
        pPlayDev = 0;
    }

    //close audio physic play device
    AUDIO_PHY_Close(AUDIO_BSP_DEV_TYPE_PLAY);

    return EPDK_OK;
}


/*********************************************************************
* Method	 :    		AUDIO_PLAY_MOpen
* Description: Audio player device file open method.
* Parameters : 
	@void * open_arg : passed in esDev_plugin
	@__u32 mode : file open mode, r/r+/w/w+/a/a+
* Returns    :   0 if fail. pointer of player user if successful.
* Note       : Attention!! Returned value is user pointer, not device file pointer!!
*********************************************************************/
__hdle AUDIO_PLAY_MOpen(void * open_arg, __u32 mode)
{
    __s32       i = 0;
    __audio_play_dev_usr_t* pUser = NULL;

    __msg("User open audio play device!\n");

    if(!pPlayDev){
        __wrn("audio play device has not been created!\n");
        return 0;
    }

    DISABLE_OS_TASK_SWITCH();
    pPlayDev->devFileId = (__u32)open_arg;

    //check if audio play device user is full
    if(pPlayDev->usrCnt >= AUDIO_PLAY_USER_MAX)
    {
        __wrn("Player can only support %d users, all is requested!\n", AUDIO_PLAY_USER_MAX);
        ENABLE_OS_TASK_SWITCH();
        return 0;
    }

    //look for a free device for user
    for(i = 0; i< AUDIO_PLAY_USER_MAX; i++)
    {
        if(!pPlayDev->usr[i].used)
        {
            __msg("find a free audio play device!index:%d\n", i);
            pUser = pPlayDev->usr + i;
            break;
        }
    }
    if(i == AUDIO_PLAY_USER_MAX)
    {
        __wrn("Audio player can only be used by %d users, all be used!\n", AUDIO_PLAY_USER_MAX);
        ENABLE_OS_TASK_SWITCH();
        return 0;
    }
    ENABLE_OS_TASK_SWITCH();/////////////////////////////////

    //assign the free audio play device to user
    pUser->used     = 1;/////////////////////////////////
    pUser->enlarge  = 0;
    pUser->pcm_cnt  = 0;
    pUser->mode     = AUDIO_PLAY_USR_NONE;
    pUser->status   = AUDIO_DEV_STAT_IDLE;

    //clear audio format parameter
    pUser->src_fmt.chn  = pUser->dst_fmt.chn    = 0;
    pUser->src_fmt.bps  = pUser->dst_fmt.bps    = 0;
    pUser->src_fmt.fs   = pUser->dst_fmt.fs     = 0;

    pPlayDev->usrCnt++;

//The return value is pointer of the player user
    return (__hdle)pUser;/////////////////////////////////
}


/*
*********************************************************************************************************
*                           AUDIO PLAY DEVICE MODULE CLOSE
*
*Description: audio play device module close.
*
*Arguments  : mp    the handle of audio play device.
*
*Return     : result.
*               EPDK_OK,    close audio play device successed;
*               EPDK_FAIL,  close audio play device failed;
*********************************************************************************************************
*/
__s32 AUDIO_PLAY_MClose(__hdle hAudio)
{
    __audio_play_dev_usr_t  *pUser = (__audio_play_dev_usr_t *)hAudio;


    //check whether the handle is valid
    if (!pUser->used 
        || (pUser != pPlayDev->usr + pUser->usrId) 
        || !hAudio){
        __wrn("audio play device handle is invaid when close device!\n");
        return EPDK_FAIL;
    }

    DISABLE_OS_TASK_SWITCH();
    //check if the user has been free
    if(pUser->used)
    {
        //check if the user is master user
        if(pPlayDev->masterUsrId == pUser->usrId){
            pPlayDev->masterUsrId = INVALID_PLAY_USR_ID;
        }

        pUser->enlarge = 0;
        pUser->pcm_cnt = 0;
        pUser->mode = AUDIO_PLAY_USR_NONE;
        pUser->status = AUDIO_DEV_STAT_IDLE;
        pPlayDev->usrCnt--;
        pUser->used = 0;

#ifdef spdif_supported
        if(pUser->rawdata == 1)
        {
            //如果当前用户是在RAWDATA模式下，需要在关闭的时候切换到PCM模式，发送2个sample
            SPDIF_REG_TXCFIG   &= ~(1<<16);
            SPDIF_REG_TXCHSTA0 &= ~(1<<1);
            SPDIF_REG_TXFIFO    = 0;
            SPDIF_REG_TXFIFO    = 0;

            if(g_drvAudio->rawdata_used > 0)
            {
                g_drvAudio->rawdata_used --;
            }
        }
#endif
    }

    ENABLE_OS_TASK_SWITCH();

    return EPDK_OK;
}


/*
*********************************************************************************************************
*                           AUDIO PLAY DEVICE MODULE READ
*
*Description: audio play device module read.
*
*Arguments  : pdata     user buffer address;
*             size      size of the one block;
*             n         block count;
*             hAudio    audio play device handle;
*
*Return     : size of data read actully;
*
*Note       : Audio player can not be read!
*********************************************************************************************************
*/
__u32 AUDIO_PLAY_MRead(void *pdata, __u32 size, __u32 n, __hdle hAudio)
{
    __wrn("No RX in DAC!!\n");
    return 0;
}


/*
*********************************************************************************************************
*                           AUDIO PLAY DEVICE MODULE WRITE
*
*Description: audio play device module write.
*
*Arguments  : pdata     user buffer address;
*             size      undefine;
*             n         audio sample data size;
*             hAudio    audio play device handle;
*
*Return     : size of data write to buffer actully;
*
*Note       :
*********************************************************************************************************
*/
__u32 AUDIO_PLAY_MWrite(const void *pdata, 
                        __u32 size,
                        __u32 n,
                        __hdle hAudio)
{
    __audio_play_dev_usr_t  *pUser     = (__audio_play_dev_usr_t *)hAudio;
    __u32                   tmpWrSize   = 0;
    OS_SEM_DATA             tmpSemDat   = {0};
    __u32                   tmp         = 0;
	__audio_play_dev_usr_t			*CurActUsr=NULL ;
	__u8 *ptemdata=(__u8*)pdata;
	#if LRBALANCE
	CurActUsr= &pPlayDev->usr[pPlayDev->activeUsrId];
	#endif 
	/*#ifdef AUDIODATABIN
		g_audiohle=eLIBs_fopen("z:\\circlebuf.log", "wb+");
		eLIBs_fseek(g_audiohle, 0, SEEK_SET);
	#endif*/

    //check whether the handle is valid
    if (!pUser->used
        || (pUser != pPlayDev->usr + pUser->usrId)
        || !hAudio){
            __wrn("audio play device handle is invaid when write device!\n");
            return 0;
    }

    if(!n){
        __wrn("None audio data when write to audio play device!\n");
        return 0;
    }

	
#if LRBALANCE
	eLIBs_memcpy(pPlayDev->plrBuf, ptemdata, n);
	if((16==CurActUsr->dst_fmt.bps)&&(2==CurActUsr->dst_fmt.chn))
	{	
		gaincut((__s16*)pPlayDev->plrBuf,n,-6);
	}
	else if((24==CurActUsr->dst_fmt.bps)&&(2==CurActUsr->dst_fmt.chn))
	{
		 gaincut24bit((__s32*)pdata,n,-6);
	}
#endif 

    //re-sample if: user mode is master and data format not match and not use rawData
    if( ((pPlayDev->masterUsrId == pUser->usrId) &&    //if current user is master
        (pUser->src_fmt.fs != pUser->dst_fmt.fs))&& //and destination format != src's
        (!pUser->rawdata))                //and data is not rawdata
    {
        __pcm_info_t    tmpInput, tmpOutput;

        //check if there is enough room for re-sample
        tmp = CircleBufQuerySize(&pUser->buf, AUDIO_DEV_QUERY_BUF_SIZE_FREE);
        if(tmp < AUDIO_RESAMPLE_BUF_SIZE){
            __wrn("Not enough room for re-sample!\n");
            return 0;
        }


		

        tmpInput.SampleRate = pUser->src_fmt.fs;
      //  tmpInput.PCMPtr = (__s16 *)pdata;
		#if LRBALANCE
      	tmpInput.PCMPtr = (__s16 *)pPlayDev->plrBuf;
		#else 
		tmpInput.PCMPtr = (__s16 *)pdata;
      	#endif 
        tmpInput.PcmLen = n /(pUser->src_fmt.chn * sizeof(__s16));
        tmpInput.Chan = pUser->src_fmt.chn;
        tmpInput.preamp = 0;

        tmpOutput.SampleRate = pUser->dst_fmt.fs;
        tmpOutput.PCMPtr = (__s16 *)pPlayDev->pResampleBuf;
        tmpOutput.PcmLen = AUDIO_RESAMPLE_BUF_SIZE/(pUser->src_fmt.chn * sizeof(__s16));
        tmpOutput.Chan = pUser->src_fmt.chn;
        tmpOutput.preamp = 0;
        AudioResample(&tmpInput, &tmpOutput);

//	__wrn("read PLL audio codc ctrl AudioResample 0x0008 regiser is 0x%x!\n",
//		(*(volatile unsigned long *)(0xf1c20000+0x0008)));
        
	    if(g_drvAudio->mute_flag)
		{
			eLIBs_memset((__u8 *)tmpOutput.PCMPtr, 0, tmpOutput.PcmLen * pUser->src_fmt.chn * sizeof(__s16));
		}

	    tmpWrSize = CircleBufWrite(&pUser->buf, (__u8 *)tmpOutput.PCMPtr,
	                        tmpOutput.PcmLen * pUser->src_fmt.chn * sizeof(__s16));
		 __wrn(" user write CircleBuf!\n");
	    tmpWrSize = n - (tmpInput.PcmLen * pUser->src_fmt.chn * sizeof(__u16));
    }
    else
    {
        
        //write data to audio data to circle buffer
/*		#ifdef AUDIODATABIN
			eLIBs_fwrite(pdata, 1, n, g_audiohle);
			eLIBs_fseek(g_audiohle, n, SEEK_CUR);
		#endif*/

       #if LRBALANCE
       tmpWrSize = CircleBufWrite(&pUser->buf, (__u8 *)pPlayDev->plrBuf , n);
	   #else 
	   tmpWrSize = CircleBufWrite(&pUser->buf, (__u8 *)pdata, n);
       //__log("data:%d,%d,len:%d,wrsize:%d\n", CircleBufQuerySize(&pUser->buf, AUDIO_DEV_QUERY_BUF_SIZE_DATA), (&pUser->buf)->uDataSize, n, tmpWrSize);
	   #endif
		
		/*#ifdef AUDIODATABIN
		
			eLIBs_fclose(g_audiohle);
		#endif*/
    }


    DISABLE_OS_TASK_SWITCH();
    pPlayDev->usr_flag |= (1<<pUser->usrId);
    //release semaphore to wakeup audio play device
    esKRNL_SemQuery(pPlayDev->pSemProc, &tmpSemDat);    
    if(tmpSemDat.OSCnt == 0)
    {
        esKRNL_SemPost(pPlayDev->pSemProc);
    }
    ENABLE_OS_TASK_SWITCH();

    return tmpWrSize;
}

/*********************************************************************
* Method	 :    		_do_with_IO_Ctrl_cmd_REG_USR_MODE
* Description:
* Parameters : 
	@__s32 usrMode : KEY/SLAVE/MASTER, at most one MASTER in all users
	@__audio_play_dev_usr_t * tmpUsr 
* Returns    :   __s32
* Note       :at most one MASTER in all users, KEY and SLAVE is treated the same now
*********************************************************************/
static __s32 
_do_with_IO_Ctrl_cmd_REG_USR_MODE( __s32 usrMode, __audio_play_dev_usr_t* tmpUsr ) 
{
    switch (usrMode)
    {
    case AUDIO_PLAY_USR_KEY:
    case AUDIO_PLAY_USR_SLAVE:
        {
            DISABLE_OS_TASK_SWITCH();
            //change the mode from master to slave
            tmpUsr->mode = AUDIO_PLAY_USR_SLAVE;
            if(tmpUsr->usrId == pPlayDev->masterUsrId)
            {
                pPlayDev->masterUsrId = -1;
            }
            ENABLE_OS_TASK_SWITCH();
        }
        break;//end case

    case AUDIO_PLAY_USR_MASTER://valid when no master user yet!
        {
            DISABLE_OS_TASK_SWITCH();
            if(tmpUsr->mode == AUDIO_PLAY_USR_MASTER)
            {
                __wrn("Current user is master mode already!\n");
                ENABLE_OS_TASK_SWITCH();
                return EPDK_OK;
            }

            if(INVALID_PLAY_USR_ID != pPlayDev->masterUsrId)//if there is already MASTER mode user
            {
                __wrn("Audio player can support at most one MASTER mode user but registered by some one else already!\n");
                ENABLE_OS_TASK_SWITCH();
                return EPDK_FAIL;
            }

            //change the mode from master to slave
            tmpUsr->mode = AUDIO_PLAY_USR_MASTER;
            pPlayDev->masterUsrId = tmpUsr->usrId;
            ENABLE_OS_TASK_SWITCH();
            break;
        }

    default:
        {
            __wrn("The user mode[%d] you want to register is undefined!\n", usrMode);
            return EPDK_FAIL;
        }
    }

    return EPDK_OK;
}

//set user mode to raw data or not, only SPDIF support rawdata format
static __s32 
_do_with_IO_Ctrl_cmd_SET_PLAY_MODE( __s32 playMode, __audio_play_dev_usr_t * tmpUsr ) 
{
    DISABLE_OS_TASK_SWITCH();
    if (AUDIO_DEV_SPDIF_RAWDATAPLAY == playMode)
    {
        if (AUDIO_DEV_IF_SPDIF == g_drvAudio->devIF){
            if (!tmpUsr->rawdata){
                tmpUsr->rawdata  = 1;
                g_drvAudio->rawdata_used ++;
            }
        }
        else{//current interface is not SPDIF
            __wrn("You want to set play mode to rawdata, but the current interface isn't SPDIF!\n");
            ENABLE_OS_TASK_SWITCH();
            return EPDK_FAIL;
        }
    }
    else // playMode!= rawData
    {
        tmpUsr->rawdata = 0;
        if (g_drvAudio->rawdata_used){
            g_drvAudio->rawdata_used --;
        }
    }
    ENABLE_OS_TASK_SWITCH();

    return EPDK_OK;
}

static __s32
_do_with_IO_Ctrl_cmd_START( __audio_play_dev_usr_t * tmpUsr) 
{
    OS_SEM_DATA tmpSemDat = {0};

    DISABLE_OS_TASK_SWITCH();
    tmpUsr->status = AUDIO_DEV_STAT_RUN;
    //send message to audio play main task
    esKRNL_QPost(pPlayDev->msg, (void *)(AUDIO_USR_MSG_START|((tmpUsr->usrId)<<16)));
    //release semaphore to wakeup audio play device
    esKRNL_SemQuery(pPlayDev->pSemProc, &tmpSemDat);
    if(0 == tmpSemDat.OSCnt)
    {
        esKRNL_SemPost(pPlayDev->pSemProc);
    }
    ENABLE_OS_TASK_SWITCH();

    return EPDK_OK;
}

static __s32 
_do_with_IO_Ctrl_cmd_STOP( __audio_play_dev_usr_t * tmpUsr ) 
{
    OS_SEM_DATA             tmpSemDat;

    DISABLE_OS_TASK_SWITCH();
    tmpUsr->status = AUDIO_DEV_STAT_IDLE;
    //send message to audio play main task
    esKRNL_QPost(pPlayDev->msg, (void *)(AUDIO_USR_MSG_STOP|((tmpUsr->usrId)<<16)));
    //release semaphore to wakeup audio play device
    esKRNL_SemQuery(pPlayDev->pSemProc, &tmpSemDat);
    if(tmpSemDat.OSCnt == 0)
    {
        esKRNL_SemPost(pPlayDev->pSemProc);
    }
    ENABLE_OS_TASK_SWITCH();

    return EPDK_OK;
}

static __s32 
_do_with_IO_Ctrl_cmd_SET_PARA(const __audio_dev_para_t* pAudioFmt, __audio_play_dev_usr_t * tmpUsr ) 
{
    __s32                   result = EPDK_OK;

    if(!pAudioFmt)
    {
        __wrn("parameter is invalid when set aduio format!\n");
        return EPDK_FAIL;
    }

    result = EPDK_OK;
    DISABLE_OS_TASK_SWITCH();

    tmpUsr->spdif_true_chn2 = 1;
    //record audio format from user
    tmpUsr->src_fmt.chn = pAudioFmt->chn;
    tmpUsr->src_fmt.bps = pAudioFmt->bps;
    tmpUsr->src_fmt.fs  = pAudioFmt->fs;
    //process audio format for play-back
    tmpUsr->dst_fmt.chn = tmpUsr->src_fmt.chn;
    tmpUsr->dst_fmt.bps = tmpUsr->src_fmt.bps;

    __wrn("src chn = %d\n", pAudioFmt->chn);
    __wrn("src bps = %d\n", pAudioFmt->bps);
    __wrn("src fs  = %d\n", pAudioFmt->fs);

    if(g_drvAudio->devIF == AUDIO_DEV_IF_SPDIF)
    {
        if(tmpUsr->src_fmt.chn == 1)
        {
            tmpUsr->dst_fmt.chn = 2;
            tmpUsr->spdif_true_chn2  = 0;
        }
    }

    if((g_drvAudio->devIF == AUDIO_DEV_IF_IIS) || (g_drvAudio->devIF == AUDIO_DEV_IF_SPDIF))
    {
        switch(tmpUsr->src_fmt.fs)
        {
        case 8000:
        case 16000:
        case 32000:
            tmpUsr->dst_fmt.fs  = 48000;
            break;
        case 11025:
        case 22050:
            tmpUsr->dst_fmt.fs  = 44100;
            break;
        case 12000:
        case 24000:
            tmpUsr->dst_fmt.fs  = 48000;
            break;
        case 44100:
        case 48000:
        case 64000:
        case 88200:
        case 96000:
            //case 176400:
            //case 192000:
            //case 768000:
            tmpUsr->dst_fmt.fs = tmpUsr->src_fmt.fs;
            break;
        default:
            {
                __wrn("Audio sample rate[%d] can't support!\n", tmpUsr->src_fmt.fs);
                if(!(48000 % tmpUsr->src_fmt.fs) || !(tmpUsr->src_fmt.fs % 48000))
                {
                    //resample to 48000 hz
                    tmpUsr->dst_fmt.fs  = 48000;
                }
                else
                {
                    //resample to 44100 hz
                    tmpUsr->dst_fmt.fs  = 44100;
                }

                break;
            }
        }
    }
    else// if interface is CODEC
    {
        switch(tmpUsr->src_fmt.fs)
        {
        case 88200:
        case 176400:
            tmpUsr->dst_fmt.fs  = 44100;
            break;
        case 96000:
        case 192000:
        case 768000:
            tmpUsr->dst_fmt.fs  = 48000;
            break;
        case 8000:
        case 16000:
        case 32000:
        case 11025:
        case 22050:
        case 44100:
        case 12000:
        case 24000:
        case 48000:
            tmpUsr->dst_fmt.fs = tmpUsr->src_fmt.fs;
            break;

        default:
            {
                __wrn("Audio sample rate can't support!\n");
                if(!(24000 % tmpUsr->src_fmt.fs) || !(tmpUsr->src_fmt.fs % 24000))
                {
                    //resample to 24000 hz
                    tmpUsr->dst_fmt.fs  = 24000;
                }
                else if(!(32000 % tmpUsr->src_fmt.fs) || !(tmpUsr->src_fmt.fs % 32000))
                {
                    //resample to 32000 hz
                    tmpUsr->dst_fmt.fs  = 32000;
                }
                else if(!(22050 % tmpUsr->src_fmt.fs) || !(tmpUsr->src_fmt.fs % 22050))
                {
                    //resample to 22050 hz
                    tmpUsr->dst_fmt.fs  = 22050;
                }
                else
                {
                    //resample to 32000 hz
                    tmpUsr->dst_fmt.fs  = 32000;
                }

                break;
            }
        }
    }

    if(result == EPDK_OK)
    {
        tmpUsr->pcm_cnt = ((__s64)tmpUsr->pcm_cnt * tmpUsr->dst_fmt.fs) / tmpUsr->src_fmt.fs;
    }
    ENABLE_OS_TASK_SWITCH();

    return result;
}

static __s32 
_do_with_IO_Ctrl_cmd_GET_PARA(__audio_dev_para_t* tmpAudioFmt, __audio_play_dev_usr_t * tmpUsr ) 
{
    if(!tmpAudioFmt)
    {
        __wrn("parameter is invalid when set aduio format!\n");
        return EPDK_FAIL;
    }

    DISABLE_OS_TASK_SWITCH();
    tmpAudioFmt->chn = tmpUsr->src_fmt.chn;
    tmpAudioFmt->bps = tmpUsr->src_fmt.bps;
    tmpAudioFmt->fs  = tmpUsr->src_fmt.fs;
    ENABLE_OS_TASK_SWITCH();

    return EPDK_OK;
}

static __s32 
_do_with_IO_Ctrl_cmd_PAUSE( __audio_play_dev_usr_t * tmpUsr ) 
{
    OS_SEM_DATA tmpSemDat = {0};

    if(tmpUsr->status != AUDIO_DEV_STAT_RUN)
    {
        __wrn("Audio play device status is(%x), can't change to pause!\n", tmpUsr->status);
        return EPDK_FAIL;
    }

    DISABLE_OS_TASK_SWITCH();
    tmpUsr->status = AUDIO_DEV_STAT_PAUS;
    //send message to audio play main task
    esKRNL_QPost(pPlayDev->msg, (void *)(AUDIO_USR_MSG_PAUS|((tmpUsr->usrId)<<16)));
    //release semaphore to wakeup audio play device
    esKRNL_SemQuery(pPlayDev->pSemProc, &tmpSemDat);
    if(tmpSemDat.OSCnt == 0)
    {
        esKRNL_SemPost(pPlayDev->pSemProc);
    }
    ENABLE_OS_TASK_SWITCH();

    return EPDK_OK;
}

static __s32 
_do_with_IO_Ctrl_cmd_CONTINUE( __audio_play_dev_usr_t * tmpUsr ) 
{
    OS_SEM_DATA tmpSemDat = {0};

    if(tmpUsr->status != AUDIO_DEV_STAT_PAUS)
    {
        __wrn("Audio play device status (%x) is not paus!\n", tmpUsr->status);
        return EPDK_FAIL;
    }

    DISABLE_OS_TASK_SWITCH();
    tmpUsr->status = AUDIO_DEV_STAT_RUN;
    //send message to audio play main task
    esKRNL_QPost(pPlayDev->msg, (void *)(AUDIO_USR_MSG_CONTI|((tmpUsr->usrId)<<16)));
    //release semaphore to wakeup audio play device
    esKRNL_SemQuery(pPlayDev->pSemProc, &tmpSemDat);
    if(tmpSemDat.OSCnt == 0)
    {
        esKRNL_SemPost(pPlayDev->pSemProc);
    }
    ENABLE_OS_TASK_SWITCH();

    return EPDK_OK;
}

static __s32 
_do_with_IO_Ctrl_cmd_GET_SAMPLE_CNT( __audio_play_dev_usr_t * tmpUsr ) 
{
    __u32       tmpSampCnt = 0;

    DISABLE_OS_TASK_SWITCH();
    if(tmpUsr->usrId == pPlayDev->activeUsrId)
    {
        if(pPlayDev->cur_pcm_cnt)
        {
            tmpSampCnt = esDMA_QueryRestCount(pPlayDev->dma.hDma);
            tmpSampCnt /= (tmpUsr->dst_fmt.chn * sizeof(__u16));
            if(tmpSampCnt > pPlayDev->stuf_pcm_cnt)
            {
                tmpSampCnt = (pPlayDev->cur_pcm_cnt + pPlayDev->stuf_pcm_cnt) - tmpSampCnt;
            }
            else
            {
                tmpSampCnt = pPlayDev->cur_pcm_cnt;
            }
        }
    }

    tmpSampCnt = tmpUsr->pcm_cnt + tmpSampCnt;
    if(tmpUsr->src_fmt.fs && tmpUsr->dst_fmt.fs)
    {
        tmpSampCnt = ((__s64)tmpSampCnt * tmpUsr->src_fmt.fs) / tmpUsr->dst_fmt.fs;
    }
    ENABLE_OS_TASK_SWITCH();

    return tmpSampCnt;
}

static __s32 
_do_with_IO_Ctrl_cmd_SET_SAMPLE_CNT( __audio_play_dev_usr_t * tmpUsr, __s32 aux ) 
{
    DISABLE_OS_TASK_SWITCH();
    tmpUsr->pcm_cnt = aux;
    if(tmpUsr->src_fmt.fs && tmpUsr->dst_fmt.fs)
    {
        tmpUsr->pcm_cnt = ((__s64)tmpUsr->pcm_cnt * tmpUsr->dst_fmt.fs) / tmpUsr->src_fmt.fs;
    }

    //clear current sample counter
    if(tmpUsr->usrId == pPlayDev->activeUsrId)
    {
        pPlayDev->cur_pcm_cnt = 0;
        pPlayDev->stuf_pcm_cnt = 0;
    }
    ENABLE_OS_TASK_SWITCH();

    return EPDK_OK;
}

static __s32 
_do_with_IO_Ctrl_cmd_DATA_FINISH( __hdle hAudio) 
{
    OS_SEM_DATA tmpSemDat = {0};
    __audio_play_dev_usr_t  *tmpUsr = (__audio_play_dev_usr_t *)hAudio;

    //check if user is valid
    if((tmpUsr != &pPlayDev->usr[tmpUsr->usrId]) || (!pPlayDev->usr[tmpUsr->usrId].used))
    {
        __wrn("audio play device handle is invaid when write audio data!\n");
        return EPDK_FAIL;
    }

    if(pPlayDev->masterUsrId != tmpUsr->usrId)
    {
        __wrn("audio play device handle is not master!\n");
        return EPDK_FAIL;
    }

    DISABLE_OS_TASK_SWITCH();
    tmpUsr->playDataEnd = 1;
    pPlayDev->usr_flag |= (1<<tmpUsr->usrId);    
    ENABLE_OS_TASK_SWITCH();

    //release semaphore to wakeup audio play device
    esKRNL_SemQuery(pPlayDev->pSemProc, &tmpSemDat);
    if(0 == tmpSemDat.OSCnt)
    {
        esKRNL_SemPost(pPlayDev->pSemProc);
    }

    return EPDK_OK;
}

/*
*********************************************************************************************************
*                           AUDIO PLAY DEVICE MODULE IO/CONTROL
*
*Description: audio play device module io/control.
*
*Arguments  : mp        handle of audio play device;
*             cmd       command for audio play device;
*             aux       user define;
*             pbuffer   user define;
*
*Return     : user define;
*********************************************************************************************************
*/
//#define  COMPANY_IS   "qinqi_company" //秦齐
//#define  COMPANY_IS   "yunsheng_company" //云盛
#define  COMPANY_IS   "cuilinhaishi_company" //翠林海视 门铃+车载

static void record_company(void)
{
	ES_FILE *pfile=NULL;
	char tmp[256];

	pfile = eLIBs_fopen("f:\\aw_winner_fix.txt","rb");
	if(pfile)
	{
		eLIBs_fclose(pfile);
		pfile = NULL;

		eLIBs_strcpy(tmp,COMPANY_IS);
		pfile = eLIBs_fopen("f:\\aw_winner_company.txt","wb+");
		if(pfile)
		{
			eLIBs_fwrite(tmp,1,sizeof(tmp),pfile);
			eLIBs_fsync(pfile);
			eLIBs_fclose(pfile);
			pfile = NULL;
		}
	}
}
__s32 AUDIO_PLAY_MIoctrl(__hdle  hAudio, __u32 cmd, __s32 aux, void *pbuffer)
{
    __audio_play_dev_usr_t  *tmpUsr = (__audio_play_dev_usr_t *)hAudio;
    __s32                   result = EPDK_OK;
    OS_SEM_DATA             tmpSemDat = {0};
           
    //check if user is valid
    if((tmpUsr != &pPlayDev->usr[tmpUsr->usrId]) || 
        (!pPlayDev->usr[tmpUsr->usrId].used))
    {
        __wrn("audio play device handle is invaid!\n");
        return EPDK_FAIL;
    }

    switch(cmd)
    {
        //register audio play device user mode
    case AUDIO_DEV_CMD_REG_USERMODE://slave or master
    	__msg("AUDIO_DEV_CMD_REG_USERMODE\n");
        return _do_with_IO_Ctrl_cmd_REG_USR_MODE(aux, tmpUsr);

        //new command :SPDIF模式下是否需要RWDATA模式
    case AUDIO_DEV_CMD_SET_PLAYMODE://rawData or not
    	__msg("AUDIO_DEV_CMD_SET_PLAYMODE\n");
    
        return _do_with_IO_Ctrl_cmd_SET_PLAY_MODE(aux, tmpUsr);

    case AUDIO_DEV_CMD_START:
       	__msg("AUDIO_DEV_CMD_START\n"); 	
		
		record_company();//
        return _do_with_IO_Ctrl_cmd_START(tmpUsr);

    case AUDIO_DEV_CMD_STOP:
       	__msg("AUDIO_DEV_CMD_STOP\n"); 	
        return _do_with_IO_Ctrl_cmd_STOP(tmpUsr);

    case AUDIO_DEV_CMD_SET_PARA:
        __msg("AUDIO_DEV_CMD_SET_PARA\n"); 	
        return _do_with_IO_Ctrl_cmd_SET_PARA((__audio_dev_para_t*)pbuffer, tmpUsr);

    case AUDIO_DEV_CMD_GET_PARA:
        __msg("AUDIO_DEV_CMD_GET_PARA\n"); 	    	
        return _do_with_IO_Ctrl_cmd_GET_PARA((__audio_dev_para_t*)pbuffer, tmpUsr);

    case AUDIO_DEV_CMD_PAUSE:
        __msg("AUDIO_DEV_CMD_PAUSE\n"); 	    	
        return _do_with_IO_Ctrl_cmd_PAUSE(tmpUsr);

    case AUDIO_DEV_CMD_CONTINUE:
        __msg("AUDIO_DEV_CMD_CONTINUE\n"); 	    	
        return _do_with_IO_Ctrl_cmd_CONTINUE(tmpUsr);

    case AUDIO_DEV_CMD_GET_SAMPCNT:
        __msg("AUDIO_DEV_CMD_GET_SAMPCNT\n"); 	 
        return _do_with_IO_Ctrl_cmd_GET_SAMPLE_CNT(tmpUsr);

    case AUDIO_DEV_CMD_SET_SAMPCNT:
        __msg("AUDIO_DEV_CMD_GET_SAMPCNT\n"); 	
        return _do_with_IO_Ctrl_cmd_SET_SAMPLE_CNT(tmpUsr, aux);

    case AUDIO_DEV_CMD_SET_VOLUME:
        {
            if(AUDIO_PHY_SetVolume(AUDIO_BSP_DEV_TYPE_PLAY, aux) != EPDK_OK)
            {
                return g_drvAudio->playvolume;
            }

            g_drvAudio->playvolume = aux;
            return g_drvAudio->playvolume;
        }

    case AUDIO_DEV_CMD_GET_VOLUME:
        {
            return AUDIO_PHY_GetVolume(AUDIO_BSP_DEV_TYPE_PLAY);
            //return g_drvAudio->playvolume;
        }

    case AUDIO_DEV_CMD_FLUSH_BUF:
        {
            __msg("AUDIO_DEV_CMD_FLUSH_BUF\n"); 	

            DISABLE_OS_TASK_SWITCH();
            //send message to audio play main task
            esKRNL_QPost(pPlayDev->msg, (void *)(AUDIO_USR_MSG_FLUSH_BUF|((tmpUsr->usrId)<<16)));
            //release semaphore to wakeup audio play device
            esKRNL_SemQuery(pPlayDev->pSemProc, &tmpSemDat);
            if(tmpSemDat.OSCnt == 0)
            {
                esKRNL_SemPost(pPlayDev->pSemProc);
            }
            ENABLE_OS_TASK_SWITCH();
            return EPDK_OK;
        }

    case AUDIO_DEV_CMD_QUERY_BUFSIZE:
        {

            __msg("AUDIO_DEV_CMD_QUERY_BUFSIZE\n"); 	
            
            //if(tmpUsr->status == AUDIO_DEV_STAT_RUN)
            {
                if( (pPlayDev->masterUsrId == tmpUsr->usrId)
                    && (tmpUsr->src_fmt.fs != tmpUsr->dst_fmt.fs) && tmpUsr->dst_fmt.fs
                    && (aux == AUDIO_DEV_QUERY_BUF_SIZE_DATA))
                {
                    return ((__s64)tmpUsr->src_fmt.fs * CircleBufQuerySize(&tmpUsr->buf, aux)) / tmpUsr->dst_fmt.fs;
                }
                else
                {
                    return CircleBufQuerySize(&tmpUsr->buf, aux);
                }
            }

            return EPDK_FAIL;
        }

    case AUDIO_DEV_CMD_RESIZE_BUF:
        {
            __msg("AUDIO_DEV_CMD_RESIZE_BUF\n"); 	

		
            if(tmpUsr->status != AUDIO_DEV_STAT_IDLE)
            {
                __wrn("Can't resize buffer when user has started!\n");
                return EPDK_FAIL;
            }
            CircleBufResize(&tmpUsr->buf, aux);
            return EPDK_OK;
        }

    case AUDIO_DEV_CMD_DATA_FINISH:

	__msg("AUDIO_DEV_CMD_DATA_FINISH\n"); 	
        return _do_with_IO_Ctrl_cmd_DATA_FINISH(hAudio);   
    
    case AUDIO_DEV_CMD_WRITE_DATA:

	__msg("AUDIO_DEV_CMD_WRITE_DATA\n"); 
	
        //function of this command is same as MWrite,/////////////////////////////////
        //because of the lock (one user fread/fwrite only) of file system,
        //add an ioControl interface to write data, to avoid the limit
        
        result = AUDIO_PLAY_MWrite(pbuffer, 1, aux, hAudio);
		__msg("AUDIO_PLAY_MWrite\n"); 	
        break;//end case

    case AUDIO_DEV_CMD_MUTE:
    {
        #if 1
        BSP_ADDA_Mute_OnOff(aux);
        if(0 == aux)
        {
            AUDIO_PHY_SetVolume(AUDIO_BSP_DEV_TYPE_PLAY, g_drvAudio->playvolume);
        }
        #else
        
        if(g_drvAudio)
        {
            g_drvAudio->mute_flag = aux;
            if(1 == aux)
            {
                BSP_ADDA_FlushFifo(AUDIO_BSP_DEV_TYPE_PLAY);
            }
        }
        #endif
        
        return EPDK_OK;
    }

    default:
        {
            __wrn("Unknown audio play device command(%x)!\n", cmd);
            return EPDK_FAIL;
        }
    }

    return result;
}


/*
*********************************************************************************************************
*                           SEND MESSAGE TO AUDIO PLAY DEVICE
*
*Description: send message to audio play device.
*
*Arguments  : msg   message type;
*
*Return     : result;
*               EPDK_OK, send message successed;
*               EPDK_FAIL, send message failed;
* Notes: This method is called by audio/ctrl_ioctrol, called to send message to play_task.
*********************************************************************************************************
*/
__s32 AUDIO_PLAY_SendMsg(void *msg)
{
    OS_SEM_DATA             tmpSemDat;

    switch((__u32)msg)
    {

    case AUDIO_USR_MSG_SWITCH_IF:
        {
            DISABLE_OS_TASK_SWITCH();
            //send message to audio play main task
            esKRNL_QPost(pPlayDev->msg, msg);
            //release semaphore to wakeup audio play device
            esKRNL_SemQuery(pPlayDev->pSemProc, &tmpSemDat);
            if(tmpSemDat.OSCnt == 0)
            {
                esKRNL_SemPost(pPlayDev->pSemProc);
            }
            pPlayDev->hangup_flag = 1;
            ENABLE_OS_TASK_SWITCH();
            break;
        }

    case AUDIO_USR_MSG_SWITCH_IF_DONE:
        {
            DISABLE_OS_TASK_SWITCH();
            if(pPlayDev->hangup_flag)
            {
                //release semaphore to wakeup audio play device
                esKRNL_SemQuery(pPlayDev->pSemIfChange, &tmpSemDat);
                if(tmpSemDat.OSCnt == 0)
                {
                    esKRNL_SemPost(pPlayDev->pSemIfChange);
                }
                pPlayDev->hangup_flag = 0;
            }
            ENABLE_OS_TASK_SWITCH();
            break;
        }

    case AUDIO_USR_MSG_ADJUST_VOLUME:
        {
            break;
        }
    
    
    case AUDIO_USR_MSG_RESTORE_FS:
        {
            DISABLE_OS_TASK_SWITCH();
            //send message to audio play main task
            esKRNL_QPost(pPlayDev->msg, msg);
            //release semaphore to wakeup audio play device
            esKRNL_SemQuery(pPlayDev->pSemProc, &tmpSemDat);
            if(tmpSemDat.OSCnt == 0)
            {
                esKRNL_SemPost(pPlayDev->pSemProc);
            }
            ENABLE_OS_TASK_SWITCH();
            break;
        }

    case AUDIO_USR_MSG_SET_CHAN_STEREO:
        {
            pPlayDev->channel_mode = AUDIO_DEV_CHANNEL_STEREO;
            break;
        }
    case AUDIO_USR_MSG_SET_CHAN_LEFT:
        {
            pPlayDev->channel_mode = AUDIO_DEV_CHANNEL_LEFT;
            break;
        }
    case AUDIO_USR_MSG_SET_CHAN_RIGHT:
        {
            pPlayDev->channel_mode = AUDIO_DEV_CHANNEL_RIGHT;
            break;
        }
    case AUDIO_USR_MSG_GET_CHAN_MODE:
        {
            return pPlayDev->channel_mode;
        }

    default:
        {
            __wrn("Unknown message type(%x)\n", msg);
            return EPDK_FAIL;
        }
    }

    return EPDK_OK;
}

