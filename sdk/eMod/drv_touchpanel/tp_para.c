/*
*********************************************************************************************************
*											        ePDK
*						            the Easy Portable/Player Develop Kits
*									           ir key driver
*
*						        (c) Copyright 2006-2007, Steven.ZGJ China
*											All	Rights Reserved
*
* File    : tp_para.c
* By      : Jerry
* Version : V1.00
*********************************************************************************************************
*/
#include "tp_para.h"
#include "string.h"

static  __s32  _get_str2int(char *saddr, __s32 *flag)
{
    char  *src;
    char   off;
    __u32  value = 0;

    src = saddr;
    off = 0;         //0代表10进制，1代表16进制, 2代表10进制的负数

    if((src[0] == '0') && ((src[1] == 'x') || (src[1] == 'X')))
    {
        src += 2;
        off  = 1;
    }
    else if((src[0] == '-'))  //是负数
    {
        src += 1;
        off = 2;
    }
    if((!off) || (off == 2))
    {
        while(*src != '\0')
        {
            if((*src >= '0') && (*src <= '9'))
            {
                value = value * 10 + (*src - '0');
                src ++;
            }
            else
            {
                return -1;
            }
        }
        if(off == 2)
        {
            value = -value;
        }
    }
    else if(off == 1)
    {
        while(*src != '\0')
        {
            if((*src >= '0') && (*src <= '9'))
            {
                value = value * 16 + (*src - '0');
                src ++;
            }
            else if((*src >= 'A') && (*src <= 'F'))
            {
                value = value * 16 + (*src - 'A' + 10);
                src ++;
            }
            else if((*src >= 'a') && (*src <= 'f'))
            {
                value = value * 16 + (*src - 'a' + 10);
                src ++;;
            }
            else
            {
                return -1;
            }
        }
    }

    return value;
}
//此函数获取keyname, itemname, 以及itemvalue，返回 0表示失败，否则表示当前处理的长度
static  __s32 _get_item(char *saddr, char *name, char *value, __u32 line_len)
{
    char *src, *dstname, *dstvalue;
    __u32 len;

    src = saddr;
    dstname = name;
    dstvalue = value;

    len = 0;
    while(*src != '=')
    {
        if(*src != ' ')
        {
            *dstname++ = *src;
            len ++;
        }
        src ++;
        line_len --;
        if(len > 256)
        {
            __msg("key name too long\n");
            return -1;
        }
    }
    *dstname = '\0';
    src ++;      //跳过 '='
    line_len --;

    len = 0;
    while((*src != 0x0D) && (line_len--))
    {
        if(*src != ' ')
        {
            *dstvalue++ = *src;
            len ++;
        }
        src ++;
        if(len > 256)
        {
            __msg("key name too long\n");
            return -1;
        }
    }
    *dstvalue = '\0';

    return 0;
}
//此函数返回当前行的长度，用指针返回当前的意义
/********************************************
* flag = 0      //当前是注释行，或空行
*      = 1      //当前是字段行
*      = 2      //当前是子项行，属于字段的下一项
*      = -1     //当前行不符合规范，出错
*********************************************/
static  __s32  _get_line(char *daddr, __s32  *flag, __u32 total_len)
{
    char *src;
    __u32 len;

    src = daddr;
    if(*src == ';')          //注释行
    {
        *flag = 0;
    }
    else if((*src == 0x0D) && (*(src + 1) == 0x0A))     //回车行
    {
        *flag = 0;
        len = 2;

        return len;
    }
    else                     //子字段行
    {
        *flag = 1;
    }

    src ++;
    len = 1;
    while(--total_len)
    {
        if((*src == 0x0D) && (*(src+1) == 0x0A))      //如果是回车换行，表示当前行结束
        {
            len += 2;
            break;
        }

        src ++;
        len ++;
        if(len >= 512)
        {
            __msg("decode error in one line\n");
            *flag = -1;

            return 0;
        }
    }

    return len;
}

__s32 tp_getpara(__s32  *tp_para, __u32 sid)
{
    ES_FILE *pfile = NULL;
    char    *data, *src;
    __u32   len, line_len, check_sum;
    __s32   flag, value;
    char    itemname[128], itemvalue[128];

    pfile = eLIBs_fopen("E:\\tpcfg.ini", "r+");            //只读
    if(!pfile)                                                  //文件不存在
    {
        __wrn("para data file not exist\n");
        goto _err_out;
    }
    eLIBs_fseek(pfile, 0, 2);
    len = eLIBs_ftell(pfile);
    eLIBs_fseek(pfile, 0, 0);

    data = NULL;
    check_sum = 0;
    if(!len)
    {
        __wrn("bad tp cfg\n");
        goto _err_out;
    }
    data = esMEMS_Malloc(0, len);
    if(!data)
    {
        __wrn("fail to malloc memory to store data\n");
        goto _err_out;
    }
    eLIBs_fread(data, 1, len, pfile);
    eLIBs_fclose(pfile);
    pfile = NULL;
    src  = data;

    while(len)
    {
        line_len = _get_line(src, &flag, len);
        len -= line_len;
        switch(flag)
        {
            case 0:              //注释行，回车行
                src += line_len;
                break;
            case 1:
                if(_get_item(src, itemname, itemvalue, line_len))
                {
                    __wrn("get item fail\n");

                    goto _err_out;
                }
                src += line_len;
                value = _get_str2int(itemvalue, 0);

                if(!strcmp(itemname, "TP_PARA1"))
                {
                    tp_para[0] = value;
                    check_sum += value;
                }
                else if(!strcmp(itemname, "TP_PARA2"))
                {
                    tp_para[1] = value;
                    check_sum += value;
                }
                else if(!strcmp(itemname, "TP_PARA3"))
                {
                    tp_para[2] = value;
                    check_sum += value;
                }
                else if(!strcmp(itemname, "TP_PARA4"))
                {
                    tp_para[3] = value;
                    check_sum += value;
                }
                else if(!strcmp(itemname, "TP_PARA5"))
                {
                    tp_para[4] = value;
                    check_sum += value;
                }
                else if(!strcmp(itemname, "TP_PARA6"))
                {
                    tp_para[5] = value;
                    check_sum += value;
                }
                else if(!strcmp(itemname, "TP_PARA7"))
                {
                    tp_para[6] = value;
                    check_sum += value;
                }
                else if(!strcmp(itemname, "CHECK_SUM"))
                {
                    if(check_sum != value)
                    {
                        __wrn("tp para file check_sum error, is broken\n");

                        goto _err_out;
                    }
                }
                break;
            default:
                goto _err_out;
        }
    }
    esMEMS_Mfree(0, data);

    return EPDK_OK;
_err_out:
    tp_para[0] = -28238;
    tp_para[1] = 125;
    tp_para[2] = 54543608;
    tp_para[3] = 89;
    tp_para[4] = -19020;
    tp_para[5] = 34218656;
    tp_para[6] = 65536;

    if(data)
    {
        esMEMS_Mfree(0, data);
    }
    if(pfile)
    {
        eLIBs_fclose(pfile);
    }

    return EPDK_OK;
}

static  __u8  _set_int2str(char *srcchr, __s32 value)
{
    __u8  s, i, j, flag, offset;
    char  tmp[64];

    offset = 0;
    i = 0;
    flag = 0;
    if(value < 0)
    {
        offset = 1;
        flag = 1;
        value = -value;
    }
    while(value)
    {
        s = value%10;
        value /= 10;
        tmp[i++] = s;
    }
    for(j=0;j<i;j++)
    {
        srcchr[j + offset] = tmp[i - 1- j] + '0';
    }
    if(flag)
    {
        srcchr[0] = '-';
        i ++;

    }
    srcchr[j + offset] = 0;

    return i;
}

static  __s32  _set_oneline(const char *srcchr, __s32 value, ES_FILE *pfile)
{
    char  chr[64], valchr[64];
    __u8  len, vallen;

    strcpy(chr, srcchr);
    len = strlen(chr);
    chr[len ++] = ' ';
    chr[len ++] = '=';
    chr[len ++] = ' ';
    vallen = _set_int2str(valchr, value);    //获取数字的长度
    strcpy(chr + len, (const char *)valchr);
    len += vallen;
    len = strlen((const char *)chr);
    chr[len ++] = 0x0D;
    chr[len ++] = 0x0A;
    eLIBs_fwrite(chr, 1, len, pfile);

    return EPDK_OK;
}

__s32 tp_setpara(__s32 *tp_para)
{
    ES_FILE *pfile;
    __u32    check_sum;

    pfile = eLIBs_fopen("E:\\tpcfg.ini", "w+");    //删除原来文件(如果存在),创建新文件
    if(!pfile)
    {
        __wrn("fail to open tpcfg.ini, maybe file not exist\n");
        return EPDK_FAIL;
    }
    eLIBs_fseek(pfile, 0, 0);
    check_sum = 0;
    _set_oneline("TP_PARA1", tp_para[0], pfile);
    check_sum += tp_para[0];
    _set_oneline("TP_PARA2", tp_para[1], pfile);
    check_sum += tp_para[1];
    _set_oneline("TP_PARA3", tp_para[2], pfile);
    check_sum += tp_para[2];
    _set_oneline("TP_PARA4", tp_para[3], pfile);
    check_sum += tp_para[3];
    _set_oneline("TP_PARA5", tp_para[4], pfile);
    check_sum += tp_para[4];
    _set_oneline("TP_PARA6", tp_para[5], pfile);
    check_sum += tp_para[5];
    _set_oneline("TP_PARA7", tp_para[6], pfile);
    check_sum += tp_para[6];

    _set_oneline("CHECK_SUM", check_sum, pfile);

    eLIBs_fclose(pfile);

    return EPDK_OK;
}
