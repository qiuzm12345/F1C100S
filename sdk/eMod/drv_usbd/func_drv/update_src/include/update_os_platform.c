#include <stdio.h>
#include "update_basetypes.h"

/*
void * USB_OS_MALLOC(u32 size)	
{
	void * p = NULL;
	p = (void *)esMEMS_Malloc(0 , size);
	//	DMSG_SPEC("MALLOC:s=%x ,e=%x ,l=%x\n",p ,(u32)p + size ,size);
	return p;
}
void USB_OS_FREE(void * addr )
{
	//	DMSG_SPEC("FREE:s=%x\n",addr);
	esMEMS_Mfree(0 ,(void *)addr );
}
*/


void no_os_memcpy(void* desti_buffer, const void* source_buffer, u32 buffer_size)
{
    int i;
    char *desti;
     char *source;

    desti = desti_buffer;
    source = (char *)source_buffer;

    for(i=0; i<buffer_size; i++)
        *desti++ = *source++;
    return;
}

s32   no_os_memcmp(const void * cs,const void * ct,u32 count)
{
	const unsigned char *su1, *su2;
	int res = 0;

	for( su1 = cs, su2 = ct; 0 < count; ++su1, ++su2, count--)
		if ((res = *su1 - *su2) != 0)
			break;
	return res;
}


void no_os_memset(void* Buf, unsigned char Value, u32 Length)
{
    int i;
    unsigned char *tmpPointer = Buf;

    for (i = 0; i < Length; i++)
    {
       tmpPointer[i] = Value;
    }

    return ;
}


