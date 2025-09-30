#include <string.h>
#include "nds/xstd.h"

#include "gsa_cmdc_plugin_mock_resp.h"
#include "systemstring.h"
#include "systemlang.h"
#include "system_common.h"
#include "cmdc_api.h"
#include "cmdc_property.h"
#include "cmdc_api_pb.h"

si_event_elements f_si_event[10];

suggestion_struct sug_element;

media_properties media_prop;

SYSTEMLANG_ISO639 si_lang = (SYSTEMLANG_ISO639) SYSTEMLANG_TO_NUMBER('e', 'n', 'g');

void set_elements_si_event_1(void)
{

    SYSTEM_STATUS status;

    int i=0;

	f_si_event[i].num_of_elements=21;
	
    char episode_title[] = "Prestige";
    status=SYSTEMSTRING_CreateLong(episode_title,(uint16_t)strlen((char *)episode_title), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].episode_title);

    char locator_s[] = "4a023e8a1dc";
    status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].locator);

    f_si_event[i].start_time = 1318341771000;

    f_si_event[i].duration=180000;

    f_si_event[i].price =  100;

    f_si_event[i].series_id=2;

    char genre_s[] = "E5";
    status=SYSTEMSTRING_CreateLong(genre_s,(uint16_t)strlen((char *)genre_s), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].genre);

    char nibbles[]="BC";
    status=SYSTEMSTRING_CreateLong(nibbles,(uint16_t)strlen((char *)nibbles), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].user_nibbles);

   f_si_event[i].parental_rating=12;

    f_si_event[i].star_rating=5;

    f_si_event[i].production_year=2010;

    f_si_event[i].season_number=1;

    f_si_event[i].episode_number=1;

    char uri_w[] = "www.imdb.com/prestige";
    status=SYSTEMSTRING_CreateLong(uri_w,(uint16_t)strlen((char *)uri_w), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].thumbnail_url);

   f_si_event[i].adult=CMDC_API_BOOLEAN_FALSE;

   f_si_event[i].video_format=CMDC_API_CONTENT_VIDEO_FORMAT_HD;

   f_si_event[i].audio_type=CMDC_API_AUDIO_TYPE_STEREO;

    f_si_event[i].source = CMDC_API_CONTENT_SOURCE_PDL;

    f_si_event[i].type=CMDC_API_CONTENT_TYPE_INSTANCE;

	status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].c_locator);

  f_si_event[i].catch_up=CMDC_API_BOOLEAN_FALSE;
  
	media_prop.num_of_elements=2;

    media_prop.classification=56;
    char uri_s[]="http://uri";
    status=SYSTEMSTRING_CreateLong(uri_s,(uint16_t)strlen((char *)uri_s), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &media_prop.uri);
  
  
	
}


void set_elements_si_event_2(void)
{


    SYSTEM_STATUS status;

    int i=1;

	f_si_event[i].num_of_elements=21;
	
    char episode_title[] = "CastAway";
    status=SYSTEMSTRING_CreateLong(episode_title,(uint16_t)strlen((char *)episode_title), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].episode_title);

    char locator_s[] = "4a023e8a1dc";
    status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].locator);

    f_si_event[i].start_time = 1318389756000;

    f_si_event[i].duration=180000;

       f_si_event[i].price =  10;

    f_si_event[i].series_id=1;

    char genre_s[] = "E5";
    status=SYSTEMSTRING_CreateLong(genre_s,(uint16_t)strlen((char *)genre_s), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].genre);

    char nibbles[]="BC";
    status=SYSTEMSTRING_CreateLong(nibbles,(uint16_t)strlen((char *)nibbles), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].user_nibbles);

   f_si_event[i].parental_rating=7;

    f_si_event[i].star_rating=5;

    f_si_event[i].production_year=2187;

    f_si_event[i].season_number=1;

    f_si_event[i].episode_number=1;

    char uri_w[] = "www.imdb.com/castaway";
    status=SYSTEMSTRING_CreateLong(uri_w,(uint16_t)strlen((char *)uri_w), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].thumbnail_url);

   f_si_event[i].adult=CMDC_API_BOOLEAN_TRUE;

   f_si_event[i].video_format=CMDC_API_CONTENT_VIDEO_FORMAT_SD;

   f_si_event[i].audio_type=CMDC_API_AUDIO_TYPE_MONO;

    f_si_event[i].source = CMDC_API_CONTENT_SOURCE_PDL;

    f_si_event[i].type=CMDC_API_CONTENT_TYPE_INSTANCE;
	
	status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].c_locator);
f_si_event[i].catch_up=CMDC_API_BOOLEAN_FALSE;
}


void set_elements_si_event_3(void)
{

    SYSTEM_STATUS status;

    int i=2;

	f_si_event[i].num_of_elements=21;
	
    char episode_title[] = "HomeAlone";
    status=SYSTEMSTRING_CreateLong(episode_title,(uint16_t)strlen((char *)episode_title), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].episode_title);

    char locator_s[] = "4a023e8a1dc";
    status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].locator);

    f_si_event[i].start_time = 1318389453000;

    f_si_event[i].duration=180000;

     f_si_event[i].price =  25;

    f_si_event[i].series_id=3;

    char genre_s[] = "E5";
    status=SYSTEMSTRING_CreateLong(genre_s,(uint16_t)strlen((char *)genre_s), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].genre);

    char nibbles[]="BC";
    status=SYSTEMSTRING_CreateLong(nibbles,(uint16_t)strlen((char *)nibbles), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].user_nibbles);

   f_si_event[i].parental_rating=1;

    f_si_event[i].star_rating=3;

    f_si_event[i].production_year=2198;

    f_si_event[i].season_number=1;

    f_si_event[i].episode_number=1;

    char uri_w[] = "www.imdb.com/HomeAlone";
    status=SYSTEMSTRING_CreateLong(uri_w,(uint16_t)strlen((char *)uri_w), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].thumbnail_url);

   f_si_event[i].adult=CMDC_API_BOOLEAN_FALSE;

   f_si_event[i].video_format=CMDC_API_CONTENT_VIDEO_FORMAT_3D;

   f_si_event[i].audio_type=CMDC_API_AUDIO_TYPE_NO_SOUND;

    f_si_event[i].source = CMDC_API_CONTENT_SOURCE_LTV;

    f_si_event[i].type=CMDC_API_CONTENT_TYPE_INSTANCE;
	
	status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].c_locator);

		f_si_event[i].catch_up=CMDC_API_BOOLEAN_FALSE;
}

void set_elements_si_event_4(void)
{

    SYSTEM_STATUS status;

    int i=3;
	
	f_si_event[i].num_of_elements=21;

    char episode_title[] = "Titanic";
    status=SYSTEMSTRING_CreateLong(episode_title,(uint16_t)strlen((char *)episode_title), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].episode_title);

    char locator_s[] = "4a023e8a1dc";
    status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].locator);

    f_si_event[i].start_time = 1311563453000;

    f_si_event[i].duration=180000;

        f_si_event[i].price =  30;

    f_si_event[i].series_id=4;

    char genre_s[] = "E5";
    status=SYSTEMSTRING_CreateLong(genre_s,(uint16_t)strlen((char *)genre_s), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].genre);

    char nibbles[]="BC";
    status=SYSTEMSTRING_CreateLong(nibbles,(uint16_t)strlen((char *)nibbles), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].user_nibbles);

   f_si_event[i].parental_rating=2;

    f_si_event[i].star_rating=5;

    f_si_event[i].production_year=2197;

    f_si_event[i].season_number=1;

    f_si_event[i].episode_number=1;

    char uri_w[] = "www.imdb.com/Titanic";
    status=SYSTEMSTRING_CreateLong(uri_w,(uint16_t)strlen((char *)uri_w), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].thumbnail_url);

   f_si_event[i].adult=CMDC_API_BOOLEAN_TRUE;

   f_si_event[i].video_format=CMDC_API_CONTENT_VIDEO_FORMAT_HD;

   f_si_event[i].audio_type=CMDC_API_AUDIO_TYPE_STEREO;

    f_si_event[i].source = CMDC_API_CONTENT_SOURCE_LTV;

    f_si_event[i].type=CMDC_API_CONTENT_TYPE_INSTANCE;
	
	status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].c_locator);

	f_si_event[i].catch_up=CMDC_API_BOOLEAN_FALSE;
}


void set_elements_si_event_5(void)
{

    SYSTEM_STATUS status;

    int i=4;

	f_si_event[i].num_of_elements=21;
	
    char episode_title[] = "Inception";
    status=SYSTEMSTRING_CreateLong(episode_title,(uint16_t)strlen((char *)episode_title), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].episode_title);

    char locator_s[] = "4a023e8a1dc";
    status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].locator);

    f_si_event[i].start_time = 1318975623000;

    f_si_event[i].duration=180000;

        f_si_event[i].price =  40;

    f_si_event[i].series_id=5;

    char genre_s[] = "E5";
    status=SYSTEMSTRING_CreateLong(genre_s,(uint16_t)strlen((char *)genre_s), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].genre);

    char nibbles[]="BC";
    status=SYSTEMSTRING_CreateLong(nibbles,(uint16_t)strlen((char *)nibbles), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].user_nibbles);

   f_si_event[i].parental_rating=12;

    f_si_event[i].star_rating=5;

    f_si_event[i].production_year=2010;

    f_si_event[i].season_number=1;

    f_si_event[i].episode_number=1;

    char uri_w[] = "www.imdb.com/Inception";
    status=SYSTEMSTRING_CreateLong(uri_w,(uint16_t)strlen((char *)uri_w), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].thumbnail_url);

   f_si_event[i].adult=CMDC_API_BOOLEAN_TRUE;

   f_si_event[i].video_format=CMDC_API_CONTENT_VIDEO_FORMAT_SD;

   f_si_event[i].audio_type=CMDC_API_AUDIO_TYPE_SURROUND;

    f_si_event[i].source = CMDC_API_CONTENT_SOURCE_LTV;

    f_si_event[i].type=CMDC_API_CONTENT_TYPE_INSTANCE;
	
	status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].c_locator);

	f_si_event[i].catch_up=CMDC_API_BOOLEAN_TRUE;
}

void set_elements_si_event_6(void)
{

    SYSTEM_STATUS status;

    int i=5;

	f_si_event[i].num_of_elements=21;
	
    char episode_title[] = "Thor";
    status=SYSTEMSTRING_CreateLong(episode_title,(uint16_t)strlen((char *)episode_title), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].episode_title);

    char locator_s[] = "4a023e8a1dc";
    status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].locator);

    f_si_event[i].start_time = 1318234673000;

    f_si_event[i].duration=180000;

        f_si_event[i].price =  50;


    f_si_event[i].series_id=7;

    char genre_s[] = "E5";
    status=SYSTEMSTRING_CreateLong(genre_s,(uint16_t)strlen((char *)genre_s), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].genre);

    char nibbles[]="BC";
    status=SYSTEMSTRING_CreateLong(nibbles,(uint16_t)strlen((char *)nibbles), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].user_nibbles);

   f_si_event[i].parental_rating=1;

    f_si_event[i].star_rating=3;

    f_si_event[i].production_year=2011;

    f_si_event[i].season_number=1;

    f_si_event[i].episode_number=1;

    char uri_w[] = "www.imdb.com/Thor";
    status=SYSTEMSTRING_CreateLong(uri_w,(uint16_t)strlen((char *)uri_w), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].thumbnail_url);

   f_si_event[i].adult=CMDC_API_BOOLEAN_TRUE;

   f_si_event[i].video_format=CMDC_API_CONTENT_VIDEO_FORMAT_SD;

   f_si_event[i].audio_type=CMDC_API_AUDIO_TYPE_SURROUND;

    f_si_event[i].source = CMDC_API_CONTENT_SOURCE_LTV;

    f_si_event[i].type=CMDC_API_CONTENT_TYPE_INSTANCE;
	
	status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].c_locator);

	f_si_event[i].catch_up=CMDC_API_BOOLEAN_FALSE;
	
}

void set_elements_si_event_7(void)
{

    SYSTEM_STATUS status;

    int i=6;

	f_si_event[i].num_of_elements=21;
	
    char episode_title[] = "Incredibles";
    status=SYSTEMSTRING_CreateLong(episode_title,(uint16_t)strlen((char *)episode_title), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].episode_title);

    char locator_s[] = "4a023e8a1dc";
    status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].locator);

    f_si_event[i].start_time = 1318223578000;

    f_si_event[i].duration=180000;

        f_si_event[i].price =  60;

    f_si_event[i].series_id=8;

    char genre_s[] = "E5";
    status=SYSTEMSTRING_CreateLong(genre_s,(uint16_t)strlen((char *)genre_s), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].genre);

    char nibbles[]="BC";
    status=SYSTEMSTRING_CreateLong(nibbles,(uint16_t)strlen((char *)nibbles), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].user_nibbles);

   f_si_event[i].parental_rating=5;

    f_si_event[i].star_rating=3;

    f_si_event[i].production_year=2002;

    f_si_event[i].season_number=1;

    f_si_event[i].episode_number=1;

    char uri_w[] = "www.imdb.com/Incredibles";
    status=SYSTEMSTRING_CreateLong(uri_w,(uint16_t)strlen((char *)uri_w), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].thumbnail_url);

   f_si_event[i].adult=CMDC_API_BOOLEAN_TRUE;

   f_si_event[i].video_format=CMDC_API_CONTENT_VIDEO_FORMAT_HD;

   f_si_event[i].audio_type=CMDC_API_AUDIO_TYPE_STEREO;

    f_si_event[i].source = CMDC_API_CONTENT_SOURCE_LTV;

    f_si_event[i].type=CMDC_API_CONTENT_TYPE_INSTANCE;
	
	status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].c_locator);

	f_si_event[i].catch_up=CMDC_API_BOOLEAN_FALSE;
}

void set_elements_si_event_8(void)
{

    SYSTEM_STATUS status;

    int i=7;

	f_si_event[i].num_of_elements=21;
	
    char episode_title[] = "Up";
    status=SYSTEMSTRING_CreateLong(episode_title,(uint16_t)strlen((char *)episode_title), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].episode_title);

    char locator_s[] = "4a023e8a1dc";
    status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].locator);

    f_si_event[i].start_time = 1318268975000;

    f_si_event[i].duration=180000;

        f_si_event[i].price =  1;

    f_si_event[i].series_id=1;

    char genre_s[] = "E5";
    status=SYSTEMSTRING_CreateLong(genre_s,(uint16_t)strlen((char *)genre_s), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].genre);

    char nibbles[]="BC";
    status=SYSTEMSTRING_CreateLong(nibbles,(uint16_t)strlen((char *)nibbles), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].user_nibbles);

   f_si_event[i].parental_rating=2;

    f_si_event[i].star_rating=5;

    f_si_event[i].production_year=2008;

    f_si_event[i].season_number=1;

    f_si_event[i].episode_number=1;

    char uri_w[] = "www.imdb.com/up";
    status=SYSTEMSTRING_CreateLong(uri_w,(uint16_t)strlen((char *)uri_w), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].thumbnail_url);

   f_si_event[i].adult=CMDC_API_BOOLEAN_FALSE;

   f_si_event[i].video_format=CMDC_API_CONTENT_VIDEO_FORMAT_SD;

   f_si_event[i].audio_type=CMDC_API_AUDIO_TYPE_STEREO;

    f_si_event[i].source = CMDC_API_CONTENT_SOURCE_LTV;

    f_si_event[i].type=CMDC_API_CONTENT_TYPE_INSTANCE;
	
	status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].c_locator);

	f_si_event[i].catch_up=CMDC_API_BOOLEAN_FALSE;
}

void set_elements_si_event_9(void)
{

    SYSTEM_STATUS status;

    int i=8;

	f_si_event[i].num_of_elements=21;
	
    char episode_title[] = "Taken";
    status=SYSTEMSTRING_CreateLong(episode_title,(uint16_t)strlen((char *)episode_title), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].episode_title);

    char locator_s[] = "4a023e8a1dc";
    status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].locator);

    f_si_event[i].start_time = 1318214357000;

    f_si_event[i].duration=180000;

        f_si_event[i].price =  3;

    f_si_event[i].series_id=1;

    char genre_s[] = "E5";
    status=SYSTEMSTRING_CreateLong(genre_s,(uint16_t)strlen((char *)genre_s), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].genre);

    char nibbles[]="BC";
    status=SYSTEMSTRING_CreateLong(nibbles,(uint16_t)strlen((char *)nibbles), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].user_nibbles);

   f_si_event[i].parental_rating=4;

    f_si_event[i].star_rating=2;

    f_si_event[i].production_year=2009;

    f_si_event[i].season_number=1;

    f_si_event[i].episode_number=1;

    char uri_w[] = "www.imdb.com/taken";
    status=SYSTEMSTRING_CreateLong(uri_w,(uint16_t)strlen((char *)uri_w), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].thumbnail_url);

   f_si_event[i].adult=CMDC_API_BOOLEAN_FALSE;

   f_si_event[i].video_format=CMDC_API_CONTENT_VIDEO_FORMAT_SD;

   f_si_event[i].audio_type=CMDC_API_AUDIO_TYPE_STEREO;

    f_si_event[i].source = CMDC_API_CONTENT_SOURCE_PDL;

    f_si_event[i].type=CMDC_API_CONTENT_TYPE_INSTANCE;
	
	status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].c_locator);

	f_si_event[i].catch_up=CMDC_API_BOOLEAN_FALSE;
}

void set_elements_si_event_10(void)
{

    SYSTEM_STATUS status;

    int i=9;
	
	f_si_event[i].num_of_elements=21;

    char episode_title[] = "Batman";
    status=SYSTEMSTRING_CreateLong(episode_title,(uint16_t)strlen((char *)episode_title), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].episode_title);

    char locator_s[] = "4a023e8a1dc";
    status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].locator);

    f_si_event[i].start_time = 1318236589000;

    f_si_event[i].duration=180000;

        f_si_event[i].price =  4;

    f_si_event[i].series_id=1;

    char genre_s[] = "E5";
    status=SYSTEMSTRING_CreateLong(genre_s,(uint16_t)strlen((char *)genre_s), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].genre);

    char nibbles[]="BC";
    status=SYSTEMSTRING_CreateLong(nibbles,(uint16_t)strlen((char *)nibbles), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].user_nibbles);

   f_si_event[i].parental_rating=2;

    f_si_event[i].star_rating=5;

    f_si_event[i].production_year=2010;

    f_si_event[i].season_number=1;

    f_si_event[i].episode_number=1;

    char uri_w[] = "www.imdb.com/batman";
    status=SYSTEMSTRING_CreateLong(uri_w,(uint16_t)strlen((char *)uri_w), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].thumbnail_url);

   f_si_event[i].adult=CMDC_API_BOOLEAN_FALSE;

   f_si_event[i].video_format=CMDC_API_CONTENT_VIDEO_FORMAT_HD;

   f_si_event[i].audio_type=CMDC_API_AUDIO_TYPE_STEREO;

    f_si_event[i].source = CMDC_API_CONTENT_SOURCE_LTV;

    f_si_event[i].type=CMDC_API_CONTENT_TYPE_INSTANCE;
	
	status=SYSTEMSTRING_CreateLong(locator_s,(uint16_t)strlen((char *)locator_s), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &f_si_event[i].c_locator);

	f_si_event[i].catch_up=CMDC_API_BOOLEAN_FALSE;
}

void set_keyword_properties(void)

{

     sug_element.num_of_elements=1;

    char* next_s="r";
    SYSTEMSTRING_CreateLong(next_s,(uint16_t)strlen((char *)next_s), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &sug_element.next_letter);

    char* key_word_s="Movie";
    SYSTEMSTRING_CreateLong(key_word_s,(uint16_t)strlen((char *)key_word_s), SYSTEMSTRING_ENCODING_DVB, si_lang, true, &sug_element.key_p.key_word);

    sug_element.key_p.no_of_value=1;
	
	sug_element.key_p.num_of_elements=2;

}


void set_prop(void)
{

 set_elements_si_event_1();
 set_elements_si_event_2();
 set_elements_si_event_3();
 set_elements_si_event_4();
 set_elements_si_event_5();
 set_elements_si_event_6();
 set_elements_si_event_7();
 set_elements_si_event_8();
 set_elements_si_event_9();
 set_elements_si_event_10();


 set_elements_on_demand_1();
 set_elements_on_demand_2();
 set_elements_on_demand_3();
 set_elements_on_demand_4();
 set_elements_on_demand_5();
 set_elements_on_demand_6();
 set_elements_on_demand_7();
 set_elements_on_demand_8();
 set_elements_on_demand_9();
 set_elements_on_demand_10();


 set_keyword_properties();

}
