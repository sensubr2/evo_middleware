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
*  Task/Module Name    :  API AZ Event Listing
*  File Name           :  api_eve.c
*  Author              :  Shri Ganesh S
*  Originated          :
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   dharmendrap  $$Date:   Jul 03 2007 15:05:40  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>
#include <stdio.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdisectn.h"

/* API includes */
#include "apitype.h"
#include "api_eve.h"
#include "apievent.h"
#include "apixdbg.h"
#include "apisienq.h"
#include "apidbm.h"

/* Intermodule includes */
#include "coredbg.h"
#include "apicagen.h"
#include "cmi_cmm.h"
#include "database.h"
#include "eitscan.h"
#include "eitsc.h"
#include "crcommon.h"

/* Intramodule includes */
#include "eve.h"

#ifdef CDB_USED
#include "apicdb.h"
#include "cdb.h"
#endif

#if !defined(CDB_USED)
#ifdef AZ_MULTIPLE_BUFFER
static UBYTE enquiry_status = OUTSIDE_AZ_SCREEN;
#endif
#endif

#if !defined(CDB_USED)
/*******************************************************************************
 *
 *  Function Name : APICommenceEventAZEnquiry
 *  Description   : This API tells CORE to start the search of the events based
 *                  on the passed parameter. The CORE prepares the search results
 *                  and when ready, sends an event to application informing that
 *                  the event data can be fetched. Once this API is called, until
 *                  the APIFinishAZEnquiry() is called.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APICommenceEventAZEnquiry (AZ_LIST_SEARCH_CRITERIA *search_criteria, TAG *search_result_tag)
{
#ifdef AZ_MODULE
    STATUS status = ILLEGAL_PARAMETER;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APICommenceEventAZEnquiry", "Called by task %03lu", CORE_GET_TASK_ID));

#ifdef AZ_MULTIPLE_BUFFER
    SetEnquiryStatus(INSIDE_AZ_SCREEN);
    ResetEnquiryStatus(OUTSIDE_AZ_SCREEN);
#endif

    if((search_criteria != NULL)
          &&(search_result_tag != NULL))
    {
        if (*search_result_tag == (TAG) 0xFFFF)
        {
            /* This is a new search. So get a new tag */
            status = EVEGetFreeTag(search_result_tag);
        }
        else if (EVEGetTagStatus(*search_result_tag) == OK)
        {
            /* This is a new search. So get a new tag */
            status = OK;
        }
        else
        {
            /* invalid tag */
            status = NOT_OK;
        }

        if (status == OK)
        {
            status = EVECommenceEventAZEnquiry(search_criteria, *search_result_tag);
        }
        else
        {
            status = ERR_AZ_SEARCH;
        }
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APICommenceEventAZEnquiry", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
#else

    API_DVBSI_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APICommenceEventAZEnquiry", "FEATURE NOT SUPPORTED Called by task %03lu", CORE_GET_TASK_ID));

    return (FEATURE_NOT_SUPPORTED);
#endif
}

/*******************************************************************************
 *
 *  Function Name : APIGetAZEvent
 *  Description   : This API gives the required event information to application
 *                  based on passed information by the application. The event
 *                  returned is a part of the searched list and based on the
 *                  navigation direction as well as the number of events to be
 *                  moved up/down. This API can be called multiple times by
 *                  application before actually closing the search.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIGetAZEvent ( TAG search_result_tag,
                       AZ_NAVIGATION_DIRECTION navigation_direction,
                       UBYTE number_of_events_to_skip,
                       SEARCHED_EVENT_TYPE *event_type,
                       DVB_EVENT_REF *search_event)
{
#ifdef AZ_MODULE
    STATUS status = NOT_OK;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetAZEvent", "Called by task %03lu", CORE_GET_TASK_ID));

    status = EVEGetTagStatus(search_result_tag);
    if (status == OK)
    {
       if ((navigation_direction <= NAVIGATE_FORWARD)
             &&(event_type)
             &&(search_event))
       {
           status = EVEGetAZEvent (search_result_tag,
                                      navigation_direction,
                                      number_of_events_to_skip,
                                      event_type,
                                   search_event);
       }
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetAZEvent", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
#else

    API_DVBSI_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetAZEvent", "FEATURE NOT SUPPORTED Called by task %03lu", CORE_GET_TASK_ID));

    return (FEATURE_NOT_SUPPORTED);
#endif
}

/*******************************************************************************
 *
 *  Function Name : APIGetAZEventCount
 *  Description   : This API gives the count of specific type of events in a
 *                  specific search list. If the type of event specified is
 *                  MAIN_COLLAPSED_EVENT, the CORE returns the number of
 *                  COLLAPSED_EVENT in the current MAIN_COLLAPSED_EVENT.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIGetAZEventCount (TAG search_result_tag, SEARCHED_EVENT_TYPE event_type, USHORT *number_of_events)
{
#ifdef AZ_MODULE
    STATUS status = NOT_OK;
    ULONG search_list_index;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetAZEventCount", "Called by task %03lu", CORE_GET_TASK_ID));

    status = EVEGetTagStatus (search_result_tag);
    if (status == OK)
    {
       if ((event_type <= MAIN_COLLAPSED_EVENT)
             &&(number_of_events))
       {
           search_list_index = (ULONG) search_result_tag;

           status = EVEGetAZEventCount(search_list_index,
                                       event_type,
                                       number_of_events);
       }
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetAZEventCount", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
#else

    API_DVBSI_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetAZEventCount", "FEATURE NOT SUPPORTED Called by task %03lu", CORE_GET_TASK_ID));

    return (FEATURE_NOT_SUPPORTED);
#endif
}

/*******************************************************************************
 *
 *  Function Name : APIFinishEventAZEnquiry
 *  Description   : This API closes the search and the list is no longer used to
 *                  retrieve the data.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIFinishEventAZEnquiry (TAG search_result_tag)
{
#ifdef AZ_MODULE
    STATUS status = NOT_OK;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIFinishEventAZEnquiry", "Called by task %03lu", CORE_GET_TASK_ID));

    status = EVEGetTagStatus(search_result_tag);
    if (status == OK)
    {
       status = EVEFreeTagStatus(search_result_tag);
    }

#ifdef  AZ_MULTIPLE_BUFFER

    SetEnquiryStatus(OUTSIDE_AZ_SCREEN);
    ResetEnquiryStatus(INSIDE_AZ_SCREEN);

    if(GetEnquiryStatus() & UPDATE_AZ_PENDING)
    {
        ADAMGetBackupInAZMultiBuffer();

    }

#endif

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIFinishEventAZEnquiry", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;

#else

    API_DVBSI_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIFinishEventAZEnquiry", "FEATURE NOT SUPPORTED Called by task %03lu", CORE_GET_TASK_ID));

    return (FEATURE_NOT_SUPPORTED);
#endif
}

#ifdef AZ_MULTIPLE_BUFFER

/*******************************************************************************
 *
 *  Function Name : SetEnquiryStatus
 *  Description   : This method sets the enquiry_status if the user is browsing
 *                  through A-Z Screen
 *
 *  Parameters    : Variable to be Set
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/


void SetEnquiryStatus(UBYTE check_enquiry_status)
{
    enquiry_status |= check_enquiry_status;
}


/*******************************************************************************
 *
 *  Function Name : ResetEnquiryStatus
 *  Description   : This method resets the enquiry_status if the user is out of
 *                  A-Z Screen
 *
 *  Parameters    : check_enquiry_status: Variable to be Reset
 *  Changes       :
 *  Returns       : NONE
 *
 ******************************************************************************/



void ResetEnquiryStatus(UBYTE check_enquiry_status)
{
    enquiry_status &= (~check_enquiry_status);
}

/*******************************************************************************
 *
 *  Function Name : SetEnquiryStatus
 *  Description   : This method gets the enquiry_status if the user is browsing
 *                  through A-Z Screen
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/


UBYTE GetEnquiryStatus(void)
{
    return(enquiry_status);
}

#endif

#else
/*******************************************************************************
 *
 *  Function Name : APICommenceEventAZEnquiry
 *  Description   : This API tells CORE to start the search of the events based
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APICommenceEventAZEnquiry (AZ_LIST_SEARCH_CRITERIA *search_criteria, TAG *search_result_tag)
{
    CDB_SEARCH_PARAMS_EX cdb_srch_params;
    CDB_SEARCH_CRITERIA cdb_srch_criteria;
    TAG search_handle = NULL;
    char input_string[CDB_MAX_INPUT_STRING_LENGTH+1] = {0};
    char output_string[CDB_MAX_INPUT_STRING_LENGTH+1] = {0};
    int indx = 0;
    STATUS status;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APICommenceEventAZEnquiry", "Called by task %03lu", CORE_GET_TASK_ID));

    /* to make sure - initialise */
    memset(&cdb_srch_params, 0, sizeof(CDB_SEARCH_PARAMS_EX));
    memset(&cdb_srch_criteria, 0, sizeof(CDB_SEARCH_CRITERIA));
    memset(input_string, 0, CDB_MAX_INPUT_STRING_LENGTH+1);

    CDB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APICommenceEventAZEnquiry", "NoOfChars = %d", search_criteria->no_of_chars));

    for (indx = 0; indx < search_criteria->no_of_chars &&
            search_criteria->no_of_chars < CDB_MAX_INPUT_STRING_LENGTH; indx++)
    {
        input_string[indx] = *(search_criteria->search_string + indx);
    }
    input_string[indx] = '\0'; /* to make sure */

    /* convert to match the starting word */
    sprintf(output_string, "'%s%%'", input_string);

    CDB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APICommenceEventAZEnquiry", "search_string = %s", output_string));

    cdb_srch_criteria.input_string = output_string;

    if (search_criteria->event_genre_condition == TRUE)
    {
        cdb_srch_criteria.event_genre = search_criteria->event_genre;
        cdb_srch_criteria.search_combo = CDB_SF_EVENT_NAME|CDB_SF_EVENT_GENRE;
    }
    else
    {
        cdb_srch_criteria.search_combo = CDB_SF_EVENT_NAME;
    }

    cdb_srch_criteria.sort_field = SORT_EVENT_NAME;

    cdb_srch_params.search_criteria = &cdb_srch_criteria;
    cdb_srch_params.search_handle = &search_handle;
    cdb_srch_params.search_callback = NULL;
	cdb_srch_params.user_ctx = 0;
    status = CDB_CCI_SearchEvents(&cdb_srch_params, CDB_AZ_SEARCH, NULL);
    if(status != OK)
    {
        CDB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APICommenceEventAZEnquiry", "CDBEventSearch status = %d", status));

        API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APICommenceEventAZEnquiry", "Called by task %03lu", CORE_GET_TASK_ID));

        return ERR_AZ_SEARCH;
    }
    /* update search handle */
    *search_result_tag = search_handle;

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APICommenceEventAZEnquiry", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIGetAZEvent
 *  Description   : This API gives the required event information to application
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIGetAZEvent ( TAG search_result_tag,
                       AZ_NAVIGATION_DIRECTION navigation_direction,
                       UBYTE number_of_events_to_skip,
                       SEARCHED_EVENT_TYPE *event_type,
                       DVB_EVENT_REF *search_event)
{
    STATUS status = NOT_OK;
    CDB_SEARCH_RESULT cdb_srch_result;
    UBYTE event_name[CDB_MAX_EVENT_NAME_LENGTH + 1];
    SEARCH_DIRECTION srch_direction = PREV_RESULT_SET;
    USHORT get_n_items = 1;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetAZEvent", "Called by task %03lu", CORE_GET_TASK_ID));

    memset(&cdb_srch_result, 0, sizeof(CDB_SEARCH_RESULT));
    cdb_srch_result.event_name = event_name;

    if (navigation_direction)
    {
        srch_direction = NEXT_RESULT_SET;
    }

    CDB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIGetAZEvent",
        "Navigation=%s numberOfEventsToSkip=%d", ((navigation_direction==0)?"NAVIGATE_BACKWARD":"NAVIGATE_FORWARD"),
        number_of_events_to_skip));

    status = CDB_CCI_GetSearchResults(search_result_tag, &cdb_srch_result,
                                    srch_direction, number_of_events_to_skip, &get_n_items);

    if (status == OK)
    {
        search_event->service_id = cdb_srch_result.event_reference.service_id;
        search_event->event_id = cdb_srch_result.event_reference.event_id;
        search_event->original_network_id = cdb_srch_result.event_reference.original_network_id;
        search_event->transport_stream_id = cdb_srch_result.event_reference.transport_stream_id;
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetAZEvent", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIGetAZEventCount
 *  Description   : This API gives the count of specific type of events in a
 *                  specific search list. If the type of event specified is
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIGetAZEventCount (TAG search_result_tag, SEARCHED_EVENT_TYPE event_type, USHORT *number_of_events)
{
    STATUS status;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetAZEventCount", "Called by task %03lu", CORE_GET_TASK_ID));

    status = CDB_CCI_GetSearchResultCount(search_result_tag, number_of_events);

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetAZEventCount", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : APIFinishEventAZEnquiry
 *  Description   : This API closes the search and the list is no longer used to
 *                  retrieve the data.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIFinishEventAZEnquiry (TAG search_result_tag)
{
    STATUS status;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIFinishEventAZEnquiry", "Called by task %03lu", CORE_GET_TASK_ID));

    status = CDB_CCI_CancelEventSearch(search_result_tag);

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIFinishEventAZEnquiry", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return (status);
}

#endif

