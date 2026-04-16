/*
**************************************************************************************************************
*											         ePDK
*						            the Easy Portable/Player Develop Kits
*									           desktop system
*
*						        	 (c) Copyright 2007-2010, ANDY, China
*											 All Rights Reserved
*
* File    	: live_init.c
* By      	: Andy.zhang
* Func		: Live main res init
* Version	: v1.0
* ============================================================================================================
* 2009-7-20 8:51:52  andy.zhang  create this file, implements the fundemental interface;
**************************************************************************************************************
*/

#include "beetles_app.h"

#include "../../../../includes/epdk.h"
GUI_FONT    *SWFFont = NULL;

/**
 * 初始化 系统资源
 */
__s32 app_root_init_res(void)
{
	// ****************************************
    // LED PE4 闪烁，完全照着官方例程写的！
    // ****************************************
    {
        user_gpio_set_t gpio;
        __hdle hPin;

        eLIBs_printf("LED PE4 Start!\n");

        // 1. 配置 PE4 引脚，和官方例程完全一样！
        // 官方例程里：PE5 的 port=5，所以 PE 端口的 port 就是 5！
        // 我之前搞错了端口号！现在完全和官方一致！
        gpio.port      = 5;          // PE端口（官方例程里PE的port就是5！）
        gpio.port_num  = 4;          // PE4 引脚
        gpio.mul_sel   = 1;          // 配置为GPIO功能
        gpio.pull      = 1;          // 上拉，和官方一样
        gpio.drv_level = 1;          // 驱动能力，和官方一样
        gpio.data      = 0;          // 初始低电平

        // 2. 申请GPIO，用官方的 OSAL_GPIO_Request！
        hPin = OSAL_GPIO_Request(&gpio, 1);
        if (!hPin) {
            __err("request gpio fail!\n");
            return EPDK_FAIL;
        }

        // 3. 配置为输出模式，和官方例程完全一样！
        OSAL_GPIO_Set_One_PIN_IO_Status(hPin, 1, 0);

        // 4. 闪烁循环，和官方例程完全一样！
        while(1)
        {
            OSAL_GPIO_Write_One_PIN_Value(hPin, 1, 0); // 亮
            esKRNL_TimeDly(500);
            
            OSAL_GPIO_Write_One_PIN_Value(hPin, 0, 0); // 灭
            esKRNL_TimeDly(500);
        }
    }
    // ****************************************
    // 上面是我们加的LED代码
    // ****************************************


	rat_init();

	SWFFont = GUI_SFT_CreateFont(16, BEETLES_APP_ROOT"res\\fonts\\font16.sft");
	if(SWFFont == NULL)
	{
		__err("create font fail...\n");
		return EPDK_FAIL;
	}
	GUI_SetFont(SWFFont);

	return EPDK_OK;
}

/**
 * 释放 系统资源
 */
__s32 app_root_deinit_res(void)
{
	rat_deinit();
	if (SWFFont)
	{
		GUI_SetFont(GUI_GetDefaultFont());
		GUI_SFT_ReleaseFont(SWFFont);
		SWFFont = NULL;
	}

	return EPDK_OK;
}

