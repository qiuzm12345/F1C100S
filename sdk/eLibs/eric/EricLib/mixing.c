/*
********************************************************************************
*                                ERIC MODULE
*
*                (c) Copyright 2017-2020, All winners Co,Ld.
*                        All Right Reserved
*
* Author		:  Kingvan
* Date			:  2017/01/20
* Description	:  eric for game
* History:
*		<time> 			<author>	 <version >		<desc>
*	   2017.01.20		Kingvan			1.0			build this file
*
********************************************************************************
*/
#include "mixing.h"

/***********************************************************************************************************************************
>>> for destR in range(256):
	for destG in range(256):
		for destB in range(256):
			for destA in range(256):
				for srcR in range(256):
					for srcG in range(256):
						for srcB in range(256):
							for srcA in range(256):
								if (255*srcA+255*destA-destA*srcA) == 0:
									continue
								R = (destR*destA*255 + 255*srcR*srcA - destA*srcR*srcA) / (255*srcA+255*destA-destA*srcA)
								G = (destG*destA*255 + 255*srcG*srcA - destA*srcG*srcA) / (255*srcA+255*destA-destA*srcA)
								B = (destB*destA*255 + 255*srcB*srcA - destA*srcB*srcA) / (255*srcA+255*destA-destA*srcA)
								A = (255*srcA+destA*255-destA*srcA)/255
								if R < 0 or R > 255 or G < 0 or G > 255 or B < 0 or B > 255 or A < 0 or A > 255:
									print "(%d,%d,%d,%d) (%d,%d,%d,%d)" % (destA, destR, destG, destB, srcA, srcR, srcG, srcB)

***********************************************************************************************************************************/
/**
描述:
	alpha blend图层混合算法
参数:
	__u32* destBuf;		//混合后改变的目标图层BUF
	__s32 destShowX,	//在目标图层上显示的坐标
	__s32 destShowY,	//在目标图层上显示的坐标
	__s32 destW,		//目标图层的宽
	__s32 destH,		//目标图层的高
	__u32* srcBuf,		//源图层的BUF
	__s32 srcW,			//源图层的宽
	__s32 srcH,			//源图层的高
	__s32 srcShowX,		//在源图层上裁剪的坐标
	__s32 srcShowY,		//在源图层上裁剪的坐标
	__s32 srcShowW,		//在源图层上裁剪的宽
	__s32 srcShowH		//在源图层上裁剪的高
返回:
	无
*/
#if 0
void MGPU_Mixing(__s32 destNULL, __u32* destBuf, __s32 destShowX, __s32 destShowY, __s32 destW, __s32 destH, __u32* srcBuf, __s32 srcW, __s32 srcH, __s32 srcShowX, __s32 srcShowY, __s32 srcShowW, __s32 srcShowH)
{
	__s32 w = 0, h = 0;
	__u32 srcPixel, destPixel, index;
	__u8 destA, destR, destG, destB, srcA, srcR, srcG, srcB;

	for(h = 0; h < srcShowH; h++)
	{
		for( w = 0; w < srcShowW; w++)
		{
			index = destW*((destShowY+h)%destH)+((destShowX+w)%destW);
			if( destNULL )
			{
				destB = destG = destR = destA = 0;
			}
			else
			{
				destPixel = destBuf[index];
				destB = (destPixel&0xFF);
				destG = ((destPixel>>8)&0xFF);
				destR = ((destPixel>>16)&0xFF);
				destA = ((destPixel>>24)&0xFF);
			}
			srcPixel = srcBuf[srcW*(srcShowY+h)+(srcShowX+w)];
			srcB = (srcPixel&0xFF);
			srcG = ((srcPixel>>8)&0xFF);
			srcR = ((srcPixel>>16)&0xFF);
			srcA = ((srcPixel>>24)&0xFF);
			
            if((0 == srcA) || (0 == destA && 0 == srcA)) 
			{  
                continue;
            }
			else if(0 == destA)
			{
				destR = srcR;
				destG = srcG;
				destB = srcB;
				destA = srcA;
			}
			else
			{
				destR = (destR*destA*255 + 255*srcR*srcA - destA*srcR*srcA) / (255*srcA+255*destA-destA*srcA);
				destG = (destG*destA*255 + 255*srcG*srcA - destA*srcG*srcA) / (255*srcA+255*destA-destA*srcA);
				destB = (destB*destA*255 + 255*srcB*srcA - destA*srcB*srcA) / (255*srcA+255*destA-destA*srcA);
				destA = (255*srcA+destA*255-destA*srcA)/255;
			}
			destBuf[index] = ((destA<<24)|(destR<<16)|(destG<<8)|(destB));
		}
	}
}
#endif

void MGPU_Mixing_Loop(__u32* destBuf, __s32 destShowX, __s32 destShowY, __s32 destW, __s32 destH, 
						__u32* srcBuf, __s32 srcW, __s32 srcH, __s32 srcShowX, __s32 srcShowY, __s32 srcShowW, __s32 srcShowH)
{
#if 0
	__s32 w = 0, h = 0;
	__u32 srcPixel, destPixel, index, destIndex, srcIndex;
	__u8 destA, destR, destG, destB, srcA, srcR, srcG, srcB;

	for(h = 0; h < srcShowH; h++)
	{
		srcIndex  = srcW*(srcShowY+h)+(srcShowX);
		destIndex = destW*((destShowY+h)%destH);
		for( w = 0; w < srcShowW; w++, srcIndex++)
		{
			index = destIndex+((destShowX+w)%destW);
#if 0
			destPixel = destBuf[index];
			destB = (destPixel&0xFF);
			destG = ((destPixel>>8)&0xFF);
			destR = ((destPixel>>16)&0xFF);
			destA = ((destPixel>>24)&0xFF);

			srcPixel = srcBuf[srcIndex];
			srcB = (srcPixel&0xFF);
			srcG = ((srcPixel>>8)&0xFF);
			srcR = ((srcPixel>>16)&0xFF);
			srcA = ((srcPixel>>24)&0xFF);

            if((0 == srcA) || (destA == 255) || (0 == destA && 0 == srcA) ) 
			{  
                continue;
            }
			else if(0 == destA)
			{
				destR = srcR;
				destG = srcG;
				destB = srcB;
				destA = srcA;
			}
			else
			{				
				destR = (destR*destA*255 + srcR*srcA*(255 - destA)) / (255*(srcA+destA)-destA*srcA);
				destG = (destG*destA*255 + srcG*srcA*(255 - destA)) / (255*(srcA+destA)-destA*srcA);
				destB = (destB*destA*255 + srcB*srcA*(255 - destA)) / (255*(srcA+destA)-destA*srcA);
				destA = (255*(srcA+destA)-destA*srcA)/255;
			}
			destBuf[index] = ((destA<<24)|(destR<<16)|(destG<<8)|(destB));
#else
			destBuf[index] = ((srcBuf[srcIndex] == 0) ? destBuf[index] : srcBuf[srcIndex]);
#endif
		}
	}
#endif
	destShowX = destShowX%destW;
	destShowY = destShowY%destH;
	MGPU_Mixing_NoLoop( destBuf, destShowX, destShowY, destW, destH, srcBuf, srcW, srcH, srcShowX, srcShowY, srcShowW, srcShowH);
	if( (destShowX+srcShowW)>destW )
	{
		MGPU_Mixing_NoLoop( destBuf, 0, destShowY, destW, destH,
				srcBuf,
				srcW, srcH,
				srcShowX+(destW-destShowX), srcShowY,
				destShowX+srcShowW-destW, srcShowH);
	}
}

void MGPU_Mixing_NoLoop(__u32* destBuf, __s32 destShowX, __s32 destShowY, __s32 destW, __s32 destH, 
						__u32* srcBuf, __s32 srcW, __s32 srcH, __s32 srcShowX, __s32 srcShowY, __s32 srcShowW, __s32 srcShowH)
{
	__s32 w = 0, h = 0, sh = 0, sw = 0;
	__u32 destIndex, srcIndex;
#if 0
	__u32 srcPixel, destPixel;
	__u8 destA, destR, destG, destB, srcA, srcR, srcG, srcB;
#endif

	if( destShowX >= destW || destShowY >= destH || (-destShowX) >= srcShowW || (-destShowY) >= srcShowH )
		return;
	if( destShowX < 0 )
	{
		srcShowX -= destShowX;
		srcShowW += destShowX;
		destShowX = 0;
	}
	if( destShowY < 0 )
	{
		srcShowY -= destShowY;
		srcShowH += destShowY;
		destShowY = 0;
	}

	sw = (destShowX+srcShowW)>destW ? (destW-destShowX) : srcShowW;
	sh = (destShowY+srcShowH)>destH ? (destH-destShowY) : srcShowH;

	for(h = 0; h < sh; h++)
	{
		destIndex = destW*((destShowY+h))+((destShowX));
		srcIndex  = srcW*(srcShowY+h)+(srcShowX);
		for( w = 0; w < sw; w++, destIndex++, srcIndex++)
		{
#if 0
			destPixel = destBuf[destIndex];
			destB = (destPixel&0xFF);
			destG = ((destPixel>>8)&0xFF);
			destR = ((destPixel>>16)&0xFF);
			destA = ((destPixel>>24)&0xFF);

			srcPixel = srcBuf[srcIndex];
			srcB = (srcPixel&0xFF);
			srcG = ((srcPixel>>8)&0xFF);
			srcR = ((srcPixel>>16)&0xFF);
			srcA = ((srcPixel>>24)&0xFF);

            if((0 == srcA) || (destA == 255)) 
			{  
                continue;
            }
			else if( 0 == destA )
			{
				destR = srcR;
				destG = srcG;
				destB = srcB;
				destA = srcA;
			}
			else
			{
				destR = (destR*destA*255 + srcR*srcA*(255 - destA)) / (255*(srcA+destA)-destA*srcA);
				destG = (destG*destA*255 + srcG*srcA*(255 - destA)) / (255*(srcA+destA)-destA*srcA);
				destB = (destB*destA*255 + srcB*srcA*(255 - destA)) / (255*(srcA+destA)-destA*srcA);
				destA = (255*(srcA+destA)-destA*srcA)/255;
			}
			destBuf[destIndex] = ((destA<<24)|(destR<<16)|(destG<<8)|(destB));
#else
			destBuf[destIndex] = ((srcBuf[srcIndex] == 0) ? destBuf[destIndex] : srcBuf[srcIndex]);
#endif
		}
	}
}

void MGPU_Mixing_Loop_Blend(__u32* destBuf, __s32 destShowX, __s32 destShowY, __s32 destW, __s32 destH, 
							__u32* srcBuf, __s32 srcW, __s32 srcH, __s32 srcShowX, __s32 srcShowY, __s32 srcShowW, __s32 srcShowH)
{
	destShowX = destShowX%destW;
	destShowY = destShowY%destH;
	MGPU_Mixing_NoLoop_Blend( destBuf, destShowX, destShowY, destW, destH, srcBuf, srcW, srcH, srcShowX, srcShowY, srcShowW, srcShowH);
	if( (destShowX+srcShowW)>destW )
	{
		MGPU_Mixing_NoLoop_Blend( destBuf, 0, destShowY, destW, destH,
			srcBuf,
			srcW, srcH,
			srcShowX+(destW-destShowX), srcShowY,
			destShowX+srcShowW-destW, srcShowH);
	}
}

void MGPU_Mixing_NoLoop_Blend(__u32* destBuf, __s32 destShowX, __s32 destShowY, __s32 destW, __s32 destH, 
								__u32* srcBuf, __s32 srcW, __s32 srcH, __s32 srcShowX, __s32 srcShowY, __s32 srcShowW, __s32 srcShowH)
{
	__s32 w = 0, h = 0, sh = 0, sw = 0;
	__u32 destIndex, srcIndex;
#if 1
	__u32 srcPixel, destPixel;
	__u8 destA, destR, destG, destB, srcA, srcR, srcG, srcB;
#endif

	if( destShowX >= destW || destShowY >= destH || (-destShowX) >= srcShowW || (-destShowY) >= srcShowH )
		return;
	if( destShowX < 0 )
	{
		srcShowX -= destShowX;
		srcShowW += destShowX;
		destShowX = 0;
	}
	if( destShowY < 0 )
	{
		srcShowY -= destShowY;
		srcShowH += destShowY;
		destShowY = 0;
	}

	sw = (destShowX+srcShowW)>destW ? (destW-destShowX) : srcShowW;
	sh = (destShowY+srcShowH)>destH ? (destH-destShowY) : srcShowH;

	for(h = 0; h < sh; h++)
	{
		destIndex = destW*((destShowY+h))+((destShowX));
		srcIndex  = srcW*(srcShowY+h)+(srcShowX);
		for( w = 0; w < sw; w++, destIndex++, srcIndex++)
		{
#if 1
			destPixel = destBuf[destIndex];
			destB = (destPixel&0xFF);
			destG = ((destPixel>>8)&0xFF);
			destR = ((destPixel>>16)&0xFF);
			destA = ((destPixel>>24)&0xFF);

			srcPixel = srcBuf[srcIndex];
			srcB = (srcPixel&0xFF);
			srcG = ((srcPixel>>8)&0xFF);
			srcR = ((srcPixel>>16)&0xFF);
			srcA = ((srcPixel>>24)&0xFF);

			if((0 == srcA) || (destA == 255)) 
			{  
				continue;
			}
			else if( 0 == destA )
			{
				destBuf[destIndex] = srcBuf[srcIndex];
				continue;
			}
			else
			{
				destR = (destR*destA*255 + srcR*srcA*(255 - destA)) / (255*(srcA+destA)-destA*srcA);
				destG = (destG*destA*255 + srcG*srcA*(255 - destA)) / (255*(srcA+destA)-destA*srcA);
				destB = (destB*destA*255 + srcB*srcA*(255 - destA)) / (255*(srcA+destA)-destA*srcA);
				destA = (255*(srcA+destA)-destA*srcA)/255;
			}
			destBuf[destIndex] = ((destA<<24)|(destR<<16)|(destG<<8)|(destB));
#else
			destBuf[destIndex] = ((srcBuf[srcIndex] == 0) ? destBuf[destIndex] : srcBuf[srcIndex]);
#endif
		}
	}
}

void MGPU_Mixing_Cpy(__u32* destBuf, __s32 destShowX, __s32 destShowY, __s32 destW, __s32 destH, 
						__u32* srcBuf, __s32 srcW, __s32 srcH, __s32 srcShowX, __s32 srcShowY, __s32 srcShowW, __s32 srcShowH)
{
	__s32 w = 0, h = 0, sh = 0, sw = 0;
	__u32 destIndex, srcIndex;

	if( destShowX >= destW || destShowY >= destH || (-destShowX) >= srcShowW || (-destShowY) >= srcShowH )
		return;
	if( destShowX < 0 )
	{
		srcShowX -= destShowX;
		srcShowW += destShowX;
		destShowX = 0;
	}
	if( destShowY < 0 )
	{
		srcShowY -= destShowY;
		srcShowH += destShowY;
		destShowY = 0;
	}

	sw = (destShowX+srcShowW)>destW ? (destW-destShowX) : srcShowW;
	sh = (destShowY+srcShowH)>destH ? (destH-destShowY) : srcShowH;

	if( srcBuf == NULL )
	{
		for(h = 0; h < sh; h++)
		{
			destIndex = destW*((destShowY+h))+((destShowX));
			for( w = 0; w < sw; w++, destIndex++)
			{
				destBuf[destIndex] = 0;
			}
		}
	}
	else
	{
		for(h = 0; h < sh; h++)
		{
			destIndex = destW*((destShowY+h))+((destShowX));
			srcIndex  = srcW*(srcShowY+h)+(srcShowX);
			for( w = 0; w < sw; w++, destIndex++, srcIndex++)
			{
				destBuf[destIndex] = srcBuf[srcIndex];
			}
		}
	}
}

#if 0
//原理：仅从两层来看，其关键因素在于上面图层的alpha值，下面图层的alpha值是由1-上面图层的alpha值决定的。
//格式说明：
//
//图片格式为rgba数组，即每个像素4个字节
//图层数组顺序按从上往下排列
//
//clamp()是确保rgba的值在0~255之间的函数：
static __u8 clamp(__s32 val) 
{  
  if (val < 0) return 0;  
  if (val > 255) return 255;  
  return val;  
};  

static __u8 layerMerge(__u8 **layers, __u32 layerCount, __u32 layerWidth, __u32 layerHeight) 
{  

    __u8 isNewLayer = 0;  
    __u32 i, j, byteCount;  
    __u8 *result = layers[0];  
	__u8 *tile;
    __s32 r, g, b, a;  
	float alpha1, alpha2, R, G, B, A;

    byteCount = layerWidth * layerHeight * 4;       /* byte count of each layer */  
	
    if (1 >= layerCount) 
		return 0;  

    for (i = 1; i < layerCount; i++) 
	{  
        tile = layers[i];  
        for (j = 0; j < byteCount;  j += 4) 
		{  
            r = j; 
			g = j + 1; 
			b = j + 2; 
			a = j + 3;  
            if (255 != result[a] && 0 != tile[a]) 
			{  
                isNewLayer = 1;  
            }  
            alpha1 = result[a] / 255.0f;  
            alpha2 = tile[a] / 255.0f;  
            R = result[r] * alpha1 + tile[r] * alpha2 * (1 - alpha1);  
            G = result[g] * alpha1 + tile[g] * alpha2 * (1 - alpha1);  
            B = result[b] * alpha1 + tile[b] * alpha2 * (1 - alpha1);  
            A = 1 - (1 - alpha1) * (1 - alpha2);  
            if (0 == result[a] && 0 == tile[a]) 
			{  
                result[r] = result[g] = result[b] = result[a] = 0;  
            } 
			else 
			{  
                result[r] = clamp((__s32)(R / A) + 0.5);  
                result[g] = clamp((__s32)(G / A) + 0.5);  
                result[b] = clamp((__s32)(B / A) + 0.5);  
                result[a] = clamp((__s32)(A * 255) + 0.5);  
            }  
        }  
    }  
    return isNewLayer;  
}  
#endif




