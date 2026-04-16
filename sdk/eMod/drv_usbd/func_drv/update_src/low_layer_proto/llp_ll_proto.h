/*===============================================================================================*
*
*                                            Aone project ---- update subsystem
*
*                             Copyright(C), 2006-2009, SoftWinners Microelectronic Co., Ltd.
*											       All Rights Reserved
*
* File Name : 
*				llp_ll_proto.h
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

#ifndef	_LLP_LL_PROTO_H_
#define	_LLP_LL_PROTO_H_


//usbd_req方向
#define   LL_TO_USBD               0x01
#define   USBD_TO_LL               0x02


//usbd与updata有关的状态
//usbd与updata有关的状态
#define    USBD_DOMAIN_STATE_UNSETTLED  0x00  //req未处理
#define    USBD_DOMAIN_STATE_OK         0x01  //req正确执行
#define    USBD_DOMAIN_STATE_LEN_ERR    0x02  //req长度错误
#define    USBD_DOMAIN_STATE_USED       0x03  //usbd已经被其他设备给占用
#define    USBD_DOMAIN_STATE_RESET      0x04  //usbd reset
#define    USBD_DOMAIN_STATE_RMMOD      0x05  //usbd 即将被卸载
#define    USBD_DOMAIN_STATE_ELSE       0x06  //其他


//-------update_req-------------------------------------
struct usbd_req;	//预定义
typedef	 void (* usbd_req_complete )( struct usbd_req *req, void *arg );

//usbd请求
typedef struct usbd_req{
     u8    *buf;		            //存放数据
	 u32   transfer_length;		    //期望长度，实际数据可以与期望的不一致
     u32   actual_length;		    //实际传输的长度
     s32   status;                  //req的执行状态
     u32   direction;               //req的方向
     
    usbd_req_complete  complete; //执行完毕后的callback

     void    *context;                //req的属主
     void    *wrapper;                //挂载本req的list
}usbd_req_t;

//s32  usbd_req_queue (struct usbd_req  * req);
//s32  usbd_req_dequeue (struct usbd_req  * req);
s32  llp_req_queue (struct usbd_req  * req);
s32  llp_req_dequeue (struct usbd_req  * req);

#define    usbd_req_queue(req)			llp_req_queue(req)
#define    usbd_req_dequeue(req)		llp_req_dequeue(req)

s32 llp_start_trans(struct usbd_req  * req);
s32 llp_stop_trans(struct usbd_req  * req);


#endif	//_LLP_LL_PROTO_H_
