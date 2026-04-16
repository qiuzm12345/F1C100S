/*
********************************************************************************
*                                cacti for socket
*
*                (c) Copyright 2011-2017, All winners Co,Ld.
*                        All Right Reserved
*
* FileName		:  cacti_net_io.c
*
* Author		:  Kingvan  <kingvan@allwinnertech.com>
*
* Date			:  2016/01/26
*
* History:
*		<time> 			<author>	 <version >		<desc>
*	   2016/01/26		Kingvan			1.0			build this file
*
********************************************************************************
*/

#include "cacti_i.h"

extern int eLIBs_atoi(const char *s);

int cacti_net_socket_connect_to(const char *host, const char *port)
{
	vine_err_t err;
	int sockClient;
	struct vine_sockaddr_in addrSrv;
	vine_ip_addr_t host_a;
	char link_name[64] = {0};

	wifi_get_linkName(link_name);
	if( 0 == eLIBs_strlen(link_name) )
	{
		return -1;
	}

	//cacti_lock();

	wifi_reset_signal();
	err = vine_dns_gethostbyname(host, &host_a);
	if( err != VINE_ERR_OK )
	{
		CACTI_ERR_DEBUG("[NET IO]:http dns error\n");
		//cacti_unlock();
		return -1;
	}


	wifi_reset_signal();
	sockClient=vine_socket(VINE_AF_INET, VINE_SOCK_STREAM, 0);// AF_INET ..tcp连接
	//初始化连接与端口号
	eLIBs_memset(&addrSrv, 0, sizeof(addrSrv));
	addrSrv.sin_len = sizeof(addrSrv);
	addrSrv.sin_addr.s_addr = host_a.addr;
	addrSrv.sin_family = VINE_AF_INET;
	addrSrv.sin_port = VINE_PP_HTONS(eLIBs_atoi(port));
	wifi_reset_signal();
	err = vine_connect(sockClient, (struct vine_sockaddr*)&addrSrv, sizeof(addrSrv));
	if( err != VINE_ERR_OK )
	{
		CACTI_ERR_DEBUG("[NET SOCKET]:connect web server fail, %d!\n", err);
		vine_closesocket(sockClient);
		//cacti_unlock();
		return -1;
	}

	//cacti_unlock();

	return sockClient;
}

int cacti_net_socket_close(int fd)
{
	if( fd == -1 )
		return -1;

	//cacti_lock();
	__log("\n\n         socket close\n\n\n");
	vine_closesocket(fd);
	//cacti_unlock();

	return 0;
}

int cacti_net_socket_non_block(int fd)
{
	int flags, r;

	if( fd == -1 )
		return -1;

	//cacti_lock();

	wifi_reset_signal();
	flags = vine_fcntl(fd, VINE_F_GETFL, 0);

	if(flags == -1)
	{
		CACTI_ERR_DEBUG("[NET SOCKET]:get non_block fail, %d!\n", flags);
		//cacti_unlock();
		return -1;
	}

	wifi_reset_signal();
	r = vine_fcntl(fd, VINE_F_SETFL, flags | VINE_O_NONBLOCK);
	if(r == -1)
	{
		CACTI_ERR_DEBUG("[NET SOCKET]:set non_block fail, %d!\n", r);
		//cacti_unlock();
		return -1;
	}

	//cacti_unlock();
	return 0;
}

int cacti_net_socket_no_delay(int fd)
{
	int err;
	int val = 1;

	if( fd == -1 )
		return -1;

	//cacti_lock();

	wifi_reset_signal();
	err = vine_setsockopt(fd, VINE_IPPROTO_TCP, VINE_TCP_NODELAY, (const void*)(&val), (int)sizeof(val));

	//cacti_unlock();

	return err;
}

int cacti_net_socket_select(int maxfdp1, void *readset, void *writeset, void *exceptset, void *timeout)
{
	int err;

	//cacti_lock();

	err = vine_select( maxfdp1, (vine_fd_set *)readset, (vine_fd_set *)writeset, (vine_fd_set *)exceptset, (struct vine_timeval *)timeout );

	//cacti_unlock();

	return err;
}

int cacti_net_socket_recv(int fd, void *data, __u32 len)
{
	int ret = 0;
	__u8* data_send = (__u8*)data;
	int index = 0;
	int content_size = len;

	if( fd == -1 )
		return -1;

	//cacti_lock();

	while(content_size > 0)
	{
		wifi_reset_signal();
		//__log("s:%d,%d\n", index, len-index);
		ret = vine_recv(fd, &data_send[index], (len-index)>1024?1024:(len-index), 0);
		//__log("e:%d\n", ret);
		if( ret == 0 || ret == -1 || ret < 1024 )
		{
			if( ret != -1 )
				index += ret;
			else
				index = -1;

			break;
		}
		content_size -= ret;
		index += ret;
	}
	ret = index;

	//cacti_unlock();

	return ret;
}

int cacti_net_socket_send(int fd, void *data, __u32 len)
{
	int ret;
	__u8* data_send = (__u8*)data;
	int totalsend = 0;
	int nbytes = len;

	//cacti_lock();

	while(totalsend < nbytes)
	{
		wifi_reset_signal();
		ret = vine_send(fd, data_send+totalsend, (nbytes-totalsend)>1024?1024:(nbytes-totalsend), 0);
		if(ret==-1)
		{
			CACTI_ERR_DEBUG("[NET SOCKET]:send fail, %d!\n", ret);
			//cacti_unlock();
			return -1;
		}
		totalsend+=ret;
	}

	//cacti_unlock();

	return totalsend;
}



