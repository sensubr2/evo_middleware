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
*  Task/Module Name  : GSA DVR Plug-In
*  File Name            : localsi_plugin_prv.c
*  Originated           : 15 - 09 - 2014
*
*  Description          : This File exposes the interfaces to be called by GSA
*
*
******************************************************************************/
/* private include files */
#include "localsi_plugin_prv.h"
#include "localsi_plugin_util.h"

/* UNDECIDED_TIME is used to define the event start time or duration of an
undecided event transmitted in ISDB Tb*/
#define UNDECIDED_TIME                              (1)

#define NIBBLE_IN_BYTE  (4)
#define NIBBLE_MASK     (0x0F)

static LOCALSI_PLUGIN_AUTOCOMPLETE_SESSION f_localsi_plugin_autocomplete_session[LOCALSI_PLUGIN_MAX_AUTOCOMPLETE_SESSIONS];
static LOCALSI_PLUGIN_SEARCH_SESSION f_localsi_plugin_search_session[LOCALSI_PLUGIN_MAX_SEARCH_SESSIONS];
static ULONG f_localsin_session_handle = 0;

typedef struct _local_si_plugin_cdb_wait_info
{
    GSA_SESSION_TYPE                         session_type;
    void                                      *session_handle;
    struct _local_si_plugin_cdb_wait_info   *next;
} LOCAL_SI_PLUGIN_CDB_WAIT_INFO;

static LOCAL_SI_PLUGIN_CDB_WAIT_INFO f_local_si_plugin_cdb_wait_info[LOCALSI_PLUGIN_MAX_SEARCH_SESSIONS+LOCALSI_PLUGIN_MAX_AUTOCOMPLETE_SESSIONS];

static LOCAL_SI_PLUGIN_CDB_WAIT_INFO *local_si_plugin_cdb_wait_list = NULL;

/*********************************************************************************/
/*Private Functions*/
/*********************************************************************************/

/**
 * Function Name : LOCALSI_PLUGIN_Prv_ValidateGsaSearchConfig
 * @brief        : This internal function parses the GSA search configuration structure.
 *
 **/
STATUS LOCALSI_PLUGIN_Prv_ValidateGsaSearchConfig(GSA_SEARCH_CONFIGURATIONS* search_config,
                                                                 UBYTE** search_string)
{
    STATUS status = NOT_OK;
    SYSTEMSTRING_Encoding result_string_encoding = SYSTEMSTRING_ENCODING_UNDEF;
    SYSTEMLANG_ISO639 result_string_lang = SYSTEMLANG_ANY;
    bool is_default_encoding = true;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_Prv_ValidateGsaSearchConfig");

    if (NULL != search_config)
    {
        *search_string = NULL;
        if (0 != ((GSA_SEARCH_STRING_FIELD_RESULT_NAME | GSA_SEARCH_STRING_FIELD_SYNOPSIS) &
                                                    search_config->search_string_info.string_fields))
        {
            /*there is a string field set */
            status = LOCALSI_PLUGIN_UtilsGetString(
                    (GSA_STRING_DATA*)(&(search_config->search_string_info.search_string)),
                    search_string,
                    &result_string_encoding,
                    &result_string_lang,
                    &is_default_encoding);
            if (OK == status)
            {
                if (NULL != search_string)
                {
                    LOCALSI_PLUGIN_INFO(("SEARCH_String is %s", *search_string));
                }
            }
        }
    }
    LOCALSI_PLUGIN_EXIT(status);
    return status;
}

STATUS LOCALSI_PLUGIN_Prv_ValidateStringField(GSA_SEARCH_CONFIGURATIONS* search_config)
{
    STATUS status = OK;
    UBYTE* search_string = NULL;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_Prv_ValidateStringField");
    if(NULL != search_config)
    {
        status = LOCALSI_PLUGIN_Prv_ValidateGsaSearchConfig(search_config, &search_string);
        if(search_string != NULL)
        {
            LOCALSI_PLUGIN_Free(search_string);
        }
    }
    LOCALSI_PLUGIN_EXIT(search_string);
    return status;
}

STATUS LOCALSI_PLUGIN_Prv_InitialiseSearchListCache(GSA_CDB_SEARCH_RESULT *search_results,ULONG *num_of_elements)
{
    STATUS status = ERROR;
    USHORT max_results = 0;
    USHORT loop_index = 0;
    UBYTE *event_name = NULL;

    if(num_of_elements != NULL)
    {
        max_results = *num_of_elements;
    }
    if (max_results > 0)
    {
        search_results->search_result_list = (CDB_SEARCH_RESULT *)LOCALSI_PLUGIN_Malloc(max_results * sizeof(CDB_SEARCH_RESULT));
        if (NULL != search_results->search_result_list)
        {
            event_name = (UBYTE*)LOCALSI_PLUGIN_Malloc(max_results * CDB_MAX_EVENT_NAME_LENGTH);
            if (NULL != event_name)
            {
                for (loop_index = 0; loop_index < max_results; loop_index++)
                {
                    search_results->search_result_list[loop_index].event_name = &(event_name[loop_index*CDB_MAX_EVENT_NAME_LENGTH]);
                }
                status = OK;
            }
            else
            {
                LOCALSI_PLUGIN_Free(search_results->search_result_list);
            }
        }
    }
    return status;
}

/**
 * Function Name : LOCALSI_PLUGIN_Prv_RetrieveResultInfo
 * @brief        : Retrieve each element to fill up GSA search result element
 *
 **/
STATUS LOCALSI_PLUGIN_Prv_RetrieveSearchResultInfo(ULONG search_handle,
                                                   GSA_RESULT_ELEM** gsa_result_element,
                                                   CDB_SEARCH_RESULT *search_result)
{
    STATUS              status = OK;
    GSA_RESULT_ELEM*    gsa_search_result = NULL;
    SYSTEMLANG_ISO639   language = SYSTEMLANG_ANY;
    SYSTEM_STATUS       sys_status = SYSTEMLANG_STATUS_INVALIDPARAM;
    GSA_SYSTEM_STRING   string_handle = SYSTEMSTRING_NULL_HANDLE;
    USHORT              byte_length = 0;
    CU_DVB_EVENT_REF    data_info = {0};
    NDS_TIME            nds_time = {0};
    ULONG               temp_evtStartTime = 0;
    uint8_t             *utf8_string = NULL;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_Prv_RetrieveSearchResultInfo");
    *gsa_result_element = GSA_API_GetResultElement(GSA_RESULT_TYPE_SEARCH_RESULT_ELEM);
    gsa_search_result = *gsa_result_element;

    if(gsa_search_result!=NULL)
    {
        memset(gsa_search_result, 0, sizeof(GSA_RESULT_ELEM));
        gsa_search_result->type = GSA_RESULT_ELEM_TYPE_SI_EVENT;
        gsa_search_result->relevancy_score = 0;
        gsa_search_result->is_collapsed = false;

        if(OK == (status = LOCALSI_PLUGIN_UtilsGetUtf8String(
                                       search_result->event_name,&language,
                                       &utf8_string,
                                       &byte_length)))
        {
            sys_status = SYSTEMSTRING_CreateLong(utf8_string,byte_length,
                                        SYSTEMSTRING_ENCODING_UTF8,
                                        language, TRUE,&string_handle);
            LOCALSI_PLUGIN_Free(utf8_string);
            if (sys_status != SYSTEMSTRING_STATUS_OK)
            {
                LOCALSI_PLUGIN_ERROR(("RetrieveSearchResultInfo SYSTEMSTRING_Create failed, status %u",sys_status));
                status = OK;
            }
        }
        else
        {
            status = OK;
            LOCALSI_PLUGIN_ERROR(("RetrieveSearchResultInfo: LOCALSI_PLUGIN_UtilsGetUtf8String returned [%d]",status));
        }

        data_info.event_id = search_result->event_reference.event_id;
        data_info.service_id = search_result->event_reference.service_id;
        data_info.transport_stream_id = search_result->event_reference.transport_stream_id;
        data_info.original_network_id = search_result->event_reference.original_network_id;
        gsa_search_result->elem.si_info.result_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        gsa_search_result->elem.si_info.result_name.string.system_string = string_handle;
        gsa_search_result->elem.si_info.date = search_result->event_start_day;
        gsa_search_result->elem.si_info.series_id = search_result->event_series_id;

        nds_time.mjd = search_result->event_start_day;
        nds_time.mutc = search_result->event_start_time;
        /*In case of some of the ISDBT events, start time and duration can
                be undecided. In that case we should not do conversion*/
        if(nds_time.mutc != UNDECIDED_TIME)
        {
            APINdsTimeToAnsiTimeType(&nds_time, (ULONG*)&temp_evtStartTime);
            gsa_search_result->elem.si_info.start_time = temp_evtStartTime;
        }
        else
        {
            gsa_search_result->elem.si_info.start_time = UNDECIDED_TIME;
        }

        if(search_result->event_duration != UNDECIDED_TIME)
        {
            gsa_search_result->elem.si_info.duration = (search_result->event_duration)* 1000;
        }
        else
        {
            gsa_search_result->elem.si_info.duration = UNDECIDED_TIME;
        }
        gsa_search_result->elem.si_info.parental_rating = search_result->event_parental_rating;
        gsa_search_result->elem.si_info.genre = (search_result->event_genre >> NIBBLE_IN_BYTE) & NIBBLE_MASK;
        gsa_search_result->elem.si_info.sub_genre = search_result->event_genre & NIBBLE_MASK;
        gsa_search_result->elem.si_info.content = search_result->event_content;
        LOCALSI_PLUGIN_INFO(("RetrieveSearchResultInfo date =%u,start_time =%u,duration =%u,"
            "parental_rating=%d,genre=%d,sub_genre=%d,content=%d\n",gsa_search_result->elem.si_info.date,
            gsa_search_result->elem.si_info.start_time,gsa_search_result->elem.si_info.duration,
            gsa_search_result->elem.si_info.parental_rating,gsa_search_result->elem.si_info.genre,
            gsa_search_result->elem.si_info.sub_genre,gsa_search_result->elem.si_info.content));

        CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL, CU_CONTENT_TYPE_LINEAR, &data_info,
                                                gsa_search_result->content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
    }
    LOCALSI_PLUGIN_EXIT(status);
    return status;
}


/**
 * Function Name : LOCALSI_PLUGIN_Prv_RetrieveAutoCompResultInfo
 * @brief        : Retrieve each element to fill up GSA search result element
 *
 **/
STATUS LOCALSI_PLUGIN_Prv_RetrieveAutoCompResultInfo(ULONG search_handle,
                                                   GSA_AUTOCOMPLETE_RESULT_ELEMENT**  auto_comp_res_element,
                                                   CDB_SEARCH_RESULT *search_result,
                                                   GSA_AUTOCOMPLETE_CTX_DATA*         ctx_data)
{
    STATUS                              cdb_status = NOT_OK;
    SYSTEMLANG_ISO639                   language = SYSTEMLANG_ANY;
    SYSTEM_STATUS                       sys_status = SYSTEMLANG_STATUS_INVALIDPARAM;
    USHORT                              byte_length = 0;
    GSA_AUTOCOMPLETE_RESULT_ELEMENT*    auto_comp_res = NULL;
    GSA_SYSTEM_STRING                   string_handle = SYSTEMSTRING_NULL_HANDLE;
    uint8_t                             *utf8_string = NULL;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_Prv_RetrieveAutoCompResultInfo");

    ctx_data = ctx_data;

    *auto_comp_res_element  = (GSA_AUTOCOMPLETE_RESULT_ELEMENT*)GSA_API_GetResultElement(
                                            GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM);
    if(*auto_comp_res_element != NULL)
    {
        auto_comp_res = *auto_comp_res_element;
        memset(auto_comp_res, 0, sizeof(GSA_AUTOCOMPLETE_RESULT_ELEMENT));

        /*Set result source and No Of results*/
        auto_comp_res->result_source = GSA_SEARCH_SOURCE_SI;
        auto_comp_res->nb_results = 1;

        /*Set result String Type and init to NULL*/
        auto_comp_res->result_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        auto_comp_res->result_name.string.system_string = SYSTEMSTRING_NULL_HANDLE;

        if(OK == (cdb_status = LOCALSI_PLUGIN_UtilsGetUtf8String(
                                        search_result->event_name,&language,
                                        &utf8_string,
                                        &byte_length)))
        {
            sys_status = SYSTEMSTRING_CreateLong(utf8_string,byte_length,
                                        SYSTEMSTRING_ENCODING_UTF8,
                                        language, TRUE,&string_handle);
            LOCALSI_PLUGIN_Free(utf8_string);
            if (sys_status == SYSTEMSTRING_STATUS_OK)
            {
                auto_comp_res->result_name.string.system_string = string_handle;
                cdb_status = OK;
            }
            else
            {
                LOCALSI_PLUGIN_ERROR(("RetrieveAutoCompResultInfo SYSTEMSTRING_Create failed, status %u",cdb_status));
            }
        }
        else
        {
            LOCALSI_PLUGIN_INFO(("RetrieveAutoCompResultInfo: LOCALSI_PLUGIN_UtilsGetUtf8String returned [%d]",cdb_status));
        }
    }
    if((OK != cdb_status) && (*auto_comp_res_element != NULL))
    {
        GSA_API_DestroyResultElement(*auto_comp_res_element,
                        GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM);
        *auto_comp_res_element = NULL;
    }

    LOCALSI_PLUGIN_EXIT(cdb_status);
    return cdb_status;
}

STATUS LOCALSI_PLUGIN_Prv_Get_Results(ULONG search_handle,
                                             CDB_SEARCH_RESULT* search_result,
                                             ULONG* num_of_elements,
                                             GSA_RESULT_SYSTEM_DLIST result_list,
                                             GSA_SESSION_TYPE session_type,
                                             void* ctx_data)
{
    void* gsa_result_element = NULL;
    STATUS status = ERROR;
    ULONG num_elements;
    ULONG ret_num_of_elements = 0;
    ULONG count = 0;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_Prv_Get_Results");
#ifdef ENABLE_GSA_LOCALSIPLUGIN_MEMORY_STATS
    LOCALSI_PLUGIN_UTIL_Print_MemoryStats(__FUNCTION__, __LINE__);
#endif
    num_elements = *num_of_elements;
    LOCALSI_PLUGIN_INFO(("Requesting %u results", num_elements));
    while (num_elements > 0)
    {
        if (NULL == gsa_result_element)
        {
            if (GSA_SESSION_TYPE_SEARCH == session_type)
            {
                status = LOCALSI_PLUGIN_Prv_RetrieveSearchResultInfo(search_handle,
                                                    (GSA_RESULT_ELEM**)(&gsa_result_element),
                                                     &search_result[count]);
                count++;
            }
            else if(GSA_SESSION_TYPE_AUTOCOMP == session_type)
            {
                status = LOCALSI_PLUGIN_Prv_RetrieveAutoCompResultInfo(search_handle,
                                     (GSA_AUTOCOMPLETE_RESULT_ELEMENT**)(&gsa_result_element),
                                     &search_result[count], (GSA_AUTOCOMPLETE_CTX_DATA*)ctx_data);
                count++;
            }

        }
        if (OK == status)
        {
            ret_num_of_elements++;
            status = LOCALSI_PLUGIN_ResultListAppendNode((void*)gsa_result_element, (SYSTEMUTIL_DLIST_List_t)result_list);
            if (status != OK)
            {
                LOCALSI_PLUGIN_ERROR(("LOCALSI_PLUGIN_ResultListAppendNode failed"));
            }
        }
        num_elements--;
        gsa_result_element = NULL;
    }
    LOCALSI_PLUGIN_INFO(("Returning %u results", ret_num_of_elements));
    if (NULL != gsa_result_element)
    {
        if (GSA_SESSION_TYPE_SEARCH == session_type)
        {
            GSA_API_DestroyResultElement((void*)gsa_result_element, GSA_RESULT_TYPE_SEARCH_RESULT_ELEM);
        }
    }
    if (ret_num_of_elements > 0)
    {
        *num_of_elements = ret_num_of_elements;
        status = OK;
    }
#ifdef ENABLE_GSA_LOCALSIPLUGIN_MEMORY_STATS
    LOCALSI_PLUGIN_UTIL_Print_MemoryStats(__FUNCTION__, __LINE__);
#endif
    LOCALSI_PLUGIN_EXIT(status);
    return status;
}

STATUS LOCALSI_PLUGIN_Prv_Retrieve_Results(ULONG search_handle,
                                                  ULONG retrieval_index,
                                                  ULONG *num_of_elements,
                                                  GSA_RESULT_SYSTEM_DLIST* result_list,
                                                  GSA_SESSION_TYPE session_type,
                                                  void* ctx_data)
{
    STATUS status = NOT_OK;
    GSA_CDB_SEARCH_RESULT search_results={0};
    USHORT num_elements;
    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_Prv_Retrieve_Results");
#ifdef ENABLE_GSA_LOCALSIPLUGIN_MEMORY_STATS
    LOCALSI_PLUGIN_UTIL_Print_MemoryStats(__FUNCTION__, __LINE__);
#endif
    status = LOCALSI_PLUGIN_Prv_InitialiseSearchListCache(&search_results,num_of_elements);
    if(OK == status)
    {
        if ((NULL != search_results.search_result_list) && (NULL != num_of_elements))
        {
            num_elements = (USHORT)*num_of_elements;
            status = APICDBGetSearchResults((TAG)search_handle, search_results.search_result_list, 0,
                                        retrieval_index, &num_elements);
            *num_of_elements = (ULONG)num_elements;
            if (0 != *num_of_elements)
            {
                status = LOCALSI_PLUGIN_ResultListCreate((SYSTEMUTIL_DLIST_List_t*)result_list);
                if (status == OK)
                {
                    status = LOCALSI_PLUGIN_Prv_Get_Results(search_handle, search_results.search_result_list, num_of_elements,
                                                    *result_list, session_type, ctx_data);
                }
                else
                {
                    LOCALSI_PLUGIN_ERROR(("LOCALSI_PLUGIN_ResultListCreate failed"));
                }
            }
        }
        else
        {
            LOCALSI_PLUGIN_INFO(("Invalid Search List Pointer"));
            status = NOT_OK;
        }
        LOCALSI_PLUGIN_Free(search_results.search_result_list->event_name);
        LOCALSI_PLUGIN_Free(search_results.search_result_list);
    }
    else
    {
        LOCALSI_PLUGIN_ERROR(("LOCALSI_PLUGIN_Prv_InitialiseSearchListCache %u",status));
    }
#ifdef ENABLE_GSA_LOCALSIPLUGIN_MEMORY_STATS
    LOCALSI_PLUGIN_UTIL_Print_MemoryStats(__FUNCTION__, __LINE__);
#endif
    LOCALSI_PLUGIN_EXIT(status);
    return status;
}

ULONG LOCALSI_PLUGIN_Prv_GenerateSessionHandle(void)
{
    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_Prv_GenerateSessionHandle");

    ++f_localsin_session_handle;

    if(0 == f_localsin_session_handle)
    {
        ++f_localsin_session_handle;
    }
    else if(0xFFFFFFFFU == f_localsin_session_handle)
    {
        f_localsin_session_handle += 2;
    }
    else
    {
        LOCALSI_PLUGIN_INFO(("The session handle has been generated"));
    }

    LOCALSI_PLUGIN_INFO((" generated handle %d", f_localsin_session_handle));

    LOCALSI_PLUGIN_EXIT(0);
    return(f_localsin_session_handle);
}

void LOCALSI_PLUGIN_Prv_GetFreeAutocompleteSession(LOCALSI_PLUGIN_AUTOCOMPLETE_SESSION **p_autcomplete_session)
{
    USHORT sess_index = 0U;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_Prv_GetFreeAutocompleteSession");

    LOCALSI_PLUGIN_MutexLock();

    for(sess_index = 0U; sess_index < LOCALSI_PLUGIN_MAX_AUTOCOMPLETE_SESSIONS; sess_index++)
    {
        if(!f_localsi_plugin_autocomplete_session[sess_index].in_use)
        {
            memset(&f_localsi_plugin_autocomplete_session[sess_index], 0x0, sizeof(LOCALSI_PLUGIN_AUTOCOMPLETE_SESSION));
            f_localsi_plugin_autocomplete_session[sess_index].in_use = true;
            f_localsi_plugin_autocomplete_session[sess_index].state = LOCALSI_PLUGIN_AC_STATE_CREATED;
            f_localsi_plugin_autocomplete_session[sess_index].session_handle = LOCALSI_PLUGIN_Prv_GenerateSessionHandle();
            *p_autcomplete_session = &f_localsi_plugin_autocomplete_session[sess_index];
            break;
        }
    }

    LOCALSI_PLUGIN_MutexUnlock();

    LOCALSI_PLUGIN_EXIT(*p_autcomplete_session);
    return;
}

LOCALSI_PLUGIN_AUTOCOMPLETE_SESSION *LOCALSI_PLUGIN_Prv_GetAutocompleteSessionDetails(
                                                        GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle)
{
    USHORT sess_index = 0U;
    LOCALSI_PLUGIN_AUTOCOMPLETE_SESSION *p_autocomplete_session = NULL;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_Prv_GetAutocompleteSessionDetails");

    LOCALSI_PLUGIN_MutexLock();

    for(sess_index = 0U; sess_index < LOCALSI_PLUGIN_MAX_AUTOCOMPLETE_SESSIONS; sess_index++)
    {
        if((f_localsi_plugin_autocomplete_session[sess_index].in_use)&&
           (f_localsi_plugin_autocomplete_session[sess_index].session_handle == autocomplete_handle))
        {
            p_autocomplete_session = &f_localsi_plugin_autocomplete_session[sess_index];
            break;
        }
    }

    LOCALSI_PLUGIN_MutexUnlock();

    LOCALSI_PLUGIN_EXIT(p_autocomplete_session);
    return(p_autocomplete_session);
}

LOCALSI_PLUGIN_AUTOCOMPLETE_SESSION *LOCALSI_PLUGIN_Prv_GetAutocompleteSessByReqHandle(ULONG request_handle)
{
    uint8_t sess_index = 0U;
    LOCALSI_PLUGIN_AUTOCOMPLETE_SESSION *p_autocomplete_session = NULL;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_Prv_GetAutocompleteSessByReqHandle");

    for(sess_index = 0U; sess_index < LOCALSI_PLUGIN_MAX_AUTOCOMPLETE_SESSIONS; sess_index++)
    {
        if(((ULONG)f_localsi_plugin_autocomplete_session[sess_index].cdb_request_handle == request_handle)
            &&(f_localsi_plugin_autocomplete_session[sess_index].in_use))
        {
            p_autocomplete_session = &f_localsi_plugin_autocomplete_session[sess_index];
            break;
        }
    }

    LOCALSI_PLUGIN_EXIT(p_autocomplete_session);
    return(p_autocomplete_session);
}

GSA_API_STATUS LOCALSI_PLUGIN_Prv_GetSearchConfiguration( GSA_PARAMETER_BAG_PARAMETER* config_parambag, GSA_SEARCH_CONFIGURATIONS *search_configuration, GSA_PARAMETER_BAG criteria_bag)
{
    GSA_API_STATUS stat;

    config_parambag->data.aggr_data.pData = (void*) search_configuration;
    config_parambag->data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);
    config_parambag->type = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    config_parambag->sources = GSA_SEARCH_SOURCE_SI;

    stat = GSA_PARAMMGR_API_ParameterBagGetParameter(criteria_bag, config_parambag, 1);
    return stat;
}

GSA_API_STATUS LOCALSI_PLUGIN_Prv_GetAutoCompleteConfiguration( GSA_PARAMETER_BAG_PARAMETER* config_parambag, GSA_AUTOCOMPLETE_CONFIGURATIONS *auto_complete_configuration, GSA_PARAMETER_BAG criteria_bag)
{
    GSA_API_STATUS stat;

    config_parambag->data.aggr_data.pData = (void*) auto_complete_configuration;
    config_parambag->data.aggr_data.data_len = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);
    config_parambag->type = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    config_parambag->sources = GSA_SEARCH_SOURCE_SI;

    stat = GSA_PARAMMGR_API_ParameterBagGetParameter(criteria_bag, config_parambag, 1);
    return stat;
}

#ifdef ENABLE_MHSI_SUPPORT
/* Since MHSI supports multiple sessions at a time: EPG can open multiple sessions */
BOOLEAN LOCALSI_PLUGIN_IsCDBSearchSessionInUse(void)
{
    uint8_t sess_index = 0U;
    BOOLEAN cdb_session_use = FALSE;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_IsCDBSearchSessionInUse");

    for(sess_index = 0U; sess_index < LOCALSI_PLUGIN_MAX_SEARCH_SESSIONS; sess_index++)
    {
        LOCALSI_PLUGIN_INFO(("in_use %d handle 0x%X",
                f_localsi_plugin_search_session[sess_index].in_use,
                f_localsi_plugin_search_session[sess_index].cdb_request_handle));
        if ((f_localsi_plugin_search_session[sess_index].in_use) &&
            (f_localsi_plugin_search_session[sess_index].cdb_request_handle))
        {
            cdb_session_use = TRUE;
            break;
        }
    }

    LOCALSI_PLUGIN_EXIT(cdb_session_use);

    return cdb_session_use;
}

BOOLEAN LOCALSI_PLUGIN_IsCDBAutoCompleteSessionInUse(void)
{
    uint8_t sess_index = 0U;
    BOOLEAN cdb_session_use = FALSE;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_IsCDBAutoCompleteSessionInUse");

    for(sess_index = 0U; sess_index < LOCALSI_PLUGIN_MAX_AUTOCOMPLETE_SESSIONS; sess_index++)
    {
        LOCALSI_PLUGIN_INFO(("in_use %d handle 0x%X",
                f_localsi_plugin_autocomplete_session[sess_index].in_use,
                f_localsi_plugin_autocomplete_session[sess_index].cdb_request_handle));
        if ((f_localsi_plugin_autocomplete_session[sess_index].in_use) &&
            (f_localsi_plugin_autocomplete_session[sess_index].cdb_request_handle))
        {
            cdb_session_use = TRUE;
            break;
        }
    }

    LOCALSI_PLUGIN_EXIT(cdb_session_use);

    return cdb_session_use;
}

#else
BOOLEAN LOCALSI_PLUGIN_IsCDBSessionInUse(void)
{
    uint8_t sess_index = 0U;
    BOOLEAN cdb_session_use = FALSE;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_IsCDBSessionInUse");

    for(sess_index = 0U; sess_index < LOCALSI_PLUGIN_MAX_AUTOCOMPLETE_SESSIONS; sess_index++)
    {
        if ((f_localsi_plugin_autocomplete_session[sess_index].in_use) &&
            (f_localsi_plugin_autocomplete_session[sess_index].cdb_request_handle))
        {
            cdb_session_use = TRUE;
            break;
        }
    }

    if (FALSE == cdb_session_use)
    {
        for(sess_index = 0U; sess_index < LOCALSI_PLUGIN_MAX_SEARCH_SESSIONS; sess_index++)
        {
            if ((f_localsi_plugin_search_session[sess_index].in_use) &&
                (f_localsi_plugin_search_session[sess_index].cdb_request_handle))
            {
                cdb_session_use = TRUE;
                break;
            }
        }
    }

    LOCALSI_PLUGIN_EXIT(cdb_session_use);

    return cdb_session_use;
}
#endif /* ENABLE_MHSI_SUPPORT */

void LOCALSI_PLUGIN_Prv_GetFreeSearchSession(LOCALSI_PLUGIN_SEARCH_SESSION **p_search_session)
{
    USHORT sess_index = 0U;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_Prv_GetFreeSearchSession");

    LOCALSI_PLUGIN_MutexLock();

    for(sess_index = 0U; sess_index < LOCALSI_PLUGIN_MAX_SEARCH_SESSIONS; sess_index++)
    {
        if(!f_localsi_plugin_search_session[sess_index].in_use)
        {
            memset(&f_localsi_plugin_search_session[sess_index], 0x0, sizeof(LOCALSI_PLUGIN_SEARCH_SESSION));
            f_localsi_plugin_search_session[sess_index].in_use = true;
            f_localsi_plugin_search_session[sess_index].state = LOCALSI_PLUGIN_SEARCH_STATE_INVALID;
            f_localsi_plugin_search_session[sess_index].session_handle = LOCALSI_PLUGIN_Prv_GenerateSessionHandle();
            *p_search_session = &f_localsi_plugin_search_session[sess_index];
            break;
        }
    }

    LOCALSI_PLUGIN_MutexUnlock();

    LOCALSI_PLUGIN_EXIT(*p_search_session);

    return;
}

LOCALSI_PLUGIN_SEARCH_SESSION *LOCALSI_PLUGIN_Prv_GetSearchSessionDetails(
                                                        GSA_PLUGIN_SEARCH_HANDLE search_handle)
{
    USHORT sess_index = 0U;
    LOCALSI_PLUGIN_SEARCH_SESSION *p_search_session = NULL;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_Prv_GetSearchSessionDetails");

    LOCALSI_PLUGIN_MutexLock();

    for(sess_index = 0U; sess_index < LOCALSI_PLUGIN_MAX_SEARCH_SESSIONS; sess_index++)
    {
        if((f_localsi_plugin_search_session[sess_index].in_use) &&
           (f_localsi_plugin_search_session[sess_index].session_handle == search_handle))
        {
            p_search_session = &f_localsi_plugin_search_session[sess_index];
            break;
        }
    }

    LOCALSI_PLUGIN_MutexUnlock();

    LOCALSI_PLUGIN_EXIT(p_search_session);
    return(p_search_session);
}

LOCALSI_PLUGIN_SEARCH_SESSION *LOCALSI_PLUGIN_Prv_GetSearchSessByReqHandle(ULONG request_handle)
{
    uint8_t sess_index = 0U;
    LOCALSI_PLUGIN_SEARCH_SESSION *p_search_session = NULL;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_Prv_GetSearchSessByReqHandle");

    for(sess_index = 0U; sess_index < LOCALSI_PLUGIN_MAX_SEARCH_SESSIONS; sess_index++)
    {
        if(((ULONG)f_localsi_plugin_search_session[sess_index].cdb_request_handle == request_handle)
            &&(f_localsi_plugin_search_session[sess_index].in_use))
        {
            p_search_session = &f_localsi_plugin_search_session[sess_index];
            break;
        }
    }

    LOCALSI_PLUGIN_EXIT(p_search_session);
    return(p_search_session);
}


STATUS LOCALSI_PLUGIN_AddSessionToCDBWaitList(void *session_handle,
                                                         GSA_SESSION_TYPE session_type)
{
    STATUS status = NOT_OK;
    uint8_t sess_index = 0U;
    LOCAL_SI_PLUGIN_CDB_WAIT_INFO *p_cdb_wait_info = NULL;
    LOCAL_SI_PLUGIN_CDB_WAIT_INFO *temp_cdb_wait_list = NULL;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_AddSessionToCDBWaitList");

    for(sess_index = 0U; sess_index < (LOCALSI_PLUGIN_MAX_SEARCH_SESSIONS+LOCALSI_PLUGIN_MAX_AUTOCOMPLETE_SESSIONS); sess_index++)
    {
        if(!f_local_si_plugin_cdb_wait_info[sess_index].session_handle)
        {
            f_local_si_plugin_cdb_wait_info[sess_index].session_handle = session_handle;
            f_local_si_plugin_cdb_wait_info[sess_index].session_type = session_type;
            f_local_si_plugin_cdb_wait_info[sess_index].next = NULL;

            p_cdb_wait_info = &f_local_si_plugin_cdb_wait_info[sess_index];
            status = OK;
            break;
        }
    }

    if (NULL != p_cdb_wait_info)
    {
        if (NULL == local_si_plugin_cdb_wait_list)
        {
            local_si_plugin_cdb_wait_list = p_cdb_wait_info;
        }
        else
        {
            temp_cdb_wait_list = local_si_plugin_cdb_wait_list;

            while (NULL != temp_cdb_wait_list->next)
            {
                temp_cdb_wait_list = temp_cdb_wait_list->next;
            }
            temp_cdb_wait_list->next = p_cdb_wait_info;
        }
    }
    return status;
}

void LOCALSI_PLUGIN_RemoveSessionFromCDBWaitList(void *session_handle)
{
    LOCAL_SI_PLUGIN_CDB_WAIT_INFO *prev_cdb_wait_list = NULL;
    LOCAL_SI_PLUGIN_CDB_WAIT_INFO *temp_cdb_wait_list = NULL;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_AddSessionToCDBWaitList");

    temp_cdb_wait_list = local_si_plugin_cdb_wait_list;
    prev_cdb_wait_list = local_si_plugin_cdb_wait_list;

    while (NULL != temp_cdb_wait_list)
    {
        if (temp_cdb_wait_list->session_handle == session_handle)
        {
            if (prev_cdb_wait_list != temp_cdb_wait_list)
            {
                prev_cdb_wait_list->next = temp_cdb_wait_list->next;
            }
            else
            {
                local_si_plugin_cdb_wait_list = local_si_plugin_cdb_wait_list->next;
            }
            memset(temp_cdb_wait_list, 0x0, sizeof(LOCAL_SI_PLUGIN_CDB_WAIT_INFO));
            break;
        }
        prev_cdb_wait_list = temp_cdb_wait_list;
        temp_cdb_wait_list = temp_cdb_wait_list->next;
    }

}

void LOCALSI_PLUGIN_UpdateCDBWaitList(void)
{
    LOCAL_SI_PLUGIN_CDB_WAIT_INFO *temp_cdb_wait_list = NULL;
    LOCALSI_PLUGIN_SEARCH_SESSION *p_search_session = NULL;
    LOCALSI_PLUGIN_AUTOCOMPLETE_SESSION *p_autocomplete_session = NULL;
    USHORT sess_index = 0U;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_AddSessionToCDBWaitList");

    temp_cdb_wait_list = local_si_plugin_cdb_wait_list;

    if (NULL != temp_cdb_wait_list)
    {
        local_si_plugin_cdb_wait_list = temp_cdb_wait_list->next;

        if (GSA_SESSION_TYPE_SEARCH == temp_cdb_wait_list->session_type)
        {
            for(sess_index = 0U; sess_index < LOCALSI_PLUGIN_MAX_SEARCH_SESSIONS; sess_index++)
            {
                if((f_localsi_plugin_search_session[sess_index].in_use) &&
                   (f_localsi_plugin_search_session[sess_index].session_handle == (GSA_PLUGIN_SEARCH_HANDLE)temp_cdb_wait_list->session_handle))
                {
                    p_search_session = &f_localsi_plugin_search_session[sess_index];
                    break;
                }
            }

            if (NULL != p_search_session)
            {
                LOCALSI_PLUGIN_InvokeCDBSearch(p_search_session, FALSE);
            }
        }
        else if (GSA_SESSION_TYPE_AUTOCOMP == temp_cdb_wait_list->session_type)
        {

            for(sess_index = 0U; sess_index < LOCALSI_PLUGIN_MAX_AUTOCOMPLETE_SESSIONS; sess_index++)
            {
                if((f_localsi_plugin_autocomplete_session[sess_index].in_use)&&
                    (f_localsi_plugin_autocomplete_session[sess_index].session_handle == (GSA_PLUGIN_AUTOCOMPLETE_HANDLE)temp_cdb_wait_list->session_handle))
                {
                    p_autocomplete_session = &f_localsi_plugin_autocomplete_session[sess_index];
                    break;
                }
            }
            if (NULL != p_autocomplete_session)
            {
                LOCALSI_PLUGIN_InvokeCDBAutocomplete(p_autocomplete_session, FALSE);
            }
        }
    }
}



