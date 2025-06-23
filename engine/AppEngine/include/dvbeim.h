/******************************************************************************
*            Copyright (c) 2006         : NDS - News Digital Systems              *
*                                                                              *
*             P R O P R I E T A R Y         C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                              *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  SI Event Module                                      *
*  File Name           :  DVBEIM.h                                              *
*  Author               :  Ramaraj Bijur                                       *
*  Originated           :                                                      *
*                                                                              *
*  Description           :  Interface to deal with Application SI event database*
*                       :                                                      *
*                                                                              *
*******************************************************************************
*                                                                              *
*  Last Modification  (Ref. PVCS for Modification History)                      *
*  -------------------------------------------------------                      *
*  $Revision:   1.16  $$Author:   saimanojt  $$Date:   Jul 04 2007 17:25:42  $ *
*                                                                              *
******************************************************************************/

#ifndef _DVBEIM_H_
#define _DVBEIM_H_


#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif


#ifdef EVENT_CACHE_SUPPORTED
    #define MAX_GRID_ROW            (8)
#else
    #define MAX_GRID_ROW            (1)
#endif

/* NOTE:eventually this will be in the API (core should provide) */
/* content flag interpretations */
#define CONTENT_BIT_MULTI_LANGUAGE                    (0x01)
#define CONTENT_BIT_MULTI_EVENT_PPV_FLAG            (0x02)
#define CONTENT_BIT_FECM_EXISTS_FLAG                (0x04)
#define CONTENT_BIT_PPV_FLAG                        (0x08)

#define CONTENT_SI_FLAG_DATA                        (0xF0)
#define CONTENT_SI_CONTENT_DATA                     (0x0F)

#define SYNOPSIS_MAX_SIZE                            (255)

#define SYSTEM_MAX_NUM_DVB_EVENT_CACHE                (256)

#define DVB_EVENT_FILTER_NONE_MASK                    (0x0000)
#define DVB_EVENT_FILTER_DURATION_MASK                (0x0001)
#define DVB_EVENT_FILTER_NUM_EVENT_MASK             (0x0002)
#define DVB_EVENT_FILTER_EVT_CATEGORY_MASK            (0x0004)

#define PRESENT_EVENT_INCLUDED                        (0)
#define PRESENT_EVENT_EXCLUDED                        (1)
/* UNDECIDED_TIME is used to define the event start time or duration of an
undecided event transmitted in ISDB Tb*/
#define UNDECIDED_TIME                              (1)

#define EPGE_MAX_EVENT_PROPERTY                     (1)

#ifdef EPGE_MAX_DVB_EXTENDED_EVENT_INFO_LEN
#define MAX_DVB_EX_EVENT_INFO_LEN_INC_NULL (EPGE_MAX_DVB_EXTENDED_EVENT_INFO_LEN + 2)
#endif

/*  The max number of EPG info bytes that are supported. This value should be consistent
    with value defined in DVBEvent.java */
#ifndef MAX_NUM_EPG_INFO_BYTES
#define MAX_NUM_EPG_INFO_BYTES                        (1)
#endif

#define NUM_XTV_REC_REPLAY_DESC_BYTES        (2)

/* ULive01266866: EPG can get the descriptor of size maximum of 255 bytes.
   EPG can get 255 bytes only for the descriptor EXTENDED_SERVICE_DESCRIPTOR and
   other than this, it can get only 1 byte.*/
#define MAX_NUM_EPG_SERVICE_INFO_BYTES    (255)

/* OPPV id is 5 letter id */
#define OPPV_CONTENT_IDENTIFIER_SIZE                (5)

/* Service name maximum character length should be 30 inclusive of null character */
#define MAX_EVENT_NAME_LENGTH (30)

#define SUB_GENRE_ALL_MASK    (0x0100)

#define MATCH_GENRE(a, b, mask) ((a & 0x00FF) == 0) || (((b & 0x00FF) & (mask & 0x00FF)) == ((a & 0x00FF) & (mask & 0x00FF)))

/*Maximum number of re-telecast events supported.*/
#define MAX_NUM_DVB_REPEAT_EVENTS       (7)

#define MAX_META_DATA_SUPPORTED_EVENT_PROPRETY   (1)

typedef struct
    _DVB_EVENT_FILTER
    {
        ULONG start_time                ;
        ULONG duration                    ;
        ULONG num_required_events        ;
        USHORT genre_type                ;
        ULONG filter_mask                ;
        USHORT genre_mask                ;
    }DVB_EVENT_FILTER;

/* \note : this structure duplicated in LPS(LPS_BOOKABLE_EVENT_INFO) for booking
 * scenarios to pass the SI data from AppEngine/PPM to LPS.
 * There is no mapping function defined for changing AppEngine structure to LPS
 * structure, so please take care changes of any paramaeter addition/deletion in
 * both places
 */
typedef union
    _SCHEDULE_EVENT
    {
        GRID_EVENT_INFO            evt_grid                ;
        GENRE_SCH_GRID_EVENT    evt_grid_item            ;
        NVOD_GENRE_REF_EVENT    nvod_evt_grid_item        ;
        NVOD_TIME_SHIFT_EVENT    nvod_ts_grid_item        ;
    }SCHEDULE_EVENT;

typedef struct _DVB_EVENT_INFO
{
    DVB_EVENT_REF   evt_ref;
    USHORT          evt_start_day;
    ULONG           evt_start_time;
    ULONG           evt_duration;
    UBYTE           evt_genre;
    UBYTE           evt_content;
    UBYTE           evt_rating;
}DVB_EVENT_INFO;

typedef struct _PROGRAM_EVENT_INFO
{
    USHORT event_id;
    UBYTE   event_name[EPGE_NV_MAX_EVENT_NAME_SIZE + 1];
    UBYTE   event_synopsis[SYNOPSIS_MAX_SIZE];
    //startTime in seconds.
    ULONG   event_startTime;
    //duration in seconds.
    ULONG   event_duration;
    UBYTE   *event_language_code;
    UBYTE   event_content;
    UBYTE   user_nibbles;
    UBYTE   event_freeCAmode;
}PROGRAM_EVENT_INFO;

typedef struct
    _GRID_EVENT
    {
        LOCATOR loc;
        GRID_EVENT_INFO *dvb_evt;
    }GRID_EVENT;

typedef struct
    _DVB_EVENT_LIST
    {
        union
        {
            GRID_EVENT      dvb_grid_evt    ;
            DVB_EVENT_REF    *dvb_evt_ref    ;
        }evt_ref_list;

        USHORT            evt_ref_list_size    ;
    }DVB_EVENT_LIST;

typedef struct
    _PARENTAL_BROADCASTER_ICON_INFO
    {
        USHORT    logo_to_be_displayed;
        USHORT    display_duration;
    }PARENTAL_BROADCASTER_ICON_INFO;

#ifdef FEATURE_EVENT_REPEAT_INFO
typedef struct
    _DVB_EVENT_REPEAT_INFO_LIST
    {
        EVENT_REPEAT_INFO    *evt_repeat_info_list;
        UBYTE                evt_repeat_info_list_size;
    }DVB_EVENT_REPEAT_INFO_LIST;
#endif /*FEATURE_EVENT_REPEAT_INFO*/

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
typedef struct
_GRID_SI_EPG_QUERY_SERVICE_DATA
{
    USHORT service_index[EPGE_MAX_GRID_SERVICES];
    UBYTE  list_id;
}SI_QUERY_EPG_SERVICE_LIST_DATA;
#endif


typedef struct
_GRID_SI_QUERY_REQUEST_FILTER
{
    DVB_SERVICE_LOC_LIST            service_loc_list;
    DVB_EVENT_FILTER                evt_filter;
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
    SI_QUERY_EPG_SERVICE_LIST_DATA  service_list_data;
#endif
    USHORT                          request_filter_type;
    UBYTE                           event_list_flag;
    UBYTE                           scroll_direction;
}GRID_SI_QUERY_REQUEST_FILTER;

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
typedef struct _GRID_QUERY_{
    SI_QUERY_EPG_SERVICE_LIST_DATA service_list_data;
    ULONG grid_resp;
    ULONG start_time;
    USHORT serv_ref_list_size;
    UBYTE in_used;
    UBYTE unused; /* not in use, added for structure padding */
    ULONG duration;
    ULONG filter_mask;
}GRID_QUERY;
#endif

typedef enum
    _RECORD_REPLAY_CONTROL_TYPE
    {
        RECORD_CONTROL = 0,
        REPLAY_CONTROL,
        NPVR_CONTROL,
        RESTART_CONTROL,
        START_PREVIOUS_CONTROL,
        START_OVER_CONTROL,
        START_NEXT_CONTROL
    } RECORD_REPLAY_CONTROL_TYPE;

typedef enum
    _RECORD_REPLAY_CONTROL_MASK
    {
        RECORD_CONTROL_MASK = 0x03,
        REPLAY_CONTROL_MASK = 0x0C,
        NPVR_CONTROL_MASK   = 0x20,
        RESTART_CONTROL_MASK = 0x40,
        RESTART_AVAILABILITY_CONTROL_MASK = 0x07,
        START_PREVIOUS_MASK = 0x04,
        START_OVER_MASK = 0x02,
        START_NEXT_MASK = 0x01
    } RECORD_REPLAY_CONTROL_MASK;

/* Enumerations for Content Source Types.  These values are directly mapped to
   the values present in ContentSourceTypes.java file. */
typedef enum _CONTENT_SOURCE_TYPE
{
    CONTENT_SOURCE_TYPE_UNDEF,
    CONTENT_SOURCE_TYPE_BROADCAST_EVENT,
    CONTENT_SOURCE_TYPE_RECORDED_EVENT,
    CONTENT_SOURCE_TYPE_DOWNLOADED_EVENT,
    CONTENT_SOURCE_TYPE_PDL_ASSET,
    CONTENT_SOURCE_TYPE_VOD_ASSET,
    CONTENT_SOURCE_TYPE_RESTART_TV_ASSET,
    CONTENT_SOURCE_TYPE_CATCHUP_TV_ASSET,
    CONTENT_SOURCE_TYPE_DLNA_ASSET,
    CONTENT_SOURCE_TYPE_GROUP_ASSET,
    CONTENT_SOURCE_TYPE_COLLECTION,
    CONTENT_SOURCE_TYPE_PURCHASE_HISTORY,
    CONTENT_SOURCE_TYPE_LAST_VALUE
} CONTENT_SOURCE_TYPE;

typedef struct _EVENT_METADATA_REQUEST_INFO
{
    NDS_TIME start_date_time;
    LOCATOR locator;
    ULONG window_duration;
    USHORT property_list[MAX_META_DATA_SUPPORTED_EVENT_PROPRETY];
    ULONG num_of_properties;
} EVENT_METADATA_REQUEST_INFO;

typedef enum _SI_METDADATA_FILTER_TYPE
{
    SI_METADATA_FILTER_LOCATOR = 1,
    SI_METADATA_FILTER_START_TIME,
    SI_METADATA_FILTER_DURATION
}SI_METDADATA_FILTER_TYPE;

typedef struct _PL_EVENT_METADATA
{
    STATUS request_status;
    ULONG request_handle;
}PL_EVENT_METADATA;

typedef enum _SI_METADATA_REQUEST_STATUS
{
    SI_METADATA_REQUEST_STATUS_SUCCESS = 0,
    SI_METADATA_REQUEST_STATUS_FAILURE = 1
}SI_METADATA_REQUEST_STATUS;

typedef enum _SI_MD_RET_STATUS
{
    MD_RET_STATUS_MEMORY_UNAVAILABLE = 2
}SI_MD_RET_STATUS;

typedef void(*MetadataEventPropertyClbkHandler)( _in_ UBYTE req_status,
                    _in_ ULONG req_handle, _in_ void* payload);

/********************External Functions Exposed***********************/

/*********************************************************************/
/* Function: ENGAPIDvbEimGetEventListCache                             */
/*                                                                     */
/* Description: Service list cache will be created                     */
/*                                                                     */
/* Returns:                                                          */
/*     STATUS     OK        :                                             */
/*                        :                                             */
/* Parameters:                                                         */
/*********************************************************************/
STATUS
    ENGAPIDvbEimGetEventListCache(_in_ LOCATOR *serv_loc,
        _in_ DVB_EVENT_FILTER *evt_filter, _out_ DVB_EVENT_LIST *evt_list);

/*********************************************************************/
/* Function: ENGAPIDvbEimDestroyEventListCache                         */
/*                                                                     */
/* Description: Service list cache will be created                     */
/*                                                                     */
/* Returns:                                                          */
/*     STATUS     OK        :                                             */
/*                        :                                             */
/* Parameters:                                                         */
/*********************************************************************/
STATUS
    ENGAPIDvbEimDestroyEventListCache(_in_ LOCATOR *serv_loc,
        _in_ DVB_EVENT_FILTER *evt_filter);

/*********************************************************************/
/* Function: ENGAPIDvbEimGetEventInfo                                 */
/*                                                                     */
/* Description: Service list cache will be craeted                     */
/*                                                                     */
/* Returns:                                                          */
/*     STATUS     OK        :                                             */
/*                        :                                             */
/* Parameters:                                                         */
/*********************************************************************/
STATUS
    ENGAPIDvbEimGetEventInfo(_in_ LOCATOR *evt_loc,
        _out_ SCHEDULE_EVENT *sch_event_info);

/*********************************************************************/
/* Function: ENGAPIDvbEimGetEventContent                             */
/*                                                                     */
/* Description: Service list cache will be craeted                     */
/*                                                                     */
/* Returns:                                                          */
/*     STATUS     OK        :                                             */
/*                        :                                             */
/* Parameters:                                                         */
/*********************************************************************/
STATUS
    ENGAPIDvbEimGetEventContent(_in_ UBYTE *si_data, _out_ UBYTE *content);

/*********************************************************************/
/* Function: ENGAPIDvbEimGetEventSIFlags                             */
/*                                                                     */
/* Description: Service list cache will be created                     */
/*                                                                     */
/* Returns:                                                          */
/*     STATUS     OK        :                                             */
/*                        :                                             */
/* Parameters:                                                         */
/*********************************************************************/
STATUS
    ENGAPIDvbEimGetEventSIFlags(_in_ UBYTE *si_data, _out_ UBYTE *si_flag_mask);

/*********************************************************************/
/* Function: ENGAPIDvbEimGetEventName                                 */
/*                                                                     */
/* Description: Service list cache will be created                     */
/*                                                                     */
/* Returns:                                                          */
/*     STATUS     OK        :                                             */
/*                        :                                             */
/* Parameters:                                                         */
/*********************************************************************/
STATUS
    ENGAPIDvbEimGetEventName(_in_ LOCATOR *evt_loc, _out_ UBYTE *evt_name,
        _in_out_ USHORT *size);


/*********************************************************************/
/* Function: ENGAPIDvbEimGetContentID                                 */
/*                                                                     */
/* Description: Get contentID from event DB                 */
/*                                                                     */
/* Returns:                                                          */
/*     STATUS     OK        :                                             */
/*                        :                                             */
/* Parameters:                                                         */
/*********************************************************************/
STATUS ENGAPIDvbEimGetContentID( _in_ LOCATOR *evt_loc,_out_ UBYTE *contentID,
        _in_out_ USHORT *size);


/*********************************************************************/
/* Function: ENGAPIDvbEimGetInstanceID                                 */
/*                                                                     */
/* Description: Get InstanceID from event DB                     */
/*                                                                     */
/* Returns:                                                          */
/*     STATUS     OK        :                                             */
/*                        :                                             */
/* Parameters:                                                         */
/*********************************************************************/
STATUS ENGAPIDvbEimGetInstanceID( _in_ LOCATOR *evt_loc,_out_ UBYTE *instanceID,
        _in_out_ USHORT *size);



/*********************************************************************/
/* Function: ENGAPIDvbEimGetEventDescription                         */
/*                                                                     */
/* Description: Service list cache will be created                     */
/*                                                                     */
/* Returns:                                                          */
/*     STATUS     OK        :                                             */
/*                        :                                             */
/* Parameters:                                                         */
/*********************************************************************/
STATUS
    ENGAPIDvbEimGetEventDescription(_in_ LOCATOR *evt_loc,
        _out_ UBYTE *evt_desc,    _in_out_ USHORT *size);


/*********************************************************************/
/* Function: ENGAPIDvbEimGetEPGInfoBits                                 */
/*                                                                     */
/* Description: Get the specified number of epg info byes from core  */
/*                                                                     */
/* Returns:                                                          */
/*     STATUS     OK        :                                             */
/*                        :                                             */
/* Parameters:                                                         */
/*********************************************************************/
STATUS
    ENGAPIDvbEimGetEPGInfoBits(_in_ LOCATOR *evt_loc,
        _in_ UBYTE num_bytes, _out_ UBYTE* epg_info);

/*********************************************************************/
/* Function: ENGAPIDvbEimGetEventRecordReplayInfo                    */
/*                                                                   */
/* Description: Get the Record Replay info byes from core for        */
/*              the given Event.                                     */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK    : If it gets Record-Replay information         */
/*                      successfully from CORE.                      */
/*              ERROR : If it fails to get Record-Replay Info.       */
/* Parameters: LOCATOR *evt_loc: Event Locator                       */
/*             UBYTE *rec_rep_info : Record Replay Information.      */
/*********************************************************************/
STATUS ENGAPIDvbEimGetEventRecordReplayInfo(_in_ LOCATOR *evt_loc,
                                            _out_ UBYTE *rec_rep_info,
                                            _in_ UBYTE num_bytes);

/*********************************************************************/
/* Function:    ENGAPIGetCurrentEventInfo                              */
/*                                                                     */
/* Description: Returns current live event info                         */
/*                                                                     */
/* Returns:                                                          */
/*     STATUS     OK        :                                             */
/*                        :                                             */
/* Parameters:                                                         */
/*********************************************************************/
STATUS
    ENGAPIDvbEimGetCurrentEventInfo(_in_out_ LOCATOR* locator);

/*********************************************************************/
/* Function:    ENGAPIDvbEimIsSeriesEvent                             */
/*                                                                     */
/* Description: Checks the event is belongs to series or not         */
/*                                                                     */
/* Returns:                                                          */
/*     STATUS     OK        :                                             */
/*                                                                     */
/* Parameters:                                                         */
/*                _in_ LOCATOR *evt_loc                                */
/*              _out_ BOOLEAN *is_series                              */
/*********************************************************************/
STATUS
    ENGAPIDvbEimIsSeriesEvent(_in_ LOCATOR *evt_loc, _out_ BOOLEAN *is_series);


/*********************************************************************/
/* Function:    ENGAPIDvbEimGetDVBEitPFInfo                             */
/*                                                                     */
/* Description: Gets the Event Info from PF                             */
/*                                                                     */
/* Returns:                                                          */
/*     STATUS     OK        :                                             */
/*                                                                     */
/* Parameters:                                                         */
/*                _in_ LOCATOR *evt_loc                                */
/*             _in_out_ SCHEDULE_EVENT *evt_info                     */
/*********************************************************************/
STATUS
    ENGAPIDvbEimGetDVBEitPFInfo(_in_ LOCATOR *evt_loc,
        _in_out_ SCHEDULE_EVENT *evt_info);

/*********************************************************************/
/* Function:    ENGAPIDvbEimGetDVBEitPFProgramEventInfo              */
/*                                                                   */
/* Description: Gets the ProgramEvent Info from PF                   */
/*                                                                   */
/* Returns    : STATUS - OK, If sucessfully able to return           */
/*                      otherwise ERROR.                             */
/*                                                                   */
/* Parameters: _in_ LOCATOR *srv_loc                                 */
/*             _in_ UBYTE present_following                          */
/*             _in_out_ SCHEDULE_EVENT *evt_info                     */
/*********************************************************************/
STATUS ENGAPIDvbEimGetDVBEitPFProgramEventInfo(_in_ SERVICE_REF *srv_ref,
       _in_ UBYTE present_following, _out_ PROGRAM_EVENT_INFO *program_event_info);

#ifdef FEATURE_EVENT_REPEAT_INFO
/*********************************************************************/
/* Function:    ENGAPIDvbEimGetDVBEventRepeatInfo                         */
/*                                                                     */
/* Description: Gets the Event Repeat Info from EIT                     */
/*                future broadcast time for the same event             */
/*                                                                     */
/* Returns:                                                          */
/*     STATUS     OK        :    if success                                        */
/*                ERROR    :    otherwise.                                */
/*                                                                     */
/* Parameters:                                                         */
/*                _in_ DVB_EVENT_REF *evt_ref                           */
/*             _out_ DVB_EVENT_REPEAT_INFO_LIST *event_repeat_info_list*/
/*********************************************************************/
STATUS
    ENGAPIDvbEimGetDVBEventRepeatInfo(_in_ LOCATOR *evt_loc,
             _out_ DVB_EVENT_REPEAT_INFO_LIST *event_repeat_info_list);
#endif /*FEATURE_EVENT_REPEAT_INFO*/

#ifdef FEATURE_EXT_EVENT_INFO
/******************************************************************************/
/* Function:    ENGAPIDvbEimGetExtendedEventDescription                       */
/*                                                                            */
/* Description: Gets the Event long description of the event from extended    */
/*              event info descriptor                                         */
/* Returns:                                                                   */
/*              STATUS : OK, if success                                       */
/*                       ERROR, otherwise.                                    */
/* Parameters:                                                                */
/*              _in_ LOCATOR *evt_loc                                         */
/*              _out_ UBYTE **ext_event_desc: Extended event description.     */
/*              _in_out_ USHORT *size                                         */
/*              _in_ ULONG evt_start_time                                     */
/******************************************************************************/

STATUS
    ENGAPIDvbEimGetExtendedEventDescription(_in_ LOCATOR *evt_loc, _out_ UBYTE **ext_event_desc,
        _in_out_ USHORT *size,_in_ ULONG evt_start_time);
#endif /*FEATURE_EXT_EVENT_INFO*/

/*********************************************************************************************
*Function: ENGAPIDvbEimSendGridSIQueryRequest
*  Description: This function accepts the query request and gets the query tag from Core
*               after calling Core API APIRequestEventInfo(...). This tag is to be returned
*               to EPG for fetching the response.
*  Parameters:
*             _in_ SI_QUERY_REQUEST_FILTER : This provides the input as the query type
*                                            and the id for which the request is made.
*             _out_ SI_QUERY_RESPONSE* : This provides the output value containing the tag and
*                                       status associated with the query request.
*  Returns:   STATUS : returns the core status:
*                   STATUS_ASYNC : If the request will be served asynchronously
*                   DATA_NOT_AVAILABLE: if the data is not available.
*                   ERROR: for any other errors.
***********************************************************************************************/
STATUS
    ENGAPIDvbEimSendGridSIQueryRequest(_in_ GRID_SI_QUERY_REQUEST_FILTER *request_filter, _out_ SI_QUERY_RESPONSE* query_resp);

/*********************************************************************************************
*Function: ENGAPIDvbEimCreateGridSiDataListCache
*  Description: This function accepts the query request and gets the query tag from Core
*               after calling Core API APIRequestEventInfo(...). This tag is to be returned
*               to EPG for fetching the response.
*  Parameters:
*             _in_ SI_QUERY_REQUEST_FILTER : This provides the input as the query type
*                                            and the id for which the request is made.
*             _out_ SI_QUERY_RESPONSE* : This provides the output value containing the tag and
*                                       status associated with the query request.
*  Returns:   STATUS : returns the core status:
*                   STATUS_ASYNC : If the request will be served asynchronously
*                   DATA_NOT_AVAILABLE: if the data is not available.
*                   ERROR: for any other errors.
***********************************************************************************************/
STATUS
    ENGAPIDvbEimCreateGridSiDataListCache(_in_ ULONG tag, _out_ DVB_EVENT_LIST *dvb_event_list, _in_out_ USHORT *retrive_services);

/*********************************************************************************************
*Function: ENGAPIDvbEimDestroyGridSiDataListCache
*  Description: This function invalidate the last request.
*
*  Parameters:
*             ULONG tag - Identifier for the request to be invalidate.
*
*  Returns:   STATUS : OK.
***********************************************************************************************/
STATUS
    ENGAPIDvbEimDestroyGridSiDataListCache(_in_ ULONG tag);

/*********************************************************************************************
*Function: ENGAPIDvbEimCancelGRIDSiQuery
*  Description: This function cancles the ongoing request.
*
*  Parameters:
*             SI_QUERY_TYPE siquery_type, _in_ ULONG tag
*
*  Returns:   STATUS : OK.
***********************************************************************************************/
STATUS
    ENGAPIDvbEimCancelGridSiQuery(_in_ SI_QUERY_TYPE siquery_type, _in_ ULONG tag);

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
/*********************************************************************/
/* Function: ENGAPIDvbEimGetGridQueryDataThroughGridResponse         */
/*                                                                     */
/* Description: Get the GRID_QUERY data corrosponds to grid response */
/*                                                                     */
/* Returns:                                                          */
/*     STATUS     OK        :                                             */
/*               ERROR    :                                             */
/* Parameters:    _in_ ULONG grid_resp                                 */
/*                _out_ GRID_QUERY *grid_query_data                    */
/*********************************************************************/

STATUS
    ENGAPIDvbEimGetGridQueryDataThroughGridResponse(_in_ ULONG grid_resp,
    _out_ GRID_QUERY **grid_query_data);
#endif

/*********************************************************************/
/* Function:    ENGAPIDvbEimGetLinkedEventLocator                    */
/*                                                                   */
/* Description: To get the Linked event locator                      */
/*                                                                   */
/* Returns:                                                          */
/* STATUS     OK      :                                              */
/*            ERROR     :                                            */
/* Parameters:                                                       */
/*              _in_ LOCATOR *evt_loc                                */
/*              _out_ LOCATOR *linked_locator                        */
/*********************************************************************/
STATUS ENGAPIDvbEimGetLinkedEventLocator(_in_ LOCATOR *evt_loc, _out_ LOCATOR *linked_locator);

/******************Internal Functions To AppEngine********************/

/*********************************************************************/
/* Function: DVBEIM_GetOPPVContentIdentifier                         */
/*                                                                     */
/* Description: Get the 5 digit identifier for OPPV events             */
/*                                                                     */
/* Returns:                                                          */
/*     STATUS     OK        :                                             */
/*               ERROR    :                                             */
/* Parameters:                                                         */
/*********************************************************************/

STATUS
    DVBEIM_GetOPPVContentIdentifier(_in_ LOCATOR *evt_loc, _out_ UBYTE* oppv_identifier);

/*********************************************************************/
/* Function: DVBEIM_GetExtendedEventInfo                             */
/*                                                                     */
/* Description: Service list cache will be created                     */
/*                                                                     */
/* Returns:                                                          */
/*     STATUS     OK        :                                             */
/*                        :                                             */
/* Parameters:                                                         */
/*********************************************************************/
STATUS
    DVBEIM_GetExtendedEventInfo(_in_ LOCATOR *evt_loc,
        _out_ EXTENDED_EVENT_INFO *sch_event_extended_info);

/*********************************************************************/
/* Function: DVBEIM_IsPrimaryComponent                                 */
/*                                                                     */
/* Description: Service list cache will be created                     */
/*                                                                     */
/* Returns:                                                          */
/*     STATUS     OK        :                                             */
/*                        :                                             */
/* Parameters:                                                         */
/*********************************************************************/
BOOLEAN
    DVBEIM_IsPrimaryComponent(_in_ LOCATOR *loc, _in_ ULONG stream_types);

/*********************************************************************/
/* Function:    DVBEIM_UpdateCurrentEventInfo                         */
/*                                                                     */
/* Description: update current live event info                         */
/*                                                                     */
/* Returns:                                                          */
/*     STATUS     OK        :                                             */
/*                        :                                             */
/* Parameters:                                                         */
/*********************************************************************/
void
    DVBEIM_UpdateCurrentEventInfo(_in_ LOCATOR *serv_loc);

/*********************************************************************/
/* Function:    DVBEIM_GetCRIDInfoFromEvent                             */
/*                                                                     */
/* Description: Get the CRID information from schedule                 */
/*                                                                     */
/* Returns:                                                          */
/*     STATUS     OK        :                                             */
/*                        :                                             */
/* Parameters:                                                         */
/*                _in_ LOCATOR *evt_loc                                */
/*              _out_ CRID_INFO *crid_info                              */
/*********************************************************************/
STATUS
    DVBEIM_GetCRIDInfoFromEvent(_in_ LOCATOR *evt_loc, _out_ CRID_INFO *crid_info);

/*********************************************************************/
/* Function: DVBEIM_ResetEventLocatorInfo             */
/*                                                                   */
/* Description          : resets the static variables which holds the*/
/*      event related information     */
/*                                                                   */
/* Returns                : NONE                                         */
/* Parameters           : NONE                                         */
/*********************************************************************/
void
    DVBEIM_ResetEventLocatorInfo (void);

/****************************************************************************************/
/* Function: DVBEIM_InitGlobals                                                                */
/*                                                                                        */
/* Description: Function To Initialize Unitialized global variables                                     */
/*                                                                                           */
/* Returns:                                                                                 */
/*                                                                                        */
/*Parameters:                                                                             */
/*                                                                                         */
/*****************************************************************************************/
void DVBEIM_InitGlobals(void);

/**********************************************************************/
/* Function: DVBEIM_GetPFEvent                                        */
/*                                                                    */
/* Description: Function To get the event information from PF table   */
/*                                                                    */
/* Returns: OK if it succeed                                          */
/*                                                                    */
/*Parameters: _in_  SERVICE_REF   *srv_ref                            */
/*            _out_ USHORT        *event_id                           */
/*            _out_ ULONG         *event end time                     */
/**********************************************************************/
STATUS DVBEIM_GetPFEvent(_in_ SERVICE_REF *srv_ref, _out_ USHORT *event_id,
    _out_ ULONG *event_end_time);

/*********************************************************************/
/* Function: ENGAPIDvbEimDVBEventFinalizer             */
/*                                                                   */
/* Description          : Finalizer native call implementation for */
/*                        DVB event object     */
/*                                                                   */
/* Returns                : NONE                                         */
/* Parameters           : ULONG event Handle value                     */
/*********************************************************************/
void
    ENGAPIDvbEimDVBEventFinalizer(ULONG evt_handle);

/*********************************************************************/
/* Function: ENGAPIDvbEimUpdateDVBEventHandleCount                     */
/*                                                                   */
/* Description          : Finalizer native call implementation for   */
/*                        count of the DVB event object                  */
/*                                                                   */
/* Returns                : NONE                                         */
/* Parameters           : ULONG event Handle value                     */
/*********************************************************************/
void
    ENGAPIDvbEimUpdateDVBEventHandleCount(ULONG evt_handle);

/*************************************************************************/
/* Function:     ENGAPIDvbEimIsEvtIdEqual                                */
/*                                                                       */
/* Description:  Compares the given DVB event ID for equality            */
/*                                                                       */
/* Why is this Function written ?                                        */
/*        For Girgit on Fusion project, the dvb event ID will not be   */
/*        unique for a given dvb event Fusion middleware gives different */
/*        dvb event IDs on each request even for the same events.         */
/*                                                                       */
/*        So, for GRE, the comparison of the two dvb locators cannot be  */
/*        done in Java layer, as they differ.                            */
/*                                                                       */
/*        This needs to done in the below layer by querying the          */
/*        additional properties from Fusion                              */
/*                                                                       */
/* Returns:                                                              */
/*        XSTATUS - XSTATUS_OK - As there is no lower layer call,        */
/*                               this function, as of now, always        */
/*                               returns XSTATUS_OK.                     */
/*                                                                       */
/*                               For GRE, it will return XSTATUS_ERROR   */
/*                               in case of any lower layer call failure */
/*                                                                       */
/* Parameters:                                                           */
/*        _in_  EVT_ID_TYPE dvb_evt_id_1                                 */
/*        _in_  EVT_ID_TYPE dvb_evt_id_2                                 */
/*        _out_ BOOLEAN*    is_equal                                     */
/*                                                                       */
/*************************************************************************/
XSTATUS
    ENGAPIDvbEimIsEvtIdEqual(_in_ EVT_ID_TYPE dvb_evt_id_1,
                                _in_ EVT_ID_TYPE dvb_evt_id_2,
                                _out_ BOOLEAN *is_equal );

/*********************************************************************/
/* Function: ENGAPIDvbEimRegisterResponseListener                    */
/*                                                                   */
/* Description          : Register event property response handler to */
/*                        receive event notifications and application  */
/*                        will be notified if this is registered     */
/* Returns              : NONE                                       */
/* Parameters           : MetadataEventPropertyClbkHandler  request_handler */
/*********************************************************************/
void ENGAPIDvbEimRegisterMetaDataResponseListener(
    _in_ MetadataEventPropertyClbkHandler request_handler);

/*********************************************************************/
/* Function: ENGAPIDvbEimCancelMetaDataRequest                       */
/*                                                                   */
/* Description          : Function to cancel the si metadata request */
/*                                                                    */
/*                                                                  */
/* Returns                  : STATUS OK : on successful cancellation */
/*                              ERROR :otherwise                     */
/* Parameters           : ULONG     request_handle                   */
/*********************************************************************/
STATUS
    ENGAPIDvbEimCancelMetaDataRequest( _in_ ULONG request_handle);

/*********************************************************************/
/* Function: ENAPIDvbEimSendMetaDataRequest                         */
/*                                                                   */
/* Description          : Function to make Si metadata request      */
/*                                                                   */
/*                                                                   */
/* Returns              : STATUS OK : on successful request          */
/*                      :MD_RET_STATUS_MEMORY_UNAVAILABLE if memory not available*/
/*                                                                  */
/* Parameters           :                                           */
/*                      _in_ EVENT_METADATA_REQUEST_INFO *metadata_event_request  */
/*                      _out_ ULONG *req_handle     unique handle given by core */
/*********************************************************************/
STATUS
    ENAPIDvbEimSendMetaDataRequest(_in_ EVENT_METADATA_REQUEST_INFO *metadata_event_request,
                                    _out_ ULONG *req_handle);

/*********************************************************************/
/* Function: ENGAPIDvbEimGetEventProperties                          */
/*                                                                   */
/* Description         : Function to get event properties of an Event*/
/*                                                                   */
/*                                                                   */
/* Returns              : STATUS OK if successful to get properties  */
/*                                                                   */
/* Parameters           :_in_ LOCATOR *loc                           */
/*                      :_in_out_ EVENT_PROPERTY *event_property     */
/*                      :_in_out_ UBYTE *num_properties              */
/*********************************************************************/
STATUS ENGAPIDvbEimGetEventProperties(_in_ LOCATOR *loc,
        _in_out_ EVENT_PROPERTY *event_property, _in_out_ UBYTE *num_properties);

/*********************************************************************/
/* Function: ENGAPIDvbEimGetEventProperties                          */
/*                                                                   */
/* Description         : Function to get event RecordReplayInfo*/
/*                                                                   */
/*                                                                   */
/* Returns              : STATUS OK if successful to get properties  */
/*                                                                   */
/* Parameters           :_in_ LOCATOR *evt_locator                           */
/*                      :_out_ UBYTE *epg_info     */
/*********************************************************************/
STATUS ENGAPIDvbEimGetRecordReplayInfo(_in_ LOCATOR *evt_locator,
    _out_ UBYTE *epg_info);

/***********************************************************************/
/* Function        : ENGAPIDvbEimGetCurrentEventLocator                               */
/*                                                                     */
/* Description  : Function to retrieve the first event of the specified*/
/*                Service.                                             */
/*                                                                       */
/* Returns        : STATUS - OK, If sucessfully able to return, ERROR       */
/*                    otherwise.                                           */
/* Parameters    : _in_ LOCATOR *srv_loc                                    */
/*                  _out_ LOCATOR *event_loc                               */
/***********************************************************************/
STATUS
    ENGAPIDvbEimGetCurrentEventLocator(_in_ LOCATOR *srv_loc, _out_ LOCATOR *event_loc);

/***********************************************************************/
/* Function        : DVBEIM_GetSIParentalRating                           */
/*                                                                     */
/* Description  : To check whether the event is viewing problem.       */
/*                                                                     */
/* Returns        : NONE                                                    */
/* Parameters    : NONE                                                    */
/***********************************************************************/
STATUS
    DVBEIM_GetSIParentalRating(_in_ LOCATOR *loc, _out_ UBYTE *si_parental_rating);

/***********************************************************************/
/* Function        : DVBEIM_GetCurrentEventLocator                               */
/*                                                                     */
/* Description  : Function to retrieve the first event of the specified*/
/*                Service.                                             */
/*                                                                       */
/* Returns        : STATUS - OK, If sucessfully able to return, ERROR       */
/*                    otherwise.                                           */
/* Parameters    : _in_ LOCATOR *srv_loc                                    */
/*                  _out_ LOCATOR *event_loc                               */
/***********************************************************************/
STATUS
    DVBEIM_GetCurrentEventLocator(_in_ LOCATOR *srv_loc, _out_ LOCATOR *event_loc);

/***********************************************************************/
/* Function     : DVBEIM_IsValidGRIDQueryRequest                                                  */
/*                                                                                                                         */
/* Description  : Function to validate the input request_tag. If present in the list,         */
/*                     EPG can be notified of the event availibility. Presently called by         */
/*                     DVBSIM_Handler(), whenever EV_OOB_GRID_RESP event is recieved.*/
/*                                                                                                                         */
/* Returns      : TRUE, If passed request_tag is present in the list.                              */
/*                  otherwise FALSE.                                                                              */
/* Parameters   : _in_ ULONG request_tag                                                   */
/***********************************************************************/
BOOLEAN
    DVBEIM_IsValidGRIDQueryRequest(ULONG request_tag);

/***********************************************************************/
/* Function     : DVBEIM_GetSeriesInfo                                 */
/*                                                                     */
/* Description  : Function to validate the input event is part of      */
/*                  series or not. If the event is part of series it   */
/*                  return the series ID                               */
/* Returns      : STATUS - OK, If sucessfully able to return           */
/*                      otherwise ERROR.                               */
/* Parameters   : _in_ LOCATOR *evt_loc - the event for which          */
/*                 validation needs to be done                         */
/*                 _out_ BOOLEAN *is_series - TRUE if event is         */
/*                                            series else FALSE        */
/*                _out_ USHORT *series_id - The series ID of the event */
/***********************************************************************/

STATUS DVBEIM_GetSeriesInfo(_in_ LOCATOR *evt_loc,_out_ BOOLEAN *is_series,
                                       _out_ USHORT *series_id);

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
/***********************************************************************/
/* Function     : DVBEIM_IsPFToScheduleMergeRequired                   */
/*                                                                     */
/* Description  : This function checks whether PF events needs to be   */
/*                merged in schedule for current service. It checks is */
/*                current list is part of grid query request,if then   */
/*                check EIT-PF availble for the service.               */
/*                                                                     */
/* Returns      : BOOLEAN - TRUE, If merge required otherwise FALSE.   */
/*                                                                     */
/* Parameters   : _in_ ULONG grid query response tag returned from core*/
/*                                                                     */
/***********************************************************************/
BOOLEAN DVBEIM_IsPFToScheduleMergeRequired(ULONG grid_resp);
#endif
/*****************************************************************************
* Function Name : DVBEIM_Handler
* Description   : Handler EPGE Self-posted notifications for
*                  Event propety request.
* Parameters    : ULONG event - Notification event to be handled
*                 void *payload - pointer for self-posted payload structure
* Returns       : STATUS
*****************************************************************************/
STATUS DVBEIM_Handler(_in_ ULONG event, _in_ void* payload);

/*********************************************************************/
/* Function: DVBEIM_GetSchGridEventInfo                                 */
/*                                                                     */
/* Description: Method gets schedule grid event info                 */
/*                                                                     */
/* Returns:                                                          */
/*     STATUS     OK        :                                             */
/*                        :                                             */
/* Parameters: _in_ LOCATOR *evt_loc                                 */
/*             _out_ GENRE_SCH_GRID_EVENT *evt_grid_item             */
/*********************************************************************/
STATUS DVBEIM_GetSchGridEventInfo(_in_ LOCATOR *evt_loc,
    _out_ GENRE_SCH_GRID_EVENT *evt_grid_item);

/* External Data. Common buffer is used for extended event info, used in xtveim.c */
extern UBYTE g_dvbeim_ext_evt_desc[];
#endif /* _DVBEIM_H_ */


