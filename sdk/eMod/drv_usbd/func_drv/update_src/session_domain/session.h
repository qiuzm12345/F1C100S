/*===============================================================================================*
*
*                                            Aone project ---- update subsystem
*
*                             Copyright(C), 2006-2009, SoftWinners Microelectronic Co., Ltd.
*											       All Rights Reserved
*
* File Name : 	session.h
*				
* Author 	:  
*				holigun(glhuang)
* Version 	: 
*				v1.0
* Date 		: 
*				2009.02.25
* Desc		: 
*				
* History 	:
* [Author]		[version]		[time]             [description]
*
* holi			1.0				2009.02.25         create this file
*
*================================================================================================
*/
#ifndef	_SESSION_H_
#define	_SESSION_H_



#define	DOMAIN_ADDR_SESSION			0x01
#define	DOMAIN_ADDR_UPDATE			0x02
#define	DOMAIN_ADDR_CUSTOM_CHANNEL	0x03

#define	DOMAIN_HEAD_LEN				16	//domain_head space
#define	DOMAIN_HEAD_VERSION			0x10




#define	SESSION_CMD_GET_INFO		0x00000001
#define	SESSION_CMD_PLUG_IN			0x00000002
#define	SESSION_CMD_PLUG_OUT		0x00000003
#define	SESSION_CMD_PARA_OPS		0x00000004
#define	SESSION_CMD_IS_READY		0x00000005
#define SESSION_CMD_GET_CMD_SET	    0x00000006

//#define	SESSION_CMD_RESET			0x00000006

#define	SESSION_CMD_LEN				64
#define	SESSION_STATUS_LEN			16

#define	SESSION_STATUS_SUCCESS		0xfe50
#define	SESSION_STATUS_FAIL			0xfe51
#define	SESSION_STATUS_PROCESSING	0xfe52

__packed struct domain_head
{
	u16 source_domain_addr;
	u16 dest_domain_addr;
	u8	vers;
	u8  reserved[11];
};

__packed struct update_tl_head
{
	u16 src_ep;
	u16 dest_ep;
	u8  vers;
	u8 reserved[11];
};
//cmd
__packed struct app_cmd_template
{
	u32 main_cmd;		//SESSION_CMD_GET_INFO
	u16 reserved_1;		//
	u16	tag;			//
	u16 sub_cmd;		//
	u8	priv_data[54];	//
};

//status
__packed struct app_status_template
{
	u16	status;			//如SESSION_STATUS_SUCCESS等
	u16 tag;			//
	u32 res;			//
	u16	sub;			// 0x00
	u8 reserved[6];	//
};




//===链路层上看到的update的完整数据包格式=====================================
__packed struct update_cmd_template
{	
	struct domain_head domain_h;
	struct update_tl_head update_tl_h;
	struct app_cmd_template app_cmd;
};

#define	UPDATE_DATA_LEN	((32 * 1024) - 16 - 16)

__packed struct update_data_template
{	
	struct domain_head domain_h;
	struct update_tl_head update_tl_h;
	u8 data_buff[UPDATE_DATA_LEN];
};

__packed struct update_status_template
{	
	struct domain_head domain_h;
	struct update_tl_head update_tl_h;
	struct app_status_template app_status;
};


//===链路层上看到的session的完整数据包格式=====================================
__packed struct session_cmd_template
{	
	struct domain_head domain_h;
	struct app_cmd_template app_cmd;
};

#define		SESSION_DATA_LEN		((32 * 1024)  - 16)

__packed struct session_data_template
{	
	struct domain_head domain_h;
	u8 data_buff[SESSION_DATA_LEN];
};

__packed struct session_status_template
{	
	struct domain_head domain_h;
	struct app_status_template app_status;
};

//===get_info================================

//cmd
__packed struct session_get_info_cmd
{
	u32 main_cmd;		//SESSION_CMD_GET_INFO
	u16 reserved_1;		//
	u16	tag;			//
	u16 sub_cmd;		//
	u8	reserved_2[54];	//
};

#define	GET_INFO_MAX_ACTIVE_DOMAIN	16	//活动domain的最大允许数目
#define	GET_INFO_MAX_SUPPORT_DOMAIN	128	//目前系统中所有domain的最大允许数目

//data
__packed struct session_get_info_data
{
	u8 active_domain_nr;		//实际上的active的domain数目
	u8 total_domain_nr;			//实际上的support的domain数目
	u8 reserved_1[30];
	u16	active_domain[GET_INFO_MAX_ACTIVE_DOMAIN];
	u8 	reserved[192];
	u16 supportd_domain_list[GET_INFO_MAX_SUPPORT_DOMAIN];
};

//status
__packed struct session_get_info_status
{
	u16	status;			//如SESSION_STATUS_SUCCESS等
	u16 tag;			//
	u32 res;			//
	u16	sub;			// 0x00
	u8 reserved[6];	//
};

//===plug_in================================

//cmd
__packed struct session_plug_in_cmd
{
	u32 main_cmd;		//SESSION_CMD_PLUG_IN
	u16 reserved_1;		//
	u16	tag;			//
	u16 sub_cmd;		//
	u8	reserved_2[54];	//
};


//data
__packed struct session_plug_in_data
{
	u16 domain_nr;		
	u16 reserved[30];
};

//status
__packed struct session_plug_in_status
{
	u16	status;			//如SESSION_STATUS_SUCCESS等
	u16 tag;			//
	u32 res;			//
	u16	sub;			// 0x00
	u8 reserved[6];	//
};

//===plug_out================================

//cmd
__packed struct session_plug_out_cmd
{
	u32 main_cmd;		//SESSION_CMD_PLUG_OUT
	u16 reserved_1;		//
	u16	tag;			//
	u16 sub_cmd;		//
	u8	reserved_2[54];	//
};


//data
__packed struct session_plug_out_data
{
	u16 domain_nr;		
	u16 reserved[30];
};

//status
__packed struct session_plug_out_status
{
	u16	status;			//如SESSION_STATUS_SUCCESS等
	u16 tag;			//
	u32 res;			//
	u16	sub;			// 0x00
	u8 reserved[6];	//
};

//===para_ops================================

#define	PARA_OPS_CREATE		0x0001
#define	PARA_OPS_OPEN		0x0002
#define	PARA_OPS_GET_PARA	0x0003
#define	PARA_OPS_SET_PARA	0x0004
#define	PARA_OPS_CLOSE		0x0005

//cmd
__packed struct para_ops_create_cmd
{
	u32 main_cmd;		//SESSION_CMD_PARA_OPS
	u16 reserved_1;		//
	u16	tag;			//
	u16 sub_cmd;		//PARA_OPS_CREATE
	u32 want_space;
	u8	init_value;
	u8	reserved_2[49];	//
};

#define	PARAOPS_CREATE_SUCCESS		0x0001
#define	PARAOPS_CREATE_FAIL_OPENED	0x0002
#define	PARAOPS_CREATE_FAIL_OTHER	0x0003

//data
__packed struct para_ops_create_data
{
	u16 resualt;		//such as PARAOPS_CREATE_SUCCESS
	u16 reserved_1;
	u32 real_space;
	u8 	reserved[24];
};

//status
__packed struct para_ops_create_status
{
	u16	status;			//如SESSION_STATUS_SUCCESS等
	u16 tag;			//
	u32 res;			//
	u16	sub;			// 0x00
	u8 reserved[6];	//
};

//-----------------------------------

//cmd
__packed struct para_ops_open_cmd
{
	u32 main_cmd;		//SESSION_CMD_PARA_OPS
	u16 reserved_1;		//
	u16	tag;			//
	u16 sub_cmd;		//PARA_OPS_OPEN
	u8	reserved_2[54];	//
};

#define	PARAOPS_OPEN_SUCCESS	0x0001
#define	PARAOPS_OPEN_FAIL		0x0002


//data
__packed struct para_ops_open_data
{
	u16 resualt;		//such as PARAOPS_OPEN_SUCCESS
	u16 reserved_1;
	u32 real_space;
	u8 	reserved[24];
};

//status
__packed struct para_ops_open_status
{
	u16	status;			//如SESSION_STATUS_SUCCESS等
	u16 tag;			//
	u32 res;			//
	u16	sub;			// 0x00
	u8 reserved[6];	//
};

//-----------------------------------

//cmd
__packed struct para_ops_get_para_cmd
{
	u32 main_cmd;		//SESSION_CMD_PARA_OPS
	u16 reserved_1;		//
	u16	tag;			//
	u16 sub_cmd;		//PARA_OPS_GET_PARA
	u32 offset;			
	u32 want_len;
	u8	reserved_2[46];	//
};


//data


#define	PARAOPS_GET_PARA_SUB_SUCCESS	0x0001
#define	PARAOPS_GET_PARA_SUB_FAIL		0x0002

//status
__packed struct para_ops_get_para_status
{
	u16	status;			//如SESSION_STATUS_SUCCESS等
	u16 tag;			//
	u32 res;			//
	u16	sub;			// 0x00
	u32	real_len;		
	u8 reserved[2];	//
};

//-----------------------------------

//cmd
__packed struct para_ops_set_para_cmd
{
	u32 main_cmd;		//SESSION_CMD_PARA_OPS
	u16 reserved_1;		//
	u16	tag;			//
	u16 sub_cmd;		//PARA_OPS_SET_PARA
	u32 offset;			
	u32 want_len;
	u8	reserved_2[46];	//
};

//data


#define	PARAOPS_SET_PARA_SUB_SUCCESS	0x0001
#define	PARAOPS_SET_PARA_SUB_FAIL		0x0002

//status
__packed struct para_ops_set_para_status
{
	u16	status;			//如SESSION_STATUS_SUCCESS等
	u16 tag;			//
	u32 res;			//
	u16	sub;			//如PARAOPS_SET_PARA_SUB_SUCCESS等
	u32	real_len;		
	u8 reserved[2];	//
};

//-----------------------------------
//cmd
__packed struct para_ops_close_cmd
{
	u32 main_cmd;		//SESSION_CMD_PARA_OPS
	u16 reserved_1;		//
	u16	tag;			//
	u16 sub_cmd;		//PARA_OPS_CLOSE
	u8	reserved_2[54];	//
};


//status
__packed struct para_ops_close_status
{
	u16	status;			//如SESSION_STATUS_SUCCESS等
	u16 tag;			//
	u32 res;			//
	u16	sub;			// 0x00		
	u8 reserved[6];	//
};


//-----------------------------------

//cmd
__packed struct session_is_ready_cmd
{
	u32 main_cmd;		//SESSION_CMD_IS_READY
	u16 reserved_1;		//
	u16	tag;			//
	u16 sub_cmd;		//
	u8	reserved_2[54];	//
};

#define	IS_READY_TRUE	0x0001
#define	IS_READY_FALSE	0x0002

//data
__packed struct session_is_ready_data
{
	u16 is_ready;		//such as IS_READY_TRUE
	u16 retry_times;
	u32 enquire_interval;
	u8 	reserved[56];
};

//status
__packed struct session_is_ready_status
{
	u16	status;			//如SESSION_STATUS_SUCCESS等
	u16 tag;			//
	u32 res;			//
	u16	sub;			// 0x00
	u8 reserved[6];	//
};

//-----------get cmd set-----------------------------
#define    SESSION_VERSION          0x0100
#define    GET_CMD_SET_CMD_RES    	(64 - 10)
#define    GET_CMD_SET_DATA_RES    	(32 - 4)
#define    GET_CMD_SET_STATE_RES    (16 - 10)

typedef __packed struct session_get_cmd_set_cmd{
    u32    main_cmd;
	u8     res_1[2];
	u16    tag;
	u16    sub_cmd;
	u8     res_2[GET_CMD_SET_CMD_RES];
}session_get_cmd_set_cmd_t;

typedef __packed struct session_get_cmd_set_data{
	u32    cmd_set_vers;
	u8     res[GET_CMD_SET_DATA_RES];
}session_get_cmd_set_data_t;

typedef __packed struct session_get_cmd_set_status{
	u16    state;
	u16    tag;
	u8     res_1[4];
	u16    sub_state;
	u8     res_2[GET_CMD_SET_STATE_RES];
}session_get_cmd_set_status_t;

//==================================================
//--mode
#define APP_MODE_IDLE			0xffff
#define APP_MODE_SOFT_MANAGER	0x0001
#define APP_MODE_BACKUP			0x0002
#define APP_MODE_RESTORE		0x0003

//--app cmd list
#define APP_CMD_VERIFY 			0x00010001
#define APP_CMD_SET_MODE		0x00010002
#define APP_CMD_IS_READY 		0x00010003
#define APP_CMD_SET_PROTOCOL	0x00010004
#define APP_CMD_GET_ERR_MSG		0x00010005
#define APP_CMD_DISCONNECT		0x00010006
#define APP_CMD_SPM				0x00010007

#define APP_CMD_RESTORE			0x00050001


#define APP_CMD_SPM_SUB_OPEN  	0x0001
#define APP_CMD_SPM_SUB_READ  	0x0002
#define APP_CMD_SPM_SUB_CLOSE  	0x0003


//======spm======


//cmd
__packed struct up_cmn_verify_cmd
{
	u32 cmd;			//
	u16 reserved_1;		//
	u16	tag;			//
	u16 sub;			//
	u8	reserved_2[54];	//
};

#define	UPDATE_CUR_MODE_IDLE	0xffff
#define	UPDATE_CUR_MODE_SOFTMNG	0x01
#define	UPDATE_CUR_MODE_BACKUP	0x02
#define	UPDATE_CUR_MODE_RESTORE	0x03

#define	UPDATE_MAGIC_00	'A'
#define	UPDATE_MAGIC_01	'W'
#define	UPDATE_MAGIC_02	'U'
#define	UPDATE_MAGIC_03	'P'
#define	UPDATE_MAGIC_04	'D'
#define	UPDATE_MAGIC_05	'A'
#define	UPDATE_MAGIC_06	'T'
#define	UPDATE_MAGIC_07	'E'
#define	UPDATE_MAGIC_08	0x07
#define	UPDATE_MAGIC_09	0x19

//data
#define   UPDATE_VERSION       0x0100
#define   UPDATE_VERIFY_RES    (512 - 10 - 2 - 2)
__packed struct up_cmn_verify_data
{
	u8 magic[10];	//
	u16 cur_mode;	//UPDATE_CUR_MODE_RESTORE
	u16 version;    //
	u8  reserved_2[UPDATE_VERIFY_RES];
};

//status
__packed struct up_cmn_verify_status
{
	u16	status;		//
	u16 tag;		//
	u32 reserved_1;		//
	u16	sub;		// 0x00
	u8  reserved_2[6];	//
};



//cmd
__packed struct up_cmn_setmode_cmd
{
	u32 cmd;			//
	u16 reserved_1;		//
	u16	tag;			//
	u16 sub;			//
	u16 setmode;
	u8	reserved_2[52];	//
};


#define	UPDATE_SET_MODE_SUPPORT_TURE	0x01
#define	UPDATE_SET_MODE_SUPPORT_FALSE	0x02

//data
__packed struct up_cmn_setmode_data
{
	u16 is_support;		//UPDATE_SET_MODE_SUPPORT_TURE
	u8  reserved_2[30];
};

//status
__packed struct up_cmn_setmode_status
{
	u16	status;		//
	u16 tag;		//
	u32 reserved_1;		//
	u16	sub;		// 0x00
	u8  reserved_2[6];	//
};




//cmd
__packed struct spm_sub_open_cmd
{
	u32 cmd;			//
	u16 reserved_1;		//
	u16	tag;			//
	u16 sub;			//
	u8	reserved_2[54];	//
};

//data
__packed struct spm_sub_open_data
{
	u32 spm_len;			//byte为单位
	u32 reserved_1;
	u16 version;
	u8  reserved_2[54];
};

//status
__packed struct spm_sub_open_status
{
	u16	status;		//
	u16 tag;		//
	u32 reserved_1;		//
	u16	sub;		// 0x00
	u8  reserved_2[6];	//
};

//-----------------------

//cmd
__packed struct spm_sub_read_cmd
{
	u32 cmd;			//
	u16 reserved_1;		//
	u16	tag;			//
	u16 sub;			//
	u32 this_len;
	u32 offset;
	u8	reserved_2[46];	//
};

//data


//status
__packed struct spm_sub_read_status
{
	u16	status;		//
	u16 tag;		//
	u32 reserved_1;		//
	u16	sub;		// 0x00
	u32 real_read;
	u8  reserved_2[2];	//
};

//---------------------------
//cmd
__packed struct spm_sub_close_cmd
{
	u32 cmd;			//
	u16 reserved_1;		//
	u16	tag;			//
	u16 sub;			//
	u8	reserved_2[54];	//
};

//data


//status
__packed struct spm_sub_close_status
{
	u16	status;		//
	u16 tag;		//
	u32 reserved_1;		//
	u16	sub;		// 0x00
	u8  reserved_2[6];	//
};

//============================


//cmd
__packed struct restore_simple_cmd
{
	u32 cmd;			//
	u16 reserved_1;		//
	u16	tag;			//
	u16 sub;			//
	u8	reserved_2[54];	//
};

//data
__packed struct restore_simple_data
{
	u32 delay_ms;	//
	u16 trytimes;
	u8  reserved_2[58];
};

//status
__packed struct restore_simple_status
{
	u16	status;		//
	u16 tag;		//
	u32 reserved_1;		//
	u16	sub;		// 0x00
	u8  reserved_2[6];	//
};

//-----------------------------------
s32 session_init(void);
s32 session_exit(void);
#endif	//_SESSION_H_
