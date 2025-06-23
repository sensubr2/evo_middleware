/******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  DataProviderEngine                                  *
*  Task/Module Name    :  Event Module                                        *
*  File Name           :  eventquery.h                                       *
*  Author              :  Frank                                               *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Header file includes structure and Prototype        *
*                      :  of event db functions                               *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.00  $$Author:   Frank  $$Date:   May 31 2012 10:45:02  $    *
*                                                                             *
******************************************************************************/
#ifndef _EVENT_QUERY_H_
#define _EVENT_QUERY_H_

/* TODO: need to allign with Core value of CDB_MAX_EVENT_NAME_LENGTH.
   This length inlcudes NULL Termination + Lang prefix also */
#define EVENT_QUERY_MAX_NAME_LENGTH             (65)

/* TODO: need to allign with Core value of CDB_MAX_EVENT_SYNOPSIS_LENGTH.
   This length inlcudes NULL Termination + Lang prefix also */
#define EVENT_QUERY_MAX_DESCRIPTION_LENGTH      (255)

#define EVENT_QUERY_MAX_LANGUAGE_CODE_LENGTH    (16)

#define EVENT_QUERY_MAX_SHORT_NAME_LENGTH       (8)

typedef enum _PROGRAM_SERVICE_EVENT_FILTER_TYPE
{
    PROGRAM_SERVICE_EVENT_FILTER_TYPE_NO_FILTER = 0,
    PROGRAM_SERVICE_EVENT_FILTER_TYPE_BEGIN_DATE_AND_END_DATE   = 1,
    PROGRAM_SERVICE_EVENT_FILTER_TYPE_BEGIN_DATE_COUNT_AND_DIRECTION
} PROGRAM_SERVICE_EVENT_FILTER_TYPE;

typedef struct _EVENT_PARAMS
{
    USHORT event_id;
    UBYTE event_name[EVENT_QUERY_MAX_NAME_LENGTH];
    UBYTE event_description[EVENT_QUERY_MAX_DESCRIPTION_LENGTH];
    //startTime in seconds.
    ULONG start_time;
    //duration in seconds.
    ULONG duration;
    UBYTE language_code[EVENT_QUERY_MAX_LANGUAGE_CODE_LENGTH];
    UBYTE event_content;
    UBYTE user_nibbles;
    UBYTE free_ca_mode;
} EVENT_PARAMS;

typedef struct _EVENT_FILTER_PARAMS
{
    UBYTE filter_type;
    ULONG start_time;
    ULONG end_time;
    USHORT count;
    UBYTE is_forward;
} EVENT_FILTER_PARAMS;

typedef struct _GLOBAL_SEARCH_EVENT_PARAMS
{
    ULONG row_id;
    ULONG event_id;
    ULONG start_day;
    ULONG duration;
    ULONG start_time;
    ULONG event_type;
    UBYTE content_nibble;
    UBYTE user_nibble;
    UBYTE running_status;
    UBYTE free_CA_mode;
    UBYTE day_index;
    UBYTE event_name[EVENT_QUERY_MAX_NAME_LENGTH];
    UBYTE event_short_name[EVENT_QUERY_MAX_SHORT_NAME_LENGTH];
    UBYTE event_description[EVENT_QUERY_MAX_DESCRIPTION_LENGTH];
    ULONG Service_hash_key;
} GLOBAL_SEARCH_EVENT_PARAMS;

typedef STATUS (*EVENTQUERY_ClBk)(void *arg, void *payload);

/*******************************************************************************
 *
 *  Function Name : EVENTQUERY_RetrieveProgramEvents
 *  Description   : Retrieve program events
 *
 *  Parameters    : IN: ULONG service_hash_Key
 *                      EVENT_FILTER_PARAMS *event_filter_params
 *                      void *arg
 *                      EVENTQUERY_ClBk *event_query_clbk
 *  Changes       :
 *  Returns       : SQLITE_OK on Success. SQLITE_ERROR on Failure
 *
 ******************************************************************************/
int EVENTQUERY_RetrieveProgramEvents(ULONG service_hash_Key,
                                      EVENT_FILTER_PARAMS *event_filter_params,
                                      void *arg, EVENTQUERY_ClBk event_query_clbk);

/*******************************************************************************
 *
 *  Function Name : EVENTQUERY_RetrieveProgramEventsForAutoCompleteSearch
 *  Description   : Method for retrieve program event.
 *
 *  Parameters    : IN: Session information and Callback function.
 *  Changes       :
 *  Returns       : SQLITE_OK on Success. ERROR on Failure
 *
 ******************************************************************************/
STATUS EVENTQUERY_RetrieveProgramEventsForAutoCompleteSearch(_out_ AUTO_COMPLETE_SEARCH_SESSION_INFO *pArg,
                                                             _out_ EVENTQUERY_ClBk clbkFunc);

/*******************************************************************************
 *
 *  Function Name : EVENTQUERY_RetrieveProgramEventsForGlobalSearch
 *  Description   : Method for retrieve program event for global search
 *
 *  Parameters    : IN: char *search_str
 *                      APP_GLOBAL_SEARCH_FILTER *filter
 *                      SORT_CRITERIA *criteria
 *                      APP_GLOBAL_SEARCH_EVENTS_ARGS *param_args
 *                      EVENTQUERY_ClBk clbkFunc
 *  Changes       :
 *  Returns       : OK on Success. ERROR on Failure
 *
 ******************************************************************************/
STATUS EVENTQUERY_RetrieveProgramEventsForGlobalSearch(_in_ char *search_str,
                                                       _in_ APP_GLOBAL_SEARCH_FILTER *filter,
                                                       _in_ SORT_CRITERIA *criteria,
                                                       _out_ APP_GLOBAL_SEARCH_EVENTS_ARGS *pArg,
                                                       _out_ EVENTQUERY_ClBk clbkFunc);
#endif /* _EVENT_QUERY_H_ */

