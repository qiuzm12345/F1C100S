#ifndef _ECHO_EFFECT_H
#define _ECHO_EFFECT_H

#define MAX_ECHOS 16

typedef struct audio_echo_s
{
	int echo_effect_flag;   //bit0:回音消除开关，0:no echo cannel,1:echo cannel
						    //bit1:混音开关。0:no echo effect,1:echo effect;
						    //bit2:voice change flag 0：no voice change，1：voice change
						    //bit3:chorus 0:no chorus,1:chorus
						    //bit4:user voice effect;
	short * ref_ptr;		//mic
	int   ref_SamplesNum;   //sample num
	short * echo_ptr;		//echo record,需要回音消除的数据
	int   echo_SamplesNum;  //sample num
	short * out_ptr;		//out
	int   out_SamplesNum;   //sample num
	int   samplerate;		//采样率
	int   ch;               //通道数
	int   tailLength;		//延迟的bufer大小
	//echo effect
	int   echo_effect_mod;  //for for echo_effect_flag  bit1 delay[1],
							//0,no nothing,1,2,0xff 用户模式,echo effect,外部通过delay[1]传过来的值存放。外部echo_effect_mod无效。
							//因为内部的delay[1]此时有用。外部delay[1]的含义为echo_effect_mod，
	int   in_gain;          //输入增益
	int   out_gain;         //输出增益
	int   num_delays;       //回音次数
	int   delay[MAX_ECHOS]; //回音时间ms,
							//dealy[0],for echo_effect_flag  bit1, if echo_effect_mod==0xff,dealy[0] use,(ms)
							//delay[1],for echo_effect_flag  bit1, 0,no nothing,1,2,0xff 用户模式,echo effect；
							//delay[2],for echo_effect_flag  bit4, user echo_effects mode
	int   decay[MAX_ECHOS]; //比例系数,for echo_effect_flag  bit2,now use for voice change
							//[0]:0,nothing,1,2,3,0xff用户模式
							//[1]:tempo,节拍[-50 100]
							//[2]:pitch,音调[-12 12]
							//[3]:speed,速度[-50 100]
	
	 
}audio_echo_effect;
/***********************************************
* function AudioECHOStart
* init ECHO
* return:
        1:success;
        0:error; 
***********************************************/
int AudioECHOStart(audio_echo_effect* AEC);
/***********************************************
* function AudioECHO
* do ECHO frame
* return:
        1:success;
        0:error; 
***********************************************/
int AudioECHO(audio_echo_effect* AEC);
/***********************************************
* function AudioECHOStop
* end ECHO
* return:
        1:success;
        0:error; 
***********************************************/
int AudioECHOStop(audio_echo_effect* AEC);

#endif//_ECHO_EFFECT_H
