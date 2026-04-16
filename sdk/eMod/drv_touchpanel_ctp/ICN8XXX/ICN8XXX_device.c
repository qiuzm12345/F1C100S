#include "drv_touchpanel_i.h"
#include "touchpanel_main.h"
#include "tp_bus_interface.h"
#include "ICN8XXX_device.h"


#if (DEV_TP_SELECT == DEV_TP_ICN8826)
#define MAX_FINGER_NUM 1

#define X_INDEX		1
#define Y_INDEX		3
#define PRESS_INDEX 5
#define EVNID_INDEX 6
#define TOUCH_INDEX		1
#define TOUCH_BYTES		7
#define TOUCH_META_DATA	2
#define DATA_SIZE (TOUCH_META_DATA + MAX_FINGER_NUM * TOUCH_BYTES)

extern __s32 x_revert;
extern __s32 y_revert;
extern __ev_tp_msg_t   drv_tp_msg;
__u8 touch_data[DATA_SIZE];

static  __u16 join_bytes(__u8 a, __u8 b)
{
	__u16 ab = 0;
	ab = ab | a;
	ab = ab << 8 | b;
	return ab;
}


__s32 icn8826_tp_get_data(void)
{
	int rc, i, ret = EPDK_OK;
	u8 touches = 0, pressure = 0, eventid = 0;
	u16 x, y;
	__u8 regaddr[2] = {0x00,0x10};
	
sampling:
	eLIBs_memset(touch_data, 0, sizeof(touch_data));

	__inf("=====icn8826_ts_worker=====\n");
	rc = iic_read_bytes(regaddr, 2, touch_data, DATA_SIZE);
	if(rc != EPDK_OK)
	{
		ret = EPDK_FAIL;
	}

	touches = touch_data[TOUCH_INDEX];
	__inf("-----touches: 0x%X -----\n", touches);

	for(i = 0; i < (touches > MAX_FINGER_NUM ? MAX_FINGER_NUM : touches); i ++)
	{
		y = join_bytes(touch_data[TOUCH_META_DATA + TOUCH_BYTES * i + Y_INDEX + 1], touch_data[TOUCH_META_DATA + TOUCH_BYTES * i + Y_INDEX]);
		x = join_bytes(touch_data[TOUCH_META_DATA + TOUCH_BYTES * i + X_INDEX + 1], touch_data[TOUCH_META_DATA + TOUCH_BYTES * i + X_INDEX]);
		pressure	= touch_data[TOUCH_META_DATA + TOUCH_BYTES * i + PRESS_INDEX];
		eventid	= touch_data[TOUCH_META_DATA + TOUCH_BYTES * i + EVNID_INDEX];
		__inf("*************old_x = %d,old_y = %d pressure = %d eventid = %d**************\n",x,y, touch_data[7], touch_data[8]);

		if(x > 800 || y > 480)
		{
			goto sampling;
		}

		if(1 == x_revert)
		{
			x = tp_private.screen_max_x - x;
		}

		if(1 == y_revert)
		{
			y  = tp_private.screen_max_y - y ;
		}

		tp_private.crt_x[i] = x;
		tp_private.crt_y[i] = y;
		tp_private.crt_pressure[i]	= pressure;
		tp_private.crt_eventid[i]	= eventid;
	}

	if((ICN8XXX_EVENT_ID_NONE == eventid) || (ICN8XXX_EVENT_ID_UP == eventid))
	{
		ret	= EPDK_FAIL;
	}

	switch(tp_private.crt_eventid[0])
	{
		case ICN8XXX_EVENT_ID_NONE:
			drv_tp_msg.msg_type  = EV_TP_ACTION_NULL;
			break;
		case ICN8XXX_EVENT_ID_DOWN:
			drv_tp_msg.msg_type  = EV_TP_PRESS_START;
			break;
		case ICN8XXX_EVENT_ID_MOVE:
			drv_tp_msg.msg_type  = EV_TP_PRESS_MOVE;
			break;
		case ICN8XXX_EVENT_ID_STAY:
			drv_tp_msg.msg_type  = EV_TP_PRESS_HOLD;
			break;
		case ICN8XXX_EVENT_ID_UP:
			drv_tp_msg.msg_type  = EV_TP_ACTION_UP;
			break;
		default:
			drv_tp_msg.msg_type  = EV_TP_ACTION_NULL;
			break;
	}

	drv_tp_msg.speed_dir = 0;
	drv_tp_msg.speed_val = 0;
	drv_tp_msg.xpoint = tp_private.crt_x[0];
	drv_tp_msg.ypoint = tp_private.crt_y[0];

	tp_send_msg(touchpanel_drv.tp_input_dev, &drv_tp_msg);

	return ret;
}

__s32  icn8826_init(void)
{
	__u8 ic_version_main=0, ic_versiono_sub=0;
	__u8 regaddr[2] = {0x00,0x00};
	__s32 ret = EPDK_FAIL;

	regaddr[0] = 0x0A;
	regaddr[1] = 0x00;
	ret = iic_read_bytes(regaddr, 2, &ic_version_main, 1);
	if(EPDK_FAIL == ret)
	{
		__log("icn8826 read main version failed!!!!!!!!!\n");
		return EPDK_FAIL;
	}

	regaddr[0] = 0x0B;
	regaddr[1] = 0x00;
	ret = iic_read_bytes(regaddr, 2, &ic_versiono_sub, 1);
	if(EPDK_FAIL == ret)
	{
		__log("icn8826 read sub version failed!!!!!!!!!\n");
		return EPDK_FAIL;
	}

	__log("icn8826 version:0x%X_%X\n", ic_version_main, ic_versiono_sub);
	return EPDK_OK;
}


#endif

