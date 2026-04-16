#include "fat_virtual_disk.h"
#include "fat_virtual_disk_media.h"
#ifdef USBD_VIRTUAL_ONE_DISK_LUN
#define VIRTUAL_DISK_FAT_RSVD_SECTOR_COUNT	(0x20)
#define VIRTUAL_DISK_FAT_FATTABLE_NUM	(0x2)
#define VIRTUAL_DISK_FAT_DBR_BACKUP_SECTOR	(0x06)
#define VIRTUAL_DISK_FAT_FSINFO_SECTOR	(0x01)

#define FS_FAT_DISKINFO       1
#define FSYS_SUPPORT_SEC_ACCESS 1
/* BIOS parameter block (FAT12/FAT16) */
typedef struct __FSYS_FAT_BPB
{
    __u32               TotSec32;         /* RSVD + FAT + ROOT + FATA (>=64k) */
    __u32               FATSz32;          /* number of FAT sectors          */
    __u32               RootClus;         /* root dir clus for FAT32        */
    __u16               BytesPerSec;      /* _512_,1024,2048,4096           */
    __u16               RootEntCnt;       /* number of root dir entries     */
    __u16               TotSec16;         /* RSVD + FAT + ROOT + FATA (<64k) */
    __u16               FATSz16;          /* number of FAT sectors          */
    __u16               ExtFlags;         /* mirroring info                 */
    __u16               FSInfo;           /* position of FSInfo structure   */
    __u16               Signature;        /* 0xAA55 Signature               */
    __u16               RsvdSecCnt;       /* 1 for FAT12 & FAT16            */
    unsigned char       SecPerClus;       /* sec in allocation unit         */
    unsigned char       NumFATs;          /* 2                              */
} __fsys_fat_BPB_t;

/*
**********************************************************************************************************************
*             #define constants
**********************************************************************************************************************
*/
//#define FSYS_KNOWNMEDIA_NUM   sizeof(_fsys_wd_format_media_table) / sizeof(__fsys_wd_format_media_t)

/*
**********************************************************************************************************************
*             Local data types
**********************************************************************************************************************
*/

typedef struct {
    __s32   media_id;
    __u32   totsec32;
    __u32   hiddsec;
    __u16   totsec16;
    __u16   rootentcnt;
    __u16   fatsz16;
    __u16   secpertrk;
    __u16   numheads;
    char    secperclus;
    char    media; 
    char    fsystype;
} __fsys_wd_format_media_t;


//typedef struct 
//{
//    __u32   SecNum;
//    __u32   Num;
//} _FS_FAT_ROOTENTCNT ;


typedef struct 
{
    __u32 SecNum;
    __u16 Num;
} _FS_FAT_SECPERCLUST;


/*
**********************************************************************************************************************
*             Local Variables        
**********************************************************************************************************************
*/

/* table for getting number of root entries for a given media size */

//static const _FS_FAT_ROOTENTCNT _FS_auto_rootcnt[] = 
//{
//    {         0x100,     0x40 },
//    {         0x200,     0x80 },
//    {      0x0b40UL,     0xe0 },
//    {  0x0001f3c9UL,    0x100 },
//    {  0xffffffffUL,    0x200 }
//};

/* table for calculating cluster size */
static const _FS_FAT_SECPERCLUST _FS_auto_secperclust[] = 
{
    /* medias up to 512MB are formatted with FAT16 */
    {     0x0b40UL, 0x0001 },
    {      32680UL, 0x0002 },
    {     262144UL, 0x0004 },
    {     524288UL, 0x0008 },
    {    1048576UL, 0x0010 },
    /* medias bigger than 512MB are formatted with FAT32 */
    {   16777216UL, 0x0008 },
    {   33554432UL, 0x0010 },
    {   67108864UL, 0x0020 },
    { 0xffffffffUL, 0x0040 }
};

static int filesystem_meta_block_end = 0;
static unsigned char secperclust = 0;
static __u32 fatsz32 = 0;
static __u32 totsec32 = 0;
static __fsys_fat_BPB_t bpb;
static unsigned int data_len = 0;
static unsigned char *dbr_data_zone = NULL;
static unsigned char *rootdir_data_zone = NULL;
static unsigned char *fattab_data_zone = NULL;
static unsigned int fattab_data_block_num = 0; //存有效的fat表的截止块
static unsigned int FileClusNum = 0;
static unsigned int FileStartClus[USBD_VIRTUAL_DISK_DEST_FILE_NUM] = {0}; //存有效的fat表的截止块
#if 0
static int fat_virtual_disk_dump(void *buffer)
{
	int Index = 0;
	eLIBs_printf("\n"); 
	for (Index = 0; Index < 512; Index++) {
		if (Index % 16 == 0) {
			eLIBs_printf("\n0x%x:", Index); 
		}
		eLIBs_printf(" 0x%02x ", *((char *)buffer + Index)); 
	}
	eLIBs_printf("\n"); 
	return 0;
}
#endif
static unsigned char fat_virtual_disk_checksum(const __u8 *name)
{
	unsigned char s = name[0];
	s = (s<<7) + (s>>1) + name[1];	s = (s<<7) + (s>>1) + name[2];
	s = (s<<7) + (s>>1) + name[3];	s = (s<<7) + (s>>1) + name[4];
	s = (s<<7) + (s>>1) + name[5];	s = (s<<7) + (s>>1) + name[6];
	s = (s<<7) + (s>>1) + name[7];	s = (s<<7) + (s>>1) + name[8];
	s = (s<<7) + (s>>1) + name[9];	s = (s<<7) + (s>>1) + name[10];
	return s;
}
static int fat_virtual_disk_create_file(char *buff, const unsigned char *filename, unsigned int FileIndex)
{
	int filename_length = 0;
	int	date = 12, mon = 1, year = 2020 - 1980;
	int	sec = 59, min = 2, hour = 23;
	char *temp = NULL, *name_buff = buff;
	static unsigned int long_count = 0;

	temp = eLIBs_strchrlast((char *)filename, '.');
	filename_length = (temp - (char *)filename);
	if (filename_length <= 8)
	{
		int Index = 0;

		for (Index = 0; Index < filename_length; Index++)
		{
			*(name_buff + Index) = (char)eLIBs_toupper((int)*(filename + Index));
		}

		for (Index = filename_length; Index < 8; Index++)
		{
			*(name_buff + Index) = (char)0x20;
		}
		
		for (Index = 8; Index < 11; Index++)
		{
			*(name_buff + Index) = (char)eLIBs_toupper((int)*(filename + (Index - 8) + filename_length + 1));
		}
	}
	else 
	{
		unsigned char check_sum = 0;
		int Index = 0, name_index = 0, has_setting = 0;
		unsigned char LFN_0[0x20] = {0};
		unsigned char LFN_1[0x20] = {0}, LFN_1_used = 0, SFN[0x20] = {0};

		/*长目录项*/
		USB_OS_MEMSET(LFN_0, 0xff, 0x20);
		USB_OS_MEMSET(LFN_1, 0xff, 0x20);
		filename_length = USB_OS_STRLEN((const char *)filename);
		if (filename_length <= 13)
		{
			LFN_0[Index++] = 0x41;
		}
		else
		{
			LFN_0[Index++] = 0x01;
		}
		
		has_setting = 0;
		for (name_index = 0; name_index <= 4 && name_index < filename_length; name_index++)
		{
			LFN_0[Index++] = (char)*(filename + name_index);
			LFN_0[Index++] = 0x00;
			has_setting = 1;
		}
		//如果文件名结束但还有未使用的字节，则会在文件名后先填充两个字节的“00”，然后开始使用0XFF填充
		if (Index != 0x0b && has_setting) 
		{
			LFN_0[Index++] = 0x00;
			LFN_0[Index++] = 0x00;
		}
		
		Index = 0x0b;
		LFN_0[Index++] = 0x0f;//0xb 长目录项
		LFN_0[Index++] = 0x00;//0xc 保留

		LFN_0[Index++] = 0x00;//0xd 校验和

		has_setting = 0;
		for (; name_index <= 10 && name_index < filename_length; name_index++)
		{
			LFN_0[Index++] = (char)*(filename + name_index);
			LFN_0[Index++] = 0x00;
			has_setting = 1;
		}		
		//如果文件名结束但还有未使用的字节，则会在文件名后先填充两个字节的“00”，然后开始使用0XFF填充
		if (Index != 0x1a && has_setting) 
		{
			LFN_0[Index++] = 0x00;
			LFN_0[Index++] = 0x00;
		}

		Index = 0x1a;
		LFN_0[Index++] = 0x00; //0x1a 保留
		LFN_0[Index++] = 0x00; //0x1b 保留
		has_setting = 0;
		for (; name_index <= 12 && name_index < filename_length; name_index++)
		{
			LFN_0[Index++] = (char)*(filename + name_index);
			LFN_0[Index++] = 0x00;
			has_setting = 1;
		}
		//如果文件名结束但还有未使用的字节，则会在文件名后先填充两个字节的“00”，然后开始使用0XFF填充
		if (Index != 0x20 && has_setting) 
		{
			LFN_0[Index++] = 0x00;
			LFN_0[Index++] = 0x00;
		}

		if (filename_length > 13)
		{
			LFN_1_used = 1;
			Index = 0;
			LFN_1[Index++] = 0x42;
			has_setting = 0; 
			for (; name_index <= 17 && name_index < filename_length; name_index++)
			{
				LFN_1[Index++] = (char)*(filename + name_index);
				LFN_1[Index++] = 0x00;
				has_setting = 1; 
			}
			//如果文件名结束但还有未使用的字节，则会在文件名后先填充两个字节的“00”，然后开始使用0XFF填充
			if (Index != 0x0b && has_setting) 
			{
				LFN_1[Index++] = 0x00;
				LFN_1[Index++] = 0x00;
			}

			Index = 0x0b;
			LFN_1[Index++] = 0x0f;//0xb 长目录项
			LFN_1[Index++] = 0x00;//0xc 保留

			LFN_1[Index++] = 0x00;//0xd 校验和

			has_setting = 0; 
			for (; name_index <= 23 && name_index < filename_length; name_index++)
			{
				LFN_1[Index++] = (char)*(filename + name_index);
				LFN_1[Index++] = 0x00;
				has_setting = 1; 
			}		
			//如果文件名结束但还有未使用的字节，则会在文件名后先填充两个字节的“00”，然后开始使用0XFF填充
			if (Index != 0x1a && has_setting) 
			{
				LFN_1[Index++] = 0x00;
				LFN_1[Index++] = 0x00;
			}

			Index = 0x1a;
			LFN_1[Index++] = 0x00; //0x1a 保留
			LFN_1[Index++] = 0x00; //0x1b 保留
			has_setting = 0; 
			for (; name_index <= 25 && name_index < filename_length; name_index++)
			{
				LFN_1[Index++] = (char)*(filename + name_index);
				LFN_1[Index++] = 0x00;
				has_setting = 1; 
			}
			//如果文件名结束但还有未使用的字节，则会在文件名后先填充两个字节的“00”，然后开始使用0XFF填充
			if (Index != 0x20 && has_setting) 
			{
				LFN_1[Index++] = 0x00;
				LFN_1[Index++] = 0x00;
			}
		}
		
		/*短目录项*/
		for (Index = 0; Index < 6; Index++)
		{
			SFN[Index] = (char)eLIBs_toupper((int)*(filename + Index));
		}
		SFN[Index++] = '~';
		SFN[Index] = '0' + long_count++;
		
		temp = eLIBs_strchrlast((char *)filename, '.');
		filename_length = (temp - (char *)filename);
		for (Index = 8; Index < 11; Index++)
		{
			SFN[Index] = (char)eLIBs_toupper((int)*((filename + (Index - 8) + filename_length + 1)));
		}
		check_sum = fat_virtual_disk_checksum(SFN);
		LFN_0[0x0d] = check_sum;
		LFN_1[0x0d] = check_sum;
		if (LFN_1_used == 1)
		{
			USB_OS_MEMCPY(name_buff, LFN_1, 0x20);
			name_buff += 0x20;
		}
		USB_OS_MEMCPY(name_buff, LFN_0, 0x20);
		name_buff += 0x20;
		USB_OS_MEMCPY(name_buff, SFN, 0x20);
	}
	*(name_buff + 0x0b) = 0x20;//只读属性，存档文件
	//建立时间
	*(name_buff + 0x0D) = 0x00;
	*(name_buff + 0x0e) = (sec/2 & 0x1f) | ((min << 5) & 0xe0);
	*(name_buff + 0x0f) = ((hour << 3) & 0xf8) | ((min >> 5) & 0x03);
	//建立日期
	*(name_buff + 0x10) = (0x1f & date) | ((mon << 5) & 0xe0);
	*(name_buff + 0x11) = ((year << 3) & 0xf8) | ((mon >> 5) & 0x03);
	
	//最后访问日期
	*(name_buff + 0x12) = (0x1f & date) | ((mon << 5) & 0xe0);
	*(name_buff + 0x13) = ((year << 3) & 0xf8) | ((mon >> 5) & 0x03);

	/*文件所属簇以bpb.BytesPerSec/4对齐*/
	FileClusNum = (USBD_VIRTUAL_DEST_FILE_SIZE + bpb.SecPerClus*bpb.BytesPerSec*(bpb.BytesPerSec/4 - 1))/(bpb.SecPerClus*bpb.BytesPerSec*bpb.BytesPerSec/4)*bpb.BytesPerSec/4;
//	__log("%s %d %s FileClusNum:%d\n", __FILE__, __LINE__, __func__, FileClusNum);
	FileStartClus[FileIndex] = FileClusNum*FileIndex + bpb.BytesPerSec/4;//文件存放从第128个簇开始。
//	__log("%s %d %s FileStartClus:%d\n", __FILE__, __LINE__, __func__, FileStartClus[FileIndex]);
	/*起始簇高16位*/
	*(name_buff + 0x14) = (char)((__u32)((FileStartClus[FileIndex]) & 0x00ff0000UL) >> 16);
	*(name_buff + 0x15) = (char)((__u32)((FileStartClus[FileIndex]) & 0xff000000UL) >> 24);
	//最后修改时间
	*(name_buff + 0x16) = (sec/2 & 0x1f) | ((min << 5) & 0xe0);
	*(name_buff + 0x17) = ((hour << 3) & 0xf8) | ((min >> 5) & 0x03);
	//最后修改时间
	*(name_buff + 0x18) = (0x1f & date) | ((mon << 5) & 0xe0);
	*(name_buff + 0x19) = ((year << 3) & 0xf8) | ((mon >> 5) & 0x03);
	/*起始簇低16位*/
	*(name_buff + 0x1a) = (char)((FileStartClus[FileIndex]) & 0xff);
	*(name_buff + 0x1b) = (char)((__u32)((FileStartClus[FileIndex])& 0x0000ff00UL) >> 8);
	/*文件大小*/
	*(name_buff + 0x1c) = (char)(USBD_VIRTUAL_DEST_FILE_SIZE & 0xff);
	*(name_buff + 0x1d) = (char)((__u32)(USBD_VIRTUAL_DEST_FILE_SIZE & 0x0000ff00UL) >> 8);
	*(name_buff + 0x1e) = (char)((__u32)(USBD_VIRTUAL_DEST_FILE_SIZE & 0x00ff0000UL) >> 16);
	*(name_buff + 0x1f) = (char)((__u32)(USBD_VIRTUAL_DEST_FILE_SIZE & 0xff000000UL) >> 24);

	return name_buff - buff + 0x20;
}

static int fat_virtual_disk_data_block(void *buffer, __u32 offset, __u32 count)
{
	__u32 read_count = 0;
	__u32 read_offset = offset;
#if defined(USBD_VIRTUAL_DISK_KAIJI_MUSIC_SECTOR_NUM) || defined(USBD_VIRTUAL_DISK_KAIJI_MUSIC_PATH)
	static unsigned char kaiji_play = 0;
#endif
	unsigned char *read_buff = (unsigned char *)buffer;
retry:
//	__log("%s %d %s read_offset:%d count:%d\n", __FILE__, __LINE__, __func__, read_offset, count - read_count);
	if (read_offset < ((bpb.RootClus - 2) + 1) * bpb.SecPerClus) {
		__u32 temp = 0;
		
		if (read_offset + (count - read_count) < ((bpb.RootClus - 2) + 1) * bpb.SecPerClus)
		{
			temp = count - read_count;
		}
		else
		{
			temp = ((bpb.RootClus - 2) + 1 ) * bpb.SecPerClus - read_offset;
		}
		read_count += temp;
		read_offset += temp;
		USB_OS_MEMCPY(read_buff, rootdir_data_zone, temp*bpb.BytesPerSec);
		read_buff += temp*bpb.BytesPerSec;
		if (read_count < count)
		{
			goto retry;
		}	
		return read_count;
	}
	/*读取数据块内容*/
#if defined(USBD_VIRTUAL_DISK_KAIJI_MUSIC_SECTOR_NUM) || defined(USBD_VIRTUAL_DISK_KAIJI_MUSIC_PATH)
	/*指定的开机音频文件*/
	else if (read_offset < ((bpb.RootClus - 2) + 1 )* bpb.SecPerClus + USBD_VIRTUAL_DISK_KAIJI_MUSIC_SECTOR_NUM && kaiji_play == 0) //指定文件存放在第三个簇当中
	{
		__u32 temp = 0;
		static ES_FILE *kaiji_fp = NULL;

		if (read_offset + (count - read_count) < ((bpb.RootClus - 2) + 1 ) * bpb.SecPerClus + USBD_VIRTUAL_DISK_KAIJI_MUSIC_SECTOR_NUM)
		{
			temp = count - read_count;
		}
		else
		{
			temp = ((bpb.RootClus - 2) + 1 ) * bpb.SecPerClus + USBD_VIRTUAL_DISK_KAIJI_MUSIC_SECTOR_NUM - read_offset;
		}
		if (kaiji_fp == NULL)
		{
			kaiji_fp = eLIBs_fopen(USBD_VIRTUAL_DISK_KAIJI_MUSIC_PATH, "rb+");
		}
		eLIBs_fseek(kaiji_fp, (read_offset - ((bpb.RootClus - 2) + 1 ) * bpb.SecPerClus)*512, SEEK_SET);
		eLIBs_fread(read_buff, 512, temp, kaiji_fp);
		if (read_offset == ((bpb.RootClus - 2) + 1) * bpb.SecPerClus)
		{
			USB_OS_MEMCPY(read_buff, &WavFileHdr, sizeof(WavFileHdr));
		}
		read_count += temp;
		read_offset += temp;
		read_buff += 512*temp;
		if (read_offset >= ((bpb.RootClus - 2) + 1 ) * bpb.SecPerClus + USBD_VIRTUAL_DISK_KAIJI_MUSIC_SECTOR_NUM)
		{
			eLIBs_fclose(kaiji_fp);
			kaiji_fp = NULL;
			kaiji_play = 1;
		}
		if (read_count < count)
		{
			goto retry;
		}	
		return read_count;
	} 
#endif	
	else 
	{
		extern __wave_header_t0 WavFileHdr;
		__u32 Index = 0;
		__u32 timer = 0;
		
		//识别文件标号
		for (Index = 0; Index < USBD_VIRTUAL_DISK_DEST_FILE_NUM; Index++)
		{
			if ((read_offset >= (FileStartClus[Index] - 2) * bpb.SecPerClus) && 
				read_offset <= ((FileStartClus[Index] - 2) + FileClusNum) * bpb.SecPerClus)
			{
//				eLIBs_printf("%s %d %s File_Index:%d\n", __FILE__, __LINE__, __func__, Index);
				break;
			}

		}
read_retry:
		timer++;
		data_len = virtual_disk_media_get_data(read_buff, bpb.BytesPerSec*(count - read_count));
		if (data_len == 0)
		{
			if (timer < 5)
			{
				esKRNL_TimeDly(10);
				goto read_retry;
			}
			else
			{
				data_len = bpb.BytesPerSec*(count - read_count);
			}
		}
		
		for (Index = 0; Index < USBD_VIRTUAL_DISK_DEST_FILE_NUM; Index++)
		{
			if (read_offset == (FileStartClus[Index] - 2) * bpb.SecPerClus)
			{
				USB_OS_MEMCPY(read_buff, &WavFileHdr, sizeof(WavFileHdr));
				break;
			}
		}
		read_count += data_len/bpb.BytesPerSec;
		read_offset += data_len/bpb.BytesPerSec;
		read_buff += bpb.BytesPerSec*data_len/bpb.BytesPerSec;
		if (read_count < count)
		{
			esKRNL_TimeDly(10);
			goto retry;
		}
		return read_count;
	}	
}

static int fat_virtual_disk_dbr_fsinfo_zone_destory(void)
{
	USB_OS_FREE(dbr_data_zone);
	dbr_data_zone = NULL;
	return 0;
}

static int fat_virtual_disk_dbr_fsinfo_zone_init(void)
{
	__u32 i = 0;
	void *buffer = NULL;

	dbr_data_zone = (unsigned char *)USB_OS_MALLOC(VIRTUAL_DISK_FAT_DBR_BACKUP_SECTOR*512);
	USB_OS_MEMSET(dbr_data_zone, 0x00, VIRTUAL_DISK_FAT_DBR_BACKUP_SECTOR*512);
	USB_OS_MEMSET(&bpb, 0x00, (__u32)sizeof(bpb));
	bpb.BytesPerSec = 0x0200;		/* _512_,1024,2048,4096 		  */
	bpb.SecPerClus	= secperclust;	 /* sec in allocation unit		   */
	bpb.RsvdSecCnt	= VIRTUAL_DISK_FAT_RSVD_SECTOR_COUNT;		/* 32 for FAT32 				  */
	
	bpb.NumFATs 	= VIRTUAL_DISK_FAT_FATTABLE_NUM;		 /* 2							   */
	bpb.RootEntCnt	= 0;   /* number of root dir entries	 */
	bpb.TotSec16	= 0;	 /* RSVD+FAT+ROOT+DATA (<64k)	   */
	bpb.FATSz16 	= 0;	  /* number of FAT sectors			*/
	bpb.TotSec32	= totsec32; 	/* RSVD+FAT+ROOT+FATA (>=64k)	  */
	bpb.Signature	= 0xaa55;		/* 0xAA55 Signature 			  */
	
	/* setup BPB specifics for FAT32 */
	bpb.FATSz32 	= fatsz32;		/* number of FAT sectors		  */
	bpb.ExtFlags	= 0x0000;		/* mirroring info				  */
	bpb.RootClus	= 0x00000002UL; /* root dir clus for FAT32		  */
	bpb.FSInfo		= VIRTUAL_DISK_FAT_FSINFO_SECTOR;		/* position of FSInfo structure   */

	buffer = (void *)dbr_data_zone;
    /* jmpBoot = 0xe9 0x0000 */
    *((char *)buffer + 0)  = (char)0xEB;
    *((char *)buffer + 1)   = (char)0x58;
    *((char *)buffer + 2)   = (char)0x90;
    /* OEMName = '        ' */
    *((char *)buffer + 3) = (char)0x4D;
    *((char *)buffer + 4) = (char)0x53;
    *((char *)buffer + 5) = (char)0x44;
    *((char *)buffer + 6) = (char)0x4F;
    *((char *)buffer + 7) = (char)0x53;
    *((char *)buffer + 8) = (char)0x35;
    *((char *)buffer + 9) = (char)0x2E;
    *((char *)buffer + 10) = (char)0x30;
	
    /* BytesPerSec */
    *((char *)buffer + 11) = (char)(bpb.BytesPerSec & 0xff);
    *((char *)buffer + 12) = (char)((unsigned int)(bpb.BytesPerSec & 0xff00) >> 8);
    /* SecPerClus */
    *((char *)buffer + 13) = (char)bpb.SecPerClus;
    /* RsvdSecCnt */
    *((char *)buffer + 14) = (char)(bpb.RsvdSecCnt & 0xff);
    *((char *)buffer + 15) = (char)((unsigned int)(bpb.RsvdSecCnt & 0xff00) >> 8);
    /* NumFATs */
    *((char *)buffer + 16) = (char)bpb.NumFATs;
    /* RootEntCnt */
    *((char *)buffer + 17) = (char)(bpb.RootEntCnt & 0xff);
    *((char *)buffer + 18) = (char)((unsigned int)(bpb.RootEntCnt & 0xff00) >> 8);
    /* TotSec16 */
    *((char *)buffer + 19) = (char)(bpb.TotSec16 & 0xff);
    *((char *)buffer + 20) = (char)((unsigned int)(bpb.TotSec16 & 0xff00) >> 8);
    /* Media */
    *((char *)buffer + 21) = (char)0xf8;
    /* FATSz16 */
    *((char *)buffer + 22) = (char)(bpb.FATSz16 & 0xff);
    *((char *)buffer + 23) = (char)((unsigned int)(bpb.FATSz16 & 0xff00) >> 8);
    /* SecPerTrk */
    *((char *)buffer + 24) = (char)(0 & 0xff);
    *((char *)buffer + 25) = (char)((unsigned int)(0 & 0xff00) >> 8);
    /* NumHeads */
    *((char *)buffer + 26) = (char)(0 & 0xff);
    *((char *)buffer + 27) = (char)((unsigned int)(0 & 0xff00) >> 8);
    /* HiddSec */
    *((char *)buffer + 28) = (char)(0 & 0xff);
    *((char *)buffer + 29) = (char)((__u32)(0 & 0x0000ff00UL) >> 8);
    *((char *)buffer + 30) = (char)((__u32)(0 & 0x00ff0000UL) >> 16);
    *((char *)buffer + 31) = (char)((__u32)(0 & 0xff000000UL) >> 24);
    /* TotSec32 */
    *((char *)buffer + 32) = (char)(bpb.TotSec32 & 0xff);
    *((char *)buffer + 33) = (char)((__u32)(bpb.TotSec32 & 0x0000ff00UL) >> 8);
    *((char *)buffer + 34) = (char)((__u32)(bpb.TotSec32 & 0x00ff0000UL) >> 16);
    *((char *)buffer + 35) = (char)((__u32)(bpb.TotSec32 & 0xff000000UL) >> 24);
    
    /* FATSz32 */
    *((char *)buffer + 36) = (char)(bpb.FATSz32 & 0xff);
    *((char *)buffer + 37) = (char)((__u32)(bpb.FATSz32 & 0x0000ff00UL) >> 8);
    *((char *)buffer + 38) = (char)((__u32)(bpb.FATSz32 & 0x00ff0000UL) >> 16);
    *((char *)buffer + 39) = (char)((__u32)(bpb.FATSz32 & 0xff000000UL) >> 24);
    /* EXTFlags */
    *((char *)buffer + 40) = (char)(bpb.ExtFlags & 0xff);
    *((char *)buffer + 41) = (char)((unsigned int)(bpb.ExtFlags & 0xff00) >> 8);
    /* FSVer = 0:0 */
    *((char *)buffer + 42) = 0x00;
    *((char *)buffer + 43) = 0x00;
    /* RootClus */
    *((char *)buffer + 44) = (char)(bpb.RootClus & 0xff);
    *((char *)buffer + 45) = (char)((__u32)(bpb.RootClus & 0x0000ff00UL) >> 8);
    *((char *)buffer + 46) = (char)((__u32)(bpb.RootClus & 0x00ff0000UL) >> 16);
    *((char *)buffer + 47) = (char)((__u32)(bpb.RootClus & 0xff000000UL) >> 24);
    /* FSInfo */
    *((char *)buffer + 48) = (char)(bpb.FSInfo & 0xff);
    *((char *)buffer + 49) = (char)((unsigned int)(bpb.FSInfo & 0xff00) >> 8);
    /* BkBootSec = 0x0006; */
    *((char *)buffer + 50) = VIRTUAL_DISK_FAT_DBR_BACKUP_SECTOR;
    *((char *)buffer + 51) = 0x00;
    /* Reserved */
    for (i = 52; i < 64; i++) 
    {
        *((char *)buffer + i) = (char)0x00;
    }
    /* DrvNum = 0x00 (floppy) */
    *((char *)buffer + 64) = (char)0x00;
    /* Reserved1 = 0x00 (floppy) */
    *((char *)buffer + 65) = (char)0x00;
    /* BootSig = 0x00 (next three fields are not 'present') */
    *((char *)buffer + 66) = (char)0x29;
    /* VolID = 0x00000000 (serial number, e.g. date/time) */
    for (i = 67; i < 71; i++) 
    {
        *((char *)buffer + i) = (char)0x00;
    }
    /* VolLab = ' ' */
    for (i = 71; i < 82; i++) 
    {
        *((char *)buffer + i) = (char)0x20;
    }

	USB_OS_MEMCPY((char *)buffer + 71, USBD_VIRTUAL_LABLE_NAME, 11);
    /* FilSysType = 'FAT12' */
    USB_OS_MEMCPY((char *)buffer + 82, "FAT32   ", 8);
//	eLIBs_printf("fs type is %s\nstart format...", "FAT32");
    /* Signature = 0xAA55 */
    *((char *)buffer + 510) = (char)0x55;
    *((char *)buffer + 511) = (char)0xaa;

	/*fsinfo*/
	buffer = (char *)buffer + 512;
    /* Setup BPB */
	*((char *)buffer + 0) = (char)0x52;
	*((char *)buffer + 1) = (char)0x52;
	*((char *)buffer + 2) = (char)0x61;
	*((char *)buffer + 3) = (char)0x41;
	/* StructSig = 0x61417272 */
	*((char *)buffer + 484) = (char)0x72;
	*((char *)buffer + 485) = (char)0x72;
	*((char *)buffer + 486) = (char)0x41;
	*((char *)buffer + 487) = (char)0x61;
	/* Invalidate last known free cluster count */
	*((char *)buffer + 488) = (char)0xff;
	*((char *)buffer + 489) = (char)0xff;
	*((char *)buffer + 490) = (char)0xff;
	*((char *)buffer + 491) = (char)0xff;
	/* Give hint for free cluster search */
	*((char *)buffer + 492) = (char)0x02;
	*((char *)buffer + 493) = (char)0x00;
	*((char *)buffer + 494) = (char)0x00;
	*((char *)buffer + 495) = (char)0x00;
	/* TrailSig = 0xaa550000 */
	*((char *)buffer + 508) = (char)0x00;
	*((char *)buffer + 509) = (char)0x00;
	*((char *)buffer + 510) = (char)0x55;
	*((char *)buffer + 511) = (char)0xaa;
	buffer = (char *)buffer + 512;
	*((char *)buffer + 508) = (char)0x00;
	*((char *)buffer + 509) = (char)0x00;
	*((char *)buffer + 510) = (char)0x55;
	*((char *)buffer + 511) = (char)0xaa;
	return 0;
}
static int fat_virtual_disk_rootdir_zone_destory(void)
{
	USB_OS_FREE(rootdir_data_zone);
	rootdir_data_zone = NULL;
	return 0;
}

static int fat_virtual_disk_rootdir_zone_init(void)
{
	__u32 i = 0, Index = 0;
	unsigned char *read_buff = NULL;
	int	date = 12, mon = 1, year = 2020 - 1980;
	int	sec = 59, min = 2, hour = 23;

	rootdir_data_zone = (unsigned char *)USB_OS_MALLOC(bpb.SecPerClus*bpb.BytesPerSec);
	USB_OS_MEMSET(rootdir_data_zone, 0x00, (bpb.SecPerClus*bpb.BytesPerSec));

	read_buff = rootdir_data_zone;
	USB_OS_MEMCPY((char *)read_buff, USBD_VIRTUAL_LABLE_NAME, 11);
	for (i = USB_OS_STRLEN(USBD_VIRTUAL_LABLE_NAME); i < 11; i++) 
	{
		*((char *)read_buff + i) = (char)0x20;
	}
	*((char *)read_buff + 11) = 0x08;		
	//最后修改时间
	*((char *)read_buff + 0x16) = (sec/2 & 0x1f) | ((min << 5) & 0xe0);
	*((char *)read_buff + 0x17) = ((hour << 3) & 0xf8) | ((min >> 5) & 0x03);	
	//最后修改时间
	*((char *)read_buff + 0x18) = (0x1f & date) | ((mon << 5) & 0xe0);
	*((char *)read_buff + 0x19) = ((year << 3) & 0xf8) | ((mon >> 5) & 0x03);
	
	read_buff = (unsigned char *)read_buff + 0x20;

	for (Index = 0; Index < USBD_VIRTUAL_DISK_DEST_FILE_NUM; Index++)
	{
		unsigned char file_name[128] = {0};
		eLIBs_sprintf((char *)file_name, "%s%d.%s", USBD_VIRTUAL_DISK_DEST_FILE_NAME_PREFIX, Index, USBD_VIRTUAL_DISK_DEST_FILE_NAME_SUFFIX);
		read_buff += fat_virtual_disk_create_file((char *)read_buff, file_name, Index);
	}
	return 0;
}

static int fat_virtual_disk_fattab_zone_destory(void)
{
	USB_OS_FREE(fattab_data_zone);
	fattab_data_zone = NULL;	
	return 0;
}
static int fat_virtual_disk_fattab_zone_init(void)
{
	unsigned char *read_buff = NULL;
	__u32 fattab_len = 0, Clus_Index = 0, file_clus_num = 0, Index = 0;

	file_clus_num = (USBD_VIRTUAL_DEST_FILE_SIZE + bpb.SecPerClus*bpb.BytesPerSec*(bpb.BytesPerSec/4 - 1))/(bpb.SecPerClus*bpb.BytesPerSec*bpb.BytesPerSec/4)*bpb.BytesPerSec/4;
//	eLIBs_printf("%s %d %s: file_clus_num:%d\n", __FILE__, __LINE__, __func__, file_clus_num);
//	eLIBs_printf("%s %d %s: file_num:%d\n", __FILE__, __LINE__, __func__, USBD_VIRTUAL_DISK_DEST_FILE_NUM);
	fattab_data_block_num = (USBD_VIRTUAL_DISK_DEST_FILE_NUM*file_clus_num + bpb.BytesPerSec/4)/(bpb.BytesPerSec/4);
	fattab_len = fattab_data_block_num*bpb.BytesPerSec;
//	eLIBs_printf("%s %d %s: fattab_len:%d\n", __FILE__, __LINE__, __func__, fattab_len);
	fattab_data_zone = (unsigned char *)USB_OS_MALLOC(fattab_len);
	USB_OS_MEMSET(fattab_data_zone, 0x00, fattab_len);

	read_buff = fattab_data_zone;
	*(read_buff + 0) = (char)0xf8;
	*(read_buff + 1) = (char)0xff;
	*(read_buff + 2) = (char)0xff;		
	*(read_buff + 3) = (char)0xff;
	
	*(read_buff + 4) = (char)0xff;
	*(read_buff + 5) = (char)0xff;
	*(read_buff + 6) = (char)0xff;
	*(read_buff + 7) = (char)0xff;
	
	*(read_buff + 8) = (char)0xff;
	*(read_buff + 9) = (char)0xff;
	*(read_buff + 10) = (char)0xff;
	*(read_buff + 11) = (char)0x0f;
	
	read_buff = fattab_data_zone + bpb.BytesPerSec;
	for (Index = 0; Index < USBD_VIRTUAL_DISK_DEST_FILE_NUM; Index++)
	{
		for (Clus_Index = 0; (Clus_Index + 1)*bpb.SecPerClus*bpb.BytesPerSec < USBD_VIRTUAL_DEST_FILE_SIZE; Clus_Index++)
		{
			*((char *)read_buff + Clus_Index*4 + 0) = (char)((FileStartClus[Index] + Clus_Index + 1) & 0xff);
			*((char *)read_buff + Clus_Index*4 + 1) = (char)(((FileStartClus[Index] + Clus_Index + 1) & 0x0000ff00UL) >> 8);
			*((char *)read_buff + Clus_Index*4 + 2) = (char)(((FileStartClus[Index] + Clus_Index + 1) & 0x00ff0000UL) >> 16);
			*((char *)read_buff + Clus_Index*4 + 3) = (char)(((FileStartClus[Index] + Clus_Index + 1) & 0xff000000UL) >> 24);
		}
		*((char *)read_buff + Clus_Index*4 + 0) = (char)0xff;
		*((char *)read_buff + Clus_Index*4 + 1) = (char)0xff;
		*((char *)read_buff + Clus_Index*4 + 2) = (char)0xff;
		*((char *)read_buff + Clus_Index*4 + 3) = (char)0x0f;	
		read_buff += (file_clus_num/(bpb.BytesPerSec/4))*bpb.BytesPerSec;
	}
	return 0;
}

int fat_virtual_disk_init(void)
{
	struct 
    {
        __u32 hiddennum;
        __u32 headnum;
        __u32 secnum;
        __u32 partseccnt;
    } devinfo;
    __u32 rootentcnt;
    __u32 fatsz;
    __u32 rootdirsectors;
    __u32 tmpval1;
    __u32 tmpval2;
    __u32 resvdseccnt;
    int i;
        
    /* Get info from device */
    devinfo.hiddennum = 0;
    devinfo.headnum   = 0;
    devinfo.secnum    = 0;
    devinfo.partseccnt = USBD_VIRTUAL_DISK_SECTOR_NUM;
    DMSG_PANIC("fat_virtual_disk_init22\n");
    /* Set correct RootEntCnt & ResvdSecCnt */ 

    /* FAT32 */
    rootentcnt = 0;
    resvdseccnt = 0x20;

    /* Determinate SecPerClust */
    i = 0;
    while (_FS_auto_secperclust[i].SecNum < devinfo.partseccnt) 
    {
        i++;
    }
    secperclust = (unsigned char) _FS_auto_secperclust[i].Num;
    /* 
        FAT16/FAT32 FAT size calculation 
        The formula used is following the Microsoft specification
        version 1.03 very closely. Therefore the calculated FAT
        size can be up to 8 sectors bigger than required for the 
        media. This is a waste of up to 8 sectors, but not a problem
        regarding correctness of the media's data.
    */
    rootdirsectors = ((rootentcnt * 32 ) + 511) / 512;
    tmpval1 = devinfo.partseccnt - (resvdseccnt + rootdirsectors);
    tmpval2 = (256 * secperclust) + 2;
    tmpval2 = tmpval2 / 2;
    fatsz = (tmpval1 + (tmpval2 - 1)) / tmpval2;
    fatsz32 = fatsz;

    /* Number of total sectors (512 byte units) of the media
         This is independent of FAT type (FAT12/FAT16/FAT32) */
    if (devinfo.partseccnt < 0x10000UL) 
    {
        totsec32 = 0;
    }
    else 
    {
        totsec32 = devinfo.partseccnt;
    }
	filesystem_meta_block_end = VIRTUAL_DISK_FAT_RSVD_SECTOR_COUNT + VIRTUAL_DISK_FAT_FATTABLE_NUM*fatsz32;
	
//	eLIBs_printf("%s %d %s: secperclust:%d\n", __FILE__, __LINE__, __func__, secperclust);
//	eLIBs_printf("%s %d %s: fatsz32:%d\n", __FILE__, __LINE__, __func__, fatsz32);
//	eLIBs_printf("%s %d %s: filesystem_meta_block_end:%d\n", __FILE__, __LINE__, __func__, filesystem_meta_block_end);
	fat_virtual_disk_dbr_fsinfo_zone_init();
	fat_virtual_disk_rootdir_zone_init();
	fat_virtual_disk_fattab_zone_init();
	virtual_disk_media_init();
//    DMSG_PANIC("fat_virtual_disk_init  end\n");
	return 0;
}
int fat_virtual_disk_deinit(void)
{
	virtual_disk_media_destory();
	fat_virtual_disk_fattab_zone_destory();
	fat_virtual_disk_rootdir_zone_destory();
	fat_virtual_disk_dbr_fsinfo_zone_destory();
	return 0;
}

int fat_virtual_disk_read(void *buff, __u32 offset, __u32 count)
{
	__u32 read_count = 0;
	__u32 current_offset = offset;
	unsigned char *read_buff = (unsigned char *)buff;
//	__log("%s %d %s current_offset:%d count:%d\n", __FILE__, __LINE__, __func__, current_offset, count - read_count);
    USB_OS_MEMSET(buff, 0x00, count*bpb.BytesPerSec);
retry:
//	__log("%s %d %s current_offset:%d count:%d\n", __FILE__, __LINE__, __func__, current_offset, count - read_count);
	if (current_offset < filesystem_meta_block_end)
	{
		if (current_offset < VIRTUAL_DISK_FAT_DBR_BACKUP_SECTOR*2)//dbr data
		{
			__u32 temp = 0;

			if (current_offset < VIRTUAL_DISK_FAT_DBR_BACKUP_SECTOR)
			{
				if (current_offset + (count - read_count) < VIRTUAL_DISK_FAT_DBR_BACKUP_SECTOR)
				{
					temp = count - read_count;
				}
				else
				{
					temp = VIRTUAL_DISK_FAT_DBR_BACKUP_SECTOR - current_offset;
				}
			} else {
				if (current_offset + (count - read_count) < VIRTUAL_DISK_FAT_DBR_BACKUP_SECTOR*2)
				{
					temp = count - read_count;
				}
				else
				{
					temp = VIRTUAL_DISK_FAT_DBR_BACKUP_SECTOR*2 - current_offset;
				}

			}
			USB_OS_MEMCPY(read_buff, dbr_data_zone, temp*bpb.BytesPerSec);
			read_count += temp;
			current_offset += temp;
			read_buff += temp*bpb.BytesPerSec;
			if (read_count < count)
			{
				goto retry;
			}
			return read_count;
		} 
		else if (current_offset < VIRTUAL_DISK_FAT_RSVD_SECTOR_COUNT) { // other rsvd data
			__u32 temp = 0;
			
			if (current_offset + (count - read_count) < VIRTUAL_DISK_FAT_RSVD_SECTOR_COUNT)
			{
				temp = count - read_count;
			}
			else
			{
				temp = VIRTUAL_DISK_FAT_RSVD_SECTOR_COUNT - current_offset;
			}	
			read_count += temp;
			current_offset += temp;
			read_buff += temp*bpb.BytesPerSec;
			if (read_count < count)
			{
				goto retry;
			}	
			return read_count;
		} else { //fat table
			__u32 temp = 0;
			if (current_offset < VIRTUAL_DISK_FAT_RSVD_SECTOR_COUNT + fattab_data_block_num)//fat1有文件信息的表
			{
				if (current_offset + count - read_count < fattab_data_block_num + VIRTUAL_DISK_FAT_RSVD_SECTOR_COUNT)
				{
					temp = count - read_count;
				}
				else
				{
					temp = fattab_data_block_num + VIRTUAL_DISK_FAT_RSVD_SECTOR_COUNT - current_offset;
				}
				USB_OS_MEMCPY(read_buff, fattab_data_zone + bpb.BytesPerSec*(current_offset - VIRTUAL_DISK_FAT_RSVD_SECTOR_COUNT), temp*bpb.BytesPerSec);
				read_count += temp;
				current_offset += temp;				
				read_buff += temp*bpb.BytesPerSec;
			}
			else if (current_offset < VIRTUAL_DISK_FAT_RSVD_SECTOR_COUNT + bpb.FATSz32)//fat1中无效数据部分,只加偏移，不做数据拷贝
			{
				if (current_offset + count - read_count < bpb.FATSz32 + VIRTUAL_DISK_FAT_RSVD_SECTOR_COUNT)
				{
					temp = count - read_count;
				}
				else
				{
					temp = bpb.FATSz32 + VIRTUAL_DISK_FAT_RSVD_SECTOR_COUNT - current_offset;
				}
				read_count += temp;
				current_offset += temp;
				read_buff += temp*bpb.BytesPerSec;
			}
			else if (current_offset < VIRTUAL_DISK_FAT_RSVD_SECTOR_COUNT + fattab_data_block_num + bpb.FATSz32)//fat2 有效数据部分
			{
				if (current_offset + (count - read_count) < fattab_data_block_num + VIRTUAL_DISK_FAT_RSVD_SECTOR_COUNT + bpb.FATSz32)
				{
					temp = count - read_count;
				}
				else
				{
					temp = fattab_data_block_num + VIRTUAL_DISK_FAT_RSVD_SECTOR_COUNT + bpb.FATSz32 - current_offset;
				}
				USB_OS_MEMCPY(read_buff, fattab_data_zone + bpb.BytesPerSec*(current_offset - VIRTUAL_DISK_FAT_RSVD_SECTOR_COUNT - bpb.FATSz32), temp*bpb.BytesPerSec);
				read_count += temp;
				current_offset += temp;
				read_buff += temp*bpb.BytesPerSec;
			}
			else if (current_offset < VIRTUAL_DISK_FAT_RSVD_SECTOR_COUNT + bpb.NumFATs*bpb.FATSz32)//fat2中无效数据部分,只加偏移，不做数据拷贝
			{
				if (current_offset + count - read_count < bpb.FATSz32 + VIRTUAL_DISK_FAT_RSVD_SECTOR_COUNT)
				{
					temp = count - read_count;
				}
				else
				{
					temp = bpb.NumFATs*bpb.FATSz32 + VIRTUAL_DISK_FAT_RSVD_SECTOR_COUNT - current_offset;
				}
				read_count += temp;
				current_offset += temp;
				read_buff += temp*bpb.BytesPerSec;
			}
			if (read_count < count)
			{
				goto retry;
			}	
			return read_count;
		}
	} else {
		__u32 temp = 0;
		temp = fat_virtual_disk_data_block(read_buff, current_offset - filesystem_meta_block_end, count - read_count);
		return temp+read_count;
	}
}
#ifdef MEDIA_USE_APPLAYER_SEND_DATA
extern virtual_disk_dev_buf_manager_t virtual_disk_CircleBuf;
dev_virtual_disk_t virtual_disk;

static __hdle virtual_disk_dev_open(void *open_arg, __u32 Mode)
{
    dev_virtual_disk_t *pDev = (dev_virtual_disk_t *)open_arg;

    if (pDev->used)
    {
        return 0;
    }
    pDev->used = 1;

    return (__hdle)pDev;
}

static int virtual_disk_dev_close(__hdle hDev)
{
    dev_virtual_disk_t *pDev = (dev_virtual_disk_t *)hDev;

    if (!pDev->used)
    {
        return EPDK_FAIL;
    }
  	pDev->used = 0;
    return EPDK_OK;
}
static __u32 virtual_disk_dev_read(void *pBuffer, __u32 blk, __u32 n, __hdle hDev)
{
	return virtual_disk_CircleBufRead(&virtual_disk_CircleBuf, (__u8 *)pBuffer, blk*n*sizeof(char));
}
static __u32 virtual_disk_dev_write(const void *pBuffer, __u32 blk, __u32 n, __hdle hDev)
{
	return virtual_disk_CircleBufWrite(&virtual_disk_CircleBuf, (__u8 *)pBuffer, blk*n*sizeof(char));
}

static __s32 virtual_disk_dev_ioctrl(__hdle hDev, __u32 Cmd, __s32 Aux, void *pBuffer)
{
	
	__log("%s %d %s\n", __FILE__, __LINE__, __func__);
    switch (Cmd)
    {
        case DEV_CMD_GET_STATUS:
			__log("%s %d %s\n", __FILE__, __LINE__, __func__);
            return EPDK_FAIL;

        default:
            break;
    }
    return EPDK_FAIL;
}


__dev_devop_t  virtual_disk_dev_op =
{
    virtual_disk_dev_open,
    virtual_disk_dev_close,
    virtual_disk_dev_read,
    virtual_disk_dev_write,
    virtual_disk_dev_ioctrl
};
#endif
#endif
