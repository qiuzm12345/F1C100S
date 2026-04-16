#include  "usb_host_config.h"
#include  "usb_host_base_types.h"
#include  "usb_os_platform.h"
#include  "usb_host_common.h"
#include  "error.h"
#include  "misc_lib.h"
#include  "HidSpec.h"
#include  "Hid_i.h"
#include  "HidFunDrv.h"
#include  "hiddev.h"
#ifndef offsetof
#define offsetof(type, member) ((long) &((type *) 0)->member)
#endif
#define hid_container_of(ptr, type, member)     (type *)( (char *)ptr - offsetof(type,member) )
#define hid_list_entry(ptr, type, member)		hid_container_of(ptr, type, member)
#define hid_list_first_entry(ptr, type, member) hid_list_entry((ptr)->next, type, member)

static void Hid_SendPlugIn2App(void)
{
#if 0
    __epos_kmsg_t   *msg = NULL;
    /* msg must alloc memory by balloc function     */
    msg = (__epos_kmsg_t *)esMEMS_Balloc(sizeof(__epos_kmsg_t));

    if (!msg)
    {
        __err("balloc fail!");
        return;
    }

    msg->target       = KMSG_TGT_BROADCST;
    msg->message      = KMSG_VAL_DEV_PLUGIN;
    msg->prio         = KMSG_PRIO_HIGH;
    msg->l.para       = KMSG_VAL_DEV_USBH_HID;
	
	eLIBs_printf("ERR: send plugout msg KMSG_VAL_DEV_USBH_HID KMSG_VAL_DEV_PLUGIN to app\n");
	esKSRV_SendMsgEx((void *)msg);
#else
	esKSRV_SendMsg(KMSG_USR_SYSTEM_USBH_HID_PLUGIN, KMSG_PRIO_HIGH);
#endif

}

static void Hid_SendPlugOut2App(void)
{
#if 0
    __epos_kmsg_t         *msg = NULL;
    /* msg must alloc memory by balloc function     */
    msg = (__epos_kmsg_t *)esMEMS_Balloc(sizeof(__epos_kmsg_t));

    if (!msg)
    {
        __err("balloc fail!");
        return;
    }

    msg->target       = KMSG_TGT_BROADCST;
    msg->message      = KMSG_VAL_DEV_PLUGOUT;
    msg->prio         = KMSG_PRIO_HIGH;
    msg->l.para       = KMSG_VAL_DEV_USBH_HID;
    eLIBs_printf("ERR: send plugout msg KMSG_VAL_DEV_USBH_HID KMSG_VAL_DEV_PLUGOUT to app\n");
    esKSRV_SendMsgEx((void *)msg);
#else
	esKSRV_SendMsg(KMSG_USR_SYSTEM_USBH_HID_PLUGOUT, KMSG_PRIO_HIGH);
#endif
}

static void usb_rawdevThread(void *p_arg)
{
	__u8 err = 0;
	__s32 status = 0;
	hid_rawdev_t *hid_rawdev = (hid_rawdev_t *)p_arg;

	while(1){
		//--<1>--É±ËÀÏß³Ì
    	TryToKillThreadSelf("usbRawDevThread");		
		UsbThreadSleep(hid_rawdev->ThreadSemi);
		if(hid_rawdev->HidDev->State == HID_DEV_OFFLINE){
			/* nothing to do */
			DMSG_INFO("WRN: Usb mouse is offline(%d)\n", hid_rawdev->HidDev->State);
		}else{
			USB_OS_MEMSET(hid_rawdev->HidInReq.buffer, 0x00, hid_rawdev->HidInReq.DataTransferLength);
			status = HidSentRequest(&(hid_rawdev->HidInReq));
			if(status != USB_ERR_SUCCESS){
				DMSG_PANIC("ERR: HidSentRequest failed\n");
//				return ;
			}
		}
	}
}

static USB_OS_HANDLE Usb_Hid_RawDevOpen(void *open_arg, __u32 mode)
{
	__u8 err = 0;
    hid_rawdev_t *hid_rawdev = NULL;

	if(open_arg == NULL){
		DMSG_PANIC("ERR: Usb_Hid_RawDevOpen: input error, open_arg = %x\n", open_arg);
		return NULL;
	}

	hid_rawdev = (hid_rawdev_t *)open_arg;
	
    esKRNL_SemPend(hid_rawdev->lock, 0, &err);
	if (!hid_rawdev->used) {
		esKRNL_SemPost(hid_rawdev->lock);
		hid_rawdev->HidInReq.buffer = (void *)USB_OS_MALLOC(hid_rawdev->HidDev->OnceTransferLength, USB_MEM_FILE_TRIGGER, USB_MEM_LINE_TRIGGER);
		if (hid_rawdev->HidInReq.buffer == NULL) {
	   		DMSG_PANIC("ERR: USB_OS_MALLOC failed\n");
			return NULL;
		}
		
		hid_rawdev->HidOutReq.buffer = (void *)USB_OS_MALLOC(hid_rawdev->HidDev->OnceTransferLength, USB_MEM_FILE_TRIGGER, USB_MEM_LINE_TRIGGER);
		if (hid_rawdev->HidOutReq.buffer == NULL) {
	   		DMSG_PANIC("ERR: USB_OS_MALLOC failed\n");
			USB_OS_FREE(hid_rawdev->HidInReq.buffer);
			return NULL;
		}
		INIT_LIST_HEAD(&hid_rawdev->in_req_list);
		hid_rawdev->ThreadSemi = USB_OS_SemCreate(1);
		if(hid_rawdev->ThreadSemi == NULL){
			DMSG_PANIC("ERR: USB_OS_SemCreate usb_rawdevThread failed\n");
			USB_OS_FREE(hid_rawdev->HidInReq.buffer);
			USB_OS_FREE(hid_rawdev->HidOutReq.buffer);
			return NULL;
		}
		hid_rawdev->ThdId = UsbCreateThread((void *)usb_rawdevThread,
												(void *)hid_rawdev,
												0x400,
												THREAD_LEVEL_HID_CLIENT);
		if(hid_rawdev->ThdId == OS_NO_ERR){
			USB_OS_FREE(hid_rawdev->HidInReq.buffer);
			USB_OS_FREE(hid_rawdev->HidOutReq.buffer);
			USB_OS_SemDel(hid_rawdev->ThreadSemi, &err);
			return NULL;
		}
		esKRNL_SemPend(hid_rawdev->lock, 0, &err);
		hid_rawdev->used++;
	}
	esKRNL_SemPost(hid_rawdev->lock);
    return (USB_OS_HANDLE)open_arg;
}
static __s32 Usb_Hid_RawDevClose(USB_OS_HANDLE hDev)
{
	__u8 err = 0;
    hid_rawdev_t *hid_rawdev = NULL;

	if(hDev == NULL){
		DMSG_PANIC("ERR: Usb_Hid_RawDevClose: input error\n");
		return NULL;
	}
	hid_rawdev = (hid_rawdev_t *)hDev;

	esKRNL_SemPend(hid_rawdev->lock, 0, &err);
	hid_rawdev->used--;
	if (hid_rawdev->used == 0) {
		HidDev_t *HidDev = (HidDev_t *)hid_rawdev->HidDev;
		
		esKRNL_SemPost(hid_rawdev->lock);
		HidDev->StopTransport(HidDev);		
		UsbKillThread(hid_rawdev->ThdId , hid_rawdev->ThreadSemi);
		USB_OS_FREE(hid_rawdev->HidInReq.buffer);
		USB_OS_FREE(hid_rawdev->HidOutReq.buffer);
		esKRNL_SemPend(hid_rawdev->read_lock, 0, &err);
	    while (!list_empty(&hid_rawdev->in_req_list)) {
		    hid_req_list_t *list = NULL;
			list = hid_list_first_entry(&hid_rawdev->in_req_list, hid_req_list_t, list);

			USB_OS_FREE(list->buffer);
			USB_OS_FREE(list);
	    }
		esKRNL_SemPost(hid_rawdev->read_lock);
		if (hid_rawdev->ThreadSemi) {
			USB_OS_SemDel(hid_rawdev->ThreadSemi, &err);
			hid_rawdev->ThreadSemi = NULL;
		}
	}
	else {
		esKRNL_SemPost(hid_rawdev->lock);
	}
	return EPDK_OK;
}
#if 0
static __u32 Usb_Hid_RawDevRead(void *pdata, __u32 size, __u32 count, USB_OS_HANDLE hDev)
{
    u8 err = 0;
    int actual_count = 0;
    hid_rawdev_t *hid_rawdev = NULL;
    hid_req_list_t *list = NULL;

	eLIBs_printf("%s %d %s \n", __FILE__, __LINE__, __func__);
	if (hDev == NULL) {
		DMSG_PANIC("ERR: Usb_Hid_RawDevOpen: input error, open_arg = %x\n", hDev);
		return NULL;
	}
	hid_rawdev = (hid_rawdev_t *)hDev;
retry:	
	eLIBs_printf("%s %d %s \n", __FILE__, __LINE__, __func__);
    esKRNL_SemPend(hid_rawdev->read_lock, 0, &err);
	eLIBs_printf("%s %d %s \n", __FILE__, __LINE__, __func__);
    if (!list_empty(&hid_rawdev->in_req_list))
    {
		list = hid_list_first_entry(&hid_rawdev->in_req_list, hid_req_list_t, list);
		eLIBs_printf("%s %d %s \n", __FILE__, __LINE__, __func__);
        esKRNL_SemPost(hid_rawdev->read_lock);

		eLIBs_printf("%s %d %s \n", __FILE__, __LINE__, __func__);
        actual_count = USB_MIN(count * size, list->len - list->pos);
        USB_OS_MEMCPY(pdata, (void *)((__u32 *)(list->buffer) + list->pos), actual_count * size);
        list->pos += actual_count * size;

        if (list->pos == list->len)
        {
            esKRNL_SemPend(hid_rawdev->read_lock, 0, &err);
            list_del(&list->list);
            esKRNL_SemPost(hid_rawdev->read_lock);
			USB_OS_FREE(list->buffer);
			USB_OS_FREE(list);
        }
        return actual_count;
    }
    else
    {
        esKRNL_SemPost(hid_rawdev->read_lock);		
        eLIBs_printf("empty in_req_list waiting......\n");
		USB_OS_SemPend(hid_rawdev->WaitReadDataSemi, 0, &err);
		eLIBs_printf("%s %d %s \n", __FILE__, __LINE__, __func__);
		goto retry;
    }
	return 0;
}
#else
static __u32 Usb_Hid_RawDevRead(void *pdata, __u32 size, __u32 count, USB_OS_HANDLE hDev)
{
    u8 err = 0;
    int actual_count = 0, read_count = 0;
    hid_rawdev_t *hid_rawdev = NULL;
    hid_req_list_t *list = NULL;

	if (hDev == NULL) {
		DMSG_PANIC("ERR: Usb_Hid_RawDevOpen: input error, open_arg = %x\n", hDev);
		return NULL;
	}
	hid_rawdev = (hid_rawdev_t *)hDev;

    while (!list_empty(&hid_rawdev->in_req_list) && read_count < count * size) {
		esKRNL_SemPend(hid_rawdev->read_lock, 0, &err);
		list = hid_list_first_entry(&hid_rawdev->in_req_list, hid_req_list_t, list);
        esKRNL_SemPost(hid_rawdev->read_lock);

        actual_count = USB_MIN((count * size - read_count), list->len - list->pos);
        USB_OS_MEMCPY(((unsigned char *)pdata + read_count), (unsigned char *)((__u32 *)(list->buffer) + list->pos), actual_count);
        list->pos += actual_count;

        if (list->pos == list->len)
        {
            esKRNL_SemPend(hid_rawdev->read_lock, 0, &err);
            list_del(&list->list);
            esKRNL_SemPost(hid_rawdev->read_lock);
			USB_OS_FREE(list->buffer);
			USB_OS_FREE(list);
        }
		read_count += actual_count;
    }
	return read_count;
}

#endif
static __u32 Usb_Hid_RawDevWrite(const void *pdata, __u32 size, __u32 n, USB_OS_HANDLE hDev)
{
	int status = 0;
	__u32 Data_Length = 0, SendLength = 0;
    hid_rawdev_t *hid_rawdev = NULL;
	HidDev_t *HidDev = NULL;
	
	if(hDev == NULL){
		DMSG_PANIC("ERR: Usb_Hid_RawDevOpen: input error, open_arg = %x\n", hDev);
		return NULL;
	}
	hid_rawdev = (hid_rawdev_t *)hDev;
	HidDev = (HidDev_t *)hid_rawdev->HidDev;

	Data_Length = size*n;

	while (Data_Length > HidDev->OutOnceTransferLength) {
	    hid_rawdev->HidOutReq.DataTransferLength = HidDev->OutOnceTransferLength;
		USB_OS_MEMSET(hid_rawdev->HidOutReq.buffer, 0x00, hid_rawdev->HidDev->OnceTransferLength);
		USB_OS_MEMCPY(hid_rawdev->HidOutReq.buffer, ((unsigned char *)pdata) + SendLength, hid_rawdev->HidOutReq.DataTransferLength);
		status = HidSentOutRequest(&(hid_rawdev->HidOutReq));
		if(status != USB_ERR_SUCCESS){
			DMSG_PANIC("ERR: HidSentRequest failed\n");
			return NULL;
		}
		SendLength += hid_rawdev->HidOutReq.DataTransferLength;
		Data_Length -= hid_rawdev->HidOutReq.DataTransferLength;
	}
	
	if (Data_Length > 0) {		
	    hid_rawdev->HidOutReq.DataTransferLength = Data_Length;
		USB_OS_MEMSET(hid_rawdev->HidOutReq.buffer, 0x00, hid_rawdev->HidDev->OnceTransferLength);
		USB_OS_MEMCPY(hid_rawdev->HidOutReq.buffer, ((unsigned char *)pdata) + SendLength, hid_rawdev->HidOutReq.DataTransferLength);
		status = HidSentOutRequest(&(hid_rawdev->HidOutReq));
		if(status != USB_ERR_SUCCESS){
			DMSG_PANIC("ERR: HidSentRequest failed\n");
			return NULL;
		}
		SendLength += hid_rawdev->HidOutReq.DataTransferLength;
		Data_Length -= hid_rawdev->HidOutReq.DataTransferLength;
	}
	return SendLength;
}
static __s32 Usb_Hid_RawDevIoctl(USB_OS_HANDLE hDev, __u32 Cmd, __s32 Aux, void *pBuffer)
{
    hid_rawdev_t *hid_rawdev = NULL;
	HidDev_t *HidDev = NULL;

	if(hDev == NULL){
		DMSG_PANIC("ERR: Usb_Hid_RawDevIoctl: input error\n");
		return NULL;
	}

	hid_rawdev = (hid_rawdev_t *)hDev;
	HidDev = hid_rawdev->HidDev;
	if(HidDev == NULL){
		DMSG_PANIC("ERR: HidDev == NULL\n");
		return EPDK_FAIL;
	}

	switch (Cmd) {
		default:
			DMSG_PANIC("ERR: unkown cmd(%x)\n", Cmd);
			return EPDK_FAIL;
	}
}
static void usbhid_InDone(HidRequest_t *HidReq)
{
    u8 err = 0;
    hid_req_list_t *hid_req_list = NULL;
	hid_rawdev_t *hid_rawdev = NULL;

    hid_rawdev = (hid_rawdev_t *)HidReq->Extern;
	if(hid_rawdev == NULL){
		DMSG_PANIC("ERR: usbhid_InDone: hid_rawdev == NULL\n");
		return;
	}
	if (HidReq->ActualLength == 0) {
		DMSG_INFO("HidReq->ActualLength == 0\n");
		return;
	}
	hid_req_list = (hid_req_list_t *)USB_OS_MALLOC(sizeof(hid_req_list_t), __FILE__, __LINE__);
	if (!hid_req_list) {
		DMSG_PANIC("ERR: USB_OS_MALLOC Fail\n");
		return;
	}
	hid_req_list->buffer = (__u8 *)USB_OS_MALLOC(HidReq->ActualLength, __FILE__, __LINE__);
	if (!hid_req_list->buffer) {
		DMSG_PANIC("ERR: USB_OS_MALLOC Fail\n");
		USB_OS_FREE(hid_req_list);
		return;
	}
	USB_OS_MEMCPY(hid_req_list->buffer, HidReq->buffer, HidReq->ActualLength);
	hid_req_list->len = HidReq->ActualLength;
	hid_req_list->pos = 0;
    esKRNL_SemPend(hid_rawdev->read_lock, 0, &err);
    list_add_tail(&hid_req_list->list, &hid_rawdev->in_req_list);
    esKRNL_SemPost(hid_rawdev->read_lock);
	UsbThreadWakeUp(hid_rawdev->ThreadSemi);
	return;
}
static void usbhid_OutDone(HidRequest_t *HidReq)
{
	hid_rawdev_t *hid_rawdev = NULL;

    hid_rawdev = (hid_rawdev_t *)HidReq->Extern;
	if(hid_rawdev == NULL){
		DMSG_PANIC("ERR: usbMouseDone: usbMouse == NULL\n");
		return;
	}
	DMSG_INFO("Finish\n");
	return;
}

__s32 usbhid_probe(HidDev_t *HidDev)
{
	__u8 err = 0;
	hid_rawdev_t *hid_rawdev = NULL;
	hid_rawdev = (hid_rawdev_t *)USB_OS_MALLOC(sizeof(hid_rawdev_t),
	                                   USB_MEM_FILE_TRIGGER,
	                                   USB_MEM_LINE_TRIGGER);
	if(hid_rawdev == NULL){
		DMSG_PANIC("ERR: USB_OS_MALLOC failed\n");
		return USB_ERR_MALLOC_FAILED;
	}
	USB_OS_MEMSET(hid_rawdev, 0, sizeof(hid_rawdev_t));
	
	hid_rawdev->HidDev = HidDev;
	HidDev->Extern = hid_rawdev;

	if (HidDev->pusb_dev->manufacturer != NULL) {
		USB_OS_STRCPY((char *)hid_rawdev->Vendor, (const char *)HidDev->pusb_dev->manufacturer);
	}

	if (HidDev->pusb_dev->product != NULL) {
		USB_OS_STRCPY((char *)hid_rawdev->Product, (const char *)HidDev->pusb_dev->product);
	}

	if (HidDev->pusb_dev->serial != NULL) {
		USB_OS_STRCPY((char *)hid_rawdev->Serial, (const char *)HidDev->pusb_dev->serial);
	}
	hid_rawdev->used = 0;
	hid_rawdev->hidrawOp.Open  = Usb_Hid_RawDevOpen;
	hid_rawdev->hidrawOp.Close = Usb_Hid_RawDevClose;
	hid_rawdev->hidrawOp.Read  = Usb_Hid_RawDevRead;
	hid_rawdev->hidrawOp.Write = Usb_Hid_RawDevWrite;
	hid_rawdev->hidrawOp.Ioctl = Usb_Hid_RawDevIoctl;

	hid_rawdev->HidInReq.HidDev = HidDev;
	hid_rawdev->HidInReq.DataTransferLength = HidDev->OnceTransferLength;
	hid_rawdev->HidInReq.Done = usbhid_InDone;
	hid_rawdev->HidInReq.Extern = (void *)hid_rawdev;

	hid_rawdev->HidOutReq.HidDev = HidDev;
	hid_rawdev->HidOutReq.DataTransferLength = HidDev->OnceTransferLength;
	hid_rawdev->HidOutReq.Done = usbhid_OutDone;
	hid_rawdev->HidOutReq.Extern = (void *)hid_rawdev;
	
	USB_OS_STRCPY((char *)hid_rawdev->ClassName, "HID");
	eLIBs_sprintf((char *)hid_rawdev->DevName, "RawDev_%s", HidDev->pusb_dev->devpath);
	hid_rawdev->lock = esKRNL_SemCreate(1);
	if(hid_rawdev->lock == NULL){
		USB_OS_FREE(hid_rawdev);
		DMSG_PANIC("ERR: USB_OS_SemCreate failed\n");
		return USB_ERR_CREATE_SIME_FAILED;
	}
	
	hid_rawdev->read_lock = esKRNL_SemCreate(1);
	if(hid_rawdev->read_lock == NULL){
		esKRNL_SemDel(hid_rawdev->lock, USB_OS_SEMI_DEL_ALWAYS, &err);
		USB_OS_FREE(hid_rawdev);
		DMSG_PANIC("ERR: USB_OS_SemCreate failed\n");
		return USB_ERR_CREATE_SIME_FAILED;
	}

	hid_rawdev->hidraw_RegHdle = USB_OS_DEV_REG((const char *)hid_rawdev->ClassName, 
	                                    (const char *)hid_rawdev->DevName, 
	                                    &(hid_rawdev->hidrawOp), 
	                                    (void *)hid_rawdev);
	if (hid_rawdev->hidraw_RegHdle == NULL) {
		esKRNL_SemDel(hid_rawdev->lock, USB_OS_SEMI_DEL_ALWAYS, &err);
		esKRNL_SemDel(hid_rawdev->read_lock, USB_OS_SEMI_DEL_ALWAYS, &err);
		USB_OS_FREE(hid_rawdev);
		eLIBs_printf("ERR: USB_OS_DEV_REG failed\n");
		return USB_ERR_CREATE_THREAD_FAILED;
	}
	Hid_SendPlugIn2App();
	return USB_ERR_SUCCESS;
}
__s32 usbhid_remove(HidDev_t * HidDev)
{
	__u8 err = 0;
	hid_rawdev_t *hid_rawdev = (hid_rawdev_t *)HidDev->Extern;

	Hid_SendPlugOut2App();
    esKRNL_SemPend(hid_rawdev->lock, 0, &err);
	while (hid_rawdev->used) {
		__u8 err = 0;
		esKRNL_SemPost(hid_rawdev->lock);
		esKRNL_TimeDly(100);
		Hid_SendPlugOut2App();
		esKRNL_SemPend(hid_rawdev->lock, 0, &err);		
	} 
	esKRNL_SemPost(hid_rawdev->lock);
	
	if(hid_rawdev->lock){
		esKRNL_SemDel(hid_rawdev->lock, USB_OS_SEMI_DEL_ALWAYS, &err);
		hid_rawdev->lock = NULL;
	}
	
	if(hid_rawdev->read_lock){
		esKRNL_SemDel(hid_rawdev->read_lock, USB_OS_SEMI_DEL_ALWAYS, &err);
		hid_rawdev->read_lock = NULL;
	}
	if (USB_OS_DEV_UNREG(hid_rawdev->hidraw_RegHdle) != EPDK_OK) {
		eLIBs_printf("%s %d %s USB_OS_DEV_UNREG Fail\n", __FILE__, __LINE__, __func__);
	}
	USB_OS_FREE(hid_rawdev);
    return USB_ERR_SUCCESS;
}

