#ifndef __HDMI_SELECT_H__
#define __HDMI_SELECT_H__

#define  HDMI_TYPE_ANX7150  0
#define  HDMI_TYPE_EP932    1
#define  HDMI_TYPE_EP952    2
#define  HDMI_TYPE_IT66121  3
#define  HDMI_CHIP_SELECT     HDMI_TYPE_EP952
//#define  HDMI_CHIP_SELECT     HDMI_TYPE_IT66121

#define  HDMI_USE_ICC_CHANNEL_0     "b:\\BUS\\TWI0"
#define  HDMI_USE_ICC_CHANNEL_1     "b:\\BUS\\TWI1"
#define  HDMI_USE_ICC_CHANNEL_2     "b:\\BUS\\TWI2"
#define  HDMI_ICC_CHANNEL	        HDMI_USE_ICC_CHANNEL_2

#endif
