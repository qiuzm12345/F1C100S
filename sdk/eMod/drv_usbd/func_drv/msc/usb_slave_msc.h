/*
**************************************************************************************************
*                                                                                                *
* MMMMMMMM  MMMMMMM    MMMMMMM  MMMMMMMM    MMMMMMMM       MM      MM    MMMMMMMMMMMMM           *
*    MMM      MMM        MMM      MMM          MM      MM        . MM        MMM        MM       *
*    MMM      MMM        MMM      MMM          MM      MM          MM        MMM        MM.      *
*    MMM      MMM        MMM      MMM          MM    . MM          MM        MMM        MMMM     *
*    MMM      MMM        MMM      MMM          MM      MMMM                  MMM        MM       *
*    MMMMMMMMMMMM        MMM      MMM          MM          MMMM              MMMMMMMMMMM         *
*    MMM      MMM        MMM      MMM          MM              MMMM          MMM          .      *
*    MMM      MMM        MMM      MMM          MM                . MM        MMM          MM     *
*    MMM      MMM        MMM      MMM          .     MM            MMMM      MMM          MMMM   *
*    MMM      MMM        MM        MM                MM            MM.       MMM          MM     *
*    MMM      MMM  .     MM        MM.               MMMM          MM        MMM          MM     *
* MMMMMMMM  MMMMMMM  MM.                MMMMM         MM      MMMM        MMMMMMMMMMMMM.         *
*                                                                                                *
**************************************************************************************************
*/

/*
*******************************************************************************
*                                            Aone project ---- usb peripheral module
*
* File Name : 	usb_slave_msc.h
*
* Author : 		javen & HoLi
*
* Version : 	1.0
*
* Date :    	2008.11.24
*
* Description : file storage
*
* History :
*
*
********************************************************************************************************************
*/
#ifndef	__FUNC_MSC_H__
#define	__FUNC_MSC_H__

#include "epdk.h"

#include "usb_base_types.h"
#include "usb_config.h"

#include "usb_list.h"
#include "usb_ch9.h"

#include "udc_platform_os.h"
#include "usb_slave_interface.h"

#include "do_update_cmd.h"

#include "usbd_udc.h"

#ifdef    USB_DOUBLE_MSC_BUFFER
#define NUM_BUFFERS	2		//双buff
#else
#define NUM_BUFFERS	1		//双buff
#endif

//usb_msc的基本信息
#define    USB_MAX_BUFF_LEN    	(16 * 1024) //16k

#ifdef  USBD_TEST_ONE_LUN
#define    PRESENT_LUN_NUM    	1   //目前挂载的分区个数
#else
#define    PRESENT_LUN_NUM    	4   //目前挂载的分区个数
#endif

struct mod_data_struct{
	int	num_filenames;
	int	num_ros;
	unsigned int nluns;

	int	removable;
	int	can_stall;

	char *transport_parm;
	char *protocol_parm;
	unsigned short	vendor;
	unsigned short	product;
	unsigned short	release;
	unsigned int	buflen;

	int	 transport_type;
	char *transport_name;
	int	 protocol_type;
	char *protocol_name;
};

#define USB_PR_CBI		0x00		// Control/Bulk/Interrupt
#define USB_PR_CB		0x01		// Control/Bulk w/o interrupt
#define USB_PR_BULK		0x50		// Bulk-only

/* USB subclass value = the protocol encapsulation */
#define USB_SC_RBC	0x01		// Reduced Block Commands (flash)
#define USB_SC_8020	0x02		// SFF-8020i, MMC-2, ATAPI (CD-ROM)
#define USB_SC_QIC	0x03		// QIC-157 (tape)
#define USB_SC_UFI	0x04		// UFI (floppy)
#define USB_SC_8070	0x05		// SFF-8070i (removable)
#define USB_SC_SCSI	0x06		// Transparent SCSI


/* Bulk-only data structures */

/* Command Block Wrapper */
struct bulk_cb_wrap {
	u32	Signature;		// Contains 'USBC'
	u32	Tag;			// Unique per command id
	u32	DataTransferLength;	// Size of the data
	u8	Flags;			// Direction in bit 7
	u8	Lun;			// LUN (normally 0)
	u8	Length;			// Of the CDB, <= MAX_COMMAND_SIZE
	u8	CDB[16];		// Command Data Block
};

#define USB_BULK_CB_WRAP_LEN	31
#define USB_BULK_CB_SIG		  	0x43425355	// Spells out USBC
#define USB_BULK_IN_FLAG	  	0x80

/* Command Status Wrapper */
struct bulk_cs_wrap {
	u32	Signature;		// Should = 'USBS'
	u32	Tag;			// Same as original command
	u32	Residue;		// Amount not transferred
	u8	Status;			// See below
};

#define USB_BULK_CS_WRAP_LEN	13
#define USB_BULK_CS_SIG		  	0x53425355	// Spells out 'USBS'
#define USB_STATUS_PASS		 	0
#define USB_STATUS_FAIL		  	1
#define USB_STATUS_PHASE_ERROR 	2

/* Bulk-only class specific requests */
#define USB_BULK_RESET_REQUEST		   	0xff
#define USB_BULK_GET_MAX_LUN_REQUEST	0xfe


/* CBI Interrupt data structure */
struct interrupt_data {
	u8	bType;
	u8	bValue;
};

#define CBI_INTERRUPT_DATA_LEN	 2

/* CBI Accept Device-Specific Command request */
#define USB_CBI_ADSC_REQUEST	0x00


#define MAX_COMMAND_SIZE		16       // Length of a SCSI Command Data Block

/* SCSI commands that we recognize */
#define SC_FORMAT_UNIT			        0x04
#define SC_INQUIRY			          	0x12
#define SC_MODE_SELECT_6		    	0x15
#define SC_MODE_SELECT_10		      	0x55
#define SC_MODE_SENSE_6			        0x1a
#define SC_MODE_SENSE_10		      	0x5a
#define SC_PREVENT_ALLOW_MEDIUM_REMOVAL	0x1e
#define SC_READ_6			         	0x08
#define SC_READ_10			          	0x28
#define SC_READ_12			         	0xa8
#define SC_READ_CAPACITY		    	0x25
#define SC_READ_FORMAT_CAPACITIES		0x23
#define SC_RELEASE			         	0x17
#define SC_REQUEST_SENSE		  		0x03
#define SC_RESERVE			          	0x16
#define SC_SEND_DIAGNOSTIC		        0x1d
#define SC_START_STOP_UNIT		        0x1b
#define SC_SYNCHRONIZE_CACHE			0x35
#define SC_TEST_UNIT_READY		        0x00
#define SC_VERIFY			          	0x2f
#define SC_WRITE_6			          	0x0a
#define SC_WRITE_10			         	0x2a
#define SC_WRITE_12			           	0xaa

/* SCSI Sense Key/Additional Sense Code/ASC Qualifier values */
#define SS_NO_SENSE				                0
#define SS_COMMUNICATION_FAILURE		       	0x040800
#define SS_INVALID_COMMAND			           	0x052000
#define SS_INVALID_FIELD_IN_CDB			    	0x052400
#define SS_LOGICAL_BLOCK_ADDRESS_OUT_OF_RANGE	0x052100
#define SS_LOGICAL_UNIT_NOT_SUPPORTED         	0x052500
#define SS_MEDIUM_NOT_PRESENT			    	0x023a00
#define SS_MEDIUM_REMOVAL_PREVENTED		      	0x055302
#define SS_NOT_READY_TO_READY_TRANSITION	  	0x062800
#define SS_RESET_OCCURRED			         	0x062900
#define SS_SAVING_PARAMETERS_NOT_SUPPORTED	  	0x053900
#define SS_UNRECOVERED_READ_ERROR		      	0x031100
#define SS_WRITE_ERROR				       		0x030c02
#define SS_WRITE_PROTECTED			        	0x072700

#define SS_RESET_CMD_PHASE_ERR					0x064a00
#define SS_RESET_DATA_PHASE_ERR					0x064b00

#define SK(x)		((u8) ((x) >> 16))	// Sense Key byte, etc.
#define ASC(x)		((u8) ((x) >> 8))
#define ASCQ(x)		((u8) (x))

//--udisk 控制命令-------------------------
#define  REQUEST_STATE     0x00

#define transport_is_bbb()	(mod_data.transport_type == USB_PR_BULK)
#define transport_is_cbi()	(mod_data.transport_type == USB_PR_CBI)
#define protocol_is_scsi()	(mod_data.protocol_type == USB_SC_SCSI)

struct lun
{
	int * filp;      			//文件节点，其实就是一个lun
	char  name[8];

	u32 sector_size;
	long long num_sectors;		//本lun的扇区数
	long long file_length;    	//文件的长度

	unsigned char ro ;			//readonly标志, 0: 可读可写，1:只读
	unsigned char prevent_medium_removal ;
	unsigned char registered ;

	u32	sense_data;           	//检测键
	u32	sense_data_info;      	//检测码
	u32	unit_attention_data;  	//lun 被修复
};

#define   backing_file_is_open(curlun)   ((curlun)->filp != NULL)

/* Big enough to hold our biggest descriptor */
#define EP0_BUFSIZE	256
#define DELAYED_STATUS	(EP0_BUFSIZE + 999)	// An impossibly large value

enum fsg_buffer_state {
	BUF_STATE_EMPTY = 0,   //buffer空闲
	BUF_STATE_FULL,        //buffer已经被填充，等待处理
	BUF_STATE_BUSY         //buffer正在被填充
};

/* 用来存放数据的缓冲区 */
struct fsg_buffhd
{
	u32 bh_lock;         					//prorotect the struct
	u8  *buf;                    			//缓冲区首地址
	u32 dma;                     			//dma首地址
	volatile enum fsg_buffer_state	state;	//buff所处状态
	struct fsg_buffhd  *next;      			//下一个buff

	u32  bulk_out_intended_length;

	struct usb_request  *inreq;    			//in请求
	struct usb_request  *outreq;   			//out请求
	volatile int  inreq_busy;      			//请求的状态
	volatile int  outreq_busy;
	volatile int  invalid;
};

//msc所处状态
enum fsg_state {
	FSG_STATE_COMMAND_PHASE = -10,		// This one isn't used anywhere
	FSG_STATE_DATA_PHASE,
	FSG_STATE_STATUS_PHASE,

	FSG_STATE_IDLE = 0,
	FSG_STATE_ABORT_BULK_OUT,
	FSG_STATE_RESET,
	FSG_STATE_INTERFACE_CHANGE,
	FSG_STATE_CONFIG_CHANGE,
	FSG_STATE_DISCONNECT,
	FSG_STATE_EXIT,
	FSG_STATE_TERMINATED,
	FSG_STATE_HALFBUTTOM
};

enum data_direction {
	DATA_DIR_UNKNOWN = 0,
	DATA_DIR_FROM_HOST,
	DATA_DIR_TO_HOST,
	DATA_DIR_NONE
};

#define MSC_ATOMAIC_BITFLAGS_REGISTERED		    0
#define MSC_ATOMAIC_BITFLAGS_CLEAR_BULK_HALTS	1
#define MSC_ATOMAIC_BITFLAGS_SUSPENDED		    2

struct msc_slave_dev
{
	u32 lock;		//prorotect the struct

	struct usb_gadget *gadget;

	struct usb_ep *ep0;
	struct usb_request *ep0req;     	//ep0请求
	volatile unsigned int ep0_req_tag; 	//ctrl cmd 累计
	const char *ep0req_name;       		//ep0的字符串名

	unsigned int  bulk_out_maxpacket;  	//最大输出包
	enum fsg_state  state;		        //msc_slave_dev的状态
	unsigned int exception_req_tag;    	//外来请求标志

	u8 exception_happen_flag;  			//exception发生的flash != 0表示发生
	u8 config, new_config;     			//设备请求命令信息, wValue

	u8 running;             			//设备运行标志
	u8 bulk_in_enabled;    				//bulk_in 使能标志
	u8 bulk_out_enabled;   				//bulk_out 使能标志

	u8 phase_error;            			//状态阶段时调用。其用途是告诉host此次cmd执行失败
	u8 short_packet_received;  			//短包接收标志
	u8 bad_lun_okay;

	unsigned int  atomic_bitflags;

	struct usb_ep  *bulk_in;
	struct usb_ep  *bulk_out;

	struct fsg_buffhd  *next_buffhd_to_fill;  //准备填充的buffer
	struct fsg_buffhd  *next_buffhd_to_drain; //备份data buffer 的数据，供再使用
	struct fsg_buffhd  buffhds[NUM_BUFFERS];  //data buffer

	__krnl_event_t * thread_event;		//只是用来控制thread的sleep/wakeup
	__krnl_event_t * thread_notifier;	//用于thread和insmod/rmmod间的同步
#ifdef USBD_VIRTUAL_ONE_DISK_LUN
	__krnl_event_t * thread_sleep;	//用于thread释放cpu给media使用
#endif

	int cmnd_size;                 //命令长度
	u8  cmnd[MAX_COMMAND_SIZE];    //scsi命令
	enum data_direction	data_dir;
	u32  data_size;                 //cbw中的数据长度
	u32  data_size_from_cmnd;       //scsi 命令请求的数据长度
	u32  tag;
	unsigned int	lun;
	u32  residue;				    //读/写 介质的剩余长度
	u32  usb_amount_left;			//读/写 fifo的剩余长度

	int  cbbuf_cmnd_size;
	u8   cbbuf_cmnd[MAX_COMMAND_SIZE];

	unsigned int	nluns;	      //lun数目
	struct lun		*luns;	      //指向lun结构array
	struct lun		*curlun;
};

#define    MAX_PARTITION_NAME_LEN    8
typedef struct  back_partition{
	char  name[MAX_PARTITION_NAME_LEN];  //分区名
	s32   type;							 //lun号
	u32   is_open;						 //分区是否已经打开
	u32   used;             			 //当前back_partition是否被占用
}back_partition_t;

#define    USB_PART_IDLE      		0x00
#define    USB_PART_SET_CONFIG     	0x01
#define    USB_PART_SUSPEND   		0x02
#define    USB_PART_EXIT   		    0x03
#define    USB_PART_MOUNT   		0x04
#define    USB_PART_RESET   		0x05

typedef struct  partition_manager{
	__krnl_event_t    * part_thd;
	back_partition_t  partition[PRESENT_LUN_NUM];      //分区数组
	back_partition_t  not_mnt_part[PRESENT_LUN_NUM];   //没有加载的分区
	u32   usb_state;
	u32   is_close;					//是否关闭了所有分区
	u32   current_part_num;			//当前已经存在的分区数
	u32   had_not_mount_num;		//当前没有挂载的分区数量
}partition_manager_t;

typedef void (*fsg_routine_t)(struct msc_slave_dev *);

#define STRING_MANUFACTURER  1
#define STRING_PRODUCT       2
#define STRING_SERIAL        3
#define STRING_CONFIG        4
#define STRING_INTERFACE     5

//There is only one configuration.
#define	CONFIG_VALUE		1

/***************************************************/

static int  sleep_thread(struct msc_slave_dev *fsg);
static void wakeup_thread(struct msc_slave_dev *fsg);
static void raise_exception(struct msc_slave_dev *fsg, enum fsg_state new_state);

struct usb_ep * usb_ep_autoconfig (struct usb_gadget *gadget, struct usb_endpoint_descriptor *desc);
void  usb_ep_autoconfig_reset (struct usb_gadget *gadget);
static void handle_exception(struct msc_slave_dev *fsg);
static int do_set_config(struct msc_slave_dev*fsg, u8 new_config);

//分区操作
int open_backing_file(struct lun *curlun,  char *filename);
int close_backing_file(struct lun *curlun);
static void close_all_backing_files(struct msc_slave_dev *fsg);
__u32 USB_OS_READ(void *buff, __u32 offset, __u32 count, void *fp);
__u32 USB_OS_WRITE(void *buf, __u32 offset, __u32 count, void *fp);
#ifdef USBD_VIRTUAL_ONE_DISK_LUN
__u32 USB_OS_VIRTUAL_READ(void *buff, __u32 offset, __u32 count, void *fp);
__u32 USB_OS_VIRTUAL_WRITE(void *buf, __u32 offset, __u32 count, void *fp);
#endif
void  part_callback(u32  state);

s32 func_msc_open(void);
s32 func_msc_close(void);
s32 func_msc_read(void);
s32 func_msc_write(void);
s32 func_msc_ioctl(__s32 cmd, __s32 aux, void *pbuffer);
s32 func_msc_init(void);
s32 func_msc_exit(void);

#endif

