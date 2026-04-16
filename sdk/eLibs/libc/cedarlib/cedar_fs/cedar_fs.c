/*
*********************************************************************************************************
*                                                    eMOD
*                                   the Easy Portable/Player Operation System
*                                              mod_mmp sub-system
*
*                                    (c) Copyright 2008-2009, Kevin.Z China
*                                              All Rights Reserved
*
* File   : cedar_fs.c
* Version: V1.0
* By     : kevin
* Date   : 2009-2-2 11:38
* Modify : sunny, 2010-4-1 16:09,
*           文件系统封装层兼容字节对齐和扇区对齐两种机制，由用户自行配置自己需要的机制。
*********************************************************************************************************
*/
#include "cedar_fs_s.h"
#include "cedar_fs.h"
//#include "cedar_fs_normal.h"
//#include "cedar_fs_align.h"
//#include "cedar_fs_usr_def.h"

__s32   cedar_fs_work_mode = CEDAR_FS_WORK_MODE_SECTALIGN;//CEDAR_FS_WORK_MODE_BYTEALIGN;
__s32   CEDAR_FS_CACHE_SIZE = (1024 * 512);//(1024 * 256);//(1024 * 64);
__s32   CEDAR_FS_CACHE_BITS = 19;//16;
__u32   module_id = 0;  //模块id号
#if 1
static unsigned char key[8]={5,2,4,1,0,7,6,3};//the KEY 0~7，对称式加密，加密解密为同一组密钥
static unsigned char g_key[8]={0x1a,0x91,3,4,0x55,0x66,0x77,0x88};
static unsigned char g_string[16] = {0x61,0x6c,0x6c,0x77,0x69,0x6e,0x6e,0x65,0x72,0x5f,0x65,0x70,0x6b,0x30,0x30,0x31};
static __u8 g_nEncrypt = 0;

static __u32 g_cedar_encrytp_mod = 0;

__s32 CEDAR_fs_set_encrytp_mod(__u32 mode)
{
    g_cedar_encrytp_mod = mode;
    
    __log("[YG] g_cedar_encrytp_mod:%d\n",g_cedar_encrytp_mod);
    return g_cedar_encrytp_mod;
}
/****解密****/
static void aw_Data_Decrypt(int pos,unsigned char *s,unsigned int len)
{
    unsigned int i;
    unsigned int j;
    unsigned char temp;
    unsigned char temp1;
    int key_index =0 ;

    for(j=0; j<len; j++)
    {
        temp = 0;
        temp |= (0x01&s[j])<<key[0];
        temp |= ((0x02&s[j])>>1)<<key[1];
        temp |= ((0x04&s[j])>>2)<<key[2];
        temp |= ((0x08&s[j])>>3)<<key[3];
        temp |= ((0x10&s[j])>>4)<<key[4];
        temp |= ((0x20&s[j])>>5)<<key[5];
        temp |= ((0x40&s[j])>>6)<<key[6];
        temp |= ((0x80&s[j])>>7)<<key[7];
        key_index = (pos+j)%8;

        temp1 = temp^g_key[key_index];

        s[j] = temp1;
    }
}

#endif

__s32  CEDAR_fs_set_workmod(__s32 mode)
{
    WARNING("===22===cedar_fs_work_mode:%d==================\n",cedar_fs_work_mode);

    cedar_fs_work_mode = mode;
    return cedar_fs_work_mode;
}


__s32  CEDAR_fs_get_workmod(void)
{
    return cedar_fs_work_mode;
}

/*******************************************************************************
Function name: CEDAR_fs_SetCacheSize
Description: 
    1.有些psr例如flv_psr不需要太大的cache, cache太大反而对FFRRJUMP性能影响很大.故提供本
    接口，让flv_psr自行把cache_size设小.
Parameters: 
    1.mode:表示是哪种mode下的cache size
Return: 
    
Time: 2010/1/10
*******************************************************************************/
int CEDAR_fs_SetCacheSize(int cache_size, int mode)
{
    __s32 cache_bits = 0;
    CEDAR_FS_CACHE_SIZE = cache_size;
    while(cache_size!=0)
    {
        cache_size = cache_size>>1;
        cache_bits++;
    }
    CEDAR_FS_CACHE_BITS = cache_bits - 1;
    
    if(mode == CEDAR_FS_WORK_MODE_SECTALIGN)
    {
        WARNING("CEDAR_FS_CACHE_SIZE[%d], CEDAR_FS_CACHE_BITS[%d]\n", CEDAR_FS_CACHE_SIZE, cache_bits);
//        CEDAR_FS_CACHE_SIZE = cache_size;
//        CEDAR_FS_CACHE_BITS = cache_bits;
        return 0;
    }
    else if(CEDAR_FS_WORK_MODE_HERBCACHE == mode)
    {
        WARNING("mode = CEDAR_FS_WORK_MODE_HERBCACHE, cachesize =[%d]MB\n", CEDAR_FS_CACHE_SIZE/(1024*1024));
        return 0;
    }
    else
    {
        WARNING("fatal error, mode[%x]\n", mode);
        return -1;
    }
}

void  CEDAR_fs_set_mid(__u32 mid) //因为fs buffer mode要开线程， epdk系统下，开线程得给一个module id.
{
    module_id = mid;
}

CedarFS* newCedarFs(__s32 nFSMode)  //CEDAR_FS_WORK_MODE_BYTEALIGN
{
    CedarFS *pCedarFS = NULL;
        WARNING("[3]nFSMode:%d\n",nFSMode);
    switch (nFSMode)
    {
        case CEDAR_FS_WORK_MODE_BYTEALIGN:
        {
            pCedarFS = (CedarFS*)newCedarFSNormal();
            break;
        }
        case CEDAR_FS_WORK_MODE_SECTALIGN:
        {
            pCedarFS = (CedarFS*)newCedarFSAlign();
            break;
        }
        case CEDAR_FS_WORK_MODE_USER_DEFINED:
        {
            pCedarFS = (CedarFS*)newCedarFSUsrDef();
            break;
        }
        case CEDAR_FS_WORK_MODE_HERBCACHE:
        {
           // pCedarFS = (CedarFS*)newHerbFSCache();
            break;
        }
        default:    //CEDAR_FS_WORK_MODE_NO_CACHE
        {
            pCedarFS = (CedarFS*)newCedarFSDirect();
            break;
        }
    }
    return pCedarFS;
}

void deleteCedarFs(CedarFS *pCedarFS)
{
    WARNING("deleteCedarFs pCedarFS->cedar_fs_work_mode:%d\n", pCedarFS->cedar_fs_work_mode);
    switch (pCedarFS->cedar_fs_work_mode)
    {
        case CEDAR_FS_WORK_MODE_BYTEALIGN:
        {
            deleteCedarFSNormal((CedarFSNormal*)pCedarFS);
            break;
        }
        case CEDAR_FS_WORK_MODE_SECTALIGN:
        {
            deleteCedarFSAlign((CedarFSAlign*)pCedarFS);
            break;
        }
        case CEDAR_FS_WORK_MODE_USER_DEFINED:
        {
            deleteCedarFSUsrDef((CedarFSUsrDef*)pCedarFS);
            break;
        }
        case CEDAR_FS_WORK_MODE_HERBCACHE:
        {
            //deleteHerbFSCache((HerbFSCache*)pCedarFS);
            break;
        }
        default:    //CEDAR_FS_WORK_MODE_NO_CACHE
        {
            deleteCedarFSDirect((CedarFSDirect*)pCedarFS);
            break;
        }
    }
    return;
}

/*
*********************************************************************************************************
*                           CEDAR FILE OPEN
*
* Description: open cedar media file;
*
* Arguments  : path     media file path;
*              mode     open mode;
*
* Returns    : handle for the file operation;
*               =   0, open media file failed;
*              !=   0, open media file successed;
* Note       : if we read some small block from file system frequently, the speed will
*              be very slow, so, we add an adapt layer to accelerate the access speed.
*********************************************************************************************************
*/
#if 1
FILE *CEDAR_fopen(const char *path, const char *mode)
{
    FILE *fp = NULL;
    CedarFS *pCedarFS = NULL;
    __s32   nFSMode = cedar_fs_work_mode;//CEDAR_FS_WORK_MODE_BYTEALIGN;
    
    __u8 tmp[20] = {0};
    __s32 retval;
    int i;
    __s32 key_type = 0;
    __s8 keyname[8] = {0};
    __s32 tmp_data;

    if (!path || !mode)
    {
        WARNING("Parameter for open cedar file is invalid!");
        return NULL;
    }

    pCedarFS = newCedarFs(nFSMode);
    pCedarFS->SetCacheSize(pCedarFS, CEDAR_FS_CACHE_SIZE);
    fp = pCedarFS->cedarfs_fopen(pCedarFS, path, mode);
    if (NULL == fp)
    {
        WARNING("fopen fail");
        deleteCedarFs(pCedarFS);
        return NULL;
    }
    
    if(g_cedar_encrytp_mod == 0)
    {
        WARNING("video_encrypt config information error\n");
        g_nEncrypt = 0;

    }
    else
    {
        for(i=0;i<8;i++)
        {
            
            eLIBs_sprintf(keyname,"key%d",i);
            esCFG_GetKeyValue("video_encrypt", keyname, &tmp_data, 1);
            g_key[i] = (__u8)tmp_data;
        }
        retval = pCedarFS->cedarfs_fseek(pCedarFS, -20, SEEK_END);
        retval = pCedarFS->cedarfs_fread(pCedarFS, tmp, 1, 20);
        if (EPDK_YES != eLIBs_memcmp(tmp, g_string, 16))
        {
            g_nEncrypt = 0;
            if(g_cedar_encrytp_mod == 1)//play Encryption only
            {
                retval = pCedarFS->cedarfs_fclose(pCedarFS);
                deleteCedarFs(pCedarFS);
                return NULL;
            }
            __log("[CEDAR_fopen]it is not Encrypt video file!\n");
        }
        else
        {
            g_nEncrypt = 1;
            eLIBs_memcpy(g_key,tmp+16,4);
            __log("[CEDAR_fopen]it is Encrypt video file!\n");
        }
        
        pCedarFS->cedarfs_fseek(pCedarFS, 0, SEEK_SET);

    }

    WARNING("cedar_fs select mode[%d]", pCedarFS->cedar_fs_work_mode);
    return (FILE *)pCedarFS;
}
#endif
#if 0
FILE* CEDAR_fopen(const char *path, const char *mode)
{
    FILE *fp = NULL;
    CedarFS *pCedarFS = NULL;
    __s32   nFSMode = cedar_fs_work_mode;//CEDAR_FS_WORK_MODE_BYTEALIGN;
    if(!path || !mode)
    {
        WARNING("Parameter for open cedar file is invalid!\n");
        return NULL;
    }
    WARNING("nFSMode:%d\n", nFSMode);
    pCedarFS = newCedarFs(nFSMode);
    pCedarFS->SetCacheSize(pCedarFS, CEDAR_FS_CACHE_SIZE);
    fp = pCedarFS->cedarfs_fopen(pCedarFS, path, mode);
    if(NULL == fp)
    {
        WARNING("fopen fail\n");
        deleteCedarFs(pCedarFS);
        return NULL;
    }
    WARNING("cedar_fs select mode[%d]\n", pCedarFS->cedar_fs_work_mode);
    return (FILE*)pCedarFS;
}
#endif
/*
*********************************************************************************************************
*                           CEDAR FILE CLOSE
*
* Description: close cedar media file;
*
* Arguments  : fp       cedar file handle;
*
* Returns    : clsoe file result;
*               =   0, close file successed;
*               <   0, close file failed;
* Note       : if we read some small block from file system frequently, the speed will
*              be very slow, so, we add an adapt layer to accelerate the access speed.
*********************************************************************************************************
*/
int CEDAR_fclose(FILE *fp)
{
    int retval = -1;
    CedarFS *pCedarFS = (CedarFS*)fp;
    if(!fp)
    {
        WARNING("file handle is invalid when close cedar file!\n");
        return -1;
    }
    retval = pCedarFS->cedarfs_fclose(pCedarFS);
    deleteCedarFs(pCedarFS);
    return retval;
}


/*
*********************************************************************************************************
*                           READ CEDAR FILE DATA
*
* Description: read cedar media file;
*
* Arguments  : buf      buffer for store file data;
*              size     size of block for read;
*              count    block count for read;
*              fp       cedar file handle;
*
* Returns    : size of data read from file;
*
* Note       : if we read some small block from file system frequently, the speed will
*              be very slow, so, we add an adapt layer to accelerate the access speed.
*********************************************************************************************************
*/
int CEDAR_fread(void *buf, int size, int count, FILE *fp)
{
    int retval = 0;
    int pos = 0;
    CedarFS *pCedarFS = (CedarFS *)fp;

    if (!fp || !size || !count || !buf)
    {
        WARNING("File handle or parameter is invalid when read file!");
        return 0;
    }
    
    pos = (int)CEDAR_ftell(fp);
    retval = pCedarFS->cedarfs_fread(pCedarFS, buf, size, count);
    if(g_nEncrypt == 1)
    {
        aw_Data_Decrypt(pos,buf,retval);
    }
    
    return retval;
}

/*
*********************************************************************************************************
*                           WRITE CEDAR FILE DATA
*
* Description: write cedar media file;
*
* Arguments  : buf      buffer for store file data;
*              size     size of block for read;
*              count    block count for read;
*              fp       cedar file handle;
*
* Returns    : size of data read from file;
*
* Note       : if we read some small block from file system frequently, the speed will
*              be very slow, so, we add an adapt layer to accelerate the access speed.
*********************************************************************************************************
*/
int CEDAR_fwrite(void *buf, int size, int count, FILE *fp)
{
    int retval = 0;
    CedarFS *pCedarFS = (CedarFS*)fp;
    if(!fp || !size || !count || !buf)
    {
        WARNING("File handle or parameter is invalid when write file!\n");
        return 0;
    }
    retval = pCedarFS->cedarfs_fwrite(pCedarFS, buf, size, count);
    return retval;
}


/*
*********************************************************************************************************
*                           SEEK CEDAR FILE POINTER
*
* Description: seek cedar media file;
*
* Arguments  : fp       cedar file handle;
*              offset   offset for seek file pointer;
*              origin   position mode for seek file pointer;
*
* Returns    : result;
*               =   0, seek cedar file pointer successed;
*              !=   0, seek cedar file pointer failed;
*
* Note       : if we read some small block from file system frequently, the speed will
*              be very slow, so, we add an adapt layer to accelerate the access speed.
*********************************************************************************************************
*/
int CEDAR_fseek(FILE *fp, __s64 offset, int origin)
{
    int retval = 0;
    __s64 tmp = -20;
    CedarFS *pCedarFS = (CedarFS *)fp;

    if (!fp)
    {
        WARNING("File handle is invalid when read data!");
        return 0;
    }

    if(g_nEncrypt == 1 && origin == SEEK_END)
    {
        offset = (__s64)(offset+tmp);
    }
    retval = pCedarFS->cedarfs_fseek(pCedarFS, offset, origin);
    return retval;
}

/*
*********************************************************************************************************
*                           TELL THE POSITION OF CEDAR FILE POINTER
*
* Description: tell the position of cedar media file;
*
* Arguments  : fp       cedar file handle;
*
* Returns    : result, file pointer position;
*
* Note       : if we read some small block from file system frequently, the speed will
*              be very slow, so, we add an adapt layer to accelerate the access speed.
*********************************************************************************************************
*/
__s64 CEDAR_ftell(FILE *fp)
{
    __s64 retval = 0;
    CedarFS *pCedarFS = (CedarFS*)fp;
    if(!fp)
    {
        WARNING("File handle is invalid when tell file pointer!\n");
        return -1;
    }
    retval = pCedarFS->cedarfs_ftell(pCedarFS);
    return retval;
}

int CEDAR_FIOCTRL(FILE *fp, __s32 Cmd, __s32 Aux, void *pBuffer)
{
    FILE *pFilefp;
    CedarFS *pCedarFS = (CedarFS*)fp;
    if(!fp)
    {
        WARNING("File handle or parameter is invalid when read file!\n");
        return -1;
    }
    pFilefp = pCedarFS->GetFp(pCedarFS);
    return FIOCTRL(pFilefp, Cmd, Aux, pBuffer);
}


/*
*********************************************************************************************************
*                           TELL THE POSITION OF CEDAR FILE POINTER
*
* Description: get the size of cedar media file;
*
* Arguments  : fp       cedar file handle;
*
* Returns    : result, file pointer position;
*
* Note       : if we read some small block from file system frequently, the speed will
*              be very slow, so, we add an adapt layer to accelerate the access speed.
*********************************************************************************************************
*/
__u32 CEDAR_fsize(FILE *fp)
{
    __u32   size;
    __s64   size_s64;
    //__s64   nPos;
    CedarFS *pCedarFS = (CedarFS*)(fp);
    if(!fp)
    {
        WARNING("File handle is invalid when fsize!\n");
        return (__u32)-1;
    }
    //nPos = pCedarFS->ftell(pCedarFS);
    pCedarFS->cedarfs_fseek(pCedarFS, 0, SEEK_END);
    size_s64 = pCedarFS->cedarfs_ftell(pCedarFS);
    pCedarFS->cedarfs_fseek(pCedarFS, 0, SEEK_SET);
    if(size_s64 > 0xffffffff)
    {
        WARNING("fatal error! file size > __u32\n");
    }
    size = (__u32)size_s64;
    if(g_nEncrypt == 1)
    {
        size = size-20;
    }
    return size;
}



#if 0
/*
*********************************************************************************************************
*                           CEDAR FILE OPEN
*
* Description: open cedar media file;
*
* Arguments  : path     media file path;
*              mode     open mode;
*
* Returns    : handle for the file operation;
*               =   0, open media file failed;
*              !=   0, open media file successed;
* Note       : if we read some small block from file system frequently, the speed will
*              be very slow, so, we add an adapt layer to accelerate the access speed.
*********************************************************************************************************
*/
FILE* CEDAR_fopen0(const char *path, const char *mode)
{
    FILE *fp = NULL;
    
    if(!path || !mode)
    {
        WARNING("Parameter for open cedar file is invalid!\n");
        return NULL;
    }

    switch (cedar_fs_work_mode)
    {
        case CEDAR_FS_WORK_MODE_BYTEALIGN:
        fp = CEDAR_nfopen(path, mode);
        break;

        case CEDAR_FS_WORK_MODE_SECTALIGN:
        fp = CEDAR_afopen(path, mode);
        break;

        case CEDAR_FS_WORK_MODE_USER_DEFINED:
        fp = CEDAR_ufopen(path, mode);
        break;

        default:
        fp = eLIBs_fopen(path, mode);
        break;
    }
    return fp;
}

/*
*********************************************************************************************************
*                           CEDAR FILE CLOSE
*
* Description: close cedar media file;
*
* Arguments  : fp       cedar file handle;
*
* Returns    : clsoe file result;
*               =   0, close file successed;
*               <   0, close file failed;
* Note       : if we read some small block from file system frequently, the speed will
*              be very slow, so, we add an adapt layer to accelerate the access speed.
*********************************************************************************************************
*/
int CEDAR_fclose0(FILE *fp)
{
    int retval = -1;
    if(!fp)
    {
        WARNING("file handle is invalid when close cedar file!\n");
        return -1;
    }

    switch (cedar_fs_work_mode)
    {
        case CEDAR_FS_WORK_MODE_BYTEALIGN:
            retval = CEDAR_nfclose(fp);
            break;

        case CEDAR_FS_WORK_MODE_SECTALIGN:
            retval = CEDAR_afclose(fp);
            break;

        case CEDAR_FS_WORK_MODE_USER_DEFINED:
            retval = CEDAR_ufclose(fp);
            break;

        default:
            retval = eLIBs_fclose(fp);
            break;
    }
    return retval;
}


/*
*********************************************************************************************************
*                           READ CEDAR FILE DATA
*
* Description: close cedar media file;
*
* Arguments  : buf      buffer for store file data;
*              size     size of block for read;
*              count    block count for read;
*              fp       cedar file handle;
*
* Returns    : size of data read from file;
*
* Note       : if we read some small block from file system frequently, the speed will
*              be very slow, so, we add an adapt layer to accelerate the access speed.
*********************************************************************************************************
*/
int CEDAR_fread0(void *buf, int size, int count, FILE *fp)
{
    int retval = 0;
    if(!fp || !size || !count || !buf)
    {
        WARNING("File handle or parameter is invalid when read file!\n");
        return 0;
    }

    switch (cedar_fs_work_mode) 
    {
        case CEDAR_FS_WORK_MODE_BYTEALIGN:
            retval = CEDAR_nfread(buf, size, count, fp);
            break;

        case CEDAR_FS_WORK_MODE_SECTALIGN:
            retval = CEDAR_afread(buf, size, count, fp);
            break;

        case CEDAR_FS_WORK_MODE_USER_DEFINED:
            retval = CEDAR_ufread(buf, size, count, fp);
            break;

        default:
            retval = eLIBs_fread(buf, size, count, fp);
            break;
    }
    return retval;
}

/*
*********************************************************************************************************
*                           SEEK CEDAR FILE POINTER
*
* Description: seek cedar media file;
*
* Arguments  : fp       cedar file handle;
*              offset   offset for seek file pointer;
*              origin   position mode for seek file pointer;
*
* Returns    : result;
*               =   0, seek cedar file pointer successed;
*              !=   0, seek cedar file pointer failed;
*
* Note       : if we read some small block from file system frequently, the speed will
*              be very slow, so, we add an adapt layer to accelerate the access speed.
*********************************************************************************************************
*/
int CEDAR_fseek0(FILE *fp, __s64 offset, int origin)
{
    int retval = 0;
    if(!fp)
    {
        WARNING("File handle is invalid when read data!\n");
        return 0;
    }

    switch (cedar_fs_work_mode)
    {
        case CEDAR_FS_WORK_MODE_BYTEALIGN:
            retval = CEDAR_nfseek(fp, offset, origin);
            break;

        case CEDAR_FS_WORK_MODE_SECTALIGN:
            retval = CEDAR_afseek(fp, offset, origin);
            break;

        case CEDAR_FS_WORK_MODE_USER_DEFINED:
            retval = CEDAR_ufseek(fp, offset, origin);
            break;

        default:
            retval = eLIBs_fseek(fp, offset, origin);
            break;
    }
    return retval;
}

/*
*********************************************************************************************************
*                           TELL THE POSITION OF CEDAR FILE POINTER
*
* Description: tell the position of cedar media file;
*
* Arguments  : fp       cedar file handle;
*
* Returns    : result, file pointer position;
*
* Note       : if we read some small block from file system frequently, the speed will
*              be very slow, so, we add an adapt layer to accelerate the access speed.
*********************************************************************************************************
*/
__s64 CEDAR_ftell0(FILE *fp)
{
    __s64 retval = 0;
    if(!fp)
    {
        WARNING("File handle is invalid when tell file pointer!\n");
        return -1;
    }

    switch (cedar_fs_work_mode)
    {
        case CEDAR_FS_WORK_MODE_BYTEALIGN:
            retval = CEDAR_nftell(fp);
            break;

        case CEDAR_FS_WORK_MODE_SECTALIGN:
            retval = CEDAR_aftell(fp);
            break;

        case CEDAR_FS_WORK_MODE_USER_DEFINED:
            retval = CEDAR_uftell(fp);
            break;

        default:
            retval = eLIBs_ftell(fp);
            break;
    }
    return retval;
}


/*
*********************************************************************************************************
*                           TELL THE POSITION OF CEDAR FILE POINTER
*
* Description: get the size of cedar media file;
*
* Arguments  : fp       cedar file handle;
*
* Returns    : result, file pointer position;
*
* Note       : if we read some small block from file system frequently, the speed will
*              be very slow, so, we add an adapt layer to accelerate the access speed.
*********************************************************************************************************
*/
__u32 CEDAR_fsize0(FILE *fp)
{
    __u32 size;

/*
    if (cedar_fs_work_mode == CEDAR_FS_WORK_MODE_USER_DEFINED)
    {
        return 0xFFFFFF;
    }
*/    
    CEDAR_fseek(fp,0,SEEK_END);
    size = (__u32)CEDAR_ftell(fp);
    CEDAR_fseek(fp,0,SEEK_SET);
    return size;
}
#endif

