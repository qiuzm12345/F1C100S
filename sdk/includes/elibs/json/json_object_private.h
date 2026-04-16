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

#ifndef _json_object_private_h_
#define _json_object_private_h_

struct json_object;

/* supported object types */

enum json_type {
  json_type_null,
  json_type_boolean,
  json_type_double,
  json_type_int,
  json_type_object,
  json_type_array,
  json_type_string
};

typedef void (json_object_delete_fn)(struct json_object *o);
typedef int (json_object_to_json_string_fn)(struct json_object *o,
					    struct printbuf *pb);

struct json_object
{
  enum json_type o_type;
  json_object_delete_fn *_delete;
  json_object_to_json_string_fn *_to_json_string;
  int _ref_count;
  struct printbuf *_pb;
  union data {
    int c_boolean;
    double c_double;
    int c_int;
    struct lh_table *c_object;
    struct array_list *c_array;
    char *c_string;
  } o;
};

/* CAW: added for ANSI C iteration correctness */
struct json_object_iter
{
	char *key;
	struct json_object *val;
	struct lh_entry *entry;
};


#endif
