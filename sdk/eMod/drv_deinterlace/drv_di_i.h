
#ifndef  _DRV_MP_I_H_
#define  _DRV_MP_I_H_

#include "epdk.h"

__s32 DRV_DI_MInit(void);
__s32 DRV_DI_MExit(void);
__mp* DRV_DI_MOpen(__u32 mid, __u32 mode);
__s32 DRV_DI_MClose(__mp *mp);
__u32 DRV_DI_MRead(void *pdata, __u32 size, __u32 n, __mp *mp); 
__u32 DRV_DI_MWrite(const void *pdata, __u32 size, __u32 n, __mp *mp);
__s32 DRV_DI_MIoctrl(__mp *mp, __u32 cmd, __s32 aux, void *pbuffer);

extern __dev_devop_t didev_ops;

#endif
