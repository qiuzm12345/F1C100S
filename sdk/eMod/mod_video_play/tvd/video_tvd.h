#ifndef _VIDEO_TVD_H_
#define _VIDEO_TVD_H_

#include "..//video_play.h"


#define TVD_REGS_BASE 0xf1c0b000
#define REG_RD32(reg) (*((volatile __u32 *)(reg)))
#define REG_WR32(reg, value) (*((volatile __u32 *)(reg))  = (value))


#endif
