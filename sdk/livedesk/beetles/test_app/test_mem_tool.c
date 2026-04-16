#include  "epdk.h"

void test_mem_tool(void)
{

	char *test_mem = NULL;
	char *p = NULL;

#if CONFIG_SLAB_DEBUG
	eLIBs_printf("begin to test ...............\n");
	// while(begain);

	test_mem = esMEMS_Malloc(0,1024);
	//eLIBs_memset(test_mem, 0xa5 , 1026);
	// for (i = 0 ; i < 1024 ; i++)
	// {
	// 	eLIBs_printf("%x ",test_mem[i]);
	// }
	test_mem = esMEMS_Realloc(0,(void *)test_mem,1024* 8);
	eLIBs_memset(test_mem, 0xa5 , 1024 * 8 + 4);
	esMEMS_Mfree(0,test_mem);
	esKRNL_TimeDly(10);

	test_mem = esMEMS_Malloc(0,1024);
	eLIBs_memset(test_mem-2, 0xa5 , 1026);
	esMEMS_Mfree(0,test_mem);
	eLIBs_printf("test malloc end!\n");


	eLIBs_printf("\ntest Palloc!\n");
	test_mem = esMEMS_Palloc(2,0);
	eLIBs_memset(test_mem, 0xa5 , 2 * 1024 + 1);
	esMEMS_Pfree(test_mem,2);
	eLIBs_printf("\ntest Palloc!\n");
	test_mem = esMEMS_Palloc(2,0);
	eLIBs_memset(test_mem-1, 0xa5 , 2 * 1024 + 1);
	esMEMS_Pfree(test_mem,2);

	eLIBs_printf("\ntest Palloc 1111111!\n");
	test_mem = esMEMS_Palloc(2,1);
	eLIBs_memset(test_mem-1, 0xa5 , 2 * 1024);
	esMEMS_Pfree(test_mem,2);


	eLIBs_printf("\ntest VMalloc!\n");
	test_mem = esMEMS_VMalloc(1024);
	eLIBs_memset(test_mem, 0xa5 ,1024 + 1);
	esMEMS_VMfree(test_mem);
	eLIBs_printf("\ntest VMalloc!\n");
	test_mem = esMEMS_VMalloc(1024);
	eLIBs_memset(test_mem-1, 0xa5 ,1024 + 1);
	esMEMS_VMfree(test_mem);


	eLIBs_printf("\ntest Balloc!\n");
	test_mem = esMEMS_Balloc(30);
	eLIBs_memset(test_mem, 0xa5 ,33);
	esMEMS_Bfree(test_mem,30);
	eLIBs_printf("\ntest Balloc!\n");
	test_mem = esMEMS_Balloc(30);
	eLIBs_memset(test_mem - 1, 0xa5 ,33);
	esMEMS_Bfree(test_mem,30);

#endif

#if CONFIG_MMLK_DEBUG
    eLIBs_printf("memleak_detect_enable \n");
    esKRNL_MemLeakChk(1);
    eLIBs_printf("esMEMS_Malloc 100\n");
    p =  (char *)esMEMS_Malloc(0,100);
    eLIBs_printf("\nesMEMS_Malloc p is %p\n\n",p);
    eLIBs_printf("esMEMS_Mfree 100\n");
    esMEMS_Mfree(0,p);
    eLIBs_printf("esMEMS_Malloc 100\n");
    p =  (char *)esMEMS_Malloc(0,100);
	eLIBs_printf("\nesMEMS_Malloc p is %p\n\n",p);

	eLIBs_printf("esMEMS_Palloc 10\n");
    p =  (char *)esMEMS_Palloc(10,0);
    eLIBs_printf("\nesMEMS_Palloc p is %p\n\n",p);

	eLIBs_printf("esMEMS_VMalloc 10\n");
    p =  (char *)esMEMS_VMalloc(10);
    eLIBs_printf("\nesMEMS_VMalloc p is %p\n\n",p);

	eLIBs_printf("esMEMS_Balloc 10\n");
    p =  (char *)esMEMS_Balloc(10);
    eLIBs_printf("\nesMEMS_Balloc p is %p\n\n",p);


    eLIBs_printf("esKRNL_MemLeakChk\n");
    esKRNL_MemLeakChk(0);
    eLIBs_printf("exit\n");
	eLIBs_printf("end of test ...............\n");
#endif

}
