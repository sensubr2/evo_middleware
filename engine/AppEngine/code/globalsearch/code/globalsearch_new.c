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
*  Task/Module Name    :  Engine interface for Global Search Module           *
*  File Name           :  globalsearch.c                                      *
*  Author              :  Abhoy Goyal                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Global Search Module         *
*                      :                                                      *
*                                                                             *
******************************************************************************/

/* Std includes */
#include "type.h"

#ifdef FEATURE_GLOBAL_SEARCH
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "locator.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apicontext.h"
#include "gsa_types.h"
#include "gsa_api.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#ifdef FEATURE_MEDIA_EXTENDER
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"
#endif /* #ifdef FEATURE_MEDIA_EXTENDER */

/* AppEngine specific headers */
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "appevent.h"
#include "transportstream.h"
#include "istorage.h"
#include "purchase.h"
#include "xtvsim.h"
#include "globalsearch.h"
#include "gsinternal.h"
#include "applog.h"


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_GLOBALSEARCH_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

extern GS_STATUS DPGLOBALSEARCH_Handler(_in_ ULONG event, _in_ void* payload);

/* Function pointers registered for Auto Complete/Search call backs.*/
static NotifySearchStatusHandler f_notify_search;

/***************************** EXTERNAL FUNCTIONS *******************************/
void ENGAPIGlobalSearchRegisterSearchHandler(_in_ NotifySearchStatusHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPIGlobalSearchRegisterSearchHandler: registered handler [%x]", handler));
    f_notify_search = handler;
    EPGE_EXIT_DBG(("ENGAPIGlobalSearchRegisterSearchHandler"));
}

/*******************************************************************************
               FUNCTIONS USED INTERNALLY WITH IN GLOBALSEARCH MODULE
*******************************************************************************/
GS_STATUS GLOBALSEARCH_GetNotificationHandler(_in_out_ NotifySearchStatusHandler *gs_handler)
{
    GS_STATUS status = GS_STATUS_NOT_OK;

    if (f_notify_search != NULL)
    {
        *gs_handler = f_notify_search;
        status = GS_STATUS_OK;
    }
    return status;
}

/*******************************************************************************
                  FUNCTIONS USED INTERNALLY IN APPENGINE MODULE
*******************************************************************************/
void GLOBALSEARCH_InitGlobals(void)
{
    EPGE_ENTRY_DBG(("GLOBALSEARCH_InitGlobals"));
    /*
    This piece of code is added to throw a compilation error,
    if EPGE_NV_MAX_SEARCH_STRING_LEN is defined in nvcfg.h, is not equal
    to macro EPGE_MAX_SEARCH_STRING_LEN defined in memcfg.h
    */
    #if EPGE_NV_MAX_SEARCH_STRING_LEN > 0
    #if !(EPGE_NV_MAX_SEARCH_STRING_LEN == EPGE_MAX_SEARCH_STRING_LEN)
        #error "EPGE_NV_MAX_SEARCH_STRING_LEN & EPGE_MAX_SEARCH_STRING_LEN should be equal"
    #endif
    #endif

    #if EPGE_NV_MAX_SEARCH_HISTORY_INFO > 0
    #if !(EPGE_NV_MAX_SEARCH_HISTORY_INFO == EPGE_MAX_SEARCH_HISTORY_INFO)
        #error "EPGE_NV_MAX_SEARCH_HISTORY_INFO & EPGE_MAX_SEARCH_HISTORY_INFO should be equal"
    #endif
    #endif

    #if EPGE_NV_MAX_LOCATOR_URI_LENGTH > 0
    #if !(EPGE_NV_MAX_LOCATOR_URI_LENGTH == MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)
        #error "EPGE_NV_MAX_LOCATOR_URI_LENGTH & MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN should be equal"
    #endif
    #endif

    f_notify_search = NULL;

   /* GSSEARCH_InitGlobals();
    GSAUTOCOMPLETE_InitGlobals();
    GSHISTORY_InitGlobals();*/

    EPGE_EXIT_DBG(("GLOBALSEARCH_InitGlobals"));
}

GS_STATUS GLOBALSEARCH_Handler(_in_ ULONG event, _in_ void* payload)
{
    AP_PL_GLOBALSEARCH_EVENT *search_payload = (AP_PL_GLOBALSEARCH_EVENT*)payload;
    GS_STATUS status = GS_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("GLOBALSEARCH_Handler"));

    if (search_payload != NULL)
    {
        EPGE_DBG(("GLOBALSEARCH_Handler: Search operation = %d ",
            search_payload->search_operation));

        /*if (GS_STATUS_OK == GSAUTOCOMPLETE_Handler(event, payload))
        {
            EPGE_DBG(("GLOBALSEARCH_Handler : is AutoComplete Search update"));
        }
        else if (GS_STATUS_OK == GSSEARCH_Handler(event, payload))
        {
            EPGE_DBG(("GLOBALSEARCH_Handler : is Global Search update"));
        }
        else
        {
             EPGE_DBG(("GLOBALSEARCH_Handler : Unexpected Search Operation "));
        }*/
        status = DPGLOBALSEARCH_Handler(event, payload);
    }
    EPGE_EXIT_DBG(("GLOBALSEARCH_Handler"));

    return status;
}

#endif /* FEATURE_GLOBAL_SEARCH */

