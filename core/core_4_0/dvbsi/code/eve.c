/*****************************************************************************
*  Copyright (c) 2000 - 2005  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Core Middleware
*  Task/Module Name    :  AZ Event Listing
*  File Name           :  eve.c
*  Author              :  Shri Ganesh S
*  Originated          :
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   ramaraom  $$Date:   Dec 10 2006 11:46:48  $
*
******************************************************************************/

#include "type.h"
#include "apitype.h"
#include "enqutils.h"
#include "ucos.h"
#include "coretask.h"
#include "apidbm.h"
#include "apicagen.h"
#include "apievent.h"
#include "api_eve.h"
#include "eve.h"

#ifdef AZ_MODULE
#define SPECIAL_CHARACTER_INDEX        0x30

/* Buffer for Tag list */
AZ_SEARCH_TAG_LIST az_search_tag_list [MAX_NO_OF_SEARCH_REQUESTS];
static UBYTE number_of_search_lists;

/* Buffer for Main event & collapsed event */
AZ_MAIN_EVENT_LIST         *main_event_list_pointer;
AZ_COLLAPSED_EVENT_LIST *collapsed_event_list_pointer;
UBYTE event_data_buffer [MAX_NO_OF_AZ_EVENTS * sizeof(AZ_MAIN_EVENT_LIST)];

/* Buffer for first & second letter index */
UBYTE letter_map_list[BYTE_OFFSET];
USHORT letter_index_list[MAX_NO_OF_LANG_CHARS][MAX_NO_OF_LANG_CHARS];

#ifdef AZ_MULTIPLE_BUFFER
AZ_MAIN_EVENT_LIST         *main_event_list_multi_buffer_pointer;
AZ_COLLAPSED_EVENT_LIST *collapsed_event_list_multi_buffer_pointer;
UBYTE event_data_multi_buffer [MAX_NO_OF_AZ_EVENTS * sizeof(AZ_MAIN_EVENT_LIST)];
UBYTE letter_map_multi_buffer_list[BYTE_OFFSET];
USHORT letter_index_multi_buffer_list[MAX_NO_OF_LANG_CHARS][MAX_NO_OF_LANG_CHARS];
USHORT total_no_of_normal_multi_buffer_events;
USHORT total_no_of_collapsed_multi_buffer_events;
#endif


/* Buffer for service map table */
AZ_SERVICE_KEY_MAP az_service_key_map_list [MAX_NO_OF_AZ_SERVICES];

USHORT total_no_of_normal_events,
       total_no_of_collapsed_events;

UBYTE success_in_updating_az_data;

static USHORT no_of_valid_rows;

static STATUS EVECheckSearchCriteriaMatch (USHORT search_list_index, USHORT event_index);
static UBYTE GetLetterMapList(UBYTE index);
static USHORT GetLetterIndexList(UBYTE firstIndex, UBYTE secondIndex);
static USHORT GetTotalNoOfNormalEvents(void);
static USHORT GetNumberOfEvents(USHORT search_list_index);
static USHORT GetNumberOfEvents(USHORT search_list_index);
static UBYTE GetContentNibbleLevel(USHORT event_index);
static UBYTE GetEPGInfoBitMask(USHORT event_index);

/*******************************************************************************
 *
 *  Function Name : EVEGetFreeTag
 *  Description   : Returns the next free tag in the search tag list maintained
 *                  in core.
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS EVEGetFreeTag (TAG *search_result_tag)
{
    STATUS status = NOT_OK;
    ULONG count = 0;

    for (count=0;
            count < MAX_NO_OF_SEARCH_REQUESTS;
            count++)
    {
       /* Check whether the commence status is free */
       if (az_search_tag_list[count].commence_status != 1)
       {
           number_of_search_lists ++;
           *search_result_tag = (TAG) count;
           status = OK;
           break;
       }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : EVEGetTagStatus
 *  Description   : Returns the commence status of the specified tag from the
 *                  tag list in core.
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS EVEGetTagStatus (TAG search_result_tag)
{
    STATUS status = NOT_OK;
    ULONG position;

    position = (ULONG) search_result_tag;

    if(number_of_search_lists > 0)
    {
       /* Check whether the string in the search criteria is valid */
#ifndef AZ_MULTIPLE_BUFFER
       if (az_search_tag_list[position].commence_status == 1)
#endif
       {
          status = OK;
       }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : EVEFreeTagStatus
 *  Description   : Frees all the tags in the tag list.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS EVEFreeTagStatus (TAG search_result_tag)
{
    STATUS status = NOT_OK;
    ULONG position = 0;

    if (number_of_search_lists > 0)
    {
       position = (ULONG) search_result_tag;

       /* Check whether the string in the search criteria is valid */
       if (az_search_tag_list[position].commence_status == 1)
       {
          number_of_search_lists--;
          memset(&az_search_tag_list[position], 0, sizeof(AZ_SEARCH_TAG_LIST));
          status = OK;
       }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : EVECanUpdateAZDataStructures
 *  Description   : Returns whether the AZ data structure can be updated. This checks
 *                  the search list for any search with commence_status is set.
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS EVECanUpdateAZDataStructures (void)
{
    STATUS status = OK;

#ifndef AZ_MULTIPLE_BUFFER
    USHORT count = 0;

    if (number_of_search_lists > 0)
    {
        for (count=0;
                count < MAX_NO_OF_SEARCH_REQUESTS;
                count++)
        {
           /* Check whether the string in the search criteria is free to store new */
           if (az_search_tag_list[count].search_status == 1)
           {
               status = NOT_OK;
               break;
           }
        }
    }
#endif
    return status;
}

/*******************************************************************************
 *
 *  Function Name : EVECommenceEventAZEnquiry
 *  Description   : This function calls the function sets the status of commence
 *                  and calls the EVE function to perform the search for specific
 *                  character. In case of any error, the search is dropped.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS EVECommenceEventAZEnquiry (AZ_LIST_SEARCH_CRITERIA *search_criteria, TAG search_result_tag)
{
    STATUS status = NOT_OK;
    ULONG search_list_index;

    search_list_index = (ULONG )search_result_tag;

    /* Copy the search criteria into the search */
    if (search_criteria)
    {
        az_search_tag_list[search_list_index].search_criteria = *search_criteria;
    }
    az_search_tag_list[search_list_index].commence_status = 1;
    az_search_tag_list[search_list_index].search_status = 0;

    /* Check whether the internal data structure has some data to search */
    if (success_in_updating_az_data)
    {
        az_search_tag_list[search_list_index].search_status = 1;
        /* start searching in the list */
        status = EVESearchAZTable(search_list_index);
    }
    else
    {
        /* Table is not populated. Ask Application to wait */
        status = AZ_SEARCH_IN_PROGRESS;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : EVEGetAZEvent
 *  Description   : This function identifies the type of event to get and the
 *                  navigation direction. Then it calls the respective local
 *                  function to do this task. Then the skip count is done and
 *                  finally the data are copied into the caller given dvb ref.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS EVEGetAZEvent (TAG search_result_tag,
                     AZ_NAVIGATION_DIRECTION navigation_direction,
                     UBYTE number_of_events_to_skip,
                     SEARCHED_EVENT_TYPE *event_type,
                     DVB_EVENT_REF *search_event)
{
    STATUS status = OK;
    USHORT skip_counter;
    ULONG search_list_index;

    search_list_index = (ULONG) search_result_tag;

    for (skip_counter = 0;
             skip_counter < number_of_events_to_skip;
             skip_counter ++)
    {
        if (*event_type == NORMAL_EVENT)
        {
            if (navigation_direction == NAVIGATE_FORWARD)
            {
               status = EVEGetNextNormalEvent(search_list_index);
            }
            else
            {
               status = EVEGetPrevNormalEvent(search_list_index);
            }
        }
        else /* COLLAPSED_EVENT or MAIN_COLLAPSED_EVENT */
        {
            if (navigation_direction == NAVIGATE_FORWARD)
            {
               status = EVEGetNextCollapsedEvent(search_list_index);
            }
            else
            {
               status = EVEGetPrevCollapsedEvent(search_list_index);
            }
        }

        if(status != OK)
        {
            break;
        }
    }

    if (status != NOT_OK)
    {
        USHORT current_event_pointer,
               service_map_index;

        if (*event_type == NORMAL_EVENT)
        {
            current_event_pointer = az_search_tag_list[search_list_index].main_event_current_index;

#ifndef AZ_MULTIPLE_BUFFER

            service_map_index = main_event_list_pointer[current_event_pointer].service_map_index;
            search_event->event_id = main_event_list_pointer[current_event_pointer].event_id;
            if (main_event_list_pointer[current_event_pointer].no_of_collapsed_events > 0)

#else

            service_map_index = main_event_list_multi_buffer_pointer[current_event_pointer].service_map_index;
            search_event->event_id = main_event_list_multi_buffer_pointer[current_event_pointer].event_id;
            if (main_event_list_multi_buffer_pointer[current_event_pointer].no_of_collapsed_events > 0)
#endif
            {
                *event_type = MAIN_COLLAPSED_EVENT;
            }
        }
        else
        {
            current_event_pointer = az_search_tag_list[search_list_index].collapsed_event_current_index;
            if (current_event_pointer != 0xFFFF)
            {
                /* Reading from collapsed event should be from the end to begining */
                service_map_index = ((AZ_COLLAPSED_EVENT_LIST *)(collapsed_event_list_pointer - current_event_pointer))->service_map_index;
                search_event->event_id = ((AZ_COLLAPSED_EVENT_LIST *)(collapsed_event_list_pointer - current_event_pointer))->event_id;
            }
            else
            {
                current_event_pointer = az_search_tag_list[search_list_index].main_event_current_index;

#ifndef AZ_MULTIPLE_BUFFER

                service_map_index = main_event_list_pointer[current_event_pointer].service_map_index;
                search_event->event_id = main_event_list_pointer[current_event_pointer].event_id;
#else
                service_map_index = main_event_list_multi_buffer_pointer[current_event_pointer].service_map_index;
                search_event->event_id = main_event_list_multi_buffer_pointer[current_event_pointer].event_id;
#endif
                *event_type = MAIN_COLLAPSED_EVENT;
            }
        }
        search_event->service_id = az_service_key_map_list[service_map_index].service_ref.service_id;
        search_event->transport_stream_id = az_service_key_map_list[service_map_index].service_ref.transport_stream_id;
        search_event->original_network_id = az_service_key_map_list[service_map_index].service_ref.original_network_id;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : EVEGetAZEventCount
 *  Description   : Gets the number of events which belongs to the specific
 *                  search criteria.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS EVEGetAZEventCount (USHORT search_list_index, SEARCHED_EVENT_TYPE event_type, USHORT *number_of_events)
{
    STATUS status = NOT_OK;

    if (event_type == NORMAL_EVENT)
    {
        USHORT event_index;

        USHORT event_counter = 0;

       if (GetTotalNoOfNormalEvents() <= 1)
        {
            return status;
        }
#ifndef AZ_MULTIPLE_BUFFER
        main_event_list_pointer = ( AZ_MAIN_EVENT_LIST * ) event_data_buffer;
#else
       main_event_list_multi_buffer_pointer = ( AZ_MAIN_EVENT_LIST * ) event_data_multi_buffer;
#endif

        for (event_index = 0;
             (event_index < GetTotalNoOfNormalEvents());
              event_index++ )
        {
            status = EVECheckSearchCriteriaMatch (search_list_index, event_index);
            if(status == OK)
            {
                event_counter ++;
            }
        }

        *number_of_events = event_counter;
        status = OK;
    }
    else
    {
#ifndef AZ_MULTIPLE_BUFFER
        main_event_list_pointer = ( AZ_MAIN_EVENT_LIST * ) event_data_buffer;
#else
       main_event_list_multi_buffer_pointer = ( AZ_MAIN_EVENT_LIST * ) event_data_multi_buffer;
#endif

        /* Include the main event also in the collapsed event list */
       *number_of_events = GetNumberOfEvents(search_list_index);
        status = OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : EVEGetNextNormalEvent
 *  Description   : This function gets the next normal event of the given search
 *                  criteria.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS EVEGetNextNormalEvent (USHORT search_list_index)
{
    STATUS status = NOT_OK;
    USHORT current_main_event,
           event_index;

#ifndef AZ_MULTIPLE_BUFFER
    if (total_no_of_normal_events <= 1)
#else
    if ( total_no_of_normal_multi_buffer_events <= 1)
#endif
    {
        return status;
    }

#ifndef AZ_MULTIPLE_BUFFER
    main_event_list_pointer = ( AZ_MAIN_EVENT_LIST * ) event_data_buffer;
#else
    main_event_list_multi_buffer_pointer = ( AZ_MAIN_EVENT_LIST * ) event_data_multi_buffer;
#endif
    current_main_event = az_search_tag_list[search_list_index].main_event_current_index;
    event_index = current_main_event;

#ifndef AZ_MULTIPLE_BUFFER
    while (event_index < (total_no_of_normal_events - 1))
#else
    while (event_index < ( total_no_of_normal_multi_buffer_events - 1))
#endif
    {
        event_index++;

        status = EVECheckSearchCriteriaMatch (search_list_index, event_index);
        if(status == OK)
        {
            break;
        }
    }

    if (status == NOT_OK)
    {
        event_index = 0;

        while (event_index <= current_main_event)
        {
            status = EVECheckSearchCriteriaMatch (search_list_index, event_index);
            if(status == OK)
            {
                break;
            }

            event_index++;
        }
    }

    if (status == OK)
    {
        /* the next event is found */
        az_search_tag_list[search_list_index].main_event_current_index = event_index;
        az_search_tag_list[search_list_index].collapsed_event_current_index = 0xFFFF;

#ifndef AZ_MULTIPLE_BUFFER
        if (event_index == (total_no_of_normal_events - 1))
#else
        if (event_index == ( total_no_of_normal_multi_buffer_events - 1))
#endif
        {
            status = END_OF_SEARCH_LIST;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : EVEGetPrevNormalEvent
 *  Description   : This function gets the prev normal event of the given search
 *                  criteria.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS EVEGetPrevNormalEvent (USHORT search_list_index)
{
    STATUS status = NOT_OK;
    USHORT current_main_event,
           event_index;

#ifndef AZ_MULTIPLE_BUFFER
    if (total_no_of_normal_events <= 1)
#else
    if ( total_no_of_normal_multi_buffer_events <= 1)
#endif
    {
        return status;
    }

#ifndef AZ_MULTIPLE_BUFFER

    main_event_list_pointer = ( AZ_MAIN_EVENT_LIST * ) event_data_buffer;
#else
    main_event_list_multi_buffer_pointer = ( AZ_MAIN_EVENT_LIST * ) event_data_multi_buffer;
#endif

    current_main_event = az_search_tag_list[search_list_index].main_event_current_index;

    event_index = current_main_event;

    while (event_index > 0)
    {
        event_index --;

        status = EVECheckSearchCriteriaMatch (search_list_index, event_index);
        if(status == OK)
        {
            break;
        }
    }

    if (status == NOT_OK)
    {
#ifndef AZ_MULTIPLE_BUFFER

        event_index = total_no_of_normal_events - 1;
#else
        event_index =  total_no_of_normal_multi_buffer_events - 1;
#endif

        while (event_index > current_main_event)
        {
            status = EVECheckSearchCriteriaMatch (search_list_index, event_index);
            if(status == OK)
            {
                break;
            }
            event_index --;
        }
    }

    if (status == OK)
    {
        /* the next event is found */
        az_search_tag_list[search_list_index].main_event_current_index = event_index;
        az_search_tag_list[search_list_index].collapsed_event_current_index = 0xFFFF;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : EVECheckSearchCriteriaMatch
 *  Description   : This function checks for search criteria match
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS EVECheckSearchCriteriaMatch (USHORT search_list_index, USHORT event_index)
{
    STATUS status = NOT_OK;
    UBYTE epg_info_bit_mask, event_genre_mask, event_genre_condition;

    epg_info_bit_mask = az_search_tag_list[search_list_index].search_criteria.epg_info_bit;
    event_genre_mask = az_search_tag_list[search_list_index].search_criteria.event_genre;
    event_genre_condition = az_search_tag_list[search_list_index].search_criteria.event_genre_condition;

    if (event_genre_condition == 0x00)
    {
       event_genre_mask = GetContentNibbleLevel(event_index);
    }

    if(epg_info_bit_mask == 0x00)
    {
        epg_info_bit_mask = GetEPGInfoBitMask(event_index);
    }

    if ((GetEPGInfoBitMask(event_index) & epg_info_bit_mask) ==
                                                    epg_info_bit_mask)
    {
        if (event_genre_condition == 0x01)  /* Only Main genre match (ignore sub genre) */
        {
            if((GetContentNibbleLevel(event_index) & 0xF0) ==
                                                (event_genre_mask & 0xF0))
            {
                status = OK;
            }
        }
        else  /* Should match main genre and sub genre */
        {
            if(GetContentNibbleLevel(event_index) == event_genre_mask)
            {
                status = OK;
            }
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : EVEGetNextCollapsedEvent
 *  Description   : This function gets the next collapsed event of the given search
 *                  criteria.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS EVEGetNextCollapsedEvent (USHORT search_list_index)
{
    STATUS status = NOT_OK;
    USHORT current_collapsed_event,
           current_main_event,
           no_of_collapsed_events,
           last_collapsed_event_index,
           event_index;

#ifndef AZ_MULTIPLE_BUFFER
    main_event_list_pointer = ( AZ_MAIN_EVENT_LIST * ) event_data_buffer;
#else
    main_event_list_multi_buffer_pointer = ( AZ_MAIN_EVENT_LIST * ) event_data_multi_buffer;
#endif

    current_main_event = az_search_tag_list[search_list_index].main_event_current_index;
    current_collapsed_event = az_search_tag_list[search_list_index].collapsed_event_current_index;

    event_index = current_collapsed_event;

#ifndef AZ_MULTIPLE_BUFFER
    no_of_collapsed_events = main_event_list_pointer[current_main_event].no_of_collapsed_events;
    last_collapsed_event_index = main_event_list_pointer[current_main_event].collapsed_event_index + no_of_collapsed_events - 1;
#else
    no_of_collapsed_events = main_event_list_multi_buffer_pointer[current_main_event].no_of_collapsed_events;
    last_collapsed_event_index = main_event_list_multi_buffer_pointer[current_main_event].collapsed_event_index + no_of_collapsed_events - 1;
#endif

#ifndef AZ_MULTIPLE_BUFFER
    if (main_event_list_pointer[current_main_event].no_of_collapsed_events == 0)
#else
    if (main_event_list_multi_buffer_pointer[current_main_event].no_of_collapsed_events == 0)
#endif
    {
        return status;
    }

    /* If the current collapsed event is last index */
    if (event_index == last_collapsed_event_index)
    {
        event_index = 0xFFFF;
        status = OK;
    }

    /* If the current collapsed event is first collapsed main event */
    if ((event_index == 0xFFFF) && (status == NOT_OK))
    {
#ifndef AZ_MULTIPLE_BUFFER
        event_index = main_event_list_pointer[current_main_event].collapsed_event_index;
#else
        event_index = main_event_list_multi_buffer_pointer[current_main_event].collapsed_event_index;
#endif
        status = OK;
    }

    if ((event_index < last_collapsed_event_index) && (status == NOT_OK))
    {
        event_index++;
        status = OK;
    }

    if (status == OK)
    {
        /* the next event is found */
        az_search_tag_list[search_list_index].collapsed_event_current_index = event_index;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : EVEGetPrevCollapsedEvent
 *  Description   : This function gets the prev collapsed event of the given search
 *                  criteria.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS EVEGetPrevCollapsedEvent (USHORT search_list_index)
{
    STATUS status = NOT_OK;
    USHORT current_collapsed_event,
           current_main_event,
           no_of_collapsed_events,
           last_collapsed_event_index,
           event_index;

#ifndef AZ_MULTIPLE_BUFFER
    main_event_list_pointer = ( AZ_MAIN_EVENT_LIST * ) event_data_buffer;
#else
    main_event_list_multi_buffer_pointer = ( AZ_MAIN_EVENT_LIST * ) event_data_multi_buffer;
#endif

    current_main_event = az_search_tag_list[search_list_index].main_event_current_index;
    current_collapsed_event = az_search_tag_list[search_list_index].collapsed_event_current_index;

    event_index = current_collapsed_event;

#ifndef AZ_MULTIPLE_BUFFER
    no_of_collapsed_events = main_event_list_pointer[current_main_event].no_of_collapsed_events;
    last_collapsed_event_index = main_event_list_pointer[current_main_event].collapsed_event_index + no_of_collapsed_events - 1;
#else
    no_of_collapsed_events = main_event_list_multi_buffer_pointer[current_main_event].no_of_collapsed_events;
    last_collapsed_event_index = main_event_list_multi_buffer_pointer[current_main_event].collapsed_event_index + no_of_collapsed_events - 1;
#endif

#ifndef AZ_MULTIPLE_BUFFER
    if (main_event_list_pointer[current_main_event].no_of_collapsed_events == 0)
#else
    if (main_event_list_multi_buffer_pointer[current_main_event].no_of_collapsed_events == 0)
#endif
    {
        return status;
    }

    /* If the current collapsed event is first collapsed event */
#ifndef AZ_MULTIPLE_BUFFER
    if (event_index == main_event_list_pointer[current_main_event].collapsed_event_index)
#else
    if (event_index == main_event_list_multi_buffer_pointer[current_main_event].collapsed_event_index)
#endif
    {
        event_index = 0xFFFF;
        status = OK;
    }

    /* If the current collapsed event is last index */
    if ((event_index == 0xFFFF) && (status == NOT_OK))
    {
        event_index = last_collapsed_event_index;
        status = OK;
    }
#ifndef AZ_MULTIPLE_BUFFER
    if ((event_index > main_event_list_pointer[current_main_event].collapsed_event_index) && (status == NOT_OK))
#else
    if ((event_index > main_event_list_multi_buffer_pointer[current_main_event].collapsed_event_index) && (status == NOT_OK))
#endif
    {
        event_index--;
        status = OK;
    }

    if (status == OK)
    {
        /* The next event is found */
        az_search_tag_list[search_list_index].collapsed_event_current_index = event_index;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : EVESearchAZTable
 *  Description   : This is the function which really perform the commence search.
 *                  This function uses the various internal data to find the first
 *                  search item and updates the tag list based on that.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS EVESearchAZTable (USHORT search_list_index)
{
    STATUS status = NOT_OK;
    USHORT first_letter_16b, second_letter_16b;
    UBYTE first_letter_index, second_letter_index=0;
    UBYTE count;
    USHORT event_index;

    USHORT main_event_index;

    UBYTE not_to_search_second_char = 0;

    PL_AZ_DATA_AVAILABLE payload;

    az_search_tag_list[search_list_index].search_status = 1;
    if (az_search_tag_list[search_list_index].search_criteria.no_of_chars == 0)
    {
        first_letter_index = 0;
    }
    else
    {
        /* Get all the details */
        first_letter_16b = az_search_tag_list[search_list_index].search_criteria.search_string[0];

        /* Find the first letter index */
        first_letter_index = EVEGetLangFirstCharPosition (first_letter_16b);
    }

    /* search the nearest index, if the given first char donot have associated characters */
    if (GetLetterMapList(first_letter_index) == 0xFF)
    {
        not_to_search_second_char = 1;

        second_letter_16b = 0;
        second_letter_index = 0;

        for (count = first_letter_index + 1;
                (count < (BYTE_OFFSET-1));
                 count ++)
        {
            if (GetLetterMapList(count) != 0xFF)
            {
                first_letter_index = count;

                status = OK;

                break;
            }
        }

        if (status != OK)
        {
            for (count = 0;
                (count < first_letter_index);
                 count ++)
            {
                if (GetLetterMapList(count) != 0xFF)
                {
                    first_letter_index = count;

                    status = OK;

                    break;
                }
            }

            if (status != OK)
            {
                /* Impossible... */
                status = ERR_AZ_SEARCH;

                return status;
            }
        }
    }

    if (!not_to_search_second_char)
    {
        if (az_search_tag_list[search_list_index].search_criteria.no_of_chars > 1)
        {
            second_letter_16b = az_search_tag_list[search_list_index].search_criteria.search_string[1];
            second_letter_index = EVEGetLangSecondCharPosition (second_letter_16b);
            if (second_letter_index == 0xFF)
            {
                return NOT_OK;
            }


        }
        else
        {
            second_letter_16b = 0;
            second_letter_index = 0;
        }
    }

    first_letter_index = GetLetterMapList(first_letter_index);

    if (GetLetterIndexList(first_letter_index,second_letter_index) == 0xFFFF)
    {
        status = NOT_OK;
        for (count = second_letter_index;
             (count < MAX_NO_OF_LANG_CHARS);
             count ++)
        {
            if (GetLetterIndexList(first_letter_index,count) != 0xFFFF)
            {
                second_letter_index = count;
                status = OK;

                break;
            }
        }

        if (status != OK)
        {
            for (count = 0;
                (count < second_letter_index);
                 count ++)
            {
                if (GetLetterIndexList(first_letter_index,count) != 0xFFFF)
                {
                    second_letter_index = count;
                    status = OK;

                    break;
                }
            }

            if (status != OK)
            {
                /* Impossible... */
                status = ERR_AZ_SEARCH;

                return status;
            }
        }
    }
    else
    {
        status = OK;
    }

    if (status != ERR_AZ_SEARCH)
    {
        /* Access the letter map and find the index */
        main_event_index = GetLetterIndexList(first_letter_index,second_letter_index);

        /* Check for event genre and box office match */
        event_index = main_event_index;
#ifndef AZ_MULTIPLE_BUFFER
        while (event_index < (total_no_of_normal_events))
#else
        while (event_index < (total_no_of_normal_multi_buffer_events))
#endif
        {
            status = EVECheckSearchCriteriaMatch (search_list_index, event_index);
            if(status == OK)
            {
                main_event_index = event_index;
                break;
            }

            event_index++;
        }

        if(status != OK)
        {
            event_index = 0;
            while (event_index < main_event_index)
            {
                status = EVECheckSearchCriteriaMatch (search_list_index, event_index);
                if(status == OK)
                {
                    main_event_index = event_index;
                    break;
                }

                event_index++;
            }
        }

        /* Now update the current event pointer */
        az_search_tag_list[search_list_index].main_event_current_index = main_event_index;
        az_search_tag_list[search_list_index].collapsed_event_current_index = 0xFFFF;

        /* Post an event to the application of this search with the updated information */
        status = EVEGetAZEventCount (search_list_index, NORMAL_EVENT, &no_of_valid_rows);

        payload.no_of_events = no_of_valid_rows;

        OSQEasyPost((void *)&payload,
                   sizeof(PL_AZ_DATA_AVAILABLE),
                   APP_EV_QUEUE,
                   SVM_TASK,
                   APP_TASK,
                   EV_AZ_LIST_SEARCH_RESULT_READY);

        status = OK;

    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : EVEGetLangFirstCharPosition
 *  Description   : This supporting function gives the position of the passed
 *                  character in the primary character array. This array holds the
 *                  data about the present status and the index ot the first
 *                  character.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
UBYTE EVEGetLangFirstCharPosition (USHORT lang_letter)
{
   UBYTE char_index_calculated = 0xFF;

   if(ADAMGetCurrentLanguageCode() == ENGLISH_15_BIT_CODE)
   {
       if (((lang_letter >= 'A') && (lang_letter <= 'Z')) ||
           ((lang_letter >= 'a') && (lang_letter <= 'z')))
       {
               char_index_calculated = lang_letter;
       }
       else
       {
           /* All special characters comes in one module */
           char_index_calculated = SPECIAL_CHARACTER_INDEX;
       }
   }
   else
   {
       /* Should follow some logic for getting the index */
   }

   return char_index_calculated;
}

/*******************************************************************************
 *
 *  Function Name : EVEGetNextLetterMapListIndex
 *  Description   : This function checks whether the character already has any
 *                  entry in the primary character array. In case, ADAM needs to
 *                  use the already existing row rather than creating a new.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
UBYTE EVEGetNextLetterMapListIndex (USHORT lang_letter)
{
   UBYTE char_index_calculated = 0xFF;

   /* If current language is ENGLISH */
   if(ADAMGetCurrentLanguageCode() == ENGLISH_15_BIT_CODE)
   {
      char_index_calculated = lang_letter;

      if ((lang_letter >= 'A') && (lang_letter <= 'Z'))
      {

        if (letter_map_list[lang_letter + 32] != 0xFF) /* 'a' - 'A' = 32 */
          {
              char_index_calculated = lang_letter + 32;
          }
      }
      else if ((lang_letter >= 'a') && (lang_letter <= 'z'))
      {
         if (letter_map_list[lang_letter - 32] != 0xFF) /* 'A' - 'a' = -32 */
          {
              char_index_calculated = lang_letter - 32;
          }
      }
   }
   else
   {
       /* Should follow some logic for getting the index */
       char_index_calculated = lang_letter;
   }

   return char_index_calculated;
}

/*
 * The order of storing is
 * <--- Numbers ---> <--- Special Character ---> <-- Alphabets --->
 *
 */
/*******************************************************************************
 *
 *  Function Name : EVEGetLangSecondCharPosition
 *  Description   : This function gives the position of the second character for
 *                  searching in the letter loop array. This position is based on
 *                  logic specific to each language we implement.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
UBYTE EVEGetLangSecondCharPosition (USHORT lang_letter)
{
   UBYTE char_index_calculated = 0xFF;

   /* If current language is ENGLISH */
   if(ADAMGetCurrentLanguageCode() == ENGLISH_15_BIT_CODE)
   {
       char_index_calculated = EVEGetEngLangSecondCharPosition (lang_letter);
   }
   else
   {
       /* Should follow different logic for other characters */
   }

   return char_index_calculated;
}

/*******************************************************************************
 *
 *  Function Name : EVEGetEngLangSecondCharPosition
 *  Description   : This function implements the search algorithm for searching
 *                  the second letter for English language.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
UBYTE EVEGetEngLangSecondCharPosition (USHORT eng_lang_letter)
{
   UBYTE char_index_calculated = 0xFF;

   if ((eng_lang_letter >= '0') && (eng_lang_letter <= '9'))
   {
       char_index_calculated = eng_lang_letter - '0';
   }
   else if (eng_lang_letter == '-')
   {
       char_index_calculated = NUMERIC_CHAR_COUNT + 0;
   }
   else  if (eng_lang_letter == '_')
   {
       char_index_calculated = NUMERIC_CHAR_COUNT + 1;
   }
   else  if (eng_lang_letter == ',')
   {
       char_index_calculated = NUMERIC_CHAR_COUNT + 2;
   }
   else  if (eng_lang_letter == '.')
   {
       char_index_calculated = NUMERIC_CHAR_COUNT + 3;
   }
   else if ((eng_lang_letter >= 'A') && (eng_lang_letter <= 'Z'))
   {
       char_index_calculated = eng_lang_letter - 'A';

       char_index_calculated = char_index_calculated + NUMERIC_CHAR_COUNT + SPECIAL_CHAR_COUNT;
   }
   else if ((eng_lang_letter >= 'a') && (eng_lang_letter <= 'z'))
   {
       char_index_calculated = eng_lang_letter - 'a';

       char_index_calculated = char_index_calculated + NUMERIC_CHAR_COUNT + SPECIAL_CHAR_COUNT;

   }
   else /* Consider as special character */
   {
       char_index_calculated = NUMERIC_CHAR_COUNT + 3;
   }

   return char_index_calculated;

}


static UBYTE GetLetterMapList(UBYTE index)
{
#ifndef AZ_MULTIPLE_BUFFER
    return(letter_map_list[index]);
#else
    return(letter_map_multi_buffer_list[index]);
#endif

}
static USHORT GetLetterIndexList(UBYTE firstIndex, UBYTE secondIndex)
{
#ifndef AZ_MULTIPLE_BUFFER
    return(letter_index_list[firstIndex][secondIndex]);
#else
    return(letter_index_multi_buffer_list[firstIndex][secondIndex]);
#endif
}

static USHORT GetTotalNoOfNormalEvents(void)
{
#ifndef AZ_MULTIPLE_BUFFER
    return(total_no_of_normal_events);
#else
    return(total_no_of_normal_multi_buffer_events);
#endif
}

static USHORT GetNumberOfEvents(USHORT search_list_index)
{
#ifndef AZ_MULTIPLE_BUFFER
     return(main_event_list_pointer[az_search_tag_list[search_list_index].main_event_current_index].no_of_collapsed_events + 1);
#else
    return(main_event_list_multi_buffer_pointer[az_search_tag_list[search_list_index].main_event_current_index].no_of_collapsed_events + 1);
#endif
}

static UBYTE GetContentNibbleLevel(USHORT event_index)
{
#ifndef AZ_MULTIPLE_BUFFER
    return    (main_event_list_pointer[event_index].content_nibble_level);
#else
    return    (main_event_list_multi_buffer_pointer[event_index].content_nibble_level);
#endif

}

static UBYTE GetEPGInfoBitMask(USHORT event_index)
{
#ifndef AZ_MULTIPLE_BUFFER
    return(main_event_list_pointer[event_index].epg_info_bits);
#else
    return(main_event_list_multi_buffer_pointer[event_index].epg_info_bits);
#endif
}

#endif /* AZ_MODULE */

