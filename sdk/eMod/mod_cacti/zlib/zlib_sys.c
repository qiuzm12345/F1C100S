
#include "zlib_sys.h"

#if EMULATOR_OS == WINDOWS_OS
#elif EMULATOR_OS == MELIS_OS
typedef signed char int8_t;
typedef unsigned char uint8_t;
typedef signed short int16_t;
typedef unsigned short uint16_t;
typedef signed int int32_t;
typedef unsigned int uint32_t;
typedef unsigned long uintptr_t;

typedef int8_t	Sint8;
typedef uint8_t	Uint8;
typedef int16_t	Sint16;
typedef uint16_t	Uint16;
typedef int32_t	Sint32;
typedef uint32_t	Uint32;

typedef unsigned int size_t;

typedef enum {
	ZLIB_FALSE = 0,
	ZLIB_TRUE  = 1
} ZLIB_bool;

void *ZLIB_revcpy(void *dst, const void *src, size_t len);
size_t ZLIB_strlcpy(char *dst, const char *src, size_t maxlen);
size_t ZLIB_strlcat(char *dst, const char *src, size_t maxlen);
char *ZLIB_strrev(char *string);
char *ZLIB_strupr(char *string);
char *ZLIB_strlwr(char *string);
char *ZLIB_strrchr(const char *string, int c);
char *ZLIB_ltoa(long value, char *string, int radix);
char *ZLIB_ultoa(unsigned long value, char *string, int radix);
long ZLIB_strtol(const char *string, char **endp, int base);
unsigned long ZLIB_strtoul(const char *string, char **endp, int base);
double ZLIB_strtod(const char *string, char **endp);
int ZLIB_strncasecmp(const char *str1, const char *str2, size_t maxlen);
int ZLIB_snprintf(char *text, size_t maxlen, const char *fmt, ...);

#define ZLIB_isupperhex(X)   (((X) >= 'A') && ((X) <= 'F'))
#define ZLIB_islowerhex(X)   (((X) >= 'a') && ((X) <= 'f'))
#define ZLIB_isdigit(X)  (((X) >= '0') && ((X) <= '9'))
#define ZLIB_isspace(X)  (((X) == ' ') || ((X) == '\t') || ((X) == '\r') || ((X) == '\n'))
#define ZLIB_toupper(X)  (((X) >= 'a') && ((X) <= 'z') ? ('A'+((X)-'a')) : (X))
#define ZLIB_tolower(X)  (((X) >= 'A') && ((X) <= 'Z') ? ('a'+((X)-'A')) : (X))
#define ZLIB_min(x, y)	(((x) < (y)) ? (x) : (y))
#define ZLIB_max(x, y)	(((x) > (y)) ? (x) : (y))

static size_t ZLIB_ScanLong(const char *text, int radix, long *valuep)
{
    const char *textstart = text;
    long value = 0;
    ZLIB_bool negative = ZLIB_FALSE;

    if ( *text == '-' ) {
        negative = ZLIB_TRUE;
        ++text;
    }
    if ( radix == 16 && strncmp(text, "0x", 2) == 0 ) {
        text += 2;
    }
    for ( ; ; ) {
        int v;
        if ( ZLIB_isdigit((unsigned char) *text) ) {
            v = *text - '0';
        } else if ( radix == 16 && ZLIB_isupperhex(*text) ) {
            v = 10 + (*text - 'A');
        } else if ( radix == 16 && ZLIB_islowerhex(*text) ) {
            v = 10 + (*text - 'a');
        } else {
            break;
        }
        value *= radix;
        value += v;
        ++text;
    }
    if ( valuep ) {
        if ( negative && value ) {
            *valuep = -value;
        } else {
            *valuep = value;
        }
    }
    return (text - textstart);
}
static size_t ZLIB_ScanUnsignedLong(const char *text, int radix, unsigned long *valuep)
{
    const char *textstart = text;
    unsigned long value = 0;

    if ( radix == 16 && strncmp(text, "0x", 2) == 0 ) {
        text += 2;
    }
    for ( ; ; ) {
        int v;
        if ( ZLIB_isdigit((unsigned char) *text) ) {
            v = *text - '0';
        } else if ( radix == 16 && ZLIB_isupperhex(*text) ) {
            v = 10 + (*text - 'A');
        } else if ( radix == 16 && ZLIB_islowerhex(*text) ) {
            v = 10 + (*text - 'a');
        } else {
            break;
        }
        value *= radix;
        value += v;
        ++text;
    }
    if ( valuep ) {
        *valuep = value;
    }
    return (text - textstart);
}
static size_t ZLIB_ScanFloat(const char *text, double *valuep)
{
    const char *textstart = text;
    unsigned long lvalue = 0;
    double value = 0.0;
    ZLIB_bool negative = ZLIB_FALSE;

    if ( *text == '-' ) {
        negative = ZLIB_TRUE;
        ++text;
    }
    text += ZLIB_ScanUnsignedLong(text, 10, &lvalue);
    value += lvalue;
    if ( *text == '.' ) {
        int mult = 10;
        ++text;
        while ( ZLIB_isdigit((unsigned char) *text) ) {
            lvalue = *text - '0';
            value += (double)lvalue / mult;
            mult *= 10;
            ++text;
        }
    }
    if ( valuep ) {
        if ( negative && value ) {
            *valuep = -value;
        } else {
            *valuep = value;
        }
    }
    return (text - textstart);
}

void *ZLIB_revcpy(void *dst, const void *src, size_t len)
{
    char *srcp = (char *)src;
    char *dstp = (char *)dst;
    srcp += len-1;
    dstp += len-1;
    while ( len-- ) {
        *dstp-- = *srcp--;
    }
    return dst;
}
size_t ZLIB_strlcpy(char *dst, const char *src, size_t maxlen)
{
    size_t srclen = strlen(src);
    if ( maxlen > 0 ) {
        size_t len = ZLIB_min(srclen, maxlen-1);
        memcpy(dst, src, len);
        dst[len] = '\0';
    }
    return srclen;
}
size_t ZLIB_strlcat(char *dst, const char *src, size_t maxlen)
{
    size_t dstlen = strlen(dst);
    size_t srclen = strlen(src);
    if ( dstlen < maxlen ) {
        ZLIB_strlcpy(dst+dstlen, src, maxlen-dstlen);
    }
    return dstlen+srclen;
}
char *ZLIB_strrev(char *string)
{
    size_t len = strlen(string);
    char *a = &string[0];
    char *b = &string[len-1];
    len /= 2;
    while ( len-- ) {
        char c = *a;
        *a++ = *b;
        *b-- = c;
    }
    return string;
}
char *ZLIB_strupr(char *string)
{
    char *bufp = string;
    while ( *bufp ) {
        *bufp = ZLIB_toupper((unsigned char) *bufp);
	++bufp;
    }
    return string;
}
char *ZLIB_strlwr(char *string)
{
    char *bufp = string;
    while ( *bufp ) {
        *bufp = ZLIB_tolower((unsigned char) *bufp);
	++bufp;
    }
    return string;
}
char *strrchr(const char *string, int c)
{
    const char *bufp = string + strlen(string) - 1;
    while ( bufp >= string ) {
        if ( *bufp == c ) {
            return (char *)bufp;
        }
	--bufp;
    }
    return NULL;
}

static char*  strtok_r(char* string_org,const char* demial,char** last)
{
	const char* spanp; //span表示分隔，p表示指针
	char c, sc; //c表示char字符，sc表示 span char
	char* tok;  //token表示分隔的段

	//当开始结尾都为NULL的时候，说明没有字符被查找，所以返回NULL
	if (string_org == NULL  && (string_org = *last) == NULL)
    {
		return (NULL);
    }

	//由goto组成的循环是在扫描字符串的时候，当遇到所需要匹配的字符时，略过这个字符。
	count:
	c = *string_org++;

	for (spanp = demial; (sc = *spanp++) != 0; )
    {
		if (c == sc)
        {
			goto count;
        }
    }

	//下一个字符为0，则表示到达了搜索结果，把last置为NULL，并返回NULL
	if (c == 0)
    {
		*last = NULL;
		return (NULL);
    }

	//把原始的字符串指针回退。
	tok = string_org -1;

	//开始扫描字符串中是否含有要匹配的字符，之后把这个匹配字符之前的部分返回。
	//这看似是个无限循环，但当源字符串和匹配字符串都走到结尾时，也就是string_org和sc都为NULL时，最外层循环最后会走到return(tok)结束循环。
	for (;;)
    {
		c = *string_org++;
		spanp = demial;

		do
        {
			if ((sc = *spanp++) == c)
            {
				if (c == 0)
                {
					string_org = NULL;
                }
				else
                {
					string_org[-1] = 0;
                }
				*last = string_org;
				return (tok);
            }
        } while (sc != 0);
    }
}

//把last设置为一个静态局部变量来保存余下内容的地址。
char * strtok(char *s, const char *delim)
{
    static char *lasts;

    return strtok_r(s, delim, &lasts);
}

static const char ntoa_table[] = {
    '0', '1', '2', '3', '4', '5', '6', '7', '8', '9',
    'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J',
    'K', 'L', 'M', 'N', 'O', 'P', 'Q', 'R', 'S', 'T',
    'U', 'V', 'W', 'X', 'Y', 'Z'
};

char *ZLIB_ltoa(long value, char *string, int radix)
{
    char *bufp = string;

    if ( value < 0 ) {
        *bufp++ = '-';
        value = -value;
    }
    if ( value ) {
        while ( value > 0 ) {
            *bufp++ = ntoa_table[value % radix];
            value /= radix;
        }
    } else {
        *bufp++ = '0';
    }
    *bufp = '\0';

    /* The numbers went into the string backwards. :) */
    if ( *string == '-' ) {
        ZLIB_strrev(string+1);
    } else {
        ZLIB_strrev(string);
    }

    return string;
}
char *ZLIB_ultoa(unsigned long value, char *string, int radix)
{
    char *bufp = string;

    if ( value ) {
        while ( value > 0 ) {
            *bufp++ = ntoa_table[value % radix];
            value /= radix;
        }
    } else {
        *bufp++ = '0';
    }
    *bufp = '\0';

    /* The numbers went into the string backwards. :) */
    ZLIB_strrev(string);

    return string;
}
long ZLIB_strtol(const char *string, char **endp, int base)
{
    size_t len;
    long value;

    if ( !base ) {
        if ( (strlen(string) > 2) && (strncmp(string, "0x", 2) == 0) ) {
            base = 16;
        } else {
            base = 10;
        }
    }

    len = ZLIB_ScanLong(string, base, &value);
    if ( endp ) {
        *endp = (char *)string + len;
    }
    return value;
}
unsigned long ZLIB_strtoul(const char *string, char **endp, int base)
{
    size_t len;
    unsigned long value;

    if ( !base ) {
        if ( (strlen(string) > 2) && (strncmp(string, "0x", 2) == 0) ) {
            base = 16;
        } else {
            base = 10;
        }
    }

    len = ZLIB_ScanUnsignedLong(string, base, &value);
    if ( endp ) {
        *endp = (char *)string + len;
    }
    return value;
}
double ZLIB_strtod(const char *string, char **endp)
{
    size_t len;
    double value;

    len = ZLIB_ScanFloat(string, &value);
    if ( endp ) {
        *endp = (char *)string + len;
    }
    return value;
}
int ZLIB_strncasecmp(const char *str1, const char *str2, size_t maxlen)
{
    char a = 0;
    char b = 0;
    while ( *str1 && *str2 && maxlen ) {
        a = ZLIB_tolower((unsigned char) *str1);
        b = ZLIB_tolower((unsigned char) *str2);
        if ( a != b )
            break;
        ++str1;
        ++str2;
        --maxlen;
    }
    return (int)((unsigned char)a - (unsigned char)b);
}
int ZLIB_snprintf(char *text, size_t maxlen, const char *fmt, ...)
{
    va_list ap;
    int retval;

    va_start(ap, fmt);
    retval = zlib_vsnprintf(text, maxlen, fmt, ap);
    va_end(ap);

    return retval;
}

static size_t zlib_PrintString(char *text, const char *string, size_t maxlen)
{
    char *textstart = text;
    while(*string && maxlen--)
    {
        *text++ = *string++;
    }
    return (text - textstart);
}
static size_t zlib_PrintUnsignedLong(char *text, unsigned long value, int radix, size_t maxlen)
{
    char num[130];
    size_t size;

    ZLIB_ultoa(value, num, radix);
    size = strlen(num);
    if( size >= maxlen)
    {
        size = maxlen-1;
    }
    ZLIB_strlcpy(text, num, size+1);

    return size;
}
static size_t zlib_PrintLong(char *text, long value, int radix, size_t maxlen)
{
    char num[130];
    size_t size;

    ZLIB_ltoa(value, num, radix);
    size = strlen(num);
    if(size >= maxlen)
    {
        size = maxlen-1;
    }
    ZLIB_strlcpy(text, num, size+1);

    return size;
}
static size_t zlib_PrintFloat(char *text, double arg, size_t maxlen)
{
    char *textstart = text;
    if ( arg ) {
        /* This isn't especially accurate, but hey, it's easy. :) */
        const double precision = 0.00000001;
        size_t len;
        unsigned long value;

        if ( arg < 0 ) {
            *text++ = '-';
            --maxlen;
            arg = -arg;
        }
        value = (unsigned long)arg;
        len = zlib_PrintUnsignedLong(text, value, 10, maxlen);
        text += len;
        maxlen -= len;
        arg -= value;
        if ( arg > precision && maxlen ) {
            int mult = 10;
            *text++ = '.';
            while ( (arg > precision) && maxlen ) {
                value = (unsigned long)(arg * mult);
                len = zlib_PrintUnsignedLong(text, value, 10, maxlen);
                text += len;
                maxlen -= len;
                arg -= (double)value / mult;
                mult *= 10;
            }
        }
    } else {
        *text++ = '0';
    }
    return (text - textstart);
}
int zlib_vsnprintf(char *text, size_t maxlen, const char *fmt, va_list ap)
{
		char *textstart = text;
    if ( maxlen <= 0 )
    {
        return 0;
    }
    --maxlen; /* For the trailing '\0' */
    while ( *fmt && maxlen ) {
        if ( *fmt == '%' ) {
            ZLIB_bool done = ZLIB_FALSE;
            size_t len = 0;
            ZLIB_bool do_lowercase = ZLIB_FALSE;
            int radix = 10;
            enum {
                DO_INT,
                DO_LONG,
                DO_LONGLONG
            } inttype = DO_INT;

            ++fmt;
            /* FIXME: implement more of the format specifiers */
            while ( *fmt == '.' || (*fmt >= '0' && *fmt <= '9') ) {
                ++fmt;
            }
            while (!done) {
                switch(*fmt) {
                    case '%':
                        *text = '%';
                        len = 1;
                        done = ZLIB_TRUE;
                        break;
                    case 'c':
                        /* char is promoted to int when passed through (...) */
                        *text = (char)va_arg(ap, int);
                        len = 1;
                        done = ZLIB_TRUE;
                        break;
                    case 'h':
                        /* short is promoted to int when passed through (...) */
                        break;
                    case 'l':
                        if ( inttype < DO_LONGLONG ) {
                            ++inttype;
                        }
                        break;
                    case 'I':
                        if ( strncmp(fmt, "I64", 3) == 0 ) {
                            fmt += 2;
                            inttype = DO_LONGLONG;
                        }
                        break;
                    case 'i':
                    case 'd':
                        switch (inttype) {
                            case DO_INT:
                                len = zlib_PrintLong(text, (long)va_arg(ap, int), radix, maxlen);
                                break;
                            case DO_LONG:
                                len = zlib_PrintLong(text, va_arg(ap, long), radix, maxlen);
                                break;
                            case DO_LONGLONG:
#ifdef ZLIB_HAS_64BIT_TYPE
                                len = ZLIB_PrintLongLong(text, va_arg(ap, Sint64), radix, maxlen);
#else
                                len = zlib_PrintLong(text, va_arg(ap, long), radix, maxlen);
#endif
                                break;
                        }
                        done = ZLIB_TRUE;
                        break;
                    case 'p':
                    case 'x':
                        do_lowercase = ZLIB_TRUE;
                        /* Fall through to 'X' handling */
                    case 'X':
                        if ( radix == 10 ) {
                            radix = 16;
                        }
                        if ( *fmt == 'p' ) {
                            inttype = DO_LONG;
                        }
                        /* Fall through to unsigned handling */
                    case 'o':
                        if ( radix == 10 ) {
                            radix = 8;
                        }
                        /* Fall through to unsigned handling */
                    case 'u':
                        switch (inttype) {
                            case DO_INT:
                                len = zlib_PrintUnsignedLong(text, (unsigned long)va_arg(ap, unsigned int), radix, maxlen);
                                break;
                            case DO_LONG:
                                len = zlib_PrintUnsignedLong(text, va_arg(ap, unsigned long), radix, maxlen);
                                break;
                            case DO_LONGLONG:
#ifdef ZLIB_HAS_64BIT_TYPE
                                len = ZLIB_PrintUnsignedLongLong(text, va_arg(ap, Uint64), radix, maxlen);
#else
                                len = zlib_PrintUnsignedLong(text, va_arg(ap, unsigned long), radix, maxlen);
#endif
                                break;
                        }
                        if ( do_lowercase ) {
                            ZLIB_strlwr(text);
                        }
                        done = ZLIB_TRUE;
                        break;
                    case 'f':
                        len = zlib_PrintFloat(text, va_arg(ap, double), maxlen);
                        done = ZLIB_TRUE;
                        break;
                    case 's':
                        len = zlib_PrintString(text, va_arg(ap, char*), maxlen);
                        done = ZLIB_TRUE;
                        break;
                    default:
                        done = ZLIB_TRUE;
                        break;
                }
                ++fmt;
            }
            text += len;
            maxlen -= len;
        } else {
            *text++ = *fmt++;
            --maxlen;
        }
    }
    *text = '\0';

    return (text - textstart);
}

int fsyslib_vfprintf(FILE *fp, const char * str, va_list argp)
{
	char string[13];
	char *p;
	int hex_flag ;
	int numbytes = 0;
	char fmt = '%';

	while( *str )
	{
		if( *str == '%' )
		{
			++str;
			p = string;
			hex_flag = HEX_X;
			switch( *str )
			{
				case 'd':
                          eLIBs_int2str_dec( va_arg( argp,  int ), string );
                          eLIBs_fwrite(p, eLIBs_strlen(p), 1 , fp );  // write string to file fp
                          numbytes += eLIBs_strlen(p);
						  ++str;
						  break;
				case 'x': hex_flag = HEX_x;	         // jump to " case 'X' "
				case 'p':
				case 'X':
                          eLIBs_int2str_hex( va_arg( argp,  int ), string, hex_flag );
                           eLIBs_fwrite(p, eLIBs_strlen(p), 1 , fp );
                          numbytes += eLIBs_strlen(p);
                          ++str;
						  break;
				case 'u':
                          eLIBs_uint2str_dec( va_arg( argp,  int ), string );
                          eLIBs_fwrite(p, eLIBs_strlen(p), 1 , fp );
                          numbytes += eLIBs_strlen(p);
						  ++str;
						  break;
				case 'c':
					      string[0] = va_arg( argp,  int );
					      eLIBs_fwrite(&(string[0]), sizeof(char), 1 , fp );
					      numbytes++;
						  ++str;
						  break;
				case 's':
                          p =  va_arg( argp,  char* );
                          eLIBs_fwrite(p, eLIBs_strlen(p), 1 , fp );
                          numbytes += eLIBs_strlen(p);
						  ++str;
						  break;
				default :
					       eLIBs_fwrite(&fmt, sizeof(char), 1 , fp );
					       numbytes ++;
					       eLIBs_fwrite(str, sizeof(char), 1 , fp );
					       numbytes ++;
						  ++str;                        // let 'str' point to next character.
			}
		}

		else
		{
			 eLIBs_fwrite(str++, sizeof(char), 1 , fp );
			  numbytes ++;
		}
	}
   return numbytes;
}

int zlib_fprintf(FILE *fp, const char * str, ...)
{
		char sbuf[2048];
    int res;
		va_list argp;
		va_start(argp, str);
		res = (int)zlib_vsnprintf(sbuf, 2048, str, argp);
		//res = fsyslib_vfprintf(fp, str, argp);
		va_end(argp);
		eLIBs_printf(sbuf);
    return res;
}

int zlib_printf(const char *format,...)
{
	char sbuf[2048];
	va_list ap;
	int retval;

	va_start(ap, format);
	retval = (int)zlib_vsnprintf(sbuf, 2048, format, ap);
	va_end(ap);

	eLIBs_printf(sbuf);
	return retval;
}


int strcasecmp(const char *lStr ,const char *rStr)
{
	while(*lStr && *rStr)
	{
		if( (*lStr) != (*rStr) && tolower(*lStr) != tolower(*rStr) )
			break;
		++lStr;
		++rStr;
	}
	return *lStr - *rStr;
}
char *strdup(const char *s)
{

	char *t = NULL;

	if( s && (NULL != (t = (char*)malloc((strlen(s)+1)))))
		strcpy(t, s);

	return t;
}

void * calloc( size_t _Count, size_t _Size)
{
	return esMEMS_Calloc(0, _Count, _Size);
}
void   free( void * _Memory)
{
	esMEMS_Mfree(0, _Memory);
	return;
}
void * malloc( size_t _Size)
{
	return esMEMS_Malloc(0, _Size);
}
void * realloc( void * _Memory, size_t _NewSize)
{
	return esMEMS_Realloc(0, _Memory, _NewSize);
}

clock_t clock(void)
{
	return esKRNL_TimeGet();
}
#endif
