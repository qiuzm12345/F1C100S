/*
*********************************************************************************************************
*											        eMOD
*						            the Easy Portable/Player Develop Kits
*									         mod_wifi sub-system
*
*						        	(c) Copyright 2014-2016, Kingvan.Tong, China
*											 All Rights Reserved
*
* File    : wifi.h
* By      : Kingvan.Tong  <kingvan@allwinnertech.com>
* Version : V1.00
* time    : 2016-02-19
*********************************************************************************************************
*/
#ifndef __WIFI_API_ENTRY_H__
#define __WIFI_API_ENTRY_H__


typedef struct WIFI_API_ENTRY
{
	//初始化WLAN
	__s32 (*ptr_wifi_init)(struct wpa_station_info* wifi_list, int cnt);
	//卸载WLAN
	__s32 (*ptr_wifi_unint)(void);

	//连接指定的WIFI
	WIFI_RET_STATUS (*ptr_wifi_link)(char* ap_name, char* ap_psk);
	//得到正在连接WIFI的名字和信号强度, 由于获取信号强度比较耗时, 所以不要频繁调用, 间隔要大于10秒
	__s32 (*ptr_wifi_get_linkState)(char* link_name, __u8* plevel);
	//这个返回快, 可以频繁调用
	__s32 (*ptr_wifi_get_linkName)(char* link_name);
	//得到WIFI列表, 由于获取列表比较耗时, 所以不要频繁调用, 间隔要大于10秒
	struct wpa_scan_result* (*ptr_wifi_get_scan_list)(int *plist_num);
	//系统可以连接的WIFI名和密码,提供给应用保存列表
	__s32 (*ptr_wifi_get_save_list)(struct wpa_station_info* wifi_list, int cnt);
	//得到MAC地址
	__s32 (*ptr_wifi_get_mac)(char* mac);
	//WIFI硬件拔出后调用, 网卡驱动调用,用户不需要
	__s32 (*ptr_wifi_remove)(void);
	//WIFI硬件插入后调用, 网卡驱动调用,用户不需要
	__s32 (*ptr_wifi_probe)(void);
	//复位触发时间
	void (*ptr_wifi_reset_signal)(void);


	void (*ptr_wifi_ssh_putstr)(const char *str);
	void (*ptr_wifi_ssh_gets)(char *str);
	void (*ptr_wifi_ssh_putarg)(__u32 arg, char format);
	__u8 (*ptr_wifi_ssh_getchar)(void);

	void (*ptr_wifi_get_wifiguid)(char* guid);
	__s32 (*ptr_wifi_suspend)(void);
	__s32 (*ptr_wifi_resume)(void);

	__u32 (*ptr_wifi_ssh_dataready)(void);

	//开启WIFI
	__s32 (*ptr_wifi_open)(void);
	//关闭WIFI
	__s32 (*ptr_wifi_close)(void);
}wifi_api_entry_t;


#ifndef USED_BY_WIFIMOD	                        //not used by mod_wifi module itsef

#define WIFI_ENTRY_TBL      			(0xe7500000   )     //this address is depended on the link address of mod_wifi
#define WIFI_FUNC_ENTRY     			((wifi_api_entry_t *)WIFI_ENTRY_TBL)

#define wifi_init						(WIFI_FUNC_ENTRY->ptr_wifi_init				)
#define wifi_unint						(WIFI_FUNC_ENTRY->ptr_wifi_unint			)
#define wifi_link						(WIFI_FUNC_ENTRY->ptr_wifi_link				)
#define wifi_get_linkState				(WIFI_FUNC_ENTRY->ptr_wifi_get_linkState	)
#define wifi_get_linkName				(WIFI_FUNC_ENTRY->ptr_wifi_get_linkName		)
#define wifi_get_scan_list				(WIFI_FUNC_ENTRY->ptr_wifi_get_scan_list	)
#define wifi_get_save_list				(WIFI_FUNC_ENTRY->ptr_wifi_get_save_list	)
#define wifi_get_mac					(WIFI_FUNC_ENTRY->ptr_wifi_get_mac			)
#define wifi_remove						(WIFI_FUNC_ENTRY->ptr_wifi_remove			)
#define wifi_probe						(WIFI_FUNC_ENTRY->ptr_wifi_probe			)
#define wifi_reset_signal				(WIFI_FUNC_ENTRY->ptr_wifi_reset_signal		)

#define wifi_suspend					(WIFI_FUNC_ENTRY->ptr_wifi_suspend			)
#define wifi_resume						(WIFI_FUNC_ENTRY->ptr_wifi_resume			)

#define wifi_get_wifiguid				(WIFI_FUNC_ENTRY->ptr_wifi_get_wifiguid		)


#define wifi_ssh_putstr					(WIFI_FUNC_ENTRY->ptr_wifi_ssh_putstr		)
#define wifi_ssh_gets					(WIFI_FUNC_ENTRY->ptr_wifi_ssh_gets			)
#define wifi_ssh_putarg					(WIFI_FUNC_ENTRY->ptr_wifi_ssh_putarg		)
#define wifi_ssh_getchar				(WIFI_FUNC_ENTRY->ptr_wifi_ssh_getchar		)
#define wifi_ssh_dataready				(WIFI_FUNC_ENTRY->ptr_wifi_ssh_dataready	)

#define wifi_open						(WIFI_FUNC_ENTRY->ptr_wifi_open				)
#define wifi_close						(WIFI_FUNC_ENTRY->ptr_wifi_close			)

#endif

#endif      /* __WIFI_API_ENTRY_H__ */
