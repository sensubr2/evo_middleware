/*
*
*    File name : gsa_response_api.c
*
*    Ver :1.0
*
*    Author :Raviteja Kamath
*
*    Description : Mock CMDC response APIs 
*
*/


#include "gsa_cmdc_plugin_mock_resp.h"
#include "system_common.h"


extern on_demand_elements f_on_demand[10];

extern si_event_elements f_si_event[10];

extern suggestion_struct sug_element;

extern media_properties media_prop;

//int type_internal;

typedef struct
{
    int type;
    CMDC_API_Object_Handle object[12];
}type_internal_stuct;

type_internal_stuct t_internal[2] = {{0,{0}},{1,{0}}};

SYSTEM_STATUS CMDC_API_Get_PropertyBool (CMDC_API_Object_Handle object_handle , uint32_t property_id , uint32_t index , uint32_t *numElmts ,CMDC_API_Boolean_Type_t* values)
{

int i,j,type_internal;

for(i=0;i<2;i++)

    for(j=0;j<=12;j++)

        if(object_handle == t_internal[i].object[j])
        {
            type_internal=j;
            break;
        }

    if(j == 12)

        return CMDC_API_STATUS_INVALID_PARAMETER ;


switch (type_internal)
{
	case 0:


switch(property_id)
{
     
    case CMDC_API_PROPERTY_CONTENT_B_ADULT :
    *values=((si_event_elements*)object_handle)->adult;
    break;

     case CMDC_API_PROPERTY_CONTENT_B_CATCH_UP :
    *values=((si_event_elements*)object_handle)->catch_up;
    break;
    
    default :
        break;

}

	break;

	case 1:
    
    	switch(property_id)
        {
     
        	case CMDC_API_PROPERTY_CONTENT_B_ADULT :
                *values=((on_demand_elements*)object_handle)->adult;
        	break;

        	case CMDC_API_PROPERTY_CONTENT_B_CATCH_UP :
                *values=((on_demand_elements*)object_handle)->catch_up;
        	break;
            
        	default :
        	break;

        }        

	break;
    
	default :
    	break;
    
        
} 


    return CMDC_API_STATUS_OK;

}
SYSTEM_STATUS CMDC_API_Get_PropertyCount(CMDC_API_Object_Handle object_handle, uint32_t propID, uint32_t* numElmts)
{

    uint32_t i,j;

    for(i=0;i<2;i++)

    for(j=0;j<=12;j++)

        if(object_handle == t_internal[i].object[j])
        {
            *numElmts=1;
            return CMDC_API_STATUS_OK;
        }

    *numElmts = ((si_event_elements *)object_handle)->num_of_elements;

return CMDC_API_STATUS_OK;


}


SYSTEM_STATUS CMDC_API_Get_PropertyObject (CMDC_API_Object_Handle object_handle, 
                                                    uint32_t property_id,
                                                    uint32_t index,
                                                    uint32_t *numElmts,
                                                    CMDC_API_Object_Handle* values
                                                    )
{

int i=0,j = 0,k=0;

switch (property_id)
{



case CMDC_API_PROPERTY_CONTENT_OBJECT : 

        if(k%2==0)
        {
            *numElmts=1;
            *values=&f_on_demand[j];
            t_internal[1].object [j]= *values;
            j++;
        }
        else
        {
            *numElmts=1;
            *values=&f_si_event[i];
            t_internal[0].object [i]= *values;
            i++;
        }
k++;

break;

case CMDC_API_PROPERTY_SUGGESTION_OBJECT :
    *numElmts=1;
    *values=&sug_element;
	break;
    
case CMDC_API_PROPERTY_SUGGESTION_OBJECT_KEYWORD :

    *numElmts=1;
    *values=&sug_element.key_p;
	t_internal[1].object [10]= *values;
	t_internal[0].object [10]= *values;
	break;
    
case CMDC_API_PROPERTY_CONTENT_OBJECT_MEDIA :
    *numElmts=1;
    *values=&media_prop;
	t_internal[1].object [11]= *values;
	t_internal[0].object [11]= *values;
	break;

	default:
	break;

}
return CMDC_API_STATUS_OK;

}


SYSTEM_STATUS CMDC_API_Get_PropertyInt (CMDC_API_Object_Handle object_handle,
                                                   uint32_t property_id,
                                                   uint32_t index,
                                                   uint32_t *numElmts,
                                                   uint32_t* values
                                                   )
{

int i,j,type_internal;

for(i=0;i<2;i++)

    for(j=0;j<=12;j++)

        if(object_handle == t_internal[i].object[j])
        {
            type_internal=j;
            break;
        }

    if(j == 12)

        return CMDC_API_STATUS_INVALID_PARAMETER ;




switch(type_internal)
{

	case 0:

switch(property_id)
{

    case CMDC_API_PROPERTY_CONTENT_I_TYPE :
        *values=((si_event_elements*)object_handle)->type;
    break;
    
	case CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE :
        *values=((media_properties*)object_handle)->classification;
    break;
    
    case CMDC_API_PROPERTY_CONTENT_I_SOURCE:
        *values=((si_event_elements*)object_handle)->source;
    break;

    case CMDC_API_PROPERTY_CONTENT_I_PARENTAL_RATING :
        *values=((si_event_elements*)object_handle)->parental_rating;
    break;

    case CMDC_API_PROPERTY_CONTENT_I_SERIES_ID :
        *values=((si_event_elements*)object_handle)->series_id;
    break;

    case CMDC_API_PROPERTY_CONTENT_I_SEASON_NUMBER :
        *values=((si_event_elements*)object_handle)->season_number;
    break;

    case CMDC_API_PROPERTY_CONTENT_I_EPISODE_NUMBER:
        *values=((si_event_elements*)object_handle)->episode_number;
    break;

    case CMDC_API_PROPERTY_CONTENT_I_STAR_RATING :
        *values=((si_event_elements*)object_handle)->star_rating;
            break;
    
    case CMDC_API_PROPERTY_CONTENT_I_AUDIO_TYPE :
        *values=((si_event_elements*)object_handle)->audio_type;
   break;

        	case CMDC_API_PROPERTY_CONTENT_I_PRODUCTION_YEAR :
                *values=((si_event_elements*)object_handle)->production_year;
             break;

    case CMDC_API_PROPERTY_CONTENT_I_VIDEO_FORMAT :
        *values=((si_event_elements*)object_handle)->video_format;
    break;

    case CMDC_API_PROPERTY_KEYWORD_I_VALUE :
                *values=((key_prop_struct*)object_handle)->no_of_value;
        	break;

			    case CMDC_API_PROPERTY_CONTENT_I_DURATION :
        *values=((si_event_elements*)object_handle)->duration;
    break;

    
        	default :
            	break;

        }
        
    	break;
        
	case 1:
        
            	switch(property_id)
        {

        	case CMDC_API_PROPERTY_CONTENT_I_TYPE :
                *values=((on_demand_elements*)object_handle)->type;
        	break;
    
        	case CMDC_API_PROPERTY_CONTENT_I_SOURCE:
                *values=((on_demand_elements*)object_handle)->source;
        	break;

        	case CMDC_API_PROPERTY_CONTENT_I_PARENTAL_RATING :
                *values=((on_demand_elements*)object_handle)->parental_rating;
        	break;

        	case CMDC_API_PROPERTY_CONTENT_I_SEASON_NUMBER :
                *values=((on_demand_elements*)object_handle)->season_number;
        	break;

        	case CMDC_API_PROPERTY_CONTENT_I_EPISODE_NUMBER:
                *values=((on_demand_elements*)object_handle)->episode_number;
        	break;

        	case CMDC_API_PROPERTY_CONTENT_I_STAR_RATING :
                *values=((on_demand_elements*)object_handle)->star_rating;
            break;
    
        	case CMDC_API_PROPERTY_CONTENT_I_AUDIO_TYPE :
                *values=((on_demand_elements*)object_handle)->audio_type;
        	break;

        	case CMDC_API_PROPERTY_CONTENT_I_PRODUCTION_YEAR :
                *values=((on_demand_elements*)object_handle)->production_year;
             break;

        	case CMDC_API_PROPERTY_CONTENT_I_VIDEO_FORMAT :
                *values=((on_demand_elements*)object_handle)->video_format;
        	break;

        	case CMDC_API_PROPERTY_KEYWORD_I_VALUE :
                *values=((key_prop_struct*)object_handle)->no_of_value;
    break;

    
	case CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE :
        *values=((media_properties*)object_handle)->classification;
    break;

	case CMDC_API_PROPERTY_CONTENT_I_DURATION :
                *values=((on_demand_elements*)object_handle)->duration;
        	break;
    
        	default :
            	break;

        }
        
    	break;
        
    default :
        break;

}

return CMDC_API_STATUS_OK;
}


SYSTEM_STATUS CMDC_API_Create_PropertyTime(CMDC_API_Object_Handle object_handle, uint32_t property_id, uint32_t index, uint32_t * numElmts, uint32_t * values)
{

        *values=((si_event_elements*)object_handle)->start_time;

return CMDC_API_STATUS_OK;

}

SYSTEM_STATUS CMDC_API_Create_PropertyLang (CMDC_API_Object_Handle object_handle, 
                                                           uint32_t property_id,
                                                           uint32_t index,
                                                           uint32_t *numElmts,
                                                           SYSTEMLANG_ISO639 * values )
{


    *values = (SYSTEMLANG_ISO639)SYSTEMLANG_TO_NUMBER('e', 'n', 'g');


    return CMDC_API_STATUS_OK;

}

SYSTEM_STATUS CMDC_API_Create_PropertyString (CMDC_API_Object_Handle object_handle, 
                                                       uint32_t property_id,
                                                       uint32_t index,
                                                       uint32_t *numElmts,
                                                       SYSTEMSTRING_Handle* values
                                                       )
{

int i,j,type_internal;

for(i=0;i<2;i++)

    for(j=0;j<=12;j++)

        if(object_handle == t_internal[i].object[j])
        {
            type_internal=j;
            break;
        }

    if(j == 12)

        return CMDC_API_STATUS_INVALID_PARAMETER ;

switch(type_internal)
{

	case 0:
switch(property_id)
{

    case CMDC_API_PROPERTY_CONTENT_S_EPISODE_TITLE:
        *values=((si_event_elements*)object_handle)->episode_title;
    break;

    case CMDC_API_PROPERTY_CONTENT_S_USER_NIBBLES :
        *values=((si_event_elements*)object_handle)->user_nibbles;
    break;

    case CMDC_API_PROPERTY_CONTENT_S_LOCATOR :
        *values=((si_event_elements*)object_handle)->locator;
    break;

    case CMDC_API_PROPERTY_CONTENT_S_GENRE :
        *values=((si_event_elements*)object_handle)->genre;
    break;

    case CMDC_API_PROPERTY_KEYWORD_S_KEY :
        *values=((key_prop_struct*)object_handle)->key_word;
    break;

	case CMDC_API_PROPERTY_CONTENT_S_COLLAPSING_LOCATOR :
                *values=((si_event_elements*)object_handle)->c_locator;
	break;

    case CMDC_API_PROPERTY_SUGGESTION_S_NEXT_POSSIBLE_LETTERS :
                *values=((suggestion_struct*)object_handle)->next_letter;
        	break;

        	case CMDC_API_PROPERTY_CONTENT_S_URI :
                *values=((si_event_elements*)object_handle)->thumbnail_url;
        	break;
    
        	default :
            	break;

        }
	break;
    
	case 1:
    
        	switch(property_id)
        {

        	case CMDC_API_PROPERTY_CONTENT_S_EPISODE_TITLE:
                *values=((on_demand_elements*)object_handle)->episode_title;
        	break;

        	case CMDC_API_PROPERTY_CONTENT_S_USER_NIBBLES :
                *values=((on_demand_elements*)object_handle)->user_nibbles;
        	break;

        	case CMDC_API_PROPERTY_CONTENT_S_LOCATOR :
                *values=((on_demand_elements*)object_handle)->locator;
        	break;

        	case CMDC_API_PROPERTY_CONTENT_S_GENRE :
                *values=((on_demand_elements*)object_handle)->genre;
        	break;

        	case CMDC_API_PROPERTY_KEYWORD_S_KEY :
                *values=((key_prop_struct*)object_handle)->key_word;
        	break;

        	case CMDC_API_PROPERTY_SUGGESTION_S_NEXT_POSSIBLE_LETTERS :
                *values=((suggestion_struct*)object_handle)->next_letter;
        	break;


        	case CMDC_API_PROPERTY_CONTENT_S_COLLAPSING_LOCATOR :
                *values=((on_demand_elements*)object_handle)->c_locator;
        	break;
            
        	case CMDC_API_PROPERTY_CONTENT_S_URI :
                *values=((on_demand_elements*)object_handle)->thumbnail_url;
        	break;

        	default :
            	break;

        }
	break;

    default :
        break;

}

return CMDC_API_STATUS_OK;
}

SYSTEM_STATUS CMDC_API_Get_PropertyInt64 (CMDC_API_Object_Handle object_handle,
                                                   uint32_t property_id,
                                                   uint32_t index,
                                                   uint32_t *numElmts,
                                                   xuint64_t* values)
{



int i,j,type_internal;

for(i=0;i<2;i++)

    for(j=0;j<=12;j++)

        if(object_handle == t_internal[i].object[j])
        {
            type_internal=j;
            break;
        }

    if(j == 12)

        return CMDC_API_STATUS_INVALID_PARAMETER ;

switch(type_internal)
{

	case 0:

switch(property_id)
{

    case  CMDC_API_PROPERTY_PRODUCT_I64_PRICE:
        *values=((si_event_elements*)object_handle)->price;
    break;

    default :
        break;

}
    break;
    
	case 1:

    	switch(property_id)
        {

        	case  CMDC_API_PROPERTY_PRODUCT_I64_PRICE:
                *values=((on_demand_elements*)object_handle)->price;
        	break;

        	default :
        	break;

        }    
    break;


    default :
        break;
}

return CMDC_API_STATUS_OK;
}





