#ifndef	_UPDATE_DEBUG_H_
#define	_UPDATE_DEBUG_H_

#include   "epdk.h"

//设想:
//在所有出现严重错误的地方报告出错号码。
#define	USB_OS_ePOS_SYS_PRINT_	__inf

#if	(1)
#define UP_DEBUG   USB_OS_ePOS_SYS_PRINT_ 
#else
#define UP_DEBUG(...) 
#endif

#if  (1)
#define UP_INFO   USB_OS_ePOS_SYS_PRINT_ 
#else
#define UP_INFO(...) 
#endif


#if  (1)
#define UP_PANIC   __wrn 
#else
#define UP_PANIC(...) 
#endif



#endif
