/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name                : MHSI
*  Task/Module Name            : Service Lookup Table / Query Controller
*  File Name                   : mhsi_qc_slt.c
*  Author                      : Srinivasa Gopala.P.K.
*  Originated                  : 27/04/2010
*
*  Description                 : This source file contains the implemention
*                                w.r.t service database information extraction.
*
******************************************************************************/
/* ANSI Includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <string.h>
#include <stdbool.h>
#include <stdlib.h>

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/* CMCF Includes */
#include "system_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "diag_log.h"
#include "systemstring.h"

/* API Includes  */
#include "apimhsi.h"
#include "binxml_api.h"
#include "dbengine_api.h"

/* MHSI Includes */
#include "mhsi_internal.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_qc_internal.h"
#include "mhsi_log.h"
#include "mhsi_cfg.h"
#include "mhsi_qc_binxml_hlpr.h"
#include "mhsi_memman.h"

/*! @brief  value to check db open or not */
#define MHSI_QC_SLT_DB_OPEN (0x00000001U)

/*! @brief  values to check whether statement prepared or not */
#define MHSI_QC_SLT_DB_PER_SERV_REF (0x00000002U)
#define MHSI_QC_SLT_DB_PER_SERV_KEY (0x00000004U)
#define MHSI_QC_SLT_DB_ALL_SERV_KEYS (0x00000008U)

/** Enumeration of the various types of queries possible on the SLT */
typedef enum
{
    MHSI_QC_SLT_QUERY_TYPE_PER_SERV_REF        = 0,
    MHSI_QC_SLT_QUERY_TYPE_PER_SERV_KEY        = 1,
    MHSI_QC_SLT_QUERY_TYPE_ALL_SERV_KEYS       = 2
}MHSI_QC_SLT_QUERY_TYPES;


/*! @brief  structure to maintain service db information */
typedef struct MHSI_QC_SLT_DB_MGMT_TAG
{
    char file_name[MHSI_MAX_FILE_NAME_LENGTH];
    DBENGINE_API_DbContext *dbHandle;
    MHSI_QC_SEGMENT_STATE segment_state;
    uint32_t db_state;
    /* Prepared Statements */
    DBENGINE_API_Stmt *stmt_per_serv_ref;
    DBENGINE_API_Stmt *stmt_per_serv_hdl;
    DBENGINE_API_Stmt *stmt_all_serv_hdls;
    uint8_t user_count;
    bool awaiting_release;
}MHSI_QC_SLT_DB_MGMT;

extern MHSI_QC_SVC_FILTER_LIST_PROP g_mhsi_svcfilter_prop;


MHSI_QC_SERVICE_CACHE_ELEM* g_mhsi_qc_slt_cache;
static MHSI_QC_SLT_DB_MGMT f_mhsi_qc_slt_db;
bool g_mhsi_qc_service_cache_populated = (bool)false;

MHSI_INT_STATUS MHSI_QC_GetAllServiceDbInfoCallback(
                                        void* pArg,
                                        int32_t argc,
                                        const char** str_val,
                                        const int32_t* str_len,
                                        const int32_t* int_val,
                                        void* result);

MHSI_INT_STATUS MHSI_QC_GetServHdlCallback(
                                        void* pArg,
                                        int32_t argc,
                                        const char** str_val,
                                        const int32_t* str_len,
                                        const int32_t* int_val,
                                        void* result);

MHSI_INT_STATUS MHSI_QC_GetServRefCallback(
                                        void* pArg,
                                        int32_t argc,
                                        const char** str_val,
                                        const int32_t* str_len,
                                        const int32_t* int_val,
                                        void* result);

/*******************************************************************************
 *  Function Name : MHSI_QC_AddCachePropertiesCommon
 ******************************************************************************/
 /*!
 *  @brief          Add common properties to a service cache element.
 *
 *  @param[in]      p_cache_elem  - Cache element to update.
 *  @param[in]      lcn           - Service channel num.
 *  @param[in]      service_genre - Service genre.
 *  @param[in]      p_props       - Pointer to service properties.
 *
 ******************************************************************************/
static void MHSI_QC_AddCachePropertiesCommon(
                           MHSI_QC_SERVICE_CACHE_ELEM                         *p_cache_elem,
                           uint16_t                                            lcn,
                           uint8_t                                             service_genre,
                           const MHSI_API_SERVICE_PROPERTIES_ADDITIONAL_PROPS *p_props)
/******************************************************************************/
{
    p_cache_elem->service_prop.lcn           = lcn;
    p_cache_elem->service_prop.service_genre = service_genre;

    if ((p_props->num_params > 0U) && (p_props->params != NULL) &&
        (p_props->params->type == MHSI_API_SERVICE_PARAM_TYPE_FLAGS))
    {
        p_cache_elem->service_prop.mask         = p_props->params->service_param.service_flags.mask;
        p_cache_elem->service_prop.service_flag = p_props->params->service_param.service_flags.value;
    }
    else
    {
        p_cache_elem->service_prop.mask         = MHSI_QC_DEFAULT_MASK;
        p_cache_elem->service_prop.service_flag = 0U;
    }
}

/*******************************************************************************
 *  Function Name : MHSI_QC_AddCachePropertiesBySvcKey
 ******************************************************************************/
 /*!
 *  @brief          Add properties to a service cache element.
 *
 *  @param[in]      p_cache_elem  - Cache element to update.
 *  @param[in]      svc_key       - Service key reference.
 *  @param[in]      lcn           - Service channel num.
 *  @param[in]      service_genre - Service genre.
 *  @param[in]      p_props       - Pointer to service properties.
 *
 ******************************************************************************/
void MHSI_QC_AddCachePropertiesBySvcKey(
                           MHSI_QC_SERVICE_CACHE_ELEM                         *p_cache_elem,
                           uint16_t                                            svc_key,
                           uint16_t                                            lcn,
                           uint8_t                                             service_genre,
                           const MHSI_API_SERVICE_PROPERTIES_ADDITIONAL_PROPS *p_props)
/******************************************************************************/
{
    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_AddCachePropertiesBySvcKey");

    p_cache_elem->service_prop.service_key = svc_key;

    MHSI_QC_AddCachePropertiesCommon(p_cache_elem, lcn, service_genre, p_props);

    p_cache_elem->slot = MHSI_QC_SVC_SLOT_IN_USE;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_AddCachePropertiesBySvcRef
 ******************************************************************************/
 /*!
 *  @brief          Add properties to a service cache element.
 *
 *  @param[in]      p_cache_elem  - Cache element to update.
 *  @param[in]      p_svc_ref     - Service triplet reference.
 *  @param[in]      lcn           - Service channel num.
 *  @param[in]      service_genre - Service genre.
 *  @param[in]      p_props       - Pointer to service properties.
 *
 ******************************************************************************/
void MHSI_QC_AddCachePropertiesBySvcRef(
                           MHSI_QC_SERVICE_CACHE_ELEM                         *p_cache_elem,
                           const MHSI_API_SERVICE_REF                         *p_svc_ref,
                           uint16_t                                            lcn,
                           uint8_t                                             service_genre,
                           const MHSI_API_SERVICE_PROPERTIES_ADDITIONAL_PROPS *p_props)
/******************************************************************************/
{
    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_AddCachePropertiesBySvcRef");

    p_cache_elem->service_prop.service_reference.network_id = p_svc_ref->network_id;
    p_cache_elem->service_prop.service_reference.service_id = p_svc_ref->service_id;
    p_cache_elem->service_prop.service_reference.ts_id      = p_svc_ref->ts_id;

    MHSI_QC_AddCachePropertiesCommon(p_cache_elem, lcn, service_genre, p_props);

    p_cache_elem->slot = MHSI_QC_SVC_SLOT_IN_USE;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_UpdateCacheSize
 ******************************************************************************/
 /*!
 *  @brief          Updates the cache size.
 *
 *  @param[in]      cache_index.
 *
 ******************************************************************************/
void MHSI_QC_UpdateCacheSize(uint32_t cache_index)
/******************************************************************************/
{
    if (cache_index > g_mhsi_svcfilter_prop.svcfilter_last_valid_index)
    {
        g_mhsi_svcfilter_prop.svcfilter_last_valid_index = cache_index;
    }
}


/*******************************************************************************
 *  Function Name : MHSI_QC_AddServiceToCache
 ******************************************************************************/
 /*!
 *  @brief          Adds a list of service properties to the service cache.
 *
 *  @param[in]      num_of_services      - Number of services to add to cache.
 *  @param[in]      p_service_properties - Service properties to add.
 *
 *  @return         MHSI_INT_STATUS_OK if successfully updated,
 *                  otherwise MHSI_INT_STATUS_NOT_OK.
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_AddServiceToCache(uint16_t                              num_of_services,
                                          const MHSI_API_SERVICE_PROPERTIES_EX *p_service_properties)
/******************************************************************************/
{
    MHSI_INT_STATUS status           = MHSI_INT_STATUS_OK;
    uint32_t        svc_index;
    uint32_t        cache_index      = 0u;
    uint32_t        max_cache_size   = 0u;
    bool            use_service_key  = false;
    bool            free_slot_found  = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_AddServiceToCache");

    max_cache_size = MHSI_CFG_GetMaxServicesInLineUp();
    use_service_key = MHSI_CFG_UsingServiceKeyReference();

    for (svc_index = 0U; svc_index < num_of_services; svc_index++)
    {
        free_slot_found = false;
        while ((cache_index < max_cache_size) && (free_slot_found == false))
        {
            if (g_mhsi_qc_slt_cache[cache_index].slot == MHSI_QC_SVC_SLOT_NOT_IN_USE)
            {
                free_slot_found = true;
                /* MHSI will be configured to either accept service references using
                 * a DVB triplet or an XSI key but not both.
                 * Check here to verify the correct reference type has been passed in. */
                if (true == use_service_key)
                {
                    if (MHSI_API_SERVICE_REF_KEY == p_service_properties[svc_index].service_reference.type)
                    {
                        MHSI_QC_AddCachePropertiesBySvcKey(
                                     &g_mhsi_qc_slt_cache[cache_index],
                                     p_service_properties[svc_index].service_reference.ref.key,
                                     p_service_properties[svc_index].lcn,
                                     p_service_properties[svc_index].service_genre,
                                     &(p_service_properties[svc_index].props));
                    }
                    else
                    {
                        MHSI_QC_LOG_ERROR(("Attempting to add service using service triplet when MHSI is configured to use service key"));
                        status = MHSI_INT_STATUS_FEATURE_NOT_SUPPORTED;
                    }
                }
                else
                {
                    if (MHSI_API_SERVICE_REF_TRIPLET == p_service_properties[svc_index].service_reference.type)
                    {

                        MHSI_QC_AddCachePropertiesBySvcRef(
                                     &g_mhsi_qc_slt_cache[cache_index],
                                     &(p_service_properties[svc_index].service_reference.ref.triplet),
                                     p_service_properties[svc_index].lcn,
                                     p_service_properties[svc_index].service_genre,
                                     &(p_service_properties[svc_index].props));
                    }
                    else
                    {
                        MHSI_QC_LOG_ERROR(("Attempting to add service using service key when MHSI is configured to use service triplet"));
                        status = MHSI_INT_STATUS_FEATURE_NOT_SUPPORTED;
                    }

                }

                MHSI_QC_UpdateCacheSize(cache_index);

                MHSI_QC_LOG_INFO1(("Added service to MHSI line up %u: Service ref: (svc %u : ts %u : nw %u) or (key %u), Lcn: %u, Genre %u",
                                   cache_index,
                                   g_mhsi_qc_slt_cache[cache_index].service_prop.service_reference.service_id,
                                   g_mhsi_qc_slt_cache[cache_index].service_prop.service_reference.ts_id,
                                   g_mhsi_qc_slt_cache[cache_index].service_prop.service_reference.network_id,
                                   g_mhsi_qc_slt_cache[cache_index].service_prop.service_key,
                                   g_mhsi_qc_slt_cache[cache_index].service_prop.lcn,
                                   g_mhsi_qc_slt_cache[cache_index].service_prop.service_genre));
            }
            cache_index++;
        }
    }

    if (cache_index == max_cache_size)
    {
        MHSI_QC_LOG_ERROR(("No more services can be added"));
        status = MHSI_INT_STATUS_NOT_OK;
    }

    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_RetreiveBinXmlServiceFlags
 ******************************************************************************/
 /*!
 *  @brief          Retrieve the service flags from the BinXML service column.
 *
 *  @param[in]      pp_str_val - Array of character pointers to string values
 *                               retrieved from the record.
 *  @param[in]      p_str_len  - Array of integer pointers to lengths of the
 *                               string values in str_val.
 *  @param[out]     p_flags    - The retrieved BinXML service flags.
 *
 *  @return         MHSI_INT_STATUS_OK if successfully retrieved,
 *                  otherwise MHSI_INT_STATUS_NOT_OK.
 *
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_RetreiveBinXmlServiceFlags(const char            **pp_str_val,
                                                          const int32_t          *p_str_len,
                                                          MHSI_API_SERVICE_FLAGS *p_flags)
/******************************************************************************/
{
    MHSI_INT_STATUS                 status     = MHSI_INT_STATUS_NOT_OK;
    char                           *p_fragment = NULL;
    MHSI_QC_BINXML_PARAM            binxml_param;
    MHSI_QC_SERVICE_SCHEMA_FIELDS   service_schema_fields;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_RetreiveBinXmlServiceFlags");
    MHSI_QC_LOG_FN_ENTRY();

    pp_str_val = pp_str_val;

    p_fragment = (char*)MHSI_QC_MALLOC((uint32_t)p_str_len[MHSI_QC_RESULT_ELEMENT_4] + 1U);

    if (NULL != p_fragment)
    {
        memcpy(p_fragment,
               pp_str_val[MHSI_QC_RESULT_ELEMENT_4],
               (size_t)p_str_len[MHSI_QC_RESULT_ELEMENT_4]);

        (p_fragment)[p_str_len[MHSI_QC_RESULT_ELEMENT_4]] = NULL_TERMINATOR;
    }

    if (NULL == p_fragment)
    {
        MHSI_QC_LOG_INFO1(("BinXML fragment is not found"));
    }
    else
    {
        memset(&(service_schema_fields),0xFF, sizeof(MHSI_QC_SERVICE_SCHEMA_FIELDS));

        service_schema_fields.media_list = NULL;
        service_schema_fields.required_fields = MHSI_QC_SVC_SCHEMA_FIELD_SERVICE_FLAGS;

        status = MHSI_QC_BinXMLDecodeResourceManagement(MHSI_QC_XML_SCHEMA_TYPE_SERVICE,
                                                        (void *)&service_schema_fields,
                                                        true);
        if (MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("Resource allocation failed for BinXML decoding."));
        }
        else
        {
            binxml_param.schema_type = MHSI_QC_XML_SCHEMA_TYPE_SERVICE;
            binxml_param.tag = NULL;
            binxml_param.binxml_output.svc_schema_output = &service_schema_fields;


            MHSI_QC_LOG_INFO1(("Decoding BinXML"));
            status = MHSI_QC_DecodeBinXML((char*)p_fragment, &binxml_param);
            if (MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("Decoding of Service BinXML failed"));
            }
            else
            {
                if (service_schema_fields.service_flags == MHSI_INT_INVALID_NUMBER)
                {
                    MHSI_QC_LOG_ERROR(("BinXML service flags are invalid"));
                }
                else
                {
                    *p_flags = (MHSI_API_SERVICE_FLAGS)service_schema_fields.service_flags;
                    status = MHSI_INT_STATUS_OK;
                }
            }

            /* Free the resources allocated for BinXML decode */
            (void)MHSI_QC_BinXMLDecodeResourceManagement(MHSI_QC_XML_SCHEMA_TYPE_SERVICE,
                                                         (void *)&service_schema_fields,
                                                         false);
        }
        MHSI_QC_FREE(p_fragment);
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_UpdateServiceCacheWithDBInfo
 ******************************************************************************/
 /*!
 *  @brief          Update the service cache with information from the database.
 *
 *  @param[in]      svc_index   - Service cache index.
 *  @param[in]      db_sref_val - Intermediate service database sref column value.
 *  @param[in]      argc        - Number of args returned from SQL query.
 *  @param[in]      pp_str_vals - Pointer to string arguments.
 *  @param[in]      p_str_lens  - Pointer to string length arguments.
 *  @param[in]      p_int_vals  - Pointer to integer arguments.
 *
 *  @return         MHSI_INT_STATUS_OK if successfully retrieved,
 *                  otherwise MHSI_INT_STATUS_NOT_OK.
 *
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_UpdateServiceCacheWithDBInfo(uint32_t       cache_index,
                                                            uint32_t       db_sref_val,
                                                            int32_t        argc,
                                                            const char   **pp_str_vals,
                                                            const int32_t *p_str_lens,
                                                            const int32_t *p_int_vals)
/******************************************************************************/
{
    MHSI_INT_STATUS         status = MHSI_INT_STATUS_OK;
    MHSI_API_SERVICE_FLAGS  binxml_service_flags = 0u;
    MHSI_API_SERVICE_FLAGS  service_flags;
    uint32_t                service_flags_mask = 0U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_UpdateServiceCacheWithDBInfo");
    MHSI_QC_LOG_FN_ENTRY();

    g_mhsi_qc_slt_cache[cache_index].s_handle = (uint32_t)p_int_vals[MHSI_QC_RESULT_ELEMENT_0];

    /* Service found in directory.db. So this is a valid service. */
    g_mhsi_qc_slt_cache[cache_index].is_valid = true;

    if (((MHSI_QC_RESULT_ELEMENT_VALUES)argc == MHSI_QC_RESULT_ELEMENT_5) &&
        (NULL != pp_str_vals[MHSI_QC_RESULT_ELEMENT_4]))
    {
        if (MHSI_INT_STATUS_OK != MHSI_QC_RetreiveBinXmlServiceFlags(
                                                    pp_str_vals,
                                                    p_str_lens,
                                                    &binxml_service_flags))
        {
            MHSI_QC_LOG_ERROR(("Failed to retrieve binxml service flags for s_handle 0x%X",
                               g_mhsi_qc_slt_cache[cache_index].s_handle));
            status = MHSI_INT_STATUS_NOT_OK;
        }
        else
        {
            /* Merge flags in cache and binXML */
            service_flags      = g_mhsi_qc_slt_cache[cache_index].service_prop.service_flag;
            service_flags_mask = g_mhsi_qc_slt_cache[cache_index].service_prop.mask;
            MHSI_QC_LOG_INFO1(("Service flags before mapping: 0x%X", service_flags));

            /* Map binXML and cache flags using mask provided */
            service_flags = MHSI_QC_MapSvcFlagsSchemaToAPI(binxml_service_flags,
                                                           service_flags,
                                                           0U,
                                                           service_flags_mask);

            MHSI_QC_LOG_INFO1(("Service flags after mapping: 0x%X", service_flags));
            g_mhsi_qc_slt_cache[cache_index].service_prop.service_flag = service_flags;
        }
    }

    /*
     * Intermediate service database is required only if relative search is
     * enabled or we are using the table for faster cache lookup.
     * Please refer config file to configure appropriately.
     */
    if (true == MHSI_CFG_RetrieveIntermediateServDBInfo())
    {
        if (MHSI_INT_STATUS_OK != MHSI_QC_SVCFLTR_ServiceDBInsert(
                                    g_mhsi_qc_slt_cache[cache_index].s_handle,
                                    db_sref_val,
                                    &(g_mhsi_qc_slt_cache[cache_index].service_prop)))
        {
            MHSI_QC_LOG_ERROR(("Intermediate Database service insertion failed"));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    MHSI_QC_LOG_INFO3(("serv_hdl: %u", g_mhsi_qc_slt_cache[cache_index].s_handle));

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_UpdateCacheBySvcRef
 ******************************************************************************/
 /*!
 *  @brief          Update the service cache with DB info using service reference.
 *
 *  @param[in]      p_svc_ref   - Service triplet reference.
 *  @param[in]      argc        - Number of args returned from SQL query.
 *  @param[in]      pp_str_vals - Pointer to string arguments.
 *  @param[in]      p_str_lens  - Pointer to string length arguments.
 *  @param[in]      p_int_vals  - Pointer to integer arguments.
 *
 *  @return         MHSI_INT_STATUS_OK if successfully retrieved,
 *                  otherwise MHSI_INT_STATUS_NOT_OK.
 *
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_UpdateCacheBySvcRef(const MHSI_API_SERVICE_REF *p_svc_ref,
                                                   int32_t                     argc,
                                                   const char                **pp_str_vals,
                                                   const int32_t              *p_str_lens,
                                                   const int32_t              *p_int_vals)
/******************************************************************************/
{
    MHSI_INT_STATUS       status = MHSI_INT_STATUS_OK;
    uint32_t              cache_index = 0U;
    MHSI_API_SERVICE_REF *p_cache_ref;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_UpdateCacheBySvcRef");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_QC_LOG_INFO3(("Checking service cache (size %u): svc_id %u, ts_id %u, net_id %u",
                       g_mhsi_svcfilter_prop.svcfilter_last_valid_index,
                       p_svc_ref->service_id,
                       p_svc_ref->ts_id,
                       p_svc_ref->network_id));

    for (cache_index = 0U; cache_index <= g_mhsi_svcfilter_prop.svcfilter_last_valid_index; cache_index++)
    {
        p_cache_ref = &(g_mhsi_qc_slt_cache[cache_index].service_prop.service_reference);
        if ((g_mhsi_qc_slt_cache[cache_index].slot == MHSI_QC_SVC_SLOT_IN_USE) &&
            (p_cache_ref->service_id == p_svc_ref->service_id) &&
            (p_cache_ref->network_id == p_svc_ref->network_id) &&
            (p_cache_ref->ts_id      == p_svc_ref->ts_id))
        {
            if (MHSI_INT_STATUS_OK != MHSI_QC_UpdateServiceCacheWithDBInfo(
                                                 cache_index,
                                                 MHSI_QC_CREATE_INT_DB_SREF_FROM_SERVICE_REF(p_svc_ref),
                                                 argc,
                                                 pp_str_vals,
                                                 p_str_lens,
                                                 p_int_vals))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UpdateServiceCacheWithDBInfo() Failed"));
                status = MHSI_INT_STATUS_NOT_OK;
            }
            else
            {

                MHSI_QC_LOG_INFO1(("Updated service in cache : svc_id %u, ts_id %u, net_id %u",
                                   p_svc_ref->service_id,
                                   p_svc_ref->ts_id,
                                   p_svc_ref->network_id));
            }
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_UpdateCacheBySvcKey
 ******************************************************************************/
 /*!
 *  @brief          Update the service cache with DB info using service key.
 *
 *  @param[in]      svc_key     - Service key reference.
 *  @param[in]      argc        - Number of args returned from SQL query.
 *  @param[in]      pp_str_vals - Pointer to string arguments.
 *  @param[in]      p_str_lens  - Pointer to string length arguments.
 *  @param[in]      p_int_vals  - Pointer to integer arguments.
 *
 *  @return         MHSI_INT_STATUS_OK if successfully retrieved,
 *                  otherwise MHSI_INT_STATUS_NOT_OK.
 *
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_UpdateCacheBySvcKey(uint16_t       svc_key,
                                                   int32_t        argc,
                                                   const char   **pp_str_vals,
                                                   const int32_t *p_str_lens,
                                                   const int32_t *p_int_vals)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    uint32_t        svc_index = 0U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_UpdateCacheBySvcKey");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_QC_LOG_INFO3(("Checking service cache (size %u): svc_key %u",
                       g_mhsi_svcfilter_prop.svcfilter_last_valid_index,
                       svc_key));

    for (svc_index = 0U; svc_index <= g_mhsi_svcfilter_prop.svcfilter_last_valid_index; svc_index++)
    {
        if ((g_mhsi_qc_slt_cache[svc_index].slot == MHSI_QC_SVC_SLOT_IN_USE) &&
            (g_mhsi_qc_slt_cache[svc_index].service_prop.service_key == svc_key))
        {
            if (MHSI_INT_STATUS_OK != MHSI_QC_UpdateServiceCacheWithDBInfo(
                                                 svc_index,
                                                 MHSI_QC_CREATE_INT_DB_SREF_FROM_SERVICE_KEY(svc_key),
                                                 argc,
                                                 pp_str_vals,
                                                 p_str_lens,
                                                 p_int_vals))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UpdateServiceCacheWithDBInfo() Failed"));
                status = MHSI_INT_STATUS_NOT_OK;
            }
            else
            {
                MHSI_QC_LOG_INFO1(("Updated service in cache : svc_key %u", svc_key));
            }
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_GetAllServiceDbInfoCallback
 ******************************************************************************/
 /*!
 *  @brief          Callback function to store all service triplets into global
 *                  service cache.
 *
 *
 *  @param[in]      pArg - parameter passed to the callback at the onset of
 *                         execution of the SQL statement.
 *  @param[in]      argc - is the number of columns retrieved per record.
 *  @param[in]      str_val - an array of character pointers to string values
 *                            retrieved from the record.
 *  @param[in]      str_len - an array of integer pointers to lengths of the
 *                            string values in str_val.
 *  @param[in]      int_val - an array of integer pointers to integral values
 *                            retrieved from the record.
 *  @param[out]     results - a count of the number of records retrieved.
 *
 *
 *  @return             Returns status '0' as sought by SQLite.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_GetAllServiceDbInfoCallback(
                                            void          *p_args,
                                            int32_t        argc,
                                            const char   **pp_str_vals,
                                            const int32_t *p_str_lens,
                                            const int32_t *p_int_vals,
                                            void          *p_results)
/******************************************************************************/
{
    MHSI_INT_STATUS      status = MHSI_INT_STATUS_OK;
    MHSI_API_SERVICE_REF svc_ref;
    uint32_t             svc_key;
    uint32_t             ii;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetAllServiceDbInfoCallback");
    MHSI_QC_LOG_PARAMS(("Entry."));

    p_args = p_args;
    p_str_lens = p_str_lens;
    p_results = p_results;

    MHSI_QC_LOG_INFO2(("Returned service info:"));
    for (ii = 0u; ii < argc; ii++)
    {
        MHSI_QC_LOG_INFO2(("%u: [ %u %u '%s']",
                           ii,
                           p_int_vals[ii],
                           p_str_lens[ii],
                           pp_str_vals[ii]));
    }

    if (true == MHSI_CFG_UsingServiceKeyReference())
    {
        /* The binxml fragment is will be element 4 and the key will
           be element 5. See MHSI_QC_BuildDynQuery(). */
        if ((argc != MHSI_QC_RESULT_ELEMENT_6) ||
            (NULL == pp_str_vals[MHSI_QC_RESULT_ELEMENT_5]) ||
            (0u   == p_str_lens[MHSI_QC_RESULT_ELEMENT_5]))
        {
            MHSI_QC_LOG_ERROR(("Failed to retrieve service key field"));
            status = MHSI_INT_STATUS_NOT_OK;
        }
        else
        {
            svc_key = ((uint16_t)(atoi(pp_str_vals[MHSI_QC_RESULT_ELEMENT_5])));

            if (MHSI_INT_STATUS_OK != MHSI_QC_UpdateCacheBySvcKey(svc_key,
                                                                  argc,
                                                                  pp_str_vals,
                                                                  p_str_lens,
                                                                  p_int_vals))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UpdateCacheBySvcRef() Failed : service_key %u",
                                   svc_key));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }
    }
    else
    {
        svc_ref.service_id = ((uint16_t)p_int_vals[MHSI_QC_RESULT_ELEMENT_1]);
        svc_ref.network_id = ((uint16_t)p_int_vals[MHSI_QC_RESULT_ELEMENT_2]);
        svc_ref.ts_id      = ((uint16_t)p_int_vals[MHSI_QC_RESULT_ELEMENT_3]);

        if (MHSI_INT_STATUS_OK != MHSI_QC_UpdateCacheBySvcRef(&svc_ref,
                                                              argc,
                                                              pp_str_vals,
                                                              p_str_lens,
                                                              p_int_vals))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UpdateCacheBySvcRef() Failed : svc_id %u  ts_id %u  nw_id %u",
                               svc_ref.service_id,
                               svc_ref.ts_id,
                               svc_ref.network_id));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_GetServHdlCallback
 ******************************************************************************/
 /*!
 *  @brief          Callback function to store service handle.
 *
 *
 *  @param[in]      pArg - parameter passed to the callback at the onset of
 *                         execution of the SQL statement.
 *  @param[in]      argc - is the number of columns retrieved per record.
 *  @param[in]      str_val - an array of character pointers to string values
 *                            retrieved from the record.
 *  @param[in]      str_len - an array of integer pointers to lengths of the
 *                            string values in str_val.
 *  @param[in]      int_val - an array of integer pointers to integral values
 *                            retrieved from the record.
 *  @param[out]     results - a count of the number of records retrieved.
 *
 *
 *  @return             Returns status '0' as sought by SQLite.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_GetServHdlCallback(
                                        void* pArg,
                                        int32_t argc,
                                        const char** str_val,
                                        const int32_t* str_len,
                                        const int32_t* int_val,
                                        void* result)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    int32_t* serv_hdl;


    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetServHdlCallback");
    MHSI_QC_LOG_PARAMS(("Entry."));

    str_val = str_val;
    str_len = str_len;
    argc    = argc;
    result = result;

    serv_hdl = (int32_t*)pArg;

    *serv_hdl = int_val[MHSI_QC_RESULT_ELEMENT_0];

    MHSI_QC_LOG_INFO3(("serv_hdl: %u", int_val[MHSI_QC_RESULT_ELEMENT_0]));

    MHSI_QC_LOG_RETURN(("Exit"));
    return status;

}

/*******************************************************************************
 *  Function Name : MHSI_QC_GetServRefCallback
 ******************************************************************************/
 /*!
 *  @brief          Callback function to store service reference of particular
 *                  service handle.
 *
 *
 *  @param[in]      pArg - parameter passed to the callback at the onset of
 *                         execution of the SQL statement.
 *  @param[in]      argc - is the number of columns retrieved per record.
 *  @param[in]      str_val - an array of character pointers to string values
 *                            retrieved from the record.
 *  @param[in]      str_len - an array of integer pointers to lengths of the
 *                            string values in str_val.
 *  @param[in]      int_val - an array of integer pointers to integral values
 *                            retrieved from the record.
 *  @param[out]     results - a count of the number of records retrieved.
 *
 *
 *  @return             Returns status '0' as sought by SQLite.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_GetServRefCallback(
                                        void* pArg,
                                        int32_t argc,
                                        const char** str_val,
                                        const int32_t* str_len,
                                        const int32_t* int_val,
                                        void* result)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_API_SERVICE_REF* serv_ref;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetServRefCallback");
    MHSI_QC_LOG_PARAMS(("Entry."));

    str_val = str_val;
    str_len = str_len;
    argc    = argc;
    result = result;

    serv_ref = (MHSI_API_SERVICE_REF*)pArg;

    serv_ref->service_id = (uint16_t)int_val[MHSI_QC_RESULT_ELEMENT_0];

    serv_ref->network_id = (uint16_t)int_val[MHSI_QC_RESULT_ELEMENT_1];

    serv_ref->ts_id = (uint16_t)int_val[MHSI_QC_RESULT_ELEMENT_2];

    MHSI_QC_LOG_INFO3(("s_id: %d | n_id: %d | ts_id: %d",
                            int_val[MHSI_QC_RESULT_ELEMENT_0],
                            int_val[MHSI_QC_RESULT_ELEMENT_1],
                            int_val[MHSI_QC_RESULT_ELEMENT_2]));

    MHSI_QC_LOG_RETURN(("Exit"));
    return status;

}

/*********************************************************************************
 *  Function Name : MHSI_QC_MapSvcFlagsSchemaToAPI
 *********************************************************************************/
 /*!
 *  @brief          Function to merge binxml_flags and cache_flags using mask.
 *
 *  @param[in]      binxml_flags - flags retrieved from binXML.
 *
 *  @param[in]      new_cache_flags - flags set by client.
 *
 *  @param[in]      old_cache_flags - flags set previously.
 *
 *  @param[in]      mask - mask set by client to specify bits to be considered.
 *
 *  @return         Returns the flag after merging binXML and cache flags.
 *
 ***********************************************************************************/
uint32_t MHSI_QC_MapSvcFlagsSchemaToAPI(uint32_t binxml_flags,
                                        uint32_t new_cache_flags,
                                        uint32_t old_cache_flags,
                                        uint32_t mask)
/***********************************************************************************/
{
    uint32_t flags = 0U;

    /* Map binXML flags present */
    if(binxml_flags & (uint32_t)MHSI_QC_SCHEMA_SERVICE_FLAGS_HAS_STORE)
    {
        flags |= MHSI_API_SERVICE_FLAGS_HAS_STORE;
    }

    if(binxml_flags & (uint32_t)MHSI_QC_SCHEMA_SERVICE_FLAGS_HAS_RELATED)
    {
        flags |= MHSI_API_SERVICE_FLAGS_HAS_RELATED;
    }

    if(binxml_flags & (uint32_t)MHSI_QC_SCHEMA_SERVICE_FLAGS_HAS_CATCHUP)
    {
        flags |= MHSI_API_SERVICE_FLAGS_HAS_CATCHUP;
    }

    if(binxml_flags & (uint32_t)MHSI_QC_SCHEMA_SERVICE_FLAGS_CLICK_THROUGH_AVAILABLE)
    {
        flags |= MHSI_API_SERVICE_FLAGS_CLICK_THROUGH_AVAILABLE;
    }

    if(binxml_flags & (uint32_t)MHSI_QC_SCHEMA_SERVICE_FLAGS_RESTART_AVAILABLE)
    {
        flags |= MHSI_API_SERVICE_FLAGS_RESTART_AVAILABLE;
    }

    if(binxml_flags & (uint32_t)MHSI_QC_SCHEMA_SERVICE_FLAGS_CDVR_RECORDABLE)
    {
        flags |= MHSI_API_SERVICE_FLAGS_CDVR_RECORDABLE;
    }

    if(binxml_flags & (uint32_t)MHSI_QC_SCHEMA_SERVICE_FLAGS_OPPV)
    {
        flags |= MHSI_API_SERVICE_FLAGS_OPPV;
    }

    /* Get valid flag bits from cache using mask */
    new_cache_flags &= mask;

    old_cache_flags &= ~(mask);
    flags &= ~(mask);

    /* Merge binXML and cache flags */
    flags |= new_cache_flags;
    flags |= old_cache_flags;

    return flags;
}


/*******************************************************************************
 *  Function Name : MHSI_QC_PopulateServiceCache
 ******************************************************************************/
 /*!
 *  @brief          Function to populate/retreive all the service triplets into
 *                  global service cache.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_PopulateServiceCache(void)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    bool seg_state_set = false;
    bool flag = false;
    bool mutex_locked = false;
    MHSI_QC_DB_SLOT* db_slot = NULL;
    MHSI_QC_SLOT_CRITERION slot_crit;
    MHSI_CFG_ALL_INFO* information;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_PopulateServiceCache");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_CFG_RetrieveAllInfo(&information);

    MHSI_QC_LOG_INFO2(("Updating service cache, current service line up size %u",
                       g_mhsi_svcfilter_prop.svcfilter_last_valid_index));
    do
    {
        f_mhsi_qc_slt_db.segment_state = MHSI_QC_SEG_STATE_IDLE;

        status = MHSI_QC_ChangeSegState(
                                    &(f_mhsi_qc_slt_db.segment_state),
                                    MHSI_QC_SEG_STATE_EXEC,
                                    &(f_mhsi_qc_slt_db.user_count),
                                    &(f_mhsi_qc_slt_db.awaiting_release));

        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ChangeSegState failed."));
            break;
        }
        seg_state_set = true;


        if((MHSI_QC_GET_DB_ELEMENT_STATE(
                        f_mhsi_qc_slt_db.db_state,
                        MHSI_QC_SLT_DB_OPEN)) != MHSI_QC_SLT_DB_OPEN)
        {
            slot_crit.scour_crit = MHSI_QC_SCOUR_CRITERION_INDEX;
            slot_crit.db_crit.file_index = 1U;

            if(MHSI_INT_STATUS_OK != (status = MHSI_QC_FetchDB(MHSI_INT_FILE_TYPE_SERVICE,
                                     &db_slot,
                                     &slot_crit,
                                     (MHSI_CC_FILE_INFO*)NULL)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_FetchDB failed."
                                   "index: %u",
                                   slot_crit.db_crit.file_index));
                status = MHSI_INT_STATUS_INFO_NOT_FOUND;
                break;
            }
            /* Lock the database */
            if(MHSI_INT_STATUS_OK != MHSI_QC_LockDBMutex(&(db_slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_LockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
            else
            {
                mutex_locked = true;
            }

            /*
             * Intermediate service database is required only if Relative Search is
             * enabled. Please refer config file to configure appropriately.
             */
            if (true == MHSI_CFG_RetrieveIntermediateServDBInfo())
            {
                /* create the intermediate service database that will be used for
                   search based filtering & sorting, i.e., sort based on lcn,
                   exclude/include certain services like HD, HIDDEN, ADULT, etc */
                (void)MHSI_QC_SVCFLTR_ServiceDBCreate();
            }

            /* Prepare statement to Populate intermediate service cache */
            f_mhsi_qc_slt_db.dbHandle = (db_slot)->db_handle;
            f_mhsi_qc_slt_db.awaiting_release = db_slot->awaiting_release;
            f_mhsi_qc_slt_db.user_count = db_slot->user_count;
            f_mhsi_qc_slt_db.segment_state = db_slot->segment_state;
            strcpy(f_mhsi_qc_slt_db.file_name, db_slot->db_mgmt.file_name);

            MHSI_QC_SET_DB_ELEMENT_STATE(f_mhsi_qc_slt_db.db_state,
                                                   MHSI_QC_SLT_DB_OPEN);

        }
        else
        {
            MHSI_QC_LOG_INFO1(("service.db already opened. No need to open"));
        }

        MHSI_QC_BuildAndExecDynamicSvcQuery(f_mhsi_qc_slt_db.dbHandle,
                                            NULL,
                                            MHSI_API_SERVICE_REQUEST_FIELDS_SERVICE_FLAGS,
                                            MHSI_QC_GetAllServiceDbInfoCallback);

        if (MHSI_INT_STATUS_OK != MHSI_QC_LockChkVarMutex())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_LockChkVarMutex failed."));
            break;
        }

        g_mhsi_qc_service_cache_populated = (bool)true;
        g_mhsi_svcfilter_prop.svcfilter_trans_complete = true; /* Transaction completed */
        MHSI_QC_LOG_INFO1(("Updated services"));

        if(MHSI_INT_STATUS_OK != MHSI_QC_UnlockChkVarMutex())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockChkVarMutex failed."));
            break;
        }
    }while(flag);

    if (seg_state_set)
    {
        status = MHSI_QC_ChangeSegState(
                                    &(f_mhsi_qc_slt_db.segment_state),
                                    MHSI_QC_SEG_STATE_IDLE,
                                    &(f_mhsi_qc_slt_db.user_count),
                                    &(f_mhsi_qc_slt_db.awaiting_release));

        if (MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ChangeSegState failed."));
        }
        else
        {
            if (MHSI_QC_SEG_STATE_RELEASE == f_mhsi_qc_slt_db.segment_state)
            {
                (void)MHSI_QC_Finalise_SLT();
            }
        }
    }

    if (db_slot != NULL)
    {
        if (mutex_locked)
        {
            if (MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(&(db_slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }
        if (MHSI_INT_STATUS_OK !=
                    MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_SERVICE, db_slot))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_GetServiceHdlBySvcRef
 ******************************************************************************/
 /*!
 *  @brief          Function to retrieve service handle of the given service
 *                  reference.
 *
 *  @param[in]      p_svc_ref - The service triplet consisting of service id,
 *                              original network id and transport stream id.
 *  @param[out]     p_svc_hdl - The service hdl index retrieved from Service
 *                              Lookup Table or the SLT cache.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK                    - Successful.
 *                  MHSI_INT_STATUS_NOT_OK                - Error occurred.
 *                  MHSI_INT_STATUS_FEATURE_NOT_SUPPORTED - Wrong service ref used.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_GetServiceHdlBySvcRef(
                                 const MHSI_API_SERVICE_REF *p_svc_ref,
                                 uint32_t                   *p_svc_hdl)
{
    MHSI_INT_STATUS              status = MHSI_INT_STATUS_INFO_NOT_FOUND;
    uint32_t                     svc_index;
    MHSI_INT_SERVICE_PROPERTIES *p_svc_props;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetServiceHdlBySvcRef");
    MHSI_QC_LOG_FN_ENTRY();

    if (true == MHSI_CFG_UsingServiceKeyReference())
    {
        MHSI_QC_LOG_ERROR(("Attempting to retrieve service handle by service ref when MHSI_USE_SERVICE_KEY_AS_REF configured true."));
        status = MHSI_INT_STATUS_FEATURE_NOT_SUPPORTED;
    }
    else if (!(p_svc_ref) || !(p_svc_hdl))
    {
        MHSI_QC_LOG_ERROR(("p_svc_ref and/or p_svc_hdl are/is Null."));
    }
    else if(MHSI_INT_STATUS_OK != MHSI_QC_LockChkVarMutex())
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_LockChkVarMutex failed."));
        status = MHSI_INT_STATUS_NOT_OK;
    }
    else
    {
        MHSI_QC_LOG_INFO2(("service ref: svc %u ts: %u nw: %u, cache size %u",
                           p_svc_ref->service_id,
                           p_svc_ref->ts_id,
                           p_svc_ref->network_id,
                           g_mhsi_svcfilter_prop.svcfilter_last_valid_index));

        if (g_mhsi_qc_service_cache_populated)
        {
            for (svc_index = 0u; svc_index <= g_mhsi_svcfilter_prop.svcfilter_last_valid_index; svc_index++)
            {
                p_svc_props = &(g_mhsi_qc_slt_cache[svc_index].service_prop);
                if ((p_svc_props->service_reference.service_id == p_svc_ref->service_id) &&
                    (p_svc_props->service_reference.network_id == p_svc_ref->network_id) &&
                    (p_svc_props->service_reference.ts_id      == p_svc_ref->ts_id) &&
                    (g_mhsi_qc_slt_cache[svc_index].is_valid == true))
                {
                    *p_svc_hdl = g_mhsi_qc_slt_cache[svc_index].s_handle;
                    status = MHSI_INT_STATUS_OK;
                    MHSI_QC_LOG_INFO2(("service handle: %u", *p_svc_hdl));
                    break;
                }
            }
        }

        if (MHSI_INT_STATUS_OK != MHSI_QC_UnlockChkVarMutex())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockChkVarMutex failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_GetServiceHdlBySvcKey
 ******************************************************************************/
 /*!
 *  @brief          Function to retrieve service handle of the given service
 *                  reference.
 *
 *  @param[in]      svc_ref   - The service key.
 *  @param[out]     p_svc_hdl - The service hdl index retrieved from Service
 *                              Lookup Table or the SLT cache.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK                    - Successful.
 *                  MHSI_INT_STATUS_NOT_OK                - Error occurred.
 *                  MHSI_INT_STATUS_FEATURE_NOT_SUPPORTED - Wrong service ref used.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_GetServiceHdlBySvcKey(uint32_t  svc_key,
                                              uint32_t *p_svc_hdl)
{
    MHSI_INT_STATUS              status = MHSI_INT_STATUS_INFO_NOT_FOUND;
    MHSI_INT_SERVICE_PROPERTIES *p_svc_props;
    uint32_t                     svc_index;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetServiceHdlBySvcKey");
    MHSI_QC_LOG_FN_ENTRY();

    if (false == MHSI_CFG_UsingServiceKeyReference())
    {
        MHSI_QC_LOG_ERROR(("Attempting to retrieve service handle by service key when MHSI_USE_SERVICE_KEY_AS_REF configured false."));
        status = MHSI_INT_STATUS_FEATURE_NOT_SUPPORTED;
    }
    else if (NULL == p_svc_hdl)
    {
        MHSI_QC_LOG_ERROR(("p_svc_hdl is Null."));
    }
    else if(MHSI_INT_STATUS_OK != MHSI_QC_LockChkVarMutex())
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_LockChkVarMutex failed."));
        status = MHSI_INT_STATUS_NOT_OK;
    }
    else
    {
        MHSI_QC_LOG_INFO2(("service key : %u, cache size %u",
                           svc_key,
                           g_mhsi_svcfilter_prop.svcfilter_last_valid_index));

        if (g_mhsi_qc_service_cache_populated)
        {
            for (svc_index = 0u; svc_index <= g_mhsi_svcfilter_prop.svcfilter_last_valid_index; svc_index++)
            {
                p_svc_props = &(g_mhsi_qc_slt_cache[svc_index].service_prop);
                if ((p_svc_props->service_key == svc_key) &&
                    (g_mhsi_qc_slt_cache[svc_index].is_valid == true))
                {
                    *p_svc_hdl = g_mhsi_qc_slt_cache[svc_index].s_handle;
                    status = MHSI_INT_STATUS_OK;
                    MHSI_QC_LOG_INFO2(("service handle: %u", *p_svc_hdl));
                    break;
                }
            }
        }

        if (MHSI_INT_STATUS_OK != MHSI_QC_UnlockChkVarMutex())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockChkVarMutex failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/*******************************************************************************
 *  Function Name : MHSI_QC_GetServiceRefByHdl
 ******************************************************************************/
 /*!
 *  @brief          Function to extract service reference for the given service
 *                  handle.
 *
 *  @param[in]      svc_hdl   - The service hdl index to lookup on.
 *  @param[out]     p_svc_ref - The service triplet to retrieve consisting of
 *                              service id, network id and transport stream id.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK                    - Successful.
 *                  MHSI_INT_STATUS_NOT_OK                - Error occurred.
 *                  MHSI_INT_STATUS_FEATURE_NOT_SUPPORTED - Wrong service ref used.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_GetServiceRefByHdl(
                                 uint32_t              svc_hdl,
                                 MHSI_API_SERVICE_REF *p_svc_ref)
/******************************************************************************/
{

    MHSI_INT_STATUS status = MHSI_INT_STATUS_INFO_NOT_FOUND;
    uint32_t        svc_index = 0;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetServiceRefByHdl");
    MHSI_QC_LOG_FN_ENTRY();

    if (true == MHSI_CFG_UsingServiceKeyReference())
    {
        MHSI_QC_LOG_ERROR(("Attempting to retrieve service ref when MHSI_USE_SERVICE_KEY_AS_REF configured true."));
        status = MHSI_INT_STATUS_FEATURE_NOT_SUPPORTED;
    }
    else if (NULL == p_svc_ref)
    {
        MHSI_QC_LOG_ERROR(("p_svc_ref is Null."));
    }
    else if (MHSI_INT_STATUS_OK != MHSI_QC_LockChkVarMutex())
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_LockChkVarMutex failed."));
        status = MHSI_INT_STATUS_NOT_OK;
    }
    else
    {
        MHSI_QC_LOG_INFO2(("service handle : %u, cache size %u",
                           svc_hdl,
                           g_mhsi_svcfilter_prop.svcfilter_last_valid_index));

        if (g_mhsi_qc_service_cache_populated)
        {
            for (svc_index = 0u; svc_index <= g_mhsi_svcfilter_prop.svcfilter_last_valid_index; svc_index++)
            {
                if ((g_mhsi_qc_slt_cache[svc_index].s_handle == svc_hdl) &&
                    (g_mhsi_qc_slt_cache[svc_index].is_valid == true))
                {
                    *p_svc_ref = g_mhsi_qc_slt_cache[svc_index].service_prop.service_reference;
                    status = MHSI_INT_STATUS_OK;
                    MHSI_QC_LOG_INFO2(("service ref: svc %u ts: %u nw: %u",
                                        p_svc_ref->service_id,
                                        p_svc_ref->ts_id,
                                        p_svc_ref->network_id));
                    break;
                }
            }
        }

        if (MHSI_INT_STATUS_OK != MHSI_QC_UnlockChkVarMutex())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockChkVarMutex failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_GetLcnByHdl
 ******************************************************************************/
 /*!
 *  @brief          Function to extract lcn for the given service handle.
 *
 *  @param[in]      svc_hdl   - The service hdl index to lookup on.
 *  @param[out]     lcn - The lcn value of the service.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK                    - Successful.
 *                  MHSI_INT_STATUS_NOT_OK                - Error occurred.
 *                  MHSI_INT_STATUS_FEATURE_NOT_SUPPORTED - Wrong service ref used.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_GetLcnByHdl(
                                 uint32_t              svc_hdl,
                                 uint16_t *lcn)
/******************************************************************************/
{

    MHSI_INT_STATUS status = MHSI_INT_STATUS_INFO_NOT_FOUND;
    uint32_t        svc_index = 0;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetLcnByHdl");
    MHSI_QC_LOG_FN_ENTRY();

    if (true == MHSI_CFG_UsingServiceKeyReference())
    {
        MHSI_QC_LOG_ERROR(("Attempting to retrieve lcn when MHSI_USE_SERVICE_KEY_AS_REF configured true."));
        status = MHSI_INT_STATUS_FEATURE_NOT_SUPPORTED;
    }
    else if (NULL == lcn)
    {
        MHSI_QC_LOG_ERROR(("lcn is Null."));
    }
    else if (MHSI_INT_STATUS_OK != MHSI_QC_LockChkVarMutex())
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_LockChkVarMutex failed."));
        status = MHSI_INT_STATUS_NOT_OK;
    }
    else
    {
        MHSI_QC_LOG_INFO2(("service handle : %u, cache size %u",
                           svc_hdl,
                           g_mhsi_svcfilter_prop.svcfilter_last_valid_index));

        if (g_mhsi_qc_service_cache_populated)
        {
            for (svc_index = 0u; svc_index <= g_mhsi_svcfilter_prop.svcfilter_last_valid_index; svc_index++)
            {
                if ((g_mhsi_qc_slt_cache[svc_index].s_handle == svc_hdl) &&
                    (g_mhsi_qc_slt_cache[svc_index].is_valid == true))
                {
                    *lcn = g_mhsi_qc_slt_cache[svc_index].service_prop.lcn;
                    status = MHSI_INT_STATUS_OK;
                    MHSI_QC_LOG_INFO2(("lcn %u",*lcn));
                    break;
                }
            }
        }

        if (MHSI_INT_STATUS_OK != MHSI_QC_UnlockChkVarMutex())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockChkVarMutex failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_GetServiceKeyByHdl
 ******************************************************************************/
 /*!
 *  @brief          Function to extract service reference for the given service
 *                  handle.
 *
 *  @param[in]      svc_hdl   - The service hdl index to lookup on.
 *  @param[out]     p_svc_key - The service key to retrieve.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK                    - Successful.
 *                  MHSI_INT_STATUS_NOT_OK                - Error occurred.
 *                  MHSI_INT_STATUS_FEATURE_NOT_SUPPORTED - Wrong service ref used.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_GetServiceKeyByHdl(uint32_t  svc_hdl,
                                           uint16_t *p_svc_key)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_INFO_NOT_FOUND;
    uint32_t        svc_index = 0;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetServiceKeyByHdl");
    MHSI_QC_LOG_FN_ENTRY();

    if (false == MHSI_CFG_UsingServiceKeyReference())
    {
        MHSI_QC_LOG_ERROR(("Attempting to retrieve service key when MHSI_USE_SERVICE_KEY_AS_REF configured false."));
        status = MHSI_INT_STATUS_FEATURE_NOT_SUPPORTED;
    }
    else if (NULL == p_svc_key)
    {
        MHSI_QC_LOG_ERROR(("p_svc_ref is Null."));
    }
    else if (MHSI_INT_STATUS_OK != MHSI_QC_LockChkVarMutex())
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_LockChkVarMutex failed."));
        status = MHSI_INT_STATUS_NOT_OK;
    }
    else
    {
        MHSI_QC_LOG_INFO2(("service handle : %u, cache size %u",
                           svc_hdl,
                           g_mhsi_svcfilter_prop.svcfilter_last_valid_index));

        if (g_mhsi_qc_service_cache_populated)
        {
            for (svc_index = 0u; svc_index <= g_mhsi_svcfilter_prop.svcfilter_last_valid_index; svc_index++)
            {
                if ((g_mhsi_qc_slt_cache[svc_index].s_handle == svc_hdl) &&
                    (g_mhsi_qc_slt_cache[svc_index].is_valid == true))
                {
                    *p_svc_key = g_mhsi_qc_slt_cache[svc_index].service_prop.service_key;
                    status = MHSI_INT_STATUS_OK;
                    MHSI_QC_LOG_INFO2(("service key : %u", *p_svc_key));
                    break;
                }
            }
        }

        if (MHSI_INT_STATUS_OK != MHSI_QC_UnlockChkVarMutex())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockChkVarMutex failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_UpdateServiceFlagsFromCacheByRef
 ******************************************************************************/
 /*!
 *  @brief          Function to update service cache flags by service reference.
 *
 *  @param[in]      p_svc_ref   - The service reference to use.
 *  @param[in/out]  p_svc_flags - The service flags to update.
 *
 ******************************************************************************/
void MHSI_QC_UpdateServiceFlagsFromCacheByRef(const MHSI_API_SERVICE_REF *p_svc_ref,
                                              MHSI_API_SERVICE_FLAGS     *p_svc_flags)
/*******************************************************************************/
{
    MHSI_API_SERVICE_REF   *p_cache_svc_ref;
    uint32_t                svc_index   = 0u;
    MHSI_API_SERVICE_FLAGS  cache_flags = 0u;
    uint32_t                flags_mask  = 0x0F;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_UpdateServiceFlagsFromCacheByRef");

    if (true == MHSI_CFG_UsingServiceKeyReference())
    {
        MHSI_QC_LOG_ERROR(("Attempting to update service flags by service ref when MHSI_USE_SERVICE_KEY_AS_REF configured true."));
    }
    else
    {
        for (svc_index = 0u; svc_index <= g_mhsi_svcfilter_prop.svcfilter_last_valid_index; svc_index++)
        {
            p_cache_svc_ref = &(g_mhsi_qc_slt_cache[svc_index].service_prop.service_reference);

            if ((MHSI_QC_SVC_SLOT_IN_USE == g_mhsi_qc_slt_cache[svc_index].slot) &&
                (p_cache_svc_ref->service_id == p_svc_ref->service_id) &&
                (p_cache_svc_ref->network_id == p_svc_ref->network_id) &&
                (p_cache_svc_ref->ts_id      == p_svc_ref->ts_id  ))
            {
                MHSI_QC_LOG_INFO1(("Service handle %u is in temporary cache. Mapping service flags",
                                   g_mhsi_qc_slt_cache[svc_index].s_handle));

                cache_flags = g_mhsi_qc_slt_cache[svc_index].service_prop.service_flag;
            }
        }

        *p_svc_flags = MHSI_QC_MapSvcFlagsSchemaToAPI((uint32_t)*p_svc_flags,
                                                      cache_flags,
                                                      0u,
                                                      flags_mask);
    }
}

/*******************************************************************************
 *  Function Name : MHSI_QC_UpdateServiceFlagsFromCacheByKey
 ******************************************************************************/
 /*!
 *  @brief          Function to update service cache flags by service key.
 *
 *  @param[in]      svc_key     - The service key to use.
 *  @param[in/out]  p_svc_flags - The service flags to update.
 *
 ******************************************************************************/
void MHSI_QC_UpdateServiceFlagsFromCacheByKey(uint32_t                svc_key,
                                              MHSI_API_SERVICE_FLAGS *p_svc_flags)
/*******************************************************************************/
{
    uint32_t                svc_index   = 0u;
    MHSI_API_SERVICE_FLAGS  cache_flags = 0u;
    uint32_t                flags_mask  = 0x0F;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_UpdateServiceFlagsFromCacheByKey");

    if (false == MHSI_CFG_UsingServiceKeyReference())
    {
        MHSI_QC_LOG_ERROR(("Attempting to update service flags by service key when MHSI_USE_SERVICE_KEY_AS_REF configured false."));
    }
    else
    {
        for (svc_index = 0u; svc_index <= g_mhsi_svcfilter_prop.svcfilter_last_valid_index; svc_index++)
        {
            if ((MHSI_QC_SVC_SLOT_IN_USE == g_mhsi_qc_slt_cache[svc_index].slot) &&
                (g_mhsi_qc_slt_cache[svc_index].service_prop.service_key == svc_key))
            {
                MHSI_QC_LOG_INFO1(("Service handle %u is in temporary cache. Mapping service flags",
                                   g_mhsi_qc_slt_cache[svc_index].s_handle));

                cache_flags = g_mhsi_qc_slt_cache[svc_index].service_prop.service_flag;
            }
        }

        *p_svc_flags = MHSI_QC_MapSvcFlagsSchemaToAPI((uint32_t)*p_svc_flags,
                                                      cache_flags,
                                                      0u,
                                                      flags_mask);
    }
}


/*******************************************************************************
 *  Function Name : MHSI_QC_Finalise_SLT
 ******************************************************************************/
 /*!
 *  @brief          Function to do cleanup operation on Service DB.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_Finalise_SLT(void)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_Finalise_SLT");
    MHSI_QC_LOG_FN_ENTRY();

    if(NULL == f_mhsi_qc_slt_db.dbHandle)
    {
        status = MHSI_INT_STATUS_OK;
    }

    else
    {
        do
        {
            status = MHSI_QC_ChangeSegState(
                        &(f_mhsi_qc_slt_db.segment_state),
                        MHSI_QC_SEG_STATE_RELEASE,
                        &(f_mhsi_qc_slt_db.user_count),
                        &(f_mhsi_qc_slt_db.awaiting_release));

            if(MHSI_INT_STATUS_OK == status)
            {
                if((MHSI_QC_GET_DB_ELEMENT_STATE(
                                f_mhsi_qc_slt_db.db_state,
                                MHSI_QC_SLT_DB_ALL_SERV_KEYS)) == MHSI_QC_SLT_DB_ALL_SERV_KEYS)
                {
                    db_status = DBENGINE_API_Finalize(
                                            f_mhsi_qc_slt_db.stmt_all_serv_hdls);

                    if (DBENGINE_API_STATUS_OK != db_status)
                    {
                        MHSI_QC_LOG_ERROR(("DBENGINE_API_Finalize:"
                                         "f_mhsi_qc_slt_db.stmt_all_serv_hdls:"
                                         "status:%d error:%s\n",status,
                                         MHSI_QC_DBErrorMsg(f_mhsi_qc_slt_db.dbHandle)));
                        status = MHSI_INT_STATUS_NOT_OK;
                        break;
                    }

                    MHSI_QC_RESET_DB_ELEMENT_STATE(f_mhsi_qc_slt_db.db_state,
                                                   MHSI_QC_SLT_DB_ALL_SERV_KEYS);
                }

                if((MHSI_QC_GET_DB_ELEMENT_STATE(
                                f_mhsi_qc_slt_db.db_state,
                                MHSI_QC_SLT_DB_OPEN)) == MHSI_QC_SLT_DB_OPEN)
                {
                    db_status = DBENGINE_API_Close(f_mhsi_qc_slt_db.dbHandle);

                    if (DBENGINE_API_STATUS_OK != db_status)
                    {
                        MHSI_QC_LOG_ERROR(("DBENGINE_API_Close:"
                                         "f_mhsi_qc_slt_db.stmt_all_serv_hdls:"
                                         "status:%d error:%s\n",status,
                                         MHSI_QC_DBErrorMsg(f_mhsi_qc_slt_db.dbHandle)));
                        status = MHSI_INT_STATUS_NOT_OK;
                        break;
                    }

                    MHSI_QC_RESET_DB_ELEMENT_STATE(f_mhsi_qc_slt_db.db_state,
                                                   MHSI_QC_SLT_DB_OPEN);
                }
            }

            else
            if(MHSI_INT_STATUS_ASYNC == status)
            {
                MHSI_QC_LOG_WARN(("%s shall be released asynchronously.",
                                f_mhsi_qc_slt_db.file_name));
            }

            else
            {
                MHSI_QC_LOG_ERROR(("Misdemeanour"));
            }
        }while(flag);

        if(MHSI_INT_STATUS_OK == status)
        {
            /*
             * Intermediate service database is required only if Relative Search is
             * enabled. Please refer config file to configure appropriately.
             */
            if (true == MHSI_CFG_RetrieveIntermediateServDBInfo())
            {
                /* destroy the intermediate service database. */
                (void)MHSI_QC_SVCFLTR_ServiceDBDestroy();
            }

            (void)MHSI_CC_IFToQC_ReleaseFile(f_mhsi_qc_slt_db.file_name);

            MHSI_QC_LOG_INFO1(("%s released.", f_mhsi_qc_slt_db.file_name));

            memset(
                &f_mhsi_qc_slt_db,
                0,
                sizeof(f_mhsi_qc_slt_db));

            if(MHSI_INT_STATUS_OK == MHSI_QC_LockChkVarMutex())
            {
                g_mhsi_qc_service_cache_populated = false;
				g_mhsi_svcfilter_prop.svcfilter_trans_complete = false;

                if(MHSI_INT_STATUS_OK != MHSI_QC_UnlockChkVarMutex())
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockChkVarMutex failed."));
                    status = MHSI_INT_STATUS_NOT_OK;
                }
            }

            else
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_LockChkVarMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }

    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_LockServiceDB
 ******************************************************************************/
 /*!
 *  @brief          Function to lock the intermediate service database so that
 *                  updation to service database is avoided until if any query
 *                  operations are undergoing.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Service found in the SLT .
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_LockServiceDB(void)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_LockServiceDB");
    MHSI_QC_LOG_FN_ENTRY();

    status = MHSI_QC_ChangeSegState(
                        &(f_mhsi_qc_slt_db.segment_state),
                        MHSI_QC_SEG_STATE_EXEC,
                        &(f_mhsi_qc_slt_db.user_count),
                        &(f_mhsi_qc_slt_db.awaiting_release));
    if (MHSI_INT_STATUS_OK != status)
    {
        MHSI_QC_LOG_ERROR(("Change State Failed on ServiceDB status: %d",
                            status));
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_UnlockServiceDB
 ******************************************************************************/
 /*!
 *  @brief          Function to unlock the intermediate service database so that
 *                  pending updation to service database is allowed.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Service found in the SLT .
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_UnlockServiceDB(void)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_UnlockServiceDB");
    MHSI_QC_LOG_FN_ENTRY();

    status = MHSI_QC_ChangeSegState(
                        &(f_mhsi_qc_slt_db.segment_state),
                        MHSI_QC_SEG_STATE_IDLE,
                        &(f_mhsi_qc_slt_db.user_count),
                        &(f_mhsi_qc_slt_db.awaiting_release));

    if (MHSI_INT_STATUS_OK == status)
    {
        if (f_mhsi_qc_slt_db.segment_state == MHSI_QC_SEG_STATE_RELEASE)
        {
            status = MHSI_QC_Finalise_SLT();
            MHSI_QC_LOG_ERROR(("Finalise Failed on ServiceDB status: %d",
                                status));
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

