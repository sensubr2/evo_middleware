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
*  Task/Module Name    :  Manual Record Booking module                        *
*  File Name           :  xtvmanrec.c                                         *
*  Author              :  Surendras                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to manual record                          *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.0  $$Author:   Surendras  $$Date:   May 16 2008 11:43:20  $ *
*                                                                             *
*******************************************************************************/
#include <time.h>
#include "stdio.h"
#include "string.h"

#include "type.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"
#include "xt_t048.h"
#include "xsignup.h"

/* Middle ware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "apidbm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "apimodem.h"
#include "apicontext.h"
#include "appmgr.h"
#include "api_srs.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"
#include "service_common.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* LPS Header files */
#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "lpsapi_cse.h"
#include "lpsapi_signup.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "remotebook.h"
#include "streamstate.h"
#include "favourites.h"
#include "transportstream.h"
#include "onsim.h"
#include "xtvcontrol.h"
#include "xtvsignup.h"
#include "xtvmanrec.h"
#include "applog.h"
#include "remoteaction.h"
#include "remotesrsaction.h"
#include "storage.h"
#include "autofav.h"
#include "profile.h"
#include "blocked.h"
#ifdef FEATURE_SKIPPED_SERVICE
#include "skippedservice.h"
#endif /* FEATURE_SKIPPED_SERVICE */
#include "servicequery.h"
#include "appeng_mutex.h"

#ifdef FEATURE_FOLDER_SUPPORT
#include "xtvtag.h"
#endif
/* generalizing the debug macro for this file specific debug macro*/

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_XTVMANREC_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define MAX_SECONDS_PER_DAY 24*60*60


/************************* Static Methods Declaration *******************************/
static void GetServiceRefFromCrid(_in_ UBYTE *sub_str, _in_out_ SERVICE_REF *service_ref);

static XSTATUS ManagePrimeTimeDisable(void);

static XSTATUS ManagePrimeTimeEnable(void);

static XSTATUS GetPrimeTimeCollections(XSIGNUP_ID **xsignup_ids, ULONG *num_of_collections);

static STATUS BookDefaultPrimeTimeRecording(void);

static ULONG ConvertHoursToSeconds(ULONG current_time);

static BOOLEAN IsValidTime(ULONG current_time);


/************************* Functions exposed to EpgEngine ***************************/

XSTATUS
    ENGAPIXtvManRecBookOnceManualRecord(_in_ LOCATOR *service_locator,
                                          _in_ XTV_EVENT_BOOKING_OPTION *xtv_booking_option,
                                          _out_ LOCATOR *xtv_event_loc, _out_ XTV_BOOKING_STATUS *booking_state)
    {
        XSTATUS                     xstatus             = XSTATUS_ERROR;
        XTV_BOOKABLE_EVENT          bookable_event      = {{0}};
        UBYTE                       srv_title[MAX_DVB_TITLE + 1] = {0};

        EPGE_ENTRY_DBG((" ENGAPIXtvManRecBookOnceManualRecord "));

        if ((service_locator != NULL) &&
            (xtv_booking_option != NULL) &&
            (xtv_event_loc != NULL))
        {
            bookable_event.event_loc = *service_locator;
            ENGAPIServiceQueryGetDVBServiceInfoFromServiceLocator(service_locator,
                &bookable_event.service_info);

            bookable_event.ext_service_info.title = srv_title;
            bookable_event.ext_service_info.title_length = MAX_DVB_TITLE;

            ENGAPIDvbSimGetExtendedServiceInfo(service_locator,
                &bookable_event.ext_service_info);

            BOOKING_MODULE_LOCK;
            xstatus = LPS_API_ManrecBookOnceManualRecord(&bookable_event,
                xtv_booking_option, xtv_event_loc, booking_state);
            BOOKING_MODULE_UNLOCK;

            if(xstatus == XSTATUS_OK)
            {
#ifdef FEATURE_FOLDER_SUPPORT
                if ((xstatus == XSTATUS_OK) && (xtv_booking_option->folder_id != XTAG_TAG_HANDLE_ILLEGAL))
                {
                    xstatus = ENGAPIXtvTagAddEventToCollection(xtv_booking_option->folder_id, *xtv_event_loc);
                    EPGE_DBG(("ENGAPIXtvManRecBookOnceManualRecord::ENGAPIXtvTagAddEventToCollection:: xstatus:%d", xstatus));
                }
#endif
            }
        }

        EPGE_EXIT_DBG((" ENGAPIXtvManRecBookOnceManualRecord::xstatus:%d", xstatus));
        return xstatus;
    }

XSTATUS ENGAPIXtvManRecBookRecurranceManualRecord(_in_  LOCATOR *service_locator,
                                                  _in_  XTV_EVENT_BOOKING_OPTION *xtv_booking_option,
                                                  _out_ XTV_BOOKING_STATUS *booking_state,
                                                  _out_ XTV_COLLECTION_INFO  *xtv_collection_info)
{
    XSTATUS             xstatus             = XSTATUS_ERROR;
    XTV_COLLECTION_INFO collection_info = {0}; /* collection_info required for log with UPNP SRS */

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvManRecBookRecurranceManualRecord "));

    xstatus = LPS_API_ManrecBookRecurranceManualRecord(service_locator, xtv_booking_option,
                booking_state, &collection_info);
#ifdef FEATURE_UPNP_MEDIASERVER
    if (XSTATUS_OK == xstatus)
    {
        REMOTESRSACTION_NotifySignupActions(collection_info.signup_id, SRS_NOTIFY_SIGNUPS_ADDED,
            XTV_COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE);
    }
#endif /* FEATURE_UPNP_MEDIASERVER */

    if (NULL != xtv_collection_info)
    {
        *xtv_collection_info = collection_info;
    }

    EPGE_EXIT_DBG((" ENGAPIXtvManRecBookRecurranceManualRecord::xstatus:%d", xstatus));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}


/* PRIME_TIME feature related API. Clubbed into this file as it is inline with Manual Recording.  */

XSTATUS ENGAPIXtvBookPrimeTimeRecording(_in_  LOCATOR *service_locator,
                                                  _in_  XTV_EVENT_BOOKING_OPTION *xtv_booking_option,
                                                  _out_ XTV_BOOKING_STATUS *booking_state,
                                                  _out_ XTV_COLLECTION_INFO  *xtv_collection_info)
{
    XSTATUS             xstatus             = XSTATUS_ERROR;
    STATUS status = ERROR;
    XTV_COLLECTION_INFO collection_info = {0};
    PRIMETIME_CONFIGURATION def_primetime_config = {0};

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvBookPrimeTimeRecording "));

#ifdef FEATURE_PRIME_TIME
    status = CLIENT_GetPrimeTimeDefaultConfiguration(&def_primetime_config);

    if (OK == status)
    {
        xtv_booking_option->cse_record_option.start_time =
                    xtv_booking_option->manual_record_option.manual_record_start_time;
        xtv_booking_option->cse_record_option.duration =
                    xtv_booking_option->manual_record_option.manual_record_duration / 1000; /* Convert into seconds */
        xtv_booking_option->cse_record_option.start_guard_duration = def_primetime_config.start_guard_duration;
        xtv_booking_option->cse_record_option.end_guard_duration = def_primetime_config.end_guard_duration;

        xstatus = LPS_API_CSE_BookRecord(service_locator, xtv_booking_option,
                    booking_state, &collection_info);
        EPGE_DBG(("ENGAPIXtvBookPrimeTimeRecording::LPS_API_CSE_BookRecord() returned xstatus:%d", xstatus));

        if ((xstatus == XSTATUS_OK)&& (NULL != xtv_collection_info))
        {
            /* Fill secondary properties of collection. */
            collection_info.service = service_locator->loc.srv_ref;
            collection_info.start_time = xtv_booking_option->manual_record_option.manual_record_start_time;
            collection_info.duration = xtv_booking_option->manual_record_option.manual_record_duration;

            *xtv_collection_info = collection_info;
        }
    } else
    {
        EPGE_ERROR_DBG(("Dafault Configuration for Prime Time is missing in Client.h"));
    }
#endif

    EPGE_EXIT_DBG((" ENGAPIXtvBookPrimeTimeRecording::xstatus:%d", xstatus));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}


XSTATUS ENGAPIXtvRebookPrimeTimeRecording(_in_ XTV_COLLECTION_INFO *xtv_collection_info)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvRebookPrimeTimeRecording "));

#ifdef FEATURE_PRIME_TIME
    /* Rebooking is allowed only for Prime Time Recording. */
    if (xtv_collection_info->collection_type == XTV_COLLECTION_TYPE_CSER)
    {
        /* Convert everything to seconds from milliseconds. */
        xtv_collection_info->duration = xtv_collection_info->duration / 1000;
        xtv_collection_info->cser_start_guard_time = 1*60*60; /* ToDo: Read from Client config */
        xtv_collection_info->cser_end_guard_time = 1*60*60; /* ToDo: Read from Client config */

        xstatus = LPS_API_CSE_UpdateSignupCridStr(xtv_collection_info);

       EPGE_DBG(("ENGAPIXtvRebookPrimeTimeRecording::LPS_API_CSE_UpdateSignupCridStr() returned xstatus:%d", xstatus));
    }
#endif

    EPGE_EXIT_DBG((" ENGAPIXtvRebookPrimeTimeRecording::xstatus:%d", xstatus));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}

XSTATUS XTVMANREC_OrganizePrimeTimeBookings(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS status = ERROR;
    BOOLEAN enable_status = FALSE;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" XTVMANREC_OrganizePrimeTimeBookings "));

    /* Steps:
            1. Check Prime time Feature Enable status.
            2. Manage Prime Time bookings as per the current status
        */
    status = ENGAPIStorageGetPrimeTimeFeatureStatus((UBYTE *)&enable_status);

    if (OK == status)
    {
        if((enable_status & 0x01 ) != 0)
        {
            xstatus = ManagePrimeTimeEnable() ;
        }
        else
        {
            xstatus = ManagePrimeTimeDisable();
        }
    }

    EPGE_EXIT_DBG((" XTVMANREC_OrganizePrimeTimeBookings::xstatus:%d", xstatus));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}

STATUS
    CRIDChannelToXLocator(UBYTE* sub_str, XLOCATOR_EVENT* locator)
    {

        MW_EVENT_REF    mw_event_ref;
        SERVICE_REF     service_ref;
        if (sub_str)
        {
            GetServiceRefFromCrid(sub_str, &service_ref);

            mw_event_ref.event_id                   = 0;
            mw_event_ref.service_id             = service_ref.service_id;
            mw_event_ref.transport_stream_id        = service_ref.transport_stream_id;
            mw_event_ref.original_network_id      = service_ref.original_network_id;

            XMW_LOCATOR_EVENT_Make(XFALSE, mw_event_ref, locator);
        }
        return OK;
    }

/************************* Internal functions to AppEngine ***************************/

XSTATUS XTVMANREC_GetManualRecordFrequency(_in_ UBYTE *crid,
    _out_ XULONG *manual_record_frequency)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG(("XTVMANREC_GetManualRecordFrequency"));
    xstatus = LPS_API_ManrecGetManualRecordFrequency(crid, manual_record_frequency);
    EPGE_EXIT_DBG(("XTVMANREC_GetManualRecordFrequency"));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}
/**************************** static function definition ****************************/

static XSTATUS ManagePrimeTimeDisable(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XSIGNUP_ID *xsignup_ids = NULL;
    ULONG n_prime_collections = 0;
    USHORT count = 0;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ManagePrimeTimeDisable "));

#ifdef FEATURE_PRIME_TIME

    /* Steps:
            1. Get the list of Prime time Collections.
            2. Delete all the collections, one by one
        */
    xstatus = GetPrimeTimeCollections(&xsignup_ids, &n_prime_collections);
    EPGE_DBG(("ManagePrimeTimeDisable::GetPrimeTimeCollections() "
                "returned xstatus [%d], n_prime_collections [%u]", xstatus, n_prime_collections));

    if ((XSTATUS_OK == xstatus) && (n_prime_collections > 0)  && (xsignup_ids != NULL))
    {
        for (count=0; count < n_prime_collections; count++)
        {
            ENGAPIXtvSeriesDeleteSeries(xsignup_ids[count],XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE); /* ToDo: Get Cancel option from Client. */
        }
    }
#endif

    EPGE_EXIT_DBG((" ManagePrimeTimeDisable::xstatus:%d", xstatus));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}

static XSTATUS ManagePrimeTimeEnable(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS status = ERROR;
    XSIGNUP_ID *xsignup_ids = NULL;
    ULONG n_prime_collections = 0;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ManagePrimeTimeEnable "));

#ifdef FEATURE_PRIME_TIME

    /* Steps:
            1. Try to get the list of Prime time Collections.
            2. If Prime Time collections already exist, then Do Nothing
                Else, book Prime Time recording with default settings.
        */
    xstatus = GetPrimeTimeCollections(&xsignup_ids, &n_prime_collections);
    EPGE_DBG(("ManagePrimeTimeEnable::GetPrimeTimeCollections() "
                "returned xstatus [%d], n_prime_collections [%u]", xstatus, n_prime_collections));

    /* Following section is added to make sure the change of storage from UTC to local
        time is taken care for the boxes which are already in field. Could be kept
        for 1 or 2 relesaes and remove this part of code*/
                
    if ((XSTATUS_OK != xstatus) ||
        ((XSTATUS_OK == xstatus) && (n_prime_collections == 0)))
    {
        /*  No Prime Time collections available (Disk Format Scenario ). 
                    Book Prime Time with default settings.*/
        BookDefaultPrimeTimeRecording();
    }
#endif

    EPGE_EXIT_DBG((" ManagePrimeTimeEnable::xstatus:%d", xstatus));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}

static STATUS BookDefaultPrimeTimeRecording(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS status = ERROR;
    LOCATOR service_locator = {0};
    XTV_EVENT_BOOKING_OPTION xtv_booking_option = {0};
    XTV_BOOKING_STATUS booking_state = 0;
    XTV_COLLECTION_INFO xtv_collection_info = {0};
    USHORT count = 0;
    ULONG rec_start_time = 0;
    NDS_TIME nds_time = {0};
    PRIMETIME_CONFIGURATION def_primetime_config = {0};

    status = CLIENT_GetPrimeTimeDefaultConfiguration(&def_primetime_config);
    if (OK == status)
    {
        /* Validate Default configuration */
        if (!IsValidTime(def_primetime_config.start_time))
        {
            EPGE_ERROR_DBG(("BookDefaultPrimeTimeRecording: Invalid Start Time is given in Dafault PrimeTime Configuration"));
            status = ERROR;
        }

        if (def_primetime_config.duration > MAX_SECONDS_PER_DAY)
        {
            EPGE_ERROR_DBG(("BookDefaultPrimeTimeRecording: Invalid Record Duration is given in Dafault PrimeTime Configuration"));
            status = ERROR;
        }
    }

    if ((OK == status) && (APIGetLocalNdsCurrentTime(&nds_time) == OK))
    {
        /* Set the record start time to Client default record start time.*/
        nds_time.mutc = ConvertHoursToSeconds(def_primetime_config.start_time);
        /* Below API is commented as the PT handling is changed to consider local time instead of UTC */
        /* APIConvertLocalTimeToUtcTime(&nds_time); */
        APINdsTimeToAnsiTimeType(&nds_time, &rec_start_time);

        /* Fill booking options for Prime Time Recording. */
        xtv_booking_option.event_booking_type = XTV_BOOKING_TYPE_PRIME;
        xtv_booking_option.manual_record_option.manual_record_start_time = rec_start_time;
        xtv_booking_option.manual_record_option.manual_record_duration = def_primetime_config.duration * 1000; /* Convert to milliseconds. */

        for (count = 0; count < EPGE_MAX_NUM_PRIMETIME_COLLECTION_SIGNUP; count++)
        {
            status = ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber(def_primetime_config.prime_channels[count], 
                            SOURCE_TYPE_BROADCASTER, FALSE, &service_locator);

            if (status == OK)
            {
                xstatus = ENGAPIXtvBookPrimeTimeRecording(&service_locator, &xtv_booking_option,&booking_state,&xtv_collection_info);
                EPGE_DBG(("BookDefaultPrimeTimeRecording: ENGAPIXtvBookPrimeTimeRecording() returned xstatus [%d],  "
                    " booking_state [%d]\n", xstatus, booking_state));
                if (xstatus != XSTATUS_OK)
                {
                    status = ERROR;
                    break;
                }
            }
        }
    }
    return status;
}

static XSTATUS GetPrimeTimeCollections(XSIGNUP_ID **xsignup_ids, ULONG *num_of_collections)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XTV_COLLECTION_FILTER collection_filter = {0};
    XTV_COLLECTION_EVENT_FILTER xtv_collection_event_filter = {0};

#ifdef FEATURE_PRIME_TIME
    collection_filter.collection_type = XTV_COLLECTION_TYPE_CSER;
    xtv_collection_event_filter.filter_mask = 0; /* No event filter is required. There's no constant for NONE.*/

    xstatus = ENGAPIXtvSignupCreateSignupIdListCache(&collection_filter,
                    &xtv_collection_event_filter, num_of_collections);
    EPGE_DBG(("GetPrimeTimeCollections::ENGAPIXtvSignupCreateSignupIdListCache() "
                "returned xstatus [%d], num_of_signup [%u]", xstatus, *num_of_collections));

    if ((XSTATUS_OK == xstatus) && (*num_of_collections > 0))
    {
        /* Fetch the singup ids.*/
        xstatus = ENGAPIXtvSignupGetSignupIdListCache(xsignup_ids, XTV_COLLECTION_TYPE_CSER);
    }
#endif

    return xstatus;
}


/*Need to discusse whether Engine need to implement or not so its temperary*/
static void GetServiceRefFromCrid(_in_ UBYTE *sub_str, _in_out_ SERVICE_REF *service_ref)
{
    USHORT value1 = 0;
    USHORT value2 = 0;
    USHORT value3 = 0;

    sscanf ((const char *) sub_str, "%04hX%04hX%04hX", &value1, &value2, &value3);
    service_ref->service_id =  value1;
    service_ref->original_network_id =  value2;
    service_ref->transport_stream_id = value3;
}

/** Function to convert the given time (Hours::Minutes format) to seconds **/
static ULONG ConvertHoursToSeconds(ULONG current_time)
{
    ULONG seconds = 0;

    seconds = (current_time/100) * SECONDS_PER_HOUR;
    seconds += (current_time%100) * SECONDS_PER_MINUTE;

    return seconds;
}
    
/** Checks the given time is valid or not **/
static BOOLEAN IsValidTime(ULONG current_time)
{
    BOOLEAN status          = TRUE;
    ULONG   time_hours      = current_time/100;
    ULONG   time_minutes    = current_time%100;

    if( (time_hours >= HOURS_PER_DAY) || (time_minutes >= MINUTES_PER_HOUR))
    {
        status = FALSE;
    }
   return status;
}

