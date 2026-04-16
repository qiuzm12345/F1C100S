#ifndef	__TP_BUS_INTERFACE_H__
#define __TP_BUS_INTERFACE_H__
#include "epdk.h"

__s32 iic_write_16_32(__u8  *addr, __s32 addr_len, __u32 data); // reg aligned by __u16,__u16,__u16
__s32 iic_write_bytes(__u8  *addr, __s32 addr_len, __u8 *data, __s32 data_len);
__s32 iic_read_bytes(__u8  *addr, __s32 addr_len, __u8 *data, __s32 data_len);


#endif

