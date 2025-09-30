

#ifndef _RESPONSE_API_H
#define _RESPONSE_API_H

#include "nds/xstd.h"
#include "systemstring.h"
#include "system_common.h"
#include "systemtime.h"
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "cmdc_property.h"

typedef struct 
{

    uint32_t num_of_elements ;

    SYSTEMSTRING_Handle episode_title;
    SYSTEMSTRING_Handle locator;
    SYSTEMTIME_TIMEDATE start_time;
    SYSTEMTIME_TIMEDATE duration;
    xuint64_t price;
    uint32_t series_id;
    SYSTEMSTRING_Handle genre;
    SYSTEMSTRING_Handle user_nibbles;
    uint32_t parental_rating;
    uint16_t star_rating;
    uint32_t production_year;
    uint32_t season_number;
    uint32_t episode_number;
    SYSTEMSTRING_Handle thumbnail_url;
    CMDC_API_Boolean_Type_t adult;
    uint32_t audio_type;
    uint32_t video_format;
    uint32_t source;
   uint32_t type;
	SYSTEMSTRING_Handle c_locator;
	CMDC_API_Boolean_Type_t catch_up;
	

} si_event_elements;

typedef struct 
{

    uint32_t num_of_elements;

    SYSTEMSTRING_Handle episode_title;
    SYSTEMSTRING_Handle locator;
     uint32_t duration;
    xuint64_t price;
    uint16_t star_rating;
    SYSTEMSTRING_Handle genre;
    SYSTEMSTRING_Handle user_nibbles;
    uint32_t parental_rating;
    uint32_t production_year;
    SYSTEMTIME_TIMEDATE added_time;
    uint32_t season_number;
    uint32_t episode_number;
    SYSTEMSTRING_Handle thumbnail_url;
        CMDC_API_Boolean_Type_t adult;
    uint32_t audio_type;
    uint32_t video_format;
    uint32_t source;
   uint32_t type;
	SYSTEMSTRING_Handle c_locator;
	CMDC_API_Boolean_Type_t catch_up;

} on_demand_elements;

typedef struct
{

     uint32_t num_of_elements ;
    SYSTEMSTRING_Handle key_word;
    uint32_t no_of_value;

} key_prop_struct;

typedef struct
{

     uint32_t num_of_elements ;
    SYSTEMSTRING_Handle next_letter;
    key_prop_struct key_p;

} suggestion_struct;


typedef struct
{

    uint32_t num_of_elements;
    uint32_t classification;
    SYSTEMSTRING_Handle uri;

} media_properties;



void set_elements_si_event_1(void);
void set_elements_si_event_2(void);
void set_elements_si_event_3(void);
void set_elements_si_event_4(void);
void set_elements_si_event_5(void);
void set_elements_si_event_6(void);
void set_elements_si_event_7(void);
void set_elements_si_event_8(void);
void set_elements_si_event_9(void);
void set_elements_si_event_10(void);


void set_elements_on_demand_1(void);
void set_elements_on_demand_2(void);
void set_elements_on_demand_3(void);
void set_elements_on_demand_4(void);
void set_elements_on_demand_5(void);
void set_elements_on_demand_6(void);
void set_elements_on_demand_7(void);
void set_elements_on_demand_8(void);
void set_elements_on_demand_9(void);
void set_elements_on_demand_10(void);


void set_keyword_properties(void);


void set_prop(void);

#endif