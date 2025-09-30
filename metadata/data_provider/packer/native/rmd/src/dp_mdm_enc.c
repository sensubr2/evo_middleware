/******************************************************************************
*           Copyright (c) 2014       : Cisco Systems Pvt Ltd                  *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in Cisco Systems Pvt Ltd.          *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Data Provider                                       *
*  Task/Module Name    :  DP interface for Rich Metadata Module               *
*  File Name           :  dpmdm.c                                             *
*  Author              :  Sunil Kumar R                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Rich metadata Module         *
*                                                                             *
******************************************************************************/

/* Std includes */
#include "type.h"
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <nds/xstd.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "diag_log.h"
#include "systemlang.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"
#include "apimdm.h"
#include "content_util.h"

/* Internal Includes */
#include "sqlite3.h"

/* AppEngine specific headers */
#include "memcfg.h"
#include "appbase.h"
#include "appevent.h"
#include "applog.h"
#include "dp_vod_db.h"
/*#include "dpmdm.h"*/
#include "dp_mdm.h"
#include "dp_api.h"
#include "cmc_util.h"


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_METADATA_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#ifdef DEBUG_MEMORY_ALLOC_AND_DEALLOC
#define DPMDM_ALLOC_MEMORY(_MEM_) DPMDM_AllocateMemory(_MEM_)
#define DPMDM_DEALLOC_MEMORY(_MEM_) DPMDM_DeAllocateMemory(_MEM_)
#else
#define DPMDM_ALLOC_MEMORY(_MEM_) APIMalloc(_MEM_)
#define DPMDM_DEALLOC_MEMORY(_MEM_) APIFree(_MEM_)
#endif /* DEBUG_MEMORY_ALLOC_AND_DEALLOC */


/***********************Globals *********************************/
RMD_DB_RESULT f_mdm_db_response[DP_RMD_MAX_RESPONSE_CACHE_SIZE] = {{{0},0}};

/*************************STATIC FUNCTION DECLARATIONS***************************************/
static STATUS ValidateRequestCacheInfoParams(_out_ DP_RMD_Request_Handle *req_handle,
                              _in_ ULONG request_type,
                              _in_out_ DP_MDM_CACHE_REQUEST_INFO* req_info);

static void CreateRequestHandle(_in_ ULONG *req_handle);

static ULONG GenerateUniqueHandle(void);

static STATUS GetDataFromDB(_in_out_ DP_MDM_CACHE_REQUEST_INFO* req_info,
                            _out_ USHORT *result_count);

static STATUS CacheRequestData(_in_ DP_RMD_Request_Handle req_handle,
            _in_out_ DP_MDM_CACHE_REQUEST_INFO* req_info, _in_ USHORT result_count, _in_ ULONG request_type,
            _in_ ULONG properties_len, _in_ DP_RMD_METADATA_PROPERTIES *properties_array );

static int32_t BindContentIdToStatement(_in_ DP_RMD_CONFIG_INFO* config_info,
                                          _in_ sqlite3_stmt *stmt);

static int32_t BindClassificationIdToStatement(_in_ DP_RMD_CONFIG_INFO* config_info,
                                          _in_ sqlite3_stmt *stmt);

static int32_t BindClassificationTypeToStatement(_in_ DP_RMD_CONFIG_INFO* config_info,
                                          _in_ sqlite3_stmt *stmt);

static int32_t BindRequestDataToStatement(_in_ DP_MDM_CACHE_REQUEST_INFO* req_info,
                                          _in_ sqlite3_stmt *stmt);

static STATUS GetMetadataResultListSize(_in_ DP_MDM_CACHE_REQUEST_INFO* req_info,
                                        _in_ sqlite3_stmt *stmt,
                                        _out_ USHORT *result_count);

static int32_t CacheClassifHeirarchyResults(_in_ sqlite3_stmt *stmt, _in_ UBYTE *lang,
                              _out_ RMD_DB_RESULT *db_results);

static int32_t CacheContentDetailResults(_in_ sqlite3_stmt *stmt,
                              _in_ USHORT stmt_type,
                              _out_ RMD_DB_RESULT *db_results);

static STATUS GetMetadataResultList(_in_out_ DP_MDM_CACHE_REQUEST_INFO* req_info,
                                    _out_ RMD_DB_RESULT *db_results,
                                     _in_ ULONG request_type,
                                    _in_ ULONG properties_len,
                                    _in_ DP_RMD_METADATA_PROPERTIES *properties_array);

static void RetrieveBaseClassification(_in_ USHORT slot, _in_ ULONG start_index,
                                       _in_out_ DP_RMD_DATA *req_metadata);

static void RetrieveBaseContent(_in_ USHORT slot,
                                _in_ ULONG start_index,
                                _in_out_ DP_RMD_DATA *req_metadata);

static STATUS RetrieveMetadataCacheinfo(_in_ DP_RMD_Request_Handle req_handle,
                                        _in_ ULONG start_index,
                                        _in_out_ DP_RMD_DATA *req_metadata);

static STATUS GetResposeSlotByRequestHandle(_in_ DP_RMD_Request_Handle req_handle,
                                            _out_ USHORT *slot);
static STATUS FreeResponseSlotRequestHandle(_in_ DP_RMD_Request_Handle req_handle,
                                            _in_ USHORT idx);

static BOOLEAN IsSeasonOrEpisodeLocatorPropertySet(_in_ ULONG properties_len,
                    _in_ DP_RMD_METADATA_PROPERTIES *properties_array );

static BOOLEAN IsClassificationIDFilterSet(_in_ DP_MDM_CACHE_REQUEST_INFO* req_info);

static BOOLEAN IsContentIdentifierFilterSet(_in_ DP_MDM_CACHE_REQUEST_INFO* req_info);

static BOOLEAN IsClassificationTypeFilterSet(_in_ DP_MDM_CACHE_REQUEST_INFO* req_info);

static BOOLEAN IsRecommendationQuery(_in_  DP_MDM_CACHE_REQUEST_INFO* req_info);

static BOOLEAN IsRequestHandlePresent(_in_ DP_RMD_Request_Handle req_handle,
                                      _in_ USHORT *session_idx);

static STATUS FindFreeSlot(USHORT *slot);

static STATUS CreateContentIdentifier(CU_CONTENT_TYPE type,UBYTE *content_id, UBYTE *content_inst_id,
                                  UBYTE **content_identifier);

/*************************************DP External Functions Definitions**************************************/

#ifdef DEBUG_MEMORY_ALLOC_AND_DEALLOC

void* DPMDM_AllocateMemory(size_t size)
{
    void* Address = NULL;
    Address = APIMalloc(size);
    if( NULL != Address )
    {
        printf("\nDPMDM_AllocateMemory(%d) = 0x%x\n", size, Address);
    }
    else
    {
        printf("\nMemory allocation failed!!!. DPMDM_AllocateMemory(%d)\n", size);
    }

    return Address;
}


void DPMDM_DeAllocateMemory(void *Address)
{
    if( NULL != Address )
    {
        printf("\nDPMDM_DeAllocateMemory(0x%x)\n", Address);
    }
    else
    {
        printf("\nDPMDM_DeAllocateMemory(NULL)\n");
        return;
    }

    APIFree(Address);
}

#endif

STATUS DPMDM_RequestCacheInfo(_out_ DP_RMD_Request_Handle *req_handle,
                              _in_ ULONG request_type,
                              _in_out_ DP_MDM_CACHE_REQUEST_INFO* req_info,
                              _in_ ULONG properties_len,
                              _in_ DP_RMD_METADATA_PROPERTIES *properties_array )
{
    STATUS status = ERROR;
    USHORT result_count = 0;

    EPGE_ENTRY_DBG(("DPMDMRequestCacheInfo"));

    if(OK != ValidateRequestCacheInfoParams(req_handle, request_type, req_info))
    {
        EPGE_ERROR_DBG(("DPMDMRequestCacheInfo: Invalid Argumnets passed"));
        status = MDM_STATUS_INVALID_PARAMETER;
        return status;
    }

    CreateRequestHandle((ULONG *)req_handle);
    EPGE_DBG(("DPMDMRequestCacheInfo: req_handle[%d]",*req_handle));

    DPVODDB_SemLock();

    status = GetDataFromDB(req_info, &result_count);
    EPGE_DBG(("DPMDMRequestCacheInfo: result_count[%d] status[%d]",result_count, status));

    if ((OK == status) && (result_count > 0))
    {
        status = CacheRequestData(*req_handle, req_info, result_count, request_type,
                                                    properties_len, properties_array);
        EPGE_DBG(("DPMDMRequestCacheInfo:CacheRequestData status[%d]",status));
    }

    DPVODDB_SemUnlock();

    EPGE_EXIT_DBG(("DPMDMRequestCacheInfo"));
    return ((status == OK) ? MDM_STATUS_OK : MDM_STATUS_NOT_OK);
}

STATUS DPMDM_RetrieveCacheInfo(_in_ DP_RMD_Request_Handle req_handle,
                               _in_ ULONG start_index,
                               _in_ ULONG* num_of_data,
                               _in_out_ DP_RMD_DATA *req_metadata)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("DPMDM_RetrieveCacheInfo"));

    if (NULL != req_metadata)
    {
        status = RetrieveMetadataCacheinfo(req_handle, start_index, req_metadata);
        EPGE_DBG(("DPMDM_RetrieveCacheInfo:RetrieveMetadataCacheinfo status[%d]",status));
    }

    EPGE_EXIT_DBG(("DPMDM_RetrieveCacheInfo"));
    return ((status == OK) ? MDM_STATUS_OK : MDM_STATUS_NOT_OK);
}

STATUS DPMDM_DestroyCacheRequest(DP_RMD_Request_Handle req_handle)
{
    STATUS status = ERROR;
    USHORT session_idx = 0;

    EPGE_ENTRY_DBG(("DPMDM_DestroyCacheRequest"));

    if (DP_RMD_INVALID_REQ_HANDLE != req_handle)
    {
        if (IsRequestHandlePresent(req_handle, &session_idx))
        {
            status = FreeResponseSlotRequestHandle(req_handle, session_idx);
            EPGE_DBG(("DPMDM_DestroyCacheRequest:FreeResponseSlotRequestHandle handle[%d] status[%d]",
                req_handle, status));
        }
    }
    EPGE_EXIT_DBG(("DPMDM_DestroyCacheRequest"));

    return ((status == OK) ? MDM_STATUS_OK : MDM_STATUS_NOT_OK);
}

SYSTEM_STATUS DPMDM_Init(void)
{
    USHORT idx = 0;

    EPGE_ENTRY_DBG(("DPMDM_Init"));

    for (idx = 0; idx < DP_RMD_MAX_RESPONSE_CACHE_SIZE; idx++)
    {
        f_mdm_db_response[idx].db_data.classif_object_list = NULL;
        f_mdm_db_response[idx].db_data.content_object_list = NULL;
        f_mdm_db_response[idx].req_handle = DP_RMD_INVALID_REQ_HANDLE;
        f_mdm_db_response[idx].req_type = DP_RMD_RETRIEVAL_TYPE_UNDEF;
        f_mdm_db_response[idx].result_count = 0;
    }

    EPGE_DBG(("DPMDM_Init: Globals Initialized"));
    return DP_RMD_STATUS_OK;
}

/**************************STATIC FUNCTION DEFINITIONS*****************************/

static STATUS ValidateRequestCacheInfoParams(_out_ DP_RMD_Request_Handle *req_handle,
                              _in_ ULONG request_type,
                              _in_out_ DP_MDM_CACHE_REQUEST_INFO* req_info)
{
    STATUS ret_status           = ERROR;
    USHORT idx                  = 0;
    USHORT classiftype_count    = 0;

    EPGE_DBG(("ValidateRequestCacheInfoParams: req_handle[%d] request_type[%d] ",
        req_handle, request_type));

    if ((NULL == req_handle) || (NULL == req_info) ||
        ((DP_RMD_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY != request_type) &&
         (DP_RMD_RETRIEVAL_TYPE_CONTENT_DETAIL != request_type)))
    {
        EPGE_ERROR_DBG(("DPMDMRequestCacheInfo: Invalid Argumnets passed"));
        ret_status = ERROR;
    }
    else
    {
        for(idx = 0; idx < req_info->num_filters; idx++)
        {
            if (DP_RMD_FILTER_TYPE_CLASSIFICATION_TYPE == req_info->p_filter_params[idx].filter_type)
            {
                classiftype_count = req_info->p_filter_params[idx].config_info.num_of_values;
                break;
            }
        }

        /* Need this validation because data provider supports only 7 classification types. This
        should be enhanced further based on requirements */
        if (classiftype_count <= MAX_CLASSIF_TYPE_SUPPORTED)
        {
            ret_status = OK;
        }
        else
        {
            EPGE_ERROR_DBG(("ValidateRequestCacheInfoParams: classification type set by Application is more than what DP support: classiftype_count :: %d", classiftype_count));
            ret_status = ERROR;
        }
    }

    EPGE_DBG(("ValidateRequestCacheInfoParams: ret_status[%d] ", ret_status));

    return ret_status;
}

static BOOLEAN IsRequestHandlePresent(_in_ DP_RMD_Request_Handle req_handle,
                                      _out_ USHORT *session_idx)
{
    USHORT idx = 0;
    BOOLEAN is_present = FALSE;

    for (idx = 0; idx < DP_RMD_MAX_RESPONSE_CACHE_SIZE; idx++)
    {
        if (req_handle == f_mdm_db_response[idx].req_handle)
        {
            *session_idx = idx;
            is_present = TRUE;
        }
    }
    EPGE_DBG(("IsRequestHandlePresent: req_handle[%d] session_index[%d] is_present[%d]",
        req_handle, *session_idx, is_present));

    return is_present;
}

static STATUS GetResposeSlotByRequestHandle(_in_ DP_RMD_Request_Handle req_handle,
                                            _out_ USHORT *slot)
{
    STATUS status = ERROR;
    USHORT idx = 0;

    if (NULL != slot)
    {
        for (idx = 0; idx < DP_RMD_MAX_RESPONSE_CACHE_SIZE; idx++)
        {
            if (req_handle == f_mdm_db_response[idx].req_handle)
            {
                *slot = idx;
                status = OK;
                break;
            }
        }
    }
    EPGE_DBG(("GetResposeSlotByRequestHandle: Exit status[%d]",status));

    return status;
}

static STATUS FreeResponseSlotRequestHandle(_in_ DP_RMD_Request_Handle req_handle,
                                            _in_ USHORT idx)
{
    STATUS status = ERROR;
    USHORT count = 0;

    if (DP_RMD_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY == f_mdm_db_response[idx].req_type)
    {
        if (NULL != f_mdm_db_response[idx].db_data.classif_object_list)
        {
            for (count = 0; count < f_mdm_db_response[idx].result_count; count++)
            {
                if (NULL != f_mdm_db_response[idx].db_data.classif_object_list[count].classif_obj.classification_key)
                {
                    DPMDM_DEALLOC_MEMORY(f_mdm_db_response[idx].db_data.classif_object_list[count].classif_obj.classification_key);
                    f_mdm_db_response[idx].db_data.classif_object_list[count].classif_obj.classification_key = NULL;
                }

                if (NULL != f_mdm_db_response[idx].db_data.classif_object_list[count].classif_obj.classification_name)
                {
                    DPMDM_DEALLOC_MEMORY(f_mdm_db_response[idx].db_data.classif_object_list[count].classif_obj.classification_name);
                    f_mdm_db_response[idx].db_data.classif_object_list[count].classif_obj.classification_name = NULL;
                }
                if (NULL != f_mdm_db_response[idx].db_data.classif_object_list[count].classification_id)
                {
                    DPMDM_DEALLOC_MEMORY(f_mdm_db_response[idx].db_data.classif_object_list[count].classification_id);
                    f_mdm_db_response[idx].db_data.classif_object_list[count].classification_id = NULL;
                }
                f_mdm_db_response[idx].db_data.classif_object_list[count].classif_obj.classification_type = DP_RMD_CLASSIFCATION_TYPE_UNDEF;
                f_mdm_db_response[idx].db_data.classif_object_list[count].classif_obj.is_adult = FALSE;
                f_mdm_db_response[idx].db_data.classif_object_list[count].is_leaf = FALSE;
            }

            DPMDM_DEALLOC_MEMORY(f_mdm_db_response[idx].db_data.classif_object_list);
            f_mdm_db_response[idx].db_data.classif_object_list = NULL;
            status = OK;
            EPGE_DBG(("FreeResponseSlotRequestHandle:[DP_RMD_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY] Slot[%d]",idx));
        }
    }
    else if (DP_RMD_RETRIEVAL_TYPE_CONTENT_DETAIL == f_mdm_db_response[idx].req_type)
    {
        if (NULL != f_mdm_db_response[idx].db_data.content_object_list)
        {
            for (count = 0; count < f_mdm_db_response[idx].result_count; count++)
            {
                if(f_mdm_db_response[idx].db_data.content_object_list[count].season_content_id != NULL)
                {
                    EPGE_DBG(("FreeResponseSlotRequestHandle: [DP_RMD_RETRIEVAL_TYPE_CONTENT_DETAIL] season_content_id[%p]",
                        f_mdm_db_response[idx].db_data.content_object_list[count].season_content_id));
                    DPMDM_DEALLOC_MEMORY(f_mdm_db_response[idx].db_data.content_object_list[count].season_content_id);
                    f_mdm_db_response[idx].db_data.content_object_list[count].season_content_id = NULL;
                }

                if(f_mdm_db_response[idx].db_data.content_object_list[count].episode_content_id != NULL)
                {
                    EPGE_DBG(("FreeResponseSlotRequestHandle: [DP_RMD_RETRIEVAL_TYPE_CONTENT_DETAIL] episode_content_id[%p]",
                        f_mdm_db_response[idx].db_data.content_object_list[count].episode_content_id));
                    DPMDM_DEALLOC_MEMORY(f_mdm_db_response[idx].db_data.content_object_list[count].episode_content_id);
                    f_mdm_db_response[idx].db_data.content_object_list[count].episode_content_id = NULL;
                }
                if(f_mdm_db_response[idx].db_data.content_object_list[count].content_identifier != NULL)
                {
                    EPGE_DBG(("FreeResponseSlotRequestHandle: [DP_RMD_RETRIEVAL_TYPE_CONTENT_DETAIL] content_identifier[%p]",
                        f_mdm_db_response[idx].db_data.content_object_list[count].content_identifier));
                    DPMDM_DEALLOC_MEMORY(f_mdm_db_response[idx].db_data.content_object_list[count].content_identifier);
                    f_mdm_db_response[idx].db_data.content_object_list[count].content_identifier = NULL;
                }
                if(f_mdm_db_response[idx].db_data.content_object_list[count].parent_group_identifier != NULL)
                {
                    EPGE_DBG(("FreeResponseSlotRequestHandle: [DP_RMD_RETRIEVAL_TYPE_CONTENT_DETAIL] parent_group_identifier[%p]",
                        f_mdm_db_response[idx].db_data.content_object_list[count].parent_group_identifier));
                    DPMDM_DEALLOC_MEMORY(f_mdm_db_response[idx].db_data.content_object_list[count].parent_group_identifier);
                    f_mdm_db_response[idx].db_data.content_object_list[count].parent_group_identifier = NULL;
                }
                if(f_mdm_db_response[idx].db_data.content_object_list[count].title != NULL)
                {
                    EPGE_DBG(("FreeResponseSlotRequestHandle: [DP_RMD_RETRIEVAL_TYPE_CONTENT_DETAIL] title[%p]",
                        f_mdm_db_response[idx].db_data.content_object_list[count].title));
                    DPMDM_DEALLOC_MEMORY(f_mdm_db_response[idx].db_data.content_object_list[count].title);
                    f_mdm_db_response[idx].db_data.content_object_list[count].title = NULL;
                }
                f_mdm_db_response[idx].db_data.content_object_list[count].title_len = 0U;
                f_mdm_db_response[idx].db_data.content_object_list[count].availability_flags = 0U;
                f_mdm_db_response[idx].db_data.content_object_list[count].content_source = 0U;
                f_mdm_db_response[idx].db_data.content_object_list[count].content_type = 0U;
                f_mdm_db_response[idx].db_data.content_object_list[count].group_type = 0U;
                f_mdm_db_response[idx].db_data.content_object_list[count].parental_rating= 0U;
                f_mdm_db_response[idx].db_data.content_object_list[count].duration= 0U;
            }

            DPMDM_DEALLOC_MEMORY(f_mdm_db_response[idx].db_data.content_object_list);
            f_mdm_db_response[idx].db_data.content_object_list = NULL;
            status = OK;
            EPGE_DBG(("FreeResponseSlotRequestHandle: [DP_RMD_RETRIEVAL_TYPE_CONTENT_DETAIL] Slot[%d]",idx));
        }
    }
    f_mdm_db_response[idx].result_count = 0;
    f_mdm_db_response[idx].req_handle = DP_RMD_INVALID_REQ_HANDLE;

    EPGE_DBG(("FreeResponseSlotRequestHandle: Exit status[%d]",status));
    return status;
}

static void RetrieveBaseClassification(_in_ USHORT slot,
                                       _in_ ULONG start_index,
                                       _in_out_ DP_RMD_DATA *req_metadata)
{
    USHORT str_len = 0;
    if (NULL != f_mdm_db_response[slot].db_data.classif_object_list[start_index].classif_obj.classification_key)
    {
        APIStrLen(f_mdm_db_response[slot].db_data.classif_object_list[start_index].classif_obj.classification_key, &str_len);
        req_metadata->request_data_ptr.classification_details.classification_key = (UBYTE *)DPMDM_ALLOC_MEMORY(str_len);

        memcpy (req_metadata->request_data_ptr.classification_details.classification_key,
                f_mdm_db_response[slot].db_data.classif_object_list[start_index].classif_obj.classification_key,
                str_len);
        ((UBYTE *)req_metadata->request_data_ptr.classification_details.classification_key)[str_len - 1] = '\0';
    }

    if (NULL != f_mdm_db_response[slot].db_data.classif_object_list[start_index].classif_obj.classification_name)
    {
        APIStrLen(f_mdm_db_response[slot].db_data.classif_object_list[start_index].classif_obj.classification_name, &str_len);
        req_metadata->request_data_ptr.classification_details.classification_name = (UBYTE *)DPMDM_ALLOC_MEMORY(str_len);
        memcpy (req_metadata->request_data_ptr.classification_details.classification_name,
                f_mdm_db_response[slot].db_data.classif_object_list[start_index].classif_obj.classification_name,
                str_len);
        ((UBYTE *)req_metadata->request_data_ptr.classification_details.classification_name)[str_len - 1] = '\0';
    }

    req_metadata->request_data_ptr.classification_details.classification_type = \
                    f_mdm_db_response[slot].db_data.classif_object_list[start_index].classif_obj.classification_type;
    req_metadata->request_data_ptr.classification_details.is_adult = \
                    f_mdm_db_response[slot].db_data.classif_object_list[start_index].classif_obj.is_adult;

    EPGE_DBG(("RetrieveBaseClassification: classification_key[0x%x] classification_name[0x%x] classification_type[%d] is_adult[%d]",
              req_metadata->request_data_ptr.classification_details.classification_key,
              req_metadata->request_data_ptr.classification_details.classification_name,
              req_metadata->request_data_ptr.classification_details.classification_type,
              req_metadata->request_data_ptr.classification_details.is_adult));
}

static void RetrieveBaseContent(_in_ USHORT slot,
                                _in_ ULONG start_index,
                                _in_out_ DP_RMD_DATA *req_metadata)
{
    DP_RMD_BASE_CONTENT_DATA *base_content_data = &req_metadata->request_data_ptr.base_content_data;
    UBYTE lang[SYSTEMLANG_BYTES_IN_ISO639_CODE +1]              = {0};

    if (base_content_data != NULL)
    {
        base_content_data->content_source = f_mdm_db_response[slot].db_data.content_object_list[start_index].content_source;
        base_content_data->content_type = f_mdm_db_response[slot].db_data.content_object_list[start_index].content_type;
        base_content_data->group_type = f_mdm_db_response[slot].db_data.content_object_list[start_index].group_type;
        base_content_data->duration = f_mdm_db_response[slot].db_data.content_object_list[start_index].duration;
        base_content_data->parental_rating_info.parental_rating = f_mdm_db_response[slot].db_data.content_object_list[start_index].parental_rating;

        if (f_mdm_db_response[slot].db_data.content_object_list[start_index].title != NULL)
        {
            DPVODDB_GetDBLanguage(lang);
            /* Create System String. */
            ENGAPICmcUtilCreateSystemString(f_mdm_db_response[slot].db_data.content_object_list[start_index].title,
                lang,
                f_mdm_db_response[slot].db_data.content_object_list[start_index].title_len,
                &base_content_data->title);
        }

        if (f_mdm_db_response[slot].db_data.content_object_list[start_index].content_identifier != NULL)
        {
            memcpy(base_content_data->content_identifier,
                f_mdm_db_response[slot].db_data.content_object_list[start_index].content_identifier,
                EPGE_MAX_LOCATOR_URI_LENGTH);
        }

        if (f_mdm_db_response[slot].db_data.content_object_list[start_index].parent_group_identifier != NULL)
        {
            memcpy(base_content_data->parent_group_identifier,
                f_mdm_db_response[slot].db_data.content_object_list[start_index].parent_group_identifier,
                EPGE_MAX_LOCATOR_URI_LENGTH);
        }

        EPGE_DBG(("RetrieveBaseContent: content_identifier[%s] parent_group_identifier[%s] title[%s] \
            content_source[%d] content_type[%d] group_type[%d] duration[%d] parental_rating[%d]",
            base_content_data->content_identifier,
            base_content_data->parent_group_identifier,
            base_content_data->title,
            base_content_data->content_source,
            base_content_data->content_type,
            base_content_data->group_type,
            base_content_data->duration,
            base_content_data->parental_rating_info.parental_rating));
    }
}

static STATUS RetrieveMetadataCacheinfo(_in_ DP_RMD_Request_Handle req_handle,
                                        _in_ ULONG start_index,
                                        _in_out_ DP_RMD_DATA *req_metadata)
{
    STATUS status = ERROR;
    USHORT slot = 0;

    status = GetResposeSlotByRequestHandle(req_handle, &slot);
    EPGE_DBG(("RetrieveMetadataCacheinfo: GetResposeSlotByRequestHandle: Slot[%d] status[%d] request_type[%d]",
        slot, status,f_mdm_db_response[slot].req_type));

    if (OK == status)
    {
        EPGE_DBG(("RetrieveMetadataCacheinfo: property_type[%d]",req_metadata->metadata_property_type));
        if (DP_RMD_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY == f_mdm_db_response[slot].req_type)
        {
            switch(req_metadata->metadata_property_type)
            {
                case DP_RMD_METADATA_BASE_CLASSIFICATION:
                    RetrieveBaseClassification(slot, start_index, req_metadata);
                    break;

                case DP_RMD_METADATA_CLASSIFICATION_ID:
                    req_metadata->request_data_ptr.p_extended_content_data =
                        (void *)f_mdm_db_response[slot].db_data.classif_object_list[start_index].classification_id;
                    break;

                case DP_RMD_METADATA_CLASSIFICATION_LEAF_INFORMATION:
                    req_metadata->request_data_ptr.p_extended_content_data =
                        (void *)&f_mdm_db_response[slot].db_data.classif_object_list[start_index].is_leaf;
                    break;

                default:
                    status = ERROR;
                    EPGE_DBG(("RetrieveMetadataCacheinfo: Invalid Property type passed"));
                    break;
            }
        }
        else if (DP_RMD_RETRIEVAL_TYPE_CONTENT_DETAIL == f_mdm_db_response[slot].req_type)
        {
            if (DP_RMD_PROPERTY_CONTENT_AVAILABILITY_FLAGS == (DP_RMD_PROPERTY_DATA)req_metadata->metadata_property_type)
            {
                req_metadata->request_data_ptr.p_extended_content_data =
                    (void *)&f_mdm_db_response[slot].db_data.content_object_list[start_index].availability_flags;
                EPGE_DBG(("RetrieveMetadataCacheinfo: availability_flags[%d]",
                    f_mdm_db_response[slot].db_data.content_object_list[start_index].availability_flags));
            }
            else
            {
                /* Below are MDM property types whereas flags is specific to Data provider
                So it is divided in if-else block */
                switch(req_metadata->metadata_property_type)
                {
                    case DP_RMD_METADATA_SERIES_SEASON_LOCATOR:
                        if ((NULL != f_mdm_db_response[slot].db_data.content_object_list[start_index].season_content_id) &&
                            (NULL != req_metadata->request_data_ptr.p_extended_content_data))
                        {
                            memcpy(req_metadata->request_data_ptr.p_extended_content_data,
                                f_mdm_db_response[slot].db_data.content_object_list[start_index].season_content_id,
                                EPGE_MAX_LOCATOR_URI_LENGTH);
                            EPGE_DBG(("RetrieveMetadataCacheinfo: season_content_id[%s]",
                                (UBYTE *)req_metadata->request_data_ptr.p_extended_content_data));
                        }
                        break;

                    case DP_RMD_METADATA_SERIES_SEASON_EPISODE_LOCATOR:
                        if ((NULL != f_mdm_db_response[slot].db_data.content_object_list[start_index].episode_content_id) &&
                            (NULL != req_metadata->request_data_ptr.p_extended_content_data))
                        {
                            memcpy(req_metadata->request_data_ptr.p_extended_content_data,
                                f_mdm_db_response[slot].db_data.content_object_list[start_index].episode_content_id,
                                EPGE_MAX_LOCATOR_URI_LENGTH);
                            EPGE_DBG(("RetrieveMetadataCacheinfo: episode_content_id[%s]",
                                (UBYTE *)req_metadata->request_data_ptr.p_extended_content_data));
                        }
                        break;

                    case DP_RMD_METADATA_BASE_CONTENT_DATA:
                        RetrieveBaseContent(slot, start_index, req_metadata);
                        break;

                    default:
                        EPGE_DBG(("RetrieveMetadataCacheinfo: property type %d not handled",req_metadata->metadata_property_type));
                        break;
                }
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("RetrieveMetadataCacheinfo: Invalid Request handle"));
    }

    EPGE_DBG(("RetrieveMetadataCacheinfo: Exit status[%d]",status));
    return status;
}

static ULONG GenerateUniqueHandle(void)
{
    static ULONG request_handle_gen = 0;    /* The handle generator */

    return ++request_handle_gen;
}

static void CreateRequestHandle(_out_ ULONG *req_handle)
{
    *req_handle = GenerateUniqueHandle();

    EPGE_DBG(("CreateRequestHandle: Request Handle:%d", *req_handle));
}

static BOOLEAN IsSeasonOrEpisodeLocatorPropertySet(_in_ ULONG properties_len,
                    _in_ DP_RMD_METADATA_PROPERTIES *properties_array )
{
    BOOLEAN is_property_set = FALSE;
    USHORT idx = 0;

    for(idx = 0; idx < properties_len; idx++)
    {
        if ((DP_RMD_METADATA_SERIES_SEASON_LOCATOR == properties_array[idx]) ||
            (DP_RMD_METADATA_SERIES_SEASON_EPISODE_LOCATOR == properties_array[idx]))
        {
            is_property_set = TRUE;
        }
    }

    EPGE_DBG(("IsSeasonOrEpisodeLocatorPropertySet: [%d]", is_property_set));
    return is_property_set;
}

static BOOLEAN IsClassificationIDFilterSet(_in_ DP_MDM_CACHE_REQUEST_INFO* req_info)
{
    BOOLEAN is_classif_id_set = FALSE;
    USHORT idx = 0;

    for(idx = 0; idx < req_info->num_filters; idx++)
    {
        if (DP_RMD_FILTER_TYPE_CLASSIFICATION_ID == req_info->p_filter_params[idx].filter_type)
        {
            is_classif_id_set = TRUE;
        }
    }

    EPGE_DBG(("IsClassificationIDFilterSet: [%d]", is_classif_id_set));
    return is_classif_id_set;
}

static BOOLEAN IsContentIdentifierFilterSet(_in_ DP_MDM_CACHE_REQUEST_INFO* req_info)
{
    BOOLEAN is_content_identifier_set = FALSE;
    USHORT idx = 0;

    for(idx = 0; idx < req_info->num_filters; idx++)
    {
        if (DP_RMD_FILTER_TYPE_CONTENT_IDENTIFIER == req_info->p_filter_params[idx].filter_type)
        {
            is_content_identifier_set = TRUE;
        }
    }

    EPGE_DBG(("IsContentIdentifierFilterSet: [%d]", is_content_identifier_set));
    return is_content_identifier_set;
}

static BOOLEAN IsClassificationTypeFilterSet(_in_ DP_MDM_CACHE_REQUEST_INFO* req_info)
{
    BOOLEAN is_classif_type_set = FALSE;
    USHORT idx = 0;

    for(idx = 0; idx < req_info->num_filters; idx++)
    {
        if (DP_RMD_FILTER_TYPE_CLASSIFICATION_TYPE == req_info->p_filter_params[idx].filter_type)
        {
            is_classif_type_set = TRUE;
        }
    }

    EPGE_DBG(("IsClassificationTypeFilterSet: [%d]", is_classif_type_set));
    return is_classif_type_set;
}

static BOOLEAN IsRecommendationQuery(_in_  DP_MDM_CACHE_REQUEST_INFO* req_info)
{
    BOOLEAN is_recomm_type_set = FALSE;
    USHORT idx = 0;

    for(idx = 0; idx < req_info->num_filters; idx++)
    {
        if (DP_RMD_FILTER_TYPE_METADATA_ORIGIN == req_info->p_filter_params[idx].filter_type)
        {
            EPGE_DBG(("IsRecommendationQuery: [metadata Source type] filter is set with value %dn",
                *(int*)(req_info->p_filter_params[idx].config_info.p_config_value)));
            if(DP_RMD_METADATA_ORIGIN_CACHED_PERSONALIZED ==
                    *(int32_t*)(req_info->p_filter_params[idx].config_info.p_config_value)) {
                is_recomm_type_set  = TRUE;
            }
            break;
        }
    }

    EPGE_DBG(("IsRecommendationQuery: [%d]", is_recomm_type_set ));
    return is_recomm_type_set;
}

static int32_t BindContentIdToStatement(_in_ DP_RMD_CONFIG_INFO* config_info,
                                          _in_ sqlite3_stmt *stmt)
{
    int32_t sqlite_status                                       = SQLITE_ERROR;
    STATUS status                                               = OK;
    UBYTE content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN]    = {0};

    status = APPBASE_GetContentIDFromCU(config_info->p_config_value, content_id,
                MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

    EPGE_DBG(("BindContentIdToStatement: content_identifier[%s] content_id[%s] status[%d] stmt [%p]",
              config_info->p_config_value, content_id, status,stmt));

    if (OK == status)
    {
        sqlite_status = sqlite3_bind_text(stmt,
                                          sqlite3_bind_parameter_index(stmt, ":instance_id"), (const char*)content_id,
                                          -1, SQLITE_TRANSIENT);
    }

    EPGE_DBG(("BindContentIdToStatement: sqlite_status[0x%x]", sqlite_status));

    return sqlite_status;
}

static int32_t BindClassificationTypeToStatement(_in_ DP_RMD_CONFIG_INFO* config_info,
                                          _in_ sqlite3_stmt *stmt)
{
    int32_t sqlite_status       = SQLITE_ERROR;
    uint32_t *classif_type      = NULL;
    USHORT classiftype_count    = 0;
    USHORT classiftype_idx      = 0;
    USHORT column_index         = 0;

    classiftype_count = config_info->num_of_values;
    classif_type = (uint32_t *)config_info->p_config_value;

    /* retrieving the index of the classification type in the prepared statement */
    column_index = sqlite3_bind_parameter_index(stmt, ":classif_type1");

    /* NOTE :: Not having any condition check for classiftype_count because this is done at entry level in data provider */

    /* Binding all valid classification types set by Application to the prepared statement */
    for(classiftype_idx; classiftype_idx <classiftype_count; classiftype_idx++)
    {
        sqlite_status = sqlite3_bind_int(stmt, (column_index++),classif_type[classiftype_idx]);
        if (OK != sqlite_status)
        {
            EPGE_ERROR_DBG(("BindClassificationTypeToStatement: sqlite3_bind_int Failed for stmt_handle: 0x%08X with status: %d for idx: %d", stmt, sqlite_status, column_index));
            break;
        }
    }

    /* Binding rest of the classification types with null value as Application didnt set the filter.
    So knowingly we are not resetting the classiftype_idx to 0*/
    for(classiftype_idx; classiftype_idx < MAX_CLASSIF_TYPE_SUPPORTED; classiftype_idx++)
    {
        sqlite_status |= sqlite3_bind_null(stmt, (column_index++));

        if (OK != sqlite_status)
        {
            EPGE_ERROR_DBG(("BindClassificationTypeToStatement: sqlite3_bind_null Failed for stmt_handle: 0x%08X with status: %d for idx: %d", stmt, sqlite_status, column_index));
            break;
        }
    }

    EPGE_DBG(("BindClassificationTypeToStatement: sqlite_status [0x%x]",sqlite_status));

    return sqlite_status;
}

static int32_t BindClassificationIdToStatement(_in_ DP_RMD_CONFIG_INFO* config_info,
                                          _in_ sqlite3_stmt *stmt)
{
    STATUS  status                          = ERROR;
    int32_t sqlite_status                   = SQLITE_ERROR;
    UBYTE   prop_str[DP_RMD_MAX_STRING_LEN] = {0};

    //prop_str = (UBYTE *)config_info->p_config_value;
    strcpy(prop_str, (UBYTE *)config_info->p_config_value);
    EPGE_DBG(("BindClassificationIdToStatement: prop_str[%s]", prop_str));
    sqlite_status = sqlite3_bind_text(stmt,
                                      sqlite3_bind_parameter_index(stmt, ":classif_id"),
                                      (const char*)prop_str,
                                      -1,
                                      SQLITE_TRANSIENT);
    
    EPGE_DBG(("BindClassificationIdToStatement: sqlite3_bind_text: sqlite_status[0x%x]",sqlite_status));

    EPGE_DBG(("BindClassificationIdToStatement: sqlite_status [0x%x]",sqlite_status));

    return sqlite_status;
}

static int32_t BindRequestDataToStatement(_in_ DP_MDM_CACHE_REQUEST_INFO* req_info,
                                          _in_ sqlite3_stmt *stmt)
{
    int32_t sqlite_status   = SQLITE_ERROR;
    USHORT idx              = 0;

    for(idx = 0; idx < req_info->num_filters; idx++)
    {
        EPGE_DBG(("BindRequestDataToStatement: FIlter type[%d]",req_info->p_filter_params[idx].filter_type));

        switch(req_info->p_filter_params[idx].filter_type)
        {
            case DP_RMD_FILTER_TYPE_CLASSIFICATION_ID:
                if (NULL != req_info->p_filter_params[idx].config_info.p_config_value)
                {
                    sqlite_status = BindClassificationIdToStatement(&(req_info->p_filter_params[idx].config_info),stmt);
                }
                break;

            case DP_RMD_FILTER_TYPE_CONTENT_IDENTIFIER:
                if (NULL != req_info->p_filter_params[idx].config_info.p_config_value)
                {
                    sqlite_status = BindContentIdToStatement(&(req_info->p_filter_params[idx].config_info), stmt);
                }
                break;

            case DP_RMD_FILTER_TYPE_CLASSIFICATION_TYPE:
                if (NULL != req_info->p_filter_params[idx].config_info.p_config_value)
                {
                    sqlite_status = BindClassificationTypeToStatement(&(req_info->p_filter_params[idx].config_info), stmt);
                }
                break;

            case DP_RMD_FILTER_TYPE_LANGUAGE:
                sqlite_status = SQLITE_OK;
                break;

            default:
                /* As we are not doing any sqlite operation here, we are returning OK */
                sqlite_status = SQLITE_OK;
                break;
        }

        if(SQLITE_OK != sqlite_status)
        {
            EPGE_ERROR_DBG(("BindRequestDataToStatement: Binding failed sqlite_status[0x%x]",sqlite_status));
            break;
        }
    }
    EPGE_DBG(("BindRequestDataToStatement: Exit sqlite_status[0x%x]",sqlite_status));
    return sqlite_status;
}

static STATUS GetMetadataResultListSize(_in_ DP_MDM_CACHE_REQUEST_INFO* req_info,
                                        _in_ sqlite3_stmt *stmt,
                                        _out_ USHORT *result_count)
{
    int32_t sqlite_status =  SQLITE_ERROR;
    STATUS  status = OK;

    EPGE_DBG(("GetMetadataResultListSize: ENTRY"));

    sqlite_status = BindRequestDataToStatement(req_info, stmt);

    EPGE_DBG(("GetMetadataResultListSize: BindRequestDataToStatement sqlite_status[%d]",sqlite_status));

    if (SQLITE_OK == sqlite_status)
    {
        if(SQLITE_ROW == (sqlite_status = sqlite3_step(stmt)))
        {
            *result_count = sqlite3_column_int(stmt, 0);
            EPGE_DBG(("GetMetadataResultListSize: sqlite3_column_int: result_count[%d]",*result_count));
        }
        if (SQLITE_OK != (sqlite_status = sqlite3_reset(stmt)))
        {
            status = ERROR;
            EPGE_DBG(("GetMetadataResultListSize: sqlite3_reset Failed for stmt_handle: 0x%08X for", stmt));
        }
        if (SQLITE_OK != (sqlite_status = sqlite3_clear_bindings(stmt)))
        {
            status = ERROR;
            EPGE_DBG(("GetMetadataResultListSize: sqlite3_clear_bindings Failed for stmt_handle: 0x%08X for", stmt));
        }
    }
    EPGE_DBG(("GetMetadataResultListSize: Exit status[%d] sqlite_status[%d]",status, sqlite_status));
    return status;
}

static int32_t CacheClassifHeirarchyResults(_in_ sqlite3_stmt *stmt, _in_ UBYTE *lang,
                              _out_ RMD_DB_RESULT *db_results)
{
    USHORT result_count = 0;
    int32_t sqlite_status =  SQLITE_ERROR;
    STATUS status = OK;
    UBYTE *classif_id = NULL;
    UBYTE *classif_name = NULL;
    UBYTE *classif_key = NULL;
    USHORT str_len = 0;

    while (SQLITE_ROW == (sqlite_status = sqlite3_step(stmt)))
    {
        EPGE_DBG(("CacheClassifHeirarchyResults :  row fetched lang %s", lang));

        classif_id = (UBYTE *) sqlite3_column_text(stmt, DP_RMD_CLASSIF_COL_INDEX_NODE_ID);
        if (NULL != classif_id)
        {
            APIStrLen(classif_id, &str_len);
            db_results->db_data.classif_object_list[result_count].classification_id = (UBYTE *)DPMDM_ALLOC_MEMORY(str_len);

            if (NULL != db_results->db_data.classif_object_list[result_count].classification_id)
            {
                if (NULL != db_results->db_data.classif_object_list[result_count].classification_id)
                {
                    EPGE_DBG(("CacheClassifHeirarchyResults: CLASSIF ID: [%d]", classif_id));                    

                    memcpy (db_results->db_data.classif_object_list[result_count].classification_id,
                            classif_id,
                            str_len);
                    ((UBYTE *)db_results->db_data.classif_object_list[result_count].classification_id)[str_len - 1] = '\0';
                }
                else
                {
                    EPGE_DBG(("CacheClassifHeirarchyResults: CLASSIF ID memory allocation failed!."));            
                    status = ERROR;
                    db_results->db_data.classif_object_list[result_count].classification_id = NULL;
                }
           }
           else
           {
                EPGE_DBG(("CacheClassifHeirarchyResults: CLASSIF ID is NULL"));
                db_results->db_data.classif_object_list[result_count].classification_id = NULL;
           }
        }

        classif_key = (UBYTE *)sqlite3_column_text(stmt, DP_RMD_CLASSIF_COL_INDEX_CLASSIF_KEY);
        if (NULL != classif_key)
        {
            APIStrLen(classif_key, &str_len);
            db_results->db_data.classif_object_list[result_count].classif_obj.classification_key = (UBYTE *)DPMDM_ALLOC_MEMORY(str_len);
            if (NULL != db_results->db_data.classif_object_list[result_count].classif_obj.classification_key)
            {
                EPGE_DBG(("CacheClassifHeirarchyResults: CLASSIF KEY: [%s]", classif_key));        
                memcpy (db_results->db_data.classif_object_list[result_count].classif_obj.classification_key,
                        classif_key,
                        str_len);
                ((UBYTE *)db_results->db_data.classif_object_list[result_count].classif_obj.classification_key)[str_len - 1] = '\0';
            }
            else
            {
                status = ERROR;
                db_results->db_data.classif_object_list[result_count].classif_obj.classification_key = NULL;
                EPGE_ERROR_DBG(("CacheClassifHeirarchyResults: malloc failed!."));
            }
        }
        else
        {
            EPGE_DBG(("CacheClassifHeirarchyResults: CLASSIF KEY is NULL"));        
            db_results->db_data.classif_object_list[result_count].classif_obj.classification_key = NULL;
        }

        classif_name = (UBYTE *)sqlite3_column_text(stmt, DP_RMD_CLASSIF_COL_INDEX_CLASSIF_NAME);
        if (NULL != classif_name)
        {
            APIStrLen(classif_name, &str_len);
            db_results->db_data.classif_object_list[result_count].classif_obj.classification_name = (UBYTE *)DPMDM_ALLOC_MEMORY(str_len);
            if (NULL != db_results->db_data.classif_object_list[result_count].classif_obj.classification_name)
            {
                EPGE_DBG(("CacheClassifHeirarchyResults: CLASSIF NAME(%s)", classif_name));    

                memcpy (db_results->db_data.classif_object_list[result_count].classif_obj.classification_name,
                        classif_name,
                        str_len);
                ((UBYTE *)db_results->db_data.classif_object_list[result_count].classif_obj.classification_name)[str_len - 1] = '\0';
            }
            else
            {
                status = ERROR;
                EPGE_ERROR_DBG(("CacheClassifHeirarchyResults: malloc failed!."));
                db_results->db_data.classif_object_list[result_count].classif_obj.classification_name = SYSTEMSTRING_NULL_HANDLE;
            }
        }
        else
        {
            EPGE_DBG(("CacheClassifHeirarchyResults: CLASSIF KEY is NULL"));        

            db_results->db_data.classif_object_list[result_count].classif_obj.classification_name = SYSTEMSTRING_NULL_HANDLE;
        }

        db_results->db_data.classif_object_list[result_count].classif_obj.classification_type = \
                                                sqlite3_column_int(stmt, DP_RMD_CLASSIF_COL_INDEX_CLASSIF_TYPE);
        db_results->db_data.classif_object_list[result_count].classif_obj.is_adult = \
                                                sqlite3_column_int(stmt, DP_RMD_CLASSIF_COL_INDEX_IS_ADULT);
        db_results->db_data.classif_object_list[result_count].is_leaf = \
                                                sqlite3_column_int(stmt, DP_RMD_CLASSIF_COL_INDEX_IS_LEAF);

        EPGE_DBG(("CacheClassifHeirarchyResults: CLASSIF[Type[%d]:IsAdult[%d]:IsLeaf[%d]",
            db_results->db_data.classif_object_list[result_count].classif_obj.classification_type,
            db_results->db_data.classif_object_list[result_count].classif_obj.is_adult,
            db_results->db_data.classif_object_list[result_count].is_leaf));

        result_count++;
    }

    EPGE_DBG(("CacheClassifHeirarchyResults:<count:%d> Exit sqlite_status%s[0x%x]", result_count,
                                    ((sqlite_status == SQLITE_DONE)?" <SQLITE_DONE>":" "),sqlite_status));

    return ((sqlite_status == SQLITE_DONE) ? SQLITE_OK : SQLITE_ERROR);
}

static int32_t CacheContentDetailResults(_in_ sqlite3_stmt *stmt,
                                                   _in_ USHORT stmt_type,
                                                   _out_ RMD_DB_RESULT *db_results)
{
    int32_t sqlite_status =  SQLITE_ERROR;
    STATUS status = ERROR;
    USHORT result_count = 0;
    UBYTE *content_id = NULL;
    ULONG count = 0;
    char * source_type = NULL;
    CU_CONTENT_REFERENCE content_ref = {0};
    CU_CONTENT_TYPE content_type = CU_CONTENT_TYPE_VOD;
    CU_CONTENT_SOURCE content_source = CU_CONTENT_SOURCE_CMDC;
    char *group_type = NULL;

    while (SQLITE_ROW == (sqlite_status = sqlite3_step(stmt)))
    {
        if (result_count == 0)
        {
            /* Availibility Flags. */
            db_results->db_data.content_object_list[result_count].availability_flags = \
                                (ULONG)sqlite3_column_int(stmt, DP_RMD_CONTENT_COL_INDEX_AVAIL_FLAGS);
            EPGE_DBG(("CacheContentDetailResults: availability_flags [%d]",
                    db_results->db_data.content_object_list[result_count].availability_flags));

            /* Title. */
            db_results->db_data.content_object_list[result_count].title_len = \
                sqlite3_column_bytes(stmt, DP_RMD_CONTENT_COL_INDEX_TITLE);

            if (db_results->db_data.content_object_list[result_count].title_len > 0)
            {
                db_results->db_data.content_object_list[result_count].title = \
                    (UBYTE *)DPMDM_ALLOC_MEMORY(db_results->db_data.content_object_list[result_count].title_len + 1);

                if (db_results->db_data.content_object_list[result_count].title != NULL)
                {
                    memcpy(db_results->db_data.content_object_list[result_count].title,
                        sqlite3_column_text(stmt, DP_RMD_CONTENT_COL_INDEX_TITLE),
                        db_results->db_data.content_object_list[result_count].title_len);
                    db_results->db_data.content_object_list[result_count].title[db_results->db_data.content_object_list[result_count].title_len] = '\0';
                }
                else
                {
                    EPGE_ERROR_DBG(("Memory allocation of %d failed for title",
                        db_results->db_data.content_object_list[result_count].title_len));
                }
            }
            /* Content Source Type. */
            source_type = (char *)sqlite3_column_text(stmt, DP_RMD_CONTENT_COL_INDEX_FIELD_TYPE);
            EPGE_DBG(("CacheContentDetailResults: source type [%s]", source_type));
            EPGE_DBG(("CacheContentDetailResults: title [%s]", sqlite3_column_text(stmt, DP_RMD_CONTENT_COL_INDEX_TITLE)));

            if (source_type != NULL)
            {
                if (!strncmp(GROUP_ASSET, source_type, strlen(GROUP_ASSET)))
                {
                    db_results->db_data.content_object_list[result_count].content_source = DP_RMD_CONTENT_SOURCE_TYPE_GROUP;
                    db_results->db_data.content_object_list[result_count].content_type = DP_RMD_CONTENT_TYPE_GROUP;
                    content_type = CU_CONTENT_TYPE_GROUP;
                    group_type = (char *)sqlite3_column_text(stmt, DP_RMD_CONTENT_COL_INDEX_GROUP_TYPE);
                    EPGE_DBG(("CacheContentDetailResults: group type [%s]", group_type));

                    if (group_type != NULL)
                    {
                       if (DPUtil_IsSameStringIgnoringCase(GROUP_TYPE_SHOW, group_type))
                        {
                            db_results->db_data.content_object_list[result_count].group_type = DP_RMD_CONTENT_GROUP_SHOW;
                        }
                        else if (DPUtil_IsSameStringIgnoringCase(GROUP_TYPE_SERIES, group_type))
                        {
                            db_results->db_data.content_object_list[result_count].group_type = DP_RMD_CONTENT_GROUP_SERIES;
                        }
                        else if (DPUtil_IsSameStringIgnoringCase(GROUP_TYPE_PRESENTATION, group_type))
                        {
                            db_results->db_data.content_object_list[result_count].group_type = DP_RMD_CONTENT_GROUP_PRESENTATION;
                        }
                    }
                }
                else if (!DPUtil_IsSameStringIgnoringCase(INDIVIDUAL_ASSET,source_type))
                {
                    db_results->db_data.content_object_list[result_count].content_source = DP_RMD_CONTENT_SOURCE_TYPE_VOD;
                    db_results->db_data.content_object_list[result_count].content_type = DP_RMD_CONTENT_TYPE_INSTANCE;
                }
            }

            /* Content Identifier */
            status = CreateContentIdentifier(content_type, (UBYTE *)sqlite3_column_text(stmt, DP_RMD_CONTENT_COL_INDEX_ID),
                                                           (UBYTE *)sqlite3_column_text(stmt, DP_RMD_CONTENT_COL_INDEX_INSTANCE_ID),
                                                           &(db_results->db_data.content_object_list[result_count].content_identifier));

            EPGE_DBG(("CacheContentDetailResults: CU_CreateContentIdentifier: Content identifier [%s] "
                "status[%d]", db_results->db_data.content_object_list[result_count].content_identifier, status));

            /* Parent Content Identifier */
            content_id = (unsigned char *)sqlite3_column_text(stmt, DP_RMD_CONTENT_COL_INDEX_PARENT_ID);
            if (content_id != NULL)
            {
                CreateContentIdentifier(CU_CONTENT_TYPE_GROUP, content_id, content_id,
                                  &(db_results->db_data.content_object_list[result_count].parent_group_identifier));

                EPGE_DBG(("CacheContentDetailResults: CU_CreateContentIdentifier: parent_identifier: [%s] status[%d]",
                         db_results->db_data.content_object_list[result_count].parent_group_identifier, status));
            }

            /* Parental Rating. */
            db_results->db_data.content_object_list[result_count].parental_rating = \
                (ULONG)sqlite3_column_int(stmt, DP_RMD_CONTENT_COL_INDEX_PARENTAL_RATING);

            /* Duration. */
            db_results->db_data.content_object_list[result_count].duration = \
                (ULONG)sqlite3_column_int(stmt, DP_RMD_CONTENT_COL_INDEX_DURATION);

            /* We need to fetch the season and episode locators along with flags if statement type is season episode locator */
            if(stmt_type == DP_STMT_TYPE_RETRIEVE_SERIES_SEASON_EPSIODE_CONTENT_ID)
            {
                /* Extracting the season locator */
                content_id = (UBYTE *) sqlite3_column_text(stmt, DP_RMD_CONTENT_COL_INDEX_SEASON_LOCATOR);
                EPGE_DBG(("CacheContentDetailResults:season_content_id [%s]", content_id));

                if (NULL != content_id)
                {
                    /* As of now we are using content instance id for both content_id and instance_id fields. Once
                                         UXP database supports both the fields, we need update the values accordingly*/
                    status = CreateContentIdentifier( CU_CONTENT_TYPE_GROUP,
                                                      content_id,
                                                      content_id,
                                                      &(db_results->db_data.content_object_list[result_count].season_content_id));

                    if(OK != status)
                    {
                        EPGE_ERROR_DBG(("CacheContentDetailResults: CreateContentIdentifier: season locator status[%d]", status));
                        result_count++; /* This is done just take care of freeing the memory */
                        sqlite_status =  SQLITE_ERROR;
                        break;
                    }
                }
                else
                {
                    db_results->db_data.content_object_list[result_count].season_content_id = NULL;
                }

                /* Extracting the episode locator */
                content_id = (UBYTE *) sqlite3_column_text(stmt, DP_RMD_CONTENT_COL_INDEX_EPISODE_LOCATOR);
                EPGE_DBG(("CacheContentDetailResults: episode_content_id [%s]", content_id));

                if (NULL != content_id)
                {
                    /* As of now we are using content instance id for both content_id and instance_id fields. Once
                                         UXP database supports both the fields, we need update the values accordingly*/
                    status = CreateContentIdentifier( CU_CONTENT_TYPE_VOD,
                                                      content_id,
                                                      content_id,
                                                      &(db_results->db_data.content_object_list[result_count].episode_content_id));
                    if(OK != status)
                    {
                        EPGE_ERROR_DBG(("CacheContentDetailResults: CreateContentIdentifier: Episode locator status[%d]", status));
                        result_count++; /* This is done just take care of freeing the memory */
                        sqlite_status =  SQLITE_ERROR;
                        break;
                    }
                }
                else
                {
                    db_results->db_data.content_object_list[result_count].episode_content_id = NULL;
                }
            }
        }
        /*
                * When map table has more than one entry and if parent group id is NULL in first entry then try to 
                * fill it using next entries wherever parent group id is available
                */
        else if (db_results->db_data.content_object_list[0].parent_group_identifier == NULL)
        {
            /* Parent Content Identifier */
            content_id = (unsigned char *)sqlite3_column_text(stmt, DP_RMD_CONTENT_COL_INDEX_PARENT_ID);

            if (content_id != NULL)
            {
                CreateContentIdentifier( CU_CONTENT_TYPE_GROUP,
                                         content_id,
                                         content_id,
                                         &(db_results->db_data.content_object_list[0].parent_group_identifier));

                EPGE_DBG(("CacheContentDetailResults: CU_CreateContentIdentifier: parent_identifier: [%s] status[%d]",
                         db_results->db_data.content_object_list[0].parent_group_identifier, status));
            }
        }
        result_count++;
    }

    if(sqlite_status == SQLITE_ERROR)
    {
        /* We need to free-up both episode and season locator memory incase we allocated the memory */
        for(count = 0; count < result_count;count++)
        {
            EPGE_ERROR_DBG(("CacheContentDetailResults: Freeing memory of both season and episode locator"));
            DPMDM_DEALLOC_MEMORY(db_results->db_data.content_object_list[result_count].episode_content_id);
            DPMDM_DEALLOC_MEMORY(db_results->db_data.content_object_list[result_count].season_content_id);
            db_results->db_data.content_object_list[result_count].episode_content_id = NULL;
            db_results->db_data.content_object_list[result_count].season_content_id = NULL;
        }
    }

    EPGE_DBG(("CacheContentDetailResults: Exit sqlite_status[0x%x]",sqlite_status));
    return ((sqlite_status == SQLITE_DONE) ? SQLITE_OK : SQLITE_ERROR);
}

static STATUS GetMetadataResultList(_in_out_ DP_MDM_CACHE_REQUEST_INFO* req_info,
                                    _out_ RMD_DB_RESULT *db_results,
                                     _in_ ULONG request_type,
                                    _in_ ULONG properties_len,
                                    _in_ DP_RMD_METADATA_PROPERTIES *properties_array )
{
    sqlite3_stmt *stmt                                          = NULL;
    int32_t sqlite_status                                       = SQLITE_ERROR;
    STATUS status                                               = OK;
    USHORT idx                                                  = 0;
    USHORT stmt_type                                            = DP_STMT_TYPE_LAST;
    UBYTE lang[SYSTEMLANG_BYTES_IN_ISO639_CODE +1]              = {0};
    USHORT str_len                                            = 0;
    

    /*Get the extract DB language from DB file name path,
      as lang is required for creating systemstrings.*/
    DPVODDB_GetDBLanguage(lang);

    if (NULL != db_results)
    {
        if (DP_RMD_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY == request_type )
        {
            if (IsClassificationIDFilterSet(req_info)) 
            {
                if (IsClassificationTypeFilterSet(req_info))
                {
                    stmt_type = DP_STMT_TYPE_RETRIEVE_CLASSIF_NODE_CLASSIF_TYPE;
                }
                else
                {
                    stmt_type = DP_STMT_TYPE_RETRIEVE_CLASSIF_NODE;
                }
            }
            else
            {
                if (IsClassificationTypeFilterSet(req_info))
                {
                    stmt_type = DP_STMT_TYPE_RETRIEVE_ROOT_CLASSIF_NODE_CLASSIF_TYPE;
                }
                else
                {
                    stmt_type = DP_STMT_TYPE_RETRIEVE_ROOT_CLASSIF_NODE;
                    EPGE_DBG(("GetMetadataResultList Fetch the Root classification statemnt handle"));
                }
            }
        }
        else if (DP_RMD_RETRIEVAL_TYPE_CONTENT_DETAIL == request_type) /* (IsContentIdentifierFilterSet(req_info)) */
        {
            if (IsSeasonOrEpisodeLocatorPropertySet(properties_len, properties_array))
            {
                stmt_type = DP_STMT_TYPE_RETRIEVE_SERIES_SEASON_EPSIODE_CONTENT_ID;
            }
            else
            {
                stmt_type = DP_STMT_TYPE_RETRIEVE_AVAIL_FLAGS;
            }
        }
        else
        {
            EPGE_DBG(("GetMetadataResultList: Request type is not supported by Data provider"));
        }

        status = DPVODDB_GetPreparedStatements(stmt_type, IsRecommendationQuery(req_info), &stmt);

        if ((NULL != stmt) && (OK == status))
        {
            sqlite_status = BindRequestDataToStatement(req_info, stmt);
            EPGE_DBG(("GetMetadataResultList: BindRequestDataToStatement sqlite_status[%d], stmt type[%d]",sqlite_status,stmt_type));

            /* Check if any language filter is set, if so extract it and use it for retrival of result */
            for(idx = 0; idx < req_info->num_filters; idx++)
            {
                EPGE_DBG(("GetMetadataResultList: search filters for language stmt type[%d]",stmt_type));
                if (DP_RMD_FILTER_TYPE_LANGUAGE == req_info->p_filter_params[idx].filter_type)
                {
                    APIStrLen(lang, &str_len);
                    req_info->p_filter_params[idx].config_info.p_config_value = DPMDM_ALLOC_MEMORY(str_len);
                    if (NULL != req_info->p_filter_params[idx].config_info.p_config_value)
                    {
                        EPGE_DBG(("GetMetadataResultList: Language(%s)", lang));    
                        memcpy(req_info->p_filter_params[idx].config_info.p_config_value,lang,str_len);
                        ((UBYTE *)req_info->p_filter_params[idx].config_info.p_config_value)[str_len - 1] = '\0';
                    }
                    else
                    {
                        status = ERROR;
                        req_info->p_filter_params[idx].config_info.p_config_value = NULL;
                    }           
                    sqlite_status |= ((status == OK) ? SQLITE_OK : SQLITE_ERROR);
                    break;
                }
            }

            if (SQLITE_OK == sqlite_status)
            {
                EPGE_DBG(("GetMetadataResultList: stmt_type is [%x]",stmt_type));
                if ((DP_STMT_TYPE_RETRIEVE_ROOT_CLASSIF_NODE == stmt_type) ||
                    (DP_STMT_TYPE_RETRIEVE_CLASSIF_NODE == stmt_type) ||
                    (DP_STMT_TYPE_RETRIEVE_CLASSIF_NODE_CLASSIF_TYPE == stmt_type) ||
                    (DP_STMT_TYPE_RETRIEVE_ROOT_CLASSIF_NODE_CLASSIF_TYPE == stmt_type))
                {
                    sqlite_status = CacheClassifHeirarchyResults(stmt, lang, db_results);
                }
                else if ((DP_STMT_TYPE_RETRIEVE_AVAIL_FLAGS == stmt_type) ||
                         (DP_STMT_TYPE_RETRIEVE_SERIES_SEASON_EPSIODE_CONTENT_ID == stmt_type))
                {
                    sqlite_status = CacheContentDetailResults(stmt, stmt_type, db_results);
                }
                else
                {
                    sqlite_status =  SQLITE_ERROR;
                }

                if (SQLITE_OK == sqlite_status)
                {
                    if (SQLITE_OK != (sqlite_status = sqlite3_reset(stmt)))
                    {
                        status = ERROR;
                        EPGE_ERROR_DBG(("GetMetadataResultList: sqlite3_reset Failed for stmt_handle: 0x%x", stmt));
                    }
                    if (SQLITE_OK != (sqlite_status = sqlite3_clear_bindings(stmt)))
                    {
                        status = ERROR;
                        EPGE_ERROR_DBG(("GetMetadataResultList: sqlite3_clear_bindings Failed for stmt_handle: 0x%x", stmt));
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("GetMetadataResultList: CacheClassifHeirarchyResults: Failed for stmt_handle: 0x%x", stmt));
                    status = ERROR;
                }
            }
        }
    }
    EPGE_DBG(("GetMetadataResultList: Exit status[%d]",status));

    return status;
}

static STATUS GetDataFromDB(_in_out_ DP_MDM_CACHE_REQUEST_INFO* req_info,
                            _out_ USHORT *result_count)
{
    STATUS  status          = ERROR;
    USHORT stmt_type        = DP_STMT_TYPE_LAST;
    sqlite3 *dbe_db_handle  = NULL;
    sqlite3_stmt *stmt      = NULL;

    if (NULL != result_count)
    {
        status = DPVODDB_OpenDB(&dbe_db_handle);
        if (OK == status)
        {
            status = DPVODDB_PrepareStatements(dbe_db_handle);
            if ((OK == status) && (!IsContentIdentifierFilterSet(req_info)))
            {
                if (IsClassificationIDFilterSet(req_info))
                {
                    if(IsClassificationTypeFilterSet(req_info))
                    {
                        stmt_type = DP_STMT_TYPE_COUNT_PER_PARENT_NODE_ID_CLASSIF_TYPE;
                    }
                    else
                    {
                        stmt_type = DP_STMT_TYPE_COUNT_PER_PARENT_NODE_ID;
                    }
                }
                else
                {
                    if (IsClassificationTypeFilterSet(req_info))
                    {
                        stmt_type = DP_STMT_TYPE_COUNT_ROOT_CLASSIF_NODE_CLASSIF_TYPE;
                    }
                    else
                    {
                        stmt_type = DP_STMT_TYPE_COUNT_ROOT_CLASSIF_NODE;
                    }
                }

                if (OK == DPVODDB_GetPreparedStatements(stmt_type, IsRecommendationQuery(req_info), &stmt) ) {
                    status = GetMetadataResultListSize(req_info, stmt, result_count);
                    EPGE_DBG(("GetDataFromDB: GetMetadataResultListSize:[%d]", *result_count));
                }
            }
            else if (OK == status)
            {
                /* Since a content detail query will be fetched for a single content, the result_count is set to 1*/
                *result_count = 1;
                EPGE_DBG(("GetDataFromDB: IsContentIdentifierFilterSet:[TRUE] result_count[%d]", *result_count));
            }
        }
    }
    EPGE_DBG(("GetDataFromDB: Exit status[%d]",status));
    return status;
}

static STATUS FindFreeSlot(USHORT *slot)
{
    STATUS status = ERROR;
    USHORT idx = 0;

    for (idx = 0; idx < DP_RMD_MAX_RESPONSE_CACHE_SIZE; idx++)
    {
        if (DP_RMD_INVALID_REQ_HANDLE == f_mdm_db_response[idx].req_handle)
        {
            status = OK;
            *slot = idx;
            break;
        }
    }
    if (idx == DP_RMD_MAX_RESPONSE_CACHE_SIZE)
    {
        EPGE_ERROR_DBG(("FindFreeSlot: All the slots are filled. Please Free it !!!"));
    }
    EPGE_DBG(("FindFreeSlot: Exit status[%d]",status));
    return status;
}

static STATUS CacheRequestData(_in_ DP_RMD_Request_Handle req_handle,
    _in_out_ DP_MDM_CACHE_REQUEST_INFO* req_info, _in_ USHORT result_count, _in_ ULONG request_type,
    _in_ ULONG properties_len, _in_ DP_RMD_METADATA_PROPERTIES *properties_array )
{
    USHORT slot = 0;
    STATUS status = ERROR;

    status = FindFreeSlot(&slot);
    if (OK == status)
    {
        if (DP_RMD_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY == request_type)
        {
            f_mdm_db_response[slot].db_data.classif_object_list = \
                (RMD_DB_CLASSIF_OBJECT *)DPMDM_ALLOC_MEMORY(result_count * (sizeof(RMD_DB_CLASSIF_OBJECT)));
            memset(f_mdm_db_response[slot].db_data.classif_object_list,0, (sizeof(RMD_DB_CLASSIF_OBJECT)));
        }
        else
        {
            f_mdm_db_response[slot].db_data.content_object_list = \
                (RMD_DB_CONTENT_OBJECT *)DPMDM_ALLOC_MEMORY(result_count * (sizeof(RMD_DB_CONTENT_OBJECT)));
            memset(f_mdm_db_response[slot].db_data.content_object_list,0, (sizeof(RMD_DB_CONTENT_OBJECT)));
        }

        status = GetMetadataResultList(req_info, &f_mdm_db_response[slot],request_type,
                                            properties_len, properties_array);
        if (OK == status)
        {
            f_mdm_db_response[slot].result_count = result_count;
            req_info->actual_count = result_count;
        }
        /* We need to update the req_type and handle inorder to free the memory allocated for response 
        slot during metadata response destroy call */
        f_mdm_db_response[slot].req_type = request_type;
        f_mdm_db_response[slot].req_handle = req_handle;
    }
    else
    {
        EPGE_ERROR_DBG(("CacheRequestData: Cannot cache the response, since all slots are occupied !!!"));
    }

    EPGE_DBG(("CacheRequestData: Exit status[%d]",status));
    return status;
}

static STATUS CreateContentIdentifier(CU_CONTENT_TYPE type, UBYTE *content_id,
                                  UBYTE *content_inst_id, UBYTE **content_identifier)
{
    CU_CONTENT_REFERENCE content_ref = {0};
    STATUS status = ERROR;
    *content_identifier = (UBYTE *)DPMDM_ALLOC_MEMORY(EPGE_MAX_LOCATOR_URI_LENGTH);

    if (NULL != *content_identifier)
    {
        content_ref.content_id = content_id;
        content_ref.content_instance_id = content_inst_id;

        status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_CMDC, type, &content_ref,
                        *content_identifier, EPGE_MAX_LOCATOR_URI_LENGTH);

        if (status != OK)
        {
            /* Free memory. */
            DPMDM_DEALLOC_MEMORY(*content_identifier);
            *content_identifier = NULL;
        }
    }

    return status;
}

