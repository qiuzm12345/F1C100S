/*
*********************************************************************************************************
*											        eMOD
*						            the Easy Portable/Player Develop Kits
*									         mod_mqtt sub-system
*
*						        	(c) Copyright 2014-2016, Kingvan.Tong, China
*											 All Rights Reserved
*
* File    : mqtt.h
* By      : Kingvan.Tong  <kingvan@allwinnertech.com>
* Version : V1.00
* time    : 2017-03-20
*********************************************************************************************************
*/
#ifndef __MQTT_API_ENTRY_H__
#define __MQTT_API_ENTRY_H__


typedef struct MQTT_API_ENTRY
{
	int (*ptr_mqtt_start)(void);
	void (*ptr_mqtt_exit)(void);

}mqtt_api_entry_t;


#ifndef USED_BY_MQTTMOD	                        //not used by mod_mqtt module itsef

#define MQTT_ENTRY_TBL      (0xe7400000   )     //this address is depended on the link address of mod_mqtt
#define MQTT_FUNC_ENTRY     ((mqtt_api_entry_t *)MQTT_ENTRY_TBL)

#define mqtt_start			(MQTT_FUNC_ENTRY->ptr_mqtt_start				)
#define mqtt_exit			(MQTT_FUNC_ENTRY->ptr_mqtt_exit					)

#endif

#endif      /* __MQTT_API_ENTRY_H__ */
