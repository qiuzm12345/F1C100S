

#include "epdk.h"

// test


__s32 test_jpeg_driver(void)
{
	jpeg_enc_test();
	return EPDK_OK;
}

__s32 test_print_selection(void)
{
	__u32 select ;
	__log("	1 test csi ..................................\n");
	__log("	2 test jpeg .................................\n");
	__log("	3 test de-interlace..........................\n");
	__log("	4 test motion jpeg ..........................\n");
	__log("	5 test tv in ................................\n");
	__log("	6 test uart  ................................\n");
	__log("	7 tv in with deinterlace ....................\n");
	__log("	8 test pwm ..................................\n");
	__log("	9 test mem tool ............................\n");
	select = __getc();

	return (select&0x7f-0x30);
}
__s32 test_app(void)
{
	__log("start to test please input selection to test :\n");
	switch(test_print_selection())
	{
		case 1:
			__inf("start to test csi\n");
			test_video_in(0);
			break ;
		case 2:
			__inf("start to test jpeg\n");
			test_jpeg_driver();
			break ;
		case 3:
			__inf("start to test de-interlace-----------\n");
			de_interlace_test();
			break ;
		case 4:
			__inf("start to test mjpeg-----------\n");
			mjpeg_test_start();
			break ;
		case 5:
			__inf("start to test tv in-----------\n");
			test_video_in(1);
			break ;
		case 6:
			__inf("start to test uart driver-----------\n");
			uart_driver_test();
			break ;
		case 7:
			test_tvin_with_di();
			break ;
		case 8:
			pwm_driver_test();
			break ;
		case 9:
			test_mem_tool();
			break ;
		default:
			__inf("error selection\n");
			break ;
	}
	return EPDK_OK;
}
