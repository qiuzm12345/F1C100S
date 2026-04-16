/*
****************************************************************************************************
*                                               MELIS
*                               the Easy Portable/Player Develop Kits
*                                           SDMMC Module
*
*                           (c) Copyright 2011-2014, All winners Co,Ld.
*                                       All Rights Reserved
*
* File    : card.h
* By      : james.deng
* Version : 1.0.0
* Date    : 2011-11-25
* Descript: the head of card.
* Update  : <date>          <author>            <version>           <notes>
*           2011-11-25      james.deng          1.0.0               build the file.
****************************************************************************************************
*/
#include "epdk.h"

#ifndef __CARD_H__
#define __CARD_H__

struct mmc_cid
{
    __u32 manfid;
    char  prod_name[8];
	unsigned char		prv;
    __u32 serial;
    __u16 oemid;
    __u16 year;
    __u8  hwrev;
    __u8  fwrev;
    __u8  month;
};

struct mmc_csd
{
    __u8  structure;
    __u8  mmca_vsn;
    __u16 cmdclass;
    __u16 tacc_clks;
    __u32 tacc_ns;
    __u32 r2w_factor;
    __u32 max_dtr;
    __u32 erase_size;                   // In sectors
    __u32 read_blkbits;
    __u32 write_blkbits;
    __u32 capacity;
    __u32 read_partial: 1,
          read_misalign: 1,
          write_partial: 1,
          write_misalign: 1;
};

struct mmc_ext_csd
{
    __u8  rev;
    __u8  erase_group_def;
    __u8  sec_feature_support;
    __u32 sa_timeout;                   // Units: 100ns
    __u32 hs_max_dtr;
    __u32 sectors;
    __u32 card_type;
    __u32 hc_erase_size;                // In sectors
    __u32 hc_erase_timeout;             // In milliseconds
    __u32 sec_trim_mult;                // Secure trim multiplier
    __u32 sec_erase_mult;               // Secure erase multiplier
    __u32 trim_timeout;                 // In milliseconds
};

struct sd_scr
{
    __u8  sda_vsn;
    __u8  bus_widths;
#define SD_SCR_BUS_WIDTH_1              (1 << 0)
#define SD_SCR_BUS_WIDTH_4              (1 << 2)
};

struct sd_ssr
{
    __u32 au;                           // In sectors
    __u32 erase_timeout;                // In milliseconds
    __u32 erase_offset;                 // In milliseconds
    __u32 speed_class;                  // Speed Class
};

struct sd_switch_caps
{
    __u32 hs_max_dtr;
};

struct sdio_cccr
{
    __u32 sdio_vsn;
    __u32 sd_vsn;
    __u32 multi_block: 1,
          low_speed: 1,
          wide_bus: 1,
          high_power: 1,
          high_speed: 1,
          disable_cd: 1;
};

struct sdio_cis
{
    __u16 vendor;
    __u16 device;
    __u16 blksize;
    __u32 max_dtr;
};

struct sdio_func;
struct sdio_func_tuple;

#define SDIO_MAX_FUNCS                  7
#define SDIO_WIFI 1
// MMC device
struct mmc_card
{
    __u32 card_no;
    __u32 rca;                                              // relative card address of device
    __u32 type;                                             // card type
#define MMC_TYPE_MMC                    0                   // MMC card
#define MMC_TYPE_SD                     1                   // SD card
#define MMC_TYPE_SDIO                   2                   // SDIO card
#define MMC_TYPE_SD_COMBO               3                   // SD combo (IO+mem) card

    __u32 spd_mode;
#define SD_SWITCH_ACCESS_DEF_SDR12      0
#define SD_SWITCH_ACCESS_HS_SDR25       1
#define SD_SWITCH_ACCESS_SDR50          2
#define SD_SWITCH_ACCESS_SDR104         3
#define SD_SWITCH_ACCESS_DDR50          4

    __u32 state;                                            // (our) card state
#define MMC_STATE_PRESENT               (1 << 0)            // present in sysfs
#define MMC_STATE_READONLY              (1 << 1)            // card is read-only
#define MMC_STATE_HIGHSPEED             (1 << 2)            // card is in high speed mode
#define MMC_STATE_BLOCKADDR             (1 << 3)            // card uses block-addressing
#define MMC_STATE_HIGHSPEED_DDR         (1 << 4)            // card is in high speed mode

    __u32 quirks;                                           // card quirks
#define MMC_QUIRK_LENIENT_FN0           (1 << 0)            // allow SDIO FN0 writes outside of the VS CCCR range
#define MMC_QUIRK_BLKSZ_FOR_BYTE_MODE   (1 << 1)            // use func->cur_blksize
    // for byte mode
#define MMC_QUIRK_NONSTD_SDIO           (1 << 2)            // non-standard SDIO card attached
    // missing CIA registers

    __u32 erase_size;                                       // erase size in sectors
    __u32 erase_shift;                                      // if erase unit is power 2
    __u32 pref_erase;                                       // in sectors
    __u8  erased_byte;                                      // value of erased bytes
    
    __u32 raw_cid[4];                                       // raw card CID
    __u32 raw_csd[4];                                       // raw card CSD
    __u32 raw_scr[2];                                       // raw card SCR
    struct mmc_cid          cid;                            // card identification
    struct mmc_csd          csd;                            // card specific
    struct mmc_ext_csd      ext_csd;                        // mmc v4 extended card specific
    struct sd_scr           scr;                            // extra SD information
    struct sd_ssr           ssr;                            // yet more SD information
    struct sd_switch_caps   sw_caps;                        // switch (CMD6) caps

    unsigned int            sdio_funcs;                     // number of SDIO functions
    struct sdio_cccr        cccr;                           // common card info
    struct sdio_cis         cis;                            // common tuple info
    struct sdio_func        *sdio_func[SDIO_MAX_FUNCS];     // SDIO functions (devices)
    unsigned                num_info;                       // number of info strings
    const char              **info;                         // info strings
    struct sdio_func_tuple  *tuples;                        // unknown common tuples
    
	unsigned short fn_bsize[8];

};

// ocr define
#define MMC_VDD_165_195                 0x00000080          // VDD voltage 1.65 - 1.95
#define MMC_VDD_20_21                   0x00000100          // VDD voltage 2.0 ~ 2.1
#define MMC_VDD_21_22                   0x00000200          // VDD voltage 2.1 ~ 2.2
#define MMC_VDD_22_23                   0x00000400          // VDD voltage 2.2 ~ 2.3
#define MMC_VDD_23_24                   0x00000800          // VDD voltage 2.3 ~ 2.4
#define MMC_VDD_24_25                   0x00001000          // VDD voltage 2.4 ~ 2.5
#define MMC_VDD_25_26                   0x00002000          // VDD voltage 2.5 ~ 2.6
#define MMC_VDD_26_27                   0x00004000          // VDD voltage 2.6 ~ 2.7
#define MMC_VDD_27_28                   0x00008000          // VDD voltage 2.7 ~ 2.8
#define MMC_VDD_28_29                   0x00010000          // VDD voltage 2.8 ~ 2.9
#define MMC_VDD_29_30                   0x00020000          // VDD voltage 2.9 ~ 3.0
#define MMC_VDD_30_31                   0x00040000          // VDD voltage 3.0 ~ 3.1
#define MMC_VDD_31_32                   0x00080000          // VDD voltage 3.1 ~ 3.2
#define MMC_VDD_32_33                   0x00100000          // VDD voltage 3.2 ~ 3.3
#define MMC_VDD_33_34                   0x00200000          // VDD voltage 3.3 ~ 3.4
#define MMC_VDD_34_35                   0x00400000          // VDD voltage 3.4 ~ 3.5
#define MMC_VDD_35_36                   0x00800000          // VDD voltage 3.5 ~ 3.6
#define MMC_VDD_18_SW                   0x01000000          // VDD can switch to 1v8


#define mmc_card_mmc(c)                 ((c)->type == MMC_TYPE_MMC)
#define mmc_card_sd(c)                  ((c)->type == MMC_TYPE_SD)
#define mmc_card_sdio(c)                ((c)->type == MMC_TYPE_SDIO)

#define mmc_card_present(c)             ((c)->state & MMC_STATE_PRESENT)
#define mmc_card_readonly(c)            ((c)->state & MMC_STATE_READONLY)
#define mmc_card_highspeed(c)           ((c)->state & MMC_STATE_HIGHSPEED)
#define mmc_card_blockaddr(c)           ((c)->state & MMC_STATE_BLOCKADDR)
#define mmc_card_ddr_mode(c)            ((c)->state & MMC_STATE_HIGHSPEED_DDR)

#define mmc_card_set_present(c)         ((c)->state |= MMC_STATE_PRESENT)
#define mmc_card_set_readonly(c)        ((c)->state |= MMC_STATE_READONLY)
#define mmc_card_set_highspeed(c)       ((c)->state |= MMC_STATE_HIGHSPEED)
#define mmc_card_set_blockaddr(c)       ((c)->state |= MMC_STATE_BLOCKADDR)
#define mmc_card_set_ddr_mode(c)        ((c)->state |= MMC_STATE_HIGHSPEED_DDR)

static __inline int mmc_card_lenient_fn0(const struct mmc_card *c)
{
    return c->quirks & MMC_QUIRK_LENIENT_FN0;
}

static __inline int mmc_blksz_for_byte_mode(const struct mmc_card *c)
{
    return c->quirks & MMC_QUIRK_BLKSZ_FOR_BYTE_MODE;
}

#define mmc_card_name(c)                ((c)->cid.prod_name)


struct mmc_command
{
    __u32 opcode;
    __u32 arg;
    __u32 resp[4];
    __u32 flags;                                            // expected response type
#define MMC_RSP_PRESENT                 (1 << 0)
#define MMC_RSP_136                     (1 << 1)            // 136 bit response
#define MMC_RSP_CRC                     (1 << 2)            // expect valid crc
#define MMC_RSP_BUSY                    (1 << 3)            // card may send busy
#define MMC_RSP_OPCODE                  (1 << 4)            // response contains opcode

#define MMC_CMD_MASK                    (3 << 5)            // non-SPI command type
#define MMC_CMD_AC                      (0 << 5)
#define MMC_CMD_ADTC                    (1 << 5)
#define MMC_CMD_BC                      (2 << 5)
#define MMC_CMD_BCR                     (3 << 5)

    // These are the native response types, and correspond to valid bit
    // patterns of the above flags.  One additional valid pattern
    // is all zeros, which means we don't expect a response.
#define MMC_RSP_NONE                    (0)
#define MMC_RSP_R1                      (MMC_RSP_PRESENT|MMC_RSP_CRC|MMC_RSP_OPCODE)
#define MMC_RSP_R1B                     (MMC_RSP_PRESENT|MMC_RSP_CRC|MMC_RSP_OPCODE|MMC_RSP_BUSY)
#define MMC_RSP_R2                      (MMC_RSP_PRESENT|MMC_RSP_136|MMC_RSP_CRC)
#define MMC_RSP_R3                      (MMC_RSP_PRESENT)
#define MMC_RSP_R4                      (MMC_RSP_PRESENT)
#define MMC_RSP_R5                      (MMC_RSP_PRESENT|MMC_RSP_CRC|MMC_RSP_OPCODE)
#define MMC_RSP_R6                      (MMC_RSP_PRESENT|MMC_RSP_CRC|MMC_RSP_OPCODE)
#define MMC_RSP_R7                      (MMC_RSP_PRESENT|MMC_RSP_CRC|MMC_RSP_OPCODE)

#define mmc_resp_type(cmd)              ((cmd)->flags & (MMC_RSP_PRESENT|MMC_RSP_136|MMC_RSP_CRC|MMC_RSP_BUSY|MMC_RSP_OPCODE))

    // These are the command types.
#define mmc_cmd_type(cmd)               ((cmd)->flags & MMC_CMD_MASK)

    __u32 retries;                                          // max number of retries

    // Standard errno values are used for errors, but some have specific
    // meaning in the MMC layer:
    //
    // ETIMEDOUT    Card took too long to respond
    // EILSEQ       Basic format problem with the received or sent data
    //              (e.g. CRC check failed, incorrect opcode in response
    //              or bad end bit)
    // EINVAL       Request cannot be performed because of restrictions
    //              in hardware and/or the driver
    // ENOMEDIUM    Host can determine that the slot is empty and is
    //              actively failing requests
    __u32 erase_timeout;                                    // in milliseconds
};

struct mmc_data
{
    __u32 blksz;                                            // data block size
    __u32 blocks;                                           // number of blocks
    __u32 flags;
#define MMC_DATA_WRITE                  (1 << 8)
#define MMC_DATA_READ                   (1 << 9)
#define MMC_DATA_STREAM                 (1 << 10)

    __u32 bytes_xfered;
    __u32 blist_len;                                        // size of scatter list
    struct sdc_bufflist *blist;                             // I/O scatter list
};

struct mmc_request
{
    struct mmc_command  *cmd;
    struct mmc_data     *data;
};

__s32 sdc_set_clock(struct mmc_card *card, __u32 clock);
__s32 sdc_attach_card(struct mmc_card *card);
__s32 sdc_set_bus_width(struct mmc_card *card, __u32 width);

__s32 sd_card_init(struct mmc_card *card);
__s32 mmc_card_init(struct mmc_card *card);
__s32 sdio_card_init(struct mmc_card *card);
__s32 sd_mmc_send_request(__u32 card_no, struct mmc_command *cmd, struct mmc_data *data);
__s32 sd_mmc_blk_read(__u32 card_no, __u32 blk, __u32 nblk, void *buf);
__s32 sd_mmc_blk_write(__u32 card_no, __u32 blk, __u32 nblk, const void *buf);
__s32 sd_mmc_send_status(struct mmc_card *card, __u32 *status);
__u32 sdc_support_4bit(__u32 card_no);

#endif // __CARD_H__
