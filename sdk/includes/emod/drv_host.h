/*
********************************************************************************************************************
*                                              usb host driver
*
*                              (c) Copyright 2007-2010, javen.China
*										All	Rights Reserved
*
* File Name 	: drv_host.h
*
* Author 		: javen
*
* Version 		: 2.0
*
* Date 			: 2009.07.17
*
* Description 	:
*
* History 		:
*
*
********************************************************************************************************************
*/

#ifndef    __DRV_HOST_H__
#define    __DRV_HOST_H__

//---------------------------------------------------------
//    Device Name
//---------------------------------------------------------
#define  USB_DEVICE_INFO_NAME		"USB_DEV_INFO"	/* USB设备信息 					*/
#define  USB_STORAGE_DEV_NAME       "SCSI_DISK"		/* USB 存储类设备名 			*/
#define	 USB_CDROM_DEV_NAME			"USB_CDROM" 	/* USB 光驱设备 				*/

//---------------------------------------------------------
//     USB HOST IOCTRL COMMAND MASK
//---------------------------------------------------------
#define  USB_USER_CTRL_CMD_MASK		0x0f0000

#define  USB_USER_CTRL_CMD_DEVICE_INFO_MASK	(USB_USER_CTRL_CMD_MASK | 0x1000)
#define  USB_USER_CTRL_CMD_STORAGE_MASK		(USB_USER_CTRL_CMD_MASK | 0x2000)
#define  USB_USER_CTRL_CMD_HID_MASK			(USB_USER_CTRL_CMD_MASK | 0x3000)

//---------------------------------------------------------
//     USB 存储类设备扩展的控制设备
//---------------------------------------------------------
#define	USB_DEVICE_INFO_USER_CMD_GET_DISK_STATUS	(USB_USER_CTRL_CMD_DEVICE_INFO_MASK | 0x00)	/* 读取当前所有lun的读写状态 		*/
#define	USB_DEVICE_INFO_USER_CMD_GET_DEVICE_INFO	(USB_USER_CTRL_CMD_DEVICE_INFO_MASK | 0x01)	/* 获得设备的信息					*/

#define	USB_STORAGE_DEVICE_STATUS_IDLE			0x00 /* USB处于空闲状态 	*/
#define	USB_STORAGE_DEVICE_STATUS_READ			0x01 /* USB处于读状态 	*/
#define	USB_STORAGE_DEVICE_STATUS_WRITE			0x02 /* USB处于写状态 	*/

/* 设备类型。如移动硬盘、U盘、光驱等 */
typedef  enum _USBStorDevType{
	USB_STORAGE_DEVICE_TYPE_UNKOWN = 0,     /* 未知设备     */
	USB_STORAGE_DEVICE_TYPE_HDD,            /* 移动磁盘     */
	USB_STORAGE_DEVICE_TYPE_UDISK,          /* U盘、读卡器  */
	USB_STORAGE_DEVICE_TYPE_CDROM           /* USB光驱      */
}USBStorDevType_t;

#define  USB_HOST_MAX_STRING_LEN		128
typedef struct _usbhDeivceInfo{
	char Vender[USB_HOST_MAX_STRING_LEN];	/* 设备厂商名 	*/
	char Product[USB_HOST_MAX_STRING_LEN];	/* 设备产品名 	*/
	char Serial[USB_HOST_MAX_STRING_LEN];	/* 序列号 		*/

	__s32 HubPortNo;		/* 设备所在的Hub端口号. 0~7: Hub端口号，8~15: Hub级数，16~31: 保留。
							   Hub级数为0，表示没有hub接入 */
	__u32 DeviceType;       /* 设备类型。参考USBStorDevType_t */
	__u8 res[508];
}usbhDeivceInfo_t;

//---------------------------------------------------------
//     USB HOST STORAGE Class Driver IOCTRL COMMAND
//---------------------------------------------------------
#define	USB_STORAGE_USER_CTRL_CMD_GET_CDROM_INFO	(USB_USER_CTRL_CMD_STORAGE_MASK | 0x01)	/* 获得光驱状态 					*/
#define USB_STORAGE_USER_CTRL_CMD_CDROM_PALY		(USB_USER_CTRL_CMD_STORAGE_MASK | 0x02)	/* 让光驱从指定的MSF位置开始播放	*/
#define USB_STORAGE_USER_CTRL_CMD_CDROM_STOP		(USB_USER_CTRL_CMD_STORAGE_MASK | 0x03)	/* 停止播放 						*/
#define USB_STORAGE_USER_CTRL_CMD_CDROM_EJECT		(USB_USER_CTRL_CMD_STORAGE_MASK | 0x04)	/* 弹出光驱							*/
#define USB_STORAGE_USER_CTRL_CMD_CDROM_LOAD		(USB_USER_CTRL_CMD_STORAGE_MASK | 0x05)	/* 装载光碟进光驱 					*/
#define USB_STORAGE_USER_CTRL_CMD_CDROM_PREVENT_MEDIUM_REMOVAL	(USB_USER_CTRL_CMD_STORAGE_MASK | 0x06)	/* 禁止介质移动			*/
#define USB_STORAGE_USER_CTRL_CMD_CDROM_ALLOW_MEDIUM_REMOVAL	(USB_USER_CTRL_CMD_STORAGE_MASK | 0x07)	/* 允许介质移动 		*/
#define USB_STORAGE_USER_CTRL_CMD_CDROM_GET_DRIVE_STATUS		(USB_USER_CTRL_CMD_STORAGE_MASK | 0x08)	/* 获得光驱的状态 		*/

/* 光驱的类型 */
#define  USBH_CDROM_DRIVER_TYPE_UNKOWN			0x00	/* 未知 				*/
#define  USBH_CDROM_DRIVER_TYPE_CDR_RD			0x01	/* CD-R Read Only 		*/
#define  USBH_CDROM_DRIVER_TYPE_CDR_WR			0x02	/* CD-R WR 				*/
#define  USBH_CDROM_DRIVER_TYPE_CDE_RD			0x04	/* CD-E Read Only 		*/
#define  USBH_CDROM_DRIVER_TYPE_CDE_WR			0x08	/* CD-E WR 				*/
#define  USBH_CDROM_DRIVER_TYPE_DVD_ROM_RD		0x10	/* DVD-ROM Read Only 	*/
#define  USBH_CDROM_DRIVER_TYPE_DVDR_RD			0x20	/* DVD-R Read Only 		*/
#define  USBH_CDROM_DRIVER_TYPE_DVDR_WR			0x40	/* DVD-R WR 			*/
#define  USBH_CDROM_DRIVER_TYPE_DVD_RAM_RD		0x80	/* DVD-RAM Read Only 	*/
#define  USBH_CDROM_DRIVER_TYPE_DVD_RAM_WR		0x100	/* DVD-RAM WR 			*/

/* 光碟的类型 */
#define  USBH_MEDIUM_CD_UNKOWN					0x00	/* 未知 				*/
#define  USBH_MEDIUM_CD_DATA_ONLY				0x01	/* 数据光碟 			*/
#define  USBH_MEDIUM_CD_AUDIO_ONLY				0x02	/* 音乐光碟 			*/
#define  USBH_MEDIUM_CD_DATA_AUDIO_COMBINED		0x03	/* 数据音乐混合光碟 	*/
#define  USBH_MEDIUM_CD_PHOTO_CD				0x04	/* 图片光碟 			*/

/* 光驱的状态 */
#define  USBH_CDROM_DRIVE_STATUS_NO_INFORMATION		0x00	/* 缺省值，未知的光驱状态		*/
#define  USBH_CDROM_DRIVE_STATUS_NO_DISC			0x01	/* 光驱关闭，但是没有光碟		*/
#define  USBH_CDROM_DRIVE_STATUS_TRAY_OPEN			0x02	/* 光驱已经打开 				*/
#define  USBH_CDROM_DRIVE_STATUS_NOT_READY			0x03	/* 光碟已经装载，但是介质未就绪	*/
#define  USBH_CDROM_DRIVE_STATUS_DISK_OK			0x04	/* 光碟已经装载，并且介质就绪	*/

/* USB 光驱和光碟信息 */
typedef struct _usbh_CDROM_Info{
	__u32 DriveType;	/* 光驱的类型,每个bit都自己的含义 */
	__u32 DiscType;		/* 光碟的类型 */

	__u8 res[504];
}usbh_CDROM_Info_t;


//---------------------------------------------------------
//     USB HOST HID Class Driver IOCTRL COMMAND
//---------------------------------------------------------
typedef void (* USBHMouse_CallBack)(void *p_arg);
typedef void (* USBHJoystick_CallBack)(void *arg, __s32 *buttom, __s32* stickX, __s32* stickY, __s32* reserve);

/* USB鼠标测试专用 */
#define  USBH_HID_USER_CTRL_CMD_TEST_START	(USB_USER_CTRL_CMD_HID_MASK | 0x00) /* USB鼠标测试命令. 开始 */
#define  USBH_HID_USER_CTRL_CMD_TEST_STOP	(USB_USER_CTRL_CMD_HID_MASK | 0x01) /* USB鼠标测试命令. 结束 */

typedef struct _USBHMouseTest{
	void *buffer;
	USBHMouse_CallBack CallBack;
}USBHMouseTest_t;

/* 用户专用 */
#define USBH_HID_USER_CTRL_CMD_REG          (USB_USER_CTRL_CMD_HID_MASK | 0x10) /* 向USB注册回调函数 */
#define USBH_HID_USER_CTRL_CMD_UNREG        (USB_USER_CTRL_CMD_HID_MASK | 0x11) /* 向USB注销回调函数 */
typedef struct _USBHMouseEvent{
	struct{
		__u8 LeftButton     : 1;		/* 鼠标左键 */
		__u8 RightButton    : 1;		/* 鼠标右键 */
		__u8 MiddleButton   : 1;		/* 鼠标中键 */
		__u8 Button4        : 1;
		__u8 Button5        : 1;
		__u8 Button6        : 1;
		__u8 Button7        : 1;
		__u8 Button8        : 1;
	}Button;

	__s8 X;				/* X 坐标, 相对坐标	*/
	__s8 Y;				/* Y 坐标, 相对坐标	*/
	__s8 Wheel;			/* 鼠标滚轮, >0表示向上滚动, <0表示向下滚动 */

	__u8 res[4];
}USBHMouseEvent_t;

//手柄
#define USBH_HID_USER_CTRL_CMD_JOYSTICK_FUN     (USB_USER_CTRL_CMD_HID_MASK | 0x12) /* 得到手柄键值函数*/
#define USBH_HID_USER_CTRL_CMD_JOYSTICK_ARG     (USB_USER_CTRL_CMD_HID_MASK | 0x13) /* 得到回调函数参数 */

/* USB WIFI专用 */
#define SCAN_AP_LIMIT 50
#define SSID_MAX_WPA_IE_LEN 40
struct wpa_scan_result {
	__u8  bssid[6];
	__u8  ssid[32];						//热点名
	__u32 ssid_len;
	__u8  wpa_ie[SSID_MAX_WPA_IE_LEN];
	__u32 wpa_ie_len;
	__u8  rsn_ie[SSID_MAX_WPA_IE_LEN];
	__u32 rsn_ie_len;
	int   freq; /* MHz */
	__u8  qual_level;					//信号强度
	__s32 is_open;						//是否加密
	__s32 is_support;					//是否支持
};

struct wpa_station_info {
	char ap_name[32];
	char ap_psk[32];
};

#if 1
/*macro for smartconfig*/
#define WLAN_XR819_SMARTCONFIG
typedef struct wlan_drv_config_tag
{
	char 				ssid[128];
	char 				psk[128];
	int 				channel;//for smartconfig client use

}wlan_drv_config_t;
#endif

struct wpa_station_list {
	int ap_num;
	struct wpa_station_info* ap_list;
};

typedef enum e_WIFI_RET_STATUS
{
	WIFI_RET_OK       = 0,		//完成
	WIFI_NEED_CONFIG,			//需要配置热点名和密码
	WIFI_CONFIG_FAIL,			//配置失败, 可能是热点名和密码不正确, 或者热点不存在
	WIFI_LINK_OK,				//链接成功, 可以网络通讯
	WIFI_RET_FAIL     = -1		//出错
}WIFI_RET_STATUS;

#define USBH_WLAN_OPEN					0		/*第一次打开网络系统, return = WIFI_RET_STATUS*/
#define USBH_WLAN_TRIG_SCAN				1		/*刷新热点列表, return = WIFI_RET_STATUS*/
#define USBH_WLAN_GET_SCAN_RESULTS		2		/*得到刷新热点列表, Aux = pnum(指针,得到热点数), pBuffer = struct wpa_scan_result*(热点结构体指针, 大小SCAN_AP_LIMIT)*/
#define USBH_WLAN_SET_AP_NAME			3		/*设置热点名, pBuffer = "热点名"*/
#define USBH_WLAN_SET_AP_PSK			4		/*设置热点密码, pBuffer = "********"*/
#define USBH_WLAN_LINKER				5		/*链接热点*/
#define USBH_WLAN_FROM_TCPIP_CALLBACK	8		/*网络系统使用, 用户不需要关心*/
#define USBH_WLAN_TO_TCPIP_CALLBACK		9		/*网络系统使用, 用户不需要关心*/
#define USBH_WLAN_CLOSE					10		/*网络系统使用, 用户不需要关心*/
#define USBH_WLAN_GET_MAC				13		/*获取wifi MAC地址, pBuffer size == 6*/
#define USBH_WLAN_UP_ACCELERATOR		14		/*提高上传速度, Aux = 1(使能), 0相反*/
#define USBH_WLAN_GET_LINK_STATE		15		/*得到WIFI连接状态, 1是连接, 非1是断开*/
#define USBH_WLAN_UNLINKER				16		/*断开热点, 在连接新的热点之前, 需要执行一次*/
#define USBH_WLAN_AUTO_LINK_LIST		17		/*没有使用*/
#define USBH_WLAN_GET_NAME_LINK_OK		18		/*得到连接成功的WIFI名, pBuffer得到名字的指针, 返回为空说明没有连接到网络*/
#define USBH_WLAN_GET_AP_BSSID_LINK_OK	19		/*得到连接成功的WIFI BSSID, pBuffer得到名字的指针, 返回为空说明没有连接到网络*/
#define USBH_WLAN_GET_PSK_LINK_OK		20		/*得到连接成功的WIFI 密码, pBuffer得到名字的指针, 返回为空说明没有连接到网络*/
#define USBH_WLAN_WPA_CLI_CMD			21		/*wpa_cli*/
#define USBH_WLAN_GET_XR819_CHIID		22		/*唯一ID*/
#define USBH_WLAN_RESET					23		/*reset*/
#define USBH_WLAN_CURRENT_SIG_LEVEL		24		/*GET signal level of current linked AP*/
#if 1
#define USBH_WLAN_SMARTCONFIG		25
#define USBH_WLAN_SMARTCONFIG_RESULTS 26
#define USBH_WLAN_SMARTCONFIG_CLIENT 27
#endif
#endif     //__DRV_UDISK_H__


