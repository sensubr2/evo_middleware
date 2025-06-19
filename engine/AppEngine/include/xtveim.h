/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  XTV AppEngine XTV Program Event Module              *
*  File Name           :  XtvEim.h                                            *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with XTV Program Event module     *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.10.1.5  $$Author:   sujaln  $$Date:   Jun 25 2007 16:34:04  $ *
*                                                                             *
******************************************************************************/

#ifndef _XTVEIM_H
#define _XTVEIM_H

/* lpsapi_signup.h has dependency on xpush_types.h.
   To solve this, xsignup.h is included */
#include "xsignup.h"

/* LPS includes added here instead of adding in each place xtveim.h is included */
#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "lpsapi_signup.h"
#include "lpsapi_list.h"

#define     _in_
#define     _out_
#define     _in_out_

/* PDL Changes */

/*Below Constants need to store the purchase History in NVRAM*/
#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
#define FIRST_NVRAM_PPV_SLOT    (EPGE_NV_NUM_ALLOWED_BOOKINGS - EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS)
#else
#define FIRST_NVRAM_PPV_SLOT            (0) /* first nvram slot number*/
#endif

#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
/*Below Constants are dummy valid values for Catalog ID & Program ID
These are used while retrieving the PPV History from NVRAM in case of Zappper Boxes*/
#define VALID_PROGRAM_ID 0x01
#define VALID_CATALOG_ID 0x01
#endif

/* PDL Changes - END */

/* Lenght of history query string */
#define HISTORY_QUERY_URI_LEN     (250)

#define MAX_NUMBER_OF_SERIES_GROUP     (100)

#define UNICODE_NULL_STRING_WITH_PREFIX_LENGTH      (3)

typedef enum
    _XTV_EVENT_COPY_INFO
    {
        XTV_EVENT_COPY_INFO_PROPERTY              = 0,
        XTV_EVENT_COPY_INFO_COPIED                = 1
    } XTV_EVENT_COPY_INFO;

typedef struct _EVENT_LIST
{
    XCATHANDLE          xtv_evt_list_cat_handle     ;
    XTV_EVENT_FILTER    xtv_evt_list_filter         ;
    XTV_EVENT_LIST      xtv_evt_list                ;
    XBOOL               valid_xtv_evt_list          ;
} EVENT_LIST;

typedef struct _HEP_HISTORY_INFO
{
    HISTORY_INFO history_info;
    UBYTE *purchase_id;
    ULONG iteam_status;

    /* device info */
    UBYTE *device_id;
    ULONG id_type;
    ULONG device_type;

    ULONG offer_id;
    UBYTE *purchase_date;

    /*billing record*/
    UBYTE *provider_id;
    UBYTE *asset_id;
    ULONG provider_code;
    UBYTE parental_rating;

    /* meta data */
    UBYTE *authorization_type;
    UBYTE *md_start_date;
    UBYTE *md_end_date;
    ULONG sms_id;

    /* payment info */
    ULONG payment_type;
 }HEP_HISTORY_INFO;

typedef struct _PURCHASE_HISTORY_PAGE_INFO
{
    ULONG house_hold_id;    /* smard card id */
    ULONG num_records;      /* num of records present in XML */
    ULONG total_records;    /* num of records avilable in server */
    UBYTE is_first_page;    /* is first page */
    UBYTE is_last_page;     /* is last page */
}PURCHASE_HISTORY_PAGE_INFO;

typedef struct _HISTORY_INFO_LIST
{
    HISTORY_INFO_FILTER    history_info_list_filter ;
    PPV_HISTORY_INFO_LIST  ppv_history_info_list    ;
    XBOOL                  valid_history_info_list  ;
} HISTORY_INFO_LIST ;

typedef struct _HEP_HISTORY_INFO_FILTER
{
    HISTORY_INFO_FILTER history_info_filter;
    UBYTE uri[HISTORY_QUERY_URI_LEN];   /* History query string */
    ULONG history_type;                 /* History type domain or device */
}HEP_HISTORY_INFO_FILTER;

/* Purchase History callback */
typedef void (*PurchaseHistoryEventHandler)(ULONG handle, ULONG status,
            ULONG reason_code, ULONG num_records, ULONG total_record_count, UBYTE is_first_page,
            UBYTE is_last_page);

/*END PPV History Structures*/

/* Below structure is added to store content Identifier for purchased Group Assets */
typedef struct
    _GROUP_CONTENT
    {
        LOCATOR loc;
        UBYTE title[EPGE_NV_MAX_EVENT_NAME_SIZE + PREFIX_AND_TER_LEN];
        UBYTE offer_title[EPGE_NV_MAX_EVENT_NAME_SIZE + PREFIX_AND_TER_LEN];
    }GROUP_CONTENT;

typedef struct _STORAGE_METADATA_CONFIGURATION
{
    ULONG media_type;
    ULONG size;
    ULONG *properties;
}STORAGE_METADATA_CONFIGURATION;

#ifdef FEATURE_SYNC_AND_GO
typedef struct
    _TRANSCODE_EVENT_LIST
{
    XPROGRAM_ID  source_prog_id;
    LOCATOR      transcode_locator_list[XCATALOG_MAX_TRANS_PROFILE_IDS];
    XUSHORT      transcode_locator_list_size;
} TRANSCODE_EVENT_LIST;
#endif /* FEATURE_SYNC_AND_GO */

typedef struct _DP_XTV_EVENT_IMPL
{
    UBYTE       evtName[EPGE_NV_MAX_EVENT_NAME_SIZE + PREFIX_AND_TER_LEN];
    UBYTE       evtChannelName[MAX_DVB_TITLE + PREFIX_AND_TER_LEN];
    UBYTE       evtDescription[SYNOPSIS_MAX_SIZE + PREFIX_AND_TER_LEN];
    UBYTE       evtExtendedInfo[EPGE_MAX_DVB_EXTENDED_EVENT_INFO_LEN + PREFIX_AND_TER_LEN];
    DVB_STRING  evtNameDvbStr;
    DVB_STRING  evtDescriptionDvbStr;
    DVB_STRING  evtExtendedInfoDvbStr;
    LOCATOR     serviceLocator;
    ULONG       genre;
    ULONG       evtBookingPriority;
    ULONG       finalExpirationDate;
    ULONG       expirationDate     ;
    ULONG       evtRating;
    ULONG       evtContent;
    ULONG       evtStratTime;
    ULONG       evtBookingTime;
    ULONG       evtDuration;
    ULONG       evtBookingType     ;
    ULONG       isSeriesEvent      ;
    ULONG       eventResolutionType;
    ULONG       recordStartTime;
    ULONG       diskStoreType;
    ULONG       diskEstimatedSize;
    ULONG       isCACompatible;
    ULONG       isViewed;
    ULONG       evtSvcChannelNumber;
    ULONG       dvbServiceType;  /* TV/Radio type */
    ULONG       evtServiceType;
    ULONG       evtSeriesLinked; /* 'evtSeriesLinked' indicates the event is part active series or not */
    ULONG       isCatchupAvailable;
    ULONG       evtBookingAcceptedFlag;
    ULONG       evtCopyToDevice;
    ULONG       evtCopyStatus;
    ULONG       diskPartitionType;
    ULONG       evtStorageLocation;
    ULONG       contentAvailabilityFlag;
    ULONG       evtClientBits;
    ULONG       evtLastPlayedPosition;
    ULONG       evtFullyViewedFlag;
    ULONG       evtRecordReasonCode;
    ULONG       diskActualSize;
    ULONG       tempBookedFlag;
    ULONG       offerType;
    ULONG       is_remind;
    ULONG       is_record;
    ULONG       is_manual;
    ULONG       is_download;
    ULONG       is_auto_tune;
} DP_XTV_EVENT_IMPL;

typedef struct
    _SERIES_GROUP_INFO_LIST
    {
        UBYTE *group_name_list[MAX_NUMBER_OF_SERIES_GROUP];
        USHORT group_name_list_size;
    } SERIES_GROUP_INFO_LIST;

/****************************************************************************************/
/* Function: ENGAPIXtvEimGetXTVEventInfo                                                */
/*                                                                                      */
/* Description: Function to fetch cache information                                     */
/*                                                                                      */
/* Returns: STATUS                                                                      */
/*                                                                                      */
/* Parameters: xtv_event_obj, loc                                                       */
/*                                                                                      */
/*****************************************************************************************/
STATUS ENGAPIXtvEimGetXTVEventInfo(_in_ LOCATOR* loc, _out_ DP_XTV_EVENT_IMPL* xtv_event_obj);

/****************************************************************************************/
/* Function: XTVEIM_RegisterForXDebug                                                       */
/*                                                                                      */
/* Description: Init function to register XTVEIM component with XDebug                              */
/*                                                                                      */
/* Returns: None                                                                            */
/*                                                                                      */
/*Parameters:                                                                           */
/*                                                                                      */
/*****************************************************************************************/
void
    XTVEIM_RegisterForXDebug(void);


/*********************External Functions exposed*****************************/


/*********************************************************************/
/* Function: ENGAPIXtvEimGetEventList                                */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimGetEventList(_in_ XTV_EVENT_FILTER *xtv_evt_filter,
        _out_ XTV_EVENT_LIST *xtv_evt_list);

/*************************************************************************/
/* Function: ENGAPIXtvEimGetSeriesGroupListCache                         */
/*                                                                       */
/* Description: Create unique group list and give back the num_of_groups */
/*                                                                       */
/* Returns:                                                              */
/*   XSTATUS            :                                                */
/*                      :                                                */
/* Parameters:                                                           */
/*************************************************************************/
XSTATUS
    ENGAPIXtvEimGetSeriesGroupListCache(_in_ XTV_COLLECTION_EVENT_FILTER *xtv_collection_event_filter,
                                        _out_ XULONG *num_of_groups);

/*********************************************************************/
/* Function: ENGAPIXtvEimGetSeriesGroupNameFromGroupListCache        */
/*                                                                   */
/* Description: Get the group name for the passed index              */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimGetSeriesGroupNameFromGroupListCache(_in_ USHORT group_id_index, _out_ XUCHAR *group_name);

/*********************************************************************/
/* Function: ENGAPIXtvEimDestroySeriesGrouplistCache                 */
/*                                                                   */
/* Description: Free the memory used for Group list Cache            */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
void
    ENGAPIXtvEimDestroySeriesGrouplistCache();

/*********************************************************************/
/* Function: ENGAPIXtvEimGetEventListEx                              */
/*                                                                   */
/* Description: Generate event list to assigned memory instead of    */
/*              cached one                                           */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimGetEventListEx(_in_ XTV_EVENT_FILTER *xtv_evt_filter,
        _out_ XTV_EVENT_LIST *xtv_evt_list);

/*********************************************************************/
/* Function: ENGAPIXtvEimDestoryEventList                            */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimDestoryEventList(_in_ XTV_EVENT_FILTER *xtv_evt_filter);

/*********************************************************************/
/* Function: ENGAPIXtvEimTotalBookedXTVEventInfo                     */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimTotalBookedXTVEventInfo(XULONG *total_booked_event);

/*********************************************************************/
/* Function: ENGAPIXtvEimBookEvent                                   */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimBookEvent(_in_ XTV_BOOKABLE_EVENT *xtv_bookable_event,
        _in_ XTV_EVENT_BOOKING_OPTION *xtv_booking_option,
        _out_ LOCATOR *xtv_booked_event_loc,
        _out_ XTV_BOOKING_STATUS *booking_state,
        _out_ XTV_BOOKING_TYPE *original_booking_type);

/* PDL Changes */
/*********************************************************************/
/* Function: ENGAPIXtvEimBookIPEvent                                   */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    ENGAPIXTVEimBookIPEvent(_in_ IP_EVENT *bookable_event,
                            _in_ XTV_EVENT_BOOKING_OPTION *booking_option,
                            _out_ LOCATOR *booked_xtv_event_loc,
                            _out_ XTV_BOOKING_STATUS* booking_state);
/* PDL Changes - END */

/*********************************************************************/
/* Function: ENGAPIXtvEimCommitBookedEvent                           */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimCommitBookedEvent(
            _in_ XTV_BOOKING_TYPE xtv_booking_type,
            _in_ XTV_BOOKING_STATUS xtv_booking_strategy,
            _in_ LOCATOR *booked_xtv_event_loc,
            _in_ XTV_EVENT_BOOKING_COMMIT_OPTION booking_commit_option,
            _in_ XTV_BOOKING_TYPE original_booking_type);


/*********************************************************************/
/* Function: ENGAPIXtvEimCancelXTVEvent                              */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimCancelXTVEvent(_in_ LOCATOR *xtv_event_loc,
        _in_ XTV_EVENT_CANCEL_OPTION xtv_event_cancel_option);

/*********************************************************************/
/* Function: ENGAPIXtvEimGetXTVEventName                             */
/*                                                                   */
/*                                                                   */
/* Description:Gets the Event name from broadcast event name. For    */
/* recurrence events the event name is sent in this following format */
/* <Language prefix>0x8C<series name><b>0x8D<chapter number>0x8E     */
/*                                         <episode name>            */
/*                                                                   */
/* event name will be extracted from broadcast event name if input   */
/* parameter is_parsing_required is true, otherwise broadcast event  */
/* name will be returned.                                            */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters           :       _in_ LOCATOR *xtv_evt_loc,           */
/*                              _in_ XBOOL  is_parsing_required,     */
/*                              _out_ UBYTE *evt_name,               */
/*                              _in_out_ USHORT *size                */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimGetXTVEventName(_in_ LOCATOR *xtv_evt_loc,
                                _in_ XBOOL  is_parsing_required,
                                _out_ UBYTE *evt_name,
                                _in_out_ USHORT *size);

/*********************************************************************/
/* Function: ENGAPIXtvEimGetParsedXTVEventName                       */
/*                                                                   */
/* Description: Function to extract the parsed event name from the   */
/*              broadcast event name.Parsing will be done based on   */
/*              the delimiter present in the broadcast eventname     */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :   XSTATUS_ERROR if input strings are NULL  */
/*                          otherwise will return XSTATUS_OK         */
/*                      :                                            */
/* Parameters           :       _in_ UBYTE  *evt_name                */
/*                      :       _out_ UBYTE *parsed_event_name       */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimGetParsedXTVEventName(_in_ UBYTE *evt_name,
                                                     _out_ UBYTE *parsed_event_name);

/*********************************************************************/
/* Function: ENGAPIXtvEimGetXTVEventChapterNumber                    */
/*                                                                   */
/* Description:Gets the Episode name from event name. For recurrence */
/* events the event name is sent in this format <Language prefix>0x8C */
/* <series name><b>0x8D<chapter number>0x8E<episode name>             */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS ENGAPIXtvEimGetXTVEventChapterNumber(_in_ LOCATOR *xtv_evt_loc,
                                             _out_ UBYTE *chapter_number,
                                             _in_out_ USHORT *size);

/*********************************************************************/
/* Function: ENGAPIXtvEimGetXTVEventDescription                      */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimGetXTVEventDescription(_in_ LOCATOR *xtv_evt_loc,
        _out_ UBYTE *evt_desc, _in_out_ USHORT *size);

/*********************************************************************/
/* Function: ENGAPIXtvEimGetXTVEventSchedulerEventInfo               */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimGetXTVEventSchedulerEventInfo(_in_ LOCATOR *event_locator,
        _out_ SCHEDULE_EVENT *evt_info);

/*********************************************************************/
/* Function: ENGAPIXtvEimGetXTVEventSchedulerEventLocator            */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimGetXTVEventSchedulerEventLocator(_in_ LOCATOR *event_locator,
    _out_ LOCATOR *scheduler_locator);

/*********************************************************************/
/* Function: ENGAPIXtvEimGetXTVEventServiceInfo                      */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimGetXTVEventServiceInfo(_in_ LOCATOR *event_locator,
        _out_ DVB_SERVICE_INFO *service_info);



/*********************************************************************/
/* Function: ENGAPIXtvEimGetXTVEventServiceName                      */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimGetXTVEventServiceName(_in_ LOCATOR *event_locator,
        _out_ UBYTE *evt_service_name, _in_out_ USHORT *size);

/*********************************************************************/
/* Function: ENGAPIXtvEimGetXTVEventRecordTimeInfo                   */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimGetXTVEventRecordTimeInfo(_in_ LOCATOR *event_locator,
        _out_ XTV_EVENT_RECORD_TIME_INFO *record_time_info);

/*********************************************************************/
/* Function: ENGAPIXtvEimGetXTVEventBookingInfo                      */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimGetXTVEventBookingInfo(_in_ LOCATOR *event_locator,
        _out_ XTV_EVENT_BOOKING_OPTION *booking_option_info);


/*********************************************************************/
/* Function: ENGAPIXtvEimGetXTVEventDiskInfo                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimGetXTVEventDiskInfo(_in_ LOCATOR *event_locator,
        _out_ XTV_EVENT_DISK_INFO *disk_size_info);

/*********************************************************************/
/* Function: ENGAPIXtvEimSetXTVEventDiskInfo                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimSetXTVEventDiskInfo(_in_ LOCATOR *event_locator,
         _in_ XTV_EVENT_DISK_INFO *disk_info,
         _in_ XTV_DISK_RECORD_INFO disk_record_info_code);

/*********************************************************************/
/* Function: ENGAPIXtvEimUpdatePrimeTimeBookingType                  */
/*                                                                   */
/* Description:  This API will set the append the booking type to    */
/*               explict to enable listing in regular booking.       */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            : If event locator is not of type primetime, */
/*                         returns error.                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimUpdatePrimeTimeBookingType(_in_ LOCATOR *event_locator);

/*********************************************************************/
/* Function: ENGAPIXtvEimSetXTVEventCopyInfo                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimSetXTVEventCopyInfo(_in_ LOCATOR *event_locator,
         _in_ XBOOL copy_property);

/*********************************************************************/
/* Function: ENGAPIXtvEimGetPlaybackStatus                           */
/*                                                                   */
/* Description:  Retrieves the value of prop E_XCATALOG_PROP_PLAYING */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :   XSTATUS_OK - On success                  */
/*                      :                                            */
/* Parameters: event_locator - Locator Information                   */
/*             playback_status - To get the playback status          */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimGetPlaybackStatus (_in_ LOCATOR *event_locator,
       _out_ BOOLEAN  *playback_status);

/*********************************************************************/
/* Function: ENGAPIXtvEimSetXTVLastPlaybackPosition                  */
/*                                                                   */
/* Description:  Sets the Last Playback Position                     */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :   XSTATUS_OK - On success                  */
/*                      :                                            */
/* Parameters: event_locator - Locator Information                   */
/*             last_playback_position - Last playback position       */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimSetXTVLastPlaybackPosition (_in_ LOCATOR *event_locator,
        _in_ XULONG last_playback_position);

/*********************************************************************/
/* Function: ENGAPIXtvEimGetXTVEventStatusInfo                       */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimGetXTVEventStatusInfo(_in_ LOCATOR *xtv_evt_loc,
        _out_ XTV_EVENT_STATUS_INFO *event_status_info);

/*********************************************************************/
/* Function: ENGAPIXtvEimGetXTVBookableEvent                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimGetXTVBookableEvent(_in_out_ XTV_BOOKABLE_EVENT *xtv_bookable_event,
        _in_ XTV_EVENT_BOOKING_OPTION *booking_option);


/****************Functions Internal To AppEngine ******************************/

/*********************************************************************/
/* Function: XTVEIM_InitGlobals                                      */
/*                                                                   */
/* Description: Function To Initialize Unitialized global variables  */
/*                                                                   */
/* Returns:                                                          */
/*                                                                   */
/*Parameters:                                                        */
/*                                                                   */
/*********************************************************************/
void XTVEIM_InitGlobals(void);

/*********************************************************************/
/* Function: XTVEIM_Init                                      */
/*                                                                   */
/* Description: Function for Module Initalisation  */
/*                                                                   */
/* Returns:                                                          */
/*                                                                   */
/*Parameters:                                                        */
/*                                                                   */
/*********************************************************************/
void XTVEIM_Init(void);

/*********************************************************************/
/* Function: XTVEIM_GetMultiEventDeletionCount                       */
/*                                                                   */
/* Description: Function gets count of xtv events deleted in last event execution context  */
/*                                                                   */
/* Returns:                                                          */
/*                                                                   */
/*Parameters:                                                        */
/*                                                                   */
/*********************************************************************/
ULONG XTVEIM_GetMultiEventDeletionCount(void);

#ifndef ENABLE_UNIFIED_PLANNER_SUPPORT
/*********************************************************************/
/* Function: XTVEIM_SecondHandler                                    */
/*                                                                   */
/* Description: To check reminders to notify                         */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS XTVEIM_SecondHandler( void );
#endif


/*********************************************************************/
/* Function: XTVEIM_BookReviewBufferEvent                            */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    ENGAPIXTVEIMBookReviewBufferEvent(_in_ LOCATOR *rb_event_loc,
        _out_ LOCATOR *xtv_booked_event_loc,_out_ XTV_BOOKING_STATUS *booking_state);

/**********************************************************************/
/* Function: ENGAPIXtvEimGetManualRecordFrequency                     */
/*                                                                    */
/* Description: API to get the Manual Record Frequency                */
/*for event which is booked as manual record                          */
/*                                                                    */
/* Returns:                                                           */
/*   XSTATUS            :   XSTATUS_OK if successful else             */
/*                          return XSTATUS_ERROR                      */
/*                      :                                             */
/* Parameters:      _in_ LOCATOR *xtv_evt_locator,                    */
/*                  _out_ XULONG *frequency                           */
/**********************************************************************/
XSTATUS
    ENGAPIXtvEimGetManualRecordFrequency(_in_ LOCATOR *xtv_evt_locator,
                                            _out_ XULONG *frequency);

/*********************************************************************/
/* Function: XTVEIM_GetXTVEventReviewBufferBookingInfo               */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    XTVEIM_GetXTVEventReviewBufferBookingInfo(_in_ LOCATOR *event_locator,
        _out_ XULONG *rb_bevent_booking_info);

/*********************************************************************/
/* Function: XTVEIM_SetHistoryInfo                                   */
/*                                                                   */
/* Description:   Special function for CA 4 ITV to directly set the  */
/*                  History item                                     */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    XTVEIM_SetHistoryInfo(USHORT slot_number,
                          UBYTE *title,
                          UBYTE *price);


/**************************************************************************/
/* Function         :   XTVEIM_RecoverNvramBookedProgram                   */
/*                                                                        */
/* Description      : Recovers all the element of booked program          */
/*                                                                        */
/* Return           : If success returns OK ,                             */
/*                    otherwise returns Proper Error status               */
/* Parameter        :      void                                           */
/*                                                                        */
/**************************************************************************/
XSTATUS
    XTVEIM_RecoverNvramBookedProgram(void);
/**************************************************************************/
/* Function         :   XTVEIM_RecoverNvramBookedProgramHistory           */
/*                                                                        */
/* Description      : Recovers all the element of booked programHistory   */
/*                                                                        */
/* Return           : If success returns OK ,                             */
/*                    otherwise returns Proper Error status               */
/* Parameter        :      void                                           */
/*                                                                        */
/**************************************************************************/
XSTATUS
    XTVEIM_RecoverNvramBookedProgramHistory(void);

/**************************************************************************/
/* Function         :   XTVEIM_GetCurrentXTVEventInfo                     */
/*                                                                        */
/* Description      : Get the Current XTV event information               */
/*                                                                        */
/* Return               : If success returns OK ,                         */
/*                            otherwise returns Error status              */
/* Parameter        :      _in_ XTV_EVENT_FILTER *xtv_filter              */
/*                         _out_ BOOLEAN *event_scheduled                 */
/*                         _out_ ULONG *event_time_to_start               */
/*                         _out_ ULONG *event_duration                    */
/*                                                                        */
/**************************************************************************/
STATUS XTVEIM_GetCurrentXTVEventInfo(_in_ XTV_EVENT_FILTER *xtv_filter,
                         _out_ BOOLEAN *event_scheduled, _out_ ULONG *duration_to_start,
                         _out_ ULONG *event_duration);

/**************************************************************************/
/* Function         :   XTVEIM_GetNextXTVEventInfo                        */
/*                                                                        */
/* Description      : Get the Next XTV event information                  */
/*                                                                        */
/* Return               : If success returns OK ,                         */
/*                            otherwise returns Error status              */
/* Parameter        :      _in_ XTV_EVENT_FILTER *xtv_filter              */
/*                         _out_ BOOLEAN *event_scheduled                 */
/*                         _out_ ULONG *event_time_to_start               */
/*                                                                        */
/**************************************************************************/
STATUS XTVEIM_GetNextXTVEventInfo(_in_ XTV_EVENT_FILTER *xtv_filter,
    _out_ BOOLEAN *event_scheduled, _out_ ULONG *duration_to_start);

/************************************************************************************/
/* Function         :  XTVEIM_ResetAllBookedProgram                                 */
/*                                                                      */
/* Description      :   Sets all the element of booked program with default values  */
/*                                                                      */
/* Returns          :  void                                                         */
/*                                                                                  */
/* Parameters       :  void                                                         */
/*                                                                                  */
/*                                                                                  */
/************************************************************************************/

void
    XTVEIM_ResetAllBookedProgram(void);

/********************************************************************************************/
/* Function         :  XTVEIM_ResetAllBookedProgramHistory                                  */
/*                                                                                          */
/* Description      :  Sets all the element of booked program History with default values   */
/*                                                                                          */
/* Returns          :  void                                                                 */
/*                                                                                          */
/* Parameters       :  void                                                                 */
/*                                                                                          */
/*                                                                                          */
/********************************************************************************************/

void
    XTVEIM_ResetAllBookedProgramHistory(void);


/*********************************************************************/
/* Function: XTVEIM_ResetEventLocatorInfo                            */
/*                                                                   */
/* Description          : resets the static variables which holds the*/
/*      event related information                                    */
/*                                                                   */
/* Returns              : NONE                                       */
/* Parameters           : NONE                                       */
/*********************************************************************/
void XTVEIM_ResetEventLocatorInfo(void);

/*********************************************************************/
/* Function: ENGAPIXtvEimGetXTVEventPpvInfo                          */
/*                                                                   */
/* Description: Get the PPV info for the event                       */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters: PURCHASE_INFO *ppv_info _IN_OUT_                      */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimGetXTVEventPpvInfo(_in_out_ PURCHASE_INFO *ppv_info);

/*********************************************************************/
/* Function: ENGAPIXtvEimSetXTVEventPpvInfo                          */
/*                                                                   */
/* Description: Set the PPV info for the event                       */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters: PURCHASE_INFO *ppv_info _IN_OUT_                      */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimSetXTVEventPpvInfo(_in_ PURCHASE_INFO *ppv_info);

/*********************************************************************/
/* Function: ENGAPIXtvEimGetXTVEventBookingType                      */
/*                                                                   */
/* Description: Get the event booking type                           */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :   XSTATUS_OK - On Success                  */
/*                      :                                            */
/* Parameters: event_locator - xtv event locator                     */
/*             booking_type - Type of Booking                        */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimGetXTVEventBookingType(_in_ LOCATOR *event_locator,
        _out_ XTV_BOOKING_TYPE *booking_type);

/*********************************************************************/
/* Function: ENGAPIXtvEimSetXTVEventBookingType                      */
/*                                                                   */
/* Description: Set the event booking type                           */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimSetXTVEventBookingType(_in_ LOCATOR *event_locator,
        _in_ XTV_BOOKING_TYPE booking_type);

/*********************************************************************/
/* Function: ENGAPIXtvEimIsSeriesEvent                               */
/*                                                                   */
/* Description: Get the series id of this event                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimIsSeriesEvent(_in_ LOCATOR *event_locator, _out_ BOOLEAN *is_series_event);

/*********************************************************************/
/* Function: ENGAPIXTVEIMIsEventBooked                               */
/*                                                                   */
/* Description: Get the booking type of this event if booked                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
/* ULive00795750
 * If the eventStartTime is passed as 0, fetch it from CORE else use the passed value. */
XSTATUS
    ENGAPIXTVEIMIsEventBooked(_in_ LOCATOR *dvb_event_locator, _in_ ULONG eventStartTime,
        _out_ XTV_BOOKING_TYPE *booking_type);

/*********************************************************************/
/* Function: ENGAPIXtvEimBookedEventAccepted                         */
/*                                                                   */
/* Description: Set the accepted state for current booked event      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/

XSTATUS
    ENGAPIXtvEimBookedEventAccepted( _in_ LOCATOR *booked_xtv_event_loc );
/*********************************************************************/
/* Function: ENGAPIXtvEimGetPDLEventInfo                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimGetPDLEventInfo(_in_ LOCATOR *event_locator, _out_ PDL_EVENT_INFO *pdl_event_info);

/*********************************************************************/
/* Function: ENGAPIXtvEimGetXTVEventContentStatus                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimGetXTVEventContentStatus(_in_ LOCATOR*          xtv_event_loc,
                                                    _out_ XCONTENT_STATUS*  content_status);

/*********************************************************************/
/* Function: ENGAPIXtvEimGetPDLEventDownloadStatus                   */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimGetPDLEventDownloadStatus(_in_ LOCATOR *xtv_event_loc,
                _out_ XDOWNLOAD_BOOKING_STATUS *downlaod_status);

/*********************************************************************/
/* Function: ENGAPIXtvEimGetPDLEventBytesTransferred                 */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimGetPDLEventBytesTransferred(_in_ LOCATOR *xtv_event_loc,
                           _out_ ULONG *bytes_transferred);

/*********************************************************************/
/* Function: ENGAPIXtvEimGetPDLEventTransferRate                     */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimGetPDLEventTransferRate(_in_ LOCATOR *xtv_event_loc,
                           _out_ ULONG *transferred_rate);

/*********************************************************************/
/* Function: ENGAPIXtvEimIsDownloadEvent                             */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/

XSTATUS
    ENGAPIXtvEimIsDownloadEvent(_in_  LOCATOR* xtv_event_loc,
                                            _out_ BOOLEAN* is_download);


/* PDL Changes - END */

/*********************************************************************/
/* Function: ENGAPIXtvEimIsBookedEventAccepted                         */
/*                                                                   */
/* Description: Get the accepted state for current booked event      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/

XSTATUS
        ENGAPIXtvEimIsBookedEventAccepted( _in_ LOCATOR *booked_xtv_event_loc, _out_ ULONG *isaccepted  );

/*************************************************************************/
/* Function:     ENGAPIXtvEimIsTunerAvailable                            */
/*                                                                       */
/* Description:  Method checks if there is atleast one tuner available   */
/*               for a period of time deemed sufficient by the           */
/*               application to load DU data.                            */
/* Returns:                                                              */
/*      OK       if tuner status is obtained                             */
/*                                                                       */
/* Parameters:   _in_    seconds                                         */
/*               _in_    guard_time_mask                                 */
/*               _out_   is_tuner_available                              */
/*************************************************************************/
XSTATUS
    ENGAPIXtvEimIsTunerAvailable(_in_ LONG seconds, _in_ GUARD_TIME_MASK guard_time_mask, _out_ BOOLEAN *is_tuner_available);

/*************************************************************************/
/* Function:     ENGAPIXtvEimGetNextAvailableTunerSlot                   */
/*                                                                       */
/* Description:  Method checks if there is atleast one tuner free for    */
/*               the estimated period of time and returns the least      */
/*               among the end times of the events blocking              */
/*               the tuners for recording in this time slot.             */
/* Returns:                                                              */
/*      OK       if tuner status is obtained                             */
/*                                                                       */
/* Parameters:   _in_    seconds                                         */
/*               _in_    guard_time_mask                                 */
/*               _out_   ansi_time                                       */
/*************************************************************************/
XSTATUS
    ENGAPIXtvEimGetNextAvailableTunerSlot(_in_ LONG seconds, _in_ GUARD_TIME_MASK guard_time_mask, _out_ ULONG *ansi_time);

/********************************************************************
*Function: ENGAPIXtvEimQueryFecm
*Description: This method is to get the FECM for the requested event
*Returns : XSTATUS_OK if fecm is retrived successfully.
*Parameters: _in_  xtv_event_locator
*           _out_ fecm byte array
*
********************************************************************/
XSTATUS
    ENGAPIXtvEimQueryFecm(_in_ LOCATOR *xtv_event_locator, _out_ UBYTE* fecm ,_out_ USHORT *length);

/*Purchase History IMPL*/

/*********************************************************************/
/* Function: ENGAPIXTVEIMSetPurchaseHistoryInfo                                */
/*                                                                   */
/* Description:Set PPV History Info IN NVRAM                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS ENGAPIXTVEIMSetPurchaseHistoryInfo(_in_out_ PURCHASE_INFO *purchase_info,
                                                    _in_ UBYTE* event_name ,
                                                    _in_ UBYTE content_type ,
                                                    _in_ LOCATOR *loc,
                                                    _in_ USHORT catalog_id);

/*********************************************************************/
/* Function: ENGAPIXTVEIMGetHistoryInfoList                                */
/*                                                                   */
/* Description:         : Get the PPV History from NVRAM             */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    ENGAPIXTVEIMGetHistoryInfoList(_in_ HISTORY_INFO_FILTER *history_info_filter,
        _out_ PPV_HISTORY_INFO_LIST *ppv_history_info_list);

/*********************************************************************/
/* Function: ENGAPIXTVEIMDestoryHistoryInfoList                            */
/*                                                                   */
/* Description:         : Get the PPV History from NVRAM             */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
    ENGAPIXTVEIMDestoryHistoryInfoList(_in_ HISTORY_INFO_FILTER *history_info_filter);
/*********************************************************************/
/* Function             : ENGAPIXTVEIMIsValidXTVProgramID            */
/*                                                                   */
/* Description:         : Check for the validity of the XTV          */
/*                        programID                                  */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS
     ENGAPIXTVEIMIsValidXTVProgramID(_in_ ULONG xtv_program_id);

/*********************************************************************/
/* Function             : ENGAPIXTVEIMSetExPurchaseData            */
/*                                                                   */
/* Description:         : write the ex ppv data in booked program history info of NVRAM. */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
STATUS
    ENGAPIXTVEIMSetExPurchaseData (_in_ USHORT slot_number,
                                            _in_ USHORT ex_ppv_data_len,
                                            _in_ UBYTE *ex_ppv_data);
/*END PPV HIstory Impl*/

/*********************************************************************/
/* Function             : ENGAPIXtvEimGetXTVEventResolutionType     */
/*                                                                  */
/* Returns:                                                         */
/* XSTATUS            :                                             */
/* Parameters:                                                      */
/*********************************************************************/

XSTATUS
    ENGAPIXtvEimGetXTVEventResolutionType(_in_ LOCATOR*     xtv_event_loc , _out_ ULONG* event_content_type);

#ifdef FEATURE_BOOKMARKS
/*************************************************************************/
/* Function:     ENGAPIXtvEimGetBookmarkList                             */
/*                                                                       */
/* Description:  Method that retrieves the bookmark list                 */
/* Returns:                                                              */
/*      OK       if bookmark retrieved successfully.                     */
/*      XINFO_ERR_SKIP_POINT                                             */
/*                if bookmark retrieval fails.                           */
/* Parameters:   _in_    xtv_event_loc                                   */
/*               _out_    bookmark_list                                  */
/*               _out_   bookmark_list_size                              */
/*************************************************************************/
XSTATUS
    ENGAPIXtvEimGetBookmarkList( _in_ LOCATOR *xtv_event_loc, _out_ ULONG **bookmark_list, _out_ USHORT *bookmark_list_size );

/*************************************************************************/
/* Function:     ENGAPIXtvEimAddBookmark                                 */
/*                                                                       */
/* Description:  Adds bookmark at given offset from the start            */
/*                  position                                             */
/* Returns:                                                              */
/*      OK                                                               */
/*      XINFO_ERR_SKIP_POINT                                             */
/*                if bookmark fixation fails.                            */
/*      XSTATUS_ERROR                        */
/*                if bookmark limit crosses.                             */
/*                                                                       */
/* Parameters:   _in_    xtv_event_loc                                   */
/*               _in_   bookmark_position                               */
/*               _out_   booking_state                                  */
/*************************************************************************/
XSTATUS
    ENGAPIXtvEimAddBookmark(_in_ LOCATOR *xtv_event_loc, _in_ XDURATION bookmark_position, _out_ XTV_BOOKING_STATUS *booking_state);

/*************************************************************************/
/* Function:     ENGAPIXtvEimDeleteBookmark                              */
/*                                                                       */
/* Description:   removes bookmark at given offset from the start        */
/*                  position                                             */
/* Returns:                                                              */
/*      OK                                                               */
/*      XINFO_ERR_SKIP_POINT                                             */
/*               if bookmark removal fails                               */
/* Parameters:   _in_    xtv_event_loc                                   */
/*               _in_   bookmark_position                                */
/*************************************************************************/
XSTATUS
    ENGAPIXtvEimDeleteBookmark(_in_ LOCATOR *xtv_event_loc, _in_ XDURATION bookmark_position);

/*************************************************************************/
/* Function:     ENGAPIXtvEimMoveToPreviousBookmark                      */
/*                                                                       */
/* Description:   moves to the previous bookmark                         */
/* Returns:                                                              */
/*      OK                                                               */
/*      XINFO_ERR_SKIP_POINT                                             */
/*               if bookmark navigation fails                            */
/* Parameters:   _in_    xtv_event_loc                                   */
/*               _out_   bookmark_position                                */
/*************************************************************************/
XSTATUS
    ENGAPIXtvEimMoveToPreviousBookmark(_in_ LOCATOR *xtv_event_loc, _out_ XDURATION *bookmark_position);

/*************************************************************************/
/* Function:     ENGAPIXtvEimMoveToNextBookmark                          */
/*                                                                       */
/* Description:   moves to the next bookmark                                             */
/* Returns:                                                              */
/*      OK                                                               */
/*      XINFO_ERR_SKIP_POINT                                             */
/*               if bookmark navigation fails                            */
/* Parameters:   _in_    xtv_event_loc                                   */
/*               _out_   bookmark_position                                */
/*************************************************************************/
XSTATUS
    ENGAPIXtvEimMoveToNextBookmark(_in_ LOCATOR *xtv_event_loc, _out_ XDURATION *bookmark_position);
#endif /* FEATURE_BOOKMARKS*/

#ifdef FEATURE_EXT_EVENT_INFO
/****************************************************************************/
/* Function:     ENGAPIXtvEimGetXTVExtendedEventDescription                 */
/* Description:   API to get Extended event information from the XTV catalog*/
/* Returns:                                                                 */
/*          OK - If got info from XTV catalog successfully                  */
/* Parameters:  _in_ LOCATOR *event_locator                                 */
/*              _out_ UBYTE **ext_event_desc                                    */
/*              _in_out  XUSHORT length                                     */
/****************************************************************************/
XSTATUS
    ENGAPIXtvEimGetXTVExtendedEventDescription(_in_ LOCATOR *event_locator, _out_ UBYTE **ext_event_desc,
        _in_out_ USHORT *length);
#endif /*FEATURE_EXT_EVENT_INFO*/

/*************************************************************************/
/* Function:     ENGAPIXtvEimIsUserRecordingScheduled                    */
/*                                                                       */
/* Description:   Finds is there any event recording scheduled to        */
/*                  happen from current time till given duration         */
/* Returns:                                                              */
/*      OK                                                               */
/* Parameters:   _in_    duration in seconds                                     */
/*               _out_   is_scheduled                                    */
/*************************************************************************/
XSTATUS
    ENGAPIXtvEimIsUserRecordingScheduled( _in_ ULONG duration,
                                            _out_ BOOLEAN *is_scheduled);

XSTATUS XTVEIM_GetEventListCache(_in_ XTV_EVENT_FILTER *xtv_evt_filter,
    _out_ XTV_EVENT_LIST *xtv_evt_list);

XSTATUS XTVEIM_DestoryEventListCache(void);

BOOLEAN
    XTVEIM_IsPPVEvent(LOCATOR *event_locator);

/****************************************************************************/
/* Function     :   ENGAPIXtvEimUpdateNvramPPVCardSlotData                  */
/* Description  :   API to update the Nvram card ppv slot data on callback  */
/*                  of samrt card update EV_CA_EVENT_ACCOUNT_SLOT_UPDATE    */
/* Returns      :                                                           */
/*              :   OK - If able to update Nvram successfully               */
/* Parameters   :   _in_ PL_CA_EVENT_ACCOUNT_SLOT_UPDATE *payload           */
/****************************************************************************/
XSTATUS
    ENGAPIXtvEimUpdateNvramPPVCardSlotData( _in_ PL_CA_EVENT_ACCOUNT_SLOT_UPDATE *payload);
/**************************************************************************/
/* Function         :   XTVEIM_RecoverNvramCardSlotPPVData                */
/*                                                                        */
/* Description      : Recovers all the element of nvram ppv card slot data*/
/*                                                                        */
/* Return           : If success returns OK ,                             */
/*                    otherwise returns Proper Error status               */
/* Parameter        :      void                                           */
/*                                                                        */
/**************************************************************************/
XSTATUS
    XTVEIM_RecoverNvramCardSlotPPVData(void);


/****************************************************************************/
/* Function:     ENGAPIXtvEimXTVEventFinalizer                              */
/* Description:   API that is invoked during the Garbage Collection         */
/* Returns:                                                                 */
/*          OK -                                                            */
/* Parameters:  _in_ ULONG booked program event handle                      */
/*              _out_    ---                                                */
/*              _in_out  ---                                                */
/****************************************************************************/
void
    ENGAPIXtvEimXTVEventFinalizer(ULONG evt_handle);

/****************************************************************************/
/* Function:      ENGAPIXtvEimXTVEventFinalizer                             */
/* Description:   Finalizer native call implementation for                  */
/*                   XTV event object count                                 */
/* Returns:                                                                 */
/*          OK -                                                            */
/* Parameters:  _in_ ULONG booked program event handle                      */
/*              _out_    ---                                                */
/*              _in_out  ---                                                */
/****************************************************************************/
void ENGAPIXtvEimUpdateXTVEventHandleCount(ULONG booked_prg_handle);

/*************************************************************************/
/* Function:     ENGAPIXtvEimSetEventName                                */
/*                                                                       */
/* Description:  To Modify Name of an Event                              */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS     XSTATUS_OK - On successful                   */
/*                          XSTATUS_ERROR otherwise                      */
/*                                                                       */
/* Parameters:                                                           */
/*               _in_ LOCATOR *xtv_event_loc                             */
/*               _in_ XSTRING event_name                                 */
/*                                                                       */
/*                                                                       */
/*************************************************************************/
XSTATUS
    ENGAPIXtvEimSetEventName(_in_ LOCATOR *xtv_event_loc, _in_ XSTRING event_name);

/*************************************************************************/
/* Function:     ENGAPIXtvEimIsXTVEvtIdEqual                             */
/*                                                                       */
/* Description:  Compares the given xtv event ID for equality            */
/*                                                                       */
/* Why is this Function written ?                                        */
/*        For Girgit on Fusion project, the xtv program ID will not be   */
/*        unique for a given xtv event Fusion middleware gives different */
/*        xtv prog IDs on each request even for the same events.         */
/*                                                                       */
/*        So, for GRE, the comparison of the two xtv locators cannot be  */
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
/*                                                                       */
/* Parameters:                                                           */
/*               _in_   XPROGRAM_ID   xtv_evt_id_1                       */
/*               _in_   XPROGRAM_ID   xtv_evt_id_2                       */
/*               _out_  BOOLEAN*      is_equal                           */
/*                                                                       */
/*                                                                       */
/*************************************************************************/
XSTATUS
    ENGAPIXtvEimIsXTVEvtIdEqual(_in_ XPROGRAM_ID xtv_evt_id_1,
                                    _in_ XPROGRAM_ID xtv_evt_id_2,
                                    _out_ BOOLEAN *is_equal );

/*************************************************************************/
/* Function:     ENGAPIXtvEimGetXTVEventPrivateData         */
/*                                                                                      */
/* Description:  so far, we were using the catalog private buffer only for */
/*          BISS config. now we have a requirement to store the EPG */
/*          info bit along with existing data.                      */
/*                                                                                      */
/*                                                                                      */
/* Returns:                                                                         */
/*              XSTATUS     XSTATUS_OK - On successful          */
/*                          XSTATUS_ERROR otherwise             */
/*                                                                                      */
/* Parameters:                                                                      */
/*               _in_ LOCATOR *xtv_event_loc                                    */
/*               _in_ UBYTE     catalog item id                 */
/*          _out_ UBYTE     *catalog_data                       */
/*          _out_ USHORT    *length                                     */
/*************************************************************************/
XSTATUS
    ENGAPIXtvEimGetXTVEventPrivateData(_in_ LOCATOR *event_locator, _in_ UBYTE item_id,
        _out_ UBYTE *catalog_data,_out_ USHORT *length );

/*********************************************************************/
/* Function: ENGAPIXtvEimGetOPPVEventIdentifier                      */
/*                                                                   */
/* Description: Get the OPPV ID from the Catalog                     */
/*                                                                   */
/* Returns:                                                          */
/*    XSTATUS   XSTATUS_OK - On successful                           */
/*              XSTATUS_ERROR otherwise                              */
/*                                                                   */
/* Parameters:                                                       */
/*              _in_  LOCATOR *event_locator                         */
/*              _in_ USHORT length                                   */
/*              _out_ UBYTE *oppv_id                                 */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimGetOPPVEventIdentifier(_in_ LOCATOR *locator,
                                _in_ USHORT length, _out_ UBYTE *oppv_id);

#ifdef FEATURE_IP_PDL
/*********************************************************************/
/* Function: ENGAPIXtvEimGetIPEventLocator                           */
/*                                                                   */
/* Description: Get the IP event locator info.                       */
/*                                                                   */
/* Returns:                                                          */
/*    XSTATUS   XSTATUS_OK - On successful                           */
/*              XSTATUS_ERROR otherwise                              */
/*                                                                   */
/* Parameters:                                                       */
/*              _in_  LOCATOR *event_locator                         */
/*              _out_ LOCATOR *ip_event_locator                      */
/*********************************************************************/
XSTATUS
    ENGAPIXtvEimGetIPEventLocator(_in_ LOCATOR *event_locator,
                                    _out_ LOCATOR *ip_event_locator);
#endif /*FEATURE_IP_PDL */

#ifdef FEATURE_SYNC_AND_GO
/*************************************************************************/
/* Function:     ENGAPIXtvEimBookTranscodeEvent                          */
/*                                                                       */
/* Description:  Book an event for transcode                              */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful                       */
/*                      XSTATUS_ERROR otherwise                          */
/*                                                                       */
/* Parameters:                                                           */
/*               _in_ LOCATOR *xtv_event_loc                             */
/*               _in_ XULONG transcode_profile_id                        */
/*               _out_ XULONG transcode_prog_id                          */
/*                                                                       */
/*************************************************************************/
XSTATUS ENGAPIXtvEimBookTranscodeEvent(_in_ LOCATOR *xtv_event_src_loc,
    _in_ XULONG transcode_profile_id,_out_ LOCATOR *xtv_transcode_event_loc);

/*************************************************************************/
/* Function:     ENGAPIXtvEimDeleteTranscodeEvent                        */
/*                                                                       */
/* Description:  Cancel transcode event from catalog                     */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful                       */
/*                      XSTATUS_ERROR otherwise                          */
/*                                                                       */
/* Parameters:                                                           */
/*               _in_ LOCATOR *xtv_event_loc                             */
/*               _in_ XTV_TRANSCODE_EVENT_CANCEL_OPTION cancel_option    */
/*                                                                       */
/*                                                                       */
/*************************************************************************/
XSTATUS ENGAPIXtvEimDeleteTranscodeEvent(_in_ LOCATOR *event_locator,
        _in_ XTV_TRANSCODE_EVENT_DELETE_OPTION cancel_option);

/*************************************************************************/
/* Function:     ENGAPIXtvEimGetXTVEventSideloadState                    */
/*                                                                       */
/* Description:  gets the transcode and transfer status from catalog     */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful                       */
/*                      XSTATUS_ERROR otherwise                          */
/*                                                                       */
/* Parameters:                                                           */
/*               _in_ LOCATOR *xtv_event_loc                             */
/*               _in_ USHORT TRANSCODE_STATE or TRANSFER_STATE           */
/*               _out_ USHORT* sideload_state                            */
/*                                                                       */
/*                                                                       */
/*************************************************************************/
XSTATUS
    ENGAPIXtvEimGetXTVEventSideloadState(_in_ LOCATOR *event_locator,
    _in_ UBYTE type, _out_ USHORT *sideload_state);

/*************************************************************************************
 * Function:        ENGAPIGetXTVEventTranscodedLocators
 *
 * Description:     Gets the transcoded programs event locators for the passed source
 *                  program locator
 *
 * Returns:
 *   XSTATUS_OK             on successful retrieval
 *   XSTATUS_ERROR          otherwise.
 *
 * Parameters:      LOCATOR* _IN_ : source program locator
 *                  no_of_locators _OUT_ No of transcoded program entries
 *                  LOCATOR* _OUT_: Array of transcoded program locators
 *************************************************************************************/
XSTATUS ENGAPIGetXTVEventTranscodedLocators(_in_ LOCATOR *source_event_locator,
    _out_ USHORT *no_of_locators, _out_ LOCATOR *transcoded_event_locator);

#endif /* FEATURE_SYNC_AND_GO */

/*************************************************************************/
/* Function:     ENGAPIXTVGetEventServiceType                           */
/*                                                                                          */
/* Description:  To get the event service type from catalog property    */
/* Returns:                                                                             */
/*      OK                                                                      */
/* Parameters:  _in_ LOCATOR      event_locator                                  */
/*                      _out_ XUSHORT *evt_service_type                              */
/*************************************************************************/
XSTATUS
    ENGAPIXTVGetEventServiceType(_in_ LOCATOR *event_locator, _out_ XUSHORT *evt_service_type);

/*************************************************************************/
/* Function:     ENGAPIXTVEIMGetSeasonAndEpisodeNumber                   */
/*                                                                       */
/* Description:  To get the Season and episode number from catalog property     */
/* Returns:                                                              */
/*      XSTATUS_OK             on successful .........                   */
/*      XSTATUS_ERROR          otherwise.                                */
/* Parameters:  _in_ LOCATOR      event_locator                          */
/*                      _out_ ULONG *season_number                       */
/*                      _out_ ULONG *episode_number                      */
/*************************************************************************/
XSTATUS
    ENGAPIXTVEIMGetSeasonAndEpisodeNumber(_in_ LOCATOR *event_locator,
         _out_ ULONG *season_number, _out_ ULONG *episode_number);

/*************************************************************************/
/* Function:     ENGAPIXTVGetEventDVBServiceType                         */
/*                                                                       */
/* Description:  To get the event service type from catalog property     */
/* Returns:                                                              */
/*      OK                                                               */
/* Parameters:  _in_ LOCATOR      event_locator                          */
/*              _out_ SERVICE_TYPE *dvb_service_type                     */
/*************************************************************************/
XSTATUS ENGAPIXTVGetEventDVBServiceType(_in_ LOCATOR *event_locator,
            _out_ SERVICE_TYPE *dvb_service_type);

#ifdef FEATURE_XTV_TWO_STEP_INIT
/************************************************************************/
/* Function:     ENGAPIXtvEimIsCACompatible                             */
/*                                                                      */
/* Description:  Checks if the given program is compatible with the     */
/*                  present smart card or not                           */
/*                                                                      */
/* Returns:                                                             */
/*              XSTATUS     XSTATUS_OK - On successful                  */
/*                          XSTATUS_ERROR otherwise                     */
/*                                                                      */
/* Parameters:                                                          */
/*               _in_ LOCATOR *event_locator                            */
/*               _out_ BOOLEAN *is_ca_compatible                        */
/*                                                                      */
/************************************************************************/
XSTATUS
    ENGAPIXtvEimIsCACompatible(_in_ LOCATOR *event_locator, _out_ BOOLEAN *is_ca_compatible);
#endif/* FEATURE_XTV_TWO_STEP_INIT */

/*************************************************************************/
/* Function:     ENGAPIXtvEimIsUserReminderScheduled                     */
/*                                                                       */
/* Description:   Finds is there any event reminder scheduled to         */
/*                  happen from current time till given duration         */
/* Returns:                                                              */
/*      OK                                                               */
/* Parameters:   _in_    duration                                        */
/*               _out_   is_scheduled                                    */
/*************************************************************************/
STATUS
    ENGAPIXtvEimIsUserReminderScheduled( _in_ ULONG duration, _out_ BOOLEAN *is_scheduled);

/*************************************************************************/
/* Function:     ENGAPIXtvEimIsXPushRecordingScheduled                   */
/*                                                                       */
/* Description:   Finds is there any xpush event scheduled to            */
/*                  happen from current time till given duration         */
/* Returns:                                                              */
/*      OK                                                               */
/* Parameters:   _in_    duration                                        */
/*               _out_   is_scheduled                                    */
/*************************************************************************/
STATUS
    ENGAPIXtvEimIsXPushRecordingScheduled( _in_ ULONG duration,
                                            _out_ BOOLEAN *is_scheduled);

/*************************************************************************/
/* Function:     ENGAPIXtvEimGetXTVEventServicePseudoChNumber            */
/*                                                                       */
/* Description:   Get the [pseudo channel number from the XTV event      */
/*                                                                       */
/* Returns:                                                              */
/*      OK                                                               */
/* Parameters:   _in_    Locator                                         */
/*               _out_   pseudo channel number                           */
/*************************************************************************/
XSTATUS
    ENGAPIXtvEimGetXTVEventServicePseudoChNumber(_in_ LOCATOR *event_locator,
        _out_ SERVICE_CHANNEL_NUM *pseudo_ch);

/*************************************************************************/
/* Function:     ENGAPIXtvEimGetActualEventListSize              */
/*                                                                       */
/* Description:  Get the filtered XTV event list size    */
/*                                                                       */
/* Returns:                                                              */
/*      OK                                                               */
/* Parameters:   _in_    xtv_evt_filter                                          */
/*               _out_   event_list_size                             */
/*************************************************************************/

XSTATUS
    ENGAPIXtvEimGetActualEventListSize(_in_ XTV_EVENT_FILTER *xtv_evt_filter,_out_ XULONG *event_list_size);

/*********************************************************************
 *  Function Name   :   ENGAPIXtvEimSetXTVEventPrivateData
 *  Description     :   Currently this method should be called to set the data
 *                      for type XTV_EPG_PURCHASE_FAIL_INFO only.
 *
 *  Parameters      :   [In] xtv_event_locator -
 *                      [In] item_id -
 *                      [In] catalog_data -
 *                      [In] length -
 *
 *  Returns         :   XSTATUS
 *********************************************************************/
XSTATUS ENGAPIXtvEimSetXTVEventPrivateData(_in_ LOCATOR *xtv_event_locator,
                                           _in_ UBYTE item_id,
                                           _in_ UBYTE *catalog_data,
                                           _in_ USHORT length);

/*********************************************************************
 *  Function Name   :   ENGAPIXtvEimConvertEvent
 *  Description     :   API to convert an event from one partition to another
 *                      partition on same disk.
 *
 *  Parameters      :   [In] event_locator -
 *                      [In] from - from disk partition type
 *                      [In] to - to disk partition type
 *
 *  Returns         :   XSTATUS
 *********************************************************************/
XSTATUS ENGAPIXtvEimConvertEvent(_in_ LOCATOR *from_loc, _in_ LOCATOR *to_loc,
            _in_ XULONG booking_type, _out_ LOCATOR *xtv_locator);

/*************************************************************************/
/* Function: ENGAPIXtvEimGetClientBits								 	 */
/*                                                                       */
/* Description: To get client bits prop value from catalog				 */
/*																		 */
/* Returns: XSTATUS_OK - On successful, XSTATUS_ERROR otherwise	 	 	 */
/*																		 */
/* Parameters: _in_ LOCATOR *xtv_event_loc	                         	 */
/*             _out_ CLIENT_BIT_MASK *client_bit_mask 			 		 */
/*************************************************************************/
XSTATUS ENGAPIXtvEimGetClientBits(_in_ LOCATOR *xtv_event_loc,
    _out_ CLIENT_BIT_MASK *client_bit_mask);

/*************************************************************************/
/* Function: ENGAPIXtvEimUpdateClientBits								 */
/*                                                                       */
/* Description: To update client bits prop value in catalog.			 */
/*              Ex - Currently only first bit(LSB) out of 16 is being 	 */
/*			 	used. First bit is being used for remote action	which    */
/*              tells that purchase required or not. Values of each bit	 */
/*              is define in locator.h (CLIENT_BIT_MASK)			 	 */
/*																		 */
/* Returns: XSTATUS_OK - On successful, XSTATUS_ERROR otherwise	 	 	 */
/*																		 */
/* Parameters: _in_ LOCATOR *xtv_event_loc	                         	 */
/*             _in_ CLIENT_BIT_MASK client_bit_mask 			 		 */
/*             _in_ BOOLEAN set - If TRUE then client_bit_mask has to be */
/*							set else client_bit_mask has to be reset	 */
/*************************************************************************/
XSTATUS ENGAPIXtvEimUpdateClientBits(_in_ LOCATOR *xtv_event_loc,
    _in_ CLIENT_BIT_MASK client_bit_mask, _in_ BOOLEAN set);

/*************************************************************************/
/* Function: ENGAPIXtvEimIsTempEvent								 	 */
/*                                                                       */
/* Description: To know event temp booking (E_XCATALOG_PROP_TEMP) status */
/*																		 */
/* Returns: XSTATUS_OK - On successful, otherwise XSTATUS_ERROR 	 	 */
/*																		 */
/* Parameters: _in_ LOCATOR *xtv_event_loc	                         	 */
/*             _out_ BOOLEAN tempBooking - TRUE if event booked temp 	 */
/*							 else FALSE 					 			 */
/*************************************************************************/
XSTATUS ENGAPIXtvEimIsTempEvent(_in_ LOCATOR *xtv_event_loc,
    _out_ BOOLEAN *tempBooking);

/*************************************************************************/
/* Function:     XTVEIM_getXTVServiceResolutionTypeFromDVBServiceType    */
/*                                                                       */
/* Description:  Get the ServiceResolutionType from   DVBServiceType     */
/*                                                                       */
/* Returns:                                                              */
/*                                                                       */
/* Parameters:   _in_ SERVICE_TYPE srv_type                              */
/*               _out_ XSTREAM_DEFINITION_TYPE* xservice_type            */
/*************************************************************************/

void XTVEIM_GetXTVServiceResolutionTypeFromDVBServiceType (
                                                _in_ SERVICE_TYPE srv_type,
                              _out_ XSTREAM_DEFINITION_TYPE* xstream_type);

/******************************************************************************
 *
 *  Function Name : XTVEIM_FormStringFromPriceValue
 *  Description   : Form the price string from price value and currency format number.
 *  Returns       : void
 *  Parameters    : _in_  price_value: price value of event event.
 *                  _in_  currency_format_number:currency_format_num is nvram currency
 *                                              format index for a given program.
 *                  _out_ pub_buffer: Price string which is created with the
 *                                    input parameters.
 *
 *****************************************************************************/
void XTVEIM_FormStringFromPriceValue(_in_ ULONG price_value,
                                    _in_ UBYTE currency_format_number,
                              _out_ UBYTE* pub_buffer);

/*********************************************************************
 *  Function Name   :   ENGAPIXTVEIMGetDefaultVODAssetEncodingType
 *  Description     :   Returns the default encoding type supported by STB for
 *                      VOD Asset.
 *
 *  Parameters      :   void
 *
 *  Returns         :   USHORT encoding type
 *********************************************************************/
USHORT ENGAPIXTVEIMGetDefaultVODAssetEncodingType(void);

/*********************************************************************
 *  Function Name   :   ENGAPIXTVEimIsCatchUpAvailable
 *  Description     :  Returns catchup availability info of an event.
 *
 *  Parameters      :   _in_ LOCATOR *evt_loc
 *
 *  Returns         :   BOOLEAN true is catch-up available else false
 *********************************************************************/
BOOLEAN ENGAPIXTVEimIsCatchUpAvailable(_in_ LOCATOR *evt_loc);

/*********************************************************************
 *  Function Name   :   ENGAPIXTVEimIsRestartable
 *  Description     :  Returns restartability of the event.
 *
 *  Parameters      :   _in_ LOCATOR *evt_loc
 *
 *  Returns         :   BOOLEAN true if the event is restartable else false
 *********************************************************************/
BOOLEAN ENGAPIXTVEimIsRestartable(_in_ LOCATOR *evt_loc);

/*********************************************************************
 *  Function Name   :   XTVEIM_GetCurrentXTVEventContentType
 *  Description     :   Returns the event content type for passed program ID
 *
 *  Parameters      :   _in_ LOCATOR *xtv_locator
 *
 *  Returns         :   UBYTE content type
 *********************************************************************/
UBYTE XTVEIM_GetCurrentXTVEventContentType(_in_ LOCATOR *xtv_locator);

/*********************************************************************
 *  Function Name   :   XTVEIM_LogBookingEvent
 *  Description     :   Logs the data with AMSEngine when an event is booked for
 *                      reminder or for record.
 *
 *  Parameters      :   _in_ event_id: Event id of the given event.
 *                      _in_ booking_type : Reminder or Record
 *                      _in_ action_id    : The action on the booked event(added or removed)
 *                      _in_ channel_number : Channel number on which the event is booked.
 *  Returns         :   UBYTE content type
 *********************************************************************/
void XTVEIM_LogBookingEvent(_in_ USHORT event_id,
        _in_ USHORT booking_type, _in_ UBYTE action_id, USHORT channel_number);

/*******************************************************************************
 * Function:        ENGAPIXTVEIMIsPlayingRemotely
 *
 * Description:     Identifies whether the content is being remotely played
 *                  by any remote device or not
 * Returns:
 *                  TRUE - If content is being played remotely.
 *                  FALSE - otherwise.
 * Parameters
 *                  *xtv_loc _IN_: XTV locator for which remote playback status
 *                           need to be checked.
 *******************************************************************************/
BOOLEAN ENGAPIXTVEIMIsPlayingRemotely(_in_ LOCATOR *xtv_loc);

/*******************************************************************************
 * Function:        XTVEIM_GetXtvLocatorFromDvbLocator
 *
 * Description: Gets the xtvevent locator if that dvb event locator already in
 *              Catalog.
 *
 * Returns:
 *   XSTATUS_OK     on successful updation
 *   XSTATUS_ERROR  otherwise.
 *
 * Parameters:      _in_ LOCATOR *dvb_evt_locator
 *                  _in_ xtv_filter_type - to find out catalog where to search
 *                  _out_ xtv_event_locator
 *******************************************************************************/
XSTATUS XTVEIM_GetXtvLocatorFromDvbLocator(_in_ LOCATOR *dvb_evt_locator,
    _in_ ULONG xtv_filter_type, _out_ LOCATOR *xtv_event_locator);

/************************************************************************/
/* Function:     XTVEIM_IsPPVContent                                    */
/*                                                                      */
/* Description:  Checks if the given program is a PPV event or not      */
/*                                                                      */
/* Returns:                                                             */
/*              XSTATUS     XSTATUS_OK - On successful                  */
/*                          XSTATUS_ERROR otherwise                     */
/*                                                                      */
/* Parameters:                                                          */
/*               _in_ XPROGRAM_ID prog_id                               */
/*               _out_ XBOOL *is_ppv                                    */
/*                                                                      */
/************************************************************************/
XSTATUS XTVEIM_IsPPVContent(_in_ XPROGRAM_ID prog_id, _out_ XBOOL *is_ppv);

/************************************************************************/
/* Function:     XTVEIM_GetFileNameFromXTVEvent                         */
/*                                                                      */
/* Description:  Get file name string from xtv event locator            */
/*                                                                      */
/* Returns:                                                             */
/*              XSTATUS     XSTATUS_OK - On successful                  */
/*                          XSTATUS_ERROR otherwise                     */
/*                                                                      */
/* Parameters:                                                          */
/*               _in_ LOCATOR *xtv_loc                                  */
/*               _out_ XUCHAR *file_name                                */
/*               _in_out_ XUSHORT *length                               */
/*                                                                      */
/************************************************************************/
XSTATUS XTVEIM_GetFileNameFromXTVEvent(_in_ LOCATOR *xtv_loc, _out_ XUCHAR *file_name, _in_out_ XUSHORT *length);

/************************************************************************/
/* Function:     XTVEIM_GetXTVLocatorFromFileName                       */
/*                                                                      */
/* Description:  Get XTV locator from file name string                  */
/*                                                                      */
/* Returns:                                                             */
/*              XSTATUS     XSTATUS_OK - On successful                  */
/*                          XSTATUS_ERROR otherwise                     */
/*                                                                      */
/* Parameters:                                                          */
/*               _in_ UBYTE *file_name                                  */
/*               _in_ USHORT folder_name_length                         */
/*               _out_ LOCATOR *xtv_loc                                 */
/*                                                                      */
/************************************************************************/
XSTATUS XTVEIM_GetXTVLocatorFromFileName(_in_ UBYTE *file_name,_in_ USHORT folder_name_length, _out_ LOCATOR *xtv_loc);

/************************************************************************/
/* Function:     XTVEIM_UnlinkBookingFromSeries                         */
/*                                                                      */
/* Description:  Get XTV locator from file name string                  */
/*                                                                      */
/* Returns:                                                             */
/*              XSTATUS     XSTATUS_OK - On successful                  */
/*                          XSTATUS_ERROR otherwise                     */
/*                                                                      */
/* Parameters:                                                          */
/*               _in_ LOCATOR *xtv_locator                              */
/*                                                                      */
/************************************************************************/
XSTATUS XTVEIM_UnlinkBookingFromSeries(_in_ LOCATOR *xtv_locator);

/************************************************************************/
/* Function:     XTVEIM_GetXTVEventDuration                             */
/*                                                                      */
/* Description:  Get the event duration from event locator              */
/*                                                                      */
/* Returns:                                                             */
/*              XSTATUS     XSTATUS_OK - On successful                  */
/*                          XSTATUS_ERROR otherwise                     */
/*                                                                      */
/* Parameters:                                                          */
/*               _in_ LOCATOR *event_locator                            */
/*               _out_ XULONG *duration                                 */
/*                                                                      */
/************************************************************************/
XSTATUS XTVEIM_GetXTVEventDuration(_in_ LOCATOR *event_locator, _out_ XULONG *duration);

/************************************************************************/
/* Function:     XTVEIM_SetFECMPushExpiryDate                           */
/*                                                                      */
/* Description:  Set the FECM expiry date for PUSH event                */
/*                                                                      */
/* Returns:                                                             */
/*              XSTATUS     XSTATUS_OK - On successful                  */
/*                          XSTATUS_ERROR otherwise                     */
/*                                                                      */
/* Parameters:                                                          */
/*               _in_ LOCATOR *prog_handle_loc                          */
/*               _in_ ULONG  expiration_date                            */
/*                                                                      */
/************************************************************************/
XSTATUS XTVEIM_SetFECMPushExpiryDate(_in_ LOCATOR *prog_handle_loc, _in_ ULONG  expiration_date);

/************************************************************************/
/* Function:     XTVEIM_IsPPVOPPVContent                                */
/*                                                                      */
/* Description:  Check if given program id is a PPV event               */
/*                                                                      */
/* Returns:                                                             */
/*              XSTATUS     XSTATUS_OK - On successful                  */
/*                          XSTATUS_ERROR otherwise                     */
/*                                                                      */
/* Parameters:                                                          */
/*               _in_ XPROGRAM_ID prog_id                               */
/*               _out_ XBOOL *is_ppv                                    */
/*                                                                      */
/************************************************************************/
XSTATUS XTVEIM_IsPPVOPPVContent(_in_ XPROGRAM_ID prog_id, _out_ XBOOL *is_ppv);

/************************************************************************/
/* Function:     XTVEIM_SetXTVEventPPVType                              */
/*                                                                      */
/* Description:  Set the PPV type for a event with given xtv locator    */
/*                                                                      */
/* Returns:                                                             */
/*              XSTATUS     XSTATUS_OK - On successful                  */
/*                          XSTATUS_ERROR otherwise                     */
/*                                                                      */
/* Parameters:                                                          */
/*               _in_ LOCATOR *xtv_locator                              */
/*               _in_ PPV_TYPE ppv_type                                 */
/*                                                                      */
/************************************************************************/
XSTATUS XTVEIM_SetXTVEventPPVType(_in_ LOCATOR *xtv_locator, _in_ PPV_TYPE ppv_type);

/************************************************************************/
/* Function:     XTVEIM_GetXTVEventRecordStatus                         */
/*                                                                      */
/* Description:  Get the record status of the given xtv locator         */
/*                                                                      */
/* Returns:                                                             */
/*              XSTATUS     XSTATUS_OK - On successful                  */
/*                          XSTATUS_ERROR otherwise                     */
/*                                                                      */
/* Parameters:                                                          */
/*               _in_ LOCATOR *xtv_locator                              */
/*               _out_ XTV_EVENT_RECORD_STATUS *record_status           */
/*                                                                      */
/************************************************************************/
XSTATUS XTVEIM_GetXTVEventRecordStatus(_in_ LOCATOR *xtv_locator, _out_ XTV_EVENT_RECORD_STATUS *record_status);

/************************************************************************/
/* Function:     XTVEIM_SetXTVEventFinalExpirationDate                  */
/*                                                                      */
/* Description:  Set the final expiration date for xtv locator          */
/*                                                                      */
/* Returns:                                                             */
/*              XSTATUS     XSTATUS_OK - On successful                  */
/*                          XSTATUS_ERROR otherwise                     */
/*                                                                      */
/* Parameters:                                                          */
/*               _in_ LOCATOR *xtv_locator                              */
/*               _in_ ULONG final_expiration_date                       */
/*                                                                      */
/************************************************************************/
XSTATUS XTVEIM_SetXTVEventFinalExpirationDate(_in_ LOCATOR *xtv_locator, _in_ ULONG final_expiration_date);

/************************************************************************/
/* Function:     XTVEIM_GetXTVEventRecordStartTimeOffset                */
/*                                                                      */
/* Description:  Get the xtv event record start time offset             */
/*               from event locator                                     */
/*                                                                      */
/* Returns:                                                             */
/*              XSTATUS     XSTATUS_OK - On successful                  */
/*                          XSTATUS_ERROR otherwise                     */
/*                                                                      */
/* Parameters:                                                          */
/*               _in_ LOCATOR *event_locator                            */
/*               _out_ XLONG *record_offset                             */
/*                                                                      */
/************************************************************************/
XSTATUS XTVEIM_GetXTVEventRecordStartTimeOffset(_in_ LOCATOR *event_locator, _out_ XLONG *record_offset);

/************************************************************************/
/* Function:     XTVEIM_GetXTVEventRecordEndTimeOffset                  */
/*                                                                      */
/* Description:  Get the xtv event record end time offset               */
/*               from event locator                                     */
/*                                                                      */
/* Returns:                                                             */
/*              XSTATUS     XSTATUS_OK - On successful                  */
/*                          XSTATUS_ERROR otherwise                     */
/*                                                                      */
/* Parameters:                                                          */
/*               _in_ LOCATOR *event_locator                            */
/*               _out_ XLONG *record_offset                             */
/*                                                                      */
/************************************************************************/
XSTATUS XTVEIM_GetXTVEventRecordEndTimeOffset(_in_ LOCATOR *event_locator, _out_ XLONG *record_offset);

/************************************************************************/
/* Function:     XTVEIM_GetXTVEventStartTime                            */
/*                                                                      */
/* Description:  Get the xtv event start time from xtv locator          */
/*                                                                      */
/* Returns:                                                             */
/*              XSTATUS     XSTATUS_OK - On successful                  */
/*                          XSTATUS_ERROR otherwise                     */
/*                                                                      */
/* Parameters:                                                          */
/*               _in_ LOCATOR *xtv_locator                              */
/*               _out_ XULONG *evt_start_time                           */
/*                                                                      */
/************************************************************************/
XSTATUS XTVEIM_GetXTVEventStartTime(_in_ LOCATOR *xtv_locator, _out_ XULONG *evt_start_time);

/************************************************************************/
/* Function:     XTVEIM_SetXTVEventViewedStatus                         */
/*                                                                      */
/* Description:  Set the XTV event viewed status                        */
/*                                                                      */
/* Returns:                                                             */
/*              XSTATUS     XSTATUS_OK - On successful                  */
/*                          XSTATUS_ERROR otherwise                     */
/*                                                                      */
/* Parameters:                                                          */
/*               _in_ LOCATOR *xtv_event_loc                            */
/*               _in_ XBOOL is_viewed                                   */
/*                                                                      */
/************************************************************************/
XSTATUS XTVEIM_SetXTVEventViewedStatus(_in_ LOCATOR *xtv_event_loc, _in_ XBOOL is_viewed);

/************************************************************************/
/* Function:     XTVEIM_CheckAndUpdateFullyViewedStatusFromProgID       */
/*                                                                      */
/* Description:  Set the fully viewd status for given program ID        */
/*                                                                      */
/* Returns:                                                             */
/*              XSTATUS     XSTATUS_OK - On successful                  */
/*                          XSTATUS_ERROR otherwise                     */
/*                                                                      */
/* Parameters:                                                          */
/*               _in_ XPROGRAM_ID prog_id                               */
/*               _in_ BOOLEAN fully_viewed_status                       */
/*                                                                      */
/************************************************************************/
XSTATUS XTVEIM_CheckAndUpdateFullyViewedStatusFromProgID(_in_ XPROGRAM_ID prog_id, _in_ BOOLEAN fully_viewed_status);

/************************************************************************/
/* Function:     XTVEIM_SetXTVEventFullyViewedStatus                    */
/*                                                                      */
/* Description:  Set the fully viewd status for given xtv event locator */
/*                                                                      */
/* Returns:                                                             */
/*              XSTATUS     XSTATUS_OK - On successful                  */
/*                          XSTATUS_ERROR otherwise                     */
/*                                                                      */
/* Parameters:                                                          */
/*               _in_ LOCATOR *xtv_event_loc                            */
/*               _in_ XBOOL is_fully_viewed                             */
/*                                                                      */
/************************************************************************/
XSTATUS XTVEIM_SetXTVEventFullyViewedStatus(_in_ LOCATOR *xtv_event_loc, _in_ XBOOL is_fully_viewed);


#ifdef FEATURE_MR_DVR_SERVER
/************************************************************************/
/* Function:     XTVEIM_UpdateRemoteSessionCount                        */
/*                                                                      */
/* Description:  update session count can be +ve/ -ve, Depending upon   */
/*               this it will increment or decrement the session count  */
/*                                                                      */
/* Returns:                                                             */
/*              XSTATUS     XSTATUS_OK - On successful                  */
/*                          XSTATUS_ERROR otherwise                     */
/*                                                                      */
/* Parameters:                                                          */
/*               _in_ XUCHAR *file_name                                 */
/*               _in_ XLONG update_count                                */
/*                                                                      */
/************************************************************************/
XSTATUS XTVEIM_UpdateRemoteSessionCount(_in_ XUCHAR *file_name, _in_ XLONG update_count);
#endif /* FEATURE_MR_DVR_SERVER */


/*******************************************************************************
 * Function:        XTVEIM_IsEventLocked
 *
 * Description: Gets whether the event is locked or not.
 *
 * Returns:
 *   XTRUE     if locked
 *   XFALSE    if not lockeds
 *
 * Parameters:      _in_ LOCATOR *xtv_event_locator
 *******************************************************************************/
XBOOL XTVEIM_IsEventLocked(_in_ LOCATOR *xtv_event_locator);

#ifdef FEATURE_MULTI_OFFER
/*************************************************************************************
 * Function:        XTVEIM_GetMultiOfferMetaData
 *
 * Description:     Gets the event multi offer propery data from event locator.
 *
 * Returns:
 *   XSTATUS_OK             on successful retrieval
 *   XSTATUS_ERROR          otherwise.
 *
 * Parameters:      LOCATOR _IN_ : event locator
 *                  XDATA * _OUT_: property_data
 *************************************************************************************/
XSTATUS XTVEIM_GetMultiOfferMetaData(_in_ LOCATOR *event_locator, _out_ XDATA *property_data);
#endif /* FEATURE_MULTI_OFFER */


#ifdef FEATURE_HDD_EXTENDER_SUPPORT
/*************************************************************************************
 * Function:        ENGAPIXtvEimGetXTVEventStorageLocation
 *
 * Description:     Gets the storage location of the event.
 *
 * Returns:
 *   XSTATUS_OK             on successful retrieval
 *   XSTATUS_ERROR          otherwise.
 *
 * Parameters:      LOCATOR _IN_ : event locator
 *                  XTV_EVENT_STORAGE_LOCATION* _OUT_: Storage location of the event
 *************************************************************************************/
XSTATUS ENGAPIXtvEimGetXTVEventStorageLocation(_in_ LOCATOR event_locator,
_out_ XTV_EVENT_STORAGE_LOCATION *location);

/*******************************************************************************
 * Function:      ENGAPIXtvEimIsContentAvailable
 *
 * Description:  Determines whether the content is available in the connected disk or not.
 * Returns:
 *                    TRUE - If  content is available in the device
 *                    FALSE - otherwise.
 * Parameters:   _in_ LOCATOR *xtv_event_locator
 *******************************************************************************/
BOOLEAN ENGAPIXtvEimIsContentAvailable(_in_ LOCATOR *xtv_loc);
#endif

#if (defined FEATURE_RICH_METADATA_STORAGE_IN_DISK || defined FEATURE_GROUP_PROP_IN_HDD)

/*******************************************************************************
 * Function:      XTVEIM_RequestMetadata
 *
 * Description:  Make Request to MDM through DataRetriever module to get metadata
 * Returns:
 *
 * Parameters:   _in_ LOCATOR *locator,
 *               _in_ LOCATOR *booked_xtv_event_loc
 *******************************************************************************/
STATUS XTVEIM_RequestMetadata(_in_ LOCATOR *locator,
    _in_ LOCATOR *booked_xtv_event_loc, _in_ LPS_DR_REQUEST_PARAMS *req_params);

/*******************************************************************************
 * Function:      XTVEIM_OFSHandler
 *
 * Description:   Once MetaData requested then actual data posted to AppEngine
 *                by events and that data will be stored with XTV
 * Returns:
 *
 * Parameters:   _in_ ULONG event,
 *               _in_ void *payload
 *******************************************************************************/
STATUS XTVEIM_OFSHandler(_in_ ULONG event, _in_ void *payload);
#endif

/*************************************************************************************
 * Function:        XTVEIM_SetXTVEventPpvAuxInfo
 *
 * Description:     Sets the auxiliary data for the given HEP asset.
 *                      PURCHASE_INFO has PURCHASE_AUXILIARY_DATA & the event locator. This is used to update
 *                      the corresponding catalog entry.
 *
 * Returns:
 *   XSTATUS_OK             on successful updation.
 *   XSTATUS_ERROR        otherwise.
 *
 * Parameters:      PURCHASE_INFO _IN_ : Pointer to purchase info structure.
 ***********************************************************************************/
XSTATUS XTVEIM_SetXTVEventPpvAuxInfo(_in_ PURCHASE_INFO *ppv_info);

/*************************************************************************************
 * Function:        XTVEIM_GetXTVEventPpvAuxInfo
 *
 * Description:     Retrieves the auxiliary data for the given HEP asset.
 *                      PURCHASE_INFO has PURCHASE_AUXILIARY_DATA & the event locator. This is used to retrieve
 *                      the auxiliary data from the corresponding catalog entry.
 *
 * Returns:
 *   XSTATUS_OK             on successful retrieval
 *   XSTATUS_ERROR        otherwise.
 *
 * Parameters:      PURCHASE_INFO _IN_OUT_ : Pointer to purchase info structure.
 ***********************************************************************************/
XSTATUS XTVEIM_GetXTVEventPpvAuxInfo(_in_out_ PURCHASE_INFO *ppv_info);

#ifdef FEATURE_HEP_BILL_ON_VIEW
/*************************************************************************************
 * Function:        XTVEIM_GetXTVEventRating
 *
 * Description:     Retrieves rating of the event.
 *
 * Returns:
 *   XSTATUS_OK    on successful retrieval
 *   XSTATUS_ERROR otherwise.
 *
 * Parameters:      _in_ LOCATOR *event_locator
 *                  _out_ XUCHAR *rating.
 ***********************************************************************************/
XSTATUS XTVEIM_GetXTVEventRating(_in_ LOCATOR *event_locator, _out_ XUCHAR *rating);

/*************************************************************************************
 * Function:        XTVEIM_SetXTVEventRentalExpiryDate
 *
 * Description:     Used to set Rental Expiry date for individual asset or assets in group.
 *
 * Returns:
 *   XSTATUS_OK     on successful retrieval
 *   XSTATUS_ERROR  otherwise.
 *
 * Parameters:      _in_ LOCATOR *event_locator
 *                  _in_ XULONG offer_id
  *                  _in_ XULONG rental_expiry_date
 ***********************************************************************************/

XSTATUS  XTVEIM_SetXTVEventRentalExpiryDate(_in_ LOCATOR *event_locator,_in_ XULONG offer_id,_in_ XULONG rental_expiry_date);

/*************************************************************************************
 * Function:        XTVEIM_GetXTVEventIsHep
 *
 * Description:     Used to find whther the asset is hep asset or not.
 *
 * Returns:
 *   XSTATUS_OK     on successful retrieval
 *   XSTATUS_ERROR  otherwise.
 *
 * Parameters:      _in_ LOCATOR *event_locator
 *                  _out_ BOOLEAN *is_hep
 ***********************************************************************************/
XSTATUS XTVEIM_GetXTVEventIsHep(_in_ LOCATOR *event_locator, _out_ BOOLEAN *is_hep);

/*************************************************************************************
 * Function:        XTVEIM_GetXTVEventReportedViewedProperty
 *
 * Description:     Retrieves the view report info of the event.
 *
 * Returns:
 *   XSTATUS_OK     on successful retrieval
 *   XSTATUS_ERROR  otherwise.
 *
 * Parameters:      _in_ LOCATOR *event_locator,
 *                  _out_ XTV_EVENT_REPORTED_VIEWED_INFO *reported_viewed
 ***********************************************************************************/
XSTATUS XTVEIM_GetXTVEventReportedViewedProperty(_in_ LOCATOR *event_locator,
                     _out_ XTV_EVENT_REPORTED_VIEWED_INFO *reported_viewed);

/*************************************************************************************
 * Function:        XTVEIM_GetXTVEventReportedViewedProperty
 *
 * Description:     Set the view report info of the event.
 *
 * Returns:
 *   XSTATUS_OK             on successful retrieval
 *   XSTATUS_ERROR        otherwise.
 *
 * Parameters:      _in_ LOCATOR *event_locator,
 *                  _in_ XTV_EVENT_REPORTED_VIEWED_INFO *reported_viewed
 ***********************************************************************************/
XSTATUS XTVEIM_SetXTVEventReportedViewedProperty(_in_ LOCATOR *event_locator,
                     _in_ XTV_EVENT_REPORTED_VIEWED_INFO *reported_viewed);
#endif /* FEATURE_HEP_BILL_ON_VIEW */

/*************************************************************************************
 * Function:        ENGAPIXtvEimCancelGroupEvent
 *
 * Description:     Deletes the group event asynchronously.
 *
 * Returns:
 *   XSTATUS_OK           on successful retrieval
 *   XSTATUS_ERROR        otherwise.
 *
 * Parameters:      _in_ LOCATOR *group locator,
 *                  _in_ XTV_CANCEL_OPTION_INFO *cancel_option_info
 ***********************************************************************************/
XSTATUS ENGAPIXtvEimCancelGroupEvent(_in_ LOCATOR *group_locator,
    _in_  XTV_CANCEL_OPTION_INFO *cancel_option_info);

/*************************************************************************/
/* Function:     ENGAPIXtvEimSetDiskStoreType                            */
/*                                                                       */
/* Description:  Sets the Disk Store Type                                */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful get,                  */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_ LOCATOR *xtv_event_locator,                         */
/*              _in_ XULONG pref_type                                    */
/*              _in_ DISK_STORE_OPTION *disk_store_option                */
/*                                                                       */
/*************************************************************************/
XSTATUS ENGAPIXtvEimSetDiskStoreType(_in_ LOCATOR *locator, _in_ XULONG pref_type,
    _in_ DISK_STORE_OPTION *disk_store_option);

/*************************************************************************/
/* Function:     ENGAPIXtvEimSetEventContentType                         */
/*                                                                       */
/* Description:  Sets the content type                                   */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful get,                  */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_ LOCATOR *event_locator,                             */
/*              _in_ UBYTE  content_type                                 */
/*                                                                       */
/*************************************************************************/
XSTATUS ENGAPIXtvEimSetEventContentType(_in_ LOCATOR *event_locator,
                                        _in_ UBYTE  content_type);

/*************************************************************************/
/* Function:     ENGAPIXtvEimSetEventOfferType                           */
/*                                                                       */
/* Description:  Sets the offer type                                     */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful get,                  */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_ LOCATOR *event_locator,                             */
/*              _in_ UBYTE  offer_type                                   */
/*                                                                       */
/*************************************************************************/
XSTATUS ENGAPIXtvEimSetEventOfferType(_in_ LOCATOR *event_locator,
                                        _in_ UBYTE  offer_type);

/*************************************************************************/
/* Function:     ENGAPIXtvEimSetOfferID                           */
/*                                                                       */
/* Description:  Sets the offer id                                     */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful get,                  */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_ LOCATOR *xtv_locator,                             */
/*              _in_ ULONG  offer_id                                   */
/*                                                                       */
/*************************************************************************/
XSTATUS ENGAPIXtvEimSetOfferID(_in_ LOCATOR *xtv_locator,
                                        _in_ ULONG  offer_id);
/************************************************************************/
/* Function:     ENGAPIXtvEimGetOfferID                            */
/*                                                                      */
/* Description:  Get the offer id from xtv locator          */
/*                                                                      */
/* Returns:                                                             */
/*              XSTATUS     XSTATUS_OK - On successful                  */
/*                          XSTATUS_ERROR otherwise                     */
/*                                                                      */
/* Parameters:                                                          */
/*               _in_ LOCATOR *xtv_locator                              */
/*               _out_ ULONG *offer_id                           */
/*                                                                      */
/************************************************************************/
XSTATUS ENGAPIXtvEimGetOfferID(_in_ LOCATOR *xtv_locator,
                                        _out_ ULONG *offer_id);
/*************************************************************************/
/* Function:     ENGAPIXtvEimSetfecm                           */
/*                                                                       */
/* Description:  Sets the fecm which is required for reprovision purpose   */
/*                                                                                    */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful get,                  */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_ LOCATOR *xtv_locator,                             */
/*              _in_ UBYTE  fecm                                   */
/*                                                                       */
/*************************************************************************/
XSTATUS ENGAPIXtvEimSetfecm(_in_ LOCATOR *xtv_locator, _in_ UBYTE * fecm, _in_ USHORT fecm_len);

/************************************************************************/
/* Function:     ENGAPIXtvEimIsESTEvent                             */
/*                                                                      */
/* Description:  Checks if the given program is EST offer or not     */
/*                                                                      */
/* Returns:                                                             */
/*              XSTATUS     XSTATUS_OK - On successful                  */
/*                          XSTATUS_ERROR otherwise                     */
/*                                                                      */
/* Parameters:                                                          */
/*               _in_ LOCATOR *xtv_locator                            */
/*               _out_ XBOOL *is_EST_event                        */
/*                                                                      */
/************************************************************************/
XSTATUS ENGAPIXtvEimGetESTEventFlag(_in_ LOCATOR *xtv_locator,
                                         _out_ XBOOL *is_ESTEvent);

/************************************************************************/
/* Function:     ENGAPIXtvEimSetESTEventFlag                             */
/*                                                                      */
/* Description:  Sets  EST flag     */
/*                                                                      */
/* Returns:                                                             */
/*              XSTATUS     XSTATUS_OK - On successful                  */
/*                          XSTATUS_ERROR otherwise                     */
/*                                                                      */
/* Parameters:                                                          */
/*               _in_ LOCATOR *xtv_locator                            */
/*               _out_ BOOLEAN estEvent                        */
/*                                                                      */
/************************************************************************/
XSTATUS ENGAPIXtvEimSetESTEventFlag(_in_ LOCATOR *xtv_locator, _in_ XBOOL is_ESTEvent);

/*********************************************************************/
/* Function: XTVEIM_SetXTVEventPrice                                 */
/*                                                                   */
/* Description: Set XTV Event Price in Catalog                       */
/*                                                                   */
/* Returns:                                                          */
/*              XSTATUS     XSTATUS_OK - On successful               */
/*                          XSTATUS_ERROR otherwise                  */
/*                      :                                            */
/* Parameters:                                                       */
/*               _in_ LOCATOR *xtv_locator                           */
/*               _in_ XUCHAR price                                   */
/*                                                                   */
/*********************************************************************/
XSTATUS XTVEIM_SetXTVEventPrice(_in_ LOCATOR *xtv_locator, _in_ XUCHAR * price);

/*********************************************************************/
/* Function: ENGAPIXtvEimGetXTVEventPrice                            */
/*                                                                   */
/* Description: Get XTV Event Price from Catalog                     */
/*                                                                   */
/* Returns:                                                          */
/*              XSTATUS     XSTATUS_OK - On successful               */
/*                          XSTATUS_ERROR otherwise                  */
/*                      :                                            */
/* Parameters:                                                       */
/*               _in_ LOCATOR *xtv_locator                           */
/*               _in_ XUCHAR price                                   */
/*               _in_ USHORT length                                  */
/*                                                                   */
/*********************************************************************/
XSTATUS ENGAPIXtvEimGetXTVEventPrice(_in_ LOCATOR *xtv_event_loc, _out_ UBYTE *price, _in_out_ USHORT *length);

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT

/*********************************************************************************************************/
/* Function:     ENGAPIXtvEimGetXTVEventServiceInfoFromMgw                             */
/* Description: IP Client use case, get xtv event service info from Media Gateway*/
/* Returns:      XSTATUS                                                          */
/* Parameters:   (in)LOCATOR *event_locator,(in) ULONG user_data*/
/*********************************************************************************************************/
XSTATUS ENGAPIXtvEimGetXTVEventServiceInfoFromMgw( _in_ LOCATOR *event_locator, _in_ ULONG userdata);
#endif

/*********************************************************************/
/* Function: ENGAPIXTVEIMSetContentOffsetInfo                        */
/*                                                                   */
/* Description: Set content offset info to catalog                   */
/*                                                                   */
/* Returns:                                                          */
/*              XSTATUS     XSTATUS_OK - On successful               */
/*                          XSTATUS_ERROR otherwise                  */
/*                                                                   */
/* Parameters:                                                       */
/*               _in_ LOCATOR *xtv_locator                           */
/*               _in_ CONTENT_OFFSET_INFO_LIST *offset_info_list     */
/*                                                                   */
/*********************************************************************/
XSTATUS ENGAPIXTVEIMSetContentOffsetInfo(_in_ LOCATOR *xtv_event_loc,
                              _in_ CONTENT_OFFSET_INFO_LIST *offset_info_list);

/*********************************************************************/
/* Function: ENGAPIXTVEIMGetContentOffsetInfo                        */
/*                                                                   */
/* Description: Get content offset info from catalog                 */
/*                                                                   */
/* Returns:                                                          */
/*              XSTATUS     XSTATUS_OK - On successful               */
/*                          XSTATUS_ERROR otherwise                  */
/*                      :                                            */
/* Parameters:                                                       */
/*               _in_ LOCATOR  *xtv_locator                          */
/*               _out_ CONTENT_OFFSET_INFO_LIST *offset_info_list    */
/*                                                                   */
/*********************************************************************/
XSTATUS ENGAPIXTVEIMGetContentOffsetInfo(_in_ LOCATOR *xtv_event_loc,
                             _out_ CONTENT_OFFSET_INFO_LIST *offset_info_list);

/*********************************************************************/
/* Function: ENGAPIXTVEIMGetNumOfOffsets                             */
/*                                                                   */
/* Description: Get num of offsets from catalog                      */
/*                                                                   */
/* Returns:                                                          */
/*              XSTATUS     XSTATUS_OK - On successful               */
/*                          XSTATUS_ERROR otherwise                  */
/*                      :                                            */
/* Parameters:                                                       */
/*               _in_ LOCATOR  *xtv_locator                          */
/*               _out_ USHORT *num_of_offsets                        */
/*                                                                   */
/*********************************************************************/
XSTATUS ENGAPIXTVEIMGetNumOfOffsets(_in_ LOCATOR *xtv_event_loc,
                                    _out_ USHORT *num_of_offsets);

/*********************************************************************/
/* Function: ENGAPIGetEventIDFromXTVProgID                           */
/*                                                                   */
/* Description: Get DVB event ID by using XTV program ID             */
/*                                                                   */
/* Returns:                                                          */
/*              XSTATUS     XSTATUS_OK - On successful               */
/*                          XSTATUS_ERROR otherwise                  */
/*                      :                                            */
/* Parameters:                                                       */
/*               _in_ LOCATOR  *xtv_locator                          */
/*               _out_ USHORT *event_id                              */
/*                                                                   */
/*********************************************************************/
XSTATUS ENGAPIGetEventIDFromXTVProgID(_in_ LOCATOR *xtv_locator,
                                    _out_ USHORT *event_id);

#endif  /* _XTVEIM_H */
