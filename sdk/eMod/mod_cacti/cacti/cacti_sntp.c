/*
********************************************************************************
*                                cacti for sntp
*
*                (c) Copyright 2011-2015, All winners Co,Ld.
*                        All Right Reserved
*
* FileName		:  cacti_sntp.c
*
* Author		:  Kingvan  <kingvan@allwinnertech.com>
*
* Date			:  2015/08/27
*
* History:
*		<time> 			<author>	 <version >		<desc>
*	   2015/08/27		Kingvan			1.0			build this file
*
********************************************************************************
*/

#include "cacti_i.h"

#define JAN_1970			2208988800UL        /* 1970 - 1900 in seconds */
//#define NTP_SERVER_NAME		"time.windows.com"//"asia.pool.ntp.org"  "time.apple.com"
#define NTP_PORT			123

static int g_ntp_server_index = 0;

/* some ntp server
ntp1.aliyun.com
ntp2.aliyun.com
ntp3.aliyun.com
ntp4.aliyun.com
ntp5.aliyun.com
ntp6.aliyun.com

ntp1.cloud.aliyuncs.com
ntp2.cloud.aliyuncs.com
ntp3.cloud.aliyuncs.com
ntp4.cloud.aliyuncs.com
ntp5.cloud.aliyuncs.com
ntp6.cloud.aliyuncs.com
ntp7.cloud.aliyuncs.com
ntp8.cloud.aliyuncs.com
ntp9.cloud.aliyuncs.com
ntp10.cloud.aliyuncs.com
ntp11.cloud.aliyuncs.com
ntp12.cloud.aliyuncs.com
*/

struct STNP_Header
{
	unsigned char LiVnMode;
	unsigned char Stratum;
	unsigned char Poll;
	unsigned char Precision;
	unsigned int RootDelay;
	unsigned int RootDispersion;
	char RefID[4];
	unsigned int RefTimeInt;
	unsigned int RefTimeFraction;
	unsigned int OriTimeInt;
	unsigned int OriTimeFraction;
	unsigned int RecvTimeInt;
	unsigned int RecvTimeFraction;
	unsigned int TranTimeInt;
	unsigned int TranTimeFraction;
};

typedef struct STNP_param_tag
{
	struct STNP_Header		H_SNTP;
    vine_socklen_t			fromlen;
    struct vine_sockaddr_in server;

	struct vine_timeval		timeout;
	vine_fd_set				readset;

    char					ntp[32];

}STNP_param;

///////////////////////// demo  ///////////////////////////////

#define START_YEAR		(1970)
#define SECOND_DAY		(86400)		//60*60*24
#define SECOND_HOUR		(3600)		//60*60
#define SECOND_MIN		(60)		//60

static const unsigned short int mon_yday[][13] =
{
    /* Normal years.  */
    { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334, 365 },
    /* Leap years.  */
    { 0, 31, 60, 91, 121, 152, 182, 213, 244, 274, 305, 335, 366 }
};

//判断一个年份是否为闰年，是就返回1，不是就返回0
static int isLeapYear(int year)
{
    return( (year%4 == 0 && year%100 != 0) || (year%400 == 0) );
}

//获取一年的天数
static int getDaysForYear(int year)
{
    return (isLeapYear(year)?366:365);
}

//根据秒数计算日期
static void getDate(__u32 second, __u16* year, __u8* month, __u8* day)
{
    int days = second / SECOND_DAY;
    int curYear = START_YEAR;
    int leftDays = days;
	int daysCurYear;
	int isLeepYear;
	int i;

    //calc year
    daysCurYear = getDaysForYear(curYear);
    while (leftDays >= daysCurYear)
    {
        leftDays -= daysCurYear;
        curYear++;
        daysCurYear = getDaysForYear(curYear);
    }
    *year = curYear;

    //calc month and day
    isLeepYear = isLeapYear(curYear);
    for (i = 1; i < 13; i++)
    {
        if (leftDays < mon_yday[isLeepYear][i])
        {
            *month = i;
            *day = leftDays - mon_yday[isLeepYear][i-1] + 1;
            break;
        }
    }
}

//计算时间
static void getTime(__u32 seconds, __u8* hour, __u8* minute, __u8* second)
{
    int leftSeconds = seconds % SECOND_DAY;

    *hour = leftSeconds / SECOND_HOUR;
    *minute = (leftSeconds % SECOND_HOUR) / SECOND_MIN;
    *second = leftSeconds % SECOND_MIN;
}

static __u32 gethostIPbyname(char *name)
{
    vine_ip_addr_t host;
	vine_err_t err;

	wifi_reset_signal();
    err = vine_dns_gethostbyname(name, &host);
	if( err != VINE_ERR_OK )
	{
		CACTI_ERR_DEBUG("[SNTP]:http dns error\n");
		return ((__u32)-1);
	}

    return host.addr;
}

static __s32 GetNTPTime(STNP_param *param)
{
	int ret;
    int sockfd=0;

	cacti_lock();

	if( g_ntp_server_index == 0 )
	{
		eLIBs_strcpy(param->ntp, "ntp1.aliyun.com");
	}
	else if( g_ntp_server_index == 1 )
	{
		eLIBs_strcpy(param->ntp, "ntp2.aliyun.com");
	}
	else if( g_ntp_server_index == 2 )
	{
		eLIBs_strcpy(param->ntp, "ntp3.aliyun.com");
	}
	else
	{
		eLIBs_strcpy(param->ntp, "ntp1.cloud.aliyuncs.com");
	}

	param->H_SNTP.LiVnMode = 0x1b;
	
	param->server.sin_family = VINE_AF_INET;
	param->server.sin_addr.s_addr = gethostIPbyname(param->ntp);
	param->server.sin_port = VINE_PP_HTONS(NTP_PORT);
    if(-1 == (int)param->server.sin_addr.s_addr)
	{
    	CACTI_ERR_DEBUG("[SNTP]:%s dns err!\n", param->ntp);
		cacti_unlock();
        return -1;
	}
	wifi_reset_signal();
    sockfd = vine_socket(VINE_AF_INET, VINE_SOCK_DGRAM, 0);
    if( sockfd<0 )
    {
    	CACTI_ERR_DEBUG("[SNTP]:socket udp err!\n");
		cacti_unlock();
        return -1;
    }

    cacti_net_socket_non_block(sockfd);

    //__log("sntp 1\n");
	wifi_reset_signal();
    if( vine_sendto(sockfd, (void*)(&param->H_SNTP), sizeof(struct STNP_Header), 0, (struct vine_sockaddr*)(&param->server), sizeof(param->server)) < 0 )
    {
    	CACTI_ERR_DEBUG("[SNTP]:sendto err!\n");
		vine_closesocket(sockfd);
		cacti_unlock();
        return -1;
    }
    //__log("sntp 2\n");

	param->timeout.tv_sec = 1;
	param->timeout.tv_usec= 0;

	VINE_FD_ZERO(&param->readset);
	VINE_FD_SET(sockfd, &param->readset);
	wifi_reset_signal();
	ret = vine_select(sockfd + 1, &param->readset, NULL, NULL, &param->timeout);
	if(ret <= 0 || (!VINE_FD_ISSET(sockfd,&param->readset)))
	{
		CACTI_ERR_DEBUG("[SNTP]:recvfrom timeout!, %s\n", param->ntp);
		g_ntp_server_index = (g_ntp_server_index+1)% 3;
		vine_closesocket(sockfd);
		cacti_unlock();

		return -1;
	}
    //__log("sntp 3\n");

	param->fromlen = sizeof(param->server);
	wifi_reset_signal();
    if( vine_recvfrom(sockfd, (void*)(&param->H_SNTP), sizeof(struct STNP_Header), 0, (struct vine_sockaddr*)(&param->server), &param->fromlen)<0 )
	{
    	CACTI_ERR_DEBUG("[SNTP]:recvfrom err!\n");
		vine_closesocket(sockfd);
		cacti_unlock();
        return -1;
	}
    //__log("sntp 4\n");

    vine_closesocket(sockfd);
    //__log("sntp 5\n");

	cacti_unlock();

    return 0;
}

__s32 cacti_net_sntp(__date_t* time_data, __time_t* time_time)
{
	STNP_param *param;
	unsigned int ct;
	unsigned int t1 = 0, t2 = 0, t3 = 0, t4 = 0, dis = 0;
	char link_name[64] = {0};

	wifi_get_linkName(link_name);
	if( 0 == eLIBs_strlen(link_name) )
	{
		return -1;
	}

	if( time_data == NULL || time_time == NULL )
	{
    	CACTI_ERR_DEBUG("[SNTP]:time_data == NULL || time_time == NULL !\n");
		return -1;
	}

	param = malloc(sizeof(STNP_param));
	if( param == NULL )
	{
		CACTI_ERR_DEBUG("[SNTP]:param == NULL !\n");
		return -1;
	}
	eLIBs_memset(param, 0, sizeof(STNP_param));

    t1+=JAN_1970;

    if(GetNTPTime(param)<0)
    {
        free(param);
        return -1;
    }

    t4+=JAN_1970;

    t2 = VINE_PP_NTOHL(param->H_SNTP.RecvTimeInt);
    t3 = VINE_PP_NTOHL(param->H_SNTP.TranTimeInt);

    dis = ( (t2-t1)+(t3-t4) )/2;

	ct = dis;
	ct += (8*3600);//GMT

	getDate(ct, &time_data->year, &time_data->month, &time_data->day);
	getTime(ct, &time_time->hour, &time_time->minute, &time_time->second);

	CACTI_ERR_DEBUG("[SNTP]:%d-%d-%d %d:%d:%d\n", time_data->year, time_data->month, time_data->day, time_time->hour, time_time->minute, time_time->second);

    free(param);

    return 0;
}

__s32 cacti_net_gmt(__date_t* time_data, __time_t* time_time)
{
	STNP_param *param;
	unsigned int ct;
	unsigned int t1 = 0, t2 = 0, t3 = 0, t4 = 0, dis = 0;
	char link_name[64] = {0};

	wifi_get_linkName(link_name);
	if( 0 == eLIBs_strlen(link_name) )
	{
		return -1;
	}

	param = malloc(sizeof(STNP_param));
	if( param == NULL )
	{
		CACTI_ERR_DEBUG("[SNTP]:param == NULL !\n");
		return -1;
	}
	eLIBs_memset(param, 0, sizeof(STNP_param));

    t1+=JAN_1970;

    if(GetNTPTime(param)<0)
    {
        free(param);
        return -1;
    }

    t4+=JAN_1970;

    t2 = VINE_PP_NTOHL(param->H_SNTP.RecvTimeInt);
    t3 = VINE_PP_NTOHL(param->H_SNTP.TranTimeInt);

    dis = ( (t2-t1)+(t3-t4) )/2;

	ct = dis;

	if( time_data != NULL && time_time == NULL )
	{
		getDate(ct, &time_data->year, &time_data->month, &time_data->day);
		getTime(ct, &time_time->hour, &time_time->minute, &time_time->second);

		CACTI_INF_DEBUG("[SNTP]:%d-%d-%d %d:%d:%d\n", time_data->year, time_data->month, time_data->day, time_time->hour, time_time->minute, time_time->second);
	}

    free(param);

    return ct;
}




