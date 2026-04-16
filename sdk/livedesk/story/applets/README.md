/*
*********************************************************************************************************
*											        
*						            story project
*									           
*						        (c) Copyright 2020-2030 allwinnertech from China
*										All	Rights Reserved
*
* File    : story project
* By      : huangyixiu
* Version : V1.00
*********************************************************************************************************
*/

// 目录说明
下面展示初步确定的应用程序代码文件及目录结构，在开发过程中需根据实际情况进行调整		
.
├── story/applets		// 应用程序
│			├── README.md		// 说明文件 
│			├── story_main.c// main入口 
│     ├── common			// 业务逻辑一，与UI无关
│     │      ├── common.h	// 头文件，上层只需要包含这个头文件即可
│     │      ├── ...
│     │      ├── ...
│     │
│     ├── config			// 配置文件 
│     ├── designer 		// 图形界面工具
│     │      ├── fonts			// 字体资源
│     │      ├── images			// 图片资源
│     │      ├── lvgl 			// .lvgl可视化文件
│     │      └── src				// 产生的代码
│     │           ├── moc_home.c		// moc业务逻辑二，与UI有关，包含部分UI代码，工具创建产生代码模板一次，之后需要手动添加
│			│						├── ui_home.c			// ui界面， 图形界面工具产生，不可以手动修改。
│			│						├── ...          
│			│						├── ...
│     │
│     ├── example		//littlevgl例子
│     ├── framework		//	框架，提供界面切换逻辑
│     │      ├── framework.h	// 头文件
│     │      ├── framework.c	// 源文件
│     │      ├── page.h				// 头文件
│     │      ├── page.c				// 源文件
│			│			 ├── ...
│			│			 ├── ...
│     │
│     ├── porting		// littlevgl移植相关
│			│			 ├── lv_porting.h		// 头文件
│     │      ├── display 				//显示设备
│     │      ├── filesystem			// 文件系统
│     │      ├── input_device		// 输入设备
│			│			 ├── ...
│			│
