
#ifndef _POST_PROCESS_COM_H_
#define _POST_PROCESS_COM_H_

#define MaxSpecGroup        (10)


typedef struct __PostProcessSt
{
	short       fadeinoutflag;  //0:normal 1:fade in 2:fade out
	short       VPS;            //-40 - 100, 播放速度为: (1+vps%),所以变速范围是原始速度的0.6~2倍
	short       spectrumflag;   //0 : disable 1:enable
	short       spectrumOutNum;
	short       SpectrumOutval[MaxSpecGroup][32];
	short       UserEQ[11];     //0-10
	int         channal;        //1:mono 2:stereo
	int         samplerate;

	short       *InputPcmBuf;
	int         InputPcmLen;

	short       *OutputPcmBuf;
	int         OutputPcmBufTotLen;
	int         OutputPcmLen;

}PostProcessSt;

extern int do_auPostProc(PostProcessSt *PostProInfo); //0:fail 1:succed

#endif  //_POST_PROCESS_COM_H_
