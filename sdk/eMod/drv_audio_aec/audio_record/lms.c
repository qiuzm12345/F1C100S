/*
%%LMS Noise Cancellation for speech signal
[primary,Fs,Nbits] = wavread('LMSprimsp.wav');
fref = wavread('LMSrefns.wav');
primary = primary'; fref = fref';
[a1,N] = size(primary);
worder = 10;
w = zeros(1,worder);
mu = 0.005;          %初始化学习算法的步长
output = 0;          %initilize the output

%Zero pad so we can start filter at 0 and not throw of the index
frefpad = [zeros(1,worder -1) fref];

for n = 1:N;
   %offset n so we can reference the correct value in zero-padded fref
   m = n + worder -1;
   frefblock = frefpad(m-worder+1:1:m)';	
   
   refP(n) = w*(frefblock);   
   output(n) = primary(n) - refP(n);
   w = w + mu.*frefblock'.*output(n);            %调整滤波器系数的LMS算法
  
end;
*/
#include <stdio.h>
#include "lms.h"

static __u32 g_cnt = 0;
#define RESET_CNT 25

#define POINTTEST
#ifndef POINTTEST
static float w[2][WORDER]={0,};//两个声道
float mu = 0.005;

int LMS_Init(void)
{
	eLIBs_memset(w, 0, sizeof(w));
	return 1;
}


int LMS(short* primary,short* fref,short* output,int samplenum,int ch,int fs)
{
	
	 
	int i,j;
	float refp;
	short*frefblock;

	int channel;

	if(g_cnt++ > RESET_CNT)
	{
		eLIBs_memset(w, 0, sizeof(w));
		g_cnt = 0;
	}
	
	for(channel = 0 ; channel < ch ; channel++)
	{
		frefblock = fref+channel;
		for(i=0;i<samplenum;i++,frefblock+=ch)
		{
			refp = 0;
			for(j=0;j<WORDER;j++)
			{
				refp +=w[channel][j]*frefblock[j*ch];
			}
			output[i*ch+channel] = primary[i*ch+channel]-refp;
			for(j=0;j<WORDER;j++)
			{
				w[channel][j] = w[channel][j] + mu*frefblock[j*ch]*output[i*ch+channel]/32768/32768;
			}
		}
	}

    return 1;

}
#else
static int w[2][WORDER]={0,};//两个声道

int LMS_Init(void)
{
	eLIBs_memset(w, 0, sizeof(w));
	return 1;
}

int LMS(short* primary,short* fref,short* output,int samplenum,int ch,int fs)
{
#if 0//test 112350
	memcpy(output, primary, samplenum*sizeof(__u16)*ch);
	return 1;
#else
	//float mu = 0.005; 
	int i,j;
	int refp;
	short*frefblock;
	int channel;

	if(g_cnt++ > RESET_CNT)
	{
		eLIBs_memset(w, 0, sizeof(w));
		g_cnt = 0;
	}
	
	for(channel = 0 ; channel < ch ; channel++)
	{
		frefblock = fref+channel;
		for(i=0;i<samplenum;i++,frefblock+=ch)
		{
			refp = 0;
			for(j=0;j<WORDER;j++)
			{
				//refp +=(__int64)(w[j])*frefblock[j]/32768/32768;
				refp +=MULSHIFT32(w[channel][j],(int)(frefblock[j*ch])*4);
			}
			//refp/=4;
			output[i*ch+channel] = primary[i*ch+channel]-refp;
			for(j=0;j<WORDER;j++)
			{
				w[channel][j] = w[channel][j] + (((int)(frefblock[j*ch])*output[i*ch+channel])/32);
			}
		}
	}

    return 1;
    
	#endif

}
#endif
