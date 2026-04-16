/*
********************************************************************************
*                                json
*
*                (c) Copyright 20011-2015, All winners Co,Ld.
*                        All Right Reserved
*
* Author		:  Kingvan  <kingvan@allwinnertech.com>
*
* Date			:  2015/05/19
*
* History:
*		<time> 			<author>	 <version >		<desc>
*	   2015/05/19		Kingvan			1.0			build this file
*
********************************************************************************
*/

#ifndef _json_util_h_
#define _json_util_h_

#include "json_object.h"



#define JSON_FILE_BUF_SIZE 4096

/* utility functions */
extern struct json_object* json_object_from_file(char *filename);
extern int json_object_to_file(char *filename, struct json_object *obj);



#endif
