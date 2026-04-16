/****************************************************************************************************************
 *  C500 网络资源请求 token 加密代码                                                                           *
 *          Author: Rocking Luo                                                                                 *
 *          Email:  rocking@lemoon.cn                                                                           *
 *          Org.:   Lemoon Tec.                                                                                 *
 *   功能描述                                                                                                   *
 *    1. 请求lemoon服务器的url，需要添加 token字段用于校验url的合法性，本文档便是实现生成token的方法。      *
 *    2. 本服务器提供校时功能，客户端可以先校时，也可以每次计算token时，同时去服务器获取时间戳             *
 *    3. 传给服务器的信息，均附属在请求的url中，自动传递给服务器.                                            *
 *    4. url请求格式：xx?header={"sign":"","client":1}&body={}, 其中sign和client分别为doReqEncry()和1;         *
 *    5. 注意：由于计算token的doReqEncry函数，需要当前时间戳，所以时间要和服务器同步                         *
 *    6. 针对本项目，可以直接调用 quickEncry，隐藏doReqEncry()函数的参数设置细节。                            *
 *****************************************************************************************************************/
//请求url 如： http://localhost/erge/api/getCata?header={"sign":"62c1gsAe8dbc8yyssu2a9Cxoe8OJHmsFMY6yLOCeQ8TqLXhIooQztwRi/Q","client":1}&body={}

#include "config.h"
#include "md5.h"
#include "base64.h"


////////////////////////////// 函数声明  ////////////////////////////////////
/**
    功能：

    @org:   待加密字符串          # 本项目仅作握手校验，不涉及过多内容加密，  该字符串我们统一 约定为：   "i am c500"
    @skey:  密钥，                                         #### 我们针对c500项目的密钥，固定设置为 "c500201507"， 注意保密
    @expiry：密文有效期， 单位 秒，0为永久有效，         ###  针对c500项目的有效期，设置 180, 即3分钟 ,最大值为24小时，再大可能出错
    @diyTM:  自己传入时间戳(可以从服务器获得)，若设为-1， 则获取系统时间戳(必须与服务器时间同步后)。
    @return： 返回加密后的字符串
    @注意：  使用完后需要free，否则内存泄露
*/
static const char* doReqEncry(char* org, char* skey, int expiry, int diyTM);


/**
    返回当前时间戳
*/
static long getTm(void);



/**
    获取微秒字符串:
    形如："0.18575200 1432012683"  长度21
    @注意：  使用完后需要free，否则内存泄露
*/
static char *microtime(void);


/**
    求字串
    @注意： 使用完后需要free，否则内存泄露
*/
static char* substr(char* org, int idx, int len);

/**
    删除字符
*/
static void delete_string(char str[], char ch);
//////////////////////////////////////////////////////////////////


/**
    针对本项目，可以调用该函数，简化调用过程。
     @注意：  使用完后需要free，否则内存泄露
*/
char* quickEncry(void)
{
    return (char*)doReqEncry("i am c500", "c500201507", 180, -1);
}


static __u32 ct = 0;
static __u32 st = 0;

struct timeval
{
        long    tv_sec;         /* seconds */
        long    tv_usec;        /* and microseconds */
};

static long get_ms(void)
{
	return (esKRNL_TimeGet()-st)*10;
}

static long time_(int p)
{
	return ct+(get_ms()/1000);
}

static void gettimeofday( struct timeval* tm, int p )
{
	long ms = get_ms();
	tm->tv_sec = (ms/1000)+ct;
	tm->tv_usec = (ms%1000)*1000;
}

void calibration_time(__u32 now)
{
	ct = now;
	st = esKRNL_TimeGet();
}


///////////////////////// demo  ///////////////////////////////

#define START_YEAR		(1970)
#define SECOND_DAY		(86400)		//60*60*24
#define SECOND_HOUR		(3600)		//60*60
#define SECOND_MIN		(60)		//60

const unsigned short int mon_yday[][13] =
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
void net_getDate(int second, int* year, int* month, int* day)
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
void net_getTime(int seconds, int* hour, int* minute, int* second)
{
    int leftSeconds = seconds % SECOND_DAY;
    *hour = leftSeconds / SECOND_HOUR;
    *minute = (leftSeconds % SECOND_HOUR) / SECOND_MIN;
    *second = leftSeconds % SECOND_MIN;
}


////////////////////////////// 函数代码实现 //////////////////////////////////////
static long getTm(void)
{
    long rt = time_(0);

    //rocking debug
    //rt = 1432012856;
    return rt;
}

static char *microtime(void)
{
//    struct timeval{
//        long int tv_sec; // 秒数
//        long int tv_usec; // 微秒数
//    }
//    1's = 1000000us
    struct timeval tm;
	char* rt;
    gettimeofday( &tm, NULL );

    rt = (char*)malloc(22);
    if(rt == NULL)
        return rt;
    eLIBs_memset(rt, 0, 22);
    eLIBs_sprintf(rt, "%.8f %ld", (tm.tv_usec/1000000.0), tm.tv_sec);

    //rocking debug
    //strcpy(rt, "0.18575200 1432012683");
    //strcpy(rt, "0.00020300 1432023426");
    return rt;
}


//need free
// len: -1： 代表到结束
static char* substr(char* org, int idx, int len)
{
	char* rt;
	int li;

    if(org ==NULL)
        return NULL;

    li = eLIBs_strlen(org);
    if(idx < 0){
        idx += li;
        if(idx < 0)
            idx = 0;
    }

    if(len == -1){
        len = li-idx;
    }
    else if((idx+len) > li){
        len = li-idx;
    }

    rt = (char*)malloc(len + 1);
    if(rt == NULL)
        return NULL;

    eLIBs_memset(rt, 0, len+1);
    eLIBs_strncpy(rt, &org[idx], len);
    rt[len] = 0;

    return rt;
}

static void delete_string(char str[], char ch)
{
    int i,j;
    for(i=j=0; str[i]!='\0'; i++)
        if(str[i] != ch)
            str[j++]=str[i];
    str[j]='\0';
}

/**
    注意： MD5_str 返回 32字节的小写字符串
*/
static const char* doReqEncry(char* org, char* skey, int expiry, int diyTM)
{
	int ckey_length = 4;

	char cryptkey[256] = {0};
    char tmbuf[64] = {0};

    // --- need free!!! ---
	char *key=NULL, *keya=NULL, *keyb=NULL, *keyc=NULL;

    /* tmp for heap */
    char* tmp = NULL;
    char* tmp2 = NULL;
	int len2, len3, len4, len5;
	int orglen;
	int string_length;
	unsigned char box[256] = {0};	//[0,255]
    unsigned  rndkey[256] = {0};
    int i = 0, j=0, a=0;
	int key_length;
	//------------------

	if(skey != NULL){
		key = MD5_str((unsigned char*)skey, 32, 1);  /*md5为32,小写*/
	}
	else{
		key = MD5_str((unsigned char*)"deflt_key", 32, 1);
	}


    tmp = substr(key, 0, 16);
    if(tmp == NULL) goto doReqEncry_exit;
    keya = MD5_str((unsigned char*)tmp, 32, 1);
    free(tmp); tmp = NULL;

    tmp = substr(key, 16, 16);
    if(tmp == NULL) goto doReqEncry_exit;
    keyb = MD5_str((unsigned char*)tmp, 32, 1);
    free(tmp); tmp = NULL;


	if(ckey_length != 0){
        tmp = microtime();
        //printf("--mtime=:%s\n", tmp);
        tmp2 = MD5_str((unsigned char*)tmp, 32, 1);
        free(tmp); tmp = NULL;
		keyc = substr(tmp2, -ckey_length, -1);
		free(tmp2); tmp2 = NULL;
	}
	else{
		keyc = "";
	}

    len2 = eLIBs_strlen(keya) + eLIBs_strlen(keyc);
    tmp = (char*)malloc(len2+1);
    if(tmp == NULL) goto doReqEncry_exit;
    eLIBs_memset(tmp, 0, len2+1);
    eLIBs_sprintf(tmp, "%s%s", keya,keyc);
    tmp2 = MD5_str((unsigned char*)tmp, 32, 1);
    free(tmp); tmp=NULL;
    eLIBs_sprintf(cryptkey, "%s%s", keya, tmp2);
    free(tmp2); tmp2=NULL;
	key_length = eLIBs_strlen(cryptkey);

    orglen = eLIBs_strlen(org);
	tmp = (char*)malloc(orglen+80);
	eLIBs_memset(tmp, 0, orglen+80);
	eLIBs_sprintf(tmp, "%s%s", org, keyb);

    tmp2 = MD5_str((unsigned char*)tmp, 32, 1);
    free(tmp);tmp=NULL;

	tmp = substr(tmp2, 0, 16);
    free(tmp2);tmp2=NULL;

    eLIBs_sprintf(tmbuf, "%010ld", (expiry!=0) ?  expiry + ((diyTM==-1)?getTm():diyTM)  : 0);

    len3 = eLIBs_strlen(tmbuf) + eLIBs_strlen(tmp) + 5 + orglen;
	tmp2 = (char*) malloc(len3+1);
	eLIBs_memset(tmp2, 0, len3+1);
	eLIBs_sprintf(tmp2, "%s%s%05d%s", tmbuf, tmp, expiry, org);
    free(tmp);tmp=NULL;

	string_length = eLIBs_strlen(tmp2);
	tmp = (char*)malloc(string_length+1);
	eLIBs_memset(tmp, 0, string_length+1);

    
    for(; i < 256; i++) {
		box[i] = i;
        rndkey[i] = (unsigned char)cryptkey[i % key_length];
    }

    for(i=0; i<256; i++) {
		unsigned char itmp;
        j = (j + box[i] + rndkey[i]) % 256;
        itmp = box[i];
        box[i] = box[j];
        box[j] = itmp;
    }

    for(j=0,i = 0; i < string_length; i++) {
		unsigned char itmp;
        a = (a + 1) % 256;
        j = (j + box[a]) % 256;
        itmp = box[a];
        box[a] = box[j];
        box[j] = itmp;

        //unsigned char t = (tmp2[i] ^ (box[(box[a] + box[j]) % 256]));
        //printf("chr%d=%d\n", i, t);

		tmp[i] = (char) (tmp2[i] ^ (box[(box[a] + box[j]) % 256]));
    }

    free(tmp2); tmp2=NULL;

    //!!!!!!!!!!!!!!!!!!!!!!!
    //注意：下面base64处理的unsig char*，即传入的参数我们不可以理解为字符串，因为其中某个字节可能为0，这会影响数据的完整性
    // 所以应该将其当作数据流来处理，其长度就不可以用eLIBs_strlen(tmp)了，而是从上面的计算得到，即string_length


    //after encode,it's maxlen: 136.1%
    len4 = (int)(/*eLIBs_strlen(tmp)*/string_length * 1.5);
    tmp2 = (char*)malloc(len4);
    eLIBs_memset(tmp2, 0, len4);

    base64_encode((const unsigned char*)tmp, tmp2, /*eLIBs_strlen(tmp)*/string_length);
    free(tmp); tmp=NULL;

    //delete all '='
    delete_string(tmp2, '=');

    len5 = eLIBs_strlen(keyc) + eLIBs_strlen(tmp2) + 1;
    tmp = (char*) malloc(len5);
    eLIBs_memset(tmp, 0, len5);
    eLIBs_sprintf(tmp, "%s%s", keyc, tmp2);

doReqEncry_exit:
    if( tmp2 != NULL ) free(tmp2);
    if( key != NULL )  free(key);
    if( keya != NULL ) free(keya);
    if( keyb != NULL ) free(keyb);
    if( keyc != NULL ) free(keyc);

    return tmp;
}
//////////////////////////////////////////////////////////////////////
