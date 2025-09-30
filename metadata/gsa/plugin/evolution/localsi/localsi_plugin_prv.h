/*****************************************************************************
*  Copyright (c) 2014  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : GSA
*  Task/Module Name   : LOCALSI Plug-in
*  File Name            : localsi_plugin_prv.h
*  Originated           :
*
*  Description      : Private header file to dvr_plugin
*
*
******************************************************************************/
#ifndef _LOCALSI_PLUGIN_PRV_H_
#define _LOCALSI_PLUGIN_PRV_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

/* CMCF includes */
#include "system_common.h"
#include "systemutil_thread.h"
#include "diag_log.h"
#include "systemutil_dlist.h"

/* project include files */
#include "xdebug_ng.h"
#include "xtvtypes.h"
#include "gsa.h"
#include "gsa_plugin.h"
#include "gsa_api.h"
#include "xporting.h"
#include "dbengine_api.h"
#include "xtv1_037.h"
#include "pcdbif_ext.h"
#include "pcdbif.h"
#include "type.h"
#include "apitype.h"
#include "apirtc.h"
#include "apicdb.h"
#include "content_util.h"
#include "localsi_plugin_util.h"

#define LOCALSI_PLUGIN_MAX_AUTOCOMPLETE_SESSIONS (GSA_MAX_AUTOCOMPLETE_SESSIONS)
#define LOCALSI_PLUGIN_MAX_SEARCH_SESSIONS (GSA_MAX_SEARCH_SESSIONS)

typedef enum _GSA_SESSION_TYPE_
{
    GSA_SESSION_TYPE_INVALID,
    GSA_SESSION_TYPE_SEARCH,
    GSA_SESSION_TYPE_AUTOCOMP,
    GSA_SESSION_TYPE_RETRIEVE_ASYNC,
    GSA_SESSION_TYPE_LAST_VALUE
}GSA_SESSION_TYPE;

typedef enum _LOCALSI_PLUGIN_AC_STATE
{
    LOCALSI_PLUGIN_AC_STATE_INVALID,
    LOCALSI_PLUGIN_AC_STATE_CREATED,
    LOCALSI_PLUGIN_AC_STATE_STARTED,
    LOCALSI_PLUGIN_AC_STATE_START_COMPLETED,
    LOCALSI_PLUGIN_AC_STATE_STOPPED,
    LOCALSI_PLUGIN_AC_STATE_DESTROYED,
    LOCALSI_PLUGIN_AC_STATE_FAILED
}LOCALSI_PLUGIN_AC_STATE;

typedef enum _LOCALSI_PLUGIN_SEARCH_STATE
{
    LOCALSI_PLUGIN_SEARCH_STATE_INVALID,
    LOCALSI_PLUGIN_SEARCH_STATE_STARTED,
    LOCALSI_PLUGIN_SEARCH_STATE_STOPPED,
    LOCALSI_PLUGIN_SEARCH_STATE_COMPLETED,
     LOCALSI_PLUGIN_SEARCH_STATE_FAILED
 }LOCALSI_PLUGIN_SEARCH_STATE;

typedef struct _GSA_AUTOCOMPLETE_CTX_DATA_
{
    ULONG                  numOfResults;
}GSA_AUTOCOMPLETE_CTX_DATA;

typedef struct _LOCALSI_USER_CTX_
{
    GSA_PLUGIN_USER_CTX gsaUserCtx;
    GSA_SESSION_TYPE eSessionType;
    void* pfnSearchCbk;
    void* pAdditionalData;
}LOCALSI_USER_CTX;

typedef struct _GSA_CDB_SEARCH_RESULTS_
{
    CDB_SEARCH_RESULT *search_result_list;
}GSA_CDB_SEARCH_RESULT;

typedef struct _LOCALSI_PLUGIN_AUTOCOMPLETE_SESSION
{
    bool in_use;
    GSA_PARAMETER_BAG criteria_bag;
    GSA_PLUGIN_AUTOCOMPLETE_HANDLE session_handle;
    LOCALSI_PLUGIN_AC_STATE state;
    TAG cdb_request_handle;
    ULONG num_of_results;
    GSA_PLUGIN_USER_CTX user_ctxt;
    GSA_PLUGIN_CB_AUTOCOMPLETE_NOTIFY_RESULTS_FN ac_status_notify_cb;
    SYSTEMSTRING_Handle ac_string;
}LOCALSI_PLUGIN_AUTOCOMPLETE_SESSION;

typedef struct _LOCALSI_PLUGIN_SEARCH_SESSION
{
    bool in_use;
    GSA_PLUGIN_SEARCH_HANDLE session_handle;
    LOCALSI_PLUGIN_SEARCH_STATE state;
    TAG cdb_request_handle;
    GSA_PARAMETER_BAG criteria_bag;
    GSA_PLUGIN_CB_SEARCH_STATUS_NOTIFY_FN status_notify_cb;
    GSA_PLUGIN_USER_CTX user_ctxt;
}LOCALSI_PLUGIN_SEARCH_SESSION;

/*****************************************************************************\
  \Plugin Utility Functions
\*****************************************************************************/
STATUS LOCALSI_PLUGIN_Prv_Get_Results(ULONG search_handle,
                                                  CDB_SEARCH_RESULT* search_result,
                                                  ULONG* num_of_elements,
                                                  GSA_RESULT_SYSTEM_DLIST result_list,
                                                  GSA_SESSION_TYPE session_type,
                                                  void* ctx_data);

STATUS LOCALSI_PLUGIN_Prv_Retrieve_Results(ULONG search_handle,
                                                   ULONG retrieval_index,
                                                   ULONG *num_of_elements,
                                                   GSA_RESULT_SYSTEM_DLIST* result_list,
                                                   GSA_SESSION_TYPE session_type,
                                                   void* ctx_data);

STATUS LOCALSI_PLUGIN_Prv_ValidateStringField(GSA_SEARCH_CONFIGURATIONS* search_config);

STATUS LOCALSI_PLUGIN_Prv_ValidateGsaSearchConfig(GSA_SEARCH_CONFIGURATIONS* search_config,
                                                   UBYTE** search_string);

STATUS LOCALSI_PLUGIN_Prv_InitialiseSearchListCache(GSA_CDB_SEARCH_RESULT *search_results,
                                                   ULONG *num_of_elements);

STATUS LOCALSI_PLUGIN_Prv_RetrieveSearchResultInfo(ULONG search_handle,
                                                   GSA_RESULT_ELEM** gsa_result_element,
                                                   CDB_SEARCH_RESULT* search_result);

STATUS LOCALSI_PLUGIN_Prv_RetrieveAutoCompResultInfo(ULONG search_handle,
                                                   GSA_AUTOCOMPLETE_RESULT_ELEMENT**  auto_comp_res_element,
                                                   CDB_SEARCH_RESULT* search_result,
                                                   GSA_AUTOCOMPLETE_CTX_DATA*         ctx_data);

void LOCALSI_PLUGIN_Prv_GetFreeAutocompleteSession(LOCALSI_PLUGIN_AUTOCOMPLETE_SESSION **p_autcomplete_session);

ULONG LOCALSI_PLUGIN_Prv_GenerateSessionHandle(void);

LOCALSI_PLUGIN_AUTOCOMPLETE_SESSION *LOCALSI_PLUGIN_Prv_GetAutocompleteSessionDetails(
                                                    GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle);

LOCALSI_PLUGIN_AUTOCOMPLETE_SESSION *LOCALSI_PLUGIN_Prv_GetAutocompleteSessByReqHandle(ULONG request_handle);

GSA_API_STATUS LOCALSI_PLUGIN_Prv_GetSearchConfiguration(GSA_PARAMETER_BAG_PARAMETER* config_parambag, GSA_SEARCH_CONFIGURATIONS *search_configuration, GSA_PARAMETER_BAG criteria_bag);

GSA_API_STATUS LOCALSI_PLUGIN_Prv_GetAutoCompleteConfiguration( GSA_PARAMETER_BAG_PARAMETER* config_parambag, GSA_AUTOCOMPLETE_CONFIGURATIONS *auto_complete_configuration, GSA_PARAMETER_BAG criteria_bag);

STATUS LOCALSI_PLUGIN_InvokeCDBAutocomplete(LOCALSI_PLUGIN_AUTOCOMPLETE_SESSION *p_autocomplete_session,
                                                            BOOLEAN api_context);


STATUS LOCALSI_PLUGIN_InvokeCDBSearch(LOCALSI_PLUGIN_SEARCH_SESSION *p_search_session,
                                                  BOOLEAN api_context);

void LOCALSI_PLUGIN_Prv_GetFreeSearchSession(LOCALSI_PLUGIN_SEARCH_SESSION **p_search_session);

LOCALSI_PLUGIN_SEARCH_SESSION *LOCALSI_PLUGIN_Prv_GetSearchSessionDetails(
                                                        GSA_PLUGIN_SEARCH_HANDLE search_handle);

LOCALSI_PLUGIN_SEARCH_SESSION *LOCALSI_PLUGIN_Prv_GetSearchSessByReqHandle(ULONG request_handle);

STATUS LOCALSI_PLUGIN_AddSessionToCDBWaitList(void *session_handle,
                                                         GSA_SESSION_TYPE session_type);

void LOCALSI_PLUGIN_RemoveSessionFromCDBWaitList(void *session_handle);

void LOCALSI_PLUGIN_UpdateCDBWaitList(void);

#ifdef ENABLE_MHSI_SUPPORT

BOOLEAN LOCALSI_PLUGIN_IsCDBSearchSessionInUse(void);

BOOLEAN LOCALSI_PLUGIN_IsCDBAutoCompleteSessionInUse(void);
#else

BOOLEAN LOCALSI_PLUGIN_IsCDBSessionInUse(void);

#endif

#endif /*_LOCALSI_PLUGIN_PRV_H_*/



