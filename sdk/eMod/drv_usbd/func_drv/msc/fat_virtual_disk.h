#ifndef __FAT_VIRTUAL_DISK_H__
#define __FAT_VIRTUAL_DISK_H__
#include "usb_config.h"
#include "udc_platform_os.h"
#ifdef USBD_VIRTUAL_ONE_DISK_LUN
#include "fat_virtual_disk_media.h"
#include "fat_virtual_disk_circle_buf.h"
#define USBD_VIRTUAL_DISK_NAME "virtual"
//#define USBD_VIRTUAL_DISK_KAIJI_MUSIC_PATH "D:\\kaiji.wav"
//#define USBD_VIRTUAL_DISK_KAIJI_MUSIC_SECTOR_NUM (20*1024*1024/512)
/*文件名总长度不超过26个字符*/
#define USBD_VIRTUAL_DISK_DEST_FILE_NUM	(32)
#define USBD_VIRTUAL_DISK_DEST_FILE_NAME_PREFIX "BT_Music_"
#define USBD_VIRTUAL_DISK_DEST_FILE_NAME_SUFFIX "wav"

#define USBD_VIRTUAL_DISK_SECTOR_NUM	67108864UL	//32G
//#define USBD_VIRTUAL_DISK_SECTOR_NUM	33554432UL	//16G
//#define USBD_VIRTUAL_DISK_SECTOR_NUM	16777216UL	//8G
//#define USBD_VIRTUAL_DISK_SECTOR_NUM 2097152UL	//1G
#define USBD_VIRTUAL_DEST_FILE_SIZE		(800*1024*1024)
#define USBD_VIRTUAL_LOOP_BUFF_SIZE		(160*1024)//1024对齐
#define USBD_VIRTUAL_LABLE_NAME 		"Allwinner"
int fat_virtual_disk_init(void);
int fat_virtual_disk_deinit(void);

int fat_virtual_disk_read(void *buff, __u32 offset, __u32 count);
#ifdef MEDIA_USE_APPLAYER_SEND_DATA
typedef struct __DEV_virtual_disk
{
    __s32 used;     //user counter
} dev_virtual_disk_t;
#endif
#endif
#endif
