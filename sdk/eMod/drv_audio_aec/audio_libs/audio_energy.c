/*
*********************************************************************************************************
*                                                    eMOD
*                                   the Easy Portable/Player Operation System
*                                              mod_mmp sub-system
*
*                                    (c) Copyright 2008-2009, kevin.z China
*                                              All Rights Reserved
*
* File   : audio_energy.c
* Version: V1.0
* By     : kevin
* Date   : 2009-5-22 11:04
*********************************************************************************************************
*/
#include "audio_energy.h"

#define ABS(x)      ((x)<0? -(x):(x))

/*
*********************************************************************************************************
*                                     CALCULATE AUDIO ENERGY
*
* Description: calculate audio energy;
*
* Arguments  : buf      buffer for audio samples;
*              size     audio sample size;
*
* Returns    : audio energy
*********************************************************************************************************
*/
__u32 CalAudioEnergy(__u8 *buf, __u32 size)
{
	__s16       *pTmpSample = (__s16 *)buf;
	__s32       tmpSampCnt  = size/2, i;
	__u32       tmpEnergy = 0;

	if(!tmpSampCnt)
	{
		return 0;
	}

	for(i=0; i<tmpSampCnt; i++)
	{
		tmpEnergy += (__u32)ABS(*pTmpSample);
		pTmpSample++;
	}
	tmpEnergy /= tmpSampCnt;

	return tmpEnergy;
}

