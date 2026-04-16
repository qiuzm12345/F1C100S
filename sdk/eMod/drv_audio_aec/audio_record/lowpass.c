#define DEFINEHIGHPASS 30
#define DEFINEXGAIN  14
#define MAXCHANNEL 2

//#include <stdio.h>
//#include <math.h>
//#include "assembly.h"

typedef struct __coeff{
	double alphaf;
	double betaf;
	double gammaf;
}coeff;

typedef enum SAMPLERATE_FORMAT {
	SAMPLERATE_FORMAT_UNSUPPORT = -1,
	SAMPLERATE_FORMAT_8000 = 0,
	SAMPLERATE_FORMAT_11025,
	SAMPLERATE_FORMAT_12000,
	SAMPLERATE_FORMAT_16000,
	SAMPLERATE_FORMAT_22050,
	SAMPLERATE_FORMAT_24000,
	SAMPLERATE_FORMAT_32000,
	SAMPLERATE_FORMAT_44100,
	SAMPLERATE_FORMAT_48000,
	SAMPLERATE_FORMAT_96000,
	SAMPLERATE_FORMAT_NUM,
} SAMPLERATE_FORMAT;

#define PASS_5K

#ifdef PASS_5K
coeff coeffnum[SAMPLERATE_FORMAT_NUM] =
{
	{0.935526706991350, -1.866892279711715, 0.875214548253684}, //8000
	{0.952792085363768, -1.90335434048751,  0.907814000967563}, //11025
	{0.956543225556877, -1.911197067426073, 0.914975834801434}, //12000
	{0.967227282714777, -1.93338022587993,  0.935528904979179}, //16000
	{0.976110973497808, -1.951651179964643, 0.95279271402659 },  //22050
	{0.978030479206560, -1.955578240315035, 0.956543676511203}, //24000
	{0.983477203353836, -1.966681385263485, 0.967227428151861}, //32000
	{0.083159869929952, -1.035171209738942, 0.367810689458751}, //44100	
	{0.072230875325753, -1.109228792618427, 0.398152293921439}, //48000
	{0.994461788958195, -1.988892905899653, 0.988954249933127}, //96000
};
#endif

//2:low pass filter
static int alpha = 0;
static int beta = 0;
static int gammaD = 0;
static int yhigh[MAXCHANNEL][2];
static int xhigh[MAXCHANNEL][2];

void lowpassinit(int fs)
{
		int i = 0;
	
		//lowpas
		if(fs>=96000)
		{
			i = SAMPLERATE_FORMAT_96000;
		}
		else if(fs>=48000)
		{
			i = SAMPLERATE_FORMAT_48000;
		}
		else if(fs>=44100)
		{
			i = SAMPLERATE_FORMAT_44100;
		}
		else if(fs>=32000)
		{
			i = SAMPLERATE_FORMAT_32000;
		}
		else if(fs>=24000)
		{
			i = SAMPLERATE_FORMAT_24000;
		}
		else if(fs>=22050)
		{
			i = SAMPLERATE_FORMAT_22050;
		}
		else if(fs>=16000)
		{
			i = SAMPLERATE_FORMAT_16000;
		}
		else if(fs>=12000)
		{
			i = SAMPLERATE_FORMAT_12000;
		}
		else if(fs>=11025)
		{
			i = SAMPLERATE_FORMAT_11025;
		}
		else 
		{
			i = SAMPLERATE_FORMAT_8000;
		}
		alpha = coeffnum[i].alphaf*(1<<DEFINEHIGHPASS);
		beta  = coeffnum[i].betaf*(1<<DEFINEHIGHPASS);
		gammaD = coeffnum[i].gammaf*(1<<DEFINEHIGHPASS);
	
	
	  for(i = 0;i<MAXCHANNEL;i++)
		{
			yhigh[i][0] = 0;
			yhigh[i][1]	= 0;
			xhigh[i][0]	= 0;
			xhigh[i][1]	= 0;
		}
	//return 0;
}




 void lowpass(short* xout,int samplenum,int nch)
{
	int i = 0;
	int ytemp1 = 0;
	int ytemp2 = 0;
	int xtemp1 = 0;
	int xtemp2 = 0;
	int ytemp0 =0;
	int xtemp0 = 0;
	short *x = 0;
	int temp =0;
	int channel = 0;
	for(channel = 0;channel < nch; channel++)
	{
		x = xout +channel;
		ytemp1 = yhigh[channel][0];
	    ytemp2 = yhigh[channel][1];
	    xtemp1 = xhigh[channel][0];
	    xtemp2 = xhigh[channel][1];
		for(i=0;i<samplenum;i++)
		{
			xtemp0 = (int)(*x)<<DEFINEXGAIN;
			// Calculate and store Yi(n)
			ytemp0 =((  // 		= alpha * [x(n)+2*x(n-1) + x(n-2)]
				(signed long long)(alpha) * ( xtemp0   +   2*xtemp1 + xtemp2)
				// 		- beta * y(n-1)  - gamma * y(n-2)
				- (signed long long)(beta) * ytemp1   - (signed long long)( gammaD) *ytemp2
				) >> DEFINEHIGHPASS);		

			temp = (ytemp0 >> DEFINEXGAIN);
			if(temp>0x7fff)
			{
				temp = 0x7fff;
			}
			else if(temp <-32768)
			{
				temp = -32768;
			}
			*x = temp;
			x += nch;
			xtemp2 = xtemp1;
			ytemp2 = ytemp1;
			xtemp1 = xtemp0;
			ytemp1 = ytemp0;
		}
		yhigh[channel][0] = ytemp1;
		yhigh[channel][1] = ytemp2;
		xhigh[channel][0] = xtemp1;
		xhigh[channel][1] = xtemp2;

	}
	
	//return samplenum;
}

