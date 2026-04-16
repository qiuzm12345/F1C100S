/*
****************************************************************************************************
*                                               MELIS
*                               the Easy Portable/Player Develop Kits
*                                           SDMMC Module
*
*                           (c) Copyright 2011-2014, All winners Co,Ld.
*                                       All Rights Reserved
*
* File    : host_op.h
* By      : james.deng
* Version : 1.0.0
* Date    : 2011-11-25
* Descript: the header of sdmmc host operation.
* Update  : <date>          <author>            <version>           <notes>
*           2011-11-25      james.deng          1.0.0               build the file.
****************************************************************************************************
*/

#ifndef __HOST_OP_H__
#define __HOST_OP_H__


typedef struct
{
    struct
    {
        __u32 opcode       : 6,
              resp_exp     : 1,
              long_resp    : 1,
              resp_crc     : 1,
              with_data    : 1,
              wr_flag      : 1,
              stream_mod   : 1,
              auto_stop    : 1,
              wait_pre     : 1,
              abort        : 1,
              send_init    : 1,
                           : 5,
              up_clk       : 1,
              rd_ceata_dev : 1,
              ccs_exp      : 1,
              boot_mod     : 2,
              exp_boot_ack : 1,
              boot_abort   : 1,
              vol_switch   : 1,
                           : 2,
              load         : 1;
    } cmd_val;                          // command

    __u32 arg;                          // argument
    __u32 resp[4];                      // response
} sdc_cmd;

struct sdc_bufflist
{
    void  *buffer;
    __u32 len;
};

typedef struct
{
    __u32 dir;
#define SDC_DATA_READ                   0
#define SDC_DATA_WRITE                  1

    __u32 dodma;
    __u32 blk_size;
    __u32 blk_cnt;
    __u32 blist_len;
    struct sdc_bufflist *blist;
} sdc_data;

typedef struct
{
    sdc_cmd  *cmd;
    sdc_data *data;
} sdc_request;

/* IDMC structure */
typedef struct {
    __u32                   	:1,
            dic             :1,     //disable interrupt on completion
            last_des        :1,     //1-this data buffer is the last buffer
            first_des       :1,     //1-data buffer is the first buffer, 0-data buffer contained in the next descriptor is the first data buffer
            des_chain       :1,     //1-the 2nd address in the descriptor is the next descriptor address
            end_of_ring     :1,     //1-last descriptor flag when using dual data buffer in descriptor
                            :24,
            card_err_sum    :1,     //transfer error flag
            own             :1;     //des owner:1-idma owns it, 0-host owns it

    __u32   	data_buf1_sz    :16,
            data_buf2_sz    :16;
                
    __u32   buf_addr_ptr1;
    __u32   buf_addr_ptr2;
} smc_idma_des;

typedef struct sdc_ctrl sdc_ctrl_t;

typedef struct
{
    void (*send_request)(sdc_ctrl_t *host, sdc_request *request);
    __s32(*finalize_requset)(sdc_ctrl_t *host);
    void (*check_status)(sdc_ctrl_t *host, __u32 *complete, __u32 *err);
} sdc_req_ops;

// SD controller structure
struct sdc_ctrl
{
    // Infomation
    __u32           base;
    __u32           card_no;
    __u32           sdc_ver;

    struct mmc_card *card;

    // Control
    __u32           int_use;
    
    // interrupt summary
    __u32           int_sum;
    __u32           dma_use;
    __u32           _1bit_card;

    __u32           todma;
    __hdle          dma_hdle;
    __krnl_event_t *lock;
    sdc_request     *req;

    __u32           wait;
#define SDC_WAIT_NONE           (1<<0)
#define SDC_WAIT_CMD_DONE       (1<<1)
#define SDC_WAIT_DATA_OVER      (1<<2)
#define SDC_WAIT_AUTOCMD_DONE   (1<<3)
#define SDC_WAIT_IDMA_DONE      (1<<4)
#define SDC_WAIT_IDMA_ERR       (1<<5)
#define SDC_WAIT_ERROR          (1<<6)

    // system resource
    __hdle          hpins;
    __hdle          hclk;
    __hdle          mclk;
    __u32           cclk;

    sdc_req_ops     ops;
};


// global variable
extern sdc_ctrl_t *sdc_host[SDC_COUNT];


// interface
__s32 sdc_resource_request(__u32 card_no);
__s32 sdc_resource_release(__u32 card_no);
__s32 sdc_sendrequest(__u32 card_no, sdc_request *request);
__s32 sdc_update_clock(__u32 card_no, __u32 cclk);
__s32 sdc_set_buswidth(__u32 card_no, __u32 width);
__u32 sdc_check_card_busy(__u32 card_no);
__s32 sdc_set_ddr(__u32 card_no, __u32 ddr);
__s32 sdc_is_1bit_card(__u32 card_no);
__s32 sdc_init(__u32 card_no);
__s32 sdc_exit(__u32 card_no);
__s32 sdc_irq_handler(void *pArg);
__s32 sdc_set_mclk(__hdle mclk_hdle, __s32 source, __u32 mclk);

#endif // __HOST_OP_H__
