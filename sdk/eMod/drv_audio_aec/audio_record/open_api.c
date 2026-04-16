#include "open_api.h"
#include "../audio_libs/echo_effect.h"

#include "drv_audio_i.h"

extern __audio_rec_dev_t      *audio_rec_dev;

/* Private data for SKEL file */
typedef struct echostuff {
	int	counter;
	int	num_delays;
#ifdef ST_POINT
	short	*delay_buf;
	int delay_buflen;
	int	in_gain, out_gain;
	int	delay[MAX_ECHOS], decay[MAX_ECHOS];
#else
	double	*delay_buf;
	float	in_gain, out_gain;
	float	delay[MAX_ECHOS], decay[MAX_ECHOS];
#endif
	st_ssize_t samples[MAX_ECHOS], maxsamples, fade_out;
} *echo_t,echo_s;

/* Private data for SKEL file */


/*
 * Process options
 */
extern echo_s echo_priv;

int st_echo_getopts(eff_t effp, audio_echo_effect* AEC)
{
	//echo_t echo = (echo_t) effp->priv;
	int i;
	float decay_coff = 0.25;

	echo_t echo;
	i = sizeof(struct echostuff);
	effp->priv = &echo_priv;
	//memset(effp->priv,0,i );
	echo = (echo_t) effp->priv;

	//echo->num_delays?a??2?那y角???2?辰aDT??㏒?車谷車??∫???“?㏒
	echo->num_delays = audio_rec_dev->echo_delay_num;
	if(echo->num_delays < 1)
	{
		echo->num_delays = 1;
	}

	if(echo->num_delays > MAX_ECHOS)
	{
		echo->num_delays = MAX_ECHOS;
	}

	__wrn("echo->num_delays:%d\n", echo->num_delays);

	i = 0;

	echo->in_gain	= 1;
	echo->out_gain = 1;
	if(AEC->echo_effect_mod==1)
	{
		echo->delay[0] = 50;
	}
	else if(AEC->echo_effect_mod==2)
	{
		echo->delay[0] = 220;
	}
	else if(AEC->echo_effect_mod==0xff)
	{
		echo->delay[0] = AEC->delay[0];
		if(echo->delay[0]>(ST_MAXDELAY*1000))
		{
			echo->delay[0] = ST_MAXDELAY * 1000;
		}
		else if(echo->delay[0]==0)
		{
			echo->delay[0] = 1;
		}
	}
	else
	{
		AEC->echo_effect_mod = 0;
		return (ST_EOF);
	}

#if 0
	echo->delay[0] *= effp->ininfo.ch;
	echo->decay[0] = 0.3*(1<<MAXPOINT)+MAX45;

	for(i=1;i<echo->num_delays;i++)
	{
		echo->delay[i] = echo->delay[0] *(i+1);
		if(i < 4)
			decay_coff = 0.5;
		else
			decay_coff = 0.75;
		echo->decay[i] = decay_coff *echo->decay[i-1]+MAX45;

	}
#else
	//echo->delay[0] *= effp->ininfo.ch;
	#if  0
		echo->delay[0] =  125 * effp->ininfo.ch;
		for(i=1;i<echo->num_delays;i++)
		{
			echo->delay[i] = echo->delay[0] *(i+1);
		}
	#elif 1


	#if 1//delay2?那y車??∫???“
		for(i = 0 ; i < MAX_ECHOS ; i++)
		{
			echo->delay[i] =  audio_rec_dev->echo_delay[i]* effp->ininfo.ch;
			eLIBs_printf("echo->delay[%d]:%d\n", i, audio_rec_dev->echo_delay[i]);
		}
	#else
		echo->delay[0] =  30 * effp->ininfo.ch;
		echo->delay[1] =  60 * effp->ininfo.ch;
		echo->delay[2] =  180 * effp->ininfo.ch;
		echo->delay[3] =  210 * effp->ininfo.ch;
		echo->delay[4] =  330 * effp->ininfo.ch;
		echo->delay[5] =  360 * effp->ininfo.ch;

		echo->delay[6] =  510 * effp->ininfo.ch;
		echo->delay[7] =  540 * effp->ininfo.ch;
		echo->delay[8] =  690 * effp->ininfo.ch;
		echo->delay[9] =  720 * effp->ininfo.ch;
		echo->delay[10] =  870 * effp->ininfo.ch;
		echo->delay[11] =  900 * effp->ininfo.ch;
		echo->delay[12] =  1050 * effp->ininfo.ch;
		echo->delay[13] =  1080 * effp->ininfo.ch;
		echo->delay[14] =  1230 * effp->ininfo.ch;
		echo->delay[15] =  1260 * effp->ininfo.ch;
	#endif


	#elif 0
		echo->delay[0] =  150 * effp->ininfo.ch;
		echo->delay[1] =  300 * effp->ininfo.ch;
		echo->delay[2] =  450 * effp->ininfo.ch;
		echo->delay[3] =  600 * effp->ininfo.ch;
		echo->delay[4] =  750 * effp->ininfo.ch;
		echo->delay[5] =  900 * effp->ininfo.ch;
		echo->delay[6] =  1050 * effp->ininfo.ch;
		echo->delay[7] =  1200 * effp->ininfo.ch;
		echo->delay[8] =  1350 * effp->ininfo.ch;
		echo->delay[9] =  1500 * effp->ininfo.ch;
		echo->delay[10] =  1650 * effp->ininfo.ch;
		echo->delay[11] =  1800 * effp->ininfo.ch;
		echo->delay[12] =  1950 * effp->ininfo.ch;
		echo->delay[13] =  2100 * effp->ininfo.ch;
		echo->delay[14] =  2250 * effp->ininfo.ch;
		echo->delay[15] =  2400 * effp->ininfo.ch;
	#endif

	#if 0
		echo->decay[0] = 0.6*(1<<MAXPOINT)+MAX45;
		for(i=1;i<echo->num_delays;i++)
		{
			if(i < 4)
				decay_coff = 0.5;
			else if(i < 8)
				decay_coff = 0.65;
			else if(i < 12)
				decay_coff = 0.75;
			else if(i < 14)
				decay_coff = 0.85;
			else
				decay_coff = 0.95;
			echo->decay[i] = decay_coff *echo->decay[i-1]+MAX45;
		}
	#elif 1

		#if 1//decay2?那y車谷車??∫???“
			for(i = 0 ; i < MAX_ECHOS ; i++)
			{
				echo->decay[i] = MAX45 + (1<<MAXPOINT) * ((double)audio_rec_dev->echo_decay[i])/100;
				eLIBs_printf("echo->decay[%d]:%d\n", i, audio_rec_dev->echo_decay[i]);
			}
		#else
			echo->decay[0] = MAX45 + (1<<MAXPOINT) * 0.50;
			echo->decay[1] = MAX45 + (1<<MAXPOINT) * 0.10;
			echo->decay[2] = MAX45 + (1<<MAXPOINT) * 0.40;
			echo->decay[3] = MAX45 + (1<<MAXPOINT) * 0.10;
			echo->decay[4] = MAX45 + (1<<MAXPOINT) * 0.30;
			echo->decay[5] = MAX45 + (1<<MAXPOINT) * 0.10;
			echo->decay[6] = MAX45 + (1<<MAXPOINT) * 0.20;
			echo->decay[7] = MAX45 + (1<<MAXPOINT) * 0.10;
			echo->decay[8] = MAX45 + (1<<MAXPOINT) * 0.10;
			echo->decay[9] = MAX45 + (1<<MAXPOINT) * 0.08;
			echo->decay[10] = MAX45 + (1<<MAXPOINT) * 0.06;
			echo->decay[11] = MAX45 + (1<<MAXPOINT) * 0.05;
			echo->decay[12] = MAX45 + (1<<MAXPOINT) * 0.04;
			echo->decay[13] = MAX45 + (1<<MAXPOINT) * 0.03;
			echo->decay[14] = MAX45 + (1<<MAXPOINT) * 0.02;
			echo->decay[15] = MAX45 + (1<<MAXPOINT) * 0.01;
		#endif


	#elif 0
		echo->decay[0] = MAX45 + (1<<MAXPOINT) * 0.45;
		echo->decay[1] = MAX45 + (1<<MAXPOINT) * 0.35;
		echo->decay[2] = MAX45 + (1<<MAXPOINT) * 0.22;
		echo->decay[3] = MAX45 + (1<<MAXPOINT) * 0.14;
		echo->decay[4] = MAX45 + (1<<MAXPOINT) * 0.10;
		echo->decay[5] = MAX45 + (1<<MAXPOINT) * 0.08;//0.05;
		echo->decay[6] = MAX45 + (1<<MAXPOINT) * 0.07;//0.02;
		echo->decay[7] = MAX45 + (1<<MAXPOINT) * 0.06;//0.01;
		echo->decay[8] = MAX45 + (1<<MAXPOINT) * 0.05;//0.005;
		echo->decay[9] = MAX45 + (1<<MAXPOINT) * 0.04;//0.00125;
		echo->decay[10] = MAX45 + (1<<MAXPOINT) * 0.03;//0.0;
		echo->decay[11] = MAX45 + (1<<MAXPOINT) * 0.02;//0.0;
		echo->decay[12] = MAX45 + (1<<MAXPOINT) * 0.01;
		echo->decay[13] = MAX45 + (1<<MAXPOINT) * 0.005;
		echo->decay[14] = MAX45 + (1<<MAXPOINT) * 0.0;
		echo->decay[15] = MAX45 + (1<<MAXPOINT) * 0.0;
	#endif
#endif

	return (ST_SUCCESS);
}