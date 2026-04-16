
#ifndef	___aumixcommon__
#define	___aumixcommon__
typedef	struct __PcmInfo__{
//input infor
	unsigned int		SampleRate;
	short*	PCMPtr;
	unsigned int		PcmLen;//sample num;    inputA和inputB在调用前是要mix的sample数,调用后是剩余没有mix的sample数.
	unsigned int		Chan;
	int		preamp;//-20 -- 20 db	
}PcmInfo, __pcm_info_t;

typedef	struct ___AudioMix__{
//input para
	PcmInfo	*InputA;
	PcmInfo	*InputB;
	PcmInfo	*TempBuf;
	PcmInfo	*Output;
	unsigned int	ByPassflag; //0: need mix A+B ==》A  1：bypass   A==>A
//output para
	short*	MixbufPtr;
	unsigned int	MixLen;
	unsigned int    Mixch;

}AudioMix;
int		do_AuMIX(AudioMix	*AMX);
//return：output sample num
int		AudioResample(PcmInfo *Input,PcmInfo *Output);
//以InputA为基准，输出通道数与InputA相同。返回值为output的sample数, mix时以inputA和inputB的最小sample数为准
int	AudioMixFuc(PcmInfo *InputA,PcmInfo *InputB,PcmInfo *Output) ;
#endif
