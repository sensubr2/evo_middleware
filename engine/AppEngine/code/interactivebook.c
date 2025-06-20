/******************************************************************************
*           Copyright (c) 2014       :Cisco                                   *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  interactive service  Booking module                 *
*  File Name           :  interactivebook.c                                   *
*  Author              :  Sunil H                                             *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  to deal with  interactive  booking                  *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
******************************************************************************/

#include <stdio.h>

#ifdef FEATURE_IXTV
#include "type.h"
#include "device.h"

#include "xtv1_037.h"

#include "apitype.h"
#include "apievent.h"
#include "api_upnp.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apidev.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apigui.h"
#include "apiprov.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "service_common.h"

/* LPS Header files */
#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "remotebookhelper.h"

/* AppEngine */
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtveim.h"
#include "xtvcontrol.h"
#include "stream.h"
#include "streamstate.h"
#include "parental.h"
#include "videoguard.h"
#include "applog.h"
#include "interactivebook.h"


#if (defined _DEBUG  || defined WIN32)
 #define EPGE_DBG(params) EPGE_INTERACIVEBOOK_DBG(params)
#else
 #define EPGE_DBG(params)
#endif

/***************Static API declarations*******************/

static BOOLEAN IsBookingAllowed(_in_ LOCATOR *event_locator,
                                _in_ REMOTE_BOOKING_INFO *rem_book_info,
                                _out_ REMOTE_BOOKING_STATUS *rem_book_status);

static BOOLEAN IsInteractiveBookingAllowed(_in_ LOCATOR *event_locator , 
                                           _in_ XTV_EVENT_BOOKING_OPTION *booking_option, 
                                           _out_ REMOTE_BOOKING_STATUS *rem_book_status);

static BOOLEAN IsRecordableService(_in_ LOCATOR *service_locator);

static BOOLEAN IsServiceInViewerBouqet(_in_ LOCATOR *service_locator);


/***************API definitions************************************************/

STATUS ENGAPIINTERACTIVEBOOKEventBooking(_in_ XTV_BOOKABLE_EVENT *bookable_event,
                                         _in_ XTV_EVENT_BOOKING_OPTION *booking_option,
                                         _out_ LOCATOR *booked_xtv_event_loc,
                                         _out_ XTV_BOOKING_STATUS *booking_state)
{
    XSTATUS xstatus  = XSTATUS_ERROR ;
    BOOLEAN is_booking_allowed = TRUE;
    UBYTE srv_title[MAX_DVB_TITLE + 1] = {0};
    XTV_BOOKING_TYPE  original_booking_type = XTV_BOOKING_TYPE_UNKNOWN;
    REMOTE_BOOKING_STATUS rem_book_status = REMOTE_BOOKING_STATUS_OK;

    if ((bookable_event != NULL) && (booking_option != NULL) && (booked_xtv_event_loc != NULL) && (booking_state != NULL))
    {
        /* setting default values */
        booking_option->event_booking_priority = CLIENT_GetUserExplicitEventBookingPriority();
        booking_option->event_disk_partition_type = USER_PARTITION;				/*  USER_PARTITION */
        booking_option->event_disk_store_type = XTV_EVENT_DISK_STORING_TYPE_NONE; /* XTV_EVENT_DISK_STORING_TYPE_NONE */

        bookable_event->ext_service_info.title = srv_title;
        bookable_event->ext_service_info.title_length = MAX_DVB_TITLE;

        is_booking_allowed = IsInteractiveBookingAllowed(booked_xtv_event_loc, booking_option, &rem_book_status);

        if (is_booking_allowed == TRUE)
        {
            xstatus = ENGAPIXtvEimBookEvent(bookable_event, booking_option,
                booked_xtv_event_loc, booking_state, &original_booking_type);
        }
        else
        {
            if (rem_book_status == REMOTE_BOOKING_STATUS_XTV_NOT_SUPPORTED)
            {
                *booking_state = XTV_BOOKING_STATUS_XTV_NOT_SUPPORTED;
            }
            else if (rem_book_status == REMOTE_BOOKING_STATUS_CARD_NOT_INSERTED)
            {
                *booking_state = XTV_BOOKING_STATUS_CARD_NOT_INSERTED;
            }
        }
		EPGE_DBG(("ENGAPIINTERACTIVEBOOKEventBooking:[xstatus =%d] :: [booking_state:=%d] ", xstatus,*booking_state));
    }
   
   return xstatus;
}

static BOOLEAN IsInteractiveBookingAllowed(_in_ LOCATOR *event_locator , 
                                           _in_ XTV_EVENT_BOOKING_OPTION *booking_option, 
                                           _out_ REMOTE_BOOKING_STATUS *rem_book_status)
{
    BOOLEAN is_booking_allowed= TRUE;
    REMOTE_BOOKING_INFO rem_book_info = {0};

    rem_book_info.booking_option = booking_option;
    is_booking_allowed = IsBookingAllowed(event_locator,&rem_book_info,rem_book_status);
    EPGE_DBG(("IsInteractiveBookingAllowed:[is_booking_allowed =%d] & rem_book_status %d ", is_booking_allowed, *rem_book_status));
    
    return is_booking_allowed;
}


static  BOOLEAN IsBookingAllowed(_in_ LOCATOR *event_locator,
                                 _in_ REMOTE_BOOKING_INFO *rem_book_info, 
                                 _out_ REMOTE_BOOKING_STATUS *rem_book_status)
{
    LOCATOR xtv_event_locator = {0};
    LOCATOR service_locator = {0};
    REMOTE_BOOKING_STATUS reason_to_failure = REMOTE_BOOKING_STATUS_OK;
    XTV_BOOKING_TYPE xtv_booking_type = XTV_BOOKING_TYPE_UNKNOWN;
    XTV_BOOKING_TYPE existing_booking_type = XTV_BOOKING_TYPE_UNKNOWN;
    BOOLEAN is_booking_allowed = FALSE;
    UBYTE card_status = CA_CARD_REMOVED;

    service_locator.loc.srv_ref.service_id = event_locator->loc.evt_ref.service_id;
    service_locator.loc.srv_ref.transport_stream_id = event_locator->loc.evt_ref.transport_stream_id;
    service_locator.loc.srv_ref.original_network_id = event_locator->loc.evt_ref.original_network_id;
    service_locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;

    if ((REMOTE_BOOKING_STATUS_OK == reason_to_failure) 
        && ((TRUE != IsServiceInViewerBouqet(&service_locator)) 
        || (TRUE != STREAMSTATE_IsTuningAllowedOnGivenService(&service_locator))))
    {
        reason_to_failure = REMOTE_BOOKING_STATUS_SERVICE_NOTINVIEW;
    }
    
    /* PIN entry is required when the event is already booked and it is locked,
    * if it is not resolved before booking request then that request is rejected
    *
    */
    if (REMOTE_BOOKING_STATUS_OK == reason_to_failure)
    {
        xtv_booking_type = rem_book_info->booking_option->event_booking_type;

        /* Second param (event Start Time) is 0 bcz internally it is calculated */
        LPS_API_IsEventBooked(event_locator, 0, &existing_booking_type);
       

        /* Only the conversion of Record to reminder requires Unlock */
        if (((XTV_BOOKING_TYPE_SCHEDULE_RECORD == existing_booking_type) ||
        (XTV_BOOKING_TYPE_SERIES == existing_booking_type) ||
        (XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD == existing_booking_type))&&
        ((XTV_BOOKING_TYPE_SCHEDULE_REMIND == rem_book_info->booking_option->event_booking_type)||
        (XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND == rem_book_info->booking_option->event_booking_type)))
        {
            /* If the xtv event is not unlocked before conversion of reminder to record
            * then the request is rejected
            */
            if (XSTATUS_OK == LPS_API_GetXtvLocatorFromDvbLocator(event_locator,
            XTV_EVENT_FILTER_TYPE_CURRENT_FUTURE_RECORD, &xtv_event_locator))
            {
                if (XTRUE == LPS_API_IsEventLocked(&xtv_event_locator))
                {
                    reason_to_failure = REMOTE_BOOKING_STATUS_PIN_ENTRY_REQUIRED;
                }
            }
        }
    }

    if (REMOTE_BOOKING_STATUS_OK == reason_to_failure)
    {
        /* If it is a recording request, needs to check the
        * 1. card insertion
        * 2. XTV support
        * before doing the booking in XTV Catalog
        *
        */
        if ((XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD == xtv_booking_type)
        || (XTV_BOOKING_TYPE_SERIES == xtv_booking_type)
        || (XTV_BOOKING_TYPE_MANUAL_RECORD == xtv_booking_type)
        || (XTV_BOOKING_TYPE_SCHEDULE_RECORD == xtv_booking_type))
        {
            ENGAPIVideoguardGetCardStatus(&card_status);
            EPGE_DBG((" IsBookingAllowed Card status -->  [ %d] ",card_status));
            if (CA_CARD_READY == card_status)
            {
                if ((TRUE == IsRecordableService(&service_locator))
                &&(TRUE == ENGAPIVideoguardIsXtvSupported()))
                {
                    is_booking_allowed = TRUE;
                }
                else
                {
                    reason_to_failure = REMOTE_BOOKING_STATUS_XTV_NOT_SUPPORTED;
                }
            }
            else
            {
                reason_to_failure = REMOTE_BOOKING_STATUS_CARD_NOT_INSERTED;
            }
        }
        else
        {
            is_booking_allowed = TRUE;
        }
    }

   *rem_book_status = reason_to_failure;
    EPGE_DBG(("IsBookingAllowed:[is_booking_allowed =%d]", is_booking_allowed));
    return is_booking_allowed;
}

static BOOLEAN IsRecordableService(_in_ LOCATOR *service_locator)
{
    BOOLEAN is_recordable_service = TRUE;
    UBYTE epg_info[RECORD_REPLAY_DESC_LEN]  = {0};
    USHORT info_buffer_length = RECORD_REPLAY_DESC_LEN;
    STATUS status = ERROR;

    status = ENGAPIDvbSimGetPrivateEPGInfoBits(service_locator,
    RECORD_REPLAY_DESC, epg_info, &info_buffer_length);

    if ((status == OK) && ((epg_info[0] & NON_RECORDABLE_MASK) == NON_RECORDABLE_MASK))
    {
        is_recordable_service = FALSE;
    }
    EPGE_DBG(("IsRecordableService:[is_recordable_service =%d]", is_recordable_service));
    return is_recordable_service;
}

static BOOLEAN IsServiceInViewerBouqet(_in_ LOCATOR *service_locator)
{
    BOOLEAN service_found = FALSE;
    USHORT service_index = 0;

    DVBSIM_CheckIfServRefIsInTable(service_locator, &service_found, &service_index);
    EPGE_DBG(("IsServiceInViewerBouqet[ service_found = %d]", service_found ));

    return service_found;
}

#endif /*FEATURE_IXTV*/

