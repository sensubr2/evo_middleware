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
*  Project Name        :  VMEngine                                            *
*  Task/Module Name    :  Native part of GlobalSearch Module                  *
*  File Name           :  natglobalsearch.c                                   *
*  Author              :  Abhoy Goyal                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Global Search                *
*                      :                                                      *
*                                                                             *
******************************************************************************/

/* System common headers */
#include <string.h>
#include "type.h"

#ifdef FEATURE_GLOBAL_SEARCH
/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apievent.h"
#include "apierror.h"
#include "apisienq.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "apiprov.h"
#include "locator.h"

/* Nvram Includes */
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

/* GSA specific includes*/
#include "gsa_api.h"
#ifdef FEATURE_PPVR_SUPPORT
#include "gs_common.h"
#endif

/*Interactive Header Includes*/
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "storage.h"
#include "globalsearch.h"
#include "applog.h"
#include "cmc_util.h"
#include "xtvsignup.h"

/* VMEngine specific headers */
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#endif
#include "nds_comm.h"
#include "jni.h"
#include "com_nds.h"
#include "natlocator.h"
#include "natpersistentstore.h"
#include "natutil.h"
#include "natsi.h"
#include "natxtvsi.h"
#include "natglobalsearch.h"
#include "natbmail.h"
#include "natsystemutil.h"
#include "natdata.h"
#include "nat.h"
#include "natcontent.h"
#ifdef FEATURE_MEDIA_EXTENDER
#include "natdlna.h"
#endif /* #ifdef FEATURE_MEDIA_EXTENDER */
#include "natdvbstringutil.h"

/* MSP Headers */
/*without this define basictypes.h is redefining ULONG, UBYTE, etc., which results in error*/
#define MW_CORE
#include "msptypes.h"
#include "list.h"

/* VWS Includes */
#include "vws_mem.h"

#include "session.h"
#include "dp_mem.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_NATGLOBALSEARCH_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/**********************************Local Macros*******************************************/
/* Macro for Asset_id Length */
#define ASSET_ID_LENGTH             (4)

/* Macro for Hexadecimal base value */
#define HEXA_BASE                   (16)

/* Macro for number of bits in Nibble */
#define BITS_IN_A_NIBBLE            (4)

/* Macro for decimal base value */
#define DECIMAL_BASE                (10)

/* Macro to compute the event genre info from Main genre and sub genre */
#define COMPUTE_GENRE(main_genre, sub_genre) (((main_genre & 0x0F) << BITS_IN_A_NIBBLE) | (sub_genre & 0x0F))

/**
 * Macro to check whether the event 'attrib' is set or not
 *.currently used for checking is event part of active series or not'GSA_RESULT_ATTRIB_SERIES'
 */
#define IS_RESULT_ATTRIB_SET(evt_trib, attrib) (((evt_trib & attrib) == attrib) ? 1 : 0)


/*****************************************************************************************/

typedef struct _GS_PROVIDER_LIST_ENTRY
{
    ULONG session_handle;
    jobject search_obj;
    jobject search_status_handler;
    NAT_METHOD notify_status_methp;
    NatEnv *cb_env;
    struct _GS_PROVIDER_LIST_ENTRY *next;
} GS_PROVIDER_LIST_ENTRY;

/*************************** Static Variables. ********************************/
/* This list will manage all the auto complete search sessions. */
static GS_PROVIDER_LIST_ENTRY *f_ac_handlers_head = NULL;
/* This list will manage all the global search sessions. */
static GS_PROVIDER_LIST_ENTRY *f_search_handlers_head = NULL;
/*This manges the search results*/
static DP_SEARCH_RESULT_ELEM f_search_result_array[SYSTEM_MAX_NUM_DVB_EVENT_CACHE];

/****************************** Static Functions ******************************/

static GS_STATUS SetAutoCompleteNotificationCallback(_in_ NatEnv *env,
    _in_ jobject jAutoCompleteSearch);

static GS_STATUS SetSearchNotificationCallback(_in_ NatEnv *env, _in_ jobject jSearchObj);

static GS_PROVIDER_LIST_ENTRY* GetSearchNotificationHandlerEntry(_in_ ULONG session_handle,
    _in_ GS_PROVIDER_LIST_ENTRY **handlers_head);

static void RemoveSearchHandlerEntry(_in_ ULONG session_handle,
    _in_ GS_PROVIDER_LIST_ENTRY **handlers_head);

static void RemoveSearchHandlerList(void);

static STATUS NotifyJava_GlobalSearchStatus(_in_ SEARCH_STATUS status, _in_ ULONG session_handle,
    _in_ SEARCH_TYPE search_type);

static GS_STATUS DeSerializeAutoCompleteSearchFilter(NatEnv* env, jobject jAutoCompleteFilter,
    AUTOCOMPLETE_SEARCH_FILTER* ac_search_filter);

static GS_STATUS DeSerializeSortCriteria(_in_ NatEnv *env, _in_ jobjectArray jSortCriteria,
    _in_out_ GSA_SORT_CRITERIA_LIST *sort_criteria);

static GS_STATUS DeSerializeGlobalSearchFilter(_in_ NatEnv *env, _in_ jobject jGlobalSearchFilter,
    _in_out_ GLOBAL_SEARCH_FILTER *filter);

/* who ever calls this function need to call FreeStringArray to free
 the memory allocated inside */
static GS_STATUS DeSerializeStringArray(_in_ NatEnv *env, _in_ jobjectArray jParamArray,
    _out_ UBYTE ***params_array);

static void FreeStringArray(GLOBAL_SEARCH_FILTER *filter);

static void FreeFilterResource(_in_ GLOBAL_SEARCH_FILTER *filter);


static GS_STATUS PopulateJavaAutoCompleteResultObjectArray(_in_ NatEnv *env, _in_ USHORT list_size,
    _in_ DP_AUTOCOMPLETE_RESULT *ac_result_array, _in_out_ jobjectArray jAutoCompleteResultList);

static void SerialiseCollapsedResultInfo(_in_ NatEnv *env, _in_out_ jobject jCollapsedInfo,
    _in_ DP_COLLAPSED_RESULT_INFO *collapsed_result_info);

static void SerialiseResultAttributes(_in_ NatEnv *env, _in_out_ jlong *jResutAttr,
    _in_ DP_SEARCH_RESULT_ELEM *search_result_elem);

static STATUS SerialiseBroadcastSearchEvent(_in_ NatEnv *env, _in_out_ jobject jEventObj,
    _in_ DP_SEARCH_RESULT_ELEM *search_result);

static STATUS SerialiseRecordedSearchEvent(_in_ NatEnv *env, _in_out_ jobject jEventObj,
    _in_ DP_SEARCH_RESULT_ELEM *search_result);

static STATUS SerialiseAssetInfo(_in_ NatEnv *env, _in_out_ jobject jAssetInfoObj,
    _in_ DP_SEARCH_RESULT_ELEM *search_result);

static STATUS SerialiseOnDemandSearchEvent(_in_ NatEnv *env, _in_out_ jobject jEventObj,
    _in_ DP_SEARCH_RESULT_ELEM *search_result);

static STATUS SerialiseGroupContentSearchEvent(_in_ NatEnv *env, _in_out_ jobject jContentObj,
    _in_ DP_SEARCH_RESULT_ELEM *search_result);

static STATUS SerialiseSearchEvent(_in_ NatEnv *env, _in_out_ jobject jEventObj,
    _in_ DP_SEARCH_RESULT_ELEM *search_result);

static GS_STATUS PopulateJavaSearchResultObjectArray(_in_ NatEnv *env, _in_ USHORT list_size,
    _in_ DP_SEARCH_RESULT_ELEM *search_result_array, _in_out_ jobjectArray jGlobalSearchResultList);

static GS_STATUS SerialiseSearchHistory (_in_ NatEnv *env, _in_ jint jSize,
    _in_out_ jobjectArray jSearchHistoryArr, _in_ SEARCH_HISTORY_INFO *search_history);

static jstring GetGroupNameFromSearchResult(_in_ NatEnv *env,
    _in_ DP_SEARCH_RESULT_ELEM *search_result);

static void DeSerialiseDLNAFilterParam(_in_ NatEnv *env, _in_ jobject jDLNAFilterParam,
    _in_out_ GLOBAL_SEARCH_FILTER *filter);

static void DeSerialiseRecommendationFilterParam(_in_ NatEnv * env,_in_ jobject jRecsFilterParam,
    _in_out_ GLOBAL_SEARCH_FILTER * filter);

static GS_STATUS DeSerializeDVRFilter(_in_ NatEnv *env,
    _in_ jobjectArray jDVRFilters, _in_out_ GLOBAL_SEARCH_FILTER *filter);

static GS_STATUS DeSerializeACDVRFilter(_in_ NatEnv *env,
    _in_ jobjectArray jDVRFilters, _in_out_ AUTOCOMPLETE_SEARCH_FILTER *filter);


static GS_STATUS DeSerializeContentOriginFilters(_in_ NatEnv *env,
    _in_ jobjectArray jOriginFilters, _in_out_ CONTENT_ORIGIN_FILTER_LIST *origin_filter_list);

static GS_STATUS DeSerializeClassificationKeys(_in_ NatEnv *env,
    _in_ jobjectArray jClassificationKeys, _in_out_ GLOBAL_SEARCH_FILTER *filter);

static GS_STATUS DeSerialiseCollapsedInfo(_in_ NatEnv *env, _in_ jobject jCollapsedInfo,
    _in_out_ GLOBAL_SEARCH_FILTER *filter);

static void UpdateIPEventParentLocator(_in_ NatEnv *env, _in_out_ jobject jEventObj,
    _in_ DP_SEARCH_RESULT_ELEM *search_result);

static void UpdateXTVEventParentLocator(_in_ NatEnv *env, _in_out_ jobject jEventObj,
    _in_ DP_SEARCH_RESULT_ELEM *search_result);

static GS_STATUS PopulateJavaGridContentObjectArray(_in_ NatEnv *env, _in_ USHORT list_size,
    _in_ DP_SEARCH_RESULT_ELEM *search_result_array, _in_out_ jobjectArray jGridContentObjectList);
static void DeAllocateOnDemandHeapElement( _in_ DP_SEARCH_RESULT_ELEM *search_result);

#ifdef FEATURE_GSA_PURCHASE_HISTORY
static GS_STATUS DeSerialisePurchaseHistoryFilterParam(_in_ NatEnv *env, _in_ jobject jPurchaseHistoryFilterParam,
    _in_out_ GLOBAL_SEARCH_FILTER *filter);

static GS_STATUS DeSerialisePurchaseHistoryFilterData(_in_ NatEnv *env,_in_ jobject jFilterDataObject,
    _in_ PURCHASE_HISTORY_FILTER_TYPE filter_type, _out_ PURCHASE_HISTORY_SEARCH_FILTER* filter);
static STATUS SerialisePurchaseHistorySearchEvent(_in_ NatEnv *env, _in_out_ jobject jEventObj,
    _in_ DP_SEARCH_RESULT_ELEM *search_result);
#endif
static void UpdateDownloadEventParentLocator(_in_ NatEnv *env, _in_out_ jobject jEventObj,
    _in_ DP_SEARCH_RESULT_ELEM *search_result);

/*******************************************************************************/
void com_nds_core_epg_globalsearch_shutdown(void)
{
    RemoveSearchHandlerList();
    ENGAPIGlobalSearchRegisterSearchHandler(NULL);

    f_ac_handlers_head = NULL;
    f_search_handlers_head = NULL;

    ENGAPIGlobalSearchShutDown();
}

NATEXPORT jint NATCALL NATAUTOCOMPLETE_natStartSearch(_in_ NatEnv *env,
    _in_ jobject jAutoCompleteSessionObj, _in_ jstring jSearchString)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    UBYTE search_string[GSA_MAX_AUTOCOMPLETE_STRING_LENGTH + PREFIX_AND_TER_LEN] = {0};
    JNI_AUTOCOMPLETE_SEARCH_PROVIDER_REF jni_ac_search = NULLVAL;
    AUTOCOMPLETE_SEARCH_FILTER filter = {{0,},};
    ULONG session_handle = GSA_INVALID_HANDLE;
    BOOLEAN set_notification = FALSE;

    if ((env != NULL) && (jSearchString != 0) && (jAutoCompleteSessionObj != 0))
    {
        jni_ac_search = (JNI_AUTOCOMPLETE_SEARCH_PROVIDER_REF)NAT_GET_OBJREF(env, jAutoCompleteSessionObj);

        if (jni_ac_search != NULLVAL)
        {
            status =
                DeSerializeAutoCompleteSearchFilter(env,
                                                    NAT_GET_OBJECT(env, jni_ac_search, searchFilter,
                                                                   "Lcom/nds/epg/globalsearch/AutoCompleteSearchFilter;"),
                                                    &filter);
/* Problem           : The planner db of viasat is not stored in UTF8 but uses a DEFAULT_FORMAT
 * Temporary Fix     : converting the search string to DVBCUBYTEArray.
 * Solution          : default format is in DVB_UTF8_PRE, DVB_8859_EXT_PRE, DVB_LATIN5_PRE. if we want to search in
 * plannerdb the input search string cannot be passed in UTF8 since the data in planner db is not in UTF8
 * So the correct solution is to convert all the planner data into UTF8 format. This is a huge work.
 * we have another story in backlog to make the proper change.
 */
#ifdef PLANNER_SEARCH_TEMP_FIX_FOR_SPECIAL_CHAR
            if(filter.source == GSA_SEARCH_SOURCE_DVR)
            {
                JavaStringToDVBCUBYTEArray(env, jSearchString, search_string, GSA_MAX_AUTOCOMPLETE_STRING_LENGTH,
                                           ENGAPIXTVEIMGetDefaultVODAssetEncodingType());
            }
            else
            {
                JavaStringToUTF8ByteArray(env, jSearchString, search_string, GSA_MAX_AUTOCOMPLETE_STRING_LENGTH);
            }
#else
            JavaStringToUTF8ByteArray(env, jSearchString, search_string, GSA_MAX_AUTOCOMPLETE_STRING_LENGTH);
#endif
            if (status == GS_STATUS_OK)
            {
                session_handle = NAT_GET_CINT_FROM_LONG(env, jni_ac_search, sessionHandle);
                /* Check whether the session is already created or not. */
                if (session_handle == GSA_INVALID_HANDLE)
                {
                    /* New session*/
                    set_notification = TRUE;
                }

                /* Start the auto complete search. It will internally create the auto complete session if not
                   created already. */
                status = ENGAPIGlobalSearchAutoCompleteStart(&filter, search_string,
                    &session_handle);

                /* Update the session handle in JAVA object. */
                if ((status == GS_STATUS_OK) && (set_notification == TRUE))
                {
                    NAT_SET_LONG_FROM_CINT(env, jni_ac_search, sessionHandle, session_handle);
                    /* Update the object and the handle in the list and set the persistent flag. */
                    status = SetAutoCompleteNotificationCallback(env, jAutoCompleteSessionObj);
                    if (status != GS_STATUS_OK)
                    {
                        EPGE_ERROR_DBG(("NATAUTOCOMPLETE_natStartSearch: SetAutoCompleteNotificationCallback FAILED."));
                        /* Destroy session handle if unable to add it in the list. */
                        ENGAPIGlobalSearchAutoCompleteDestroy(session_handle);
                        /* AC search start failed so update sessionHandle as GSA_INVALID_HANDLE*/
                        session_handle = GSA_INVALID_HANDLE;
                        /* Refresh object referance */
                        jni_ac_search =
                            (JNI_AUTOCOMPLETE_SEARCH_PROVIDER_REF)NAT_GET_OBJREF(env, jAutoCompleteSessionObj);
                        if (jni_ac_search != NULLVAL)
                        {
                            NAT_SET_LONG_FROM_CINT(env, jni_ac_search, sessionHandle, session_handle);
                        }
                    }
                }
            }
        }
        else
        {
            EPGE_ERROR_DBG(("NATAUTOCOMPLETE_natStartSearch: NULL Obj"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("NATAUTOCOMPLETE_natStartSearch: Search String is NULL."));
    }

    /* free the memory allocated for locator */
    if (filter.locator)
    {
        DP_Free(filter.locator);
        filter.locator = NULL;
    }

    return (jint)status;
}

NATEXPORT jint NATCALL NATAUTOCOMPLETE_natDestroy(_in_ NatEnv *env,
    _in_ jobject jAutoCompleteSessionObj)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    JNI_AUTOCOMPLETE_SEARCH_PROVIDER_REF jni_ac_search = NULLVAL;

    if ((env != NULL) && (jAutoCompleteSessionObj != 0))
    {
        jni_ac_search = (JNI_AUTOCOMPLETE_SEARCH_PROVIDER_REF)NAT_GET_OBJREF(env, jAutoCompleteSessionObj);

        if ((jni_ac_search != NULLVAL))
        {
            status = ENGAPIGlobalSearchAutoCompleteDestroy(NAT_GET_CINT_FROM_LONG(env, jni_ac_search, sessionHandle));
            EPGE_DBG(("NATAUTOCOMPLETE_natDestroy: ENGAPIGlobalSearchAutoCompleteDestroy() returns status [%d]",
                status));
        }
    }

    return (jint)status;
}

NATEXPORT jstring NATCALL NATAUTOCOMPLETE_natGetSuggestionLetters(_in_ NatEnv *env,
    _in_ jobject jAutoCompleteProviderObj)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    JNI_AUTOCOMPLETE_SEARCH_PROVIDER_REF jni_ac_search = NULLVAL;
    SYSTEMSTRING_Handle sys_string = SYSTEMSTRING_NULL_HANDLE;
    jstring jTempString = 0;

    if ((env != NULL) && (jAutoCompleteProviderObj != 0))
    {
        jni_ac_search = (JNI_AUTOCOMPLETE_SEARCH_PROVIDER_REF)NAT_GET_OBJREF(env, jAutoCompleteProviderObj);

        if (jni_ac_search != NULLVAL)
        {
            status = ENGAPIGlobalSearchGetSuggestionLetters(NAT_GET_CINT_FROM_LONG(env, jni_ac_search, sessionHandle),
                &sys_string);
            EPGE_DBG(("NATAUTOCOMPLETE_natGetSuggestionLetters: ENGAPIGlobalSearchGetSuggestionLetters()"
                " returns status [%d] sys_string: [%x]", status, sys_string));

            if (status == GS_STATUS_OK)
            {
                /* Create Java String. */
                jTempString = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
                    sys_string);
            }
        }
    }

    return jTempString;
}

NATEXPORT jint NATCALL NATAUTOCOMPLETE_natStopSearch(_in_ NatEnv *env,
    _in_ jobject jAutoCompleteSessionObj)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    JNI_AUTOCOMPLETE_SEARCH_PROVIDER_REF jni_ac_search = NULLVAL;

    if ((env != NULL) && (jAutoCompleteSessionObj != 0))
    {
        jni_ac_search = (JNI_AUTOCOMPLETE_SEARCH_PROVIDER_REF)NAT_GET_OBJREF(env, jAutoCompleteSessionObj);

        if ((jni_ac_search != NULLVAL))
        {
            status = ENGAPIGlobalSearchAutoCompleteStop(NAT_GET_CINT_FROM_LONG(env, jni_ac_search, sessionHandle));
            EPGE_DBG(("NATAUTOCOMPLETE_natStopSearch: ENGAPIGlobalSearchAutoCompleteStop() returns status [%d]",
                status));
        }
    }

    return (jint)status;
}

NATEXPORT jint NATCALL NATAUTOCOMPLETE_natCreateAutoCompleteListCache(_in_ NatEnv *env,
    _in_ jclass thisClass, _in_ jlong jSessionHandle)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    jint jRet = JNI_ERROR;
    USHORT list_size = 0;

    status =  ENGAPIGlobalSearchGetAutoCompleteListSize((ULONG)NAT_GET_LONG_LO(jSessionHandle),
        &list_size);

    if (status == GS_STATUS_OK)
    {
        jRet = (jint)list_size;
    }

    return jRet;
}

NATEXPORT jint NATCALL NATAUTOCOMPLETE_natFillAutoCompleteListCache(_in_ NatEnv *env,
    _in_ jclass thisClass, _in_ jlong jSessionHandle,
    _in_out_ jobjectArray jAutoCompleteResultList, _in_ jint jSize)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    jint jRet = JNI_ERROR;
    DP_AUTOCOMPLETE_RESULT *ac_result_array = NULL;

    if ((jSize > 0) && (jAutoCompleteResultList != 0))
    {
        ac_result_array = (DP_AUTOCOMPLETE_RESULT *)DP_Malloc(jSize * (sizeof(DP_AUTOCOMPLETE_RESULT)));

        if (ac_result_array != NULL)
        {
            memset(ac_result_array, 0, (jSize * (sizeof(DP_AUTOCOMPLETE_RESULT))));

            status = ENGAPIGlobalSearchGetAutoCompleteResultList((ULONG)NAT_GET_LONG_LO(jSessionHandle),
                            ac_result_array, (ULONG)jSize);

            if (status == GS_STATUS_OK)
            {
                status = PopulateJavaAutoCompleteResultObjectArray(env, (USHORT)jSize,
                    ac_result_array, jAutoCompleteResultList);
            }

            /* Destroy the Auto complete result cache list. */
            ENGAPIGlobalSearchDestroyAutoCompleteResultListCache((ULONG)NAT_GET_LONG_LO(jSessionHandle));

            DP_Free(ac_result_array);

            if (status == GS_STATUS_OK)
                jRet = (jint)JNI_OK;
        }
    }

    return jRet;
}

NATEXPORT jint NATCALL NATGLOBALSEARCH_natMultiSearchStart(_in_ NatEnv *env,
    _in_out_ jobject jGlobalSearchObj)
{
    jint jRet = JNI_ERROR;

    return jRet;
}

NATEXPORT jint NATCALL NATGLOBALSEARCH_natMultiSearchStop(_in_ NatEnv *env,
    _in_ jobject jGlobalSearchObj)
{
    jint jRet = JNI_ERROR;

    return jRet;
}

NATEXPORT jint NATCALL NATGLOBALSEARCH_natMultiSearchClose(_in_ NatEnv *env,
    _in_ jobject jGlobalSearchObj)
{
    jint jRet = JNI_ERROR;

    return jRet;
}

NATEXPORT jint NATCALL NATGLOBALSEARCH_natMultiSearchGetSessionHandles(_in_ NatEnv *env,
    _in_out_ jobject jGlobalSearchObj, _out_ jlongArray jsessionHandles)
{
    jint jRet = JNI_ERROR;

    return jRet;
}

NATEXPORT jint NATCALL NATGLOBALSEARCH_natSetSearchListener(_in_ NatEnv *env,
    _in_ jobject jGlobalSearchObj)
{
    jint jRet = JNI_ERROR;

    return jRet;
}

NATEXPORT jint NATCALL NATGLOBALSEARCH_natSearchStart(_in_ NatEnv *env,
    _in_out_ jobject jGlobalSearchObj)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    ULONG search_handle = GSA_INVALID_HANDLE;
    GLOBAL_SEARCH_FILTER global_search_filter = {{0,},};
    JNI_GLOBAL_SEARCH_PROVIDER_REF jni_global_search = NULLVAL;
    GSA_SORT_CRITERIA_LIST sort_criteria = {{{0},},};

    if ((env != NULL) && (jGlobalSearchObj != 0))
    {
        memset(&global_search_filter, 0, sizeof(GLOBAL_SEARCH_FILTER));
        jni_global_search = (JNI_GLOBAL_SEARCH_PROVIDER_REF)NAT_GET_OBJREF(env, jGlobalSearchObj);

        if (jni_global_search != NULLVAL)
        {
            status =
                DeSerializeGlobalSearchFilter(env,
                                              NAT_GET_OBJECT(env, jni_global_search,
                                                             globalSearchFilter,
                                                             "Lcom/nds/epg/globalsearch/GlobalSearchFilter;"),
                                              &global_search_filter);
            status |=
                DeSerializeSortCriteria(env,
                                        NAT_GET_OBJECT(env, jni_global_search,
                                                       sortCriteria,
                                                       "[Lcom/nds/epg/globalsearch/SortCriteria;"),
                                        &sort_criteria);
        }

        if (status == GS_STATUS_OK)
        {
            status = ENGAPIGlobalSearchStart(&global_search_filter, &sort_criteria,
                &search_handle);
            EPGE_DBG(("NATGLOBALSEARCH_natSearchStart: ENGAPIGlobalSearchStart() returns status [%d] search_handle: [%x]",
                status, search_handle));

            /* Update the session handle in JAVA object. */
            if (status == GS_STATUS_OK)
            {
                NAT_SET_LONG_FROM_CINT(env, jni_global_search, sessionHandle, search_handle);
                /* Update the object and the handle in the list and set the persistent flag. */
                status = SetSearchNotificationCallback(env, jGlobalSearchObj);
                if (status != OK)
                {
                    EPGE_ERROR_DBG(("NATGLOBALSEARCH_natSearchStart: SetSearchNotificationCallback FAILED."));
                    /* Destroy search handle if unable to add it in the list. */
                    ENGAPIGlobalSearchDestroy(search_handle);
                    /* search start failed, so update sessionHandle as GSA_INVALID_HANDLE */
                    search_handle = GSA_INVALID_HANDLE;
                    /* Refresh object referance */
                    jni_global_search =
                        (JNI_GLOBAL_SEARCH_PROVIDER_REF)NAT_GET_OBJREF(env, jGlobalSearchObj);
                    if (jni_global_search != NULLVAL)
                    {
                        NAT_SET_LONG_FROM_CINT(env, jni_global_search, sessionHandle, search_handle);
                    }
                }
            }
        }
        else
        {
            EPGE_ERROR_DBG(("NATGLOBALSEARCH_natSearchStart: error while deserializing."));
        }

        /* Free the memory allocated in DeSerialize function */
        FreeFilterResource(&global_search_filter);
    }

    return (jint)status;
}

NATEXPORT jint NATCALL NATGLOBALSEARCH_natSearchStop(_in_ NatEnv *env,
    _in_ jobject jGlobalSearchObj)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    JNI_GLOBAL_SEARCH_PROVIDER_REF jni_global_search = NULLVAL;

    if ((env != NULL) && (jGlobalSearchObj != 0))
    {
        jni_global_search = (JNI_GLOBAL_SEARCH_PROVIDER_REF)NAT_GET_OBJREF(env, jGlobalSearchObj);

        if (jni_global_search != NULLVAL)
        {
            status = ENGAPIGlobalSearchStop(NAT_GET_CINT_FROM_LONG(env, jni_global_search, sessionHandle));
            EPGE_DBG(("NATGLOBALSEARCH_natSearchStop: ENGAPIGlobalSearchStop() returns status [%d]",
                status));
        }
    }

    return (jint)status;
}

NATEXPORT jint NATCALL NATGLOBALSEARCH_natSearchClose(_in_ NatEnv *env, _in_ jobject jGlobalSearchObj)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    JNI_GLOBAL_SEARCH_PROVIDER_REF jni_global_search = NULLVAL;

    if ((env != NULL) && (jGlobalSearchObj != 0))
    {
        jni_global_search = (JNI_GLOBAL_SEARCH_PROVIDER_REF)NAT_GET_OBJREF(env, jGlobalSearchObj);

        if (jni_global_search != NULLVAL)
        {
            status = ENGAPIGlobalSearchDestroy(NAT_GET_CINT_FROM_LONG(env, jni_global_search, sessionHandle));
            EPGE_DBG(("NATGLOBALSEARCH_natSearchClose: ENGAPIGlobalSearchDestroy() returns status [%d]",
                status));
        }
    }

    return (jint)status;
}

NATEXPORT jint NATCALL NATGLOBALSEARCH_natRetrievePage(_in_ NatEnv *env,
    _in_ jobject jGlobalSearchObj, _in_ jobject jRetrieveConfig)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    JNI_GLOBAL_SEARCH_PROVIDER_REF jni_global_search = NULLVAL;
    JNI_RETRIEVAL_CONFIG_REF jni_retrieval_config = NULLVAL;

    if ((env != NULL) && (jGlobalSearchObj != 0) && (jRetrieveConfig != 0))
    {
        jni_global_search = (JNI_GLOBAL_SEARCH_PROVIDER_REF)NAT_GET_OBJREF(env, jGlobalSearchObj);
        jni_retrieval_config = (JNI_RETRIEVAL_CONFIG_REF)NAT_GET_OBJREF(env,
            jRetrieveConfig);

        if ((jni_global_search != NULLVAL) && (jni_retrieval_config != NULLVAL))
        {
            status =
                ENGAPIGlobalSearchRetrieveResults(NAT_GET_CINT_FROM_LONG(env, jni_global_search,
                                                                           sessionHandle),
                                                  (ULONG)NAT_GET_INT(env, jni_retrieval_config,
                                                                     retrievalSize),
                                                  (ULONG)NAT_GET_INT(env, jni_retrieval_config,
                                                                     retrievalDirection),
                                                  (LONG)NAT_GET_INT(env, jni_retrieval_config,
                                                                     skipCount));

            EPGE_DBG(("NATGLOBALSEARCH_natRetrievePage: ENGAPIGlobalSearchRetrieveResults() returns status [%d]",
                status));
        }
    }

    return (jint)status;
}

NATEXPORT jint NATCALL NATGLOBALSEARCH_natExpandResults(_in_ NatEnv *env,
    _in_ jobject jGlobalSearchObj, _in_ jstring jCollapseId, _in_ jint jSource)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    JNI_GLOBAL_SEARCH_PROVIDER_REF jni_global_search = NULLVAL;
    JNI_GLOBAL_SEARCH_FILTER_REF jni_global_search_filter = NULLVAL;
    UBYTE search_lang[LANG_CODE_STR_LEN + 1] = {0};
    UBYTE *collapse_id = NULL;
    jobject jSearchLangObj = 0;
    ULONG UTF8Len = 0;

    if ((env != NULL) && (jGlobalSearchObj != 0))
    {
        jni_global_search = (JNI_GLOBAL_SEARCH_PROVIDER_REF)NAT_GET_OBJREF(env, jGlobalSearchObj);

        if (jni_global_search != NULLVAL)
        {
            jni_global_search_filter =
                (JNI_GLOBAL_SEARCH_FILTER_REF)NAT_GET_OBJREF(env,
                                                             NAT_GET_OBJECT(env,
                                                                            jni_global_search,
                                                                            globalSearchFilter,
                                                                            "Lcom/nds/epg/globalsearch/GlobalSearchFilter;"));
            if (jni_global_search_filter != NULLVAL)
            {
                jSearchLangObj = NAT_GET_OBJECT(env, jni_global_search_filter, searchLanguage, NAT_SIG_JSTRING);
                if (jSearchLangObj != 0)
                {
                    JavaStringToCDataArray(env, jSearchLangObj, search_lang, LANG_CODE_STR_LEN);
                }

                status = GetUTF8CByteArrayLengthFromJavaString(env, jCollapseId, &UTF8Len);
                collapse_id = (UBYTE *)DP_Malloc(UTF8Len);

                if (collapse_id != NULL)
                {
                    JavaStringToUTF8ByteArray(env, jCollapseId, collapse_id, UTF8Len);

                    status =
                        ENGAPIGlobalSearchExpandResults(search_lang,
                                                        NAT_GET_CINT_FROM_LONG(env, jni_global_search,
                                                                                 sessionHandle),
                                                        collapse_id, (ULONG)jSource);
                    EPGE_DBG(("NATGLOBALSEARCH_natExpandResults: ENGAPIGlobalSearchExpandResults() returns status [%d]",
                        status));
                    DP_Free(collapse_id);
                }
                else
                {
                    EPGE_ERROR_DBG(("NATGLOBALSEARCH_natExpandResults: DP_Malloc() failed for size: [%d]", UTF8Len));
                }
            }
        }
        else
        {
            EPGE_DBG(("NATGLOBALSEARCH_natExpandResults: JNI_GLOBAL_SEARCH_PROVIDER Object creation failed"));
        }
    }

    return (jint)status;
}

NATEXPORT jint NATCALL NATGLOBALSEARCH_natGetResultCount(_in_ NatEnv *env,
    _in_ jobject jGlobalSearchObj)
{
    ULONG size = 0;
    GS_STATUS status = GS_STATUS_NOT_OK;
    JNI_GLOBAL_SEARCH_PROVIDER_REF jni_global_search = NULLVAL;

    if ((env != NULL) && (jGlobalSearchObj != 0))
    {
        jni_global_search = (JNI_GLOBAL_SEARCH_PROVIDER_REF)NAT_GET_OBJREF(env, jGlobalSearchObj);

        if (jni_global_search != NULLVAL)
        {
            status =
                ENGAPIGlobalSearchGetResultCount(NAT_GET_CINT_FROM_LONG(env, jni_global_search,
                                                                          sessionHandle),
                                                 &size);
            EPGE_DBG(("NATGLOBALSEARCH_natGetResultCount: ENGAPIGlobalSearchGetResultCount() returns status [%d] count[%d]",
                status, size));
        }
    }

    return (jint)size;
}

NATEXPORT jint NATCALL NATGLOBALSEARCH_natGetLastRetrievedStartIndex(_in_ NatEnv *env,
    _in_ jobject jGlobalSearchObj)
{
    ULONG start_index = 0;
    GS_STATUS status = GS_STATUS_NOT_OK;
    JNI_GLOBAL_SEARCH_PROVIDER_REF jni_global_search = NULLVAL;

    if ((env != NULL) && (jGlobalSearchObj != 0))
    {
        jni_global_search = (JNI_GLOBAL_SEARCH_PROVIDER_REF)NAT_GET_OBJREF(env, jGlobalSearchObj);

        if (jni_global_search != NULLVAL)
        {
            status = ENGAPIGlobalSearchGetLastRetrievedStartIndex(
                        NAT_GET_CINT_FROM_LONG(env, jni_global_search, sessionHandle), &start_index);
            EPGE_DBG(("NATGLOBALSEARCH_natGetLastRetrievedStartIndex: ENGAPIGlobalSearchGetResultCount() returns status [%d] start_index[%lu]",
                status, start_index));
        }
    }

    return (jint)start_index;
}

NATEXPORT jint NATCALL NATSEARCHHISTORY_natGetSearchHistorySize(NatEnv *env, jclass thisClass)
{
    USHORT listSize = 0;

    listSize = ENGAPIGlobalSearchGetHistoryListSize();
    EPGE_DBG(("NATSEARCHHISTORY_natGetSearchHistorySize: list size: [%d]", listSize));

    return (jint)listSize;
}

NATEXPORT jint NATCALL NATSEARCHHISTORY_natSaveRecentSearchQuery(_in_ NatEnv *env,
    _in_ jobject jGlobalSearchObj)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    JNI_GLOBAL_SEARCH_PROVIDER_REF jni_global_search = NULLVAL;
    GLOBAL_SEARCH_FILTER filter = {{0,},};
    GSA_SORT_CRITERIA_LIST sort_criteria = {{{0,},},};

    if ((env != NULL) && (jGlobalSearchObj != 0))
    {
        memset(&filter, 0, sizeof(GLOBAL_SEARCH_FILTER));
        jni_global_search = (JNI_GLOBAL_SEARCH_PROVIDER_REF)NAT_GET_OBJREF(env, jGlobalSearchObj);

        if (jni_global_search != NULLVAL)
        {
            status =
                DeSerializeGlobalSearchFilter(env,
                                              NAT_GET_OBJECT(env, jni_global_search,
                                                             globalSearchFilter,
                                                             "Lcom/nds/epg/globalsearch/GlobalSearchFilter;"),
                                              &filter);
            status |=
                DeSerializeSortCriteria(env,
                                        NAT_GET_OBJECT(env, jni_global_search,
                                                       sortCriteria,
                                                       "[Lcom/nds/epg/globalsearch/SortCriteria;"),
                                        &sort_criteria);

            EPGE_DBG(("NATSEARCHHISTORY_natSaveRecentSearchQuery: status: [%d]",
                status));

            if (status == GS_STATUS_OK)
            {
                status = ENGAPIGlobalSearchSaveRecentSearchQuery(&filter, &sort_criteria);
                EPGE_DBG(("NATSEARCHHISTORY_natSaveRecentSearchQuery: ENGAPIGlobalSearchSaveRecentSearchQuery() status: [%d]",
                    status));
            }
        }

        /* Free the memory allocated in DeSerialize function */
        FreeFilterResource(&filter);
    }

    return ((status == GS_STATUS_OK) ? JNI_OK : JNI_ERROR);
}

NATEXPORT jint NATCALL NATSEARCHHISTORY_natGetSearchHistory(_in_ NatEnv *env,
    _in_ jclass thisClass, _in_out_ jobjectArray jSearchHistoryInfoArray, _in_ jint jSize)
{
    jint jRet = JNI_ERROR;
    GS_STATUS status = GS_STATUS_NOT_OK;
    SEARCH_HISTORY_INFO search_history[EPGE_MAX_SEARCH_HISTORY_INFO] = {{0,},};

    if (jSearchHistoryInfoArray != 0 && jSize > 0)
    {
        memset(search_history, 0, sizeof(SEARCH_HISTORY_INFO) * EPGE_MAX_SEARCH_HISTORY_INFO);
        status = ENGAPIGlobalSearchGetSearchHistory(search_history, (USHORT)jSize);
        EPGE_DBG(("NATSEARCHHISTORY_natGetSearchHistory: status: [%d] Size: [%d]",
            status, jSize));

        if (status == GS_STATUS_OK)
        {
            status = SerialiseSearchHistory (env, jSize, jSearchHistoryInfoArray, search_history);
            EPGE_DBG(("NATSEARCHHISTORY_natGetSearchHistory: SerialiseSearchHistory() status: [%d]",
                status));
        }
    }

    if (status == GS_STATUS_OK || jSize == 0)
    {
        jRet = JNI_OK;
    }

    return jRet;
}

NATEXPORT jint NATCALL NATSEARCHHISTORY_natClearSearchHistory(_in_ NatEnv *env,
    _in_ jclass thisClass)
{
    GS_STATUS status = GS_STATUS_NOT_OK;

    status = ENGAPIGlobalSearchClearSearchHistory();

    EPGE_DBG(("NATSEARCHHISTORY_natClearSearchHistory: status: [%d]", status));

    return ((status == GS_STATUS_OK) ? JNI_OK : JNI_ERROR);
}

NATEXPORT jint NATCALL NATGLOBALSEARCH_natGetSearchEventListCacheSize(_in_ NatEnv *env,
    _in_ jclass thisClass, _in_ jlong jSessionHandle)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    jint jRet = JNI_ERROR;
    USHORT list_size = 0;

    status =  ENGAPIGlobalSearchGetSearchListSize((ULONG)NAT_GET_LONG_LO(jSessionHandle), &list_size);

    if (status == GS_STATUS_OK)
    {
        jRet = (jint)list_size;
    }

    EPGE_DBG(("NATGLOBALSEARCH_natGetSearchEventListCacheSize: jRet: [%d]", jRet));

    return jRet;
}

NATEXPORT jint NATGLOBALSEARCH_natGetResultSourceType(_in_ NatEnv *env, _in_ jclass thisClass,
    _in_ jlong jSessionHandle, _in_out_ jobjectArray jResultSourceTypeArray,
    _in_out_ jobjectArray jCollapsedArray, _in_out_ jobjectArray jResultItemTypeArray, _in_ jint jSize)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    jint jRet = JNI_ERROR;
    NAT_INT_OBJREF jni_result_source_type = NULLVAL;
    NAT_INT_OBJREF jni_result_item_type = NULLVAL;
    NAT_BOOLEAN_OBJREF jni_collapsed = NULLVAL;
    CONTENT_SOURCE_TYPE *result_source_type_array = NULL;
    ULONG *result_item_type_array = NULL;
    BOOLEAN *collapsed_array = NULL;
    ULONG count = 0;

    if ((env == NULL) || (jResultSourceTypeArray == 0) || (jCollapsedArray == 0)
        || (jSize <= 0) || (jResultItemTypeArray == 0))
    {
        EPGE_ERROR_DBG(("NATGLOBALSEARCH_natGetResultSourceType : Invalid args"));
        return JNI_ERROR;
    }


    result_source_type_array = (CONTENT_SOURCE_TYPE *)DP_Malloc((size_t)(jSize * sizeof (CONTENT_SOURCE_TYPE)));
    result_item_type_array = (ULONG *)DP_Malloc((size_t)(jSize * sizeof (ULONG)));
    collapsed_array = (BOOLEAN *)DP_Malloc((size_t)(jSize * sizeof (BOOLEAN)));

    if ((collapsed_array != NULL) && (result_source_type_array != NULL) && (result_item_type_array != NULL))
    {
        memset(result_source_type_array, CONTENT_SOURCE_TYPE_UNDEF, (sizeof(CONTENT_SOURCE_TYPE) * jSize));
        memset(result_item_type_array, GSA_RESULT_DLNA_ASSET_TYPE_UNDEF, (sizeof(ULONG) * jSize));
        memset(collapsed_array, FALSE, (sizeof(BOOLEAN) * jSize));

        status = ENGAPIGlobalSearchGetResultSourceTypeArray((ULONG)NAT_GET_LONG_LO(jSessionHandle),
            result_source_type_array, collapsed_array, result_item_type_array, (ULONG)jSize);

        if (status == GS_STATUS_OK)
        {
            jRet = JNI_OK;

            /* Serialize the result source array and collapsed array. */
            for (count = 0; count < jSize; count++)
            {
                jni_result_source_type =
                    (NAT_INT_OBJREF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jResultSourceTypeArray, count));
                jni_result_item_type =
                    (NAT_INT_OBJREF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jResultItemTypeArray, count));
                jni_collapsed =
                    (NAT_BOOLEAN_OBJREF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jCollapsedArray, count));

                EPGE_DBG(("NATGLOBALSEARCH_natGetResultSourceType: Index = [%u] Result Source type = [%x] collapsed: [%d] item type = [%d]",
                    count, result_source_type_array[count], collapsed_array[count], result_item_type_array[count]));
                if ((jni_result_source_type != NULLVAL) && (jni_collapsed != NULLVAL)
                    && (jni_result_item_type != NULLVAL))
                {
                    NAT_SET_INT(env, jni_result_source_type, value, (jint)result_source_type_array[count]);
                    NAT_SET_INT(env, jni_result_item_type, value, (jint)result_item_type_array[count]);
                    NAT_SET_BOOLEAN(env, jni_collapsed, value, (jboolean)collapsed_array[count]);
                }
                else
                {
                    jRet = JNI_ERROR;
                    break;
                }
            }
        }
        DP_Free(result_source_type_array);
        DP_Free(result_item_type_array);
        DP_Free(collapsed_array);
    }
    else
    {
        EPGE_ERROR_DBG(("NATGLOBALSEARCH_natGetResultSourceType : DP_Malloc Failed"));
    }

    return jRet;
}

NATEXPORT jint NATCALL NATGLOBALSEARCH_natGetResultList(_in_ NatEnv *env, _in_ jclass thisClass,
    _in_out_ jobjectArray jSearchResultObjArray, _in_ jint jSize, _in_ jlong jSessionHandle)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    jint jRet = JNI_ERROR;
    DP_SEARCH_RESULT_ELEM *search_result_array = NULL;

    if ((jSize > 0) && (jSearchResultObjArray != 0))
    {
        search_result_array = (DP_SEARCH_RESULT_ELEM *)DP_Malloc(jSize * (sizeof(DP_SEARCH_RESULT_ELEM)));

        if (search_result_array != NULL)
        {
            memset(search_result_array, 0, (jSize * (sizeof(DP_SEARCH_RESULT_ELEM))));

            status = ENGAPIGlobalSearchGetSearchResultList((ULONG)NAT_GET_LONG_LO(jSessionHandle),
                search_result_array);
            EPGE_DBG(("NATGLOBALSEARCH_natGetResultList: ENGAPIGlobalSearchGetSearchResultList() status: [%x]",
                status));

            if (status == GS_STATUS_OK)
            {
                status = PopulateJavaSearchResultObjectArray(env, (USHORT)jSize,
                    search_result_array, jSearchResultObjArray);
            }

            /* Destroy the Global Search result cache list. */
            ENGAPIGlobalSearchDestroySearchResultListCache((ULONG)NAT_GET_LONG_LO(jSessionHandle));
            DP_Free(search_result_array);

            EPGE_DBG(("NATGLOBALSEARCH_natGetResultList: PopulateJavaSearchResultObjectArray() status: [%x]",
                status));

            if (status == GS_STATUS_OK)
                jRet = (jint)JNI_OK;
        }
    }

    return jRet;
}

NATEXPORT jint NATCALL NATGLOBALSEARCH_natGetGridItemContentListCacheSize(
    _in_ NatEnv *env, _in_ jclass thisClass, _in_ jlong jSessionHandle, _in_ jint jServIndex)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    USHORT list_size = 0;

    memset(f_search_result_array, 0,
        (SYSTEM_MAX_NUM_DVB_EVENT_CACHE * (sizeof(DP_SEARCH_RESULT_ELEM))));

    status = ENGAPIGlobalSearchGetGridItemContentList(
            (ULONG)NAT_GET_LONG_LO(jSessionHandle),(USHORT)jServIndex, f_search_result_array, &list_size);
    EPGE_DBG(("NATGLOBALSEAR CH_natGetGridItemContentListCacheSize: () status: [%d]", status));
    EPGE_DBG(("NATGLOBALSEARCH_natGetGridItemContentListCacheSize : list_size: [%d]", list_size));
    return (status == GS_STATUS_OK)? (jint)list_size : JNI_ERROR;
}
NATEXPORT jint NATCALL NATGLOBALSEARCH_natGetGridItemContentList(_in_ NatEnv *env, _in_ jclass thisClass, _in_ jlong jSessionHandle,
    _in_out_ jobjectArray jResultObjArray, _in_ jint jSize)
{
    GS_STATUS status = GS_STATUS_NOT_OK;

    if ((jSize > 0) && (jResultObjArray != 0))
    {
        status = PopulateJavaGridContentObjectArray(env, (USHORT)jSize,
            f_search_result_array, jResultObjArray);
    }

    EPGE_DBG(("NATGLOBALSEARCH_natGetGridItemContentList: status: [%d]", status));
    return (status == GS_STATUS_OK)? JNI_OK : JNI_ERROR;
}

NATEXPORT jint NATCALL NATGLOBALSEARCH_natGetSearchFailureReason(_in_ NatEnv *env,
                               _in_ jobject jGlobalSearchObj)
{
    ULONG search_failure_reason = 0;

   /* Not supported for data_provider */

    return (jint)search_failure_reason;
}

NATEXPORT jint NATCALL NATGLOBALSEARCH_natGetSearchFailureResponse(_in_ NatEnv *env,
              _in_ jobject jGlobalSearchObj, _in_ jobject jSearchFailureResponse)
    {

    /* Not supported for data_provider */

    return (jint)JNI_ERROR;
}

/***************************** Internal Functions **********************************/
static STATUS NotifyJava_GlobalSearchStatus(SEARCH_STATUS status, ULONG session_handle,
    _in_ SEARCH_TYPE search_type)
{
    STATUS ret_status = ERROR;
    GS_PROVIDER_LIST_ENTRY *notification_handler_entry = NULL;
    GS_PROVIDER_LIST_ENTRY **handlers_head = NULL;

    EPGE_DBG(("NotifyJava_GlobalSearchStatus: session_handle: [%x] status[%d]",
        session_handle, status));
    handlers_head = (search_type == SEARCH_TYPE_AUTOCOMPLETE) ? (&f_ac_handlers_head) : (&f_search_handlers_head);
    notification_handler_entry = GetSearchNotificationHandlerEntry(session_handle,
        handlers_head);

    if (notification_handler_entry != NULL)
    {
        /* Method - "searchStatus", signature - "BLjava/lang/Object;)V"*/
        CALL_VOID_METHOD_NPARAMS(notification_handler_entry->cb_env,
                                 notification_handler_entry->notify_status_methp,
                                 notification_handler_entry->search_status_handler,
                                 0x02, 2, status, notification_handler_entry->search_obj);

        /* If this is destroy notification then remove the handlers and
           session entry fron the list. */
        if ((status == SEARCH_DISPOSE_SUCCESS) || (status == SEARCH_DISPOSE_FAILED))
        {
            EPGE_DBG(("NotifyJava_GlobalSearchStatus: Removing the entry from the list."));
            RemoveSearchHandlerEntry(session_handle, handlers_head);
        }
        ret_status = OK;
    }
    else
    {
        EPGE_DBG(("NotifyJava_GlobalSearchStatus: no handler entry found in the list."
            " Hence not notifying application."));
    }

    return ret_status;
}

static GS_STATUS SetAutoCompleteNotificationCallback(_in_ NatEnv *env,
    _in_ jobject jAutoCompleteSearch)
{
    NAT_CLASSREF clsp = NULLVAL;
    i16 firstMethodIndx = 0;
    STATUS status = GS_STATUS_NOT_OK;
    JNI_AUTOCOMPLETE_SEARCH_PROVIDER_REF jni_ac_search = NULLVAL;
    GS_PROVIDER_LIST_ENTRY *handler_list_entry = NULL;
    jobject jSearchHandlerObj = 0;

    if ((env != NULL) && (jAutoCompleteSearch != 0))
    {
        jni_ac_search =
            (JNI_AUTOCOMPLETE_SEARCH_PROVIDER_REF)NAT_GET_OBJREF(env, jAutoCompleteSearch);

        if (jni_ac_search != NULLVAL)
        {
            /* Check whether there is an entry for this auto complete object in
               the list or not. */
            handler_list_entry =
                GetSearchNotificationHandlerEntry(NAT_GET_CINT_FROM_LONG(env, jni_ac_search,
                                                                           sessionHandle),
                                                  &f_ac_handlers_head);
            if (handler_list_entry == NULL)
            {
                /* Entry not found, hence add a new entry in the list. */
                handler_list_entry = PDalloc (sizeof(GS_PROVIDER_LIST_ENTRY));

                if (handler_list_entry != NULL)
                {
                    handler_list_entry->session_handle =
                        NAT_GET_CINT_FROM_LONG(env, jni_ac_search, sessionHandle);
                    handler_list_entry->search_obj = jAutoCompleteSearch;

                    jSearchHandlerObj =
                        NAT_GET_OBJECT(env, jni_ac_search, searchHandler,
                                       "Lcom/nds/core/epg/globalsearch/AutoCompleteSearchProviderImpl$AutoCompleteSearchHandler;");

                    handler_list_entry->search_status_handler = jSearchHandlerObj;
                    handler_list_entry->cb_env = env;

                    clsp = NAT_GET_OBJCLASSREF(env, jSearchHandlerObj);
                    if (clsp != NULLVAL)
                    {
#ifndef FEATURE_STANDARD_JNI
                        firstMethodIndx = clsp->first_method_index;
#endif
                        handler_list_entry->notify_status_methp =
                            NAT_GET_METHOD(env, clsp, firstMethodIndx, "eventStatus",
                                           "(BLcom/nds/epg/globalsearch/AutoCompleteSearchProvider;)V");
                        NAT_SET_PERSIST_OBJECT(env, jSearchHandlerObj);
                        if (f_ac_handlers_head == NULL)
                        {
                            EPGE_DBG(("SetAutoCompleteNotificationCallback: 1st Entry in the List."
                                " Registering Listener with AppEngine."));
                            handler_list_entry->next = NULL;
                            /* Register the listener only once with appengine */
                            ENGAPIGlobalSearchRegisterSearchHandler(NotifyJava_GlobalSearchStatus);
                        }
                        else
                        {
                            handler_list_entry->next = f_ac_handlers_head;
                        }
                        f_ac_handlers_head = handler_list_entry;
                        status = GS_STATUS_OK;
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("SetAutoCompleteNotificationCallback: NULL searchHandler"));
                        PDfree(handler_list_entry);
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("SetAutoCompleteNotificationCallback: Failed Memory allocation"));
                }
            }
            else
            {
                /* As auto complete search can be restarted again on the same session,
                   hence return OK. */
                status = GS_STATUS_OK;
            }
        }
    }

    return status;
}

static GS_PROVIDER_LIST_ENTRY* GetSearchNotificationHandlerEntry(_in_ ULONG session_handle,
    GS_PROVIDER_LIST_ENTRY **handlers_head)
{
    GS_PROVIDER_LIST_ENTRY *notification_handler = NULL;

    EPGE_DBG(("GetSearchNotificationHandlerEntry: session_handle [%x] handler_head: [%x]",
        session_handle, handlers_head));

    if (handlers_head == NULL)
    {
        return NULL;
    }

    notification_handler = *handlers_head;

    /* Find the linked list entry that relates to this Search Session Handle. */
    while (notification_handler != NULL)
    {
        if (notification_handler->session_handle == session_handle)
        {
            break;
        }
        notification_handler = notification_handler->next;
    }

    EPGE_DBG(("GetSearchNotificationHandlerEntry: notification_handler [%x]", notification_handler));
    return notification_handler;
}

static void RemoveSearchHandlerEntry(_in_ ULONG session_handle,
    _in_ GS_PROVIDER_LIST_ENTRY **handlers_head)
{
    GS_PROVIDER_LIST_ENTRY *notification_handler_entry = NULL;
    GS_PROVIDER_LIST_ENTRY *prev_handler_entry = NULL;
    GS_PROVIDER_LIST_ENTRY **head = NULL;

    EPGE_DBG(("RemoveSearchHandlerEntry: session_handle: [%x] handlers_head: [%x]",
        session_handle, handlers_head));

    if (handlers_head == NULL)
    {
        return;
    }

    notification_handler_entry = *handlers_head;
    head = handlers_head;

    /* Remove this listener from the linked list */
    while (notification_handler_entry != NULL)
    {
        if (notification_handler_entry->session_handle == session_handle)
        {
            if (notification_handler_entry == *head)
            {
                /* reset the head of the linked-list */
                *head = notification_handler_entry->next;
            }
            else
            {
                /* re-link the list around the node being removed */
                if (prev_handler_entry != NULL)
                {
                    prev_handler_entry->next = notification_handler_entry->next;
                }
            }

            NAT_CLEAR_PERSIST_OBJECT(notification_handler_entry->cb_env,
                notification_handler_entry->search_status_handler);

            PDfree(notification_handler_entry);
            notification_handler_entry = NULL;
            break;  /* from while */
        }
        prev_handler_entry = notification_handler_entry;
        notification_handler_entry = notification_handler_entry->next;
    }
    if ((f_search_handlers_head == NULL) && (f_ac_handlers_head == NULL))
    {
        EPGE_DBG(("RemoveSearchHandlerEntry: Deregister the search listener with AppEngine as handlers_head is NULL."));
        /* Deregister the handler from appengine */
        ENGAPIGlobalSearchRegisterSearchHandler(NULL);
    }

    return;
}

static void RemoveSearchHandlerList(void)
{
    GS_PROVIDER_LIST_ENTRY *notification_handler_entry = NULL;

    /* Remove Search listener linked list */
    notification_handler_entry = f_search_handlers_head;
    while (notification_handler_entry != NULL)
    {
        /* reset the head of the linked-list */
        f_search_handlers_head = notification_handler_entry->next;
        NAT_CLEAR_PERSIST_OBJECT(notification_handler_entry->cb_env,
                                 notification_handler_entry->search_status_handler);

        PDfree(notification_handler_entry);
        notification_handler_entry = f_search_handlers_head;
    }

    /* Remove AC listener linked list */
    notification_handler_entry = f_ac_handlers_head;
    while (notification_handler_entry != NULL)
    {
        /* reset the head of the linked-list */
        f_ac_handlers_head = notification_handler_entry->next;

        NAT_CLEAR_PERSIST_OBJECT(notification_handler_entry->cb_env,
            notification_handler_entry->search_status_handler);

        PDfree(notification_handler_entry);
        notification_handler_entry = f_ac_handlers_head;
    }

    return;
}

static GS_STATUS SetSearchNotificationCallback(_in_ NatEnv *env, _in_ jobject jGlobalSearch)
{
    NAT_CLASSREF clsp = NULLVAL;
    i16 firstMethodIndx = 0;
    STATUS status = ERROR;
    JNI_GLOBAL_SEARCH_PROVIDER_REF jni_global_search = NULLVAL;
    GS_PROVIDER_LIST_ENTRY *handler_list_entry = NULL;
    jobject jGlobalSearchHndlObj = 0;

    if ((env != NULL) && (jGlobalSearch != 0))
    {
        jni_global_search = (JNI_GLOBAL_SEARCH_PROVIDER_REF)NAT_GET_OBJREF(env, jGlobalSearch);

        if (jni_global_search != NULLVAL)
        {
            /* Check whether there is an entry for this search object in the list
               or not. */
                handler_list_entry =
                    GetSearchNotificationHandlerEntry(NAT_GET_CINT_FROM_LONG(env, jni_global_search, sessionHandle),
                                                      &f_search_handlers_head);
            if (handler_list_entry == NULL)
            {
                /* Entry not found, hence add a new entry in the list. */
                handler_list_entry = PDalloc (sizeof(GS_PROVIDER_LIST_ENTRY));

                if (handler_list_entry != NULL)
                {
                    handler_list_entry->session_handle =
                        NAT_GET_CINT_FROM_LONG(env, jni_global_search, sessionHandle);

                    jGlobalSearchHndlObj =
                        NAT_GET_OBJECT(env, jni_global_search, globalSearchHandler,
                                       "Lcom/nds/core/epg/globalsearch/GlobalSearchProviderImpl$GlobalSearchHandler");

                    handler_list_entry->search_obj = jGlobalSearch;
                    handler_list_entry->search_status_handler = jGlobalSearchHndlObj;
                    handler_list_entry->cb_env = env;

                    clsp = NAT_GET_OBJCLASSREF(env, jGlobalSearchHndlObj);
                    if (clsp != NULLVAL)
                    {
#ifndef FEATURE_STANDARD_JNI
                        firstMethodIndx = clsp->first_method_index;
#endif
                        handler_list_entry->notify_status_methp =
                            NAT_GET_METHOD(env, clsp, firstMethodIndx, "searchStatus",
                                           "(BLcom/nds/epg/globalsearch/GlobalSearchProvider;)V");
                        NAT_SET_PERSIST_OBJECT(env, jGlobalSearchHndlObj);
                        if (f_search_handlers_head == NULL)
                        {
                            EPGE_DBG(("SetSearchNotificationCallback: 1st Entry in the List. Registering Listener with AppEngine."));
                            handler_list_entry->next = NULL;
                            /* Register the listener only once with appengine */
                            ENGAPIGlobalSearchRegisterSearchHandler(NotifyJava_GlobalSearchStatus);
                        }
                        else
                        {
                            handler_list_entry->next = f_search_handlers_head;
                        }
                        f_search_handlers_head = handler_list_entry;
                        status = GS_STATUS_OK;
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("SetSearchNotificationCallback: NULL globalSearchHandler"));
                        PDfree(handler_list_entry);
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("SetSearchNotificationCallback: Failed Memory allocation"));
                }
            }
            else
            {
                /* Entry already present. */
                status = GS_STATUS_OK;
            }
        }
    }

    return status;
}

static GS_STATUS DeSerializeAutoCompleteSearchFilter(NatEnv* env, jobject jAutoCompleteFilter,
    AUTOCOMPLETE_SEARCH_FILTER* ac_search_filter)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    JNI_AUTOCOMPLETE_SEARCH_FILTER_REF jni_ac_filter = NULLVAL;
    jstring jTempString = 0;
    jlong jFilterMask = { 0 };
    jobjectArray jLocators = 0;
    USHORT array_length = 0;
    jobject jOriginFilters = 0;
    jobjectArray jDVRFilters = 0;

    if ((env != NULL) && (jAutoCompleteFilter != 0) && (ac_search_filter != NULL))
    {
        jni_ac_filter = (JNI_AUTOCOMPLETE_SEARCH_FILTER_REF)NAT_GET_OBJREF(env, jAutoCompleteFilter);

        if (jni_ac_filter != NULLVAL)
        {
            status = GS_STATUS_OK;
            jFilterMask = NAT_GET_LONG(env, jni_ac_filter, filterMask);
            ac_search_filter->filter_mask_lo = NAT_GET_LONG_LO(jFilterMask);
            ac_search_filter->filter_mask_hi = NAT_GET_LONG_HI(jFilterMask);
            ac_search_filter->criteria_flag = NAT_GET_CINT_FROM_LONG(env, jni_ac_filter, criteriaFlags);
            ac_search_filter->max_no_results = NAT_GET_INT(env, jni_ac_filter, maxResults);
            ac_search_filter->source = NAT_GET_INT(env, jni_ac_filter, sourceType);
            ac_search_filter->timeout = NAT_GET_INT(env, jni_ac_filter, timeLimit);
            ac_search_filter->search_field = NAT_GET_INT(env, jni_ac_filter, searchField);
            ac_search_filter->search_type = NAT_GET_INT(env, jni_ac_filter, searchType);
            ac_search_filter->result_element_type = (UBYTE)NAT_GET_INT(env, jni_ac_filter, resultElementType);

            jTempString = NAT_GET_OBJECT(env, jni_ac_filter, searchLanguage, NAT_SIG_JSTRING);
            if (jTempString != 0)
            {
                JavaStringToCDataArray(env, jTempString, ac_search_filter->search_language.lang, LANG_CODE_STR_LEN);
            }

            jTempString = NAT_GET_OBJECT(env, jni_ac_filter, audioLang, NAT_SIG_JSTRING);
            if (jTempString != 0)
            {
                JavaStringToCDataArray(env, jTempString, ac_search_filter->audio_language.lang, LANG_CODE_STR_LEN);
            }

            jTempString = NAT_GET_OBJECT(env, jni_ac_filter, subLang, NAT_SIG_JSTRING);
            if (jTempString != 0)
            {
                JavaStringToCDataArray(env, jTempString, ac_search_filter->subtitle_language.lang, LANG_CODE_STR_LEN);
            }

            jTempString = NAT_GET_OBJECT(env, jni_ac_filter, audioOrSubtitleLang, NAT_SIG_JSTRING);
            if (jTempString != 0)
            {
                JavaStringToCDataArray(env, jTempString,
                      ac_search_filter->audio_or_subtitle_language.lang, LANG_CODE_STR_LEN);
            }

            jTempString = NAT_GET_OBJECT(env, jni_ac_filter, countryOfProduction, NAT_SIG_JSTRING);
            if (jTempString != 0)
            {
                JavaStringToCDataArray(env, jTempString, ac_search_filter->country_of_production, EPGE_MAX_SEARCH_STRING_LEN);
            }

            jTempString = NAT_GET_OBJECT(env, jni_ac_filter, broadcasterName, NAT_SIG_JSTRING);
            if (jTempString != 0)
            {
                JavaStringToCDataArray(env, jTempString, ac_search_filter->broadcaster_name, EPGE_MAX_SEARCH_STRING_LEN);
            }

            jTempString = NAT_GET_OBJECT(env, jni_ac_filter, regionId, NAT_SIG_JSTRING);
            if (jTempString != 0)
            {
                JavaStringToCDataArray(env, jTempString, ac_search_filter->region_id, EPGE_MAX_SEARCH_STRING_LEN);
            }

            jTempString = NAT_GET_OBJECT(env, jni_ac_filter, profileId, NAT_SIG_JSTRING);
            if (jTempString != 0)
            {
                JavaStringToCDataArray(env, jTempString, ac_search_filter->profile_id, EPGE_MAX_SEARCH_STRING_LEN);
            }
            jTempString = NAT_GET_OBJECT(env, jni_ac_filter, currencyCode, NAT_SIG_JSTRING);
            if (jTempString != 0)
            {
                JavaStringToCDataArray(env, jTempString, ac_search_filter->currency_code, CURRENCY_CODE_STR_LEN);
            }

            jDVRFilters = NAT_GET_OBJECT(env, jni_ac_filter, dvrFilters,
                                              "[Lcom/nds/epg/globalsearch/DVRFilter;");
            if (jDVRFilters != 0)
            {
                status = DeSerializeACDVRFilter(env, jDVRFilters, ac_search_filter);
            }


            jOriginFilters = NAT_GET_OBJECT(env, jni_ac_filter, originFilters,
                                              "[Lcom/nds/epg/globalsearch/ContentOriginFilter;");
            if (jOriginFilters != 0)
            {
                status = DeSerializeContentOriginFilters(env, jOriginFilters, &ac_search_filter->origin_filter_list);
            }

            ac_search_filter->genre = NAT_GET_INT(env, jni_ac_filter, mainCategory);
            ac_search_filter->sub_genre = NAT_GET_INT(env, jni_ac_filter, subCategory);
            ac_search_filter->start_time = NAT_GET_INT(env, jni_ac_filter, startTime);
            ac_search_filter->end_time = NAT_GET_INT(env, jni_ac_filter, endTime);
            ac_search_filter->parental_rating_min = NAT_GET_INT(env, jni_ac_filter, minParentalRating);
            ac_search_filter->parental_rating_max = NAT_GET_INT(env, jni_ac_filter, maxParentalRating);
            ac_search_filter->star_rating_max = NAT_GET_INT(env, jni_ac_filter, maxStarRating);
            ac_search_filter->star_rating_min = NAT_GET_INT(env, jni_ac_filter, minStarRating);
            ac_search_filter->catalogue_id = NAT_GET_INT(env, jni_ac_filter, catalogueId);
            ac_search_filter->classif_id = NAT_GET_INT(env, jni_ac_filter, classificationId);
            ac_search_filter->poster_media_classif_id = NAT_GET_INT(env, jni_ac_filter, posterClassificationMediaId);
            ac_search_filter->thumbnail_media_classif_id = NAT_GET_INT(env, jni_ac_filter, thumbnailMediaClassificationId);
            ac_search_filter->end_year_of_release = NAT_GET_INT(env, jni_ac_filter, endYearOfRelease);
            ac_search_filter->start_year_of_release = NAT_GET_INT(env, jni_ac_filter, startYearOfRelease);
            ac_search_filter->is_subscription_entitlement_enabled = NAT_GET_BOOLEAN(env, jni_ac_filter, subscriptionEntitlementEnabled);
            ac_search_filter->enable_next_char = NAT_GET_BOOLEAN(env, jni_ac_filter, enableNextChar);
            ac_search_filter->offer_type = NAT_GET_INT(env, jni_ac_filter, offerType);

            jLocators = NAT_GET_OBJECT(env, jni_ac_filter, locators,
                                              "[Lcom/nds/epg/appbase/Locator;");
            if (jLocators != 0)
            {
	            array_length = NAT_GET_ARRAY_LEN(env, jLocators);

	            ac_search_filter->locator = (LOCATOR*) DP_Malloc(sizeof(LOCATOR) * array_length);

	            if (NULL != ac_search_filter->locator)
	            {
	                NATLOCATOR_DeSerialiseLocatorArray(env, jLocators,
	                    ac_search_filter->locator, array_length);
	            }
	            else
	            {
	                status = GS_STATUS_NOT_OK;
	            }
            }
        }
    }

    return status;
}

/* Note: Whoever calls this function should free the memory allocated for server urls.
use FreeStringArray(); for freeing the memory */
static GS_STATUS DeSerializeGlobalSearchFilter(_in_ NatEnv *env, _in_ jobject jGlobalSearchFilter,
    _in_out_ GLOBAL_SEARCH_FILTER *filter)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    JNI_GLOBAL_SEARCH_FILTER_REF jni_global_search_filter = NULLVAL;
    jobject jRecsFilterParam = 0;
    jobject jDLNAFilterParam = 0;
    jobject jCollapsedInfo = 0;
    LOCATOR locator = {0};
    USHORT array_length = 0;
    jlong jFilterMask = {0};
    jstring jTempString = 0;
    jobjectArray jDVRFilters = 0;
    jobjectArray jClassificationKeys = 0;
    jobjectArray jOriginFilters = 0;
    jobjectArray jLocators = 0;
    jobject jGroupLocator = 0;
    jobject jJumpLocator = 0;
#ifdef FEATURE_GSA_PURCHASE_HISTORY
    jobject jHistoryFilter  = 0;
#endif

    if ((env != NULL) && (jGlobalSearchFilter != 0) && (filter != NULL))
    {
        jni_global_search_filter = (JNI_GLOBAL_SEARCH_FILTER_REF)NAT_GET_OBJREF(env, jGlobalSearchFilter);

        if (jni_global_search_filter != NULLVAL)
        {
            status = GS_STATUS_OK;

            jFilterMask = NAT_GET_LONG(env, jni_global_search_filter, filterMask);
            filter->filter_mask_lo = NAT_GET_LONG_LO(jFilterMask);
            filter->filter_mask_hi = NAT_GET_LONG_HI(jFilterMask);

            filter->criteria_flag = NAT_GET_CINT_FROM_LONG(env, jni_global_search_filter, criteriaFlags);
            filter->max_events = NAT_GET_INT(env, jni_global_search_filter, maxResults);
            filter->threshold = NAT_GET_INT(env, jni_global_search_filter, threshold);
            filter->source = NAT_GET_INT(env, jni_global_search_filter, source);
            filter->timeout = NAT_GET_INT(env, jni_global_search_filter, timeLimit);
            filter->search_field = NAT_GET_INT(env, jni_global_search_filter, searchField);

            jTempString = NAT_GET_OBJECT(env, jni_global_search_filter, searchLanguage, NAT_SIG_JSTRING);
            if (jTempString != 0)
            {
                JavaStringToCDataArray(env, jTempString, filter->search_language.lang, LANG_CODE_STR_LEN);
            }

            jTempString = NAT_GET_OBJECT(env, jni_global_search_filter, audioLang, NAT_SIG_JSTRING);
            if (jTempString != 0)
            {
                JavaStringToCDataArray(env, jTempString, filter->audio_language.lang, LANG_CODE_STR_LEN);
            }

            jTempString = NAT_GET_OBJECT(env, jni_global_search_filter, subLang, NAT_SIG_JSTRING);
            if (jTempString != 0)
            {
                JavaStringToCDataArray(env, jTempString, filter->subtitle_language.lang, LANG_CODE_STR_LEN);
            }

            jTempString = NAT_GET_OBJECT(env, jni_global_search_filter, audioOrSubtitleLang, NAT_SIG_JSTRING);
            if (jTempString != 0)
            {
                JavaStringToCDataArray(env, jTempString,
                      filter->audio_or_subtitle_language.lang, LANG_CODE_STR_LEN);
            }

            jTempString = NAT_GET_OBJECT(env, jni_global_search_filter, countryOfProduction, NAT_SIG_JSTRING);
            if (jTempString != 0)
            {
                JavaStringToUTF8ByteArray(env, jTempString, filter->country_of_production, EPGE_MAX_SEARCH_STRING_LEN);
            }

            jTempString = NAT_GET_OBJECT(env, jni_global_search_filter, broadcasterName, NAT_SIG_JSTRING);
            if (jTempString != 0)
            {
                JavaStringToUTF8ByteArray(env, jTempString, filter->broadcaster_name, EPGE_MAX_SEARCH_STRING_LEN);
            }

            jTempString = NAT_GET_OBJECT(env, jni_global_search_filter, regionId, NAT_SIG_JSTRING);
            if (jTempString != 0)
            {
                JavaStringToUTF8ByteArray(env, jTempString, filter->region_id, EPGE_MAX_SEARCH_STRING_LEN);
            }

            jTempString = NAT_GET_OBJECT(env, jni_global_search_filter, profileId, NAT_SIG_JSTRING);
            if (jTempString != 0)
            {
                JavaStringToUTF8ByteArray(env, jTempString, filter->profile_id, EPGE_MAX_SEARCH_STRING_LEN);
            }

            jGroupLocator = NAT_GET_OBJECT(env, jni_global_search_filter, groupLocator,
                "Lcom/nds/epg/appbase/Locator;");
            if (jGroupLocator != 0)
            {
                NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jGroupLocator, &locator);
                if (locator.content_identifier[0] != '\0')
                {
                    strncpy((char*)filter->content_group_id, (char*)locator.content_identifier, EPGE_MAX_LOCATOR_URI_LENGTH);
                }
            }

            jJumpLocator = NAT_GET_OBJECT(env, jni_global_search_filter, jumpLocator,
                "Lcom/nds/epg/appbase/Locator;");
            if (jJumpLocator != 0)
            {
                NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jJumpLocator, &(filter->jump_locator));
            }

            jTempString = NAT_GET_OBJECT(env, jni_global_search_filter, currencyCode, NAT_SIG_JSTRING);
            if (jTempString != 0)
            {
                JavaStringToCDataArray(env, jTempString, filter->currency_code, CURRENCY_CODE_STR_LEN);
            }

            jTempString = NAT_GET_OBJECT(env, jni_global_search_filter, startString, NAT_SIG_JSTRING);
            if (jTempString != 0)
            {
                JavaStringToUTF8ByteArray(env, jTempString, filter->start_string, EPGE_MAX_SEARCH_STRING_LEN);
            }

            jClassificationKeys = NAT_GET_OBJECT(env, jni_global_search_filter, classificationKeys, NAT_SIG_JSTRING_ARR);
            if (jClassificationKeys != 0)
            {
                status = DeSerializeClassificationKeys(env, jClassificationKeys, filter);
            }

            jDVRFilters = NAT_GET_OBJECT(env, jni_global_search_filter, dvrFilters,
                                              "[Lcom/nds/epg/globalsearch/DVRFilter;");
            if (jDVRFilters != 0)
            {
                status = DeSerializeDVRFilter(env, jDVRFilters, filter);
            }

            jOriginFilters = NAT_GET_OBJECT(env, jni_global_search_filter, originFilters,
                                              "[Lcom/nds/epg/globalsearch/ContentOriginFilter;");
            if (jOriginFilters != 0)
            {
                status = DeSerializeContentOriginFilters(env, jOriginFilters, &filter->origin_filter_list);
            }

            filter->genre = NAT_GET_INT(env, jni_global_search_filter, mainCategory);
            filter->sub_genre = NAT_GET_INT(env, jni_global_search_filter, subCategory);
            filter->start_time = NAT_GET_INT(env, jni_global_search_filter, startTime);
            filter->end_time = NAT_GET_INT(env, jni_global_search_filter, endTime);
            filter->content = NAT_GET_INT(env, jni_global_search_filter, content);
            filter->parental_rating_min = NAT_GET_INT(env, jni_global_search_filter, minParentalRating);
            filter->parental_rating_max = NAT_GET_INT(env, jni_global_search_filter, maxParentalRating);
            filter->star_rating_max = NAT_GET_INT(env, jni_global_search_filter, maxStarRating);
            filter->star_rating_min = NAT_GET_INT(env, jni_global_search_filter, minStarRating);
            filter->catalogue_id = NAT_GET_INT(env, jni_global_search_filter, catalogueId);
            filter->classif_id = NAT_GET_INT(env, jni_global_search_filter, classificationId);
            filter->poster_media_classif_id = NAT_GET_INT(env, jni_global_search_filter, posterClassificationMediaId);
            filter->thumbnail_media_classif_id = NAT_GET_INT(env, jni_global_search_filter, thumbnailMediaClassificationId);
            filter->end_year_of_release = NAT_GET_INT(env, jni_global_search_filter, endYearOfRelease);
            filter->start_year_of_release = NAT_GET_INT(env, jni_global_search_filter, startYearOfRelease);
            filter->entitlement = NAT_GET_INT(env, jni_global_search_filter, entitlement);
            filter->is_collapse_enabled = NAT_GET_BOOLEAN(env, jni_global_search_filter, collapseEnabled);
            filter->is_subscription_entitlement_enabled = NAT_GET_BOOLEAN(env, jni_global_search_filter, subscriptionEntitlementEnabled);

            filter->offer_id = NAT_GET_CINT_FROM_LONG(env, jni_global_search_filter, offerId);
            filter->circular_mode = NAT_GET_INT(env, jni_global_search_filter, circularMode);
            filter->skip_count = NAT_GET_INT(env, jni_global_search_filter, skipCount);
            filter->expiry_date = NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_global_search_filter, expiryDate));
            filter->channel_number = (USHORT)(NAT_GET_INT(env, jni_global_search_filter, channelNumber));
            filter->content_viewed_status =
                ((NAT_GET_INT(env, jni_global_search_filter, contentViewedStatus) == 0)? FALSE : TRUE);

            filter->content_resident_status =
                ((NAT_GET_INT(env, jni_global_search_filter, contentResidentStatus) == 0)? FALSE : TRUE);
            filter->search_type = NAT_GET_INT(env, jni_global_search_filter, searchType);
            filter->search_direction = NAT_GET_INT(env, jni_global_search_filter, direction);
            filter->purchasable_property = NAT_GET_INT(env, jni_global_search_filter, purchasableProperty);
            filter->result_element_type = (UBYTE)NAT_GET_INT(env, jni_global_search_filter, resultElementType);
            filter->group_type = NAT_GET_INT(env, jni_global_search_filter, groupType);
            filter->grid_item_type = (UBYTE)NAT_GET_INT(env, jni_global_search_filter, gridItemType);
            filter->grid_query_direction = (GRID_QUERY_DIRECTION)NAT_GET_INT(env, jni_global_search_filter, gridQueryDirection);
            filter->offer_type = NAT_GET_INT(env, jni_global_search_filter, offerType);
            jTempString = NAT_GET_OBJECT(env, jni_global_search_filter, searchString, NAT_SIG_JSTRING);
            if (jTempString != 0)
            {
#ifdef PLANNER_SEARCH_TEMP_FIX_FOR_SPECIAL_CHAR
                if(filter->source == GSA_SEARCH_SOURCE_DVR)
                {
                    JavaStringToDVBCUBYTEArray(env, jTempString, filter->search_string, EPGE_MAX_SEARCH_STRING_LEN,
                                               ENGAPIXTVEIMGetDefaultVODAssetEncodingType());
                }
                else
                {
                    JavaStringToUTF8ByteArray(env, jTempString, filter->search_string, EPGE_MAX_SEARCH_STRING_LEN);
                }
#else
                JavaStringToUTF8ByteArray(env, jTempString, filter->search_string, EPGE_MAX_SEARCH_STRING_LEN);
#endif
            }
            jLocators = NAT_GET_OBJECT(env, jni_global_search_filter, locators,
                                              "[Lcom/nds/epg/appbase/Locator;");
            if (jLocators != 0)
            {
                array_length = NAT_GET_ARRAY_LEN(env, jLocators);

                filter->locator = (LOCATOR*) DP_Malloc(sizeof(LOCATOR) * array_length);

                if (NULL != filter->locator)
                {
                    EPGE_DBG(("DeSerializeGlobalSearchFilter: array_legth: [%d]", array_length));
                    memset(filter->locator, 0, (sizeof(LOCATOR) * array_length));
                    if (NATLOCATOR_DeSerialiseLocatorArray(env, jLocators,
                        filter->locator, array_length) == OK)
                    {
                        filter->no_of_loc = array_length;
                        status = GS_STATUS_OK;
                    }
                    else
                    {
                        status = GS_STATUS_NOT_OK;
                    }
                }
                else
                {
                    status = GS_STATUS_NOT_OK;
                }
            }

            jRecsFilterParam = NAT_GET_OBJECT(env, jni_global_search_filter,
                                              recsFilter, "Lcom/nds/epg/globalsearch/RecommendationFilterParam;");
            DeSerialiseRecommendationFilterParam(env, jRecsFilterParam, filter);

            jDLNAFilterParam = NAT_GET_OBJECT(env, jni_global_search_filter,
                                              dlnaFilter, "Lcom/nds/epg/globalsearch/DLNAFilterParam;");
            if (jDLNAFilterParam != 0)
            {
                DeSerialiseDLNAFilterParam(env, jDLNAFilterParam, filter);
            }

            jCollapsedInfo = NAT_GET_OBJECT(env, jni_global_search_filter,
                                              collapsedInfo, "Lcom/nds/epg/globalsearch/CollapsedInfo;");
            if (jCollapsedInfo != 0)
            {
                status = DeSerialiseCollapsedInfo(env, jCollapsedInfo, filter);
            }

#ifdef FEATURE_GSA_PURCHASE_HISTORY
            jHistoryFilter  = NAT_GET_OBJECT(env,jni_global_search_filter,
                                             historyFilter, "Lcom/nds/epg/globalsearch/PurchaseHistoryFilterParam;");
            if (jHistoryFilter  != 0)
            {
                status |= DeSerialisePurchaseHistoryFilterParam(env, jHistoryFilter , filter);
            }
#endif

        } /* (jni_global_search_filter != NULL) */
    } /* ((env != NULL) && (jGlobalSearchFilter != 0) && (filter != NULL)) */

    return status;
}

#ifdef FEATURE_GSA_PURCHASE_HISTORY
static GS_STATUS DeSerialisePurchaseHistoryFilterParam(_in_ NatEnv *env, _in_ jobject jPurchaseHistoryFilterParam,
    _in_out_ GLOBAL_SEARCH_FILTER *filter)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    JNI_PURCHASE_HISTORY_FILTER_PARAM_REF jni_purchase_history_filt_param = NULLVAL;
    jobject jFilterObj = 0;
    JNI_PURCHASE_HISTORY_FILTER_INFO_REF jni_filter_info = NULLVAL;
    jobjectArray jFilterDataObjArray = 0;
    jobjectArray jFilterTypeObjArray = 0;
    jint* jFilterTypeArray = NULL;
    USHORT num_filters = 0;
    USHORT count = 0;

    jni_purchase_history_filt_param = (JNI_PURCHASE_HISTORY_FILTER_PARAM_REF) NAT_GET_OBJREF(env, jPurchaseHistoryFilterParam);

    if (jni_purchase_history_filt_param != NULLVAL)
    {
        jFilterObj = NAT_GET_OBJECT(env, jni_purchase_history_filt_param, filterInfo, NAT_SIG_JOBJ);

        jni_filter_info = (JNI_PURCHASE_HISTORY_FILTER_INFO_REF)NAT_GET_OBJREF(env, jFilterObj);

        jFilterTypeObjArray = NAT_GET_OBJECT(env,jni_filter_info, filterType, NAT_SIG_JINT_ARR);

        num_filters = (USHORT)NAT_GET_ARRAY_LEN(env, jFilterTypeObjArray);

        jFilterDataObjArray = NAT_GET_OBJECT(env,jni_filter_info, filterData, NAT_SIG_JOBJ_ARR);

        jFilterTypeArray = NAT_GET_INTARRAY_ELEMENTS(env, jFilterTypeObjArray);

        for (count = 0; count < num_filters; count++)
        {
            status = DeSerialisePurchaseHistoryFilterData(env,
                NAT_GET_OBJECTARRAY_ELEMENT(env, jFilterDataObjArray, count),
                jFilterTypeArray[count], &(filter->history_filter));
            if (GS_STATUS_NOT_OK == status)
            {
                EPGE_ERROR_DBG(("DeSerialisePurchaseHistoryFilterParam: Failed to parse filter"));
                break;
            }
        }
        NAT_RELEASE_INTARRAY_ELEMENTS(env, jFilterTypeObjArray, jFilterTypeArray);
    }
    return status;
}

static GS_STATUS DeSerialisePurchaseHistoryFilterData(_in_ NatEnv *env,_in_ jobject jFilterDataObject,
    _in_ PURCHASE_HISTORY_FILTER_TYPE filter_type, _out_ PURCHASE_HISTORY_SEARCH_FILTER* history_filter)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    ULONG device_id = 0;
    NAT_INT_OBJREF jni_int_param = NULLVAL;
    do
    {
        if (0 == jFilterDataObject)
        {
            EPGE_ERROR_DBG(("DeSerialisePurchaseHistoryFilterData: Null parameter."));
            break;
        }

        jni_int_param = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jFilterDataObject);
        if (NULLVAL == jni_int_param)
        {
            EPGE_ERROR_DBG(("DeSerialisePurchaseHistoryFilterData: Null parameter."));
            break;
        }

        switch(filter_type)
        {
            case PURCHASE_HIST_FILTER_TYPE_DEVICE_ID:
            device_id = NAT_GET_LONG(env, jni_int_param, value);
            if (OK == APPBASE_Itoa(device_id,history_filter->device_id,DECIMAL_BASE))
            {
                status = GS_STATUS_OK;
            }
            break;

            case PURCHASE_HIST_FILTER_TYPE_START_DATE:
            history_filter->start_date = NAT_GET_LONG(env, jni_int_param, value);
            status = GS_STATUS_OK;
            break;

            default:
            break;
        }
    }while(FALSE);
    return status;
}
#endif

static void DeSerialiseDLNAFilterParam(_in_ NatEnv *env, _in_ jobject jDLNAFilterParam,
    _in_out_ GLOBAL_SEARCH_FILTER *filter)
{
    JNI_DLNA_FILTER_PARAM_REF jni_dlna_filter_param = NULLVAL;
    UBYTE **server_udnurl_array = NULL;
    UBYTE **object_id_array = NULL;
    USHORT count = 0;

    jni_dlna_filter_param =  (JNI_DLNA_FILTER_PARAM_REF) NAT_GET_OBJREF(env, jDLNAFilterParam);

    if (jni_dlna_filter_param != NULLVAL)
    {
        filter->item_type_mask = NAT_GET_INT(env, jni_dlna_filter_param, itemTypeMask);

        DeSerializeStringArray(env, NAT_GET_OBJECT(env, jni_dlna_filter_param, devUdnUrl, NAT_SIG_JSTRING),
                        &(server_udnurl_array));
        DeSerializeStringArray(env, NAT_GET_OBJECT(env, jni_dlna_filter_param, relativePath, NAT_SIG_JSTRING),
                        &(object_id_array));

        for (count = 0; ((count < NAT_GET_INT(env, jni_dlna_filter_param, numOfUrl)) &&
                   (count < GSA_MAX_NUM_OF_PLUGINS)); count++)
        {
            if (server_udnurl_array != NULL)
            {
                 filter->device_info[count].server_udnurl= server_udnurl_array[count];
            }
            if (object_id_array != NULL) {
                filter->device_info[count].object_id = object_id_array[count];
            }
        }

         filter->nb_device = count;

         if (server_udnurl_array != NULL)
         {
             DP_Free(server_udnurl_array);
             server_udnurl_array = NULL;
         }

         if (object_id_array != NULL)
         {
             DP_Free(object_id_array);
             object_id_array = NULL;
         }
    }

    return;
}

static GS_STATUS DeSerialiseCollapsedInfo(_in_ NatEnv *env, _in_ jobject jCollapsedInfo,
    _in_out_ GLOBAL_SEARCH_FILTER *filter)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    JNI_COLLAPSED_INFO_REF jni_collapsed_info = NULLVAL;
    jstring jCollapseId = 0;
    ULONG collapse_id_len  = 0;

    jni_collapsed_info =  (JNI_COLLAPSED_INFO_REF) NAT_GET_OBJREF(env, jCollapsedInfo);

    if (jni_collapsed_info != NULLVAL)
    {
         jCollapseId = NAT_GET_OBJECT(env, jni_collapsed_info, collapseId, NAT_SIG_JSTRING);
         if (jCollapseId != 0)
         {
             status = GetUTF8CByteArrayLengthFromJavaString(env, jCollapseId, &collapse_id_len);
             /* This memory will be freed during the FreeFilterResource() function call */
             filter->collapsed_id = (UBYTE *)DP_Malloc(collapse_id_len);

             if (filter->collapsed_id != NULL)
             {
                 JavaStringToUTF8ByteArray(env, jCollapseId, filter->collapsed_id, collapse_id_len);
                 status = GS_STATUS_OK;
                 EPGE_DBG(("DeSerialiseCollapsedInfo : collapsed_id %s ", filter->collapsed_id));
             }
         }
    }

    return status;
}

static void DeSerialiseRecommendationFilterParam(_in_ NatEnv * env,_in_ jobject jRecsFilterParam,
    _in_out_ GLOBAL_SEARCH_FILTER * filter)
{
    JNI_RECS_FILTER_PARAM_REF jni_recs_filter_param = NULLVAL;

    jni_recs_filter_param = (JNI_RECS_FILTER_PARAM_REF) NAT_GET_OBJREF(env, jRecsFilterParam);
    if (jni_recs_filter_param != NULLVAL)
    {
        filter->recs_filter.panel_id  = (LONG)  NAT_GET_INT(env, jni_recs_filter_param, panelId);
        filter->recs_filter.recs_type = (ULONG) NAT_GET_INT(env, jni_recs_filter_param, recsType);
        filter->recs_filter.org_type   = (ULONG) NAT_GET_INT(env, jni_recs_filter_param, orgType);
        EPGE_DBG(("DeSerialiseRecommendationFilterParam : <SEARCH TYPE:%d> panel_id = %d, recs_type = %d, OrgType = %u \n",
            filter->search_type, filter->recs_filter.panel_id, filter->recs_filter.recs_type, filter->recs_filter.org_type));
    }
    else
    {
        filter->recs_filter.panel_id  = INVALID_PANEL_ID;
        filter->recs_filter.recs_type = INVALID_RECOMMENDATION_TYPE;
        filter->recs_filter.org_type  = GSA_RECOMMENDATION_ORIGIN_TYPE_UNDEF;
        EPGE_DBG(("DeSerialiseRecommendationFilterParam {filter not set} : <SEARCH TYPE:%d> panel_id = %d, recs_type = %d, OrgType = %u \n",
                filter->search_type, filter->recs_filter.panel_id, filter->recs_filter.recs_type, filter->recs_filter.org_type));
    }
    return;
}

/* Note: Whoever calls this function should free the memory allocated for server urls.
use FreeStringArray(); for freeing the memory */
static GS_STATUS DeSerializeStringArray(_in_ NatEnv *env,
    _in_ jobjectArray jParamArray, _out_ UBYTE ***params_array)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    USHORT count = 0;
    UBYTE **param_array = NULL;
    jobject jPropNameArr = 0;
    u16 length = 0;

    if (jParamArray == 0)
    {
        /* Deserialize the string params array, if any. */
        EPGE_DBG(("DeSerializeStringArray: NULL string parameters passed."));
        return status;
    }

    length = (u16)NAT_GET_ARRAY_LEN(env, jParamArray);

    param_array = (UBYTE **)DP_Malloc(sizeof(UBYTE *) * (length));

    if (param_array != NULL)
    {
        memset(param_array, 0, (sizeof(UBYTE *) * (length)));
        for (count = 0; count < length; count++)
        {
            jPropNameArr = NAT_GET_OBJECTARRAY_ELEMENT(env, jParamArray, count);

            if (jPropNameArr != 0)
            {
                param_array[count] =
                    (UBYTE *)DP_Malloc(sizeof(UBYTE) * GS_MAX_URI_LENGTH);
                if (param_array[count] != NULL)
                {
                    memset(param_array[count], 0,
                        (sizeof(UBYTE) * GS_MAX_URI_LENGTH));
                    JavaStringToUTF8ByteArray(env, jPropNameArr,
                        param_array[count], GS_MAX_URI_LENGTH);
                    EPGE_DBG(("DeSerializeStringArray: param_array[%d]: [%s]\n",
                        count, param_array[count]));
                    status = GS_STATUS_OK;
                }
                else
                {
                    EPGE_ERROR_DBG(("DeSerializeStringArray: Malloc failed."));
                    status = GS_STATUS_OUT_OF_MEMORY;
                    break;
                }
            }
            else
            {
                EPGE_ERROR_DBG(("DeSerializeStringArray: Null property name failed."));
                status = GS_STATUS_NOT_OK;
                 break;
            }
        } /* end for() */
    }
    else
    {
        EPGE_ERROR_DBG(("DeSerializeStringArray: DP_Malloc() failed"));
        status = GS_STATUS_OUT_OF_MEMORY;
    }

    if (status == GS_STATUS_OK)
    {
        *params_array = param_array;
    }
    else
    {
        if (param_array != NULL)
        {
            for (count = 0; count < length; count++)
            {
                if (param_array[count] != NULL)
                {
                    DP_Free(param_array[count]);
                    param_array[count] = NULL;
                }
            }
            DP_Free(param_array);
            param_array = NULL;
        }
    }
    EPGE_DBG(("DeSerializeStringArray: status:%d", status));

    return status;
}

/* Free the memory allocated in DeSerialize functions */
static void FreeStringArray(GLOBAL_SEARCH_FILTER *filter)
{
    USHORT count = 0;
    /* Free the memory allocated for server_url_list in DeSerialize function */
    for (count = 0; count < filter->nb_device; count++)
    {
        if (filter->device_info[count].server_udnurl != NULL)
        {
            DP_Free(filter->device_info[count].server_udnurl);
            filter->device_info[count].server_udnurl = NULL;
        }
        if (filter->device_info[count].object_id != NULL)
        {
            DP_Free(filter->device_info[count].object_id);
            filter->device_info[count].object_id = NULL;
        }
    }
    /* Free the memory allocated for filter keys in DeSerialize function */
    for (count = 0; count < filter->classif_key_list.num_keys; count++)
    {
        if (*(filter->classif_key_list.keys[count]) != '\0')
        {
            DP_Free(filter->classif_key_list.keys[count]);
            filter->classif_key_list.keys[count] = NULL;
        }
    }
    DP_Free(filter->classif_key_list.keys);
    filter->classif_key_list.keys = NULL;
    return;/* to avoid compiler warning */
}

/* Free the memory allocated in DeSerialize functions */
static void FreeFilterResource(_in_ GLOBAL_SEARCH_FILTER *filter)
{
    /* free the memory allocated for locator */
    if (filter->locator)
    {
        DP_Free(filter->locator);
        filter->locator = NULL;
    }
    /* free the memory allocated for collapsed id */
    if (filter->collapsed_id)
    {
        DP_Free(filter->collapsed_id);
        filter->collapsed_id = NULL;
    }
    /* Free the memory allocated for server_url_list in DeSerialize function */
    FreeStringArray(filter);
}

static GS_STATUS DeSerializeSortCriteria(_in_ NatEnv *env, _in_ jobjectArray jSortCriteriaArr,
    _in_out_ GSA_SORT_CRITERIA_LIST *sort_criteria)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    JNI_SORT_CRITERIA_REF jni_sort_criteria = NULLVAL;
    jint num_sort_criteria = 0;
    ULONG count = 0;

    if ((env != NULL) && (jSortCriteriaArr != 0))
    {
        num_sort_criteria = NAT_GET_ARRAY_LEN(env, jSortCriteriaArr);

        for (count = 0; ((count < num_sort_criteria) && (count < GSA_MAX_SORT_CRITERIA)); count++)
        {
            jni_sort_criteria =
                (JNI_SORT_CRITERIA_REF)NAT_GET_OBJREF(env,
                    NAT_GET_OBJECTARRAY_ELEMENT(env, jSortCriteriaArr, count));

            if (jni_sort_criteria != NULLVAL)
            {
                sort_criteria->criteria[count].order_type =
                    NAT_GET_INT(env, jni_sort_criteria, order);
                sort_criteria->criteria[count].field_type =
                    NAT_GET_INT(env, jni_sort_criteria, type);
                sort_criteria->num_sort_criterion++;
                status = GS_STATUS_OK;
            }
            else
            {
                status = GS_STATUS_NOT_OK;
                break;
            }
        }
    }

    return status;
}

static GS_STATUS PopulateJavaAutoCompleteResultObjectArray(_in_ NatEnv *env, _in_ USHORT list_size,
    _in_ DP_AUTOCOMPLETE_RESULT *ac_result_array, _in_out_ jobjectArray jAutoCompleteResultList)
{
    USHORT count = 0;
    JNI_AUTOCOMPLETE_RESULT_REF jni_ac_result = NULLVAL;
    STATUS status = GS_STATUS_NOT_OK;
    jstring jTempString = 0;
    jobject jAutoCompleteResultObj = 0;

    if (jAutoCompleteResultList != 0)
    {
        /* Get the individual object and serialize them. */
        for (count = 0; count < list_size; count++)
        {
            jAutoCompleteResultObj = NAT_GET_OBJECTARRAY_ELEMENT(env, jAutoCompleteResultList, count);

            if (jAutoCompleteResultObj != 0)
            {
                jni_ac_result = (JNI_AUTOCOMPLETE_RESULT_REF)NAT_GET_OBJREF(env, jAutoCompleteResultObj);

                if (jni_ac_result != NULLVAL)
                {
                    jTempString = JavaStringFromCByteArray(env, ac_result_array[count].auto_completed_string);

                    SET_PERSISTENT_FLAG(env, jTempString);

                    NAT_SET_INT(env, jni_ac_result, numInstance, ac_result_array[count].num_of_instances);
                    NAT_SET_LONG_FROM_CINT(env, jni_ac_result, resultAttributes,
                                           ac_result_array[count].result_attributes);

                    NAT_SET_INT(env, jni_ac_result, resultSource, ac_result_array[count].sources);
                    NAT_SET_INT(env, jni_ac_result, searchField, ac_result_array[count].search_field);

                    NAT_SET_OBJECT(env, jni_ac_result, autoCompletedString, NAT_SIG_JSTRING, jTempString);
                    CLEAR_PERSISTENT_FLAG(env, jTempString);
                    status = GS_STATUS_OK;
                }
                else
                {
                    EPGE_ERROR_DBG(("PopulateJavaAutoCompleteResultObjectArray: jni_ac_result: NULL"));
                }
            }

            if (status != GS_STATUS_OK)
                break;
        }
    }

    return status;
}

static void SerialiseCollapsedResultInfo(_in_ NatEnv *env, _in_out_ jobject jCollapsedInfo,
                                            _in_ DP_COLLAPSED_RESULT_INFO *collapsed_result_info)
{
    JNI_COLLAPSED_INFO_REF jni_collapsed_info = NULLVAL;
    jstring jCollapsedTitle = 0;
    jstring jCollapseId = 0;

    if ((jCollapsedInfo != 0) && (collapsed_result_info != NULL))
    {
        jCollapseId = JavaStringFromUTF8ByteArray(env, collapsed_result_info->collapsed_id);

        /* Set the Persistemt Flag for Java string created */
        SET_PERSISTENT_FLAG(env, jCollapseId);

        if(NULL != collapsed_result_info->collapsed_title)
        {
            jCollapsedTitle = JavaStringFromUTF8ByteArray(env, collapsed_result_info->collapsed_title);
        }
        /* Set the Persistemt Flag for Java string created */
        SET_PERSISTENT_FLAG(env, jCollapsedTitle);

        jni_collapsed_info = (JNI_COLLAPSED_INFO_REF)NAT_GET_OBJREF(env, jCollapsedInfo);
        if (jni_collapsed_info != NULLVAL)
        {
            NAT_SET_OBJECT(env, jni_collapsed_info, collapseId, NAT_SIG_JSTRING, jCollapseId);
            NAT_SET_OBJECT(env, jni_collapsed_info, collapsedTitle, NAT_SIG_JSTRING, jCollapsedTitle);
        }

        /* Clear the persistent flag from the created java string. */
        CLEAR_PERSISTENT_FLAG(env, jCollapseId);
        CLEAR_PERSISTENT_FLAG(env, jCollapsedTitle);
    }
}

static void SerialiseResultAttributes(_in_ NatEnv *env, _in_out_ jlong *jResutAttr,
    _in_ DP_SEARCH_RESULT_ELEM *search_result_elem)
{
    ULONG result_attr = 0;

    EPGE_DBG(("SerialiseResultAttributes: search_result_elem: [%x]",
        search_result_elem));

    if ((env != NULL) && (search_result_elem != NULL) && (jResutAttr != NULL))
    {
        EPGE_DBG(("SerialiseResultAttributes: result_source_type: [%d]",
            search_result_elem->result_source_type));
        switch (search_result_elem->result_source_type)
        {
        case CONTENT_SOURCE_TYPE_BROADCAST_EVENT:
            result_attr = search_result_elem->result_elem.broadcast_result_info.result_attrib;
            break;

        case CONTENT_SOURCE_TYPE_RECORDED_EVENT:
        case CONTENT_SOURCE_TYPE_DOWNLOADED_EVENT:
            result_attr = search_result_elem->result_elem.recorded_result_info.result_attrib;
            break;

        case CONTENT_SOURCE_TYPE_VOD_ASSET:
        case CONTENT_SOURCE_TYPE_PDL_ASSET:
        case CONTENT_SOURCE_TYPE_CATCHUP_TV_ASSET:
        case CONTENT_SOURCE_TYPE_RESTART_TV_ASSET:
            result_attr = search_result_elem->result_elem.on_demand_result_info.result_attrib;
            break;

        case CONTENT_SOURCE_TYPE_GROUP_ASSET:
            result_attr = search_result_elem->result_elem.group_content_result_info.result_attrib;
            break;

        default:
            break;
        }

        EPGE_DBG(("SerialiseResultAttributes: result attribs: [%x]", result_attr));

        NAT_SET_LONG_HI((*jResutAttr), 0);
        NAT_SET_LONG_LO((*jResutAttr), result_attr);
    }
}

static STATUS SerialiseBroadcastSearchEvent(_in_ NatEnv *env, _in_out_ jobject jEventObj,
    _in_ DP_SEARCH_RESULT_ELEM *search_result)
{
    JNI_DVB_EVENT_IMPL_REF jni_dvb_event = NULLVAL;
    UBYTE si_data = 0;
    UBYTE si_content = 0;
    UBYTE si_flags = 0;
    UBYTE event_genre = 0;
    jbyteArray jEpgInfoBits = 0;
    jstring jEvtTitle = 0;
    jstring jEvtDesc = 0;
    STATUS status = ERROR;
    UBYTE *info_bits = NULL;
    jstring jThumbnailUrl = 0;

    jEvtTitle = JavaStringFromCByteArray (env,
        (UBYTE *)search_result->result_elem.broadcast_result_info.title);
    /* Set the Persistemt Flag for Java string created */
    SET_PERSISTENT_FLAG(env, jEvtTitle);

    jEvtDesc = JavaStringFromCByteArray (env,
        (UBYTE *)search_result->result_elem.broadcast_result_info.evt_desc);
    /* Set the Persistemt Flag for Java string created */
    SET_PERSISTENT_FLAG(env, jEvtDesc);

    info_bits = &search_result->result_elem.broadcast_result_info.epg_info_bits;
    CREATE_TEMP_JAVA_BYTEARRAY(env, jEpgInfoBits, info_bits);

    jThumbnailUrl = JavaStringFromCByteArray (env,
        (UBYTE *)search_result->result_elem.broadcast_result_info.thumbnail_url);

    SET_PERSISTENT_FLAG(env, jThumbnailUrl);

    jni_dvb_event = (JNI_DVB_EVENT_IMPL_REF)NAT_GET_OBJREF(env, jEventObj);
    if (jni_dvb_event != NULLVAL)
    {
        /* Serialize the locator. */
        NATLOCATOR_SerialiseLocatorFromEngineLocator(env,
                                                     NAT_GET_OBJECT(env,
                                                                    jni_dvb_event,
                                                                    evtLoc,
                                                                    "Lcom/nds/core/epg/si/event/DVBEventLocatorImpl;"),
                                                     &(search_result->locator));
        EPGE_DBG(("SerialiseBroadcastSearchEvent: EventInfo: <%x: %x: %x: %x %s>",
            search_result->locator.loc.evt_ref.event_id,
            search_result->locator.loc.evt_ref.service_id, search_result->locator.loc.evt_ref.transport_stream_id,
            search_result->locator.loc.evt_ref.original_network_id, search_result->locator.content_identifier));

        jni_dvb_event = (JNI_DVB_EVENT_IMPL_REF)NAT_GET_OBJREF(env, jEventObj);
        if (jni_dvb_event != NULLVAL)
        {
            /* Serialize the event category. */
            event_genre = COMPUTE_GENRE(search_result->result_elem.broadcast_result_info.main_genre,
                                        search_result->result_elem.broadcast_result_info.sub_genre);

            NATSI_SerialiseGenericEventCategoryImplObj(env,
                                                       NAT_GET_OBJECT(env,
                                                                      jni_dvb_event,
                                                                      evtCategory,
                                                                      "Lcom/nds/core/epg/si/event/DVBEventCategoryImpl;"),
                                                       &event_genre);

            /* Serialize the event Name. */
            NAT_SET_OBJECT(env, jni_dvb_event, evtName, NAT_SIG_JSTRING, jEvtTitle);

            /* Serialize the event description. */
            NAT_SET_OBJECT(env, jni_dvb_event, evtDesc, NAT_SIG_JSTRING, jEvtDesc);

            /* Serialize EPG info bits. */
            NAT_SET_OBJECT(env, jni_dvb_event, epgInfoBits, NAT_SIG_JBYTE_ARR, jEpgInfoBits);

            NAT_SET_INT(env, jni_dvb_event, evtRating, search_result->result_elem.broadcast_result_info.parental_rating);

            si_data = search_result->result_elem.broadcast_result_info.content_bits;

            ENGAPIDvbEimGetEventContent(&si_data, &si_content);
            ENGAPIDvbEimGetEventSIFlags(&si_data, &si_flags);

            NAT_SET_INT(env, jni_dvb_event, evtUserNibble, (jint)si_data);
            NAT_SET_INT(env, jni_dvb_event, evtContent, (jint)si_content);
            NAT_SET_INT(env, jni_dvb_event, evtPPVFlag, (jint)si_flags & CONTENT_BIT_PPV_FLAG);
            NAT_SET_INT(env, jni_dvb_event, evtFECMFlag, (jint)si_flags & CONTENT_BIT_FECM_EXISTS_FLAG);
            NAT_SET_INT(env, jni_dvb_event, evtMultiLangFlag, (jint)si_flags & CONTENT_BIT_MULTI_LANGUAGE);

            NAT_SET_INT(env, jni_dvb_event, evtStratTime, search_result->result_elem.broadcast_result_info.start_time);
            NAT_SET_INT(env, jni_dvb_event, evtDuration, search_result->result_elem.broadcast_result_info.duration);
            NAT_SET_INT(env, jni_dvb_event, isSeriesEvent,
                (search_result->result_elem.broadcast_result_info.series_id != 0) ? JNI_TRUE : JNI_FALSE);
            NAT_SET_INT(env, jni_dvb_event, seriesId, search_result->result_elem.broadcast_result_info.series_id);
            NAT_SET_INT(env, jni_dvb_event, price, search_result->result_elem.broadcast_result_info.price);

            /* Thumbnail URL. */
            NAT_SET_OBJECT(env, jni_dvb_event, thumbnailURL, NAT_SIG_JSTRING, jThumbnailUrl);

            NAT_SET_INT(env, jni_dvb_event, starRating, search_result->result_elem.broadcast_result_info.star_rating);
            NAT_SET_INT(env, jni_dvb_event, yearOfRelease, search_result->result_elem.broadcast_result_info.year_of_release);
            NAT_SET_LONG_FROM_CINT(env, jni_dvb_event, exhibitionTime, search_result->result_elem.broadcast_result_info.exhibition_time);

            NAT_SET_INT(env, jni_dvb_event, evtRestartFlag,
                (search_result->result_elem.broadcast_result_info.result_attrib & GSA_RESULT_ATTRIB_IS_RESTART) ? JNI_TRUE : JNI_FALSE);
            /*evtCatchupFlag can be fetched from search_result->result_elem.broadcast_result_info.evt_catchup_flag as well */
            NAT_SET_INT(env, jni_dvb_event, evtCatchupFlag,
                (search_result->result_elem.broadcast_result_info.result_attrib & GSA_RESULT_ATTRIB_IS_CATCHUP_AVAILABLE) ? JNI_TRUE : JNI_FALSE);
            NAT_SET_INT(env, jni_dvb_event, programIdLinkedToDVBEvent, search_result->result_elem.broadcast_result_info.program_id_linked_to_dvbevent);

            status = OK;
        }
    }
    RELEASE_TEMP_JAVA_BYTEARRAY(env, jEpgInfoBits);
    /* Clear the persistent flag from the created java string. */
    CLEAR_PERSISTENT_FLAG(env, jEvtTitle);
    CLEAR_PERSISTENT_FLAG(env, jEvtDesc);
    CLEAR_PERSISTENT_FLAG(env, jThumbnailUrl);

    return status;
}
static STATUS SerialiseRecordedSearchEvent(_in_ NatEnv *env, _in_out_ jobject jEventObj,
    _in_ DP_SEARCH_RESULT_ELEM *search_result)
{
    JNI_XTV_EVENT_IMPL_OBJREF jni_xtv_event = NULLVAL;
    LOCATOR svc_loc = {0};
    UBYTE si_data = 0;
    UBYTE si_content = 0;
    UBYTE si_flags = 0;
    UBYTE event_genre = 0;
#ifdef FEATURE_XTV_TWO_STEP_INIT
    BOOLEAN is_ca_compatible = FALSE;
#endif/* FEATURE_XTV_TWO_STEP_INIT */
    jbyteArray jEpgInfoBits = 0;
    jstring jThumbnailUrl = 0;
    jstring jEventName = 0;
    jstring jSvcName = 0;
    STATUS status = ERROR;
    UBYTE *info_bits = NULL;
    UBYTE evt_series_linked = 0;
    DVB_STRING dvb_str = {{0}};

    memcpy(dvb_str.dvb_string, search_result->result_elem.recorded_result_info.title,
            strlen((const char *)search_result->result_elem.recorded_result_info.title));

    EPGE_DBG(("SerialiseRecordedSearchEvent: Title: <%s>", search_result->result_elem.recorded_result_info.title));

    info_bits = &search_result->result_elem.recorded_result_info.epg_info_bits;
    CREATE_TEMP_JAVA_BYTEARRAY(env, jEpgInfoBits, info_bits);

    if (search_result->result_elem.recorded_result_info.thumbnail_url[0] != 0)
        jThumbnailUrl = JavaStringFromCByteArray(env, search_result->result_elem.recorded_result_info.thumbnail_url);

    /* Set the Persistemt Flag for Java string created */
    SET_PERSISTENT_FLAG(env, jThumbnailUrl);

    jEventName = JavaStringFromCByteArray(env, search_result->result_elem.recorded_result_info.title);

    /* Set the Persistemt Flag for Java string created */
    SET_PERSISTENT_FLAG(env, jEventName);

    if (search_result->result_elem.recorded_result_info.channel_name[0] != 0)
        jSvcName = JavaStringFromCByteArray(env, search_result->result_elem.recorded_result_info.channel_name);

    /* Set the Persistemt Flag for Java string created */
    SET_PERSISTENT_FLAG(env, jSvcName);

    jni_xtv_event = (JNI_XTV_EVENT_IMPL_OBJREF)NAT_GET_OBJREF(env, jEventObj);
    if (jni_xtv_event != NULLVAL)
    {
        /* Serialize the locator. */
        NATLOCATOR_SerialiseLocatorFromEngineLocator(env,
                                                     NAT_GET_OBJECT(env,
                                                                    jni_xtv_event,
                                                                    evtLoc,
                                                                    "Lcom/nds/core/epg/xtvsi/XTVEventLocatorImpl;"),
                                                     &(search_result->locator));
        EPGE_DBG(("SerialiseRecordedSearchEvent: EventInfo: <%x %s>",
            search_result->locator.loc.xtv_prog_id,
            search_result->locator.content_identifier));

        jni_xtv_event = (JNI_XTV_EVENT_IMPL_OBJREF)NAT_GET_OBJREF(env, jEventObj);
        if (jni_xtv_event != NULLVAL)
        {
            event_genre = COMPUTE_GENRE(search_result->result_elem.recorded_result_info.main_genre,
                                        search_result->result_elem.recorded_result_info.sub_genre);

            NATSI_SerialiseGenericEventCategoryImplObj(env,
                                                       NAT_GET_OBJECT(env,
                                                                      jni_xtv_event,
                                                                      evtCategory,
                                                                      "Lcom/nds/core/epg/si/event/DVBEventCategoryImpl;"),
                                                       &event_genre);
            /* Copy the record start time & duration.*/
            NAT_SET_INT(env, jni_xtv_event, recordStartTime, search_result->result_elem.recorded_result_info.recorded_time);
            NAT_SET_INT(env, jni_xtv_event, recordDuration, search_result->result_elem.recorded_result_info.duration);

            /* Copy the schedule start time & duration.*/
            NAT_SET_INT(env, jni_xtv_event, evtStratTime, search_result->result_elem.recorded_result_info.sch_start_time);
            NAT_SET_INT(env, jni_xtv_event, evtRating, search_result->result_elem.recorded_result_info.parental_rating);
            NAT_SET_INT(env, jni_xtv_event, evtDuration, search_result->result_elem.recorded_result_info.sch_duration);

            si_data = search_result->result_elem.recorded_result_info.content_bits;
            ENGAPIDvbEimGetEventContent(&si_data, &si_content);
            ENGAPIDvbEimGetEventSIFlags(&si_data, &si_flags);
            NAT_SET_INT(env, jni_xtv_event, evtUserNibble, (jint)si_data);
            NAT_SET_INT(env, jni_xtv_event, evtContent, (jint)si_content);
            NAT_SET_INT(env, jni_xtv_event, evtPPVFlag, (jint)si_flags & CONTENT_BIT_PPV_FLAG);
            NAT_SET_INT(env, jni_xtv_event, evtFECMFlag, (jint)si_flags & CONTENT_BIT_FECM_EXISTS_FLAG);
            NAT_SET_INT(env, jni_xtv_event, evtMultiLangFlag, (jint)si_flags & CONTENT_BIT_MULTI_LANGUAGE);
            NAT_SET_INT(env, jni_xtv_event, offerType,
                                  search_result->result_elem.recorded_result_info.offer_type);

            NAT_SET_LONG_FROM_CINT(env, jni_xtv_event, expirationDate,
                                   search_result->result_elem.recorded_result_info.expiration_date_time);

            if (ORIGIN_TYPE_LOCAL == search_result->locator.origin_type)
            {
                memcpy(&svc_loc.loc.srv_ref,
                    &search_result->result_elem.recorded_result_info.channel_locator, sizeof (SERVICE_REF));
                NAT_SET_LONG_FROM_CINT(env, jni_xtv_event, evtBookingPriority, search_result->result_elem.recorded_result_info.booking_priority);
                NAT_SET_LONG_FROM_CINT(env, jni_xtv_event, finalExpirationDate,search_result->result_elem.recorded_result_info.expiration_date_time);
                NAT_SET_INT(env, jni_xtv_event, evtBookingTime, search_result->result_elem.recorded_result_info.booking_time);
                NAT_SET_INT(env, jni_xtv_event, evtBookingType, search_result->result_elem.recorded_result_info.booking_type);

#ifdef FEATURE_XTV_TWO_STEP_INIT
                ENGAPIXtvEimIsCACompatible(&search_result->locator, &is_ca_compatible);
                NAT_SET_BOOLEAN(env, jni_xtv_event, isCACompatible, is_ca_compatible);
#endif/* FEATURE_XTV_TWO_STEP_INIT */

                EPGE_DBG(("OriginType [%x], book_priority[%u], exp_date_time[%u] Booking Time[%u] Booking Type [%u]",
                    search_result->locator.origin_type,
                    search_result->result_elem.recorded_result_info.booking_priority,
                    search_result->result_elem.recorded_result_info.expiration_date_time,
                    search_result->result_elem.recorded_result_info.booking_time,
                    search_result->result_elem.recorded_result_info.booking_type));
            }
            else
            {
/* // Until PDL sprint comes, it can be in this way since this code is not reachable. Later channel loc has to be relooked
                ENGAPICmcUtilGetDVBTripletFromSysLocator(search_result->result_elem.recorded_result_info.channel_locator,
                    &svc_loc.loc.srv_ref);
*/
                memcpy(&svc_loc.loc.srv_ref,
                    &search_result->result_elem.recorded_result_info.channel_locator, sizeof (SERVICE_REF));

                NAT_SET_INT(env, jni_xtv_event, evtBookingType, search_result->result_elem.recorded_result_info.booking_type);
                NAT_SET_INT(env, jni_xtv_event, isViewed, search_result->result_elem.recorded_result_info.is_viewed);
                NAT_SET_INT(env, jni_xtv_event, diskStoreType, search_result->result_elem.recorded_result_info.is_resident);
                NAT_SET_INT(env, jni_xtv_event, evtStatus, search_result->result_elem.recorded_result_info.record_status);
                NAT_SET_INT(env, jni_xtv_event, contentStatus, search_result->result_elem.recorded_result_info.content_status);
                NAT_SET_INT(env, jni_xtv_event, diskEstimatedSize, search_result->result_elem.recorded_result_info.disk_estimated_size);
                NAT_SET_LONG_FROM_CINT(env, jni_xtv_event, exhibitionTime, search_result->result_elem.recorded_result_info.exhibition_time);
                EPGE_DBG(("OriginType [%x], Content Status [%d], Record status [%d] Booking Type[%d] Channel Number [%d]",
                    search_result->locator.origin_type,
                    search_result->result_elem.recorded_result_info.content_status,
                    search_result->result_elem.recorded_result_info.record_status,
                    search_result->result_elem.recorded_result_info.booking_type,
                    search_result->result_elem.recorded_result_info.channel_number));
            }

            NAT_SET_INT(env, jni_xtv_event, starRating, search_result->result_elem.recorded_result_info.star_rating);
            NAT_SET_INT(env, jni_xtv_event, yearOfRelease, search_result->result_elem.recorded_result_info.year_of_release);
            NAT_SET_INT(env, jni_xtv_event, isSeriesEvent,
                (search_result->result_elem.recorded_result_info.series_id != 0) ? JNI_TRUE : JNI_FALSE);
            NAT_SET_INT(env, jni_xtv_event, seriesId, search_result->result_elem.recorded_result_info.series_id);
            NAT_SET_INT(env, jni_xtv_event, evtSvcChannelNumber, search_result->result_elem.recorded_result_info.channel_number);
            NAT_SET_INT(env, jni_xtv_event, eventResolutionType, (jint)search_result->result_elem.recorded_result_info.event_resolution_type);
            NAT_SET_INT(env, jni_xtv_event, evtServiceType, (jint)search_result->result_elem.recorded_result_info.service_type);
            NAT_SET_INT(env, jni_xtv_event, price, search_result->result_elem.recorded_result_info.price);
            NAT_SET_INT(env, jni_xtv_event, contentSourcetype, CONTENT_SOURCE_TYPE_RECORDED_EVENT);
            NAT_SET_INT(env, jni_xtv_event, recordReasonCode, search_result->result_elem.recorded_result_info.record_reason_code);

            NAT_SET_OBJECT(env, jni_xtv_event, evtChannelName, NAT_SIG_JSTRING, jSvcName);
            NAT_SET_OBJECT(env, jni_xtv_event, epgInfoBits, NAT_SIG_JBYTE_ARR, jEpgInfoBits);
            NAT_SET_OBJECT(env, jni_xtv_event, thumbnailURL, NAT_SIG_JSTRING, jThumbnailUrl);
            NAT_SET_OBJECT(env, jni_xtv_event, evtName, NAT_SIG_JSTRING, jEventName);
            /* ULive01727459:
                Checking for the event is part of active series or not and updating same */
            evt_series_linked =
            IS_RESULT_ATTRIB_SET(search_result->result_elem.recorded_result_info.result_attrib,
                                           GSA_RESULT_ATTRIB_SERIES);
            NAT_SET_INT(env, jni_xtv_event, evtSeriesLinked, evt_series_linked);

            jni_xtv_event = (JNI_XTV_EVENT_IMPL_OBJREF)NAT_GET_OBJREF(env, jEventObj);
            if (jni_xtv_event != NULLVAL)
            {
                /* Serialize the service locator */
                svc_loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                NATLOCATOR_SerialiseLocatorFromEngineLocator(env,
                                                             NAT_GET_OBJECT(env,
                                                                            jni_xtv_event,
                                                                            serviceLocator,
                                                                            "Lcom/nds/core/epg/xtvsi/DVBServiceLocatorImpl;"),
                                                             &svc_loc);
            }
            jni_xtv_event = (JNI_XTV_EVENT_IMPL_OBJREF)NAT_GET_OBJREF(env, jEventObj);
            if (jni_xtv_event != NULLVAL)
            {
                dvb_str.dvb_charset = determineUnicodePageEx(dvb_str.dvb_string);
                NATDVBSTRINGUTIL_SerialiseDVBStringFromEngineDVBString(env,NAT_GET_OBJECT(env,
                                                                          jni_xtv_event,
                                                                          evtNameDvbStr,
                                                                          "Lcom/nds/core/epg/appbase/DVBStringImpl;"),&dvb_str);
                UpdateXTVEventParentLocator(env, jEventObj, search_result);
            }

            /* Here the status is overridden with OK, because search should not fail,
               even if extracting tile from search result returns ERROR. */
            status = OK;
        }
    }
    RELEASE_TEMP_JAVA_BYTEARRAY(env, jEpgInfoBits);
    /* Clear the persistent flag from the created java string. */
    CLEAR_PERSISTENT_FLAG(env, jThumbnailUrl);
    CLEAR_PERSISTENT_FLAG(env, jEventName);
    CLEAR_PERSISTENT_FLAG(env, jSvcName);

    return status;
}

static void UpdateDownloadEventParentLocator(_in_ NatEnv *env, _in_out_ jobject jEventObj,
    _in_ DP_SEARCH_RESULT_ELEM *search_result)
{
    JNI_PDL_EVENT_IMPL_OBJREF jni_pdl_event = NULLVAL;

    EPGE_DBG(("UpdateDownloadEventParentLocator: Locator_type: [%d]",
        search_result->result_elem.recorded_result_info.parent_locator.loc_type));

    jni_pdl_event = (JNI_PDL_EVENT_IMPL_OBJREF)NAT_GET_OBJREF(env, jEventObj);
    if (jni_pdl_event != NULLVAL)
    {
        if (search_result->result_elem.recorded_result_info.parent_locator.loc_type == LOCATOR_TYPE_GROUP_CONTENT)
        {
            NATLOCATOR_SerialiseLocatorFromEngineLocator(env, NAT_GET_OBJECT(env,
                                                jni_pdl_event,
                                                parentLoc,
                                                "Lcom/nds/core/epg/appbase/LocatorImpl;"),
                                                &(search_result->result_elem.recorded_result_info.parent_locator));
        }
        else
        {
           /* set the parent locator in Downloadevent class as 0 as this will not be part of Series.*/
            NAT_SET_OBJECT(env, jni_pdl_event, parentLoc, "Lcom/nds/core/epg/appbase/LocatorImpl;", 0);
        }
    }
    return;
}

static STATUS SerialiseDownloadedSearchEvent(_in_ NatEnv *env, _in_out_ jobject jEventObj,
    _in_ DP_SEARCH_RESULT_ELEM *search_result)
{
    JNI_PDL_EVENT_IMPL_OBJREF jni_pdl_event = NULLVAL;
    PDL_EVENT_INFO pdl_info = {0};
    UBYTE si_data = 0;
    UBYTE si_content = 0;
    UBYTE si_flags = 0;
    UBYTE event_genre = 0;
    XSTATUS xstatus = XSTATUS_ERROR;
#ifdef FEATURE_XTV_TWO_STEP_INIT
    BOOLEAN is_ca_compatible = FALSE;
#endif/* FEATURE_XTV_TWO_STEP_INIT */
    jstring jThumbnailUrl = 0;
    jstring jContentUrl = 0;
    jstring jEventName = 0;
    STATUS status = ERROR;
    DVB_STRING dvb_str = {{0}};
#if ((defined FEATURE_IP_PDL) ||(defined FEATURE_SYNC_AND_GO))
    MEDIA_SESSION_HANDLE    session_handle = INVALID_SESSION_HANDLE;
    SESSION_INFO            session_info = {0};
    ULONG   property = 0;
#endif

    memcpy(dvb_str.dvb_string, search_result->result_elem.recorded_result_info.title,
            strlen(search_result->result_elem.recorded_result_info.title));

    jThumbnailUrl = JavaStringFromCByteArray(env, search_result->result_elem.recorded_result_info.thumbnail_url);
    /* Set the Persistemt Flag for Java string created */
    SET_PERSISTENT_FLAG(env, jThumbnailUrl);

    jEventName = JavaStringFromCByteArray(env, search_result->result_elem.recorded_result_info.title);
    /* Set the Persistemt Flag for Java string created */
    SET_PERSISTENT_FLAG(env, jEventName);

    jni_pdl_event = (JNI_PDL_EVENT_IMPL_OBJREF)NAT_GET_OBJREF(env, jEventObj);
    if (jni_pdl_event != NULLVAL)
    {
        /* Serialize the locator. */
        NATLOCATOR_SerialiseLocatorFromEngineLocator(env,
                                                     NAT_GET_OBJECT(env,
                                                                    jni_pdl_event,
                                                                    evtLoc,
                                                                    "Lcom/nds/core/epg/xtvsi/XTVEventLocatorImpl;"),
                                                     &(search_result->locator));
        EPGE_DBG(("SerialiseDownloadedSearchEvent: EventInfo: <%x %s>",
                                    search_result->locator.loc.xtv_prog_id,
                                    search_result->locator.content_identifier));

        jni_pdl_event = (JNI_PDL_EVENT_IMPL_OBJREF)NAT_GET_OBJREF(env, jEventObj);
        if (jni_pdl_event != NULLVAL)
        {
            /* Serialize the event category. */
            event_genre = COMPUTE_GENRE(search_result->result_elem.recorded_result_info.main_genre,
                                        search_result->result_elem.recorded_result_info.sub_genre);

            NATSI_SerialiseGenericEventCategoryImplObj(env,
                                                       NAT_GET_OBJECT(env,
                                                                      jni_pdl_event,
                                                                      evtCategory,
                                                                      "Lcom/nds/core/epg/si/event/DVBEventCategoryImpl;"),
                                                       &event_genre);
            /* Copy the record start time & duration.*/
            NAT_SET_INT(env, jni_pdl_event, recordStartTime, search_result->result_elem.recorded_result_info.recorded_time);
            NAT_SET_INT(env, jni_pdl_event, recordDuration, search_result->result_elem.recorded_result_info.duration);

            /* Copy the schedule start time & duration.*/
            NAT_SET_INT(env, jni_pdl_event, evtStratTime, search_result->result_elem.recorded_result_info.sch_start_time);

            NAT_SET_INT(env, jni_pdl_event, evtRating, search_result->result_elem.recorded_result_info.parental_rating);

            NAT_SET_INT(env, jni_pdl_event, evtDuration, search_result->result_elem.recorded_result_info.sch_duration);

            si_data = search_result->result_elem.recorded_result_info.content_bits;

            ENGAPIDvbEimGetEventContent(&si_data, &si_content);
            ENGAPIDvbEimGetEventSIFlags(&si_data, &si_flags);

            NAT_SET_INT(env, jni_pdl_event, evtUserNibble, (jint)si_data);
            NAT_SET_INT(env, jni_pdl_event, evtContent, (jint)si_content);
            NAT_SET_INT(env, jni_pdl_event, evtPPVFlag, (jint)si_flags & CONTENT_BIT_PPV_FLAG);
            NAT_SET_INT(env, jni_pdl_event, evtFECMFlag, (jint)si_flags & CONTENT_BIT_FECM_EXISTS_FLAG);
            NAT_SET_INT(env, jni_pdl_event, offerType,
                                   search_result->result_elem.recorded_result_info.offer_type);
            NAT_SET_LONG_FROM_CINT(env, jni_pdl_event, expirationDate,
                                   search_result->result_elem.recorded_result_info.expiration_date_time);

            if (ORIGIN_TYPE_LOCAL == search_result->locator.origin_type)
            {
                NAT_SET_LONG_FROM_CINT(env, jni_pdl_event, evtBookingPriority, search_result->result_elem.recorded_result_info.booking_priority);
                NAT_SET_LONG_FROM_CINT(env, jni_pdl_event, finalExpirationDate,search_result->result_elem.recorded_result_info.expiration_date_time);
                NAT_SET_INT(env, jni_pdl_event, evtBookingTime, search_result->result_elem.recorded_result_info.booking_time);
                NAT_SET_INT(env, jni_pdl_event, evtBookingType, search_result->result_elem.recorded_result_info.booking_type);

#ifdef FEATURE_XTV_TWO_STEP_INIT
                ENGAPIXtvEimIsCACompatible(&search_result->locator, &is_ca_compatible);
                NAT_SET_BOOLEAN(env, jni_pdl_event, isCACompatible, is_ca_compatible);
#endif/* FEATURE_XTV_TWO_STEP_INIT */

                if(TRUE == search_result->result_elem.recorded_result_info.remind_status)
                {
                    NAT_SET_INT(env, jni_pdl_event, evtStatus, search_result->result_elem.recorded_result_info.remind_status);
                }
                else if(TRUE == search_result->result_elem.recorded_result_info.record_status)
                {
                    NAT_SET_INT(env, jni_pdl_event, evtStatus, search_result->result_elem.recorded_result_info.record_status);
                }
                else if(TRUE == search_result->result_elem.recorded_result_info.is_download_event)
                {
                    NAT_SET_INT(env, jni_pdl_event, evtStatus, search_result->result_elem.recorded_result_info.download_status);
                }

                NAT_SET_INT(env, jni_pdl_event, contentStatus, search_result->result_elem.recorded_result_info.content_status);
                NAT_SET_INT(env, jni_pdl_event, contentType, search_result->result_elem.recorded_result_info.content_classification_type);
                NAT_SET_INT(env, jni_pdl_event, diskEstimatedSize, search_result->result_elem.recorded_result_info.disk_estimated_size);
                NAT_SET_INT(env, jni_pdl_event, recordReason, search_result->result_elem.recorded_result_info.result_justification);
                NAT_SET_LONG_FROM_CINT(env, jni_pdl_event, exhibitionTime, search_result->result_elem.recorded_result_info.exhibition_time);
            }
            else
            {
                NAT_SET_INT(env, jni_pdl_event, evtBookingType, search_result->result_elem.recorded_result_info.booking_type);
                NAT_SET_INT(env, jni_pdl_event, isViewed, search_result->result_elem.recorded_result_info.is_viewed);
                NAT_SET_INT(env, jni_pdl_event, diskStoreType, search_result->result_elem.recorded_result_info.is_resident);
                if(TRUE == search_result->result_elem.recorded_result_info.remind_status)
                {
                    NAT_SET_INT(env, jni_pdl_event, evtStatus, search_result->result_elem.recorded_result_info.remind_status);
                }
                else if(TRUE == search_result->result_elem.recorded_result_info.record_status)
                {
                    NAT_SET_INT(env, jni_pdl_event, evtStatus, search_result->result_elem.recorded_result_info.record_status);
                }
                else if(TRUE == search_result->result_elem.recorded_result_info.is_download_event)
                {
                    NAT_SET_INT(env, jni_pdl_event, evtStatus, search_result->result_elem.recorded_result_info.download_status);
                }

                NAT_SET_INT(env, jni_pdl_event, contentStatus, search_result->result_elem.recorded_result_info.content_status);
                NAT_SET_INT(env, jni_pdl_event, contentType, search_result->result_elem.recorded_result_info.content_classification_type);
                NAT_SET_INT(env, jni_pdl_event, diskEstimatedSize, search_result->result_elem.recorded_result_info.disk_estimated_size);
                NAT_SET_INT(env, jni_pdl_event, recordReason, search_result->result_elem.recorded_result_info.result_justification);
                NAT_SET_LONG_FROM_CINT(env, jni_pdl_event, exhibitionTime, search_result->result_elem.recorded_result_info.exhibition_time);
            }

            NAT_SET_INT(env, jni_pdl_event, isSeriesEvent, (search_result->result_elem.recorded_result_info.series_id != 0) ? JNI_TRUE : JNI_FALSE);
            NAT_SET_INT(env, jni_pdl_event, price, search_result->result_elem.recorded_result_info.price);
            NAT_SET_INT(env, jni_pdl_event, eventResolutionType, (jint)search_result->result_elem.recorded_result_info.event_resolution_type);
            NAT_SET_INT(env, jni_pdl_event, evtServiceType, (jint)search_result->result_elem.recorded_result_info.service_type);

            NAT_SET_OBJECT(env, jni_pdl_event, thumbnailURL, NAT_SIG_JSTRING, jThumbnailUrl);
            NAT_SET_OBJECT(env, jni_pdl_event, evtName, NAT_SIG_JSTRING, jEventName);
            NAT_SET_INT(env, jni_pdl_event, starRating, search_result->result_elem.recorded_result_info.star_rating);

            NAT_SET_INT(env, jni_pdl_event, yearOfRelease, search_result->result_elem.recorded_result_info.year_of_release);
            NAT_SET_INT(env, jni_pdl_event, contentSourcetype, CONTENT_SOURCE_TYPE_DOWNLOADED_EVENT);

            NAT_SET_INT(env, jni_pdl_event, suspendedReasonCode, (jint)search_result->result_elem.recorded_result_info.suspended_reason_code);

            if (OK == status)
            {
                jni_pdl_event = (JNI_PDL_EVENT_IMPL_OBJREF)NAT_GET_OBJREF(env, jEventObj);
                if (jni_pdl_event != NULLVAL)
                {
                    dvb_str.dvb_charset = determineUnicodePageEx(dvb_str.dvb_string);
                    NATDVBSTRINGUTIL_SerialiseDVBStringFromEngineDVBString(env,NAT_GET_OBJECT(env,
                                                                              jni_pdl_event,
                                                                              evtNameDvbStr,
                                                                              "Lcom/nds/core/epg/appbase/DVBStringImpl;"),&dvb_str);
                }
            }
            UpdateDownloadEventParentLocator(env, jEventObj, search_result);

            /* Here the status is overridden with OK, because search should not fail,
               even if extracting tile from search result returns ERROR. */
            status = OK;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("SerialiseBroadcastSearchEvent: (jni_pdl_event == NULL)"));
    }

    /* Serialize PDL Info */
    if(OK == status)
    {
        if(ORIGIN_TYPE_LOCAL == search_result->locator.origin_type)
        {
            /* Get the PDL info from XTV. */
            xstatus = ENGAPIXtvEimGetPDLEventInfo(&search_result->locator, &pdl_info);

            CREATE_TEMP_UTF8_JAVA_STRING(env, jContentUrl, pdl_info.url);
            jni_pdl_event = (JNI_PDL_EVENT_IMPL_OBJREF)NAT_GET_OBJREF(env, jEventObj);
            if (jni_pdl_event != NULLVAL && jContentUrl != NULLVAL)
            {
                NAT_SET_OBJECT(env, jni_pdl_event, contentURL, NAT_SIG_JSTRING, jContentUrl);
                /* PDL specific informations. */
                NAT_SET_INT(env, jni_pdl_event, progressivePlaybackOption , pdl_info.progressive_playback_option);
                NAT_SET_INT(env, jni_pdl_event, contentType, (jint)pdl_info.content_type);

            }
            else
            {
                status = ERROR;
                EPGE_ERROR_DBG(("SerialiseBroadcastSearchEvent: (jni_pdl_event == NULL)"));
            }
            RELEASE_TEMP_JAVA_STRING(env, jContentUrl);
        }
    }

    /* Clear the persistent flag from the created java string. */
    CLEAR_PERSISTENT_FLAG(env, jThumbnailUrl);
    CLEAR_PERSISTENT_FLAG(env, jEventName);

    return status;
}

static STATUS SerialiseAssetInfo(_in_ NatEnv *env, _in_out_ jobject jAssetInfoObj,
    _in_ DP_SEARCH_RESULT_ELEM *search_result)
{
    JNI_ASSET_INFO_OBJREF jni_asset_info = NULLVAL;
    jbyteArray jEpgInfoBits = 0;
    STATUS status = ERROR;

    if ((jAssetInfoObj != 0) && (search_result != NULL))
    {
        CREATE_TEMP_JAVA_BYTEARRAY(env, jEpgInfoBits,
            search_result->result_elem.on_demand_result_info.epg_info_bits);

        jni_asset_info = (JNI_ASSET_INFO_OBJREF)NAT_GET_OBJREF(env, jAssetInfoObj);
        if (jni_asset_info != NULLVAL)
        {
            NAT_SET_INT(env, jni_asset_info, rank, search_result->result_elem.on_demand_result_info.rank);
            NAT_SET_INT(env, jni_asset_info, endTime, search_result->result_elem.on_demand_result_info.end_time);
            NAT_SET_INT(env, jni_asset_info, groupType, search_result->result_elem.on_demand_result_info.group_type);

            if (search_result->result_elem.on_demand_result_info.info_bit_length > 0)
            {
                NAT_SET_OBJECT(env, jni_asset_info, epgInfoBits, NAT_SIG_JBYTE_ARR, jEpgInfoBits);
            }
            status = OK;
        }
        RELEASE_TEMP_JAVA_BYTEARRAY(env, jEpgInfoBits);
    }
    return status;
}

static STATUS SerialiseOnDemandSearchEvent(_in_ NatEnv *env, _in_out_ jobject jEventObj,
    _in_ DP_SEARCH_RESULT_ELEM *search_result)
{
    JNI_IP_EVENT_IMPL_OBJREF jni_ip_event = NULLVAL;
    jstring jEvtTitle = 0;
    jstring jThumbnailUrl = 0;
    jstring jEpisodeTitle = 0;
    UBYTE si_data = 0;
    UBYTE event_genre = 0;
    STATUS status = ERROR;
    XSTREAM_DEFINITION_TYPE video_format = 0;

    EPGE_DBG(("SerialiseDPOnDemandSearchEvent: programme_id: [%x]",
        search_result->locator.loc.ip_evt_loc.programme_id));
    EPGE_DBG(("SerialiseDPOnDemandSearchEvent: content_identifier: [%s]",
        search_result->locator.content_identifier));

    jEvtTitle = JavaStringFromCByteArray(env, search_result->result_elem.on_demand_result_info.title);

    /* Set the Persistemt Flag for Java string created */
    SET_PERSISTENT_FLAG(env, jEvtTitle);

    jThumbnailUrl = JavaStringFromUTF8ByteArray(env, search_result->result_elem.on_demand_result_info.thumbnail_url);

    /* Set the Persistemt Flag for Java string created */
    SET_PERSISTENT_FLAG(env, jThumbnailUrl);

    jEpisodeTitle = JavaStringFromCByteArray(env, search_result->result_elem.on_demand_result_info.episode_title);

    /* Set the Persistemt Flag for Java string created */
    SET_PERSISTENT_FLAG(env, jEpisodeTitle);

    jni_ip_event = (JNI_IP_EVENT_IMPL_OBJREF)NAT_GET_OBJREF(env, jEventObj);
    if (jni_ip_event != NULLVAL)
    {
        event_genre = COMPUTE_GENRE(search_result->result_elem.on_demand_result_info.main_genre,
                                    search_result->result_elem.on_demand_result_info.sub_genre);

        NATSI_SerialiseGenericEventCategoryImplObj(env,
                                                   NAT_GET_OBJECT(env, jni_ip_event,
                                                                  evtCategory,
                                                                  "Lcom/nds/core/epg/si/event/DVBEventCategoryImpl;"),
                                                   &event_genre);

        NAT_SET_INT(env, jni_ip_event, evtProgID, search_result->locator.loc.ip_evt_loc.programme_id);

        NAT_SET_OBJECT(env, jni_ip_event, evtName, NAT_SIG_JSTRING, jEvtTitle);

        NAT_SET_INT(env, jni_ip_event, groupProgID, search_result->locator.loc.ip_evt_loc.group_programme_id);
        NAT_SET_INT(env, jni_ip_event, evtDuration, search_result->result_elem.on_demand_result_info.duration);
        NAT_SET_INT(env, jni_ip_event, evtRating, search_result->result_elem.on_demand_result_info.parental_rating);
        NAT_SET_INT(env, jni_ip_event, evtStartTime, search_result->result_elem.on_demand_result_info.start_time);
        NAT_SET_INT(env, jni_ip_event, evtCatID, search_result->locator.loc.ip_evt_loc.catalogue_id);

        si_data = search_result->result_elem.on_demand_result_info.content_bits;
        NAT_SET_INT(env, jni_ip_event, evtUserNibble, (jint)si_data);
        NAT_SET_INT(env, jni_ip_event, evtContent, (jint)si_data);
        NAT_SET_INT(env, jni_ip_event, price, search_result->result_elem.on_demand_result_info.price);

        NAT_SET_OBJECT(env, jni_ip_event, thumbnailURL, NAT_SIG_JSTRING, jThumbnailUrl);
        NAT_SET_OBJECT(env, jni_ip_event, episodeTitle, NAT_SIG_JSTRING, jEpisodeTitle);

        NAT_SET_INT(env, jni_ip_event, starRating, search_result->result_elem.on_demand_result_info.star_rating);
        NAT_SET_INT(env, jni_ip_event, yearOfRelease, search_result->result_elem.on_demand_result_info.year_of_release);
        NAT_SET_LONG_FROM_CINT(env, jni_ip_event, exhibitionTime, search_result->result_elem.on_demand_result_info.exhibition_time);

        if (search_result->result_elem.on_demand_result_info.result_attrib & GSA_RESULT_ATTRIB_SD)
        {
            video_format = XSTREAM_DEFINITION_TYPE_VIDEO_SD;
        }
        else if (search_result->result_elem.on_demand_result_info.result_attrib & GSA_RESULT_ATTRIB_HD)
        {
            video_format = XSTREAM_DEFINITION_TYPE_VIDEO_HD;
        }
        else if (search_result->result_elem.on_demand_result_info.result_attrib & GSA_RESULT_ATTRIB_3D)
        {
            video_format = XSTREAM_DEFINITION_TYPE_VIDEO_3D;
        }
        else if (search_result->result_elem.on_demand_result_info.result_attrib & GSA_RESULT_ATTRIB_UHD_4K)
        {
            video_format = XSTREAM_DEFINITION_TYPE_VIDEO_UHD_4K;
        }
        else if (search_result->result_elem.on_demand_result_info.result_attrib & GSA_RESULT_ATTRIB_UHD_HDR10)
        {
            video_format = XSTREAM_DEFINITION_TYPE_VIDEO_UHD_HDR10;
        }
        else if (search_result->result_elem.on_demand_result_info.result_attrib & GSA_RESULT_ATTRIB_UHD_HDR10_PLUS)
        {
            video_format = XSTREAM_DEFINITION_TYPE_VIDEO_UHD_HDR10_PLUS;
        }
        else if (search_result->result_elem.on_demand_result_info.result_attrib & GSA_RESULT_ATTRIB_UHD_HLG)
        {
            video_format = XSTREAM_DEFINITION_TYPE_VIDEO_UHD_HLG;
        }
        NAT_SET_INT(env, jni_ip_event, eventResolutionType, video_format);

        status = SerialiseAssetInfo(env,
                                    NAT_GET_OBJECT(env, jni_ip_event, assetInfo,
                                                   "Lcom/nds/epg/xtvsi/AssetInfo;"),
                                    search_result);

        /* Serialise IP Event Locator*/
        NATLOCATOR_SerialiseLocatorFromEngineLocator(env, NAT_GET_OBJECT(env,
                                                                    jni_ip_event,
                                                                    evtLoc,
                                                                    "Lcom/nds/core/epg/si/event/IPEventLocatorImpl;"),
                                                                    &(search_result->locator));
        UpdateIPEventParentLocator(env, jEventObj, search_result);
    }
    /* Clear the persistent flag from the created java string. */
    CLEAR_PERSISTENT_FLAG(env, jEvtTitle);
    CLEAR_PERSISTENT_FLAG(env, jThumbnailUrl);
    CLEAR_PERSISTENT_FLAG(env, jEpisodeTitle);
    DeAllocateOnDemandHeapElement(search_result);

    return status;
}

/*
 * De allocate title,episode-title memory which was created
 * while updating result element. Please refer(GetGlobalSearchVODContent).
 */
static void DeAllocateOnDemandHeapElement( _in_ DP_SEARCH_RESULT_ELEM *search_result)
{
    EPGE_DBG(("Enter:DeAllocateOnDemandHeapElement"));

    if(NULL != search_result)
    {
        if(NULL != search_result->result_elem.on_demand_result_info.title)
        {
            DP_Free(search_result->result_elem.on_demand_result_info.title);
        }
        if(NULL != search_result->result_elem.on_demand_result_info.episode_title)
        {
            DP_Free(search_result->result_elem.on_demand_result_info.episode_title);
        }
    }
    EPGE_DBG(("Exit:DeAllocateOnDemandHeapElement"));

}

static STATUS SerialiseGroupContentSearchEvent(_in_ NatEnv *env, _in_out_ jobject jContentObj,
    _in_ DP_SEARCH_RESULT_ELEM *search_result)
{
    JNI_GROUP_CONTENT_REF jni_group_content = NULLVAL;
    UBYTE parent_locator[EPGE_MAX_LOCATOR_URI_LENGTH] = {0};
    LOCATOR locator = {0};
    jstring jTitle = 0;
    jstring jThumbnailUrl = 0;
    jstring jChannelName = 0;
    STATUS status = ERROR;
    BOOLEAN is_locked = FALSE;

    EPGE_DBG(("SerialiseDPGroupContentSearchEvent: group_id: [%s]",
        search_result->locator.content_identifier));

    /* changed from JavaStringFromCByteArray to handle the delimiter parsing for group name*/
    jTitle = GetGroupNameFromSearchResult(env, search_result);
    /* Set the Persistemt Flag for Java string created */
    SET_PERSISTENT_FLAG(env, jTitle);

    jThumbnailUrl = JavaStringFromUTF8ByteArray(env, search_result->result_elem.group_content_result_info.thumbnail_url);
    /* Set the Persistemt Flag for Java string created */
    SET_PERSISTENT_FLAG(env, jThumbnailUrl);

    jChannelName = JavaStringFromCByteArray(env, search_result->result_elem.group_content_result_info.channel_name);
    /* Set the Persistemt Flag for Java string created */
    SET_PERSISTENT_FLAG(env, jChannelName);

    jni_group_content = (JNI_GROUP_CONTENT_REF)NAT_GET_OBJREF(env, jContentObj);
    if (jni_group_content != NULLVAL)
    {
        /* Serialise Group Content Locator*/
        NATLOCATOR_SerialiseLocatorFromEngineLocator(env, NAT_GET_OBJECT(env,
                                                                    jni_group_content,
                                                                    loc,
                                                                    "Lcom/nds/core/epg/appbase/LocatorImpl;"),
                                                                    &(search_result->locator));

        jni_group_content = (JNI_GROUP_CONTENT_REF)NAT_GET_OBJREF(env, jContentObj);
        if (jni_group_content != NULLVAL)
        {
            status = OK;
            NAT_SET_OBJECT(env, jni_group_content, title, NAT_SIG_JSTRING, jTitle);
            NAT_SET_OBJECT(env, jni_group_content, channelName, NAT_SIG_JSTRING, jChannelName);
            NAT_SET_INT(env, jni_group_content, parentalRating, search_result->result_elem.group_content_result_info.parental_rating);
            NAT_SET_INT(env, jni_group_content, contentBits, search_result->result_elem.group_content_result_info.content_bits);
            NAT_SET_OBJECT(env, jni_group_content, thumbnailURL, NAT_SIG_JSTRING, jThumbnailUrl);
            NAT_SET_INT(env, jni_group_content, starRating, search_result->result_elem.group_content_result_info.star_rating);
            NAT_SET_INT(env, jni_group_content, yearOfRelease, search_result->result_elem.group_content_result_info.year_of_release);
            NAT_SET_INT(env, jni_group_content, lastEpRecDur, search_result->result_elem.group_content_result_info.recorded_duration);
            NAT_SET_INT(env, jni_group_content, channelNumber, search_result->result_elem.group_content_result_info.channel_number);
            NAT_SET_INT(env, jni_group_content, groupType, search_result->result_elem.group_content_result_info.group_type);
            NAT_SET_INT(env, jni_group_content, seriesId, search_result->result_elem.group_content_result_info.series_id);
            NAT_SET_INT(env, jni_group_content, seasonNumber, search_result->result_elem.group_content_result_info.season_num);
            NAT_SET_INT(env, jni_group_content, numberOfMembers, search_result->result_elem.group_content_result_info.nb_members);
            NAT_SET_INT(env, jni_group_content, mainGenre, search_result->result_elem.group_content_result_info.main_genre);
            NAT_SET_INT(env, jni_group_content, subGenre, search_result->result_elem.group_content_result_info.sub_genre);

            is_locked = search_result->result_elem.group_content_result_info.lock_status != 0 ? TRUE:FALSE;
            NAT_SET_BOOLEAN(env, jni_group_content, lockStatus, is_locked);
            NAT_SET_LONG_FROM_CINT(env, jni_group_content, exhibitionTime, search_result->result_elem.group_content_result_info.exhibition_time);

            if (NULL != search_result->result_elem.group_content_result_info.parent_group_id)
            {
                EPGE_DBG(("SerialiseGroupContentSearchEvent: parent_group_id: [%s]",
                    search_result->result_elem.group_content_result_info.parent_group_id));

                status = APPBASE_GetLocatorFromCU(search_result->result_elem.group_content_result_info.parent_group_id, &locator);
                if (OK == status)
                {
                    /* Serialize the locator. */
                    NATLOCATOR_SerialiseLocatorFromEngineLocator(env,
                                                                NAT_GET_OBJECT(env,
                                                                jni_group_content,
                                                                parentLoc,
                                                                "Lcom/nds/core/epg/appbase/LocatorImpl;"),
                                                                &locator);
                }
            }
            else
            {
                NAT_SET_OBJECT(env, jni_group_content, parentLoc, "Lcom/nds/core/epg/appbase/LocatorImpl;", (jstring)NULLVAL);
            }
        }
    }
    /* Clear the persistent flag from the created java string. */
    CLEAR_PERSISTENT_FLAG(env, jTitle);
    CLEAR_PERSISTENT_FLAG(env, jThumbnailUrl);
    CLEAR_PERSISTENT_FLAG(env, jChannelName);

    return status;
}

static jstring GetGroupNameFromSearchResult(_in_ NatEnv *env, _in_ DP_SEARCH_RESULT_ELEM *search_result)
{
    jstring jTitle = 0;
    UBYTE group_content_title[MAX_SERIES_EVENT_NAME] = {0};
    UBYTE group_name[MAX_SERIES_EVENT_NAME] = {0};
    UBYTE *utf8_str = NULL;
    ULONG utf8_str_len = 0;
    STATUS status = ERROR;

    /* As of now the parsing for UTF8 will b done for HOME_NETWROK and LOCAL origin types
     The same can be extended later for other use cases like VOD assets group listing */
    if (((search_result->locator.origin_type == ORIGIN_TYPE_HOME_NETWORK)
        || (search_result->locator.origin_type == ORIGIN_TYPE_LOCAL))
        && ((search_result->result_elem.group_content_result_info.group_type == GSA_GROUP_TYPE_SERIES)
        || (search_result->result_elem.group_content_result_info.group_type == GSA_GROUP_TYPE_PUSH)
        || (search_result->result_elem.group_content_result_info.group_type == GSA_GROUP_TYPE_SERIES_NAME)
        || (search_result->result_elem.group_content_result_info.group_type == GSA_GROUP_TYPE_SIGNUP)))
    {
           status = ENGAPICmcUtilGetUtf8StringFromDvbString(search_result->result_elem.group_content_result_info.title, &utf8_str, &utf8_str_len);

           if (status == OK)
           {
               status |= ENGAPIXtvSignupExtractGroupNameFromUTF8EncodedString(
                            (XUCHAR *)utf8_str, (XUCHAR *)group_name);
               jTitle = JavaStringFromUTF8ByteArray(env, group_name);
               if (utf8_str != NULL )
               {
                   APIFree(utf8_str);
               }
           }
           else
          {
                EPGE_DBG(("GetGroupNameFromSearchResult: Group name extraction failed."));
          }
    }
    else
    {
         jTitle = JavaStringFromCByteArray(env, search_result->result_elem.group_content_result_info.title);
    }

    return jTitle;
}

static STATUS SerialiseSearchEvent(_in_ NatEnv *env, _in_out_ jobject jEventObj,
    _in_ DP_SEARCH_RESULT_ELEM *search_result)
{
    STATUS status = ERROR;

    if ((jEventObj != 0) && (search_result != NULL))
    {
        if (search_result->result_source_type == CONTENT_SOURCE_TYPE_BROADCAST_EVENT)
        {
            status = SerialiseBroadcastSearchEvent(env, jEventObj, search_result);
        }
        else if (search_result->result_source_type == CONTENT_SOURCE_TYPE_RECORDED_EVENT)
        {
            status = SerialiseRecordedSearchEvent(env, jEventObj, search_result);
        }
        else if (search_result->result_source_type == CONTENT_SOURCE_TYPE_DOWNLOADED_EVENT)
        {
            status = SerialiseDownloadedSearchEvent(env, jEventObj, search_result);
        }
        else if ((search_result->result_source_type == CONTENT_SOURCE_TYPE_VOD_ASSET) ||
                 (search_result->result_source_type == CONTENT_SOURCE_TYPE_PDL_ASSET) ||
                 (search_result->result_source_type == CONTENT_SOURCE_TYPE_CATCHUP_TV_ASSET) ||
                 (search_result->result_source_type == CONTENT_SOURCE_TYPE_RESTART_TV_ASSET))
        {
            status = SerialiseOnDemandSearchEvent(env, jEventObj, search_result);
        }
        else if (search_result->result_source_type == CONTENT_SOURCE_TYPE_GROUP_ASSET)
        {
            status = SerialiseGroupContentSearchEvent(env, jEventObj, search_result);
        }
#ifdef FEATURE_MEDIA_EXTENDER
        else if (search_result->result_source_type == CONTENT_SOURCE_TYPE_DLNA_ASSET)
        {
            status = NATDLNA_ComposeHNDObject(env, jEventObj,
                        &(search_result->result_elem.dlna_result_info));
        }
#endif /* #ifdef FEATURE_MEDIA_EXTENDER */
#ifdef FEATURE_GSA_PURCHASE_HISTORY
        else if (search_result->result_source_type == CONTENT_SOURCE_TYPE_PURCHASE_HISTORY)
        {
            status = SerialisePurchaseHistorySearchEvent(env, jEventObj, search_result);
        }
#endif

    }

    return status;
}

#ifdef FEATURE_GSA_PURCHASE_HISTORY
static STATUS SerialisePurchaseHistorySearchEvent(_in_ NatEnv *env, _in_out_ jobject jEventObj,
    _in_ DP_SEARCH_RESULT_ELEM *search_result)
{
    JNI_HEP_HISTORY_INFO_OBJREF jni_hep_history_info = NULLVAL;
    jstring jEvtTitle = 0;
    jstring jPrice = 0;
    STATUS status = ERROR;

    jEvtTitle = JavaStringFromCByteArray(env, search_result->result_elem.purchase_history_result_info.content_name);

    /* Set the Persistemt Flag for Java string created */
    SET_PERSISTENT_FLAG(env, jEvtTitle);


    jPrice = JavaStringFromCByteArray(env, search_result->result_elem.purchase_history_result_info.price);

    /* Set the Persistemt Flag for Java string created */
    SET_PERSISTENT_FLAG(env, jPrice);

    jni_hep_history_info = (JNI_HEP_HISTORY_INFO_OBJREF)NAT_GET_OBJREF(env, jEventObj);

    if (0 != jni_hep_history_info)
    {
        NAT_SET_OBJECT(env, jni_hep_history_info, jPrice, NAT_SIG_JSTRING, jPrice);
        NAT_SET_OBJECT(env, jni_hep_history_info, jEventName, NAT_SIG_JSTRING, jEvtTitle);
        NAT_SET_LONG_FROM_CINT(env,jni_hep_history_info,jPurchaseDate,search_result->result_elem.purchase_history_result_info.purchase_date);
        NAT_SET_LONG_FROM_CINT(env,jni_hep_history_info,jExpirationDate,search_result->result_elem.purchase_history_result_info.expiry_date);
        status = OK;
    }

    /* Clear the persistent flag from the created java string. */
    CLEAR_PERSISTENT_FLAG(env, jEvtTitle);
    CLEAR_PERSISTENT_FLAG(env, jPrice);

    return status;
}
#endif

static GS_STATUS PopulateJavaSearchResultObjectArray(_in_ NatEnv *env, _in_ USHORT list_size,
    _in_ DP_SEARCH_RESULT_ELEM *search_result_array, _in_out_ jobjectArray jGlobalSearchResultList)
{
    USHORT count = 0;
    JNI_SEARCH_RESULT_REF jni_search_result = NULLVAL;
    GS_STATUS status = GS_STATUS_NOT_OK;
    jobject jGlobalSearchResult = 0;
    jlong jResutAttr = { 0 };

    if (jGlobalSearchResultList != 0)
    {
        /* Get the individual object and serialize them. */
        for (count = 0; count < list_size; count++)
        {
            jGlobalSearchResult = NAT_GET_OBJECTARRAY_ELEMENT(env, jGlobalSearchResultList, count);
            jni_search_result = (JNI_SEARCH_RESULT_REF)NAT_GET_OBJREF(env, jGlobalSearchResult);
            if (jni_search_result != NULLVAL)
            {
                NAT_SET_INT(env, jni_search_result, relevancyScore, search_result_array[count].relevency_score);
                NAT_SET_BOOLEAN(env, jni_search_result, isCollapsed, search_result_array[count].is_collapsed);

                jResutAttr = NAT_GET_LONG(env, jni_search_result, resultAttributes);
                SerialiseResultAttributes(env, &jResutAttr, &search_result_array[count]);
                NAT_SET_LONG(env, jni_search_result, resultAttributes, jResutAttr);

                /* Serialize the event object. */
                SerialiseSearchEvent(env,
                                     NAT_GET_OBJECT(env, jni_search_result, resultElement,
                                                    "Lcom/nds/core/content/Content;"),
                                     &search_result_array[count]);

                if (search_result_array[count].is_collapsed == TRUE)
                {
                    /* Serialize the collapsed info. */
                    SerialiseCollapsedResultInfo(env,
                                                 NAT_GET_OBJECT(env, jni_search_result,
                                                                collapsedInfo,
                                                                "Lcom/nds/epg/globalsearch/CollapsedInfo;"),
                                                 &search_result_array[count].collapsed_info);
                }

                status = GS_STATUS_OK;
            }
        } /* end for */
    }

    return status;
}

static GS_STATUS SerialiseSearchHistory(_in_ NatEnv *env, _in_ jint jSize,
    _in_out_ jobjectArray jSearchHistoryArr, _in_ SEARCH_HISTORY_INFO *search_history)
{
    GS_STATUS status = GS_STATUS_OK;
    USHORT count = 0;
    JNI_SEARCH_HISTORY_INFO_REF jni_search_history_info = NULLVAL;
    JNI_SORT_CRITERIA_REF jni_sort_criteria = NULLVAL;
    LOCATOR locator = {0};
    jstring jSearchString = 0;
    jstring jCountryOfProd = 0;
    jstring jBrodcasterName = 0;
    jstring jAudioLang = 0;
    jstring jSubLang = 0;
    jstring jAudioOrSubLang = 0;
    UBYTE lang[LANG_CODE_STR_LEN + 1] = {0};

    for (count = 0; count < jSize; count++)
    {
        jni_search_history_info =
            (JNI_SEARCH_HISTORY_INFO_REF)NAT_GET_OBJREF(env,
                                                        NAT_GET_OBJECTARRAY_ELEMENT(env,
                                                                                    jSearchHistoryArr,
                                                                                    count));
        if (jni_search_history_info != NULLVAL)
        {
            jni_sort_criteria =
                (JNI_SORT_CRITERIA_REF)NAT_GET_OBJREF(env,
                                                      NAT_GET_OBJECT(env,
                                                                     jni_search_history_info,
                                                                     sortCriteria,
                                                                     "Lcom/nds/epg/globalsearch/SortCriteria;"));
            if (jni_sort_criteria != NULLVAL)
            {
                NAT_SET_INT(env, jni_sort_criteria, order, search_history[count].sort_order);
                NAT_SET_INT(env, jni_sort_criteria, type, search_history[count].sort_type);
            }

            CREATE_TEMP_UTF8_JAVA_STRING(env, jSearchString, search_history[count].searched_string);
            CREATE_TEMP_UTF8_JAVA_STRING(env, jCountryOfProd, search_history[count].country_of_production);
            CREATE_TEMP_UTF8_JAVA_STRING(env, jBrodcasterName, search_history[count].broadcaster_name);

            memcpy(lang, search_history[count].audio_language.lang, LANG_CODE_STR_LEN);
            jAudioLang = JavaStringFromCByteArray(env, lang);
            SET_PERSISTENT_FLAG(env, jAudioLang);

            memcpy(lang, search_history[count].subtitle_language.lang, LANG_CODE_STR_LEN);
            jSubLang = JavaStringFromCByteArray(env, lang);
            SET_PERSISTENT_FLAG(env, jSubLang);

            memcpy(lang, search_history[count].audio_or_subtitle_language.lang, LANG_CODE_STR_LEN);
            jAudioOrSubLang = JavaStringFromCByteArray(env, lang);
            SET_PERSISTENT_FLAG(env, jAudioOrSubLang);

            jni_search_history_info =
                (JNI_SEARCH_HISTORY_INFO_REF)NAT_GET_OBJREF(env,
                                                            NAT_GET_OBJECTARRAY_ELEMENT(env,
                                                                                        jSearchHistoryArr,
                                                                                        count));
            if (jni_search_history_info != NULLVAL)
            {
                NAT_SET_OBJECT(env, jni_search_history_info, searchString, NAT_SIG_JSTRING, jSearchString);
                NAT_SET_OBJECT(env, jni_search_history_info, countryOfProduction, NAT_SIG_JSTRING, jCountryOfProd);
                NAT_SET_OBJECT(env, jni_search_history_info, broadcasterName, NAT_SIG_JSTRING, jBrodcasterName);
                NAT_SET_OBJECT(env, jni_search_history_info, audioLanguage, NAT_SIG_JSTRING, jAudioLang);
                NAT_SET_OBJECT(env, jni_search_history_info, subtitleLanguage, NAT_SIG_JSTRING, jSubLang);
                NAT_SET_OBJECT(env, jni_search_history_info, audioOrSubtitleLanguage, NAT_SIG_JSTRING, jAudioOrSubLang);

                NAT_SET_LONG_FROM_CINT(env, jni_search_history_info, criteriaFlags,
                                       search_history[count].criteria);

                NAT_SET_INT(env, jni_search_history_info, source, search_history[count].source);
                NAT_SET_INT(env, jni_search_history_info, searchField, search_history[count].search_field);
                NAT_SET_INT(env, jni_search_history_info, mainCategory, search_history[count].main_genre);
                NAT_SET_INT(env, jni_search_history_info, subCategory, search_history[count].sub_genre);
                NAT_SET_INT(env, jni_search_history_info, minParentalRating, search_history[count].min_parental_rating);
                NAT_SET_INT(env, jni_search_history_info, maxParentalRating, search_history[count].max_parental_rating);
                NAT_SET_INT(env, jni_search_history_info, minStarRating, search_history[count].min_star_rating);
                NAT_SET_INT(env, jni_search_history_info, maxStarRating, search_history[count].max_star_rating);
                NAT_SET_INT(env, jni_search_history_info, contentType, search_history[count].content);
                NAT_SET_INT(env, jni_search_history_info, startTime, search_history[count].start_time);
                NAT_SET_INT(env, jni_search_history_info, endTime, search_history[count].end_time);
                NAT_SET_INT(env, jni_search_history_info, catalogueId, search_history[count].catalogue_id);
                NAT_SET_INT(env, jni_search_history_info, classificationId, search_history[count].classification_id);
                NAT_SET_INT(env, jni_search_history_info, posterMediaClassificationId, search_history[count].poster_media_classification_id);
                NAT_SET_INT(env, jni_search_history_info, thumbnailMediaClassificationId, search_history[count].thumbnail_classification_id);
                NAT_SET_INT(env, jni_search_history_info, endYearOfRelease, search_history[count].end_year_of_release);
                NAT_SET_INT(env, jni_search_history_info, startYearOfRelease, search_history[count].start_year_of_release);
                NAT_SET_LONG_FROM_CINT(env, jni_search_history_info, offerId, (jint)search_history[count].offer_id);

                NAT_SET_BOOLEAN(env, jni_search_history_info, isCollapseEnabled, search_history[count].is_collapse_enabled);
                NAT_SET_BOOLEAN(env, jni_search_history_info, subscriptionEntitlementEnabled, search_history[count].is_subscription_entitlement_enabled);
                NAT_SET_INT(env, jni_search_history_info, itemTypeMask, search_history[count].item_type_mask);
                NAT_SET_INT(env, jni_search_history_info, resultElementType, search_history[count].result_element_type);
                NAT_SET_INT(env, jni_search_history_info, groupType, search_history[count].group_type);

                locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                locator.loc.srv_ref.original_network_id = search_history[count].serv_ref.original_network_id;
                locator.loc.srv_ref.service_id = search_history[count].serv_ref.service_id;
                locator.loc.srv_ref.transport_stream_id = search_history[count].serv_ref.transport_stream_id;
                NATLOCATOR_SerialiseLocatorFromEngineLocator(env,
                                                             NAT_GET_OBJECT(env,
                                                                            jni_search_history_info,
                                                                            loc,
                                                                            "Lcom/nds/epg/appbase/Locator;"),
                                                             &locator);
            }
            else
            {
                EPGE_ERROR_DBG(("SerialiseSearchHistory: (jni_search_history_info == NULL)"));
                status = GS_STATUS_NOT_OK;
                break;
            }
            RELEASE_TEMP_JAVA_STRING(env, jSearchString);
            RELEASE_TEMP_JAVA_STRING(env, jCountryOfProd);
            RELEASE_TEMP_JAVA_STRING(env, jBrodcasterName);
            CLEAR_PERSISTENT_FLAG(env, jAudioLang);
            CLEAR_PERSISTENT_FLAG(env, jSubLang);
            CLEAR_PERSISTENT_FLAG(env, jAudioOrSubLang);
        }
        else
        {
            status = GS_STATUS_NOT_OK;
            break;
        }
    }

    return status;
}

static GS_STATUS DeSerializeDVRFilter(_in_ NatEnv *env,
    _in_ jobjectArray jDVRFilter, _in_out_ GLOBAL_SEARCH_FILTER *filter)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    JNI_DVR_FILTER_REF jni_dvr_filter = NULLVAL;
    USHORT count = 0;
    ULONG filter_mask = 0;

    filter->dvr_filter_list.num_of_filters = NAT_GET_ARRAY_LEN(env, jDVRFilter);

    if ((filter->dvr_filter_list.num_of_filters > 0) &&
        (filter->dvr_filter_list.num_of_filters <= MAX_NUMBER_DVR_FILTERS))
    {
        for (count = 0; count < filter->dvr_filter_list.num_of_filters; count++)
        {
            jni_dvr_filter = (JNI_DVR_FILTER_REF)NAT_GET_OBJREF(env,
                (NAT_GET_OBJECTARRAY_ELEMENT(env, jDVRFilter, count)));

            if (jni_dvr_filter != NULLVAL)
            {
                filter->dvr_filter_list.dvr_filters[count].event_status_mask= NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_dvr_filter, eventStatus));
                filter->dvr_filter_list.dvr_filters[count].booking_type = NAT_GET_INT(env, jni_dvr_filter, bookingType);
                filter->dvr_filter_list.dvr_filters[count].classification_type_mask= NAT_GET_INT(env, jni_dvr_filter, classificationType);
                filter_mask = filter->dvr_filter_list.dvr_filters[count].event_status_mask;
                COUNT_BITS_SET(filter_mask,
                    filter->dvr_filter_list.dvr_filters[count].nb_event_status_masks);

                EPGE_DBG(("DeSerializeDVRFilter: num_of_event_status_mask = %u",
                    filter->dvr_filter_list.dvr_filters[count].nb_event_status_masks));

                EPGE_DBG(("DeSerializeDVRFilter: Booking Type [%d], Event status [%ld], content type [%lu]",
                    filter->dvr_filter_list.dvr_filters[count].booking_type,
                    filter->dvr_filter_list.dvr_filters[count].event_status_mask,
                    filter->dvr_filter_list.dvr_filters[count].classification_type_mask));
                status = GS_STATUS_OK;
            }
        }
    }

    return status;
}

static GS_STATUS DeSerializeACDVRFilter(_in_ NatEnv *env,
    _in_ jobjectArray jDVRFilter, _in_out_ AUTOCOMPLETE_SEARCH_FILTER *filter)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    JNI_DVR_FILTER_REF jni_dvr_filter = NULLVAL;
    USHORT count = 0;
    ULONG filter_mask = 0;

    filter->dvr_filter_list.num_of_filters = NAT_GET_ARRAY_LEN(env, jDVRFilter);

    if ((filter->dvr_filter_list.num_of_filters > 0) &&
        (filter->dvr_filter_list.num_of_filters <= MAX_NUMBER_DVR_FILTERS))
    {
        for (count = 0; count < filter->dvr_filter_list.num_of_filters; count++)
        {
            jni_dvr_filter = (JNI_DVR_FILTER_REF)NAT_GET_OBJREF(env,
                (NAT_GET_OBJECTARRAY_ELEMENT(env, jDVRFilter, count)));

            if (jni_dvr_filter != NULLVAL)
            {
                filter->dvr_filter_list.dvr_filters[count].event_status_mask= NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_dvr_filter, eventStatus));
                filter->dvr_filter_list.dvr_filters[count].booking_type = NAT_GET_INT(env, jni_dvr_filter, bookingType);
                filter->dvr_filter_list.dvr_filters[count].classification_type_mask= NAT_GET_INT(env, jni_dvr_filter, classificationType);
                filter_mask = filter->dvr_filter_list.dvr_filters[count].event_status_mask;
                COUNT_BITS_SET(filter_mask,
                    filter->dvr_filter_list.dvr_filters[count].nb_event_status_masks);

                EPGE_DBG(("DeSerializeACDVRFilter: num_of_event_status_mask = %u",
                    filter->dvr_filter_list.dvr_filters[count].nb_event_status_masks));

                EPGE_DBG(("DeSerializeACDVRFilter: Booking Type [%d], Event status [%ld], content type [%lu]",
                    filter->dvr_filter_list.dvr_filters[count].booking_type,
                    filter->dvr_filter_list.dvr_filters[count].event_status_mask,
                    filter->dvr_filter_list.dvr_filters[count].classification_type_mask));
                status = GS_STATUS_OK;
            }
        }
    }

    return status;
}



static GS_STATUS DeSerializeContentOriginFilters(_in_ NatEnv *env,
    _in_ jobjectArray jOriginFilters, _in_out_ CONTENT_ORIGIN_FILTER_LIST *origin_filter_list)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    JNI_CONTENT_ORIGIN_FILTER_REF jni_origin_filter = NULLVAL;
    USHORT count = 0;
    jint *origin_types = NULLVAL;
    jsize num_of_entries = 0;
    ULONG indx = 0;
    jintArray jOriginTypes = 0;

    origin_filter_list->num_of_items = NAT_GET_ARRAY_LEN(env, jOriginFilters);

    if ((origin_filter_list->num_of_items > 0) &&
        (origin_filter_list->num_of_items <= MAX_NUMBER_CONTENT_ORIGIN_FILTERS))
    {
        for (count = 0; count < origin_filter_list->num_of_items; count++)
        {
            jni_origin_filter = (JNI_CONTENT_ORIGIN_FILTER_REF)NAT_GET_OBJREF(env,
                (NAT_GET_OBJECTARRAY_ELEMENT(env, jOriginFilters, count)));

            if (jni_origin_filter != NULLVAL)
            {
                origin_filter_list->origin_filter[count].source =
                    NAT_GET_INT(env, jni_origin_filter, source);

                EPGE_DBG(("DeSerializeContentOriginFilters: source = [%x]",
                    origin_filter_list->origin_filter[count].source));

                jOriginTypes = NAT_GET_OBJECT(env, jni_origin_filter, originTypes, NAT_SIG_JINT_ARR);

                if (jOriginTypes != 0)
                {
                    num_of_entries = NAT_GET_ARRAY_LEN(env, jOriginTypes);
                    origin_types = NAT_GET_INTARRAY_ELEMENTS(env, jOriginTypes);

                    if ((origin_types != NULL) && (num_of_entries > 0))
                    {
                        origin_filter_list->origin_filter[count].num_of_origins =
                            num_of_entries;

                        EPGE_DBG(("DeSerializeContentOriginFilters: num_of_origins = [%u]",
                            num_of_entries));
                        for (indx = 0; indx < num_of_entries; indx++)
                        {
                            origin_filter_list->origin_filter[count].origin[indx] =
                                origin_types[indx];
                            EPGE_DBG(("DeSerializeContentOriginFilters: origin_types[%d] = [%u]",
                                indx, origin_types[indx]));
                        }
                        NAT_RELEASE_INTARRAY_ELEMENTS(env, jOriginTypes, origin_types);
                    }
                }
                status = GS_STATUS_OK;
            }
        }
    }

    EPGE_DBG(("DeSerializeContentOriginFilters: num_of_items = %u",
        origin_filter_list->num_of_items));
    return status;
}

static GS_STATUS DeSerializeClassificationKeys(_in_ NatEnv *env,
    _in_ jobjectArray jClassificationKeys, _in_out_ GLOBAL_SEARCH_FILTER *filter)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    USHORT count = 0;
    USHORT num_keys = 0;
    num_keys = NAT_GET_ARRAY_LEN(env, jClassificationKeys);
    /* Will deallocate this memory for classification keys in NATGLOBALSEARCH_natSearchStart*/
    filter->classif_key_list.keys = (UBYTE *)DP_Malloc(num_keys * sizeof(UBYTE *));
    for (count=0; count < num_keys; count++)
    {
        filter->classif_key_list.keys[count] = (UBYTE *)DP_Malloc(EPGE_MAX_SEARCH_STRING_LEN * sizeof(UBYTE));
        status = JavaStringToUTF8ByteArray(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jClassificationKeys, count),
            (filter->classif_key_list.keys[count]), EPGE_MAX_SEARCH_STRING_LEN);
        if (status != GS_STATUS_OK)
        break;
    }
    filter->classif_key_list.num_keys = num_keys;
    return status;
}

static void UpdateIPEventParentLocator(_in_ NatEnv *env, _in_out_ jobject jEventObj,
    _in_ DP_SEARCH_RESULT_ELEM *search_result)
{
    JNI_IP_EVENT_IMPL_OBJREF jni_ip_event = NULLVAL;

    EPGE_DBG(("UpdateIPEventParentLocator:  Locator_type: [%d]",
        search_result->result_elem.on_demand_result_info.parent_locator.loc_type));

    jni_ip_event = (JNI_IP_EVENT_IMPL_OBJREF)NAT_GET_OBJREF(env, jEventObj);
    if (jni_ip_event != NULLVAL)
    {
        if (search_result->result_elem.on_demand_result_info.parent_locator.loc_type == LOCATOR_TYPE_GROUP_CONTENT)
        {
            NATLOCATOR_SerialiseLocatorFromEngineLocator(env, NAT_GET_OBJECT(env,
                                                jni_ip_event,
                                                parentLoc,
                                                "Lcom/nds/core/epg/appbase/LocatorImpl;"),
                                                &(search_result->result_elem.on_demand_result_info.parent_locator));
        }
        else
        {
           /* set the parent locator in IPevent class as 0 as this will not be part of Series.*/
            NAT_SET_OBJECT(env, jni_ip_event, parentLoc, "Lcom/nds/core/epg/appbase/LocatorImpl;", 0);
        }
    }
    return;
}

static void UpdateXTVEventParentLocator(_in_ NatEnv *env, _in_out_ jobject jEventObj,
    _in_ DP_SEARCH_RESULT_ELEM *search_result)
{
    JNI_XTV_EVENT_IMPL_OBJREF jni_xtv_event = NULLVAL;

    jni_xtv_event = (JNI_XTV_EVENT_IMPL_OBJREF)NAT_GET_OBJREF(env, jEventObj);
    if (jni_xtv_event != NULLVAL)
    {
        if (search_result->result_elem.recorded_result_info.parent_locator.loc_type == LOCATOR_TYPE_GROUP_CONTENT)
        {
            NATLOCATOR_SerialiseLocatorFromEngineLocator(env, NAT_GET_OBJECT(env,
                                                jni_xtv_event,
                                                parentLoc,
                                                "Lcom/nds/core/epg/appbase/LocatorImpl;"),
                                                &(search_result->result_elem.recorded_result_info.parent_locator));
        }
        else
        {
           /* set the parent locator in XTVevent class as 0 as this will not be part of Series.*/
            NAT_SET_OBJECT(env, jni_xtv_event, parentLoc, "Lcom/nds/core/epg/appbase/LocatorImpl;", 0);
        }
    }
    return;
}

static GS_STATUS PopulateJavaGridContentObjectArray(_in_ NatEnv *env,
    _in_ USHORT list_size, _in_ DP_SEARCH_RESULT_ELEM *search_result_array,
    _in_out_ jobjectArray jGridContentObjectList)
{
    USHORT count = 0;
    STATUS status = GS_STATUS_NOT_OK;
    jobject jContent = 0;

    if (jGridContentObjectList != 0)
    {
        /* Get the individual object and serialize them. */
        for (count = 0; count < list_size; count++)
        {
            jContent = NAT_GET_OBJECTARRAY_ELEMENT(env, jGridContentObjectList, count);
            if (jContent != 0)
            {
                SerialiseBroadcastSearchEvent(env, jContent, &search_result_array[count]);
                status = GS_STATUS_OK;
            }
        }
    }

    return status;
}

NATEXPORT jintArray NATCALL NATGLOBALSEARCH_natGetAggregateSize(_in_ NatEnv *env, _in_ jclass thisClass, _in_ jlong jSessionHandle, _in_ jint jPropertyType)
{
    EPGE_DBG(("NATGLOBALSEARCH_natGetAggregateSize:  Not implemented for EVODB"));
    return (jintArray)NULLVAL;
}

#endif /* FEATURE_GLOBAL_SEARCH */

