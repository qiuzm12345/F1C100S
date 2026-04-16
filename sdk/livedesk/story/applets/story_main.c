#include "story_main.h" 
#include "apps.h"		
#include "lvgl.h" 		
#include "lv_porting.h" 
#include "page.h"       
#include "story_init.h" 



int story_main(void *p_arg)
{
	lv_init();
	lv_port_disp_init();
	lv_port_indev_init();
	res_init();
#if 0//for test
	//lv_tutorial_hello_world();
	//demo_create();
	//lv_test_canvas_1(); 
	//benchmark_create();
	//lv_tutorial_hello_world();
	//lv_tutorial_image();
	//lv_tutorial_responsive();
	//lv_tutorial_antialiasing();
	//lv_tutorial_styles();
	//terminal_create();
	//lv_test_stress_1();
	//lv_test_task_1();
	//lv_test_group_1();
	//lv_tutorial_animations();
	//sft_font_test();
	//ttf_font_test();
#endif

#if 0//start app 
	APP_Init(); 
	headbar_create();//时间、信号、电量          //添加特殊图标
	desktop_create();//自动关屏、自动关机、屏幕保护 
	//mem_monitor();
#endif

#if 1//start app
	Page_Init(); 
	PAGE_REG(PAGE_HOME);
	PAGE_REG(PAGE_MUSIC);
//	PAGE_REG(PAGE_SETTING);
//	PAGE_REG(PAGE_MOVIE);
	Page_Create(PAGE_MUSIC);
#endif
	while(1)  
	{
		lv_task_handler();
		esKRNL_TimeDly(1);	
	}
	return 0; 
}

