#include "list.h"
static app_interface_t * activity_app_interface;
static app_list_t *app_list = NULL;

__s32 APP_plugin(app_interface_t*app_plugin)
{
	if(app_list == NULL && app_plugin != NULL)
	{
		app_list = (app_list_t *)eLIBs_malloc(sizeof(app_list_t));
		if(app_list != NULL)
		{
			app_list->app_interface = app_plugin;
			app_list->next = NULL;
		}
		else
		{
			__wrn("no space\n");
		}
	}
	else
	{
		app_list_t *p = app_list;
		app_list_t *node;
		node = (app_list_t*)eLIBs_malloc(sizeof(app_list_t));
		if(node != NULL)
		{
			while (p)
			{
				if (p->next == NULL)
				{
					p->next = node;
					node->app_interface = app_plugin;
					node->next = NULL;
				}
				p = p->next;
			}
		}

	}
	
}



__s32 APP_Create(char*app_name,void*user_data)
{
	app_list_t*p = app_list;
	if(activity_app_interface == NULL)
	{
		while (p)
		{
			if(strcmp(p->app_interface->info.name,app_name) == 0)
			{
				p->app_interface->ops.create();
				activity_app_interface = p->app_interface;
				return EPDK_OK;
			}
			p = p->next;
		}
		return EPDK_FAIL;
	}
	else
	{
		return EPDK_FAIL;
	}
}
__s32 APP_Destroy(char* app_name)
{
	if(activity_app_interface != NULL)
	{
		activity_app_interface->ops.destroy();
		activity_app_interface = NULL;
	}
}
char *APP_GetName(void)
{
	return activity_app_interface->info.name;
}



__s32 APP_set_connect()
{
}


__s32 APP_Init(void)
{
	//APP_plugin(&app_setting_interface);
	//APP_plugin(&app_music_interface);
}

__s32 APP_BroadcastMsg(__gui_msg_t *msg)
{
#if 1
	if(activity_app_interface != NULL)
	{
		activity_app_interface->ops.msg_prog(msg);
	}
#else
	app_list_t*p = app_list;
	while (p)
	{
		if(p->app_interface->ops.msg_prog != NULL)
		{
			p->app_interface->ops.msg_prog(msg);
		}
		p = p->next;
	}
#endif
}
__s32 APP_Destroy_all(void)
{
	
}

