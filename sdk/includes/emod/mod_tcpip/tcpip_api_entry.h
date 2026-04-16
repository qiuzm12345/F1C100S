/*
*********************************************************************************************************
*											        eMOD
*						            the Easy Portable/Player Develop Kits
*									         mod_tcpip sub-system 
*
*						        	(c) Copyright 2014-2016, Kingvan.Tong, China
*											 All Rights Reserved
*
* File    : tcpip_api_entry.h
* By      : Kingvan.Tong  <kingvan@allwinnertech.com>
* Version : V1.00
* time    : 2014-07-09
*********************************************************************************************************
*/
#ifndef __TCPIP_API_ENTRY_H__
#define __TCPIP_API_ENTRY_H__

typedef struct TCPIP_API_ENTRY
{
    int (*ptr_accept)(int s, struct vine_sockaddr *addr, vine_socklen_t *addrlen);
    int (*ptr_bind)(int s, const struct vine_sockaddr *name, vine_socklen_t namelen);
    int (*ptr_shutdown)(int s, int how);
    int (*ptr_closesocket)(int s);
    int (*ptr_connect)(int s, const struct vine_sockaddr *name, vine_socklen_t namelen);
    int (*ptr_getsockname) (int s, struct vine_sockaddr *name, vine_socklen_t *namelen);
    int (*ptr_getpeername) (int s, struct vine_sockaddr *name, vine_socklen_t *namelen);
    int (*ptr_setsockopt) (int s, int level, int optname, const void *optval, vine_socklen_t optlen);
    int (*ptr_getsockopt) (int s, int level, int optname, void *optval, vine_socklen_t *optlen);
    int (*ptr_listen)(int s, int backlog);
    int (*ptr_recv)(int s, void *mem, __u32 len, int flags);
    int (*ptr_recvfrom)(int s, void *mem, __u32 len, int flags, struct vine_sockaddr *from, vine_socklen_t *fromlen);
    int (*ptr_send)(int s, const void *dataptr, __u32 size, int flags);
    int (*ptr_sendto)(int s, const void *dataptr, __u32 size, int flags, const struct vine_sockaddr *to, vine_socklen_t tolen);
    int (*ptr_socket)(int domain, int type, int protocol);
    int (*ptr_select)(int maxfdp1, vine_fd_set *readset, vine_fd_set *writeset, vine_fd_set *exceptset, struct vine_timeval *timeout);
    int (*ptr_ioctlsocket)(int s, long cmd, void *argp);
    int (*ptr_read)(int s, void *mem, __u32 len);
    int (*ptr_write)(int s, const void *dataptr, __u32 size);
    int (*ptr_close)(int s);
    int (*ptr_fcntl)(int s, int cmd, int val);

    __u32 (*ptr_ipaddr_addr)(const char *cp);
    void  (*ptr_get_self_ip)(vine_ip_addr_t* ip_addr, vine_ip_addr_t* netmask, vine_ip_addr_t* gw);
    __u32 (*ptr_get_link_status)(void);
    vine_err_t (*ptr_netconn_gethostbyname)(const char *name, vine_ip_addr_t *addr);
    char* (*ptr_ipaddr_ntoa)(const vine_ip_addr_t *addr);

    void (*ptr_netif_suspend_queue)(void);
    void (*ptr_netif_resume_queue)(void);

    __s32 (*ptr_netif_reset_config)(void);

    struct vine_hostent* (*ptr_gethostbyname)(const char *name);
}tcpip_api_entry_t;
    

#ifndef USED_BY_TCPIPMOD	                        //not used by mod_tcpip module itsef

#define TCPIP_ENTRY_TBL      (0xe7000000   )     //this address is depended on the link address of mod_tcpip
#define TCPIP_FUNC_ENTRY     ((tcpip_api_entry_t *)TCPIP_ENTRY_TBL)

#define vine_accept                              	(TCPIP_FUNC_ENTRY->ptr_accept               		)
#define vine_bind                             		(TCPIP_FUNC_ENTRY->ptr_bind               			)
#define vine_shutdown                            	(TCPIP_FUNC_ENTRY->ptr_shutdown               		)
#define vine_closesocket                         	(TCPIP_FUNC_ENTRY->ptr_closesocket              	)
#define vine_connect                             	(TCPIP_FUNC_ENTRY->ptr_connect               		)
#define vine_getsockname                         	(TCPIP_FUNC_ENTRY->ptr_getsockname               	)
#define vine_getpeername                         	(TCPIP_FUNC_ENTRY->ptr_getpeername               	)
#define vine_setsockopt                          	(TCPIP_FUNC_ENTRY->ptr_setsockopt               	)
#define vine_getsockopt                          	(TCPIP_FUNC_ENTRY->ptr_getsockopt               	)
#define vine_listen                             	(TCPIP_FUNC_ENTRY->ptr_listen               		)
#define vine_recv                             		(TCPIP_FUNC_ENTRY->ptr_recv               			)
#define vine_recvfrom                            	(TCPIP_FUNC_ENTRY->ptr_recvfrom               		)
#define vine_send                             		(TCPIP_FUNC_ENTRY->ptr_send               			)
#define vine_sendto                              	(TCPIP_FUNC_ENTRY->ptr_sendto               		)
#define vine_socket                              	(TCPIP_FUNC_ENTRY->ptr_socket               		)
#define vine_select                              	(TCPIP_FUNC_ENTRY->ptr_select               		)
#define vine_ioctlsocket                         	(TCPIP_FUNC_ENTRY->ptr_ioctlsocket               	)
#define vine_read                             		(TCPIP_FUNC_ENTRY->ptr_read               			)
#define vine_write                             		(TCPIP_FUNC_ENTRY->ptr_write               			)
#define vine_close                             		(TCPIP_FUNC_ENTRY->ptr_close               			)
#define vine_fcntl                             		(TCPIP_FUNC_ENTRY->ptr_fcntl               			)

#define vine_ipaddr_addr                            (TCPIP_FUNC_ENTRY->ptr_ipaddr_addr     				)
#define vine_get_self_ip                           	(TCPIP_FUNC_ENTRY->ptr_get_self_ip					)
#define vine_get_link_status                        (TCPIP_FUNC_ENTRY->ptr_get_link_status				)
#define vine_dns_gethostbyname                      (TCPIP_FUNC_ENTRY->ptr_netconn_gethostbyname		)
#define vine_ip_ntoa                                (TCPIP_FUNC_ENTRY->ptr_ipaddr_ntoa					)

#define vine_netif_suspend_queue					(TCPIP_FUNC_ENTRY->ptr_netif_suspend_queue			)
#define vine_netif_resume_queue 					(TCPIP_FUNC_ENTRY->ptr_netif_resume_queue			)

#define vine_netif_reset_config 					(TCPIP_FUNC_ENTRY->ptr_netif_reset_config			)

#define vine_gethostbyname 							(TCPIP_FUNC_ENTRY->ptr_gethostbyname				)

#endif

#endif      /* __TCPIP_API_ENTRY_H__ */
