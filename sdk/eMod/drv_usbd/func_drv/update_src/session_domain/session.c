/*
*===============================================================================================*
*
*                                            Aone project ---- update subsystem
*
*                             Copyright(C), 2006-2009, SoftWinners Microelectronic Co., Ltd.
*											       All Rights Reserved
*
* File Name : 
*				为了赶进度，临时拼凑的一个restore，虽然都是按照通信协议做的，但是没有按照架构做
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
#include <stdio.h>

#include 	"epdk.h"

#include 	"update_basetypes.h"

#include 	"update_os_platform.h"

#include 	"llp_ll_proto.h"
#include 	"session_i.h"
#include 	"session.h"

#include  	"update_debug.h"

#include  	"update_sys_reg.h"

UPDATE_OS_KERNEL_EVENT * req_semi;
u8 session_thread_id = 0;
u8 session_thread_exit = 0;

struct remote_priv_buff_mng
{
	u32 priv_buff_len;
	void * priv_buff;
};

typedef  struct total_info
{
	struct usbd_req  req;
	u32				 req_busy;

	//struct app_status_template app_status;
	struct domain_info domain_info;
	
	//命令的status
	u16 status_main;
	u16 status_sub;
	u8  status_last_6_byte[6];	//status中的最后6字节，不同的命令各不相同。

	//priv_data的管理
	u8 * priv_data_buff;
	u32  priv_data_len;
	
}total_info_t;

struct total_info my_total_info;
struct remote_priv_buff_mng my_priv_buff_mng;

typedef  struct spm_variable{
	ES_FILE	* spm_handle;
	u32		spm_size;             //块为单位
}spm_variable_t;

spm_variable_t  spm_parameter;
#define    UPDATE_SPM_SZIE		(8 * 1024)

#define	RX_TEMP_BUFF_LEN	(32 * 1024)

u8 		* rx_temp_buff_32k;
u8 		* tx_temp_buff_32k;
u8 		* cmd_temp_buff;
u8 		* status_temp_buff;
u32 	cmd_buff_len = 0;
u32 	status_buff_len = 0;
u32 	watch_dog_open =0;

#define	PRIV_DATA_BUFF_MAX	(64 * 1024)

extern __u32 GetUsbCtrollerHdle(void);

/*
void print_cmd_tag(void)
{
	struct session_cmd_template * cmd = (struct session_cmd_template *)cmd_temp_buff;

    UP_DEBUG("\n");
	UP_DEBUG("^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^\n");
    UP_DEBUG("print_cmd_tag() cmd->main_cmd = 0x%x\n", cmd->app_cmd.main_cmd);
    UP_DEBUG("print_cmd_tag() cmd->tag      = 0x%x\n", cmd->app_cmd.tag);
    UP_DEBUG("print_cmd_tag() cmd->sub_cmd  = 0x%x\n", cmd->app_cmd.sub_cmd);
	UP_DEBUG("^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^\n");
	UP_DEBUG("\n");

}
*/
void print_app_cmd_template(struct app_cmd_template * app_cmd)
{
    UP_DEBUG("\n");
	UP_DEBUG("----------------print_app_cmd_template---------------\n");
	
	switch(app_cmd->main_cmd){
 		case PARA_OPS_CREATE: 
			UP_DEBUG("main_cmd = session create = 0x%x\n", app_cmd->main_cmd);
		break;
		
 		case PARA_OPS_OPEN: 
			UP_DEBUG("main_cmd = session open = 0x%x\n", app_cmd->main_cmd);
		break;
		
 		case PARA_OPS_GET_PARA: 
			UP_DEBUG("main_cmd = session get = 0x%x\n", app_cmd->main_cmd);
		break;		
			
 		case PARA_OPS_SET_PARA: 
			UP_DEBUG("main_cmd = session set = 0x%x\n", app_cmd->main_cmd);
		break;
			
 		case PARA_OPS_CLOSE: 
			UP_DEBUG("main_cmd = session close = 0x%x\n", app_cmd->main_cmd);
		break;
		
 		case APP_CMD_VERIFY: 
			UP_DEBUG("main_cmd = common verify = 0x%x\n", app_cmd->main_cmd);
		break;
		
 		case APP_CMD_SET_MODE: 
			UP_DEBUG("main_cmd = common set mode = 0x%x\n", app_cmd->main_cmd);
		break;
		
 		case APP_CMD_IS_READY: 
			UP_DEBUG("main_cmd = common is ready = 0x%x\n", app_cmd->main_cmd);
		break;	
		
 		case APP_CMD_SET_PROTOCOL: 
			UP_DEBUG("main_cmd = common set protocol = 0x%x\n", app_cmd->main_cmd);
		break;	
		
 		case APP_CMD_GET_ERR_MSG: 
			UP_DEBUG("main_cmd = common get err msg = 0x%x\n", app_cmd->main_cmd);
		break;	
		
 		case APP_CMD_DISCONNECT: 
			UP_DEBUG("main_cmd = common disconnect = 0x%x\n", app_cmd->main_cmd);
		break;
	
 		case APP_CMD_SPM: 
			UP_DEBUG("main_cmd = common spm = 0x%x\n", app_cmd->main_cmd);
		break;

 		case APP_CMD_RESTORE: 
			UP_DEBUG("main_cmd = common restore = 0x%x\n", app_cmd->main_cmd);
		break;

		default:
			UP_DEBUG("main_cmd: unkown cmd, 0x%x\n", app_cmd->main_cmd);
	}
   
    UP_DEBUG("app_cmd->tag      = 0x%x\n", app_cmd->tag);
    UP_DEBUG("app_cmd->sub_cmd  = 0x%x\n", app_cmd->sub_cmd);
	UP_DEBUG("-----------------------------------------------------\n");
	UP_DEBUG("\n");
}

void print_app_status_template(struct app_status_template * app_status)
{
    UP_DEBUG("\n");
	UP_DEBUG("----------------app_status_template---------------\n");
    UP_DEBUG("app_status->status   = 0x%x\n", app_status->status);
    UP_DEBUG("app_status->tag      = 0x%x\n", app_status->tag);
    UP_DEBUG("app_status->sub      = 0x%x\n", app_status->sub);
	UP_DEBUG("-----------------------------------------------------\n");
	UP_DEBUG("\n");
}

//-------------------------------------------------
static s32 _get_data(struct total_info * info,void * buff ,u32 buff_len);
static s32 _send_data(struct total_info * info,void * buff ,u32 buff_len);

static int _sleep_session_thread(void)
{
	u8 	ret = 0;

	UPDATE_OS_SEMI_PEND(req_semi,0,&ret);
	if(ret != UPDATE_OS_EPDK_SUCCESS){
		UP_PANIC("PANIC : _sleep_session_thread() : ret = %d\n",ret);
		return -1;
	}
	
	return 0;
}

static void _wakeup_session_thread(void)
{
	UPDATE_OS_SEMI_POST(req_semi);
}

static void _req_complete(struct usbd_req *req, void *arg )
{
    total_info_t *info = (total_info_t *)req->context;

	if(info == NULL){
		UP_PANIC("_req_complete: info == NULL\n");
		return;
	}

	info->req_busy = 0;
	_wakeup_session_thread();
}



/*
*************************************************************************************************
*                                               FUNCTION
*
* Description: 
*				
* Arguments  : 
*				
* Returns    : 
*
* Notes      : 
*
*************************************************************************************************
*/
static s32 _do_get_info(struct total_info * info_input)
{
	struct session_get_info_data * info_data = NULL;
	struct session_cmd_template * session_cmd = NULL;
	struct session_data_template * session_data = NULL;
	
	if(info_input == NULL){
		UP_PANIC("PANIC : _do_get_info() : input == NULL\n");
		return -1;
	}

	session_data = (struct session_data_template *)tx_temp_buff_32k;

	session_cmd = (struct session_cmd_template * )(info_input->req.buf);

	session_data->domain_h.source_domain_addr = session_cmd->domain_h.dest_domain_addr;
	session_data->domain_h.dest_domain_addr = session_cmd->domain_h.source_domain_addr;
	session_data->domain_h.vers = session_cmd->domain_h.vers;

	info_data = (struct session_get_info_data *)(session_data->data_buff);
	
	//init data
	UPDATE_OS_MEMSET(info_data , 0 , sizeof(struct session_get_info_data));
	
	info_data->active_domain_nr = info_input->domain_info.active_domain_nr;
	info_data->total_domain_nr = info_input->domain_info.support_domain_nr;

	UPDATE_OS_MEMCPY((void *)(info_data->active_domain) , (void *)(info_input->domain_info.active_domain) , 
							sizeof(info_input->domain_info.active_domain));
	UPDATE_OS_MEMCPY((void *)(info_data->supportd_domain_list), info_input->domain_info.supportd_domain, 
							sizeof(info_input->domain_info.supportd_domain));
	//send data
	_send_data(info_input, session_data ,
							sizeof(struct session_get_info_data)+ sizeof(struct domain_head));
	//modify status

	UPDATE_OS_MEMSET(info_input->status_last_6_byte , 0 , sizeof(info_input->status_last_6_byte));
	info_input->status_main = SESSION_STATUS_SUCCESS;
	info_input->status_sub = 0x00;

	return 0;
}


/*
*************************************************************************************************
*                                               FUNCTION
*
* Description: 
*				
* Arguments  : 
*				
* Returns    : 
*
* Notes      :  no data phase
*
*************************************************************************************************
*/
static s32 _do_plug_in(struct total_info * info_input)
{
	struct session_data_template *  session_data = NULL;

	if(info_input == NULL){
		UP_PANIC("PANIC : _do_plug_in() : input == NULL\n");
		return -1;
	}

	session_data = (struct session_data_template *)rx_temp_buff_32k;

	//init data
	UPDATE_OS_MEMSET(session_data, 0 , sizeof(struct session_plug_in_data) + sizeof(struct domain_head));
	//get data
	_get_data(info_input, session_data ,sizeof(struct session_plug_in_data)+ sizeof(struct domain_head));

	//do it
	//UP_INFO("INFO : plug in %d domain\n",plug_in_data.domain_nr);

	//modify status
	info_input->status_main = SESSION_STATUS_SUCCESS;
	info_input->status_sub = 0x00;
	UPDATE_OS_MEMSET(info_input->status_last_6_byte , 0 , sizeof(info_input->status_last_6_byte));
	
	return 0;
}


/*
*************************************************************************************************
*                                               FUNCTION
*
* Description: 
*				
* Arguments  : 
*				
* Returns    : 
*
* Notes      : 
*
*************************************************************************************************
*/
static s32 _do_plug_out(struct total_info * info_input)
{
	struct session_data_template *  session_data = NULL;
	
	if(info_input == NULL){
		UP_PANIC("PANIC : _do_plug_out() : input == NULL\n");
		return -1;
	}
	//parser cmd
	session_data = (struct session_data_template *)rx_temp_buff_32k;

	//init data
	UPDATE_OS_MEMSET(session_data , 0 , sizeof(struct session_plug_out_data) + sizeof(struct domain_head) );
	//get data
	_get_data(info_input ,session_data ,sizeof(struct session_plug_out_data) + sizeof(struct domain_head));
	
	//UP_INFO("INFO : plug out %d domain\n",plug_out_data.domain_nr);
	
	//modify status
	info_input->status_main = SESSION_STATUS_SUCCESS;
	info_input->status_sub = 0x00;
	UPDATE_OS_MEMSET(info_input->status_last_6_byte , 0 , sizeof(info_input->status_last_6_byte));
	
	return 0;
}


/*
*************************************************************************************************
*                                               FUNCTION
*
* Description: 
*				
* Arguments  : 
*				
* Returns    : 
*
* Notes      : 
*
*************************************************************************************************
*/
static s32 _do_para_create(struct total_info * info_input)
{
	struct para_ops_create_cmd 		* priv_create_cmd 	= NULL; 
	struct para_ops_create_data 	* priv_create_data 	= NULL ;
	struct session_cmd_template 	* session_cmd 		= NULL;
	struct session_data_template 	* session_data 		= NULL;
	
	if(info_input == NULL){
		UP_PANIC("PANIC : _do_para_create() : input == NULL\n");
		return -1;
	}
	
	session_cmd = (struct session_cmd_template *)(info_input->req.buf);
	priv_create_cmd = (struct para_ops_create_cmd *)(&(session_cmd->app_cmd));

	session_data = (struct session_data_template *)tx_temp_buff_32k;

	session_data->domain_h.source_domain_addr = session_cmd->domain_h.dest_domain_addr;
	session_data->domain_h.dest_domain_addr = session_cmd->domain_h.source_domain_addr;
	session_data->domain_h.vers = session_cmd->domain_h.vers;	

	priv_create_data = (struct para_ops_create_data *)(session_data->data_buff);

	UPDATE_OS_MEMSET(priv_create_data , 0 , sizeof(struct para_ops_create_data));
	
	//parser cmd
	if((info_input->priv_data_buff != NULL) && 
					(info_input->priv_data_len != 0)){
		priv_create_data->resualt = PARAOPS_CREATE_FAIL_OPENED;
		priv_create_data->real_space = info_input->priv_data_len;
		UP_INFO("WRN: _do_para_create, priv_data_buff != NULL or priv_data_len != 0\n");
	}else{
		u32 real_len = priv_create_cmd->want_space;
		
		UP_INFO("INFO : create priv data len = %x , init value = %x\n",
					priv_create_cmd->want_space ,
					priv_create_cmd->init_value);
		
		if(priv_create_cmd->want_space > PRIV_DATA_BUFF_MAX){
			real_len = PRIV_DATA_BUFF_MAX;
		}
		
		info_input->priv_data_buff = UPDATE_OS_MALLOC(real_len);
		if(info_input->priv_data_buff == NULL){
			priv_create_data->resualt = PARAOPS_CREATE_FAIL_OTHER;
			priv_create_data->real_space = 0;
			
			info_input->priv_data_len = 0;
			
			//modify status
			info_input->status_main = SESSION_STATUS_FAIL;
			info_input->status_sub = 0x00;
			UPDATE_OS_MEMSET(info_input->status_last_6_byte , 0 , sizeof(info_input->status_last_6_byte));

			UP_PANIC("PANIC : _do_para_create() : no mem\n");
		}else{
			priv_create_data->resualt = PARAOPS_CREATE_SUCCESS;
			priv_create_data->real_space = real_len;
			info_input->priv_data_len = real_len;

			//modify status
			info_input->status_main = SESSION_STATUS_SUCCESS;
			info_input->status_sub = 0x00;
			UPDATE_OS_MEMSET(info_input->status_last_6_byte , 0 , sizeof(info_input->status_last_6_byte));

		}

		UPDATE_OS_MEMSET(info_input->priv_data_buff, 
						 priv_create_cmd->init_value, 
						 priv_create_data->real_space);
	}

	//send data
	_send_data(info_input ,session_data ,
					sizeof(struct para_ops_create_data)+ 
					sizeof(struct domain_head));

	return 0;
}


/*
*************************************************************************************************
*                                               FUNCTION
*
* Description: 
*				
* Arguments  : 
*				
* Returns    : 
*
* Notes      : 
*
*************************************************************************************************
*/
static s32 _do_para_open(struct total_info * info_input)
{

	struct para_ops_open_data * priv_open_data = NULL;
	struct session_cmd_template *  session_cmd = NULL;
	struct session_data_template * session_data = NULL;
	
	if(info_input == NULL){
		UP_PANIC("PANIC : _do_para_open() : input == NULL\n");
		return -1;
	}
	
	session_cmd = (struct session_cmd_template *)(info_input->req.buf);
	session_data = (struct session_data_template *)tx_temp_buff_32k;
	session_data->domain_h.source_domain_addr = session_cmd->domain_h.dest_domain_addr;
	session_data->domain_h.dest_domain_addr = session_cmd->domain_h.source_domain_addr;
	session_data->domain_h.vers = session_cmd->domain_h.vers;	
	
	priv_open_data = (struct para_ops_open_data *)(session_data->data_buff);
	UPDATE_OS_MEMSET(priv_open_data , 0 , sizeof(struct para_ops_open_data));


	if(info_input->priv_data_buff != NULL && 
					info_input->priv_data_len != 0){//already opened
					
		priv_open_data->resualt = PARAOPS_OPEN_SUCCESS;
		priv_open_data->real_space = info_input->priv_data_len;
		
	}else if(info_input->priv_data_buff == NULL && 
					info_input->priv_data_len == 0){//not opened,create it
					
		priv_open_data->resualt = PARAOPS_OPEN_FAIL;
		priv_open_data->real_space = 0;
	}else{
		priv_open_data->resualt = PARAOPS_OPEN_FAIL;
		priv_open_data->real_space = 0;
		UP_PANIC("PANIC : _do_para_open() : internal error\n");
	}

	//get data
	_send_data(info_input ,session_data ,sizeof(struct para_ops_open_data) + sizeof(struct domain_head));
	
	//modify status
	info_input->status_main = SESSION_STATUS_SUCCESS;
	info_input->status_sub = 0x00;
	UPDATE_OS_MEMSET(info_input->status_last_6_byte , 0 , sizeof(info_input->status_last_6_byte));
	
	return 0;
}



/*
*************************************************************************************************
*                                               FUNCTION
*
* Description: 
*				
* Arguments  : 
*				
* Returns    : 
*
* Notes      : 
*
*************************************************************************************************
*/
static s32 _do_para_close(struct total_info * info_input)
{
	if(info_input == NULL){
		UP_PANIC("PANIC : _do_para_close() : input == NULL\n");
		return -1;
	}

	if(info_input->priv_data_buff != NULL /*&& info_input->priv_data_len != 0 */){//already opened
		UPDATE_OS_FREE(info_input->priv_data_buff); 
		info_input->priv_data_buff = NULL;
		info_input->priv_data_len = 0;
	}else{
		UP_PANIC("PANIC : _do_para_close() : internal error\n");
	}

	//modify status
	info_input->status_main = SESSION_STATUS_SUCCESS;
	info_input->status_sub = 0x00;
	UPDATE_OS_MEMSET(info_input->status_last_6_byte , 0 , sizeof(info_input->status_last_6_byte));
	
	return 0;
}



/*
*************************************************************************************************
*                                               FUNCTION
*
* Description: 
*				
* Arguments  : 
*				
* Returns    : 
*
* Notes      : 
*
*************************************************************************************************
*/
static s32 _do_para_get(struct total_info * info_input)
{
	struct para_ops_get_para_cmd * priv_get_cmd = NULL; 

	struct session_cmd_template *  session_cmd = NULL;
	struct session_data_template * session_data = NULL;
	struct para_ops_get_para_status priv_get_status;
	
	if(info_input == NULL){
		UP_PANIC("PANIC : _do_para_get() : input == NULL\n");
		return -1;
	}
	
	UPDATE_OS_MEMSET(&priv_get_status , 0 ,sizeof(struct para_ops_get_para_status));
	
	session_cmd = (struct session_cmd_template *)(info_input->req.buf);
	priv_get_cmd = (struct para_ops_get_para_cmd *)(&(session_cmd->app_cmd));

	if(priv_get_cmd->want_len > ((32 * 1024) - sizeof(struct domain_head))){
		UP_PANIC("PANIC : _do_para_get() : get para too big = %x\n",
										priv_get_cmd->want_len);
	}	
		
	session_data = (struct session_data_template *)tx_temp_buff_32k;

	//set domain head
	session_data->domain_h.source_domain_addr = session_cmd->domain_h.dest_domain_addr;
	session_data->domain_h.dest_domain_addr = session_cmd->domain_h.source_domain_addr;
	session_data->domain_h.vers = session_cmd->domain_h.vers;	
	
	//都有效
	if(info_input->priv_data_buff != NULL || 
					info_input->priv_data_len != 0){
		u32 offset = priv_get_cmd->offset;	
		
		//copy data
		if(offset > info_input->priv_data_len){
			//fail,直接发送垃圾信息
			UP_PANIC("PANIC : _do_para_get() : offset too big =  %x\n",offset);
			//send data
			_send_data(info_input ,tx_temp_buff_32k ,priv_get_cmd->want_len + sizeof(struct domain_head));
			priv_get_status.real_len = 0;
			UPDATE_OS_MEMCPY((void *)(info_input->status_last_6_byte) , (void *)(&(priv_get_status.real_len )), 
											sizeof(priv_get_status.real_len));
		}else{
			
			u32 want_end = priv_get_cmd->offset + priv_get_cmd->want_len;
			u32 real_len = 0;
			if(want_end <= info_input->priv_data_len){
				//全部在内部
				UPDATE_OS_MEMCPY((void *)(session_data->data_buff), 
								 (void *)(info_input->priv_data_buff +  priv_get_cmd->offset),
								 priv_get_cmd->want_len);
				real_len = priv_get_cmd->want_len;
			}else{
				
				//部分在外面，所以后面得填充垃圾数据
				UPDATE_OS_MEMCPY((void *)(session_data->data_buff) , 
								(void *)(info_input->priv_data_buff +  priv_get_cmd->offset),
								info_input->priv_data_len - priv_get_cmd->offset);
				//后面的垃圾数据，就将原来的数据保留，

				real_len = info_input->priv_data_len - priv_get_cmd->offset;
			}
			
			//send data
			_send_data(info_input ,tx_temp_buff_32k ,priv_get_cmd->want_len + sizeof(struct domain_head));
			priv_get_status.real_len = real_len;
			UPDATE_OS_MEMCPY((void *)(info_input->status_last_6_byte ), 
							 (void *)(&(priv_get_status.real_len)) , 
							 sizeof(priv_get_status.real_len));

		}
		
	}else{
			UP_PANIC("PANIC : _do_para_get() : priv_data buff not opened or internal error\n");
			//send data
			_send_data(info_input ,tx_temp_buff_32k ,priv_get_cmd->want_len + sizeof(struct domain_head));
			priv_get_status.real_len = 0;
			UPDATE_OS_MEMCPY((void *)(info_input->status_last_6_byte) , 
						     (void *)(&(priv_get_status.real_len)) , 
						     sizeof(priv_get_status.real_len));
	}

	//modify status
	info_input->status_main = SESSION_STATUS_SUCCESS;
	info_input->status_sub = 0x01;

	return 0;
}


/*
*************************************************************************************************
*                                               FUNCTION
*
* Description: 
*				
* Arguments  : 
*				
* Returns    : 
*
* Notes      : 
*
*************************************************************************************************
*/
static s32 _do_para_set(struct total_info * info_input)
{
	struct para_ops_set_para_cmd * priv_set_cmd = NULL; 

	struct session_cmd_template *  session_cmd = NULL;
	struct session_data_template * session_data = NULL;
	struct para_ops_set_para_status priv_set_status;
	
	if(info_input == NULL){
		UP_PANIC("PANIC : _do_para_set() : input == NULL\n");
		return -1;
	}
	
	UPDATE_OS_MEMSET(&priv_set_status , 0 ,sizeof(struct para_ops_set_para_status));
	
	session_cmd = (struct session_cmd_template *)(info_input->req.buf);
	priv_set_cmd = (struct para_ops_set_para_cmd *)(&(session_cmd->app_cmd));

	if(priv_set_cmd->want_len > ((32 * 1024) - sizeof(struct domain_head))){
		UP_PANIC("PANIC : _do_para_set() : set para too big = %x\n",
										priv_set_cmd->want_len);
	}	
	
	session_data = (struct session_data_template *)rx_temp_buff_32k;

    //get data
	_get_data(info_input ,rx_temp_buff_32k ,priv_set_cmd->want_len + sizeof(struct domain_head));
			
	//都有效
	if(info_input->priv_data_buff != NULL && 
					info_input->priv_data_len != 0){
		u32 offset = priv_set_cmd->offset;
		
		//copy data
		if(offset > info_input->priv_data_len){
			//offset超过了范围，直接失败
			UP_PANIC("PANIC : _do_para_set() : offset too big =  %x\n",offset);
			//丢弃数据
			priv_set_status.real_len = 0;
			UPDATE_OS_MEMCPY(	(void *)(info_input->status_last_6_byte) ,
						 	 	(void *)(&(priv_set_status.real_len )), 
								sizeof(priv_set_status.real_len)	);
			//modify status
			info_input->status_main = SESSION_STATUS_SUCCESS;
			info_input->status_sub = PARAOPS_SET_PARA_SUB_FAIL;
			return 0;
			
		}else{
			//写入有效部分的数据
			u32 want_end = priv_set_cmd->offset + priv_set_cmd->want_len;
			u32 real_len = 0;			

			if(want_end <= info_input->priv_data_len){
				//全部在内部
				UPDATE_OS_MEMCPY((void *)(info_input->priv_data_buff +  priv_set_cmd->offset),
											(void *)(session_data->data_buff) , 
											priv_set_cmd->want_len);
				real_len = priv_set_cmd->want_len;
			}else{				
				//部分在外面，所以后面得填充垃圾数据
				UPDATE_OS_MEMCPY( (void *)(info_input->priv_data_buff +  priv_set_cmd->offset),
											(void *)(session_data->data_buff) ,
											info_input->priv_data_len - priv_set_cmd->offset);
				//后面的垃圾数据，就将原来的数据保留，

				real_len = info_input->priv_data_len - priv_set_cmd->offset;
			}
			
			priv_set_status.real_len = real_len;
			UPDATE_OS_MEMCPY((void *)(info_input->status_last_6_byte) , 
							 (void *)(&(priv_set_status.real_len)) , 
							 sizeof(priv_set_status.real_len));
			//modify status
			info_input->status_main = SESSION_STATUS_SUCCESS;
			info_input->status_sub = PARAOPS_SET_PARA_SUB_SUCCESS;
			
			return 0;
		}
		
	}else{
		//offset超过了范围，直接失败

		//丢弃数据
		priv_set_status.real_len = 0;
		UPDATE_OS_MEMCPY((void *)(info_input->status_last_6_byte) , 
						 (void *)(&(priv_set_status.real_len) ), 
						 sizeof(priv_set_status.real_len));
		//modify status
		info_input->status_main = SESSION_STATUS_SUCCESS;
		info_input->status_sub = PARAOPS_SET_PARA_SUB_FAIL;

		return 0;
	}
}


/*
*************************************************************************************************
*                                               FUNCTION
*
* Description: 
*				
* Arguments  : 
*				
* Returns    : 
*
* Notes      : 
*
*************************************************************************************************
*/
static s32 _do_is_ready(struct total_info * info_input)
{
	struct session_cmd_template 	*  session_cmd = NULL;
	struct session_data_template 	*  session_data = NULL;
	struct session_is_ready_data 	*  is_ready_data = NULL ;
	
	if(info_input == NULL){
		UP_PANIC("PANIC : _do_is_ready() : input == NULL\n");
		return -1;
	}
	
	session_cmd = (struct session_cmd_template *)(info_input->req.buf);
	session_data = (struct session_data_template *)tx_temp_buff_32k;
	session_data->domain_h.source_domain_addr 	= session_cmd->domain_h.dest_domain_addr;
	session_data->domain_h.dest_domain_addr 	= session_cmd->domain_h.source_domain_addr;
	session_data->domain_h.vers 				= session_cmd->domain_h.vers;

	is_ready_data = (struct session_is_ready_data *)(session_data->data_buff);
	is_ready_data->is_ready = IS_READY_TRUE;
	is_ready_data->retry_times = 0;
	is_ready_data->enquire_interval = 100;

	//send data
	_send_data(info_input , session_data , sizeof(struct session_is_ready_data) + sizeof(struct domain_head));


	//modify status
	info_input->status_main = SESSION_STATUS_SUCCESS;
	info_input->status_sub = 0x00;
	UPDATE_OS_MEMSET(info_input->status_last_6_byte , 0 , sizeof(info_input->status_last_6_byte));
	
	return 0;
}

/*
*************************************************************************************************
*                                               FUNCTION
*
* Description: 
*				
* Arguments  : 
*				
* Returns    : 
*
* Notes      : 
*
*************************************************************************************************
*/
static s32 do_para_ops(struct total_info * info_input)
{
	struct session_cmd_template *  session_cmd = NULL;
	s32 ret = 0;
	
	if(info_input == NULL){
		UP_PANIC("PANIC : do_para_ops() : input == NULL\n");
		return -1;;
	}

	session_cmd = (struct session_cmd_template *)(info_input->req.buf);

	switch(session_cmd->app_cmd.sub_cmd){
		case PARA_OPS_CREATE:
		{
			ret = _do_para_create( info_input);
		}
		break;

		case PARA_OPS_OPEN:
		{
			ret = _do_para_open( info_input);
		}
		break;

		case PARA_OPS_GET_PARA:
		{
			ret = _do_para_get( info_input);
		}
		break;

		case PARA_OPS_SET_PARA:
		{
			ret = _do_para_set( info_input);
		}
		break;

		case PARA_OPS_CLOSE:
		{
			ret = _do_para_close( info_input);
		}
		break;

		default:
		{
			UP_PANIC("PANIC : para ops sub cmd = %x ,not support now\n",
							session_cmd->app_cmd.sub_cmd);
		}
		break;
	};
	
	return ret ;
}


s32  do_get_cmd_set(struct total_info * info_input)
{
	struct session_cmd_template 	*  session_cmd 		= NULL;
	struct session_data_template 	*  session_data 	= NULL;
    session_get_cmd_set_data_t      *  get_cmd_set_data = NULL;

    //
	session_cmd = (struct session_cmd_template *)(info_input->req.buf);
	session_data = (struct session_data_template *)tx_temp_buff_32k;

	//
	session_data->domain_h.source_domain_addr 	= session_cmd->domain_h.dest_domain_addr;
	session_data->domain_h.dest_domain_addr 	= session_cmd->domain_h.source_domain_addr;
	session_data->domain_h.vers 				= session_cmd->domain_h.vers;

    //
    get_cmd_set_data  = (session_get_cmd_set_data_t *)(session_data->data_buff);
	get_cmd_set_data ->cmd_set_vers = SESSION_VERSION;

    //
	_send_data(info_input , session_data , sizeof(session_get_cmd_set_data_t) + sizeof(struct domain_head));

	//
	info_input->status_main = SESSION_STATUS_SUCCESS;
	info_input->status_sub = 0x00;
	UPDATE_OS_MEMSET(info_input->status_last_6_byte , 0 , sizeof(info_input->status_last_6_byte));

    return 0;
}


/*
*************************************************************************************************
*                                               FUNCTION
*
* Description: 
*				获得命令，用32k的buff来接命令
* Arguments  : 
*				
* Returns    : 
*
* Notes      : 
*
*************************************************************************************************
*/
static s32 get_total_cmd(struct total_info * info)
{
	struct usbd_req *  req = NULL;
	
	if(info == NULL){
		UP_PANIC("PANIC : get_session_cmd() : input == NULL\n");
		return -1;
	}
	
	req = &(info->req);
	
	//初始化临时req，
	UPDATE_OS_MEMSET(req , 0 , sizeof(struct usbd_req));
	UPDATE_OS_MEMSET(cmd_temp_buff , 0 , cmd_buff_len);
	
	req->buf 				= cmd_temp_buff;
	req->transfer_length 	= cmd_buff_len;	//但实际上可以小于这个
	req->direction 			= USBD_TO_LL;
	req->status 			= USBD_DOMAIN_STATE_UNSETTLED;
	req->complete 			= _req_complete;
	req->context 			= (void *)info;
	
	//发送该req
	info->req_busy = 1;
	llp_start_trans(req);
	
	//等待接收完成
	_sleep_session_thread();

	//print_app_cmd_template((struct app_cmd_template *)(req->buf));

	//--FIXME--这里需要加强
	if(req->status != USBD_DOMAIN_STATE_OK){
		UP_PANIC("PANIC : domain_rx_thread() ,req ,fail\n");
	}

	return 0;
}


/*
*************************************************************************************************
*                                               FUNCTION
*
* Description: 
*				
* Arguments  : 
*				
* Returns    : 
*
* Notes      : 
*
*************************************************************************************************
*/
static s32 _get_data(struct total_info * info,void * buff ,u32 buff_len)
{
	struct usbd_req *  req = NULL;
	if(info == NULL){
		UP_PANIC("PANIC : _get_data() : input == NULL\n");
		return -1;
	}
	
	req = &(info->req);
	
	//往下层发送请求，准备接受数据
	UPDATE_OS_MEMSET(req , 0 , sizeof(struct usbd_req));
	req->buf 				= buff;
	req->complete 			= _req_complete;
	req->direction 			= USBD_TO_LL;
	req->status 			= USBD_DOMAIN_STATE_UNSETTLED;
	req->transfer_length 	= buff_len;
	req->context 			= (void *)info;
	
	//发送该req
	info->req_busy = 1;
	llp_start_trans(req);
	//等待接收完成
	_sleep_session_thread();

	//--FIXME--这里需要加强
	if(req->status != USBD_DOMAIN_STATE_OK){
		UP_PANIC("PANIC : _get_data() ,req ,fail\n");
	}

	return 0;
}

/*
*************************************************************************************************
*                                               FUNCTION
*
* Description: 
*				
* Arguments  : 
*				
* Returns    : 
*
* Notes      : 
*
*************************************************************************************************
*/
static s32 _send_data(struct total_info * info,void * buff ,u32 buff_len)
{
	struct usbd_req *  req = NULL;
	if(info == NULL){
		UP_PANIC("PANIC : _send_data() : input == NULL\n");
		return -1;
	}

	req = &(info->req);
	
	//往下层发送请求，准备接受数据
	UPDATE_OS_MEMSET(req , 0 , sizeof(struct usbd_req));
	req->buf 				= buff;
	req->complete 			= _req_complete;
	req->direction 			= LL_TO_USBD;
	req->status 			= USBD_DOMAIN_STATE_UNSETTLED;
	req->transfer_length 	= buff_len;
	req->context 			= (void *)info;
	
	//发送该req
	info->req_busy = 1;
	llp_start_trans(req);
	
	//等待接收完成
	_sleep_session_thread();

	//--FIXME--这里需要加强
	if(req->status != USBD_DOMAIN_STATE_OK){
		UP_PANIC("PANIC : _send_data() ,req ,fail\n");
	}
	
	return 0;
}
/*
*************************************************************************************************
*                                               FUNCTION
*
* Description: 
*				
* Arguments  : 
*				
* Returns    : 
*
* Notes      : 
*
*************************************************************************************************
*/
static s32 send_total_status(struct total_info * info, u16 status ,u16 sub_status)
{

	struct domain_head * d_head = NULL;

	if(info == NULL){
		UP_PANIC("PANIC : send_total_status() : input == NULL\n");
		return -1;
	}
	d_head = (struct domain_head * )(info->req.buf);


	if(d_head->dest_domain_addr == DOMAIN_ADDR_SESSION){
		struct session_status_template session_status;
		
		//上面的做法是错误的，因为该buff已经被数据阶段改变了。
		struct session_cmd_template * session_cmd = (struct session_cmd_template * )(cmd_temp_buff);
		
		UPDATE_OS_MEMSET(&session_status, 0, sizeof(struct session_status_template ));
		session_status.domain_h.dest_domain_addr = d_head->source_domain_addr;
		session_status.domain_h.source_domain_addr = d_head->dest_domain_addr;
		session_status.domain_h.vers = d_head->vers;

		session_status.app_status.status = status;
		session_status.app_status.tag = session_cmd->app_cmd.tag;
		session_status.app_status.sub = sub_status;
		
		//fill last 6 byte
		UPDATE_OS_MEMCPY((void *)(session_status.app_status.reserved), 
						(void *)(info->status_last_6_byte),sizeof(info->status_last_6_byte));

		//print_app_status_template(&(session_status.app_status));

		return _send_data(info , &session_status ,sizeof(struct session_status_template));
		
	}else if(d_head->dest_domain_addr == DOMAIN_ADDR_UPDATE){
		struct update_status_template update_status;
		struct update_cmd_template * update_cmd = (struct update_cmd_template * )(cmd_temp_buff);
		
		UPDATE_OS_MEMSET(&update_status , 0 ,sizeof(struct update_status_template));
		update_status.domain_h.dest_domain_addr = d_head->source_domain_addr;
		update_status.domain_h.source_domain_addr = d_head->dest_domain_addr;
		update_status.domain_h.vers = d_head->vers;

		update_status.update_tl_h.src_ep = update_cmd->update_tl_h.dest_ep;
		update_status.update_tl_h.dest_ep = update_cmd->update_tl_h.src_ep;
		update_status.update_tl_h.vers = update_cmd->update_tl_h.vers;

		update_status.app_status.status = status;
		update_status.app_status.tag = update_cmd->app_cmd.tag;
		update_status.app_status.sub = sub_status;

		//fill last 6 byte
		UPDATE_OS_MEMCPY((void *)(update_status.app_status.reserved), 
						(void *)(info->status_last_6_byte),sizeof(info->status_last_6_byte));

		return _send_data(info , &update_status ,sizeof(struct update_status_template));
		
	}else{
		UP_PANIC("PANIC : send_total_status() : domain nr = %x ,not support now\n",
															d_head->dest_domain_addr);
		return -1;
	}
	
}

/*
*************************************************************************************************
*                                               FUNCTION
*
* Description: 
*				
* Arguments  : 
*				
* Returns    : 
*
* Notes      : 
*
*************************************************************************************************
*/
static s32 do_session_cmd(struct total_info * info_input)
{
	struct session_cmd_template * session_cmd = NULL;
	if(info_input == NULL){
		UP_PANIC("PANIC : do_session_cmd() : input == NULL\n");
		return -1;
	}
	
	session_cmd = (struct session_cmd_template *)(info_input->req.buf);
	
	switch(session_cmd->app_cmd.main_cmd){
		case SESSION_CMD_GET_INFO:
		{
			_do_get_info(info_input);
		}
		break;
		
		case SESSION_CMD_PLUG_IN:
		{
			_do_plug_in(info_input);
		}
		break;
		
		case SESSION_CMD_PLUG_OUT:
		{
			_do_plug_out(info_input);
		}
		break;
		
		case SESSION_CMD_PARA_OPS:
		{
			do_para_ops(info_input);
		}
		break;
		
		case SESSION_CMD_IS_READY:
		{
			_do_is_ready(info_input);
		}
		break;

		case SESSION_CMD_GET_CMD_SET:
		{
			do_get_cmd_set(info_input);
		}
		break;

		default :
		{
			UP_PANIC("PANIC : do_session_cmd() : this cmd not support\n");
			UP_PANIC("PANIC : do_session_cmd() : main_cmd = 0x%x\n", session_cmd->app_cmd.main_cmd);
			return -1;
		}
	
	}

	return 0;	
}

s32 _do_spm_sub_open(struct total_info * info_input, spm_variable_t *spm_para)
{
	struct update_cmd_template 	* update_cmd = NULL;
	struct spm_sub_open_data 	* sub_open_data = NULL;
	struct update_data_template * update_data = NULL;
	__dev_blkinfo_t  			dev_info;
	s32 						ret = 0;

	if(info_input == NULL){
		UP_PANIC("PANIC : _do_spm_ops() : input == NULL\n");
		return -1;
	}

	update_cmd = (struct update_cmd_template *)(info_input->req.buf);

	update_data = (struct update_data_template *)tx_temp_buff_32k;
	sub_open_data = (struct spm_sub_open_data *)(update_data->data_buff);

	UPDATE_OS_MEMSET(sub_open_data ,0 ,sizeof(struct spm_sub_open_data));

	//填充domain
	update_data->domain_h.source_domain_addr = update_cmd->domain_h.dest_domain_addr;
	update_data->domain_h.dest_domain_addr = update_cmd->domain_h.source_domain_addr;
	update_data->domain_h.vers = update_cmd->domain_h.vers;

	//填充update tl head
	update_data->update_tl_h.src_ep = update_cmd->update_tl_h.dest_ep;
	update_data->update_tl_h.dest_ep = update_cmd->update_tl_h.src_ep;
	update_data->update_tl_h.vers = update_cmd->update_tl_h.vers;

    spm_para->spm_handle = eLIBs_fopen("b:\\SPM\\SPM1", "r");
	if(spm_para->spm_handle == NULL){
		UP_PANIC("ERR: update spm eLIBs_fopen failed\n");
		goto spm_open_err;
	}

	ret = eLIBs_fioctrl(spm_para->spm_handle, DEV_CMD_GET_INFO, 0, &dev_info);
	if(ret != 0){
		UP_PANIC("ERR: update spm eLIBs_fioctrl failed\n");
		goto spm_open_err;
	}

	spm_para->spm_size 	= dev_info.partsize;
	
	sub_open_data->spm_len = (spm_para->spm_size) << 9;
	sub_open_data->version = 0x10;    //update的spm协议的版本

	//发送
	_send_data(info_input , update_data, sizeof(struct domain_head) + 
										sizeof(struct update_tl_head) +
										sizeof(struct spm_sub_open_data));

	//modify status
	info_input->status_main = SESSION_STATUS_SUCCESS;
	info_input->status_sub = 0x00;	

	return 0;
	
spm_open_err:
	//发送垃圾数据
	_send_data(info_input , update_data, sizeof(struct domain_head) + 
										sizeof(struct update_tl_head) +
										sizeof(struct spm_sub_open_data));

	//modify status
	info_input->status_main = SESSION_STATUS_FAIL;
	info_input->status_sub = 0x00;	

	return 0;
}

s32 _do_spm_sub_read(struct total_info * info_input, spm_variable_t *spm_para)
{
	struct update_cmd_template 	* update_cmd = NULL;
	struct spm_sub_read_cmd 	* sub_read_cmd = NULL;
	struct spm_sub_read_status 	sub_read_status;
	struct update_data_template * update_data = NULL;

	s32 	ret = 0;
	u32		once_read = 0; 			//块为单位

//    UP_INFO("_do_spm_sub_read: --1--\n");

	if(info_input == NULL){
		UP_PANIC("PANIC : _do_spm_sub_read() : input == NULL\n");
		return -1;
	}

	update_cmd = (struct update_cmd_template *)(info_input->req.buf);
	update_data = (struct update_data_template *)tx_temp_buff_32k;

	//填充domain
	update_data->domain_h.source_domain_addr = update_cmd->domain_h.dest_domain_addr;
	update_data->domain_h.dest_domain_addr = update_cmd->domain_h.source_domain_addr;
	update_data->domain_h.vers = update_cmd->domain_h.vers;

	//填充update tl head
	update_data->update_tl_h.src_ep = update_cmd->update_tl_h.dest_ep;
	update_data->update_tl_h.dest_ep = update_cmd->update_tl_h.src_ep;
	update_data->update_tl_h.vers = update_cmd->update_tl_h.vers;

	//从spm设备哪里继续读取，将数据存放到sub_read_data开始的(32k -16 -16 空间内)
	//--fixme---;	//需要填写具体的代码
	sub_read_cmd = (struct spm_sub_read_cmd *)(&(update_cmd->app_cmd));
/*
	UP_PANIC("_do_spm_sub_read, sub_read_cmd->offset=0x%x, sub_read_cmd->this_len=0x%x\n",
			     sub_read_cmd->offset, sub_read_cmd->this_len);
*/

	if(((sub_read_cmd->offset + sub_read_cmd->this_len) > (16 * 1024 * 1024)) 
		|| (sub_read_cmd->this_len > UPDATE_DATA_LEN)){
		UP_PANIC("WRN: _do_spm_sub_read, spm_para->offset=0x%x, sub_read_cmd->this_len=0x%x\n",
			     sub_read_cmd->offset, sub_read_cmd->this_len);
	}

	{
		u32 blk_start_nr 	= (sub_read_cmd->offset >> 9);		//起始扇区
		u32 blk_end_nr 		= 0;								//
		u32 blk_total_len 	= 0;       	//扇区大小
		u8 * blk_buff 		= NULL;
		u32  page 			= 34;

		u32 blk_byte_offset = 0;

		blk_buff = UPDATE_OS_PAGE_MALLOC(page);
		if(blk_buff == NULL){
			UP_PANIC("PANIC : _do_spm_sub_read() : UPDATE_OS_PAGE_MALLOC failed\n");
			goto spm_read_err;
		}

	
	    once_read = min(sub_read_cmd->this_len, UPDATE_DATA_LEN);
	    once_read = min(once_read, ((spm_para->spm_size << 9) - sub_read_cmd->offset));


		if(((sub_read_cmd->offset + sub_read_cmd->this_len) % 512) == 0){
			blk_end_nr = ((sub_read_cmd->offset + once_read) >> 9);
		}else{
			blk_end_nr = ((sub_read_cmd->offset + once_read) >> 9) + 1;
		}

		blk_total_len = blk_end_nr - blk_start_nr;
/*
		UP_INFO("sub_read_cmd->offse 	= 0x%x\n", sub_read_cmd->offset);
		UP_INFO("sub_read_cmd->this_len = 0x%x\n", sub_read_cmd->this_len);
		UP_INFO("blk_start_nr 	= 0x%x\n", blk_start_nr);
		UP_INFO("blk_end_nr 	= 0x%x\n", blk_end_nr);
		UP_INFO("blk_total_len 	= 0x%x\n", blk_total_len);
*/
//		UP_INFO("_do_spm_sub_read: eLIBs_fread start\n");
		ret = eLIBs_fread((void *)blk_buff, blk_start_nr, blk_total_len, spm_para->spm_handle);
		if(ret != blk_total_len){
			UP_PANIC("PANIC : _do_spm_sub_read() : spm eLIBs_fread failed, want=0x%x, real=0x%x\n", 
				      ret, blk_total_len);
			UPDATE_OS_PAGE_FREE(blk_buff, page);
			once_read = ret;
			goto spm_read_err;
		}
//		UP_INFO("_do_spm_sub_read: eLIBs_fread end\n");

/*
		UP_INFO("INFO : _do_spm_sub_read() : want=0x%x, real=0x%x\n", 
				      ret, blk_total_len);
*/		
		blk_byte_offset = sub_read_cmd->offset % 512;
		
		UPDATE_OS_MEMCPY((void *)update_data->data_buff,
						blk_buff + blk_byte_offset,
						once_read);
		
		UPDATE_OS_PAGE_FREE(blk_buff, page);
	}


	//发送
	_send_data(info_input , update_data, sizeof(struct domain_head) + 
										sizeof(struct update_tl_head) +
										sub_read_cmd->this_len);

	UPDATE_OS_MEMSET(&sub_read_status , 0, sizeof(struct spm_sub_read_status));
	sub_read_status.real_read = once_read;	//--fixme--//汇报实际读取的长度
	UPDATE_OS_MEMCPY((void *)(info_input->status_last_6_byte) , 
					 (void *)(&(sub_read_status.real_read )), 
					 sizeof(sub_read_status.real_read));

	//modify status
	info_input->status_main = SESSION_STATUS_SUCCESS;
	info_input->status_sub = 0x00;

//	UP_INFO("_do_spm_sub_read: --2--\n");

	return 0;
	
spm_read_err:
	//发送垃圾数据
	_send_data(info_input , update_data, sizeof(struct domain_head) + 
										sizeof(struct update_tl_head) +
										sub_read_cmd->this_len);

	UPDATE_OS_MEMSET(&sub_read_status , 0, sizeof(struct spm_sub_read_status));
	sub_read_status.real_read = once_read;	//--fixme--//汇报实际读取的长度
	UPDATE_OS_MEMCPY((void *)(info_input->status_last_6_byte) , 
					 (void *)(&(sub_read_status.real_read )), 
					 sizeof(sub_read_status.real_read));
	
	//modify status
	info_input->status_main = SESSION_STATUS_SUCCESS;
	info_input->status_sub = 0x00;

	UP_INFO("_do_spm_sub_read: --3--\n");

	return -1;
}

s32 _do_spm_sub_close(struct total_info * info_input, spm_variable_t *spm_para)
{
    s32 ret = 0;
	
	if(info_input == NULL){
		UP_PANIC("PANIC : _do_spm_sub_close() : input == NULL\n");
		return -1;
	}
	
	UPDATE_OS_MEMSET(info_input->status_last_6_byte , 0 , 
											sizeof(info_input->status_last_6_byte));
	//modify status
	info_input->status_main = SESSION_STATUS_SUCCESS;
	info_input->status_sub = 0x00;

	ret = eLIBs_fclose(spm_para->spm_handle);
	if(ret != 0){
		UP_PANIC("PANIC : _do_spm_sub_close() : spm eLIBs_fclose failed\n");
		goto spm_close_err;
	}

	spm_para->spm_handle = NULL;

	return 0;
	
spm_close_err:
	//modify status
	info_input->status_main = SESSION_STATUS_SUCCESS;
	info_input->status_sub = 0x00;

	return -1;
}

s32 _do_update_verify(struct total_info * info_input)
{
	struct update_cmd_template * update_cmd = NULL;
	struct up_cmn_verify_data * verify_data = NULL;
	struct update_data_template * update_data = NULL;
	u32 data_len = 0;
	
	if(info_input == NULL){
		UP_PANIC("PANIC : _do_update_verify() : input == NULL\n");
		return -1;
	}

	update_cmd = (struct update_cmd_template *)(info_input->req.buf);

	data_len = sizeof(struct domain_head ) + 
							sizeof(struct update_tl_head) +
							sizeof(struct up_cmn_verify_data);

	update_data = (struct update_data_template *)tx_temp_buff_32k;
	verify_data = (struct up_cmn_verify_data *)(update_data->data_buff);

	UPDATE_OS_MEMSET(update_data , 0 ,data_len);
	
	//填充domain
	update_data->domain_h.source_domain_addr = update_cmd->domain_h.dest_domain_addr;
	update_data->domain_h.dest_domain_addr = update_cmd->domain_h.source_domain_addr;
	update_data->domain_h.vers = update_cmd->domain_h.vers;
	//填充update tl head
	update_data->update_tl_h.src_ep = update_cmd->update_tl_h.dest_ep;
	update_data->update_tl_h.dest_ep = update_cmd->update_tl_h.src_ep;
	update_data->update_tl_h.vers = update_cmd->update_tl_h.vers;

	verify_data->magic[0] = (u8)UPDATE_MAGIC_00;
	verify_data->magic[1] = (u8)UPDATE_MAGIC_01;
	verify_data->magic[2] = (u8)UPDATE_MAGIC_02;
	verify_data->magic[3] = (u8)UPDATE_MAGIC_03;
	verify_data->magic[4] = (u8)UPDATE_MAGIC_04;
	verify_data->magic[5] = (u8)UPDATE_MAGIC_05;
	verify_data->magic[6] = (u8)UPDATE_MAGIC_06;
	verify_data->magic[7] = (u8)UPDATE_MAGIC_07;
	verify_data->magic[8] = (u8)UPDATE_MAGIC_08;
	verify_data->magic[9] = (u8)UPDATE_MAGIC_09;
	
	verify_data->cur_mode = UPDATE_CUR_MODE_IDLE;
	verify_data->version  = UPDATE_VERSION;
	
	//发送
	_send_data(info_input , update_data, sizeof(struct domain_head) + 
										sizeof(struct update_tl_head) +
										sizeof(struct up_cmn_verify_data));

	//
	UPDATE_OS_MEMSET(info_input->status_last_6_byte ,0,sizeof(info_input->status_last_6_byte));

	//modify status
	info_input->status_main = SESSION_STATUS_SUCCESS;
	info_input->status_sub = 0x00;

	return 0;
	
}


s32 _do_update_set_mode(struct total_info * info_input)
{
	struct update_cmd_template * update_cmd = NULL;	
	struct update_data_template * update_data = NULL;
	
	struct up_cmn_setmode_cmd * setmode_cmd = NULL;
	struct up_cmn_setmode_data * setmode_data = NULL;

	u32 data_len = 0;

	if(info_input == NULL){
		UP_PANIC("PANIC : _do_update_set_mode() : input == NULL\n");
		return -1;
	}

	
	data_len = sizeof(struct domain_head ) + 
							sizeof(struct update_tl_head) +
							sizeof(struct up_cmn_setmode_data);

	update_cmd = (struct update_cmd_template *)(info_input->req.buf);
	setmode_cmd = (struct up_cmn_setmode_cmd *)(&(update_cmd->app_cmd));

	update_data = (struct update_data_template *)tx_temp_buff_32k;
	setmode_data = (struct up_cmn_setmode_data *)(update_data->data_buff);
	UPDATE_OS_MEMSET(update_data , 0 , data_len);

	//填充domain
	update_data->domain_h.source_domain_addr = update_cmd->domain_h.dest_domain_addr;
	update_data->domain_h.dest_domain_addr = update_cmd->domain_h.source_domain_addr;
	update_data->domain_h.vers = update_cmd->domain_h.vers;
	//填充update tl head
	update_data->update_tl_h.src_ep = update_cmd->update_tl_h.dest_ep;
	update_data->update_tl_h.dest_ep = update_cmd->update_tl_h.src_ep;
	update_data->update_tl_h.vers = update_cmd->update_tl_h.vers;

    if(setmode_cmd->setmode == UPDATE_CUR_MODE_RESTORE){
		setmode_data->is_support = UPDATE_SET_MODE_SUPPORT_TURE;
	}else{
		setmode_data->is_support = UPDATE_SET_MODE_SUPPORT_FALSE;
	}
	
	
	//发送
	_send_data(info_input, update_data, sizeof(struct domain_head) + 
										sizeof(struct update_tl_head) +
										sizeof(struct up_cmn_setmode_data));

	//
	UPDATE_OS_MEMSET(info_input->status_last_6_byte ,0,sizeof(info_input->status_last_6_byte));

	//modify status
	info_input->status_main = SESSION_STATUS_SUCCESS;
	info_input->status_sub = 0x00;
	
	return 0;	
}

s32 _do_spm_ops(struct total_info * info_input)
{
	struct update_cmd_template 	* update_cmd = NULL;
	spm_variable_t   			* spm_para = &spm_parameter;

	s32 ret = 0;
	
	if(info_input == NULL){
		UP_PANIC("PANIC : _do_spm_ops() : input == NULL\n");
		return -1;
	}

	update_cmd = (struct update_cmd_template *)(info_input->req.buf);
	switch(update_cmd->app_cmd.sub_cmd){
		case APP_CMD_SPM_SUB_OPEN:
		{
			ret = _do_spm_sub_open(info_input, spm_para);
		}
		break;
		
		case APP_CMD_SPM_SUB_READ:
		{
			ret = _do_spm_sub_read(info_input, spm_para);
		}
		break;
		
		case APP_CMD_SPM_SUB_CLOSE:
		{
			ret = _do_spm_sub_close(info_input, spm_para);
		}
		break;
		
		default:
		{
			UP_PANIC("PANIC : _do_spm_ops() : sub cmd = %x ,not support now\n",
								update_cmd->app_cmd.sub_cmd);
		}
		break;
	};

	return ret;
}

/*
*******************************************************************************
*                     update_watch_dog
*
* Description:
*    void
*
* Parameters:
*    void
* 
* Return value:
*    void
*
* note:
*    void
*
*******************************************************************************
*/
s32  update_watch_dog(void)
{
    UP_INFO("[usb update]: system reset\n");

    esKSRV_Reset();

	return 0;
}

/*
*******************************************************************************
*                     update_nand_flush
*
* Description:
*    void
*
* Parameters:
*    void
* 
* Return value:
*    void
*
* note:
*    void
*
*******************************************************************************
*/
s32  update_nand_flush(void)
{
    ES_FILE  *fp 	= NULL;
	u32 	 i 		= 0;
	u8 		 buff[1024];

	UP_INFO("update_nand_flush: eLIBs_fopen start\n");

    fp = eLIBs_fopen("d:\\x.txt", "w+");
	if(fp == NULL){
		UP_PANIC("PANIC : update_destroy_eops, eLIBs_fopen x.txt failed\n");
		return -1;
	}
	
	UP_INFO("update_nand_flush: eLIBs_fwrite start\n");

	for(i = 0; i < 32; i++){
		eLIBs_fwrite(buff, 1024, 1, fp);
	}
	
	UP_INFO("update_nand_flush: eLIBs_fclose start\n");

	eLIBs_fclose(fp);
	
	UP_INFO("update_nand_flush: eLIBs_fclose end\n");

	return 0;
}
#if 0
/*
*******************************************************************************
*                     FunctionName
*
* Description:
*    void
*
* Parameters:
*    void
* 
* Return value:
*    void
*
* note:
*    void
*
*******************************************************************************
*/
static __s32 copy_file(char *Source, char *Destination)
{
    ES_FILE *Sourcefp   = NULL;
    ES_FILE *Destfp     = NULL;
    __u8    *buffer     = NULL;
    __u32   buffer_len  = 0;
    __u32   read_len    = 0;
    __u32   write_len   = 0;
    __u32   total_len   = 0;
    __u32   finish      = 0;
    __s32   ret         = 0;

    /* open source file */
    Sourcefp = eLIBs_fopen(Source, "rb");
    if(Sourcefp == NULL){
        UP_PANIC("ERR: open file(%s) failed\n", Source);
        ret = -1;
        goto error;
    }

    /* create destination file */
    Destfp = eLIBs_fopen(Destination, "wb+");
    if(Destfp == NULL){
        UP_PANIC("ERR: Create file(%s) failed\n", Destination);
        ret = -1;
        goto error;
    }

    buffer_len = (32 * 1024);
    buffer = (__u8 *)UPDATE_OS_PAGE_MALLOC(32);
    if(buffer == NULL){
        UP_PANIC("ERR: UPDATE_OS_PAGE_MALLOC failed\n");
        ret = -1;
        goto error;
    }

    while(1){
        /* read data from source file */
        read_len = eLIBs_fread(buffer, 1, buffer_len, Sourcefp);
        if(read_len < buffer_len){
            finish = 1;     /* file end */
        }

        write_len = eLIBs_fwrite(buffer, 1, read_len, Destfp);
        if(write_len < read_len){
            UP_PANIC("ERR:write file failed, want_len = %d, real_len = %d\n", read_len, write_len);
            finish = 1;
            ret = -1;
        }

        total_len += read_len;

        if(finish){
            UP_INFO("[usb update]: file len is %d\n", total_len);
            break;
        }
    }

error:
    if(Sourcefp){
        eLIBs_fclose(Sourcefp);
        Sourcefp = NULL;
    }

    if(Destfp){
        eLIBs_fclose(Destfp);
        Destfp = NULL;
    }

    if(buffer){
        UPDATE_OS_PAGE_FREE(buffer, 32);
        buffer = NULL;
    }

    return ret;
}
#endif
s32  update_destroy_eops(void)
{
    ES_FILE *hFile;
    
    //open NOR access device node
    hFile = eLIBs_fopen("b:\\STORAGE\\SPINOR", "rb");
    if (hFile == NULL)
    {
        __wrn("open NOR access device node failed\n");
        return -1;
    }
    
    //erase block 0
    eLIBs_fioctrl(hFile, DEV_IOC_USR_BLK_ERASE, 0, NULL);
    
    eLIBs_fclose(hFile);
    
    eLIBs_printf("destroy melis successed\n");

	return 0;
}
s32  update_destroy_eops_sdio(unsigned char sdc_num) {
	
    ES_FILE *hFile;
	char dev_name[64] = {0};
    __blk_dev_rw_attr_t psdmmc_para = {16,1,NULL,0};
	__u32 real_num = 0, retry = 3;

	//prepare memory for 512bytes '0';
    psdmmc_para.buf = (__blk_dev_rw_attr_t *)esMEMS_Balloc(512);
	if(NULL == psdmmc_para.buf)
	{
		eLIBs_printf("\ndestoried sdio epos failed!\n");
	}
	else
	{
		eLIBs_printf("psdmmc_para.buf = 0x%X\n", psdmmc_para.buf);
		UPDATE_OS_MEMSET(psdmmc_para.buf, 0, 512);
	}

	eLIBs_sprintf(dev_name, "b:\\STORAGE\\MMC%d", sdc_num);
    //open emmc access device handle
    hFile = eLIBs_fopen(dev_name, "rb");
    if (hFile == NULL)
    {
        __wrn("open NOR access device node failed\n");
        return -1;
    }

	//clean 16th block with 3 times repeatries
	retry = 3;
	do
	{
	    //erase block 0
	    real_num = eLIBs_fioctrl(hFile, DEV_IOC_USR_PHY_WRITE, 0, (void*)&psdmmc_para);
	    if(real_num == psdmmc_para.cnt)
	    {
	    	break;
	    }
	    eLIBs_printf("the %d times failed\n",4 - retry);
	    esKRNL_TimeDly(2);
	}while(retry--);

    eLIBs_fclose(hFile);

    eLIBs_printf("destroy melis successed\n");

	return 0;
}

static void update_reset_epos(void)
{
	s32  cpu_sr = 0;
    u32  reg_temp = 0;
    __hdle usbc_hdle = 0;
    int storage_type = 3;

	esCFG_GetKeyValue("target", "storage_type", &storage_type, 1);

	//这里仅仅是为了处理cpu_sr没人使用而造成的warning
	reg_temp = cpu_sr;
	reg_temp = 200;
	esKRNL_TimeDly(reg_temp);
	
	usbc_hdle = GetUsbCtrollerHdle();
	USBC_Dev_ConectSwitch(usbc_hdle, 0);

	//--<1>--破坏系统
	switch(storage_type) {
		case 3:
			update_destroy_eops();  //20190927
			break;
		case 6:
			update_destroy_eops_sdio(1);
			break;
		case 2:
			update_destroy_eops_sdio(0);
			break;
		default:
			eLIBs_printf("unknow storage type,please check in!");
			break;
	}

	//--<2>--关中断
    ENTER_CRITICAL(cpu_sr);

	//--<3>--开狗
	update_watch_dog();	

	while(1);
}

s32 _do_restore(struct total_info * info_input)
{
	struct update_cmd_template 	* update_cmd = NULL;
	struct restore_simple_data 	* simple_data = NULL;
	struct update_data_template * update_data = NULL;

	u32 data_len = sizeof(struct domain_head ) + 
							sizeof(struct update_tl_head) +
							sizeof(struct restore_simple_data);

	if(info_input == NULL){
		UP_PANIC("PANIC : _do_spm_sub_read() : input == NULL\n");
		return -1;
	}

	update_cmd = (struct update_cmd_template *)(info_input->req.buf);
	

	update_data = (struct update_data_template *)tx_temp_buff_32k;
	simple_data = (struct restore_simple_data *)(update_data->data_buff);

	UPDATE_OS_MEMSET(update_data , 0 ,data_len);
	
	//填充domain
	update_data->domain_h.source_domain_addr = update_cmd->domain_h.dest_domain_addr;
	update_data->domain_h.dest_domain_addr = update_cmd->domain_h.source_domain_addr;
	update_data->domain_h.vers = update_cmd->domain_h.vers;
	//填充update tl head
	update_data->update_tl_h.src_ep = update_cmd->update_tl_h.dest_ep;
	update_data->update_tl_h.dest_ep = update_cmd->update_tl_h.src_ep;
	update_data->update_tl_h.vers = update_cmd->update_tl_h.vers;

	simple_data->delay_ms = 4000;
	simple_data->trytimes = 3;
	
	//发送
	_send_data(info_input , update_data, sizeof(struct domain_head) + 
										sizeof(struct update_tl_head) +
										sizeof(struct spm_sub_open_data));

	//
	UPDATE_OS_MEMSET(info_input->status_last_6_byte ,0,sizeof(info_input->status_last_6_byte));

	//modify status
	info_input->status_main = SESSION_STATUS_SUCCESS;
	info_input->status_sub = 0x00;

	watch_dog_open = 1;

	return 0;
}



/*
*************************************************************************************************
*                                               FUNCTION
*
* Description: 
*				
* Arguments  : 
*				
* Returns    : 
*
* Notes      : 
*
*************************************************************************************************
*/
static s32 do_update_cmd(struct total_info * info_input)
{
	struct update_cmd_template * update_cmd = NULL;
	if(info_input == NULL){
		UP_PANIC("PANIC : do_update_cmd() : input == NULL\n");
		return -1;
	}

	update_cmd = (struct update_cmd_template *)(info_input->req.buf);
	
	switch(update_cmd->app_cmd.main_cmd){
		case APP_CMD_VERIFY:
		{
			_do_update_verify(info_input);
		}
		break;
		
		case APP_CMD_SET_MODE:
		{
			_do_update_set_mode(info_input);
		}
		break;
		
		case APP_CMD_SPM:
		{
			_do_spm_ops(info_input);
		}
		break;

		case APP_CMD_RESTORE:
		{
			_do_restore(info_input);
		}
		break;
		
		default :
		{
			UP_PANIC("PANIC : do_update_cmd() : this cmd not support, cmd=0x%x\n", update_cmd->app_cmd.main_cmd);
			return -1;
		}

	}
	return 0;
	
}


/*
*************************************************************************************************
*                                               FUNCTION
*
* Description: 
*				
* Arguments  : 
*				
* Returns    : 
*
* Notes      : 
*
*************************************************************************************************
*/
static s32 do_total_cmd(struct total_info * info_input)
{
	struct domain_head * d_head = NULL;
	s32 ret = 0;
	
	if(info_input == NULL){
		UP_PANIC("PANIC : do_total_cmd() : input == NULL\n");
		return -1;
	}
	d_head = (struct domain_head * )(info_input->req.buf);
	
	switch(d_head->dest_domain_addr){
		case DOMAIN_ADDR_SESSION:
		{
			ret = do_session_cmd(info_input);
		}
		break;
		
		case DOMAIN_ADDR_UPDATE:
		{
			ret = do_update_cmd(info_input);
		}
		break;

		default :
		{
			UP_PANIC("PANIC : do_session_cmd() : this cmd not support\n");
			return -1;
		}
		
	}
	return ret;
	
}


/*
*************************************************************************************************
*                                               FUNCTION
*
* Description: 
*				处理线程
* Arguments  : 
*				
* Returns    : 
*
* Notes      : 
*
*************************************************************************************************
*/
void session_proc_thread(void * para)
{
	//--FIXME--thread的开启时机
	while(1){
        if(session_thread_exit == 1){
			break;
		}

		if(get_total_cmd(&my_total_info )){
			continue;
		}

		if(do_total_cmd(&my_total_info )){
			continue;
		}

		if(send_total_status(&my_total_info,my_total_info.status_main,
									my_total_info.status_sub)){
			continue;
		}
		
		if(watch_dog_open){
			update_reset_epos();
		}
	}

	while(1){
		if(UPDATE_OS_esKRNL_TaskDelReq(OS_PRIO_SELF) == OS_TASK_DEL_REQ){
//            UP_INFO("update thread exit\n");
			UPDATE_OS_THREAD_DELETE(OS_PRIO_SELF);			
	    }
		
		//给线程一点时间删除
		UPDATE_OS_esKRNL_TimeDly(1);
	}
}


/*
*************************************************************************************************
*                                               FUNCTION
*
* Description: 
*				
* Arguments  : 
*				
* Returns    : 
*
* Notes      : 
*
*************************************************************************************************
*/
s32 session_init(void)
{
	
	UPDATE_OS_MEMSET((void *)&my_total_info , 0, sizeof(struct total_info));
	
	//--FIXME--这个部分的初始化需要从守护thread过来，
	//因为将来可能会增加
	my_total_info.domain_info.active_domain_nr = 1;	//session自己
	my_total_info.domain_info.support_domain_nr= 2;	//session和update
	my_total_info.domain_info.active_domain[0] = DOMAIN_ADDR_SESSION;
	my_total_info.domain_info.supportd_domain[0] = DOMAIN_ADDR_SESSION;
	my_total_info.domain_info.supportd_domain[1] = DOMAIN_ADDR_UPDATE;

	UPDATE_OS_MEMSET(&my_priv_buff_mng , 0 ,sizeof(my_priv_buff_mng));

	//
	cmd_buff_len = (sizeof(struct update_cmd_template) > sizeof(struct session_cmd_template) )?
					sizeof(struct update_cmd_template) :  
					sizeof(struct session_cmd_template);
					
			
	cmd_temp_buff = (u8 *)UPDATE_OS_MALLOC(cmd_buff_len);
	if(cmd_temp_buff == NULL){
		UP_PANIC("PANIC : domain_init() : no mem\n");
		return -1;
	}
	
	rx_temp_buff_32k = (u8 *)UPDATE_OS_MALLOC( RX_TEMP_BUFF_LEN);
	if(rx_temp_buff_32k == NULL){
		UP_PANIC("PANIC : domain_init() : no mem\n");		
		goto session_err0;
	}

	tx_temp_buff_32k = (u8 *)UPDATE_OS_MALLOC( RX_TEMP_BUFF_LEN);
	if(tx_temp_buff_32k == NULL){
		UP_PANIC("PANIC : domain_init() : no mem\n");		
		goto session_err1;
	}

	status_buff_len = sizeof(struct update_status_template) > sizeof(struct session_status_template) ?
					sizeof(struct update_status_template) :  
					sizeof(struct session_status_template);

	status_temp_buff = (u8 *)UPDATE_OS_MALLOC(status_buff_len);
	if(status_temp_buff == NULL){
		UP_PANIC("PANIC : domain_init() : no mem\n");
		goto session_err2;
	}

	req_semi = UPDATE_OS_COMPLETE_CREATE(0);
	if(req_semi == NULL){
		UP_PANIC("PANIC : domain_init() : UPDATE_OS_COMPLETE_CREATE req_semi failed\n");
		goto session_err3;
	}

	//--spm
	UPDATE_OS_MEMSET((void *)&spm_parameter, 0, sizeof(spm_variable_t));

	session_thread_id = UPDATE_OS_THREAD_CREATE((__pTHD_t)session_proc_thread ,NULL , 0x400, 0x01);
	if(session_thread_id == OS_NO_ERR){
		UP_PANIC("PANIC : can not create thread,err code = %d\n",session_thread_id);
		goto session_err4;
	}

	return 0;

session_err4:
{
	unsigned char err = 0;
	
	UPDATE_OS_COMPLETE_DELETE(req_semi , &err);
	req_semi = NULL;
}

session_err3:  	/* status_temp_buff */
	UPDATE_OS_FREE(status_temp_buff);
	status_temp_buff = NULL;

session_err2: 	/* tx_temp_buff_32k */
	UPDATE_OS_FREE(tx_temp_buff_32k);
	tx_temp_buff_32k = NULL;

session_err1: 	/* rx_temp_buff_32k */
	UPDATE_OS_FREE(rx_temp_buff_32k);
	rx_temp_buff_32k = NULL;
	
session_err0:	/* cmd_temp_buff */
	UPDATE_OS_FREE(cmd_temp_buff);
	cmd_temp_buff = NULL;
	
	return -1;
}

/*
*************************************************************************************************
*                                               FUNCTION
*
* Description: 
*				
* Arguments  : 
*				
* Returns    : 
*
* Notes      : 
*
*************************************************************************************************
*/
s32 session_exit(void)
{
	u8 err = 0 ;

	//--<1>--dequeue所有req
	if(my_total_info.req_busy){
		llp_stop_trans(&(my_total_info.req));
	}

	//--<2>--置线程结束标志
	session_thread_exit = 1;
	
    //--<3>--杀死主线程
	while(UPDATE_OS_esKRNL_TaskDelReq(session_thread_id) != OS_TASK_NOT_EXIST){
		UPDATE_OS_esKRNL_TimeDly(1);
	}
	
	UP_INFO("session_exit: --3--\n");

	//--<4>--后释放semi
	UPDATE_OS_COMPLETE_DELETE(req_semi , &err);
	req_semi = NULL;

	//--<5>--释放所有buff
	UPDATE_OS_FREE(cmd_temp_buff);
	cmd_temp_buff = NULL;
	UPDATE_OS_FREE(rx_temp_buff_32k);
	rx_temp_buff_32k = NULL;
	UPDATE_OS_FREE(tx_temp_buff_32k);
	tx_temp_buff_32k = NULL;
	UPDATE_OS_FREE(status_temp_buff);
	status_temp_buff = NULL;
	
	return 0;
	
}


