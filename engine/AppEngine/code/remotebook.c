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
*  Task/Module Name    :  Remote Booking Module                   *
*  File Name           :  remotebook                                          *
*  Author              :  Aditya Agarwal                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with XTV PVR Event                *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   0.00.0.00  $$Author:        $$Date:   Apr 28 2008 14:26:02  $ *
*                                                                             *
******************************************************************************/

#include "type.h"

#ifdef FEATURE_REMOTE_BOOKING
#include "string.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "apimodem.h"
#include "apidev.h"
#include "apidld.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine specific headers */
#include "cfg.h"
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "transportstream.h"
#include "istorage.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "xtvcontrol.h"
#include "system.h"
#include "stream.h"
#include "data2ird.h"
#include "remoteaction.h"
#include "remotebook.h"
#ifdef FEATURE_USB_XTVLITE
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#endif
#include "onsim.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "context.h"
#include "clientdef.h"
/*LPS*/
#include "lpsapi_util.h"
/* For Logging */
#include "applog.h"

/* generalizing the debug macro for this file specific debug macro*/

#if (defined _DEBUG || defined WIN32)
 #define EPGE_DBG(params) EPGE_REMOTEBOOK_DBG(params)
#else
 #define EPGE_DBG(params)
#endif

/*******************************************************************************************
                                STATIC FUNCTIONS
 *****************************************************************************************/

/*****************************************************************************************/

/* REMOTEBOOK_ProcessRemoteBooking will initiate the remote booking, and this
   is initiated through Data2IRD_Handler, for action type REMOTE_BOOKING */

STATUS REMOTEBOOK_ProcessRemoteBooking(_in_ UBYTE *payload)
{
    REMOTE_BOOKING_MESSAGE rem_book_msg = {0};
    UBYTE event_title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1] = {0};
    STATUS status =  ERROR;
    BOOLEAN duplicate = FALSE;
#ifdef FEATURE_EPGE_INTERNAL_REMOTE_ACTION_SUPPORT
    REMOTE_ACTION_PAYLOAD *pdl_evt_payload = NULL;
#endif

    EPGE_ENTRY_DBG((" REMOTEBOOK_ProcessRemoteBooking "));

    rem_book_msg.cmd_payload.si_locator.title = event_title;
    status = LPS_API_REMOTEBOOK_ParsePayload(payload, &rem_book_msg, &duplicate);

    /* If EMM is succesfully parsed*/
    if ((OK == status) && (FALSE == duplicate))
    {
        switch (rem_book_msg.cmd_syntax)
        {
            case REMOTE_BOOK_SI_LOCATOR:
#ifndef FEATURE_UNIFIED_PLANNER_SUPPORT
                status = LPS_API_REMOTEBOOK_BookEvent(&rem_book_msg);
                EPGE_DBG((" LPS_API_REMOTEBOOK_BookEvent [status = %d] ", status));
#else
/*EMM based SI event booking are handled in PPM if feature PPM is on */
                EPGE_DBG((" Remote Booking EMM REMOTE_BOOK_SI_LOCATOR not "
                            "handled in App task if PPM is on"));
#endif
                break;
            case REMOTE_BOOK_IP_LOCATOR:
#ifdef FEATURE_EPGE_INTERNAL_REMOTE_ACTION_SUPPORT
                    /* CQ#2245736 : Action Type made as "REMOTE_ACTION_PDL_EVENT_BOOKING",
                    since only this action type is supported in EPG for this source. */
                    pdl_evt_payload = (REMOTE_ACTION_PAYLOAD *)APIMalloc(sizeof(REMOTE_ACTION_PAYLOAD));
                    if(pdl_evt_payload !=NULL)
                    {
                        /* Clear the payload before filling */
                        memset(pdl_evt_payload,0,sizeof(REMOTE_ACTION_PAYLOAD));
                        pdl_evt_payload->action_type = REMOTE_ACTION_PDL_EVENT_BOOKING;
                        pdl_evt_payload->source = REMOTE_ACTION_SOURCE_EMMG;
                        pdl_evt_payload->handle = rem_book_msg.cmd_id;
                        pdl_evt_payload->data.remote_pdl_params.locator.loc.ip_evt_loc = rem_book_msg.cmd_payload.ip_locator;
                        REMOTEACTION_SetPayload(pdl_evt_payload, rem_book_msg.cmd_expiry_date);
                        APIFree(pdl_evt_payload);
                        pdl_evt_payload = NULL;
                    }
                    status = OK;
#endif
                break;

            default:
                EPGE_ERROR_DBG((" RemoteBook_ProcessRemoteBooking unknown request"));
        }
    }
    else
    {
        EPGE_ERROR_DBG((" Duplicate / Invalid Remote Booking Request.... Ignoring the EMM "));
    }

    EPGE_DBG((" RemoteBook_ProcessRemoteBooking status = %d ",status));
    EPGE_EXIT_DBG((" REMOTEBOOK_ProcessRemoteBooking "));

    return status;
}

#endif /* FEATURE_REMOTE_BOOKING */

