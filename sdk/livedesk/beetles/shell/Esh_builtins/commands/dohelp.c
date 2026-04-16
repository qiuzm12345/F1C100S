/*
*********************************************************************************************************
*											        ePDK
*						            the Easy Portable/Player Develop Kits
*									          shell application
*                                     The command execute function
*
* File    : dohelp.c
* By      : sunny
* Version : V2.00                                                                         2009.3.3
*********************************************************************************************************
*/

#include    "Esh_shell_private.h"

#include "willow_show.h"

static void str_upper(char* str)
{
	if( str == NULL )
		return;

	while(*str)
	{
		*str = ((*str) - 0x20 * (((*str) >= 'a') && ((*str) <= 'z')));
		str++;
	}
}

#define BW_RECV_UNIT 1420

char* lz_main(char* playurl);

void* BBC_init(const char* isfirst, const char* lastTime, const char* guid);
void BBC_exit(void* param);

static int bw_checksum( __u8* data, __u32 len )
{
	__u32 i = 0, sum = 0;

	for( i = 0; i < len-4; i++ )
	{
		sum += data[i];
	}
	if( sum != *((__u32*)(&data[i])) )
	{
		__log("sum wrong:0x%x != 0x%x%x%x%x, %d\n", sum, data[i+3], data[i+2], data[i+1], data[i], i);
		return -1;
	}
	else
	{
		return 0;
	}
}

static void bw_create_checksum( __u8* data, __u32 len )
{
	__u32 i = 0, sum = 0;

	for( i = 0; i < len-4; i++ )
	{
		data[i] = esKSRV_Random(32767);
		sum += data[i];
	}
	data[i]   = (sum&0xFF);
	data[i+1] = ((sum>>8)&0xFF);
	data[i+2] = ((sum>>16)&0xFF);
	data[i+3] = ((sum>>24)&0xFF);

	__log("sum:0x%02x%02x%02x%02x\n", data[i+3], data[i+2], data[i+1], data[i]);
}
	int sockClient = -1;
	char g_ip_addr[16];
	char ssid[256]={0,};
	char psk[256]={0,};
	struct pingpara
	{
	 char 		ip[64];
	 int 		numb;
	};

	struct socketpara
	{
	 char 		ip[64];
	 int 		time;
	};

	char html_text[409600]={0,};
	//char psk[256];
	static void ThreadFun_bw_cr(void* lpThreadParameter)
	{
		__s8 err = -1;
		//int sockClient;
		struct vine_sockaddr_in addrSrv;
		char data_temp[1420];
		int ret, recv_max = 0;
		__u32 t_n,b_n;
		struct socketpara soctpara;

		memcpy(&soctpara,lpThreadParameter,sizeof(struct socketpara));
		__log("ip:%s time(%d)s\n",soctpara.ip,soctpara.time);


	/*Try_ThreadFun_bw_cr:*/

		err = -1;
		sockClient = vine_socket(VINE_AF_INET, VINE_SOCK_STREAM, 0);
		eLIBs_memset(&addrSrv, 0, sizeof(addrSrv));
		addrSrv.sin_len = sizeof(addrSrv);
		addrSrv.sin_addr.s_addr = vine_ipaddr_addr(soctpara.ip);
		addrSrv.sin_family = VINE_AF_INET;
		addrSrv.sin_port = VINE_PP_HTONS(2323);

		while( err != 0 )
		{
			err = vine_connect(sockClient, (struct vine_sockaddr*)&addrSrv, sizeof(addrSrv));
			__log("connect err=%d\n");
		}

		__log("connect %s , ret=%d\n", soctpara.ip, err);

		while(1)
		{
			if(esKRNL_TDelReq(EXEC_prioself) == OS_TASK_DEL_REQ)
			{
				__log("delete ThreadFun_wx task!\n");
				break;
			}

			t_n = esKRNL_TimeGet();
			b_n = t_n;
			recv_max = 0;
			__log("start band width test!, %d\n", sockClient);

			while(1)
			{

				ret = vine_recv(sockClient, data_temp, BW_RECV_UNIT, 0);
				if( ret <= 0 )
				{
					__log("read socket fail, %d\n", ret);
					ret = 0;
					break;
				}

				recv_max += ret;

				if( esKRNL_TimeGet()-t_n >= 100 )
				{
					__log("recv:%d Kbits/s\n", ((recv_max*100)/(esKRNL_TimeGet()-t_n))*8/1024 );
					t_n = esKRNL_TimeGet();
					recv_max = 0;
				}

				if(esKRNL_TimeGet()-b_n >= soctpara.time *100)
					{

					__log("read socket timeup!!\n");
					break;
					}
			}

			//while(1) do_sleep(1000);

			//vine_close(sockClient);
			//esKRNL_TDel(EXEC_prioself);
			break;
		}

		vine_close(sockClient);

		esKRNL_TDel(EXEC_prioself);
	}
	//client send
	static void ThreadFun_bw_cs(void* lpThreadParameter)
	{
		__s8 err = -1;
		//int sockClient;
		struct vine_sockaddr_in addrSrv;
		char data_temp[1420];
		int ret, recv_max = 0;
		__u32 t_n,b_n;
		struct socketpara soctpara;

		memcpy(&soctpara,lpThreadParameter,sizeof(struct socketpara));
		__log("ip:%s time(%d)s\n",soctpara.ip,soctpara.time);

	/*Try_ThreadFun_bw_cs:*/

		err = -1;
		sockClient = vine_socket(VINE_AF_INET, VINE_SOCK_STREAM, 0);
		eLIBs_memset(&addrSrv, 0, sizeof(addrSrv));
		addrSrv.sin_len = sizeof(addrSrv);
		addrSrv.sin_addr.s_addr = vine_ipaddr_addr(soctpara.ip);
		addrSrv.sin_family = VINE_AF_INET;
		addrSrv.sin_port = VINE_PP_HTONS(2323);

		while( err != 0 )
		{
			err = vine_connect(sockClient, (struct vine_sockaddr*)&addrSrv, sizeof(addrSrv));
			__log("connect err=%d\n");
		}

		__log("connect %s , ret=%d\n", soctpara.ip, err);

		while(1)
		{
			if(esKRNL_TDelReq(EXEC_prioself) == OS_TASK_DEL_REQ)
			{
				__log("delete ThreadFun_wx task!\n");
				break;
			}

			t_n = esKRNL_TimeGet();

			b_n = t_n;
			recv_max = 0;
			__log("start band width test!, %d\n", sockClient);
			while(1)
			{
				ret = vine_send(sockClient, data_temp, BW_RECV_UNIT, 0);
				if( ret <= 0 )
				{
					__log("send socket fail, %d\n", ret);
					ret = 0;
					break;
				}

				recv_max += ret;

				if( esKRNL_TimeGet()-t_n >= 100 )
				{
					__log("recv:%d Kbits/s\n", ((recv_max*100)/(esKRNL_TimeGet()-t_n))*8/1024 );
					t_n = esKRNL_TimeGet();
					recv_max = 0;
				}
				if(esKRNL_TimeGet()-b_n >= soctpara.time)
				{
				__log("send socket timeup!!\n");
				break;
				}
			}

			//while(1) do_sleep(1000);

			//vine_close(sockClient);
			break;
		}

		vine_close(sockClient);

		esKRNL_TDel(EXEC_prioself);
	}
	//#elif 0//udp server
	static void ThreadFun_bw_ur(void* lpThreadParameter)
	{
		struct vine_sockaddr_in LocalAddr;
		struct vine_sockaddr_in FromAddr;
		vine_socklen_t FromLen;
		int sockfd, ret, RecvLen;
		vine_fd_set readset;
		struct vine_timeval timeout;
		char data[1420];

		eLIBs_memset(&LocalAddr, 0, sizeof(LocalAddr));
		LocalAddr.sin_len = sizeof(LocalAddr);
		LocalAddr.sin_family = VINE_AF_INET;
		LocalAddr.sin_port = VINE_PP_HTONS(2323);
		//LocalAddr.sin_addr.s_addr = VINE_IPADDR_ANY;

		eLIBs_memset(&FromAddr, 0, sizeof(FromAddr));
		FromLen = sizeof(FromAddr);   /* must init here */

		sockfd = vine_socket(VINE_AF_INET, VINE_SOCK_DGRAM, VINE_IPPROTO_UDP);
		if (sockfd < 0)
		{
			__log("create socket fail.\n");
			return;
		}

		ret = vine_bind(sockfd,(struct vine_sockaddr*)&LocalAddr, sizeof(LocalAddr)) ;
		if (ret < 0)
		{
			vine_close(sockfd);
			__log("bind socket fail.\n");
			return;
		}

		while(1)
		{
			if(esKRNL_TDelReq(EXEC_prioself) == OS_TASK_DEL_REQ)
			{
				__log("delete ThreadFun_wx task!\n");
				break;
			}

			VINE_FD_ZERO(&readset);
			VINE_FD_SET(sockfd, &readset);

			timeout.tv_sec = 1;
			timeout.tv_usec = 0;
			ret = vine_select(sockfd+1, &readset, NULL, NULL, &timeout);
			if (ret == 0)
				continue; /* time out */

			if(VINE_FD_ISSET(sockfd, &readset))
			{
				/* has data for reading */
				RecvLen = vine_recvfrom(sockfd, data, 1420, 0, (struct vine_sockaddr*)&FromAddr, &FromLen);
				if (RecvLen <= 0) {
					__log("recvfrom() return %d\n", RecvLen);
				}
				else
				{
					data[RecvLen] = '\0';
					__log("%s\n", data);
				}
			}

		}

		esKRNL_TDel(EXEC_prioself);
	}

//UDP send
	static void ThreadFun_bw_us(void* lpThreadParameter)
	{
		struct vine_sockaddr_in LocalAddr;
		struct vine_sockaddr_in ToAddr;
		vine_socklen_t FromLen;
		int sockfd, RecvLen;
		char data[1420];
		struct socketpara soctpara;

		memcpy(&soctpara,lpThreadParameter,sizeof(struct socketpara));
		__log("ip:%s s\n",soctpara.ip);

		eLIBs_memset(&LocalAddr, 0, sizeof(LocalAddr));
		LocalAddr.sin_len = sizeof(LocalAddr);
		LocalAddr.sin_family = VINE_AF_INET;
		LocalAddr.sin_port = VINE_PP_HTONS(2323);


		//LocalAddr.sin_addr.s_addr = VINE_IPADDR_ANY;

		eLIBs_memset(&ToAddr, 0, sizeof(ToAddr));
		FromLen = sizeof(ToAddr);   /* must init here */
		ToAddr.sin_addr.s_addr = vine_ipaddr_addr(soctpara.ip);
		ToAddr.sin_port = VINE_PP_HTONS(5001);
		ToAddr.sin_family = VINE_AF_INET;

		sockfd = vine_socket(VINE_AF_INET, VINE_SOCK_DGRAM, VINE_IPPROTO_UDP);
		if (sockfd < 0)
		{
			__log("create socket fail.\n");
			return;
		}
#if 0
		ret = vine_bind(sockfd,(struct vine_sockaddr*)&LocalAddr, sizeof(LocalAddr)) ;
		if (ret < 0)
		{
			vine_close(sockfd);
			__log("bind socket fail.\n");
			return;
		}
#endif
		eLIBs_memset(data,0xaa,1420);


		while(1)
		{
			if(esKRNL_TDelReq(EXEC_prioself) == OS_TASK_DEL_REQ)
			{
				__log("delete ThreadFun_wx task!\n");
				break;
			}

			//VINE_FD_ZERO(&sendset);
			//VINE_FD_SET(sockfd, &sendset);

			//timeout.tv_sec = 1;
			//timeout.tv_usec = 0;
			//ret = vine_select(sockfd+1, NULL, &sendset, NULL, &timeout);
			//if (ret == 0)
			//	continue; /* time out */


			//if(VINE_FD_ISSET(sockfd, &sendset))
			{
				/* has data for reading */
				RecvLen = vine_sendto(sockfd, data, 1420, 0, (struct vine_sockaddr*)&ToAddr, FromLen);
				if (RecvLen <= 0) {
					__log("send() return %d\n", RecvLen);
				}
				else
				{
					esKRNL_TimeDly(10);
				}
			}

		}

		esKRNL_TDel(EXEC_prioself);
	}
	//#else//tcp server
	static void ThreadFun_bw_sr(void* lpThreadParameter)
	{
		int client_sock,i=0;
		__s8 err = -1;
		//int sockClient;
		struct vine_sockaddr_in addrSrv, client_addr;
		char data_temp[1420];
		int ret,  recv_max = 0;
		__u32 t_n, fromlen,b_n;
		char *sname;
		struct socketpara soctpara;

		memcpy(&soctpara,lpThreadParameter,sizeof(struct socketpara));
		__log("ip:%s time(%d)s\n",soctpara.ip,soctpara.time);

	/*Try_ThreadFun_bw_sr:*/

		err = -1;
		sockClient = vine_socket(VINE_AF_INET, VINE_SOCK_STREAM, 0);
		eLIBs_memset(&addrSrv, 0, sizeof(addrSrv));
		addrSrv.sin_len = sizeof(addrSrv);
		addrSrv.sin_addr.s_addr = vine_ipaddr_addr(soctpara.ip);
		addrSrv.sin_family = VINE_AF_INET;
		addrSrv.sin_port = VINE_PP_HTONS(2323);

		vine_bind(sockClient, (struct vine_sockaddr*)&addrSrv, sizeof(addrSrv));

		vine_listen(sockClient, 1);

		fromlen = sizeof(struct vine_sockaddr_in);
		client_sock = vine_accept(sockClient, (struct vine_sockaddr*)&client_addr, &fromlen);

		__log("connect %s , ret=%d\n", soctpara.ip, err);

		while(1)
		{
			if(esKRNL_TDelReq(EXEC_prioself) == OS_TASK_DEL_REQ)
			{
				__log("delete ThreadFun_wx task!\n");
				break;
			}

			t_n = esKRNL_TimeGet();
			b_n = t_n;
			recv_max = 0;
			__log("start band width test!, %d\n", sockClient);
			while(1)
			{
				ret = vine_recv(client_sock, data_temp, BW_RECV_UNIT, 0);
				if( ret <= 0 )
				{
					__log("read socket fail, %d\n", ret);
					ret = 0;
					break;
				}

				if(NULL!=(sname = eLIBs_strstr(data_temp,"AP_NAME ")))
				{

				__log("AP_NAME, %s\n",sname+8);

				while(*(sname+8+i) !='\0')
				{
				ssid[i] = *(sname+8+i);
				i++;
				}

				ssid[i] = '\0';
				__log("AP SSID is  %s\n",ssid);

				//break;
				}

				//__log("sname is  %p\n",sname);
				i=0;
				if(NULL!=(sname = eLIBs_strstr(data_temp,"PASSWORD ")))
				{

				__log("PASSWORD, %s\n",sname+9);
				while(*(sname+9+i) !='\0')
				{
				psk[i] = *(sname+9+i);
				i++;
				}
				psk[i] = '\0';
				__log("AP psk is  %s\n",psk);
				break;
				}

				recv_max += ret;

				if( esKRNL_TimeGet()-t_n >= 100 )
				{
					__log("recv:%d Kbits/s\n", ((recv_max*100)/(esKRNL_TimeGet()-t_n))*8/1024 );
					t_n = esKRNL_TimeGet();
					recv_max = 0;
				}
				if(esKRNL_TimeGet()-b_n >= soctpara.time*100)
				{
				__log("recv socket timeup!!\n");
				break;
				}
			}

			//while(1) do_sleep(1000);

			//vine_close(client_sock);
			//vine_close(sockClient);
			break;
		}

		vine_close(client_sock);
		vine_close(sockClient);

		esKRNL_TDel(EXEC_prioself);
	}
	//server recv ap
	static void ThreadFun_bw_sr_ap(void* lpThreadParameter)
	{
		int client_sock,i=0;
		//int sockClient;
		struct vine_sockaddr_in addrSrv, client_addr;
		char data_temp[1420];
		int ret, recv_max = 0;
		__u32 t_n, fromlen;
		char *sname;


	/*Try_ThreadFun_bw_sr:*/

		sockClient = vine_socket(VINE_AF_INET, VINE_SOCK_STREAM, 0);
		eLIBs_memset(&addrSrv, 0, sizeof(addrSrv));
		addrSrv.sin_len = sizeof(addrSrv);
		addrSrv.sin_addr.s_addr = vine_ipaddr_addr("192.168.1.1");
		addrSrv.sin_family = VINE_AF_INET;
		addrSrv.sin_port = VINE_PP_HTONS(2323);

		__log("ThreadFun_bw_sr_ap\n");

		vine_bind(sockClient, (struct vine_sockaddr*)&addrSrv, sizeof(addrSrv));

		vine_listen(sockClient, 1);

		fromlen = sizeof(struct vine_sockaddr_in);
		client_sock = vine_accept(sockClient, (struct vine_sockaddr*)&client_addr, &fromlen);

		//__log("connect %s , ret=%d\n",lpThreadParameter, err);

		while(1)
		{
			if(esKRNL_TDelReq(EXEC_prioself) == OS_TASK_DEL_REQ)
			{
				__log("delete ThreadFun_wx task!\n");
				break;
			}

			t_n = esKRNL_TimeGet();
			recv_max = 0;
			__log("start band width test!, %d\n", sockClient);
			while(1)
			{
				ret = vine_recv(client_sock, data_temp, BW_RECV_UNIT, 0);
				if( ret <= 0 )
				{
					__log("read socket fail, %d\n", ret);
					ret = 0;
				}
				if(NULL!=(sname = eLIBs_strstr(data_temp,"AP_NAME ")))
				{

					__log("AP_NAME, %s\n",sname+8);

					while(*(sname+8+i) !='\0')
					{
					ssid[i] = *(sname+8+i);
					i++;
					}

					ssid[i] = '\0';
					__log("AP SSID is  %s\n",ssid);

					//break;
				}

			//	__log("sname is  %p\n",sname);
				i=0;
				if(NULL!=(sname = eLIBs_strstr(data_temp,"PASSWORD ")))
				{

					__log("PASSWORD, %s\n",sname+9);
					while(*(sname+9+i) !='\0')
					{
					psk[i] = *(sname+9+i);
					i++;
					}
					psk[i] = '\0';
					__log("AP psk is  %s\n",psk);
					break;
				}

				recv_max += ret;

				if( esKRNL_TimeGet()-t_n >= 100 )
				{
					__log("recv:%d Kbits/s\n", ((recv_max*100)/(esKRNL_TimeGet()-t_n))*8/1024 );
					t_n = esKRNL_TimeGet();
					recv_max = 0;
				}
			}

			//while(1) do_sleep(1000);
			__log("soct close	client_sock\n");
			vine_close(client_sock);
			__log("soct close	sockClient\n");
			vine_close(sockClient);
			break;
		}

		//vineap_close(client_sock);
		//vineap_close(sockClient);

		esKRNL_TDel(EXEC_prioself);
	}
	//server send
	static void ThreadFun_bw_ss(void* lpThreadParameter)
	{
		int client_sock;
		__s8 err = -1;
		//int sockClient;
		struct vine_sockaddr_in addrSrv, client_addr;
		char data_temp[1420];
		int ret, recv_max = 0;
		__u32 t_n, fromlen,b_n;
		struct socketpara soctpara;

		memcpy(&soctpara,lpThreadParameter,sizeof(struct socketpara));
		__log("ip:%s time(%d)s\n",soctpara.ip,soctpara.time);

	/*Try_ThreadFun_bw_ss:*/

		err = -1;
		sockClient = vine_socket(VINE_AF_INET, VINE_SOCK_STREAM, 0);
		eLIBs_memset(&addrSrv, 0, sizeof(addrSrv));
		addrSrv.sin_len = sizeof(addrSrv);
		addrSrv.sin_addr.s_addr = vine_ipaddr_addr(lpThreadParameter);
		addrSrv.sin_family = VINE_AF_INET;
		addrSrv.sin_port = VINE_PP_HTONS(2323);

		vine_bind(sockClient, (struct vine_sockaddr*)&addrSrv, sizeof(addrSrv));

		vine_listen(sockClient, 1);

		fromlen = sizeof(struct vine_sockaddr_in);
		client_sock = vine_accept(sockClient, (struct vine_sockaddr*)&client_addr, &fromlen);

		__log("connect %s , ret=%d\n", lpThreadParameter, err);

		while(1)
		{
			if(esKRNL_TDelReq(EXEC_prioself) == OS_TASK_DEL_REQ)
			{
				__log("delete ThreadFun_wx task!\n");
				break;
			}

			t_n = esKRNL_TimeGet();
			b_n = t_n;
			recv_max = 0;
			__log("start band width test!, %d\n", sockClient);
			while(1)
			{
				ret = vine_send(client_sock, data_temp, BW_RECV_UNIT, 0);
				if( ret <= 0 )
				{
					__log("send socket fail, %d\n", ret);
					ret = 0;
					break;
				}

				recv_max += ret;

				if( esKRNL_TimeGet()-t_n >= 100 )
				{
					__log("recv:%d Kbits/s\n", ((recv_max*100)/(esKRNL_TimeGet()-t_n))*8/1024 );
					t_n = esKRNL_TimeGet();
					recv_max = 0;
				}
				if(esKRNL_TimeGet()-b_n >= soctpara.time*100)
				{
				__log("recv socket timeup!!\n");
				break;
				}
			}

			//while(1) do_sleep(1000);
			//vine_close(client_sock);
			//vine_close(sockClient);
			break;
		}

		vine_close(client_sock);
		vine_close(sockClient);

		esKRNL_TDel(EXEC_prioself);
	}

#if 1//tcp client
static void ThreadFun_bw(void* lpThreadParameter)
{
	__s8 err = -1;
	//int sockClient;
	struct vine_sockaddr_in addrSrv;
	char data_temp[1420];
	int ret, recv_max = 0;
	__u32 t_n;

/*Try_ThreadFun_bw:*/

	err = -1;
	sockClient = vine_socket(VINE_AF_INET, VINE_SOCK_STREAM, 0);
	eLIBs_memset(&addrSrv, 0, sizeof(addrSrv));
	addrSrv.sin_len = sizeof(addrSrv);
	addrSrv.sin_addr.s_addr = vine_ipaddr_addr("192.168.3.16");
	addrSrv.sin_family = VINE_AF_INET;
	addrSrv.sin_port = VINE_PP_HTONS(2323);

	while( err != 0 )
	{
		err = vine_connect(sockClient, (struct vine_sockaddr*)&addrSrv, sizeof(addrSrv));
		__log("connect err=%d\n");
	}

	__log("connect 192.168.3.16 , ret=%d\n", err);

	while(1)
	{
		if(esKRNL_TDelReq(EXEC_prioself) == OS_TASK_DEL_REQ)
		{
			__log("delete ThreadFun_wx task!\n");
			break;
		}

		t_n = esKRNL_TimeGet();
		recv_max = 0;
		__log("start band width test!, %d\n", sockClient);
		while(1)
		{
			ret = vine_recv(sockClient, data_temp, BW_RECV_UNIT, 0);
			if( ret <= 0 )
			{
				__log("read socket fail, %d\n", ret);
				ret = 0;
			}

			recv_max += ret;

			if( esKRNL_TimeGet()-t_n >= 100 )
			{
				__log("recv:%d Kbits/s\n", ((recv_max*100)/(esKRNL_TimeGet()-t_n))*8/1024 );
				t_n = esKRNL_TimeGet();
				recv_max = 0;
			}
		}

		while(1) do_sleep(1000);

		//vine_close(sockClient);

	}

	vine_close(sockClient);

	esKRNL_TDel(EXEC_prioself);
}
#elif 1//udp server
static void ThreadFun_bw(void* lpThreadParameter)
{
	struct vine_sockaddr_in LocalAddr;
	struct vine_sockaddr_in FromAddr;
	vine_socklen_t FromLen;
	int sockfd, ret, RecvLen;
	vine_fd_set readset;
	struct vine_timeval timeout;
	char data[1028];

	eLIBs_memset(&LocalAddr, 0, sizeof(LocalAddr));
	LocalAddr.sin_len = sizeof(LocalAddr);
	LocalAddr.sin_family = VINE_AF_INET;
	LocalAddr.sin_port = VINE_PP_HTONS(2323);
	//LocalAddr.sin_addr.s_addr = VINE_IPADDR_ANY;

	eLIBs_memset(&FromAddr, 0, sizeof(FromAddr));
	FromLen = sizeof(FromAddr);   /* must init here */

	sockfd = vine_socket(VINE_AF_INET, VINE_SOCK_DGRAM, VINE_IPPROTO_UDP);
	if (sockfd < 0)
	{
		__log("create socket fail.\n");
		return;
	}

	ret = vine_bind(sockfd,(struct vine_sockaddr*)&LocalAddr, sizeof(LocalAddr)) ;
	if (ret < 0)
	{
		vine_close(sockfd);
		__log("bind socket fail.\n");
		return;
	}

	while(1)
	{
		if(esKRNL_TDelReq(EXEC_prioself) == OS_TASK_DEL_REQ)
		{
			__log("delete ThreadFun_wx task!\n");
			break;
		}

		VINE_FD_ZERO(&readset);
		VINE_FD_SET(sockfd, &readset);

		timeout.tv_sec = 1;
		timeout.tv_usec = 0;
		ret = vine_select(sockfd+1, &readset, NULL, NULL, &timeout);
		if (ret == 0)
			continue; /* time out */

		if(VINE_FD_ISSET(sockfd, &readset))
		{
			/* has data for reading */
			RecvLen = vine_recvfrom(sockfd, data, 1024, 0, (struct vine_sockaddr*)&FromAddr, &FromLen);
			if (RecvLen <= 0) {
				__log("recvfrom() return %d\n", RecvLen);
			}
			else
			{
				data[RecvLen] = '\0';
				__log("%s\n", data);
			}
		}

	}

	esKRNL_TDel(EXEC_prioself);
}
#else//tcp server
static void ThreadFun_bw(void* lpThreadParameter)
{
	int client_sock;
	vine_err_t err = -1;
	//int sockClient;
	struct vine_sockaddr_in addrSrv, client_addr;
	char data_temp[1028];
	int ret, recv_unit = 0, recv_max = 0;
	__u32 t_n, fromlen;

Try_ThreadFun_bw:

	err = -1;
	sockClient = vine_socket(VINE_AF_INET, VINE_SOCK_STREAM, 0);
	eLIBs_memset(&addrSrv, 0, sizeof(addrSrv));
	addrSrv.sin_len = sizeof(addrSrv);
	addrSrv.sin_addr.s_addr = vine_ipaddr_addr("192.168.3.15");
	addrSrv.sin_family = VINE_AF_INET;
	addrSrv.sin_port = VINE_PP_HTONS(5001);

	vine_bind(sockClient, (struct vine_sockaddr*)&addrSrv, sizeof(addrSrv));

	vine_listen(sockClient, 1);

	fromlen = sizeof(struct vine_sockaddr_in);
	client_sock = vine_accept(sockClient, (struct vine_sockaddr*)&client_addr, &fromlen);

	__log("connect 192.168.3.15 , ret=%d\n", err);

	while(1)
	{
		if(esKRNL_TDelReq(EXEC_prioself) == OS_TASK_DEL_REQ)
		{
			__log("delete ThreadFun_wx task!\n");
			break;
		}

		t_n = esKRNL_TimeGet();
		recv_max = 0;
		__log("start band width test!, %d\n", sockClient);
		while(1)
		{
			ret = vine_recv(client_sock, data_temp, BW_RECV_UNIT, 0);
			if( ret <= 0 )
			{
				__log("read socket fail, %d\n", ret);
				ret = 0;
			}

			recv_max += ret;

			if( esKRNL_TimeGet()-t_n >= 100 )
			{
				__log("recv:%d Kbits/s\n", ((recv_max*100)/(esKRNL_TimeGet()-t_n))*8/1024 );
				t_n = esKRNL_TimeGet();
				recv_max = 0;
			}
		}

		while(1) do_sleep(1000);

		vine_close(client_sock);
		vine_close(sockClient);

	}

	vine_close(client_sock);
	vine_close(sockClient);

	esKRNL_TDel(EXEC_prioself);
}
#endif
#if  1 // ping
//#include "lwip/ip.h"
//#include "lwip/def.h"
//#include "lwip/stats.h"
//#include "lwip/snmp.h"
#define printf __log
typedef unsigned char           uint8_t;
typedef signed char             int8_t;
typedef unsigned short          uint16_t;
typedef signed short            int16_t;
typedef unsigned int            uint32_t;
typedef signed int              int32_t;
typedef unsigned long long      uint64_t;
typedef signed long long        int64_t;

typedef unsigned int            uintptr_t;
typedef unsigned int            size_t;

typedef uint8_t         u8_t;
typedef int8_t          s8_t;
typedef uint16_t        u16_t;
typedef int16_t         s16_t;
typedef uint32_t        u32_t;
typedef int32_t         s32_t;
typedef uintptr_t       mem_ptr_t;
#ifndef __size_t
typedef unsigned int        __size_t;
#endif

#define BUFFER_SIZE 1024
#define ICMPH_TYPE_SET(hdr, t) ((hdr)->type = (t))
#define ICMPH_CODE_SET(hdr, c) ((hdr)->code = (c))
#define ICMP_ECHO 8    /* echo */
#define PING_ID        0xAFAF
typedef unsigned short	u_short;
static u16_t ping_seq_num;
static u32_t ping_time;

__packed struct icmp_echo_hdr{
  u8_t type;
  u8_t code;
  u16_t chksum;
  u16_t id;
  u16_t seqno;
};
static u16_t
lwip_standard_chksum(void *dataptr, u16_t len)
{
  u32_t acc;
  u16_t src;
  u8_t *octetptr;

  acc = 0;
  /* dataptr may be at odd or even addresses */
  octetptr = (u8_t*)dataptr;
  while (len > 1) {
	/* declare first octet as most significant
	   thus assume network order, ignoring host order */
	src = (*octetptr) << 8;
	octetptr++;
	/* declare second octet as least significant */
	src |= (*octetptr);
	octetptr++;
	acc += src;
	len -= 2;
  }
  if (len > 0) {
	/* accumulate remaining octet */
	src = (*octetptr) << 8;
	acc += src;
  }
  /* add deferred carry bits */
  acc = (acc >> 16) + (acc & 0x0000ffffUL);
  if ((acc & 0xffff0000UL) != 0) {
	acc = (acc >> 16) + (acc & 0x0000ffffUL);
  }
  /* This maybe a little confusing: reorder sum using htons()
	 instead of ntohs() since it has a little less call overhead.
	 The caller must invert bits for Internet sum ! */
  return VINE_PP_HTONS((u16_t)acc);
}

/** Prepare a echo ICMP request */
static void
ping_prepare_echo( struct icmp_echo_hdr *iecho, u16_t len)
{
  size_t i;
  size_t data_len = len - sizeof(struct icmp_echo_hdr);

  ICMPH_TYPE_SET(iecho, ICMP_ECHO);
  ICMPH_CODE_SET(iecho, 0);
  iecho->chksum = 0;
  iecho->id     = PING_ID;
  iecho->seqno  = VINE_PP_HTONS(++ping_seq_num);

  /* fill the additional data buffer with some data */
  for(i = 0; i < data_len; i++) {
	((char*)iecho)[sizeof(struct icmp_echo_hdr) + i] = (char)i;
  }

  iecho->chksum = ~lwip_standard_chksum(iecho, len);

}

void test_gethost(void* argv)
{
#if 1
	vine_ip_addr_t host_a;
	struct pingpara pingpa;

	memcpy(&pingpa,argv,sizeof(struct pingpara));
	__log("ip:%s num(%d)\n",pingpa.ip,pingpa.numb);



	vine_dns_gethostbyname(pingpa.ip, &host_a);
	__log("host_a: 0x%x \n",host_a.addr);

#endif
}
int ping(char* argv)
{
int fd;
struct vine_sockaddr_in sin;

int buf_size;
int buf2_size;
char * buf;
char * buf2;
int len,i;
struct icmp_echo_hdr *iecho;
vine_ip_addr_t host_a;
struct pingpara pingpa;

//创建套接字
fd = vine_socket(VINE_PF_INET,VINE_SOCK_RAW,1);
if(fd<0)
{
printf("create socket error\n");
return -1;
}
//wifi_reset_signal();

//opt = 9000;
//vine_setsockopt(fd, VINE_SOL_SOCKET, VINE_SO_RCVTIMEO/*SO_RCVTIMEO*/, &opt, sizeof(int));
memcpy(&pingpa,argv,sizeof(struct pingpara));
__log("ip:%s num(%d)\n",pingpa.ip,pingpa.numb);

eLIBs_memset(&sin,0,sizeof(sin));
//sin.sin_port = VINE_PP_HTONS(1111);

 buf_size = sizeof(struct icmp_echo_hdr) + 32;
 buf2_size = sizeof(struct icmp_echo_hdr) + 32;

buf = (char*)eLIBs_malloc(buf_size);
buf2 = (char*)eLIBs_malloc(buf_size);

iecho = (struct icmp_echo_hdr*)buf;
ping_prepare_echo(iecho,buf_size);

//设置IP
//tmp=1;
vine_dns_gethostbyname(pingpa.ip, &host_a);
//wifi_reset_signal();

//设置IP过程
eLIBs_memset(&sin,0,sizeof(sin));
sin.sin_family = VINE_AF_INET;
//sin.sin_addr.s_addr=  vine_ipaddr_addr("112.80.248.73");
sin.sin_addr.s_addr= host_a.addr;// vine_ipaddr_addr(argv);
i=0;
printf("ip:%s",pingpa.ip);
while(1)
{
	if(esKRNL_TDelReq(EXEC_prioself) == OS_TASK_DEL_REQ)
	{
		__log("delete ThreadFun_wx task!\n");
		break;
	}
	//wifi_reset_signal();
	eLIBs_memset(buf2,0,buf2_size);
//发送
if( vine_sendto(fd,buf,buf_size,0,( struct vine_sockaddr* )&sin,sizeof(struct vine_sockaddr_in) )<0)
{
printf("sendto fail\n");
vine_close(fd);
break;
//return -1;
}
esKRNL_TimeDly(100);
//wifi_reset_signal();
//接收
if( vine_recvfrom(fd,buf2,buf2_size,0x08/*MSG_DONTWAIT*/,(struct vine_sockaddr*)&sin,&len)<0)
{
 printf("\nping timeout\n");
 //return -1;
}
else
{
printf("\nreceived buf2_size=%d\n",buf2_size);
printf("Reply from:%d.%d.%d.%d\n",buf2[12],buf2[13],buf2[14],buf2[15]);
}
//for(i=0;i<buf2_size;i++)
//	printf("%02x ",buf2[i]);

esKRNL_TimeDly(10);
if(i < pingpa.numb)
	i++;
else
{
	__log("Ping Done!\n");
	break;
}
}
vine_closesocket(fd);

//while(1) esKRNL_TimeDly(100);
esKRNL_TDel(EXEC_prioself);

return 0;
}

#endif

static __u8			mid_mod_xr819;
static __mp			*mod_xr819;
static __s32 xr819_open(void)
{
	//加载模块
	mid_mod_xr819 = esMODS_MInstall("d:\\mod\\net.mod", 0);
	if(!mid_mod_xr819)
	{
		__log("net.mod install fail!\n");
		return -1;
	}
	else
	{
		//开启模块
		mod_xr819 = esMODS_MOpen(mid_mod_xr819, 0);
		if(mod_xr819 == 0)
		{
			__log("net.mod start fail!\n");
			esMODS_MClose(mod_xr819);
			mod_xr819 = NULL;
			return -1;
		}
	}
	return 0;
}

static void xr819_close(void)
{
	//关闭模块
	if( mod_xr819 )
	{
		esMODS_MClose(mod_xr819);
		mod_xr819 = NULL;
	}
	//卸载模块
	if( mid_mod_xr819 )
	{
		esMODS_MUninstall(mid_mod_xr819);
		mid_mod_xr819 = 0;
	}
}

static __u8			mid_mod_ap_xr819;
static __mp			*mod_ap_xr819;
static __s32 xr819_open_ap(void)
{
	//加载模块
	mid_mod_ap_xr819 = esMODS_MInstall("d:\\mod\\net.mod", 0);
	if(!mid_mod_ap_xr819)
	{
		__log("net_ap.mod install fail!\n");
		return -1;
	}
	else
	{
		//开启模块
		mod_ap_xr819 = esMODS_MOpen(mid_mod_ap_xr819, 0);
		if(mod_ap_xr819 == 0)
		{
			__log("net_ap.mod start fail!\n");
			esMODS_MClose(mod_ap_xr819);
			mod_ap_xr819 = NULL;
			return -1;
		}
	}
	return 0;
}

static void xr819_close_ap(void)
{
	//关闭模块
	if( mod_ap_xr819 )
	{
		esMODS_MClose(mod_ap_xr819);
		mod_ap_xr819 = NULL;
	}
	//卸载模块
	if( mid_mod_ap_xr819 )
	{
		esMODS_MUninstall(mid_mod_ap_xr819);
		mid_mod_ap_xr819 = 0;
	}
}



static __u8  volatile  mid_ced = 0;
__mp *   volatile  robin_hced       = NULL;
static ES_FILE  *volatile  robin_hdis       = NULL;
static ES_FILE		*p_dac;

static __s32 volume_module_init(void)
{
	p_dac = eLIBs_fopen("b:\\AUDIO\\CTRL", "r+");
	if(p_dac == NULL)
	{
		__wrn(" Power Driver cannot be open !\n");
		return EPDK_FAIL;
	}
	return EPDK_OK;
}

static __s32 volume_module_exit(void)
{
	if(p_dac )
	{
		eLIBs_fclose(p_dac);
		p_dac = NULL ;
	}
	return EPDK_OK;
}

static __s32   volume_set_volume(__audio_device_type_t type, __s32 volume)
{

	eLIBs_fioctrl(p_dac, AUDIO_DEV_CMD_SET_VOLUME, volume, (void*)type);

	return EPDK_FAIL;
}

static __s32 disp_open( void )
{
	if( robin_hdis == NULL )
	{
		robin_hdis = eLIBs_fopen( "b:\\DISP\\DISPLAY", "r+");
		if( robin_hdis == NULL)
		{
			__err("Error in opening disp!\n");
			return -1;
		}
	}

	return 0;
}

static void  disp_close( void )
{
	if( robin_hdis != NULL )
	{
		eLIBs_fclose( robin_hdis );
		robin_hdis = NULL;
	}
}

static __s32 cedar_open( void )
{
	if( robin_hced == NULL )
	{
		/* load cedar */
		mid_ced = esMODS_MInstall( "d:\\mod\\n_cedar.mod", 0 );
		if( mid_ced == 0 )
		{
			__err("Error in loading cedar module!\n");
			return -1;
		}

		robin_hced = esMODS_MOpen( mid_ced, 0 );
		if( robin_hced == NULL)
		{
			__err("Error in opening a handle of cedar!\n");
			esMODS_MUninstall( mid_ced );
			mid_ced = 0;
			return -1;
		}
	}

	return 0;
}

static void  cedar_close( void )
{
	if( robin_hced != NULL )
	{
		esMODS_MClose( robin_hced );
		robin_hced = NULL;
	}
	if( mid_ced != 0 )
	{
		esMODS_MUninstall( mid_ced );
		mid_ced = 0;
	}
}

static __s32 cedar_play_mp4(char* path)
{
	__s32 ret;
	__cedar_media_file_inf*  file_info;

/*cedar_play_again:*/

	if( path == NULL || eLIBs_strlen(path) == 0 )
	{
		__log("path:%s.line(%d)\n", path,__LINE__);
		return -1;
	}
	file_info = (__cedar_media_file_inf*)esMEMS_Malloc(0, sizeof(__cedar_media_file_inf));

	eLIBs_memset(file_info, 0, sizeof(__cedar_media_file_inf));

	eLIBs_strcpy(file_info->file_path, path);
	file_info->tag_inf_validflag = 0;

	/* set new media file to be played */
	ret = esMODS_MIoctrl( robin_hced, CEDAR_CMD_SET_MEDIAFILE, 0, file_info );
	__log("CEDAR_CMD_SET_MEDIAFILE:%d\n", ret);

	/* send play command */
	ret = esMODS_MIoctrl( robin_hced, CEDAR_CMD_PLAY, 0, NULL );
	if( ret != EPDK_OK )
	{
		__log("Fail in setting play cmd.%d\n", ret);
		return -1;
	}
	else
	{
		__log("play ok.%d\n", ret);
	}
	esMEMS_Mfree(0, file_info);

	while(1)
	{
		esKRNL_TimeDly(200);

		ret = esMODS_MIoctrl( robin_hced, CEDAR_CMD_GET_STATUS, 0, NULL );
		if( ret == CEDAR_STAT_STOP )
		{
			__log("lz_main in *******.%d\n");
		//	lz_main(path);
			__log("lz_main  out *******.%d\n");
		//	goto cedar_play_again;
		break;
		}
	}
	return 0;
}

static __hdle  robin_request_video_layer( const RECT *rect_p, __s32 pipe, __s32 prio )
{
	__disp_layer_info_t     image_layer_info = {0};
	__disp_fb_t             image_fb_para = {0};
	RECT                    image_win;
	__hdle                  hlay = NULL;
	__u32 arg[3];

	if( rect_p == NULL )
		return NULL;

	image_fb_para.size.height      	= 0;                   // DONT'T CARE
	image_fb_para.size.width       	= 0;                   // DONT'T CARE
	image_fb_para.addr[0]          	= NULL;
	image_fb_para.format         	= DISP_FORMAT_RGB565;         // DONT'T CARE
	image_fb_para.seq     			= DISP_SEQ_ARGB;  	  // DONT'T CARE
	image_fb_para.mode      		= 0;                   // DONT'T CARE
	image_fb_para.br_swap       	= 0;                // DONT'T CARE
	image_fb_para.cs_mode 			= NULL;

	image_layer_info.mode			= DISP_LAYER_WORK_MODE_NORMAL;
	image_layer_info.pipe			= pipe;
	image_layer_info.prio			= prio;
	image_layer_info.alpha_en		= 0;
	image_layer_info.alpha_val		= 255;
	image_layer_info.ck_enable		= 0;
	image_layer_info.src_win.x      = 0;
	image_layer_info.src_win.y      = 0;
	image_layer_info.src_win.width  = rect_p->width ;
	image_layer_info.src_win.height = rect_p->height;
	image_layer_info.scn_win.x      = rect_p->x     ;
	image_layer_info.scn_win.y      = rect_p->y     ;
	image_layer_info.scn_win.width  = rect_p->width ;
	image_layer_info.scn_win.height = rect_p->height;
	image_layer_info.fb				= image_fb_para;

	arg[0] = DISP_LAYER_WORK_MODE_NORMAL;
	arg[1] = 0;
	arg[2] = 0;
	hlay = eLIBs_fioctrl( robin_hdis, DISP_CMD_LAYER_REQUEST, 0, (void *)arg );

	if( hlay == NULL )
	{
		__err("Error in applying for the video layer.\n");
		goto error;
	}

	arg[0] = hlay;
	arg[1] = (__u32)&image_layer_info;
	arg[2] = 0;
	eLIBs_fioctrl( robin_hdis, DISP_CMD_LAYER_SET_PARA, 0, (void *)arg );

	image_win.x      = rect_p->x;
	image_win.y      = rect_p->y;
	image_win.width  = rect_p->width ;
	image_win.height = rect_p->height;

	if(esMODS_MIoctrl(robin_hced, CEDAR_CMD_SET_VID_LAYERHDL, 0, (void *)hlay) != EPDK_OK)
	{
		__wrn("Fail in setting video layer handle to cedar!\n");
		goto error;
	}
	//set video window information to cedar
	if(esMODS_MIoctrl(robin_hced, CEDAR_CMD_SET_VID_WINDOW, 0, &image_win) != EPDK_OK)
	{
		__log("Fail in setting video window information to cedar!\n");
		goto error;
	}

	return hlay;

error:
	if( hlay != NULL )
	{
		arg[0] = hlay;
		arg[1] = 0;
		arg[2] = 0;
		eLIBs_fioctrl( robin_hdis, DISP_CMD_LAYER_RELEASE, 0, (void *)arg );
		hlay = NULL;
	}
	return NULL;
}

static void   robin_release_video_layer( __hdle hlay_video )
{
	if( hlay_video != NULL )
	{
		__u32 arg[3];
		arg[0] = hlay_video;
		arg[1] = 0;
		arg[2] = 0;
		eLIBs_fioctrl( robin_hdis, DISP_CMD_LAYER_RELEASE, 0, (void *)arg );
		hlay_video = NULL;
	}
}

__s32 test_video(const char* path)
{
	RECT rect;
	__hdle video_layer;

	if( path == NULL || eLIBs_strlen(path) == 0 )
		return -1;

	__log("play video:%s\n", path);

	if( robin_hdis == NULL )
	{
		//esDEV_Plugin("\\drv\\audio.drv", 0, 0, 1);
		esKRNL_TimeDly(100);
		volume_module_init();

		disp_open();
		__log("disp_open\n");
		cedar_open();
		__log("cedar_open\n");
		volume_set_volume(AUDIO_DEV_PLAY, 20);

		rect.x      = 0;
		rect.y      = 0;
		rect.width  = eLIBs_fioctrl(robin_hdis, DISP_CMD_SCN_GET_WIDTH, 0, NULL);
		rect.height = eLIBs_fioctrl(robin_hdis, DISP_CMD_SCN_GET_HEIGHT, 0, NULL);
		video_layer = robin_request_video_layer(&rect, 1, 0xff);
		if(video_layer == NULL)
		{
			__log("request video layer failed!\n");
		}
		else
		{
			__log("request video layer OK!\n");
		}
	}
	//cedar_play_mp4("E:\\20000373.mp4");
	//cedar_play_mp4("http://bbhlt.shoujiduoduo.com/bb/video/first/20000373.mp4");
	cedar_play_mp4((char*)path);

	return 0;
}

/*
*****************************************************************************
*                            dohelp
*
*  Description: show help information
*
*
*  Parameters: None
*
*  Return value:None
*****************************************************************************
*/
int dohelp(struct op *t , const char **args)
{
	__log("%s,%s\n", args[0], args[1]);
	//esDEV_Plugin("\\drv\\sdmmc.drv", 0, 0, 0);
	if( args[1][0] == '0' && args[1][1] == '\0' )
	{
		__log("load usb_host0.drv\n");
		esDEV_Plugin("\\drv\\usb_host0.drv", 0, NULL, 0);
		return DOSUCCEED;
	}
	else if( args[1][0] == '1' && args[1][1] == '\0' )
	{
		__log("load usb_host1.drv\n");
		esDEV_Plugin("\\drv\\usb_host1.drv", 1, NULL, 0);
		return DOSUCCEED;
	}
	else  if( args[1][0] == '2' && args[1][1] == '\0' )
	{
		__log("load usb_host2.drv\n");
		esDEV_Plugin("\\drv\\usb_host2.drv", 2, NULL, 0);
		return DOSUCCEED;
	}
	if( args[1][0] == '-' && args[1][1] == '0' )
	{
		__log("unload usb_host0.drv\n");
		esDEV_Plugout("\\drv\\usb_host0.drv", 0);
		return DOSUCCEED;
	}
	else if( args[1][0] == '-' && args[1][1] == '1' )
	{
		__log("unload usb_host1.drv\n");
		esDEV_Plugout("\\drv\\usb_host1.drv", 1);
		return DOSUCCEED;
	}
	else  if( args[1][0] == '-' && args[1][1] == '2' )
	{
		__log("unload usb_host2.drv\n");
		esDEV_Plugout("\\drv\\usb_host2.drv", 2);
		return DOSUCCEED;
	}
	//help        _     2                 0               _        melis            _      12345678
	//arg[0]     空格         设备(arg[1][0])    CMD(arg[1][1])  空格                参数1(arg[2])     空格            参数2(arg[3])
	else if( (args[1][0] == '0' || args[1][0] == '1' || args[1][0] == '2') && args[1][1] != '\0' )
	{
		ES_FILE* f = 0;
		int cmd, ret;
		char *ap_name, *ap_psk;
		struct wpa_scan_result* results;
		int* pnum;

		if( args[1][2] != '\0' )
			cmd = ((args[1][1]-'0')*10) + (args[1][2]-'0');
		else
			cmd = args[1][1]-'0';

		__log("cmd:%d\n", cmd);

		results = esMEMS_Malloc(0, 50*sizeof(struct wpa_scan_result));
		eLIBs_memset(results, 0, 50*sizeof(struct wpa_scan_result));

		pnum  = (int*)esMEMS_Malloc(0, 4);
		eLIBs_memset(pnum, 0, 4);

		ap_name = (char*)esMEMS_Malloc(0, 64);
		eLIBs_memset(ap_name, 0, 64);

		ap_psk  = (char*)esMEMS_Malloc(0, 64);
		eLIBs_memset(ap_psk, 0, 64);

		f = eLIBs_fopen("b:\\RTL8188EU\\WLAN_2", "r+");
		if( f == NULL )
		{
			__log("open b:\\RTL8188EU\\WLAN_2 fail!\n");
		}

		if( cmd == USBH_WLAN_OPEN )
		{
			if( args[2] != NULL )
			{
				eLIBs_strcpy(ap_name, args[2]);
				eLIBs_fioctrl(f, USBH_WLAN_SET_AP_NAME, 0, ap_name);
				if( args[3] != NULL )
				{
					eLIBs_strcpy(ap_psk, args[3]);
					eLIBs_fioctrl(f, USBH_WLAN_SET_AP_PSK, 0, ap_psk);
				}
			}
			ret = eLIBs_fioctrl(f, cmd, 0, 0);
			__log("open ok, %d\n", ret);
		}
		else if( cmd == USBH_WLAN_TRIG_SCAN )
		{
			ret = eLIBs_fioctrl(f, cmd, 0, 0);
			__log("trig scan ok, %d\n", ret);
		}
		else if( cmd == USBH_WLAN_GET_SCAN_RESULTS )
		{
			int i = 0;
			eLIBs_fioctrl(f, cmd, (__s32)pnum, results);
			for( i = 0; i < *pnum; i++ )
				__log("(%d)%d:%s\n", results[i].is_open, results[i].qual_level, results[i].ssid);
		}
		else if( cmd == USBH_WLAN_SET_AP_NAME )
		{
			eLIBs_strcpy(ap_name, args[2]);
			eLIBs_fioctrl(f, cmd, 0, ap_name);
			__log("name:%s\n", ap_name);
		}
		else if( cmd == USBH_WLAN_SET_AP_PSK )
		{
			eLIBs_strcpy(ap_psk, args[2]);
			eLIBs_fioctrl(f, cmd, 0, ap_psk);
			__log("psk:%s\n", ap_psk);
		}
		else if( cmd == USBH_WLAN_LINKER )
		{
			ret = eLIBs_fioctrl(f, cmd, 0, 0);
			__log("link ok, %d\n", ret);
		}
		else if( cmd == USBH_WLAN_UP_ACCELERATOR )
		{
			eLIBs_fioctrl(f, cmd, args[2][0]-'0', 0);
			__log("aux:%d\n", args[2][0]-'0');
		}
		else if( cmd == USBH_WLAN_GET_NAME_LINK_OK )
		{
			char lNmae[32] = {0};
			eLIBs_fioctrl(f, cmd, 0, lNmae);
			__log("link name:%s\n", lNmae);
		}
		else
		{
			ret = eLIBs_fioctrl(f, cmd, 0, 0);
			__log("process this cmd(%d):%d\n", cmd, ret);
		}

		esMEMS_Mfree(0, results);
		esMEMS_Mfree(0, pnum);
		esMEMS_Mfree(0, ap_name);
		esMEMS_Mfree(0, ap_psk);
		eLIBs_fclose(f);

		return DOSUCCEED;
	}
	else if( args[1][0] == 't' )
	{
		if( args[1][1] == '0' )
		{
			__date_t* time_data;
			__time_t* time_time;

			time_data = (__date_t*)esMEMS_Malloc(0, sizeof(__date_t));
			time_time = (__time_t*)esMEMS_Malloc(0, sizeof(__time_t));

			cacti_sntp(time_data, time_time);

			__log("%d-%d-%d %d:%d:%d\n", time_data->year, time_data->month, time_data->day, time_time->hour, time_time->minute, time_time->second);

			esMEMS_Mfree(0, time_data);
			esMEMS_Mfree(0, time_time);
		}
		else if( args[1][1] == '1' )
		{
			vine_netif_suspend_queue();
			__log("TCPIP:suspend!\n");

		}
		else if( args[1][1] == '2' )
		{
			vine_netif_reset_config();
			__log("TCPIP:reset!\n");
		}
		else if( args[1][1] == '3' )
		{
			int str_text_len;
			char* json = NULL;
			char url[1024]={0,};
			char filename[64]={0,};


			if( args[1][2] != NULL && args[1][2]=='1')
				eLIBs_strcpy(url, args[2]);
			else
				eLIBs_strcpy(url, "http://120.24.94.23/theaterctr/upload_media?token=eyJ0eXAiOiJKV1QiLCJhbGciOiJIUzI1NiJ9.eyJkZXZpY2VfaWQiOiJnaF9jOTlmOGJhZGZlOTVfNjcwOWQxMGQ4YzZhYjI0NCIsImlhdCI6MTUwMjE3OTc1NCwiZXhwIjoxNTAyNzg0NTU0fQ.Uw9tDtSGGp0vMZdaln6mH_gNQz0ATPzs_If7jpu_els&type=video");

			if( args[3] != NULL )
			{
				eLIBs_strcpy(filename, args[3]);
			}
			else
				eLIBs_strcpy(filename, "F:\\1234.mp4");

			json = cacti_post_file(url,filename,&str_text_len);

			//	json = cacti_post_file("http://120.24.94.23/theaterctr/upload_media?token=eyJ0eXAiOiJKV1QiLCJhbGciOiJIUzI1NiJ9.eyJkZXZpY2VfaWQiOiJnaF9jOTlmOGJhZGZlOTVfNjcwOWQxMGQ4YzZhYjI0NCIsImlhdCI6MTUwMjA5MjYzOCwiZXhwIjoxNTAyNjk3NDM4fQ.c2-5UXmb5RY-Noo2i6TFtQBR6JxOxiaNeIrZCXMBVlM&type=video", "F:\\1234.mp4", &str_text_len);
			__log("%d,%s\n", str_text_len, json );

			if( json != NULL )
					cacti_free_post_file(json);
		}
		else if( args[1][1] == '4' )
		{
			int str_text_len;
			char* json = NULL;
			char url[1024]={0,};
			char fileName[1040] = {0};

			if( args[1][2] != NULL && args[1][2]=='1')
				eLIBs_strcpy(url, args[2]);
			else
				eLIBs_strcpy(url, "http://story.17840.org/api/device/wechat/send-msg2?deviceModel=48&versionCode=120&versionName=V1.2.0&uuid=0080E14F051D");

			if( args[3][0] == '0' )
				json = cacti_get_octet_stream(url, &str_text_len);
			else if( args[3][0] == '1' )
				json = cacti_get_html_text(url, &str_text_len);
			else if( args[3][0] == '2' )
			{
				if( args[4] != NULL )
					eLIBs_strcpy(fileName, args[4]);
				else
					eLIBs_strcpy(fileName,"type=voice&mediaid=tTKrS6VUUCNigT6abaIOPWpplzgoN58sDr-ODcuWNeNi0zuoEsoEK2eWLTljPi6e");

				json = cacti_post_html_text(url, fileName,&str_text_len);
			}
			//if(str_text_len < 256)
			__log("%d,%p\n", str_text_len, json );
			//eLIBs_memset(html_text,0,sizeof(html_text));
			//eLIBs_memcpy(html_text,json,str_text_len);

			if( json != NULL )
				cacti_free_html_text(json);

			return 0;
		}
		else if( args[1][1] == '5' )
		{

			int str_text_len,i;
			char* json = NULL;
			char url[1024]={0,};
			char filename[128]={0,};

			if( args[2] != NULL )
				eLIBs_strcpy(url, args[2]);
			else
				eLIBs_strcpy(url, "http://www.qq.com");

			if( args[3] != NULL )
				eLIBs_strcpy(filename, args[3]);
			else
				eLIBs_strcpy(filename, "F:\\222.mp3");

			json = cacti_post_file(url, filename, &str_text_len);
			//__log("%d,%s\n", str_text_len, json );
			for(i=0;i<str_text_len;i++)
				__log("%c",json[i]);

			if( json != NULL )
				cacti_free_post_file(json);
			//int i=0;

			//__log("Html Source: len \n",eLIBs_strlen(html_text) );
			//for(i=0;i<eLIBs_strlen(html_text);i++)
				//__log("%c",html_text[i]);
			return 0;
		}
		else if( args[1][1] == '6' )
		{
			ES_FILE *file;
			char fileName[24] = {0};
			__u32 sn,en,ret,filelen,filereadlen;
			__u8 *file_date=NULL;

			eLIBs_sprintf(fileName, "F:\\12.mp4");

			file = eLIBs_fopen(fileName, "rb");
			if( file == NULL )
			{
				__log("open file %s fail!\n", fileName);
				return 0;
			}

			file_date = eLIBs_malloc(1204*1024);
			if(file_date == NULL)
			__log("file_date null!\n");

			eLIBs_fseek(file, 0, SEEK_END);
			filelen = eLIBs_ftell(file);
			eLIBs_fseek(file, 0, SEEK_SET);

			__log("open file filelen= %d!!\n", filelen);

			filereadlen=0;
			sn = esKRNL_TimeGet();
			do
			{
				ret = eLIBs_fread(file_date, 1, 1024*1024, file);

				if(ret > 0)
					filereadlen += ret;

			}while(filereadlen < filelen);

			en = esKRNL_TimeGet();
			eLIBs_printf("per 1024*1024 use time %d\n",en-sn);

			eLIBs_fseek(file, 0, SEEK_SET);
			filereadlen =0;
			sn=0;
			en=0;
			sn = esKRNL_TimeGet();
			do
			{
				ret = eLIBs_fread(file_date, 1, 512*1024, file);
				if(ret > 0)
					filereadlen += ret;
			}while(filereadlen < filelen);

			en = esKRNL_TimeGet();
			eLIBs_printf("per 512*1024 use time %d\n",en-sn);

			eLIBs_fseek(file, 0, SEEK_SET);

			filereadlen =0;
			sn=0;
			en=0;
			sn = esKRNL_TimeGet();
			do
			{
				ret = eLIBs_fread(file_date, 1, 256*1024, file);

				if(ret > 0)
					filereadlen += ret;

			}while(filereadlen < filelen);

			en = esKRNL_TimeGet();
			eLIBs_printf("per 256*1024 use time %d\n",en-sn);
		}
	}
	else if( args[1][0] == 'L' || args[1][0] == 'l' )
	{
		char *url = NULL;

		url = (char*)esMEMS_Malloc(0, 2048);

		lz_main(url);
		//test_video(url);
		__log("video_path: %s\n",url);
		__log("test_video Thread ID:%d\n", esKRNL_TCreate(test_video, url, 0x4000, 3));

		//esMEMS_Mfree(0,url);
		return 0;
	}
	else if( args[1][0] == 'B' || args[1][0] == 'b' )
	{
		if( 1 == eLIBs_strlen(args[1]) )
		{
			BBC_init(args[2], args[3], args[4]);
		}
		else if( args[1][1] == '0' )
		{
			BBC_unint(NULL);
		}

		return 0;
	}
	else if( args[1][0] == 'R' || args[1][0] == 'r' )//RTL8188eu
	{
		if( 1 == eLIBs_strlen(args[1]) )
		{
			struct wpa_station_info wlan_list[2];

			eLIBs_strcpy(wlan_list[0].ap_name, "Kingvan");
			eLIBs_strcpy(wlan_list[0].ap_psk, "12345678");

			eLIBs_strcpy(wlan_list[1].ap_name, "XP");
			eLIBs_strcpy(wlan_list[1].ap_psk, "Xzh.xp12");

			wifi_start( wlan_list, 0);
			esDEV_Plugin("\\drv\\usb_host0.drv", 0, NULL, 0);
		}

		return 0;
	}
	else if( args[1][0] == 'W' || args[1][0] == 'w' )//wifi.mod
	{
		if( args[1][1] == '0' )
		{
			wifi_unint();
			wifi_end();
		}
		else if( args[1][1] == '1' )
		{
			if(args[2]!=NULL)
				__log("wifi_link:%d\n", wifi_link((char*)args[2], (char*)args[3]) );
			else
			{
				if(strlen(ssid)==0 || strlen(psk) ==0 )
				{
					__log("ssid or psk miss!\n");

					__log("ssid(%s) or psk(%s)\n",ssid,psk);
					//return 0;
				}
				__log("wifi_link:%d\n", wifi_link(ssid, psk));
				esKRNL_TimeDly(20);
				return 0;

				while(1)
				{
					char link_name[32] = {0};
					int list_num;
					if(0==wifi_get_linkName(link_name))
					{
						if(strcmp(link_name,"melis",sizeof("melis"))==0)
						{
							if(-1==wifi_link("XP", "Xzh.xp12"))
							{
							esKRNL_TimeDly(2000);
							wifi_get_scan_list(&list_num);
							}
						}
						else
						{
							if(-1==wifi_link("melis", "12345678"))
							{
							esKRNL_TimeDly(2000);
							wifi_get_scan_list(&list_num);
							}
						}
					}
					esKRNL_TimeDly(200);
				}
			}
		}
		else if( args[1][1] == '2' )
		{
			char link_name[32] = {0};
			__u8 level = 0;

			wifi_get_linkState(link_name, &level);
			__log("wifi_get_linkState: %s, %d\n", link_name, level);
		}
		else if( args[1][1] == '3' )
		{
			char link_name[32] = {0};

			wifi_get_linkName(link_name);
			__log("wifi_get_linkName: %s\n", link_name);
		}
		else if( args[1][1] == '4' )
		{
			struct wpa_scan_result* pres = NULL;
			int list_num, i;

			pres = wifi_get_scan_list(&list_num);
			if( pres != NULL )
			{
				for( i = 0; i < list_num; i++ )
					__log("(%d)%d:%s\n", pres[i].is_open, pres[i].qual_level, pres[i].ssid);
			}
			else
			{
				__log("wifi_get_scan_list: pres = NULL, %d\n", list_num);
			}
		}
		else if( args[1][1] == '5' )
		{
			struct wpa_station_info wifi_list[5] = {0};
			int cnt = 0, i;

			cnt = wifi_get_save_list(wifi_list, 5);
			for( i = 0; i < cnt; i++ )
			{
				__log("%d:%s,%s\n", i, wifi_list[i].ap_name, wifi_list[i].ap_psk);
			}
		}
		else if( args[1][1] == '6' )
		{
			char link_name[17] = {0};

			wifi_get_mac(link_name);
			__log("wifi_get_mac:%s\n", link_name);
		}
		else if( args[1][1] == 'c' )
		{
		//	int level=0;
			//wifi_get_sig_level(&level);
			//ret = wifi_switch();
			//__log("wifi_get_sig_level:%d\n",level);
			wifi_close();
		}
		else if( args[1][1] == 'o' )
		{
			wifi_open();
		}
		else if( args[1][1] == '7' )
		{
			//wifi_open();
		//	wifi__smart_server_ctrl(1);
		}
		else if( args[1][1] == 'l' )
		{
			//wifi_open();
			//wifi__smart_server_ctrl(0);
		}
		else if( args[1][1] == '8' )
		{

			char link_name[32] = {0};
			char link_psw[32] = {0};
		//	wifi_get_smart_result(link_name,link_psw);

			__log("wifi_get_smart_result:%s\n %s\n", link_name,link_psw);
		}
		else if( args[1][1] == '9' )
		{

			char link_name[32] = "asdfjk";
			char link_psw[32] = "12345678";
			//	wifi__smart_client_init(link_name,link_psw);

			__log("wifi__smart_client_init:%s\n %s\n", link_name,link_psw);
		}

		return 0;
	}
	else if( args[1][0] == 'v' || args[1][0] == 'V' )
	{
		if(args[2][0] == 's' || args[2][0] == 'S' )
		{
			__log("STOP VIDEO:%d\n",  esMODS_MIoctrl( robin_hced, CEDAR_CMD_STOP, 0, NULL ) );
		}
		else
		{
			test_video(args[2]);
		}

		return 0;
	}
	else if( args[1][0] == 'p' || args[1][0] == 'P' )
	{
		show_para_t* wxPhoto_show = NULL;
		char path[64];
		if( wxPhoto_show == NULL )
		{
			wxPhoto_show = photo_show_init(-1,-1);
		}
		if( wxPhoto_show != NULL )
		{
			eLIBs_strcpy(path, args[2]);
			photo_show_file(path, wxPhoto_show, SW_PIC_FORMAT_JPG, 0, 0, DISP_CMD_LAYER_TOP);
		}

		return 0;
	}
	else if( args[1][0] == 'C' || args[1][0] == 'c' )
	{
		ES_FILE* f = 0;
		char wpa_ctrl[1024] = {0};

		f = eLIBs_fopen("b:\\RTL8188EU\\WLAN_2", "r+");
		if( f == NULL )
		{
			__log("open b:\\RTL8188EU\\WLAN_2 fail!\n");
		}

		if(  args[2] != NULL )
		{
			eLIBs_strcpy(wpa_ctrl, args[2] );
			str_upper(wpa_ctrl);
		}
		if(  args[3] != NULL )
		{
			eLIBs_strcat(wpa_ctrl, " " );
			eLIBs_strcat(wpa_ctrl, args[3] );
		}
		if(  args[4] != NULL )
		{
			eLIBs_strcat(wpa_ctrl, " " );
			eLIBs_strcat(wpa_ctrl, args[4] );
		}
		if(  args[5] != NULL )
		{
			eLIBs_strcat(wpa_ctrl, " " );
			eLIBs_strcat(wpa_ctrl, args[5] );
		}
		if(  args[6] != NULL )
		{
			eLIBs_strcat(wpa_ctrl, " " );
			eLIBs_strcat(wpa_ctrl, args[6] );
		}

		eLIBs_fioctrl(f, USBH_WLAN_WPA_CLI_CMD, 0, wpa_ctrl);
		eLIBs_fclose(f);
		return 0;
	}
	else if( args[1][0] == 'f' )
	{
		ES_FILE *f;
		__u32 ret_s;
		__u32 addr, len;
		char fileName[24] = {0};

		eLIBs_sprintf(fileName, "E:\\s_%s.bin", args[2]);

		f = eLIBs_fopen(fileName, "wb");
		if( f == NULL )
		{
			__log("open file %s fail!\n", fileName);
			return 0;
		}
		addr = eLIBs_strtol(args[2], NULL, 16);
		len = eLIBs_strtol(args[3], NULL, 16);

		ret_s = eLIBs_fwrite( (void *)addr, 1, len, f);
		if( ret_s != len )
			__log("ret_s=0x%x\n", ret_s);
		else
			__log("write ok 0x%x\n", len);

		eLIBs_fclose(f);

		return 0;
	}
	else if( args[1][0] == 'N' || args[1][0] == 'n' )
	{
		//char ip[1024] = {0};
		struct pingpara pingconfig;
		struct socketpara sockpara;

		if( args[1][1] == '1' )
			__log("Thread ID:%d\n", esKRNL_TCreate(ThreadFun_bw, NULL, 0x800, 1));

		if( args[1][1] == '2' )
		{
			if(  args[2] != NULL )
			eLIBs_strcpy(sockpara.ip, args[2]);
			__log("Thread ID:%d\n", esKRNL_TCreate(ThreadFun_bw_us, &sockpara, 0x800, 1));
		}

		if( args[1][1] == '9' )
		{
			if(  args[2] != NULL )
				eLIBs_strcpy(pingconfig.ip, args[2] );
			if(  args[3] != NULL )
				pingconfig.numb = eLIBs_atoi(args[3]);
			__log("Thread ID:%d\n", esKRNL_TCreate(/*BsdTcpCli_send*/ping, &pingconfig, 0x800, 1));///
		}

		if( args[4] != NULL )
			eLIBs_strcpy(sockpara.ip, args[4]);
		else
			eLIBs_strcpy(sockpara.ip, "192.168.3.16");

		if( args[5] != NULL )
			sockpara.time= eLIBs_atoi(args[5]);
		else
			sockpara.time= 60;

		if(  args[2][0] == 'c' && args[3][0] == 'r' )
			__log("Thread ID:%d\n", esKRNL_TCreate(ThreadFun_bw_cr, &sockpara, 0x800, 1));
		else if( args[2][0] == 'c' && args[3][0] == 's' )
			__log("Thread ID:%d\n", esKRNL_TCreate(ThreadFun_bw_cs, &sockpara, 0x800, 1));
		else if( args[2][0] == 's' && args[3][0] == 'r' )
			__log("Thread ID:%d\n", esKRNL_TCreate(ThreadFun_bw_sr, &sockpara, 0x800, 1));
		else if( args[2][0] == 's' && args[3][0] == 's' )
			__log("Thread ID:%d\n", esKRNL_TCreate(ThreadFun_bw_ss, &sockpara, 0x800, 1));
		else
			;

		return 0;
	}
	else if( args[1][0] == 'X' || args[1][0] == 'x' )//XR819
	{
		struct wpa_station_info wlan_list[2];

		eLIBs_strcpy(wlan_list[0].ap_name, "Kingvan");
		eLIBs_strcpy(wlan_list[0].ap_psk, "12345678");
		eLIBs_strcpy(wlan_list[1].ap_name, "XP");
		eLIBs_strcpy(wlan_list[1].ap_psk, "Xzh.xp12");

		wifi_start( wlan_list, 0);
		if( 1 == eLIBs_strlen(args[1]) )
		{
			#if 1//step by step
				xr819_open();
			#else
				wifi_open();
				wifi_startup_station();
			#endif
		}
		else if( args[1][1] == '0' )
		{
			xr819_close();
			wifi_end();
		}
		else if( args[1][1] == '1' )
		{
			struct wpa_station_info wlan_list[2];
			eLIBs_strcpy(wlan_list[0].ap_name, "Kingvan");
			eLIBs_strcpy(wlan_list[0].ap_psk, "12345678");
			eLIBs_strcpy(wlan_list[1].ap_name, "XP");
			eLIBs_strcpy(wlan_list[1].ap_psk, "Xzh.xp12");
			wifi_start( wlan_list, 0);
			xr819_open_ap();
		}
		else if( args[1][1] == '2' )
		{
			xr819_close_ap();
			wifi_end();
		}
		else
			__log("don't define:%s\n", args[1]);

		return 0;
	}
	else if( args[1][0] == 'M' || args[1][0] == 'm' )//
	{
		struct pingpara pingpaa;
		if(  args[2] != NULL )
			eLIBs_strcpy(pingpaa.ip, args[2] );
		if(  args[3] != NULL )
			pingpaa.numb = eLIBs_atoi(args[3]);

		return 0;
	}
	else if( args[1][0] == 'D' || args[1][0] == 'd' )
	{
		cacti_dbg_report_time(200);
		return 0;
	}

	Esh_printf("==================================================================================\n");
	Esh_printf("=                      Help Information:  v2.0                                   =\n");
	Esh_printf("==================================================================================\n");
	Esh_printf("=  cat       <filename>   [/x]     : show specific text file content(/x: hex)    =\n");
	Esh_printf("=  cd        <dst_path>            : change current diretory                     =\n");
	Esh_printf("=  copy      <srcfile>   <dstfile> : copy one file                               =\n");
	Esh_printf("=  cpustatstart                    : start cpu stat                              =\n");
	Esh_printf("=  cpustatstop                     : stop cpu stat                               =\n");
	Esh_printf("=  cpustatreport                   : report cpu stat                             =\n");
	Esh_printf("=  create    <filename>            : creat a file                                =\n");
	Esh_printf("=  del       <filename>            : delete a file                               =\n");
	Esh_printf("=  dir                             : show content of current or specific dir     =\n");
	Esh_printf("=  fs                              : fs debug control                            =\n");
	Esh_printf("=  help                            : help information                            =\n");
	Esh_printf("=  history                         : display the history command                 =\n");
	Esh_printf("=  insmod    \\drv\\<drvname>      : install module                              =\n");
	Esh_printf("=  keysim                          : keyboard simulation                         =\n");
	Esh_printf("=  mkdir     <dirname>             : creat a direntory                           =\n");
	Esh_printf("=  mount     <driver>    <res>     : mount one specific driver                   =\n");
	Esh_printf("=  poweroff                        : power off                                   =\n");
	Esh_printf("=  quit                            : jump out shell   Be careful use 'quit'      =\n");
	Esh_printf("=  reset                           : reset the system                            =\n");
	Esh_printf("=  rmdir     <dirname              : delete a direntory                          =\n");
	Esh_printf("=  run       <programme>  [/w]     : run axf file under current or specific dir  =\n");
	Esh_printf("=  set                             : set the debug envirnment                    =\n");
	Esh_printf("=  setpath                         : set app seach path                          =\n");
	Esh_printf("=  src       <script file>         : execute one script file                     =\n");
	Esh_printf("=  startx                          : start x window                              =\n");
	Esh_printf("=  sysinfo                         : list process/thread info and memory info    =\n");
	Esh_printf("=  dump                            : list register from a to b   eg:dump 0xf1c0b00c 0xf1c0b010 =\n");
	Esh_printf("==================================================================================\n");

	return DOSUCCEED;
}

