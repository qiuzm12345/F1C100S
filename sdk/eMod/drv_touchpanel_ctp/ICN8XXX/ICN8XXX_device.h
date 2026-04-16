#ifndef __ICN8XXX_DEVICE_H_DEF_
#define __ICN8XXX_DEVICE_H_DEF_

#define	ICN8XXX_EVENT_ID_NONE	0
#define	ICN8XXX_EVENT_ID_DOWN	1
#define	ICN8XXX_EVENT_ID_MOVE	2
#define	ICN8XXX_EVENT_ID_STAY	3
#define	ICN8XXX_EVENT_ID_UP	4



struct fw_data
{
	u32 offset : 8;
	u32 : 0;
	u32 val;
};

extern __s32 icn8826_tp_get_data(void);
extern __s32 icn8826_init(void);
#endif

