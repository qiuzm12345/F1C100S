#include "epdk.h"
#include "lvgl.h"
#include "lv_font_sft.h"



void sft_font_test(void)
{
    /*Create a style and use the new font*/
    static lv_style_t style1;
    lv_style_copy(&style1, &lv_style_plain);
    style1.text.font = &lv_font_sft; /*Set the base font whcih is concatenated with the others*/

    /*Create a label and set new text*/
    lv_obj_t * label = lv_label_create(lv_disp_get_scr_act(NULL), NULL);
    lv_obj_set_pos(label, 100, 10);
    lv_label_set_style(label, LV_LABEL_STYLE_MAIN, &style1);
    lv_label_set_text(label, "helloworld 你好世界");      /*Use ASCII and Cyrillic letters together*/
}

void ttf_font_test(void)
{
   
}

