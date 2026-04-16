#ifndef __HIDDEV_H__
#define __HIDDEV_H__

typedef struct hid_req_list
{
    __u8 *buffer;
    unsigned int pos;
    unsigned int len;
    struct list_head    list;
}hid_req_list_t;

typedef struct _hidrawdev{	
	HidDev_t *HidDev;
	__u32 DevNo;					/* 此设备号							*/
    __u8  ClassName[32];			/* 设备类名, 如"disk" 				*/
    __u8  DevName[32];				/* 此设备名, 如"SCSI_DISK_000"		*/

    /* Disk information */
	__u32 used;                     /* 打开设备计数 					*/
	__dev_devop_t hidrawOp;			/* 设备操作函数 					*/

    /* Disk manager */
    __u8 ThdId;						/* 接收鼠标事件线程的ID 			*/
	USB_OS_HANDLE hidraw_RegHdle;		/* reg时的句柄 						*/
	USB_OS_KERNEL_EVENT *ThreadSemi;

    __u8 Vendor[256];
	__u8 Product[256];
    __u8 Serial[32];

//    __u8 MouseThdId;						/* 接收鼠标事件线程的ID 			*/
    __krnl_event_t * read_lock;
    __krnl_event_t * lock;
    struct list_head in_req_list;
	
	HidRequest_t HidInReq;					/* hid传输请求 						*/
	HidRequest_t HidOutReq;					/* hid传输请求 						*/
	void *Extern;							/* 扩展结构，如MouseDriftControl_t */
}hid_rawdev_t;
#endif
