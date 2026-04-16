#include "epdk.h"

int test2(int argc, char **argv)
{
	struct json_object *new_obj, *body_obj, *header_obj, *page_obj, *catas_obj;
	int i = 0;

	MC_SET_DEBUG(1);

	new_obj = json_tokener_parse("{\"body\":{\"catas\":[{\"id\":\"5\",\"name\":\"\\u542c\\u513f\\u6b4c\",\"type\":\"a\",\"hasseq\":\"1\",\"cnt\":\"0\"},{\"id\":\"6\",\"name\":\"\\u542c\\u6545\\u4e8b\",\"type\":\"a\",\"hasseq\":\"1\",\"cnt\":\"0\"},{\"id\":\"7\",\"name\":\"\\u6545\\u4e8b\\u89c6\\u9891\",\"type\":\"v\",\"hasseq\":\"1\",\"cnt\":\"0\"},{\"id\":\"8\",\"name\":\"\\u513f\\u6b4c\\u89c6\\u9891\",\"type\":\"v\",\"hasseq\":\"1\",\"cnt\":\"0\"},{\"id\":\"16\",\"name\":\"\\u542c\\u82f1\\u8bed\",\"type\":\"a\",\"hasseq\":\"1\",\"cnt\":\"1948\"},{\"id\":\"26\",\"name\":\"\\u770b\\u52a8\\u753b\",\"type\":\"v\",\"hasseq\":\"0\",\"cnt\":\"10\"},{\"id\":\"28\",\"name\":\"\\u5b66\\u672c\\u9886\",\"type\":\"v\",\"hasseq\":\"0\",\"cnt\":\"5\"},{\"id\":\"31\",\"name\":\"\\u542c\\u8bf5\\u8bfb\",\"type\":\"a\",\"hasseq\":\"1\",\"cnt\":\"0\"},{\"id\":\"32\",\"name\":\"\\u542c\\u5c0f\\u8bf4\",\"type\":\"a\",\"hasseq\":\"0\",\"cnt\":\"184\"}]},\"header\":{\"retMessage\":\"ok\",\"retStatus\":200},\"page\":[]}");
  
	__log("\n");
	{
		json_object_object_foreach(new_obj, key, val) 
		__log("%s: %s\n", key, json_object_to_json_string(val));
	}

	body_obj = json_object_object_get(new_obj, "body");

	header_obj = json_object_object_get(new_obj, "header");
	{
		json_object_object_foreach(header_obj, key, val) 
		__log("%s: %s\n", key, json_object_to_json_string(val));
	}

	page_obj = json_object_object_get(new_obj, "page");

	catas_obj = json_object_object_get(body_obj, "catas");
	
	__log("\n\n");
	for(i=0; i < json_object_array_length(catas_obj); i++)
	{
		struct json_object *obj = json_object_array_get_idx(catas_obj, i);
		{
			json_object_object_foreach(obj, key, val) 
			__log("%s: %s\n", key, /*json_object_get_string(val)*/json_object_to_json_string(val));
		}
		__log("\n");
	}
  
	json_object_put(new_obj);

	return 0;
}
