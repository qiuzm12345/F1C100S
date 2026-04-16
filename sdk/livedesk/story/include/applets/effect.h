
#ifndef  __INTERFACE_SWITCH_EFFECT_H__  
#define  __INTERFACE_SWITCH_EFFECT_H__  
#include "epdk.h"

extern __bool DmpBitBlt(unsigned int *pDest, int nXDest, int nYDest, int nDestWidth, int nDestHeight,
				unsigned int *pSrc,  int nXSrc,  int nYSrc, int nSrcWidth, int nSrcHeight, unsigned int dwRop);//Í¼²ãbuffer¼¯³Éº¯Êý

extern  __s32 __ap_cs_get_fb(__hdle hdl, __disp_fb_t* fb);
extern  __s32 __ap_cs_set_scaler_fb(__hdle hdl, __disp_fb_t* fb);
extern  int scale_move_show(unsigned int *desBuf, unsigned int xStart, unsigned int yStart, unsigned int desWidth,
	unsigned int desHeight, unsigned int *srcBuf, unsigned int xOffset, unsigned int yOffset, unsigned int srcWidth,
	unsigned int srcHeight, void *para,H_LYR  lyr_hw);

extern  int left_to_right_show(unsigned int *desBuf, unsigned int xStart, unsigned int yStart, unsigned int desWidth,
	unsigned int desHeight, unsigned int *srcBuf, unsigned int xOffset, unsigned int yOffset, unsigned int srcWidth,
	unsigned int srcHeight, void *para,H_LYR  lyr_hw);

extern  int radiation_show_GUI(unsigned int *desBuf, unsigned int xStart, unsigned int yStart, unsigned int desWidth,
	unsigned int desHeight, unsigned int *srcBuf, unsigned int xOffset, unsigned int yOffset, unsigned int srcWidth,
	unsigned int srcHeight, void *para,H_LYR  lyr_hw);

extern  int surround_show_GUI(unsigned int *desBuf, unsigned int xStart, unsigned int yStart, unsigned int desWidth,
	unsigned int desHeight, unsigned int *srcBuf, unsigned int xOffset, unsigned int yOffset, unsigned int srcWidth,
	unsigned int srcHeight, void *para,H_LYR  lyr_hw);

extern  int left_to_right_move(unsigned int *desBuf, unsigned int xStart, unsigned int yStart, unsigned int desWidth,
	unsigned int desHeight, unsigned int *srcBuf, unsigned int xOffset, unsigned int yOffset, unsigned int srcWidth,
	unsigned int srcHeight, void *para,H_LYR  lyr_hw)



#endif