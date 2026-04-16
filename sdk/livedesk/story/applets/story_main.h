#ifndef __STORY_MAIN_H__
#define __STORY_MAIN_H__



#define PAGE_REG(name)\
do{\
    extern void REGISTER_##name(void);\
    REGISTER_##name();\
}while(0)


#endif

