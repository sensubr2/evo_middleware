#include <string.h>
#include "nds/xstd.h"

#include "gsa_cmdc_plugin_mock_resp.h"
#include "systemstring.h"
#include "systemlang.h"
#include "system_common.h"
#include "cmdc_api.h"
#include "cmdc_property.h"
#include "cmdc_api_pb.h"

on_demand_elements f_on_demand[10];


SYSTEMLANG_ISO639 od_lang = (SYSTEMLANG_ISO639) SYSTEMLANG_TO_NUMBER('e', 'n', 'g');


void set_elements_on_demand_1(void)
{
    uint32_t i = 0;
    SYSTEM_STATUS status;

    f_on_demand[i].num_of_elements= 20;

    char episode_title[]="Friends";
    status=SYSTEMSTRING_CreateLong(episode_title,(uint16_t)strlen((char *)episode_title), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].episode_title);

    char locator_s[]="4a023e8a1dc";
    status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].locator);


    f_on_demand[i].duration=180000;

       f_on_demand[i].price =  10;

    f_on_demand[i].star_rating=4;

    char genre_s[]="Comedy";
    SYSTEMSTRING_CreateLong(genre_s,(uint16_t)strlen((char *)genre_s), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].genre);

    char nibbles[]="BC";
    SYSTEMSTRING_CreateLong(nibbles,(uint16_t)strlen((char *)nibbles), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].user_nibbles);

    f_on_demand[i].parental_rating=5;/*0 to 15*/

    f_on_demand[i].production_year=2010;

    f_on_demand[i].added_time=1318480365000;

    f_on_demand[i].season_number=8;

    f_on_demand[i].episode_number=3;

    char uri_w[]="www.imdb.com/friends";
    SYSTEMSTRING_CreateLong(uri_w,(uint16_t)strlen((char *)uri_w), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].thumbnail_url);

   f_on_demand[i].adult=CMDC_API_BOOLEAN_FALSE;

   f_on_demand[i].video_format=CMDC_API_CONTENT_VIDEO_FORMAT_HD;

   f_on_demand[i].audio_type=CMDC_API_AUDIO_TYPE_STEREO;

    f_on_demand[i].source = CMDC_API_CONTENT_SOURCE_VOD;

    f_on_demand[i].type=CMDC_API_CONTENT_TYPE_INSTANCE;

    status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].c_locator);

    f_on_demand[i].catch_up=CMDC_API_BOOLEAN_FALSE;

}

void set_elements_on_demand_2(void)
{

    SYSTEM_STATUS status;

    int i=1;

	f_on_demand[i].num_of_elements= 20;
    
    char episode_title[]="Spiderman";
    status=SYSTEMSTRING_CreateLong(episode_title,(uint16_t)strlen((char *)episode_title), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].episode_title);

    char locator_s[]="4a023e8a1dc";
    status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].locator);

 

    f_on_demand[i].duration=180000;

        f_on_demand[i].price =  12;

    f_on_demand[i].star_rating=5;

    char genre_s[]="Action";
    SYSTEMSTRING_CreateLong(genre_s,(uint16_t)strlen((char *)genre_s), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].genre);

    char nibbles[]="BC";
    SYSTEMSTRING_CreateLong(nibbles,(uint16_t)strlen((char *)nibbles), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].user_nibbles);

    f_on_demand[i].parental_rating=1;/*0 to 15*/

    f_on_demand[i].production_year= 2066;

    f_on_demand[i].added_time=1318485678000;

    f_on_demand[i].season_number=1;

    f_on_demand[i].episode_number=3;

    char uri_w[]="www.imdb.com/spiderman";
    SYSTEMSTRING_CreateLong(uri_w,(uint16_t)strlen((char *)uri_w), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].thumbnail_url);

   f_on_demand[i].adult=CMDC_API_BOOLEAN_FALSE;

   f_on_demand[i].video_format=CMDC_API_CONTENT_VIDEO_FORMAT_HD;

   f_on_demand[i].audio_type=CMDC_API_AUDIO_TYPE_STEREO;

    f_on_demand[i].source = CMDC_API_CONTENT_SOURCE_VOD;

    f_on_demand[i].type=CMDC_API_CONTENT_TYPE_INSTANCE;
    
	status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].c_locator);

	f_on_demand[i].catch_up=CMDC_API_BOOLEAN_FALSE;
}


void set_elements_on_demand_3(void)
{

    SYSTEM_STATUS status;
    int i=2;

	f_on_demand[i].num_of_elements= 20;
    

    char episode_title[]="superman";
    status=SYSTEMSTRING_CreateLong(episode_title,(uint16_t)strlen((char *)episode_title), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].episode_title);

    char locator_s[]="4a023e8a1dc";
    status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].locator);

 

    f_on_demand[i].duration=180000;

        f_on_demand[i].price =  40;

    f_on_demand[i].star_rating=4;

    char genre_s[]="Action";
    SYSTEMSTRING_CreateLong(genre_s,(uint16_t)strlen((char *)genre_s), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].genre);

    char nibbles[]="BC";
    SYSTEMSTRING_CreateLong(nibbles,(uint16_t)strlen((char *)nibbles), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].user_nibbles);

    f_on_demand[i].parental_rating=9;/*0 to 15*/

    f_on_demand[i].production_year= 2065;

    f_on_demand[i].added_time=13184836789000;

    f_on_demand[i].season_number=5;

    f_on_demand[i].episode_number=7;

    char uri_w[]="www.imdb.com/superman";
    SYSTEMSTRING_CreateLong(uri_w,(uint16_t)strlen((char *)uri_w), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].thumbnail_url);

   f_on_demand[i].adult=CMDC_API_BOOLEAN_FALSE;

   f_on_demand[i].video_format=CMDC_API_CONTENT_VIDEO_FORMAT_HD;

   f_on_demand[i].audio_type=CMDC_API_AUDIO_TYPE_STEREO;

    f_on_demand[i].source = CMDC_API_CONTENT_SOURCE_VOD;

    f_on_demand[i].type=CMDC_API_CONTENT_TYPE_INSTANCE;
    
	status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].c_locator);

	f_on_demand[i].catch_up=CMDC_API_BOOLEAN_FALSE;
}

void set_elements_on_demand_4(void)
{

    SYSTEM_STATUS status;

    int i=3;

	f_on_demand[i].num_of_elements= 20;
    
    char episode_title[]="Friends";
    status=SYSTEMSTRING_CreateLong(episode_title,(uint16_t)strlen((char *)episode_title), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].episode_title);

    char locator_s[]="4a023e8a1dc";
    status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].locator);

 

    f_on_demand[i].duration=180000;

        f_on_demand[i].price =  40;

    f_on_demand[i].star_rating=4;

    char genre_s[]="Comedy";
    SYSTEMSTRING_CreateLong(genre_s,(uint16_t)strlen((char *)genre_s), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].genre);

    char nibbles[]="BC";
    SYSTEMSTRING_CreateLong(nibbles,(uint16_t)strlen((char *)nibbles), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].user_nibbles);

    f_on_demand[i].parental_rating=5;/*0 to 15*/

    f_on_demand[i].production_year=2010;

    f_on_demand[i].added_time=1318480365000;

    f_on_demand[i].season_number=8;

    f_on_demand[i].episode_number=3;

    char uri_w[]="www.imdb.com/friends";
    SYSTEMSTRING_CreateLong(uri_w,(uint16_t)strlen((char *)uri_w), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].thumbnail_url);

   f_on_demand[i].adult=CMDC_API_BOOLEAN_FALSE;

   f_on_demand[i].video_format=CMDC_API_CONTENT_VIDEO_FORMAT_HD;

   f_on_demand[i].audio_type=CMDC_API_AUDIO_TYPE_STEREO;

    f_on_demand[i].source = CMDC_API_CONTENT_SOURCE_VOD;

    f_on_demand[i].type=CMDC_API_CONTENT_TYPE_INSTANCE;
    
	status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].c_locator);

	f_on_demand[i].catch_up=CMDC_API_BOOLEAN_FALSE;
}

void set_elements_on_demand_5(void)
{

    SYSTEM_STATUS status;

    int i=4;

	f_on_demand[i].num_of_elements= 20;
    
    char episode_title[]="Khakee";
    status=SYSTEMSTRING_CreateLong(episode_title,(uint16_t)strlen((char *)episode_title), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].episode_title);

    char locator_s[]="4a023e8a1dc";
    status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].locator);

 

    f_on_demand[i].duration=180000;

        f_on_demand[i].price =  2;

    f_on_demand[i].star_rating=4;

    char genre_s[]="Action";
    SYSTEMSTRING_CreateLong(genre_s,(uint16_t)strlen((char *)genre_s), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].genre);

    char nibbles[]="BC";
    SYSTEMSTRING_CreateLong(nibbles,(uint16_t)strlen((char *)nibbles), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].user_nibbles);

    f_on_demand[i].parental_rating=7;/*0 to 15*/

    f_on_demand[i].production_year= 2068;

    f_on_demand[i].added_time=1318842369000;

    f_on_demand[i].season_number=1;

    f_on_demand[i].episode_number=1;

    char uri_w[]="www.imdb.com/khakee";
    SYSTEMSTRING_CreateLong(uri_w,(uint16_t)strlen((char *)uri_w), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].thumbnail_url);

   f_on_demand[i].adult=CMDC_API_BOOLEAN_FALSE;

   f_on_demand[i].video_format=CMDC_API_CONTENT_VIDEO_FORMAT_HD;

   f_on_demand[i].audio_type=CMDC_API_AUDIO_TYPE_STEREO;

    f_on_demand[i].source = CMDC_API_CONTENT_SOURCE_VOD;

    f_on_demand[i].type=CMDC_API_CONTENT_TYPE_INSTANCE;
    
	status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].c_locator);

	f_on_demand[i].catch_up=CMDC_API_BOOLEAN_FALSE;
}

void set_elements_on_demand_6(void)
{

    SYSTEM_STATUS status;
    int i=5;

	f_on_demand[i].num_of_elements= 20;
    

    char episode_title[]="toystory";
    status=SYSTEMSTRING_CreateLong(episode_title,(uint16_t)strlen((char *)episode_title), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].episode_title);

    char locator_s[]="4a023e8a1dc";
    status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].locator);

 

    f_on_demand[i].duration=180000;

        f_on_demand[i].price =  13;

    f_on_demand[i].star_rating=2;

    char genre_s[]="Drama";
    SYSTEMSTRING_CreateLong(genre_s,(uint16_t)strlen((char *)genre_s), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].genre);

    char nibbles[]="BC";
    SYSTEMSTRING_CreateLong(nibbles,(uint16_t)strlen((char *)nibbles), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].user_nibbles);

    f_on_demand[i].parental_rating=5;/*0 to 15*/

    f_on_demand[i].production_year=2003;

    f_on_demand[i].added_time=1318480365000;

    f_on_demand[i].season_number=1;

    f_on_demand[i].episode_number=1;

    char uri_w[]="www.imdb.com/toystory";
    SYSTEMSTRING_CreateLong(uri_w,(uint16_t)strlen((char *)uri_w), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].thumbnail_url);

   f_on_demand[i].adult=CMDC_API_BOOLEAN_TRUE;

   f_on_demand[i].video_format=CMDC_API_CONTENT_VIDEO_FORMAT_SD;

   f_on_demand[i].audio_type=CMDC_API_AUDIO_TYPE_STEREO;

    f_on_demand[i].source = CMDC_API_CONTENT_SOURCE_VOD;

    f_on_demand[i].type=CMDC_API_CONTENT_TYPE_INSTANCE;
    
	status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].c_locator);

	f_on_demand[i].catch_up=CMDC_API_BOOLEAN_FALSE;
}

void set_elements_on_demand_7(void)
{

    SYSTEM_STATUS status;
    int i=6;

	f_on_demand[i].num_of_elements= 20;
    

    char episode_title[]="MonsterInc";
    status=SYSTEMSTRING_CreateLong(episode_title,(uint16_t)strlen((char *)episode_title), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].episode_title);

    char locator_s[]="4a023e8a1dc";
    status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].locator);

 

    f_on_demand[i].duration=180000;

        f_on_demand[i].price =  10;

    f_on_demand[i].star_rating=3;

    char genre_s[]="Drama";
    SYSTEMSTRING_CreateLong(genre_s,(uint16_t)strlen((char *)genre_s), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].genre);

    char nibbles[]="BC";
    SYSTEMSTRING_CreateLong(nibbles,(uint16_t)strlen((char *)nibbles), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].user_nibbles);

    f_on_demand[i].parental_rating=2;/*0 to 15*/

    f_on_demand[i].production_year=2005;

    f_on_demand[i].added_time=1318458962000;

    f_on_demand[i].season_number=1;

    f_on_demand[i].episode_number=1;

    char uri_w[]="www.imdb.com/monsterinc";
    SYSTEMSTRING_CreateLong(uri_w,(uint16_t)strlen((char *)uri_w), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].thumbnail_url);

   f_on_demand[i].adult=CMDC_API_BOOLEAN_TRUE;

   f_on_demand[i].video_format=CMDC_API_CONTENT_VIDEO_FORMAT_SD;

   f_on_demand[i].audio_type=CMDC_API_AUDIO_TYPE_STEREO;

    f_on_demand[i].source = CMDC_API_CONTENT_SOURCE_VOD;

    f_on_demand[i].type=CMDC_API_CONTENT_TYPE_INSTANCE;
    
	status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].c_locator);

	f_on_demand[i].catch_up=CMDC_API_BOOLEAN_FALSE;
}

void set_elements_on_demand_8(void)
{

    SYSTEM_STATUS status;
    int i=7;

	f_on_demand[i].num_of_elements= 20;
    

    char episode_title[]="Robinhood";
    status=SYSTEMSTRING_CreateLong(episode_title,(uint16_t)strlen((char *)episode_title), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].episode_title);

    char locator_s[]="4a023e8a1dc";
    status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].locator);

 

    f_on_demand[i].duration=180000;

        f_on_demand[i].price =  15;

    f_on_demand[i].star_rating=5;

    char genre_s[]="Action";
    SYSTEMSTRING_CreateLong(genre_s,(uint16_t)strlen((char *)genre_s), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].genre);

    char nibbles[]="BC";
    SYSTEMSTRING_CreateLong(nibbles,(uint16_t)strlen((char *)nibbles), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].user_nibbles);

    f_on_demand[i].parental_rating=14;/*0 to 15*/

    f_on_demand[i].production_year= 2087;

    f_on_demand[i].added_time=1318753698000;

    f_on_demand[i].season_number=1;

    f_on_demand[i].episode_number=1;

    char uri_w[]="www.imdb.com/robinhood";
    SYSTEMSTRING_CreateLong(uri_w,(uint16_t)strlen((char *)uri_w), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].thumbnail_url);

   f_on_demand[i].adult=CMDC_API_BOOLEAN_TRUE;

   f_on_demand[i].video_format=CMDC_API_CONTENT_VIDEO_FORMAT_SD;

   f_on_demand[i].audio_type=CMDC_API_AUDIO_TYPE_STEREO;

    f_on_demand[i].source = CMDC_API_CONTENT_SOURCE_VOD;

    f_on_demand[i].type=CMDC_API_CONTENT_TYPE_INSTANCE;
    
	status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].c_locator);

	f_on_demand[i].catch_up=CMDC_API_BOOLEAN_FALSE;
}

void set_elements_on_demand_9(void)
{

    SYSTEM_STATUS status;

    int i=8;

	f_on_demand[i].num_of_elements= 20;
    
    char episode_title[]="chikenlittle";
    status=SYSTEMSTRING_CreateLong(episode_title,(uint16_t)strlen((char *)episode_title), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].episode_title);

    char locator_s[]="4a023e8a1dc";
    status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].locator);

 

    f_on_demand[i].duration=180000;

        f_on_demand[i].price =  1;

    f_on_demand[i].star_rating=3;

    char genre_s[]="Comedy";
    SYSTEMSTRING_CreateLong(genre_s,(uint16_t)strlen((char *)genre_s), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].genre);

    char nibbles[]="BC";
    SYSTEMSTRING_CreateLong(nibbles,(uint16_t)strlen((char *)nibbles), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].user_nibbles);

    f_on_demand[i].parental_rating=4;/*0 to 15*/

    f_on_demand[i].production_year=2001;

    f_on_demand[i].added_time=1318126985000;

    f_on_demand[i].season_number=1;

    f_on_demand[i].episode_number=1;

    char uri_w[]="www.imdb.com/chikenlittle";
    SYSTEMSTRING_CreateLong(uri_w,(uint16_t)strlen((char *)uri_w), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].thumbnail_url);

   f_on_demand[i].adult=CMDC_API_BOOLEAN_FALSE;

   f_on_demand[i].video_format=CMDC_API_CONTENT_VIDEO_FORMAT_SD;

   f_on_demand[i].audio_type=CMDC_API_AUDIO_TYPE_STEREO;

    f_on_demand[i].source = CMDC_API_CONTENT_SOURCE_VOD;

    f_on_demand[i].type=CMDC_API_CONTENT_TYPE_INSTANCE;
    
	status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].c_locator);

	f_on_demand[i].catch_up=CMDC_API_BOOLEAN_FALSE;
}

void set_elements_on_demand_10(void)
{

    SYSTEM_STATUS status;
    int i=9;

    f_on_demand[i].num_of_elements= 20;

    char episode_title[]="MalgudiDays";
    status=SYSTEMSTRING_CreateLong(episode_title,(uint16_t)strlen((char *)episode_title), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].episode_title);

    char locator_s[]="4a023e8a1dc";
    status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].locator);

 

    f_on_demand[i].duration=180000;

        f_on_demand[i].price =  10;

    f_on_demand[i].star_rating=5;

    char genre_s[]="Drama";
    SYSTEMSTRING_CreateLong(genre_s,(uint16_t)strlen((char *)genre_s), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].genre);

    char nibbles[]="BC";
    SYSTEMSTRING_CreateLong(nibbles,(uint16_t)strlen((char *)nibbles), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].user_nibbles);

    f_on_demand[i].parental_rating=3;/*0 to 15*/

    f_on_demand[i].production_year=2001;

    f_on_demand[i].added_time=131878956000;

    f_on_demand[i].season_number=1;

    f_on_demand[i].episode_number=1;

    char uri_w[]="www.imdb.com/malgudidays";
    SYSTEMSTRING_CreateLong(uri_w,(uint16_t)strlen((char *)uri_w), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].thumbnail_url);

   f_on_demand[i].adult=CMDC_API_BOOLEAN_FALSE;

   f_on_demand[i].video_format=CMDC_API_CONTENT_VIDEO_FORMAT_SD;

   f_on_demand[i].audio_type=CMDC_API_AUDIO_TYPE_SURROUND;

    f_on_demand[i].source = CMDC_API_CONTENT_SOURCE_VOD;

    f_on_demand[i].type=CMDC_API_CONTENT_TYPE_INSTANCE;
    
	status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, od_lang, true, &f_on_demand[i].c_locator);
    f_on_demand[i].catch_up=CMDC_API_BOOLEAN_FALSE;
}


