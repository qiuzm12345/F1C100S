/*
*********************************************************************************************************
*											        Melis
*						           the Easy Portable/Player Operation System
*									    driver layer related source file
*
*						         (c) Copyright 2010-2012, Steven.ZGJ.China
*											All	Rights Reserved
*
* File    : dev_iic_i.h
* By      : victor
* Version : v2.00
* Date    :
* Note    :  由于melis的设备管理open函数，第一次被打开执行函数实体，第二次以后打开直接返回句柄，不执行
*           open函数实体，所以无法从open函数区分是哪一个twi总线，因此把三个模块分为三个设备，但只有一个驱动。
*           实际上也应该按照有几个twi控制器就对应几个twi设备，而不应该通过open传参区分不同的控制器。
*********************************************************************************************************
*/
#ifndef   _DEV_TWI_I_H_
#define   _DEV_TWI_I_H_

#include  "epdk.h"


extern    __dev_devop_t twi_dev_ops;



#endif   /*_DEV_TWI_I_H_*/
