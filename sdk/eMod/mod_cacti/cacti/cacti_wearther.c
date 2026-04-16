/*
********************************************************************************
*                                cacti for wearther forecast
*
*                (c) Copyright 2015-2017, All winners Co,Ld.
*                        All Right Reserved
*
* FileName		:  cacti_wearth.c
*
* Author		:  Kingvan  <kingvan@allwinnertech.com>
*
* Date			:  2015/08/03
*
* History:
*		<time> 			<author>	 <version >		<desc>
*	   2015/08/03		Kingvan			1.0			build this file
*
********************************************************************************
*/

#include "cacti_i.h"



static char yahoo_code_0[] = "tornado_day_night.png";
static char yahoo_code_1[] = "thundershowers_day_night.png";
static char yahoo_code_2[] = "hurricane_day_night.png";
static char yahoo_code_3[] = "thundershowers_day_night.png";
static char yahoo_code_4[] = "thundershowers_day_night.png";
static char yahoo_code_5[] = "snow_rain_mix_day_night.png";
static char yahoo_code_6[] = "snow_rain_mix_day_night.png";
static char yahoo_code_7[] = "sleet_mix_day_night.png";
static char yahoo_code_8[] = "freezing_rain_day_night.png";
static char yahoo_code_9[] = "freezing_rain_day_night.png";
static char yahoo_code_10[] = "freezing_rain_day_night.png";
static char yahoo_code_11[] = "thundershowers_day_night.png";
static char yahoo_code_12[] = "thundershowers_day_night.png";
static char yahoo_code_13[] = "flurries_day_night.png";
static char yahoo_code_14[] = "sleet_mix_day_night.png";
static char yahoo_code_15[] = "flurries_day_night.png";
static char yahoo_code_16[] = "snow_day_night.png";
static char yahoo_code_17[] = "hail_day_night.png";
static char yahoo_code_18[] = "sleet_day_night.png";
static char yahoo_code_19[] = "dust_day_night.png";
static char yahoo_code_20[] = "fog_day_night.png";
static char yahoo_code_21[] = "haze_day_night.png";
static char yahoo_code_22[] = "fog_day_night.png";
static char yahoo_code_23[] = "windy_day_night.png";
static char yahoo_code_24[] = "windy_day_night.png";
static char yahoo_code_25[] = "fog_sun_day.png";
static char yahoo_code_26[] = "cloudy_day_night.png";
static char yahoo_code_27[] = "mostly_cloudy_day_night.png";
static char yahoo_code_28[] = "mostly_cloudy_day_night.png";
static char yahoo_code_29[] = "partly_cloudy_night.png";
static char yahoo_code_30[] = "partly_cloudy_day.png";
static char yahoo_code_31[] = "clear_night.png";
static char yahoo_code_32[] = "clear_day.png";
static char yahoo_code_33[] = "fair_night.png";
static char yahoo_code_34[] = "fair_day.png";
static char yahoo_code_35[] = "snow_rain_mix_day_night.png";
static char yahoo_code_36[] = "clear_day.png";
static char yahoo_code_37[] = "scattered_showers_day_night.png";
static char yahoo_code_38[] = "scattered_showers_day_night.png";
static char yahoo_code_39[] = "scattered_showers_day_night.png";
static char yahoo_code_40[] = "scattered_thundershowers_day.png";
static char yahoo_code_41[] = "heavy_snow_day_night.png";
static char yahoo_code_42[] = "snow_rain_mix_day_night.png";
static char yahoo_code_43[] = "heavy_snow_day_night.png";
static char yahoo_code_44[] = "partly_cloudy_day.png";
static char yahoo_code_45[] = "thundershowers_day_night.png";
static char yahoo_code_46[] = "snow_rain_mix_day_night.png";
static char yahoo_code_47[] = "thundershowers_day_night.png";
static char yahoo_code_3200[] = "na.png";
static char* yahoo_codes[] = {yahoo_code_0, yahoo_code_1, yahoo_code_2, yahoo_code_3, yahoo_code_4, yahoo_code_5, yahoo_code_6, yahoo_code_7, yahoo_code_8, yahoo_code_9, yahoo_code_10,
			yahoo_code_11, yahoo_code_12, yahoo_code_13, yahoo_code_14, yahoo_code_15, yahoo_code_16, yahoo_code_17, yahoo_code_18, yahoo_code_19, yahoo_code_20,
			yahoo_code_21, yahoo_code_22, yahoo_code_23, yahoo_code_24, yahoo_code_25, yahoo_code_26, yahoo_code_27, yahoo_code_28, yahoo_code_29, yahoo_code_30,
			yahoo_code_31, yahoo_code_32, yahoo_code_33, yahoo_code_34, yahoo_code_35, yahoo_code_36, yahoo_code_37, yahoo_code_38, yahoo_code_39, yahoo_code_40,
			yahoo_code_41, yahoo_code_42, yahoo_code_43, yahoo_code_44, yahoo_code_45, yahoo_code_46, yahoo_code_47 };


extern int eLIBs_atoi(const char *s);
extern int cacti_memcmp(const void *cs, const void *ct, unsigned int count);
void *cacti_memset(void *s, int c, unsigned int count);
extern unsigned int cacti_strlen(const char *s);
extern char *cacti_strcpy(char *dest, const char *src);
extern char *cacti_strcat(char *dest, const char *src);
extern int cacti_strcmp(const char *cs, const char *ct);
extern char *cacti_strstr(const char *s1, const char *s2);

typedef struct cacti_html_tag
{
	char *content_pos;
	__u32 content_len;

}cacti_wearther_html;

#define TAB_WEARTHER_DAY_1		"<div name=\"wt\" class=\"wt\" id=\"day_1\">"
#define TAB_WEARTHER_DAY_2		"<div name=\"wt\" class=\"wt\" id=\"day_2\">"
#define TAB_WEARTHER_DAY_3		"<div name=\"wt\" class=\"wt\" id=\"day_3\">"
#define TAB_WEARTHER_DAY_4		"<div name=\"wt\" class=\"wt\" id=\"day_4\">"
#define TAB_WEARTHER_DAY_5		"<div name=\"wt\" class=\"wt\" id=\"day_5\">"

#define TAB_WEARTHER_DATE		"<div class=\"wt1\">"
#define TAB_WEARTHER_ICON		"<div class=\"img\">"
#define TAB_WEARTHER_SPEC		"<div class=\"wtpath\">"
#define TAB_WEARTHER_RANGE		"<div class=\"wtwt\">"

#define TAB_WEARTHER_CITY		"<div class=\"wtname\">"
#define TAB_WEARTHER_CHARSET	"charset="
#define TAB_WEARTHER_CUR_CNETI	"alt="
#define TAB_WEARTHER_CUR_HUMID	"alt="

#define TAB_WEARTHER_DAY_END	"</div>"


static __s32 cacti_get_key_value( char* html_str, char* key, char* value )
{
	char* temp;
	int i = 0;

	temp = cacti_strstr(html_str, key);
	if( temp == NULL )
	{
		CACTI_ERR_DEBUG("[wearther]:don't find %s\n", key);
		return -1;
	}

	temp += eLIBs_strlen(key);

	while( (*temp) != '\"' && (*temp) != '\0')
	{
		value[i++] = *temp;
		temp++;
	}
	value[i] = '\0';

	return 0;
}

static void cacti_get_yahoo_icon( char* url, char* yahoo_code )
{
	__s32 id = 0;

	id = eLIBs_atoi(yahoo_code);

	eLIBs_strcpy(url, "https://www.yahoo.com/sy/os/weather/1.0.1/shadow_icon/60x60/");
	if( id >= 0 && id <= 47)
		eLIBs_strcat(url, yahoo_codes[id]);
	else
		eLIBs_strcat(url, yahoo_code_3200);
}

static __s32 cacti_str_replace( char* str, char* src, char* dst )
{
	char* alt;
	char end[64];

	alt = cacti_strstr(str, src);
	if( alt == NULL )
	{
		CACTI_ERR_DEBUG("[wearther]:cacti_str_replace1:%s\n", src);
		return -1;
	}
	alt += cacti_strlen(src);
	cacti_strcpy(end, alt);
	alt = cacti_strstr(str, src);
	if( alt == NULL )
	{
		CACTI_ERR_DEBUG("[wearther]:cacti_str_replace2:%s\n", src);
		return -1;
	}
	alt[0] = '\0';
	cacti_strcat(str, dst);
	cacti_strcat(str, end);

	return 0;
}

static __s32 cacti_get_icon_url( char* html_str, char* url )
{
	char* alt;
	__s32 index = 0;

	alt = cacti_strstr(html_str, "src=\'");
	if( alt == NULL )
	{
		CACTI_ERR_DEBUG("[wearther]:cacti_get_icon_url\n");
		return -1;
	}

	index = 0;
	alt += 5;
	while((*alt) != '\'')
	{
		url[index++] = *alt;
		alt++;
	}
	url[index] = '\0';

	return 0;
}

static __s32 cacti_get_cur_cneti_humid( char* html_str, char* cneti, char* humid )
{
	char* alt;
	__s32 index = 0;

	alt = cacti_strstr(html_str, "alt=\"");
	if( alt == NULL )
	{
		CACTI_ERR_DEBUG("[wearther]:cacti_get_cur_cneti_humid1\n");
		return -1;
	}

	index = 0;
	alt += 5;
	while((*alt) != '\"')
	{
		cneti[index++] = *alt;
		alt++;
	}
	cneti[index] = '\0';


	alt = cacti_strstr(alt, "alt=\"");
	if( alt == NULL )
	{
		CACTI_ERR_DEBUG("[wearther]:cacti_get_cur_cneti_humid2\n");
		return -1;
	}

	index = 0;
	alt += 5;
	while((*alt) != '\"')
	{
		humid[index++] = *alt;
		alt++;
	}
	humid[index] = '\0';

	return 0;
}

static __s32 cacti_get_unit_content( cacti_wearther_html* unit, char* content )
{
	__s32 cnt = 0;
	__s32 index = 0;
	__s32 start_content = 0;


	while( cnt < unit->content_len )
	{
		if( unit->content_pos[cnt] == '<' )
			start_content++;
		else if( unit->content_pos[cnt] == '>' )
			start_content--;

		if( start_content == 0 &&
			unit->content_pos[cnt] != '\r' &&
			unit->content_pos[cnt] != '\n' &&
			unit->content_pos[cnt] != '\t' &&
			unit->content_pos[cnt] != '>' &&
			unit->content_pos[cnt] != ' ' )
		{
			content[index++] = unit->content_pos[cnt];
		}

		cnt++;
	}

	return 0;

}

static __s32 cacti_get_unit( char* content, cacti_wearther_html* unit )
{
	char *pos;
	__s32 len = 0;

	unit->content_pos = cacti_strstr(content, "<");
	if( unit->content_pos == NULL )
	{
		CACTI_ERR_DEBUG("[wearther]:cacti_get_unit\n");
		return -1;
	}
	pos = unit->content_pos;

	while( (*pos) != '>')
	{
		if( (*pos) == '\0' )
		{
			CACTI_ERR_DEBUG("[wearther]:cacti_get_unit\n");
			return -1;
		}
		len++;
		pos++;
	}
	len++;

	unit->content_len = len;

	return 0;
}

static __s32 cacti_get_main_key( char* content, char* main_key, int key_max )
{
	__s32 index = 0;

	if( content[0] != '<' )
		return -1;

	while( (*content) != ' ' && (*content) != '>' && index < key_max )
	{
		if( (*content) != '<')
		{
			main_key[index++] = *content;
		}
		content++;
	}

	if( index == key_max )
		return -1;
	else
		return 0;
}

static __s32 cacti_fined_key_content( cacti_wearther_html* ret, char* html_str, char* key )
{
	__s32 ret_unit;
	__s32 ret_main_key;
	cacti_wearther_html unit;
	char* temp_pos;
	char start_key[8] = {0};
	char end_key[10] = {0};
	__s32 key_cnt = 0;

	ret->content_len = 0;
	ret->content_pos = cacti_strstr(html_str, key);
	if( ret->content_pos == NULL )
	{
		CACTI_ERR_DEBUG("[wearther]:don't fined:%s\n", key);
		return -1;
	}
	temp_pos = ret->content_pos;

	ret_main_key = cacti_get_main_key(ret->content_pos, start_key, 7);
	if( ret_main_key )
	{
		CACTI_ERR_DEBUG("[wearther]:don't fined main_key\n");
		return -1;
	}
	cacti_strcpy(end_key, "/");
	cacti_strcat(end_key, start_key);

	do
	{
		char temp_key[16] = {0};

		ret_unit = cacti_get_unit(temp_pos, &unit);
		if( ret_unit == -1 )
			return -1;

		ret_main_key = cacti_get_main_key(unit.content_pos, temp_key, 7);
		if( ret_main_key )
		{
			CACTI_ERR_DEBUG("[wearther]:don't fined main_key\n");
			return -1;
		}

		if( cacti_strcmp(start_key, temp_key) == 0 )
		{
			key_cnt++;
		}
		else if( cacti_strcmp(end_key, temp_key) == 0 )
		{
			key_cnt--;
		}
		temp_pos = unit.content_pos+unit.content_len;

	}while(key_cnt);

	//<1234>6</1>
	ret->content_len = (unit.content_pos+unit.content_len)-ret->content_pos;


	return 0;
}

cacti_wearther_5days* cacti_net_wearther(void)
{
	char *html_content;
	__s32 day_cnt = 0, html_size;
	char icon_url[128] = {0};
	cacti_wearther_5days* days5 = NULL;
	char* tab[5] = {TAB_WEARTHER_DAY_1, TAB_WEARTHER_DAY_2, TAB_WEARTHER_DAY_3, TAB_WEARTHER_DAY_4, TAB_WEARTHER_DAY_5};
	cacti_wearther_html wearth_city_content;
	cacti_wearther_html wearth_day_content;
	cacti_wearther_html wearth_wt1_content;
	cacti_wearther_html wearth_wtpath_content;
	cacti_wearther_html wearth_wtwt_content;
	__s32 try_icon = 0;

	//得到所以的省份
	//http://www.tianqi.com/weather.php?a=getZoneInfo&type=0
	//通过省份获得城市                                                                                                                                         20是湖北
	//http://www.tianqi.com/weather.php?a=getZoneInfo&type=1&pid=20&callback=getcityFun1
	//通过省份和城市获得县                                                                                                                              2010是恩施 20是湖北
	//http://www.tianqi.com/weather.php?a=getZoneInfo&type=2&cid=2010&pid=20&callback=getzoneFun1
	//http://i.tianqi.com/index.php?c=code&id=19&py=huangpi

	html_content = cacti_net_get_html_text("http://i.tianqi.com/index.php?c=code&id=19", &html_size);
	if( html_content == NULL )
		return NULL;

	days5 = malloc(sizeof(cacti_wearther_5days));
	if( days5 == NULL )
	{
		CACTI_ERR_DEBUG("[wearther]:malloc fail\n");
		cacti_net_free_html_text(html_content);
		return NULL;
	}
	cacti_memset(days5, 0, sizeof(cacti_wearther_5days));

	if( cacti_strstr(html_content, "charset=utf-8") )
		cacti_strcpy( days5->charset, "utf-8" );
	else
		cacti_strcpy( days5->charset, "gbk" );

	if( -1 == cacti_fined_key_content( &wearth_city_content, html_content, TAB_WEARTHER_CITY ) )
	{
		CACTI_ERR_DEBUG("[wearther]:get fail1:%s\n", html_content);
		cacti_net_free_html_text(html_content);
		cacti_net_wearther_free(days5);
		return NULL;
	}
	cacti_get_unit_content( &wearth_city_content, days5->city );

	for( day_cnt = 0; day_cnt < 5; day_cnt++ )
	{
		if( -1 == cacti_fined_key_content( &wearth_day_content, html_content, tab[day_cnt] ))
		{
			CACTI_ERR_DEBUG("[wearther]:get fail2:%s\n", html_content);
			cacti_net_free_html_text(html_content);
			cacti_net_wearther_free(days5);
			return NULL;
		}
		if( -1 == cacti_fined_key_content( &wearth_wt1_content, wearth_day_content.content_pos, TAB_WEARTHER_DATE ))
		{
			CACTI_ERR_DEBUG("[wearther]:get fail3:%s\n", html_content);
			cacti_net_free_html_text(html_content);
			cacti_net_wearther_free(days5);
			return NULL;
		}
		cacti_get_unit_content( &wearth_wt1_content, days5->wearther_day[day_cnt].date );

		cacti_get_icon_url( wearth_wt1_content.content_pos, icon_url );
		cacti_str_replace( icon_url, "tianqibig", "tqicon2" );
		for(try_icon = 0; try_icon < 3; try_icon++)
		{
			days5->wearther_day[day_cnt].wearcher_icon = cacti_net_get_octet_stream(icon_url, &days5->wearther_day[day_cnt].wearcher_icon_size);
			if(days5->wearther_day[day_cnt].wearcher_icon != NULL)
			{
				break;
			}
		}

		if( -1 == cacti_fined_key_content( &wearth_wtpath_content, wearth_day_content.content_pos, TAB_WEARTHER_SPEC ))
		{
			CACTI_ERR_DEBUG("[wearther]:get fail4:%s\n", html_content);
			cacti_net_free_html_text(html_content);
			cacti_net_wearther_free(days5);
			return NULL;
		}
		cacti_get_unit_content( &wearth_wtpath_content, days5->wearther_day[day_cnt].wearcher_spec );


		if( -1 == cacti_fined_key_content( &wearth_wtwt_content, wearth_day_content.content_pos, TAB_WEARTHER_RANGE ))
		{
			CACTI_ERR_DEBUG("[wearther]:get fail5:%s\n", html_content);
			cacti_net_free_html_text(html_content);
			cacti_net_wearther_free(days5);
			return NULL;
		}
		cacti_get_unit_content( &wearth_wtwt_content, days5->wearther_day[day_cnt].range_centigrade );
	}

	cacti_get_cur_cneti_humid(html_content, days5->cur_centigrade, days5->cur_humidity);

	cacti_net_free_html_text(html_content);

	return days5;
}

cacti_wearther_5days* cacti_net_wearther_ext(int day)
{
	char *html_content;
	__s32 day_cnt = 0, html_size;
	char icon_url[128] = {0};
	cacti_wearther_5days* days5 = NULL;
	char* tab[5] = {TAB_WEARTHER_DAY_1, TAB_WEARTHER_DAY_2, TAB_WEARTHER_DAY_3, TAB_WEARTHER_DAY_4, TAB_WEARTHER_DAY_5};
	cacti_wearther_html wearth_city_content;
	cacti_wearther_html wearth_day_content;
	cacti_wearther_html wearth_wt1_content;
	cacti_wearther_html wearth_wtpath_content;
	cacti_wearther_html wearth_wtwt_content;
	__s32 try_icon = 0;

	day = ((day>5)?5:day);

	html_content = cacti_net_get_html_text("http://i.tianqi.com/index.php?c=code&id=19", &html_size);
	if( html_content == NULL )
		return NULL;

	days5 = malloc(sizeof(cacti_wearther_5days));
	if( days5 == NULL )
	{
		CACTI_ERR_DEBUG("[wearther]:malloc fail\n");
		cacti_net_free_html_text(html_content);
		return NULL;
	}
	cacti_memset(days5, 0, sizeof(cacti_wearther_5days));

	if( cacti_strstr(html_content, "charset=utf-8") )
		cacti_strcpy( days5->charset, "utf-8" );
	else
		cacti_strcpy( days5->charset, "gbk" );

	if( -1 == cacti_fined_key_content( &wearth_city_content, html_content, TAB_WEARTHER_CITY ) )
	{
		CACTI_ERR_DEBUG("[wearther]:get fail1:%s\n", html_content);
		cacti_net_free_html_text(html_content);
		cacti_net_wearther_free(days5);
		return NULL;
	}
	cacti_get_unit_content( &wearth_city_content, days5->city );

	for( day_cnt = 0; day_cnt < day; day_cnt++ )
	{
		if( -1 == cacti_fined_key_content( &wearth_day_content, html_content, tab[day_cnt] ))
		{
			CACTI_ERR_DEBUG("[wearther]:get fail2:%s\n", html_content);
			cacti_net_free_html_text(html_content);
			cacti_net_wearther_free(days5);
			return NULL;
		}

		if( -1 == cacti_fined_key_content( &wearth_wt1_content, wearth_day_content.content_pos, TAB_WEARTHER_DATE ))
		{
			CACTI_ERR_DEBUG("[wearther]:get fail3:%s\n", html_content);
			cacti_net_free_html_text(html_content);
			cacti_net_wearther_free(days5);
			return NULL;
		}
		cacti_get_unit_content( &wearth_wt1_content, days5->wearther_day[day_cnt].date );

		cacti_get_icon_url( wearth_wt1_content.content_pos, icon_url );
		cacti_str_replace( icon_url, "tianqibig", "tqicon2" );
		for(try_icon = 0; try_icon < 3; try_icon++)
		{
			days5->wearther_day[day_cnt].wearcher_icon = cacti_net_get_octet_stream(icon_url, &days5->wearther_day[day_cnt].wearcher_icon_size);
			if(days5->wearther_day[day_cnt].wearcher_icon != NULL)
			{
				break;
			}
		}

		if( -1 == cacti_fined_key_content( &wearth_wtpath_content, wearth_day_content.content_pos, TAB_WEARTHER_SPEC ))
		{
			CACTI_ERR_DEBUG("[wearther]:get fail4:%s\n", html_content);
			cacti_net_free_html_text(html_content);
			cacti_net_wearther_free(days5);
			return NULL;
		}
		cacti_get_unit_content( &wearth_wtpath_content, days5->wearther_day[day_cnt].wearcher_spec );


		if( -1 == cacti_fined_key_content( &wearth_wtwt_content, wearth_day_content.content_pos, TAB_WEARTHER_RANGE ))
		{
			CACTI_ERR_DEBUG("[wearther]:get fail5:%s\n", html_content);
			cacti_net_free_html_text(html_content);
			cacti_net_wearther_free(days5);
			return NULL;
		}
		cacti_get_unit_content( &wearth_wtwt_content, days5->wearther_day[day_cnt].range_centigrade );
	}

	cacti_get_cur_cneti_humid(html_content, days5->cur_centigrade, days5->cur_humidity);

	cacti_net_free_html_text(html_content);

	return days5;
}

void cacti_net_wearther_free(cacti_wearther_5days* wearther)
{
	__s32 i = 0;
	if( wearther != NULL )
	{
		for( i = 0; i < 5; i++ )
		{
			if(wearther->wearther_day[i].wearcher_icon)
				cacti_net_free_octet_stream(wearther->wearther_day[i].wearcher_icon);
		}
		free(wearther);
	}
}

//https://www.yahoo.com/sy/os/weather/1.0.1/shadow_icon/60x60/fog_sun_day@2x.png
//https://www.yahoo.com/sy/os/weather/1.0.1/shadow_icon/60x60/fog_sun_day.png

                                              // clear_day.png
                                              // clear_night.png
// cloudy_day_night.png
// dust_day_night.png
                                              // fair_day.png
                                              // fair_night.png
// flurries_day_night.png
// fog_day_night.png
                                              // fog_sun_day.png
                                              // fog_moon_night.png
// freezing_rain_day_night.png
// hail_day_night.png
// haze_day_night.png
// heavy_rain_day_night.png-----------------------------------------------------------------------null
// heavy_snow_day_night.png
// hurricane_day_night.png
// light_rain_day_night.png-----------------------------------------------------------------------null
// mostly_cloudy_day_night.png
                                              // partly_cloudy_day.png
                                              // partly_cloudy_night.png
// rain_day_night.png
// scattered_showers_day_night.png
                                              // scattered_thundershowers_day.png
                                              // scattered_thundershowers_night.png
// sleet_day_night.png
// sleet_mix_day_night.png
// smoky_day_night.png----------------------------------------------------------------------------null
// snow_day_night.png
// snow_rain_mix_day_night.png
// thundershowers_day_night.png
// tornado_day_night.png
// windy_day_night.png

// na.png

cacti_wearther_5days* cacti_net_wearther_yahoo(int day)
{
	//<div class="weather" data-woeid="2161853"
	//https://www.yahoo.com/news/weather/

	//http://query.yahooapis.com/v1/public/yql?q=select%20*%20from%20%20+%20weather.forecast%20where%20woeid%20=%202161853

	//https://www.yahoo.com/sy/os/weather/1.0.1/shadow_icon/60x60/fog_sun_day@2x.png
	//https://www.yahoo.com/sy/os/weather/1.0.1/shadow_icon/60x60/fog_sun_day.png

	//C=(5*(F-32))/9
	char url[128] = {0};
	char *html_content;
	char *woeid = NULL, *temp = NULL;
	__s32 day_cnt = 0, html_size;
	__s32 try_cnt = 0;
	cacti_wearther_5days* days5 = NULL;
	cacti_wearther_html wearth_city_content;
	char yahoo_date[16]={0}, yahoo_day[8]={0}, yahoo_temp[4]={0}, yahoo_high[4]={0}, yahoo_low[4]={0}, yahoo_text[32]={0}, yahoo_code[32] = {0};

	day = ((day>5)?5:day);

	html_content = cacti_net_get_html_text("https://www.yahoo.com/news/weather/", &html_size);
	if( html_content == NULL )
	{
		CACTI_ERR_DEBUG("[wearther]:open yahoo fail!\n");
		return NULL;
	}

	__log("open yahoo ok\n");

	woeid = cacti_strstr(html_content, "<div class=\"weather\" data-woeid=\"");
	if( woeid == NULL )
	{
		CACTI_ERR_DEBUG("[wearther]:find woeid fail!\n");
		cacti_net_free_html_text(html_content);
		return NULL;
	}
	woeid += eLIBs_strlen("<div class=\"weather\" data-woeid=\"");
	temp = cacti_strstr(woeid, "\"");
	*temp = '\0';
	if( eLIBs_strlen(woeid) >= 10 )
	{
		CACTI_ERR_DEBUG("[wearther]:find woeid fail!\n");
		cacti_net_free_html_text(html_content);
		return NULL;
	}

	CACTI_ERR_DEBUG("[wearther]:find woeid:%s\n", woeid);
	eLIBs_sprintf(url, "https://query.yahooapis.com/v1/public/yql?q=select%%20*%%20from%%20%%20+%%20weather.forecast%%20where%%20woeid%%20=%%20%s", woeid);

	cacti_net_free_html_text(html_content);

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

	try_cnt = 0;
	html_content = cacti_net_get_html_text(url, &html_size);
	while( try_cnt++ < 3 && html_content == NULL )
	{
		CACTI_ERR_DEBUG("[wearther]:try get yahoo weather!\n");
		html_content = cacti_net_get_html_text(url, &html_size);
	}
	if( html_content == NULL )
	{
		CACTI_ERR_DEBUG("[wearther]:open yahoo weather fail!\n");
		return NULL;
	}

	__log("open yahoo weather ok\n");

	days5 = malloc(sizeof(cacti_wearther_5days));
	if( days5 == NULL )
	{
		CACTI_ERR_DEBUG("[wearther]:malloc fail\n");
		cacti_net_free_html_text(html_content);
		return NULL;
	}
	cacti_memset(days5, 0, sizeof(cacti_wearther_5days));

	if( cacti_strstr(html_content, "encoding=\"UTF-8\"") )
		cacti_strcpy( days5->charset, "utf-8" );
	else
		cacti_strcpy( days5->charset, "gbk" );

	if( -1 == cacti_fined_key_content( &wearth_city_content, html_content, "<title>" ) )
	{
		CACTI_ERR_DEBUG("[wearther]:get fail1:%s\n", html_content);
		cacti_net_free_html_text(html_content);
		cacti_net_wearther_free(days5);
		return NULL;
	}
	cacti_get_unit_content( &wearth_city_content, days5->city );
	__log("[wearther]:get city:%s\n", days5->city);


	temp = cacti_strstr(html_content, "yweather:condition xmlns:yweather=\"http://xml.weather.yahoo.com/ns/rss/1.0\"");
	if( temp == NULL )
	{
		CACTI_ERR_DEBUG("[wearther]:get yweather fail\n");
		cacti_net_free_html_text(html_content);
		cacti_net_wearther_free(days5);
		return NULL;
	}

	cacti_get_key_value(temp, "temp=\"", yahoo_temp);
	eLIBs_sprintf(days5->cur_centigrade, "%d", (5*(eLIBs_atoi(yahoo_temp)-32))/9);

	for( day_cnt = 0; day_cnt < day; day_cnt++ )
	{
		temp = cacti_strstr(temp, "yweather:forecast xmlns:yweather=\"http://xml.weather.yahoo.com/ns/rss/1.0\"");
		if( temp == NULL )
		{
			CACTI_ERR_DEBUG("[wearther]:get yweather fail\n");
			cacti_net_free_html_text(html_content);
			cacti_net_wearther_free(days5);
			return NULL;
		}

		cacti_get_key_value(temp, "date=\"", yahoo_date);
		cacti_get_key_value(temp, "day=\"", yahoo_day);
		cacti_get_key_value(temp, "high=\"", yahoo_high);
		cacti_get_key_value(temp, "low=\"", yahoo_low);
		cacti_get_key_value(temp, "text=\"", yahoo_text);
		cacti_get_key_value(temp, "code=\"", yahoo_code);

		eLIBs_sprintf( days5->wearther_day[day_cnt].wearcher_spec, "%s", yahoo_text);
		eLIBs_sprintf( days5->wearther_day[day_cnt].range_centigrade, "%d~%d", (5*(eLIBs_atoi(yahoo_high)-32))/9, (5*(eLIBs_atoi(yahoo_low)-32))/9);
		eLIBs_sprintf( days5->wearther_day[day_cnt].date, "%s %s", yahoo_date, yahoo_day);

		__log("%s %s %s\n", days5->wearther_day[day_cnt].wearcher_spec, days5->wearther_day[day_cnt].range_centigrade, days5->wearther_day[day_cnt].date);

		cacti_get_yahoo_icon( url, yahoo_code );
		days5->wearther_day[day_cnt].wearcher_icon = cacti_net_get_octet_stream(url, &days5->wearther_day[day_cnt].wearcher_icon_size);
		if( days5->wearther_day[day_cnt].wearcher_icon == NULL )
		{
			CACTI_ERR_DEBUG("[wearther]:icon fail, %s\n", url);
		}
		else
		{
			if( days5->wearther_day[day_cnt].wearcher_icon_size < 100 )
			{
				CACTI_ERR_DEBUG("[wearther]:icon fail, %s\n", url);
				cacti_net_free_octet_stream(days5->wearther_day[day_cnt].wearcher_icon);
				days5->wearther_day[day_cnt].wearcher_icon = NULL;
			}
		}

		temp += 32;
	}

	cacti_net_free_html_text(html_content);

	return days5;
}







