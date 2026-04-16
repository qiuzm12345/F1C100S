#ifndef __MANAGER_CONFIG_H__
#define __MANAGER_CONFIG_H__

typedef enum Page_Type_e
{
    PAGE_NONE = 0,//保留
		
    PAGE_HOME,//此应用将作为桌面
    PAGE_SETTING,
    PAGE_MUSIC,
    PAGE_MOVIE,

    PAGE_EXAMPLE,
    PAGE_MAX//保留
} Page_Type;

#endif

