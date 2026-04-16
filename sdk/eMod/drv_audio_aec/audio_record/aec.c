/***************************************************************
A.2 aec.cxx
***************************************************************/
/* aec.cxx
 * Acoustic Echo Cancellation NLMS-pw algorithm
 * Author: Andre Adrian, DFS Deutsche Flugsicherung
 * <Andre.Adrian at dfs.de>
 *
 * Version 1.1
 */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "audio_rec_i.h"
#include "aec.h"
#include "assembly.h"
#include "cedar_malloc.h"
#include "freq_shift.h"

static AEC g_aec[2];//×óÓÒ2¸öÉùµÀ


#define abs(x) (((x)<0) ? (-x) : (x) )

void IIR_HP_IIR_HP(IIR_HP* iir_hp)
{
	memset(iir_hp, 0, sizeof(IIR_HP));
}
void IIR_HP_init(IIR_HP* iir_hp,float alphaTF_) {
	IIR_HP_IIR_HP(iir_hp);
	iir_hp->alphaTF = alphaTF_;
}

int IIR_HP_highpass(IIR_HP* iir_hp,int in) {
/* Highpass = Signal - Lowpass. Lowpass = Exponential Smoothing */
    //iir_hp->lowpassf += iir_hp->alphaTF*(in - iir_hp->lowpassf);
   // return in - iir_hp->lowpassf;
	iir_hp->lowpassf += ((in*655) - iir_hp->lowpassf);
    return in - iir_hp->lowpassf/65536;
}

void IIR_HP6_IIR_HP6(IIR_HP6* iir_hp6)
{
  memset(iir_hp6, 0, sizeof(IIR_HP6));
}

float IIR_HP6_highpass(IIR_HP6* iir_hp6,float in) {
    const float AlphaHp6 = 0.075; /* controls Transfer Frequency */
    const float Gain6   = 1.45f;  /* gain to undo filter attenuation */
	int i;
    iir_hp6->highpassf[0] = in;
    
    for (i = 0; i < 2*POL; ++i) {
      /* Highpass = Signal - Lowpass. Lowpass = Exponential Smoothing */
      iir_hp6->lowpassf[i+1] += AlphaHp6*(iir_hp6->highpassf[i] - iir_hp6->lowpassf[i+1]);
      iir_hp6->highpassf[i+1] = iir_hp6->highpassf[i] - iir_hp6->lowpassf[i+1];
    }
    return Gain6*iir_hp6->highpassf[2*POL];
}


/* Vector Dot Product */
__int64 dotp(int a[], int b[]) {
  __int64 sum0 = 0, sum1 = 0;
  int j;
  __int64 ret;
  int *aptr = a;
  int *bptr = b;
	for (j = 0; j < NLMS_LEN; j+= 2) {
    // optimize: partial loop unrolling
    sum0 = MADD64(sum0,*aptr++,*bptr++);
    sum1 = MADD64(sum1,*aptr++,*bptr++);
  }

  /*for (j = 0; j < NLMS_LEN; j+= 2) {
    // optimize: partial loop unrolling
    sum0 += (__int64)a[j] * (int)b[j];
    sum1 += (__int64)a[j+1] * (int)b[j+1];
  }*/
  //return sum0+sum1;
  ret = sum0 + sum1;
  return ret;
}


/*
 * Algorithm:  Recursive single pole FIR high-pass filter
 *
 * Reference: The Scientist and Engineer's Guide to Digital Processing
 */

//FIR1::FIR1()
//{
//}

void FIR1_init(FIR1* fir1, float preWhiteTransferAlpha)
{
  //double x = exp(-2.0 * M_PI * preWhiteTransferAlpha);//0.043213918263772249774417737171728//2^31

  //fir1->a0 = (1.0f + x) / 2.0f;
  //fir1->a1 = -(1.0f + x) / 2.0f;
  //fir1->b1 = x;
  //fir1->last_in = 0.0f;
  //fir1->last_out = 0.0f;
  fir1->a0 = 0x4588089f;
  fir1->a1 = -fir1->a0;
  fir1->b1 = 0x588089f;
  fir1->last_in = 0;
  fir1->last_out = 0;

}

int FIR1_highpass(FIR1* fir1, int in)  {
	//float out = fir1->a0 * in + fir1->a1 * fir1->last_in + fir1->b1 * fir1->last_out;
	//float out = fir1->a0 * (in - fir1->last_in) + fir1->b1 * fir1->last_out;
    int out = MULSHIFT32(fir1->a0,(in - fir1->last_in)*2) +MULSHIFT32(fir1->b1, fir1->last_out * 2);
	fir1->last_in = in;
	fir1->last_out = out;
	
	return out;
}

void AEC_AEC(AEC* aec)
{
  //hp1.init(0.01f);  /* 10Hz */
  IIR_HP_init(&aec->hp1, 0.01f);
  IIR_HP6_IIR_HP6(&aec->hp0);
  FIR1_init(&aec->Fx, PreWhiteAlphaTF);//Fx.init(PreWhiteAlphaTF);
  FIR1_init(&aec->Fe, PreWhiteAlphaTF);//Fe.init(PreWhiteAlphaTF);

  aec->max_max_x = 0.0f;
  aec->hangover = 0;
  memset(aec->max_x, 0, sizeof(aec->max_x));
  aec->dtdCnt = aec->dtdNdx = 0;

  memset(aec->x, 0, sizeof(aec->x));
  memset(aec->xf, 0, sizeof(aec->xf));
  memset(aec->w, 0, sizeof(aec->w));
  aec->j = NLMS_EXT;
  aec->lastupdate = 0;
  aec->dotp_xf_xf = 0.0f;
}


int AEC_nlms_pw(AEC* aec, int mic, int spk, int update)
{
	int e;
	int ef;
	int mikro_ef;
	int i;
	int *ptr1,*ptr3;
	int *ptr2,*ptr4;
    int d = mic;                // desired signal
  aec->x[aec->j] = spk;
  aec->xf[aec->j] = FIR1_highpass(&aec->Fx,(int)spk);//Fx.highpass(spk);     // pre-whitening of x

  // calculate error value (mic signal - estimated mic signal from spk signal)
  e = d - (dotp(aec->w, aec->x + aec->j)>>32);
   ef = FIR1_highpass(&aec->Fe,(int)e);//Fe.highpass(e);    // pre-whitening of e
  if (update) {
    if (aec->lastupdate) {
      // optimize: iterative dotp(xf, xf)
      aec->dotp_xf_xf += (aec->xf[aec->j]*aec->xf[aec->j] - aec->xf[aec->j+NLMS_LEN-1]*aec->xf[aec->j+NLMS_LEN-1]);
    } else {
      aec->dotp_xf_xf = dotp(aec->xf+aec->j, aec->xf+aec->j);
    }

    // calculate variable step size
    //mikro_ef = 0.5f * ef / aec->dotp_xf_xf;
	mikro_ef = ((__int64)ef<<31) / aec->dotp_xf_xf;

    // update tap weights (filter learning)
    ptr1 = aec->w;
	ptr2 = aec->xf + aec->j;
	ptr3 = aec->w + NLMS_LEN/2;
	ptr4 = aec->xf + aec->j + NLMS_LEN/2;
	for (i = 0; i < NLMS_LEN; i +=2) {
      // optimize: partial loop unrolling
      *ptr1++ += mikro_ef*(*ptr2++);
	  *ptr3++ += mikro_ef*(*ptr4++);
    }
   /*
    for (i = 0; i < NLMS_LEN; i += 2) {
      // optimize: partial loop unrolling
      aec->w[i] += mikro_ef*aec->xf[i+aec->j];
      aec->w[i+1] += mikro_ef*aec->xf[i+aec->j+1];
    }*/
  }
  aec->lastupdate = update;

  if (--aec->j < 0) {
    // optimize: decrease number of memory copies
    aec->j = NLMS_EXT;
    memmove(aec->x+aec->j+1, aec->x, (NLMS_LEN-1)*sizeof(int));
    memmove(aec->xf+aec->j+1, aec->xf, (NLMS_LEN-1)*sizeof(int));
  }

  return e;
}


int AEC_dtd(AEC* aec, int d, int x)
{
  // optimized implementation of max(|x[0]|, |x[1]|, .., |x[L-1]|):
  // calculate max of block (DTD_LEN values)
	int i;
  x = abs(x);
  if (x > aec->max_x[aec->dtdNdx]) {
    aec->max_x[aec->dtdNdx] = x;
    if (x > aec->max_max_x) {
      aec->max_max_x = x;
    }
  }
  if (++aec->dtdCnt >= DTD_LEN) {
    aec->dtdCnt = 0;
    // calculate max of max
    aec->max_max_x = 0;//0.0f;
    for (i = 0; i < NLMS_LEN/DTD_LEN; ++i) {
      if (aec->max_x[i] > aec->max_max_x) {
        aec->max_max_x = aec->max_x[i];
      }
    }
    // rotate Ndx
    if (++aec->dtdNdx >= NLMS_LEN/DTD_LEN) aec->dtdNdx = 0;
    aec->max_x[aec->dtdNdx] = 0;//0.0f;
  }

  // The Geigel DTD algorithm with Hangover timer Thold
  //if (fabsf(d) >= GeigelThreshold * aec->max_max_x) {
  if (100*abs(d) >= 71 * aec->max_max_x) {
    aec->hangover = Thold;
  }

  if (aec->hangover) --aec->hangover;

  if (aec->max_max_x < UpdateThreshold) {
    // avoid update with silence or noise
    return 1;
  } else {
    return (aec->hangover > 0);
  }
}

#define FREQSHIFT
#ifdef FREQSHIFT
static int initflag = 0;
static freq_shift_ref_t freq_shift_t={0};
#endif
int AEC_NewInit(int SampleRate)
{
    int i;

    //DebugPrintf("AEC_NewInit, SampleRate=%d\n", SampleRate);

    for(i = 0 ; i < sizeof(g_aec)/sizeof(g_aec[0]) ; i++)
    {        
        AEC_AEC(&g_aec[i]);
    }
	#ifdef FREQSHIFT
    if(initflag)
    {    	
    	return 1;
    }
	{
	//unsigned char *ptr = (unsigned char*)eLIBs_malloc(1024); 
	}
    memset(&freq_shift_t,0, sizeof(freq_shift_ref_t));
    initflag = 1;
    freq_shift_init(&freq_shift_t,SampleRate);
    #endif
    return 1;
}

int AEC_NewdoAEC(short* ref,short*echo,short*sout,int samples, int channel)
{
  //float s0 = (float)d;
  //float s1 = (float)x;
    int s0 ;
    int s1;
  int update;
  int i = 0;
  int temp = 0;
  short* inref = ref;
  short* inecho = echo;
  short* out = sout;
  int chn;
  #ifdef FREQSHIFT
	freq_shift(&freq_shift_t, ref, sout, samples);

	return samples;
	#endif
  for(chn = 0 ; chn < channel ; chn++)
  {
      inref = ref+chn;
      inecho = echo+chn;
      out = sout+chn;
      
      for(i=0;i<samples;i++)
      {
          s0 = *inref;
          s1 = *inecho;
          // Mic Highpass Filter - telephone users are used to 300Hz cut-off
          //s0 = IIR_HP6_highpass(&aec->hp0, s0);//s0 = hp0.highpass(s0);
        
          // Spk Highpass Filter - to remove DC
          s1 = IIR_HP_highpass(&g_aec[chn].hp1,s1);//s1 = hp1.highpass(s1);

          // Double Talk Detector
          update = !AEC_dtd(&g_aec[chn], s0, s1);

          // Acoustic Echo Cancellation
          s0 = AEC_nlms_pw(&g_aec[chn], s0, s1, update);

          // Acoustic Echo Suppression
    //    if (update) {
    //      // Non Linear Processor (NLP): attenuate low volumes
    //      s0 *= NLPAttenuation;
    //    }

          // Saturation
          *out = CLIPTOSHORT(s0);
          /*if (s0 > MAXPCM) {
            temp =  (int)MAXPCM;
          } else if (s0 < -MAXPCM) {
            temp =  (int)-MAXPCM;
          } else {
                    temp = (int)(s0+0.5);//return (int)roundf(s0);
          }
          *out++ = temp;*/

          inref+=channel;
          inecho+=channel;
          out+=channel;
      }
  }
  
  return samples;

}

int AEC_NewEnd(void)
{
    //DebugPrintf("AEC_NewEnd\n");
    
    freq_shift_end(&freq_shift_t);
    memset(&freq_shift_t,0, sizeof(freq_shift_ref_t));
    memset(g_aec, 0, sizeof(g_aec));
    initflag = 0;

    return 1;
}



//float s0[NUMSAMPLE];
//float s1[NUMSAMPLE];
int AEC_doAEC(AEC* aec, short* ref,short*echo,short*sout,int samples)
{
  //float s0 = (float)d;
  //float s1 = (float)x;
	int s0 ;
	int s1;
  int update;
  int i = 0;
  int temp = 0;
  short* inref = ref;
  short* inecho = echo;
  short* out = sout;
  
  for(i=0;i<samples;i++)
  {
	  s0 = *inref++;
	  s1 = *inecho++;
	  // Mic Highpass Filter - telephone users are used to 300Hz cut-off
	  //s0 = IIR_HP6_highpass(&aec->hp0, s0);//s0 = hp0.highpass(s0);
    
	  // Spk Highpass Filter - to remove DC
	  s1 = IIR_HP_highpass(&aec->hp1,s1);//s1 = hp1.highpass(s1);

	  // Double Talk Detector
	  update = !AEC_dtd(aec, s0, s1);

	  // Acoustic Echo Cancellation
	  s0 = AEC_nlms_pw(aec, s0, s1, update);

	  // Acoustic Echo Suppression
//	  if (update) {
//		// Non Linear Processor (NLP): attenuate low volumes
//		s0 *= NLPAttenuation;
//	  }

	  // Saturation
	  *out++ = CLIPTOSHORT(s0);
	  /*if (s0 > MAXPCM) {
		temp =  (int)MAXPCM;
	  } else if (s0 < -MAXPCM) {
		temp =  (int)-MAXPCM;
	  } else {
				temp = (int)(s0+0.5);//return (int)roundf(s0);
	  }
	  *out++ = temp;*/
  }
  return samples;
}

