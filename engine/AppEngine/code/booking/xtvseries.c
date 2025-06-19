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
*  Task/Module Name    :  Series Event Booking module                         *
*  File Name           :  XtvSeriesBook.c                                     *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Series Booking               *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.2  $$Author:   DipankarD  $$Date:   July 27 2007 11:43:20  $ *
*                                                                             *
******************************************************************************/

#include "type.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"
#include "xsignup.h"

#include "suppress.h"

/* Middle ware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apidbm.h"
#include "apiprov.h"
#include "api_srs.h"
#include "apicontext.h"
#include "locator.h"
#include "service_common.h"

/* Nvram Includes */
#include "memcfg.h"

/* *LPS headers*/
#include "lpsapi_common.h"
#include "lpsapi_signup.h"
#include "lpsapi_series.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "dvbsim.h"
#include "streamstate.h"
#include "xtvseries.h"
#ifdef FEATURE_AMS
#include "states.h"
#include "amsdata.h"
#endif
#include "remoteaction.h"
#include "remotesrsaction.h"
#include "appeng_mutex.h"

/*For Logger*/
#include "applog.h"


/* generalizing the debug macro for this file specific debug macro*/

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_XTVSERIES_DBG(params)
#else
    #define EPGE_DBG(params)

#endif

/******************************* static function declaration *******************/


/************************* Functions exposed to EpgEngine **********************/
XSTATUS ENGAPIXtvSeriesBookSeries(_in_ LOCATOR *xtv_event_locator,
    _out_ XSIGNUP_ID *signup_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;
#if defined (FEATURE_AMS) || defined (FEATURE_UPNP_MEDIASERVER)
    XTV_COLLECTION_INFO xtv_collection_info = {0};
    BOOLEAN is_signup_existing = TRUE;
#endif

    EPGE_ENTRY_DBG((" ENGAPIXtvSeriesBookSeries"));

    if ((xtv_event_locator == NULL) || (signup_id == NULL))
    {
        EPGE_ERROR_DBG(("ENGAPIXtvSeriesBookSeries [ Pre conditions fail ]"));
        return xstatus;
    }

    BOOKING_MODULE_LOCK;
#if defined (FEATURE_AMS) || defined (FEATURE_UPNP_MEDIASERVER)
    xtv_collection_info.collection_type = XTV_COLLECTION_TYPE_SERIES;
    is_signup_existing = LPS_API_XSignupIsEventPartOfCollection(xtv_event_locator,
                        &xtv_collection_info);
#endif

    xstatus = LPS_API_XSeriesBookSeries(xtv_event_locator, signup_id);
    BOOKING_MODULE_UNLOCK;

#ifdef FEATURE_AMS
    if ((XSTATUS_OK == xstatus) && (FALSE == is_signup_existing))
    {
        XTVSERIES_AMSLoggingForNewSignup(*signup_id);
    }
#endif

#ifdef FEATURE_UPNP_MEDIASERVER
    if ((XSTATUS_OK == xstatus) && (TRUE == is_signup_existing))
    {
        if (signup_id != ILLEGAL_XSIGNUP_ID)
        {
            REMOTESRSACTION_NotifySignupActions(*signup_id, SRS_NOTIFY_SIGNUPS_MODIFIED,
                XTV_COLLECTION_TYPE_SERIES);
        }
    }
#endif /* FEATURE_UPNP_MEDIASERVER */

    EPGE_EXIT_DBG((" ENGAPIXtvSeriesBookSeries[ Status = %d ]",xstatus));
    return xstatus;
}

XSTATUS ENGAPIXtvSeriesDeleteSeries(_in_ XSIGNUP_ID signup_id,
                                    _in_ XTV_EVENT_CANCEL_OPTION cancel_option)
{
    XSTATUS                     xstatus          = XSTATUS_ERROR;
#ifdef FEATURE_AMS
    STATUS                      status = ERROR;
    ULONG                       group_id = 0;
#endif

    EPGE_ENTRY_DBG(("ENGAPIXtvSeriesDeleteSeries"));
    BOOKING_MODULE_LOCK;
#ifdef FEATURE_AMS
    status = LPS_API_XSignupGetGroupIdFromSignupId(signup_id,
                XTV_COLLECTION_TYPE_SERIES, &group_id);

    EPGE_DBG(("ENGAPIXtvSeriesDeleteSeries: LPS_API_XSignupGetGroupIdFromSignupId group_id[%d]", group_id));
#endif
    xstatus = LPS_API_XSeriesDeleteSeries(signup_id, cancel_option);
    BOOKING_MODULE_UNLOCK;

#ifdef FEATURE_UPNP_MEDIASERVER
    if (XSTATUS_OK == xstatus)
    {
        REMOTESRSACTION_NotifySignupActions(signup_id, SRS_NOTIFY_SIGNUPS_REMOVED,
            XTV_COLLECTION_TYPE_SERIES);
    }
#endif /* FEATURE_UPNP_MEDIASERVER */

#ifdef FEATURE_AMS
    if (xstatus == XSTATUS_OK && status == OK)
    {
        XTVSERIES_AMSLoggingForDeleteSignup(group_id);
    }
#endif
    EPGE_EXIT_DBG((" ENGAPIXtvSeriesDeleteSeries Status = %d",xstatus));

    return xstatus;
}

XSTATUS ENGAPIXtvSeriesMergeEventToSignup (_in_ LOCATOR *xtv_evt_locator,
                                           _in_ XSIGNUP_ID signup_id)
{
    XSTATUS         xstatus                 = XSTATUS_ERROR;
#ifdef FEATURE_AMS
    BOOLEAN is_signup_existing = TRUE;
#endif

    EPGE_ENTRY_DBG((" ENGAPIXtvSeriesMergeEventToSignup"));

    if (xtv_evt_locator == NULL)
    {
        EPGE_ERROR_DBG(("ENGAPIXtvSeriesMergeEventToSignup [ Pre conditions fail ]"));
        return xstatus;
    }

#ifdef FEATURE_AMS
    /* If the signup id is illegal then the new signup will added in XSIGNUP DB
     * internall in LPS,
     * it should be notified to AMS else if it simple merge in existing signup
     * not required to notify to AMS
     */
    if (ILLEGAL_XSIGNUP_ID == signup_id)
    {
        is_signup_existing = FALSE;
    }
#endif

    BOOKING_MODULE_LOCK;
    xstatus = LPS_API_XSeriesMergeEventToSignup(xtv_evt_locator, &signup_id);
    BOOKING_MODULE_UNLOCK;

    if (XSTATUS_OK == xstatus)
    {
#ifdef FEATURE_UPNP_MEDIASERVER
        if (signup_id != ILLEGAL_XSIGNUP_ID)
        {
            REMOTESRSACTION_NotifySignupActions(signup_id, SRS_NOTIFY_SIGNUPS_MODIFIED,
                XTV_COLLECTION_TYPE_SERIES);
        }
#endif /* FEATURE_UPNP_MEDIASERVER */

#ifdef FEATURE_AMS
        /* New signup only updated with AMS */
        if(FALSE == is_signup_existing)
        {
            XTVSERIES_AMSLoggingForNewSignup(signup_id);
        }
#endif
        EPGE_DBG(("ENGAPIXtvSeriesMergeEventToSignup: Merging done"));
    }

    EPGE_DBG((" ENGAPIXtvSeriesMergeEventToSignup Status = %d",xstatus));
    EPGE_EXIT_DBG((" ENGAPIXtvSeriesMergeEventToSignup Exit"));
    return xstatus;
}

#ifdef FEATURE_AMS
STATUS XTVSERIES_AMSLoggingForNewSignup(XSIGNUP_ID signup_id)
{
    STATUS                      status = ERROR;
    AMS_DATA_BUCKET             data = {{0}};
    ULONG                       group_id = 0;

    if (ILLEGAL_XSIGNUP_ID != signup_id)
    {
        BOOKING_MODULE_LOCK;
        status = LPS_API_XSignupGetGroupIdFromSignupId(signup_id,
            XTV_COLLECTION_TYPE_SERIES, &group_id);
        BOOKING_MODULE_UNLOCK;

        data.ams_log_info.data_type = AMS_DATA_TYPE_RECORD_SETTING;
        data.ams_log_info.action_id = AMS_ACTION_ID_ADDED;

        data.data_set.booking.booking_type = AMS_EVENT_BOOKING_TYPE_SERIES;
        data.data_set.booking.prog_id = group_id;

        status = AMSDATA_MakePayloadAndLog(&data);
        EPGE_DBG(("ENGAPIXtvSeriesMergeEventToSignup: AMSDATA_MakePayloadAndLog Status[%d]",
                   status));
    }

    return status;
}

STATUS XTVSERIES_AMSLoggingForDeleteSignup(ULONG group_id)
{
    STATUS                      status = ERROR;
    AMS_DATA_BUCKET             data = {{0}};

    data.ams_log_info.data_type = AMS_DATA_TYPE_RECORD_SETTING;
    data.ams_log_info.action_id = AMS_ACTION_ID_DELETED;
    data.data_set.booking.booking_type = AMS_EVENT_BOOKING_TYPE_SERIES;
    data.data_set.booking.prog_id = group_id;
    status = AMSDATA_MakePayloadAndLog(&data);

    EPGE_DBG(("XTVSERIES_AMSLoggingForDeleteSignup:AMSDATA_MakePayloadAndLog status[%d]", status));

    return status;
}
#endif

