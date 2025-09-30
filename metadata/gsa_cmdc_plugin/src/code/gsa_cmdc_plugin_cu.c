/*****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : GSA CMDC Plugin
*  Task/Module Name    : Content Utility related Interfaces implementation
*  File Name           : gsa_cmdc_plugin_cu.c
*  Author              : Dilip Kumar
*  Originated          : 22/08/2012
*
*  Description         : Implementation of Content Utility related Interfaces.
*
******************************************************************************/
#ifdef EVOLUTION_GSA_CMDC_PLUGIN_CONFIG
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

/* ANSI includes */
#include <stdlib.h>
#include <string.h>
#include "time.h"
#include "unistd.h"

/* General includes */
#include "systemstring.h"
#include "systemutil_dlist.h"
#include "system_common.h"
#include "systemutil_thread.h"
#include "systemitc_common.h"
#include "systemitc_api.h"
#include "systemutil_common.h"
#include "systemconfig.h"
#include "diag_log.h"
#include "system_common.h"
#include "systemstring.h"
#include "type.h"

/* API includes */
#include "cmdc_api_pb.h"
#include "gsa.h"
#include "gsa_plugin.h"
#include "apitype.h"
#include "content_util.h"

/* Internal Includes */
#include "gsa_cmdc_plugin.h"
#include "gsa_cmdc_plugin_int.h"
#include "gsa_cmdc_plugin_mem.h"
#include "gsa_cmdc_plugin_cu.h"
#include "gsa_cmdc_plugin_cfg.h"


/* Extern Declarations */
extern DIAG_LOG_uiSegmentId_t g_gsa_cmdc_plugin_diagsegId;


/* Static Declarations */
static void GSA_CMDC_Plugin_CreateSIContentIdentifier(CMDC_API_Object_Handle content_handle,
                                                      GSA_RESULT_ELEM *search_elem);

static void GSA_CMDC_Plugin_CreateVODGroupContentIdentifier(CMDC_API_Object_Handle content_handle,
                                                            GSA_RESULT_ELEM *search_elem,
                                                            CU_CONTENT_TYPE content_type);

static uint8_t *GSA_CMDC_Plugin_GetCUContentIdStr(uint8_t *content_identifier);

static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_GetCMDCDVBEventRef(CMDC_API_Object_Handle content_handle,
                                                                     DVB_EVENT_REF *p_event_ref);

static GSA_SEARCH_SOURCE_MASK GSA_CMDC_Plugin_MapCUContentTypeToGSASource(CU_CONTENT_TYPE type);

static uint8_t *GSA_CMDC_Plugin_GetParentGroupIdStr(CMDC_API_Object_Handle content_handle);


/* Function Definitions */
/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetCUContentGroupIDFilter
*
******************************************************************************/
/*!
*  \brief           This function will set content group id filter to CMDC after
*                   extracting content id from content identifier.
*
*  \param[in]       bag_str_param - Reference to GSA parambag parameter.
*  \param[in/out]   operation_criteria - Reference to operation criteria.
*
*  \return          GSA_CMDC_PLUGIN_STATUS_OK - if success
*                   GSA_CMDC_PLUGIN_STATUS_NOT_OK - if failure.
*                   GSA_CMDC_PLUGIN_STATUS_INVALID_PARAM - if invalid params are
*                                                          provided
******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_SetCUContentGroupIDFilter(GSA_PARAMETER_BAG_PARAMETER *bag_str_param,
                                                                     GSA_CMDC_PLUGIN_OPERATION_CRITERIA *operation_criteria)
{
    GSA_CMDC_PLUGIN_INT_STATUS  int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    SYSTEMLOCATOR_Handle group_content_id_hdl = SYSTEMLOCATOR_NULL_HANDLE;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Filter_Info_t   filter_params;
    uint8_t *content_id_str = NULL;
    GSA_CMDC_PLUGIN_CFG_INFO cfg_info;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetCUContentGroupIDFilter");

    /* Content id string extracted from content identifier plain string. */

    if((NULL == bag_str_param) ||
       (NULL == operation_criteria) ||
       (GSA_STRING_TYPE_PLAIN_STRING != bag_str_param->data.string_data.string_type) ||
       (0U == bag_str_param->data.string_data.string.plain_string.string_len) ||
       (NULL == bag_str_param->data.string_data.string.plain_string.pString))
    {
        int_status = GSA_CMDC_PLUGIN_STATUS_INVALID_PARAM;
        GCPL_DBG_ERROR(("Invalid params"));
    }
    else if(NULL == (content_id_str = GSA_CMDC_Plugin_GetCUContentIdStr(
                                        bag_str_param->data.string_data.string.plain_string.pString)))
    {
        GCPL_DBG_ERROR(("Failed to get content id string"));
    }
    else if(GSA_CMDC_PLUGIN_STATUS_OK != (int_status = GSA_CMDC_Plugin_CreateSysLocFromStr(SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                                                                  SYSTEMLOCATOR_TYPE_GENERIC_ID,
                                                                                  SYSTEMLOCATOR_PROTOCOL_GENERIC_ID,
                                                                                  content_id_str,
                                                                                  &group_content_id_hdl)))
    {
        GCPL_DBG_ERROR(("Failed to get content id string - status 0x%x", int_status));
    }
    else if((SYSTEMLOCATOR_ILLEGAL_HANDLE == group_content_id_hdl) ||
            (SYSTEMLOCATOR_NULL_HANDLE == group_content_id_hdl))
    {
        int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
        GCPL_DBG_ERROR(("Invalid sys loc handle 0x%x", group_content_id_hdl));
    }
    else
    {
        filter_params.filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_GROUP_ID;
        filter_params.num_of_values = 1U;
        filter_params.value.sysloc_handle = &group_content_id_hdl;

        cmdc_api_status = CMDC_API_Set_FilterParams(operation_criteria->request_handle, 1U, &filter_params);
        if(CMDC_API_STATUS_OK != cmdc_api_status)
        {
            int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
            GCPL_DBG_ERROR(("Failed to set content group id filter - status 0x%x", cmdc_api_status));
        }

        memset((void *)&cfg_info, 0x0, sizeof(GSA_CMDC_PLUGIN_CFG_INFO));
        (void)GSA_CMDC_Plugin_RetrieveCfgInfoByType(GSA_CMDC_PLUGIN_CONFIG_TYPE_GROUP_EXP_QUERY_TYPE,
                                                    &cfg_info);

        /**
         * Older CMDC HE implementations supports group expansion through CONTENT_GROUP_MEMBER query.
         * But newer CMDC HE deprecated CONTENT_GROUP_MEMBER query, and uses CONTENT_LIST query for
         * for group expansion. Projects which are on Old CMDC HE, should define this config value as
         * CONTENT_GROUP_MEMBER query, Projects moved to latest HE and/or requires new functionality
         * in group expansion (like different sort) should define this config value as CONTENT_LIST query.
         */
        if(GCPL_GROUP_EXP_TYPE_CONTENT_GROUP_MEMBER == cfg_info.group_exp_query_type)
        {
            *(operation_criteria->cmdc_retrv_type) = CMDC_API_RETRIEVAL_TYPE_CONTENT_GROUP_MEMBER;
        }

        (void)SYSTEMLOCATOR_Delete(group_content_id_hdl);
    }

    if(NULL != content_id_str)
    {
        GSA_CMDC_Plugin_Free(content_id_str);
    }

    GCPL_DBG_EXIT(int_status);
    return(int_status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_GetCMDCContentIdStr
*
******************************************************************************/
/*!
*  \brief           This function will get content id string from CMDC Content
*                   id sys locator.
*
*  \param[in]       content_handle - Handle of CMDC Content object.
*
*  \return          Valid string reference - if success
*                   NULL - if failure.
******************************************************************************/
uint8_t *GSA_CMDC_Plugin_GetCMDCContentIdStr(CMDC_API_Object_Handle content_handle)
{
    SYSTEMLOCATOR_Handle loc_prop_data = SYSTEMLOCATOR_NULL_HANDLE;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    uint8_t *content_id_str = NULL;
    uint32_t num_req_objects = 1U;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_GetCMDCContentIdStr");

    cmdc_api_status = CMDC_API_Create_PropertyLocator(content_handle,
                                                      CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER,
                                                      0U,
                                                      &num_req_objects,
                                                      &loc_prop_data);

    if(CMDC_API_STATUS_OK != cmdc_api_status)
    {

        GCPL_DBG_ERROR(("Failed to get content id locator - status 0x%x", cmdc_api_status));
    }
    else if((SYSTEMLOCATOR_NULL_HANDLE == loc_prop_data) ||
            (SYSTEMLOCATOR_ILLEGAL_HANDLE == loc_prop_data))
    {

        GCPL_DBG_ERROR(("Invalid Locator handle"));
    }
    else if(NULL == (content_id_str = GSA_CMDC_Plugin_Malloc(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)))
    {
        GCPL_DBG_ERROR(("Failed to allocate content id string memeory"));
    }
    else if(SYSTEMLOCATOR_STATUS_OK != (SYSTEMLOCATOR_GetStringProperty(loc_prop_data,
                                                                        SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                                                        MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
                                                                        content_id_str)))
    {
        GSA_CMDC_Plugin_Free(content_id_str);
        content_id_str = NULL;
        GCPL_DBG_ERROR(("Failed to get content id string"));
    }
    else
    {
        GCPL_DBG_INFO(("Able to get content id string"));
    }

    if((SYSTEMLOCATOR_NULL_HANDLE != loc_prop_data) &&
       (SYSTEMLOCATOR_ILLEGAL_HANDLE != loc_prop_data))
    {
        SYSTEMLOCATOR_Delete(loc_prop_data);
        loc_prop_data = SYSTEMLOCATOR_NULL_HANDLE;
    }

    GCPL_DBG_EXIT(0);
    return(content_id_str);
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_GetCMDCContentInstanceIdStr
*
******************************************************************************/
/*!
*  \brief           This function will get content instance id string from CMDC
*                   Content instance id sys locator.
*
*  \param[in]       content_handle - Handle of CMDC Content object.
*
*  \return          Valid string reference - if success
*                   NULL - if failure.
******************************************************************************/
uint8_t *GSA_CMDC_Plugin_GetCMDCContentInstanceIdStr(CMDC_API_Object_Handle content_handle)
{
    SYSTEMLOCATOR_Handle loc_prop_data = SYSTEMLOCATOR_NULL_HANDLE;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    uint8_t *content_inst_id_str = NULL;
    uint32_t num_req_objects = 1U;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_GetCMDCContentInstanceIdStr");

    cmdc_api_status = CMDC_API_Create_PropertyLocator(content_handle,
                                                  CMDC_API_PROPERTY_CONTENT_SYSLOC_INSTANCE_IDENTIFIER,
                                                  0U,
                                                  &num_req_objects,
                                                  &loc_prop_data);

    if(CMDC_API_STATUS_OK != cmdc_api_status)
    {
        GCPL_DBG_ERROR(("Failed to get content inst id locator - status 0x%x", cmdc_api_status));
    }
    else if((SYSTEMLOCATOR_NULL_HANDLE == loc_prop_data) ||
            (SYSTEMLOCATOR_ILLEGAL_HANDLE == loc_prop_data))
    {

        GCPL_DBG_ERROR(("Invalid Locator handle"));
    }
    else if(NULL == (content_inst_id_str = GSA_CMDC_Plugin_Malloc(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)))
    {
        GCPL_DBG_ERROR(("Failed to allocate content instance id string memeory"));
    }
    else if(SYSTEMLOCATOR_STATUS_OK != (SYSTEMLOCATOR_GetStringProperty(loc_prop_data,
                                                                        SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                                                        MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
                                                                        content_inst_id_str)))
    {
        GSA_CMDC_Plugin_Free(content_inst_id_str);
        content_inst_id_str = NULL;
        GCPL_DBG_ERROR(("Failed to get content instance id string"));
    }
    else
    {
        GCPL_DBG_INFO(("Able to get content instance id string"));
    }

    if((SYSTEMLOCATOR_NULL_HANDLE != loc_prop_data) &&
       (SYSTEMLOCATOR_ILLEGAL_HANDLE != loc_prop_data))
    {
        SYSTEMLOCATOR_Delete(loc_prop_data);
        loc_prop_data = SYSTEMLOCATOR_NULL_HANDLE;
    }

    GCPL_DBG_EXIT(0);
    return(content_inst_id_str);
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_CreateSIContentIdentifier
*
******************************************************************************/
/*!
*  \brief           This function will create Content identifier string for SI
*                   content using CMDC content id, content instance id and DVB
*                   event reference(Channel locator + DVB event id).
*
*  \param[in]       content_handle - Handle of CMDC Content object.
*  \param[out]      search_elem - Reference of search result element.
*
*  \return          None
******************************************************************************/
static void GSA_CMDC_Plugin_CreateSIContentIdentifier(CMDC_API_Object_Handle content_handle,
                                                      GSA_RESULT_ELEM *search_elem)
{
    STATUS content_util_status = NOT_OK;
    CU_CONTENT_REFERENCE content_ref;
    DVB_EVENT_REF event_ref;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_CreateSIContentIdentifier");

    content_util_status = content_util_status;

    memset(&content_ref, 0x0U, sizeof(CU_CONTENT_REFERENCE));

    memset(&event_ref, 0x0U, sizeof(DVB_EVENT_REF));

    content_ref.content_id = GSA_CMDC_Plugin_GetCMDCContentIdStr(content_handle);

    if(NULL == content_ref.content_id)
    {
        GCPL_DBG_ERROR(("Failed to get Content id string"));
    }
    else if(NULL == (content_ref.content_instance_id = GSA_CMDC_Plugin_GetCMDCContentInstanceIdStr(content_handle)))
    {
        GCPL_DBG_ERROR(("Failed to get Content instance id string"));
    }
    else if(GSA_CMDC_PLUGIN_STATUS_OK != GSA_CMDC_Plugin_GetCMDCDVBEventRef(content_handle, &event_ref))
    {
        GCPL_DBG_ERROR(("Failed to get DVB Event Reference"));
    }
    else
    {
        content_ref.other_identifier = (void*)&event_ref;
        content_util_status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_CMDC,
                                                         CU_CONTENT_TYPE_LINEAR,
                                                         (void *)&content_ref,
                                                         (uint8_t *)(search_elem->content_identifier),
                                                         MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
    }

    if(NULL != content_ref.content_id)
    {
        GSA_CMDC_Plugin_Free(content_ref.content_id);
    }

    if(NULL != content_ref.content_instance_id)
    {
        GSA_CMDC_Plugin_Free(content_ref.content_instance_id);
    }

    GCPL_DBG_EXIT(content_util_status);
    return;
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_CreateVODGroupContentIdentifier
*
******************************************************************************/
/*!
*  \brief           This function will create Content identifier string for VOD
*                   and Group contents using CMDC content id and content instance id.
*
*  \param[in]       content_handle - Handle of CMDC Content object.
*  \param[out]      search_elem - Reference of search result element.
*  \param[in]       content_type - Content type of Content Utility.
*
*  \return          None
******************************************************************************/
static void GSA_CMDC_Plugin_CreateVODGroupContentIdentifier(CMDC_API_Object_Handle content_handle,
                                                            GSA_RESULT_ELEM *search_elem,
                                                            CU_CONTENT_TYPE content_type)
{
    CU_CONTENT_REFERENCE content_ref;
    STATUS content_util_status = NOT_OK;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_CreateVODGroupContentIdentifier");

    memset(&content_ref, 0x0U, sizeof(CU_CONTENT_REFERENCE));

    content_util_status = content_util_status;

    content_ref.content_id = GSA_CMDC_Plugin_GetCMDCContentIdStr(content_handle);

    if(NULL != content_ref.content_id)
    {
        content_ref.content_instance_id = GSA_CMDC_Plugin_GetCMDCContentInstanceIdStr(content_handle);

        if(NULL != content_ref.content_instance_id)
        {
            content_util_status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_CMDC,
                                                             content_type,
                                                             (void *)&content_ref,
                                                             (uint8_t *)(search_elem->content_identifier),
                                                             MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

            GSA_CMDC_Plugin_Free(content_ref.content_instance_id);
        }
        else
        {
            GCPL_DBG_ERROR(("Failed to get Content instance id string"));
        }
        GSA_CMDC_Plugin_Free(content_ref.content_id);
    }
    else
    {
        GCPL_DBG_ERROR(("Failed to get Content id string"));
    }

    GCPL_DBG_EXIT(content_util_status);
    return;
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_CreateContentIdentifier
*
******************************************************************************/
/*!
*  \brief           This function will create Content identifier for CMDC
*                   contents based on GSA result element type.
*
*  \param[in]       content_handle - Handle of CMDC Content object.
*  \param[out]      search_elem - Reference of search result element.
*
*  \return          None
******************************************************************************/
void GSA_CMDC_Plugin_CreateContentIdentifier(CMDC_API_Object_Handle content_handle,
                                             GSA_RESULT_ELEM *search_elem)
{
    GCPL_DBG_ENTER("GSA_CMDC_Plugin_CreateContentIdentifier");

    if(NULL != search_elem)
    {
        switch(search_elem->type)
        {
            case GSA_RESULT_ELEM_TYPE_SI_EVENT:
                GSA_CMDC_Plugin_CreateSIContentIdentifier(content_handle,
                                                          search_elem);
            break;

            case GSA_RESULT_ELEM_TYPE_VOD_ASSET:
                GSA_CMDC_Plugin_CreateVODGroupContentIdentifier(content_handle,
                                                                search_elem,
                                                                CU_CONTENT_TYPE_VOD);
            break;

            case GSA_RESULT_ELEM_TYPE_GROUP_CONTENT:
                GSA_CMDC_Plugin_CreateVODGroupContentIdentifier(content_handle,
                                                                search_elem,
                                                                CU_CONTENT_TYPE_GROUP);
            break;

            default:
                GCPL_DBG_ERROR(("Invalid Element type 0x%x", search_elem->type));
            break;
        }

        GCPL_DBG_INFO(("type = %d, content-identifier = %s", search_elem->type, search_elem->content_identifier));
    }
    else
    {
        GCPL_DBG_ERROR(("Invalid Search element"));
    }

    GCPL_DBG_EXIT(0);
    return;
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_MapCUContentTypeToGSASource
*
******************************************************************************/
/*!
*  \brief           This function maps the type of contents defined in
*                   content-utilty component to gsa search source.
*
*  \param[in]       type - content-utility type of the content.
*
*  \return          GSA_SEARCH_SOURCE_MASK
******************************************************************************/
static GSA_SEARCH_SOURCE_MASK GSA_CMDC_Plugin_MapCUContentTypeToGSASource(CU_CONTENT_TYPE type)
{
    GSA_SEARCH_SOURCE_MASK source_mask = GSA_SEARCH_SOURCE_INVALID;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_MapCUContentTypeToGSASource");

    switch(type)
    {
        case CU_CONTENT_TYPE_LINEAR:
            source_mask = GSA_SEARCH_SOURCE_SI;
            break;

        case CU_CONTENT_TYPE_PVR:
            source_mask = GSA_SEARCH_SOURCE_DVR;
            break;

        case CU_CONTENT_TYPE_VOD:
            source_mask = GSA_SEARCH_SOURCE_VOD;
            break;

        default:
            source_mask = GSA_SEARCH_SOURCE_INVALID;
            break;
    }

    GCPL_DBG_INFO(("content-utility content-type = %u, GSA search-source = %u", type, source_mask));
    GCPL_DBG_EXIT(0);
    return source_mask;
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetCUContentIdentifierFilters
*
******************************************************************************/
/*!
*  \brief           This function will set list of content identifiers to CMDC.
*
*  \param[in]       p_gsa_content_identifier - Reference to the list of content identifiers.
*  \param[in]       p_operation_criteria - Criteria for performing operation.
*
*  \return          GSA_CMDC_PLUGIN_STATUS_OK - if success
*                   GSA_CMDC_PLUGIN_STATUS_NOT_OK - if invalid param or memory allocation failure
******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_SetCUContentIdentifierFilters(
                                                GSA_CONTENT_IDENTIFIER_LIST *p_gsa_content_identifier,
                                                GSA_CMDC_PLUGIN_OPERATION_CRITERIA *p_operation_criteria)
{
    GSA_CMDC_PLUGIN_INT_STATUS int_status                           = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    SYSTEMLOCATOR_Handle  *p_content_id_data                        = NULL;
    SYSTEMLOCATOR_Handle  *p_content_instance_id_data               = NULL;
    uint8_t content_data[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN]    = {0};
    CMDC_API_Filter_Info_t filter_params[2]                         = {{0},{0}};
    uint32_t id_index                                               = 0U;
    CU_CONTENT_TYPE content_type                                    = CU_CONTENT_TYPE_INVALID;
    GSA_SEARCH_SOURCE_MASK source_mask                              = GSA_SEARCH_SOURCE_INVALID;
    GSA_SEARCH_CONFIGURATIONS *search_config                        = NULL;
    uint32_t content_instance_flag                                  = GSA_CMDC_PLUGIN_INVALID_CONTENT_INSTANCE_TYPE_MASK;
    SYSTEMSTRING_Handle     content_string_handle                   = SYSTEMSTRING_NULL_HANDLE;
    BOOLEAN content_id_setting_status                               = FALSE;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetCUContentIdentifierFilters");

    if((NULL != p_operation_criteria) &&
       (NULL != p_gsa_content_identifier) &&
       (GSA_CMDC_PLUGIN_INVALID_NUM_INDENTIFIERS != p_gsa_content_identifier->nb_identifiers) &&
       (NULL != p_gsa_content_identifier->content_identifier))
    {
        search_config = (GSA_SEARCH_CONFIGURATIONS *)(p_operation_criteria->operation_config);
        p_content_id_data = (SYSTEMLOCATOR_Handle *) GSA_CMDC_Plugin_Malloc(sizeof(SYSTEMLOCATOR_Handle) *
                                                                          p_gsa_content_identifier->nb_identifiers);
        p_content_instance_id_data = (SYSTEMLOCATOR_Handle *) GSA_CMDC_Plugin_Malloc(sizeof(SYSTEMLOCATOR_Handle) *
                                                                          p_gsa_content_identifier->nb_identifiers);

        if((NULL != p_content_id_data) && (NULL != p_content_instance_id_data) &&
           (NULL != search_config))
        {

            for(id_index = 0U; id_index < p_gsa_content_identifier->nb_identifiers; ++id_index)
            {
                CU_GetContentType(p_gsa_content_identifier->content_identifier[id_index].pString, &content_type);
                GCPL_DBG_INFO(("GSA_CMDC_Plugin_SetCUContentIdentifierFilters id_index[%d]  content_type[%d]", id_index, content_type));

                if ((CU_CONTENT_TYPE_LINK == content_type) && (FALSE == content_id_setting_status))
                {
                    /* Creating handle for other identifier */
                    (void)CU_GetContentReference(p_gsa_content_identifier->content_identifier[id_index].pString,
                                           CU_GET_REF_TYPE_OTHER_IDENTIFIER,
                                           content_data,
                                           MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

                    if(SYSTEMSTRING_Create(content_data, (uint8_t)strlen((const char *)content_data),
                                  SYSTEMSTRING_ENCODING_UTF8, SYSTEMLANG_ANY, true, &content_string_handle) == SYSTEMSTRING_STATUS_OK)
                    {
                        GCPL_DBG_INFO(("System string creation successful."));
                    }
                    else
                    {
                        GCPL_DBG_INFO(("System string creation failed"));
                    }

                    break; /* Breaking from the for loop because of the following reason
                              1) Since content id and instance id are not applicable for the linked asset
                              2) As of now only one other identifier could be set by the application layer */
                }
                else
                {
                    /* Creating the list of handles for content id */
                    memset(content_data, 0x0U, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

                    (void)CU_GetContentReference(p_gsa_content_identifier->content_identifier[id_index].pString,
                                           CU_GET_REF_TYPE_CONTENT_ID,
                                           content_data,
                                           MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                    (void)GSA_CMDC_Plugin_CreateSysLocFromStr(SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                                              SYSTEMLOCATOR_TYPE_GENERIC_ID,
                                                              SYSTEMLOCATOR_PROTOCOL_GENERIC_ID,
                                                              content_data,
                                                              &(p_content_id_data[id_index]));

                    /* Creating the list of handles for content instance id */
                    memset(content_data, 0x0U, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                    CU_GetContentReference(p_gsa_content_identifier->content_identifier[id_index].pString,
                                           CU_GET_REF_TYPE_CONTENT_INST_ID,
                                           content_data,
                                           MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                    (void)GSA_CMDC_Plugin_CreateSysLocFromStr(SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                                              SYSTEMLOCATOR_TYPE_GENERIC_ID,
                                                              SYSTEMLOCATOR_PROTOCOL_GENERIC_ID,
                                                              content_data,
                                                              &(p_content_instance_id_data[id_index]));

                    content_id_setting_status = TRUE; 
                }
            }

            if ((CU_CONTENT_TYPE_LINK == content_type) && (SYSTEMSTRING_NULL_HANDLE != content_string_handle))
            {
                *(p_operation_criteria->cmdc_retrv_type) = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;
                /* setting other identifier */
                filter_params[0].num_of_values = 1;        /* Only one other id could be set by application */
                filter_params[0].filter_param_id = CMDC_API_FILTER_S_OTHER_IDENTIFIER;
                filter_params[0].value.str_handle = &content_string_handle;
                CMDC_API_Set_FilterParams(p_operation_criteria->request_handle, 1U, filter_params);
            }
            else if (TRUE == content_id_setting_status)
            {
                filter_params[0].num_of_values = p_gsa_content_identifier->nb_identifiers;
                filter_params[0].filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_ID;
                filter_params[0].value.sysloc_handle = p_content_id_data;

                filter_params[1].num_of_values = p_gsa_content_identifier->nb_identifiers;
                filter_params[1].filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_INSTANCE_ID;
                filter_params[1].value.sysloc_handle = p_content_instance_id_data;

                /* setting list of content ids and content instance ids */
                CMDC_API_Set_FilterParams(p_operation_criteria->request_handle, 2U, filter_params);

                /* Destroy all allocated locator once filter is set */
                GSA_CMDC_Plugin_DestroyArrOfSysLocators(p_content_id_data,p_gsa_content_identifier->nb_identifiers);
                GSA_CMDC_Plugin_DestroyArrOfSysLocators(p_content_instance_id_data, p_gsa_content_identifier->nb_identifiers);

                if(GSA_SEARCH_TYPE_RECOMMENDATIONS_SEARCH == search_config->search_type)
                {
                    source_mask = GSA_CMDC_Plugin_MapCUContentTypeToGSASource(content_type);

                    if(CU_CONTENT_TYPE_GROUP == content_type)
                    {
                        content_instance_flag = GSA_CONTENT_INSTANCE_TYPE_MASK_GROUP;
                    }
                    (void)GSA_CMDC_Plugin_SetCMDCSourceFilter(source_mask, content_instance_flag,
                                                            p_operation_criteria->request_handle);
                }
                else
                {
                    /* Retrieval type will be set to content detail */
                    *(p_operation_criteria->cmdc_retrv_type) = CMDC_API_RETRIEVAL_TYPE_CONTENT_DETAIL;
                }
            }

            int_status = GSA_CMDC_PLUGIN_STATUS_OK;
        }
        else
        {
            GCPL_DBG_ERROR(("memory allocation failed.Size:%u",(sizeof(SYSTEMLOCATOR_Handle) * p_gsa_content_identifier->nb_identifiers)));
            int_status = GSA_CMDC_PLUGIN_STATUS_OUT_OF_MEMORY;
        }
    }
    else
    {
        GCPL_DBG_ERROR(("Invalid parameter passed"));
        int_status = GSA_CMDC_PLUGIN_STATUS_INVALID_PARAM;
    }

    if (NULL != p_content_id_data)
    {
        GSA_CMDC_Plugin_Free(p_content_id_data);
    }

    if (NULL != p_content_instance_id_data)
    {
        GSA_CMDC_Plugin_Free(p_content_instance_id_data);
    }

    GCPL_DBG_EXIT(int_status);
    return(int_status);
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_GetCUContentIdStr
*
******************************************************************************/
/*!
*  \brief           This function will get content id string from content
*                   identifier string using Content Utility Get Reference API.
*
*  \param[in]       content_identifier - Reference of content identifier string.
*
*  \return          Valid string reference - if success
*                   NULL - if failure.
******************************************************************************/
static uint8_t *GSA_CMDC_Plugin_GetCUContentIdStr(uint8_t *content_identifier)
{
    STATUS content_util_status = NOT_OK;
    uint8_t *content_id_buf = NULL;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_GetCUContentIdStr");

    content_util_status = content_util_status;

    content_id_buf = GSA_CMDC_Plugin_Malloc(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

    if(NULL != content_id_buf)
    {
        content_util_status = CU_GetContentReference(content_identifier,
                                                     CU_GET_REF_TYPE_CONTENT_ID,
                                                     content_id_buf,
                                                     MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

        if(OK != content_util_status)
        {
            GSA_CMDC_Plugin_Free(content_id_buf);
            content_id_buf = NULL;
        }
    }
    else
    {
        GCPL_DBG_ERROR(("Failed to allocate content id buffer"));
    }

    GCPL_DBG_EXIT(0);
    return(content_id_buf);
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_GetCMDCDVBEventReference
*
******************************************************************************/
/*!
*  \brief           This function will get DVB Event reference from CMDC 
*                   Channel locator & DVB event id properties.
*
*  \param[in]       content_handle - Handle of CMDC Content object.
*  \param[out]      p_event_ref - Pointer to DVB event reference being updated.
*
*  \return          GSA_CMDC_PLUGIN_STATUS_OK - if success
*                   GSA_CMDC_PLUGIN_STATUS_NOT_OK - if failure
******************************************************************************/
static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_GetCMDCDVBEventRef(CMDC_API_Object_Handle content_handle,
                                                                     DVB_EVENT_REF *p_event_ref)
{
    GSA_CMDC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    SYSTEMLOCATOR_Handle loc_prop_data = SYSTEMLOCATOR_NULL_HANDLE;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    uint32_t num_req_objects = 1U;
    uint32_t int_prop_data = 0U;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_GetCMDCDVBEventRef");

    if(NULL == p_event_ref)
    {
        GCPL_DBG_ERROR(("Invalid param"));
    }
    else if(CMDC_API_STATUS_OK != (cmdc_api_status = CMDC_API_Create_PropertyLocator(content_handle,
                                                                         CMDC_API_PROPERTY_CONTENT_SYSLOC_CHANNEL,
                                                                         0U,
                                                                         &num_req_objects,
                                                                         &loc_prop_data)))
    {
        GCPL_DBG_ERROR(("Failed to get channel locator - status 0x%x", cmdc_api_status));
    }
    else if((SYSTEMLOCATOR_NULL_HANDLE == loc_prop_data) ||
            (SYSTEMLOCATOR_ILLEGAL_HANDLE == loc_prop_data))
    {
        GCPL_DBG_ERROR(("Invalid Channel System locator handle"));
    }
    else
    {
        (void)SYSTEMLOCATOR_GetIntegerProperty(loc_prop_data,
                                               SYSTEMLOCATOR_PROPID_I_SERVICE_ID,
                                               &int_prop_data);

        p_event_ref->service_id = int_prop_data;

        int_prop_data = 0U;
        (void)SYSTEMLOCATOR_GetIntegerProperty(loc_prop_data,
                                               SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,
                                               &int_prop_data);

        p_event_ref->transport_stream_id = int_prop_data;

        int_prop_data = 0U;
        (void)SYSTEMLOCATOR_GetIntegerProperty(loc_prop_data,
                                               SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,
                                               &int_prop_data);

        p_event_ref->original_network_id = int_prop_data;

        num_req_objects = 1U;
        int_prop_data = 0U;
        cmdc_api_status = CMDC_API_Get_PropertyInt(content_handle,
                                                   CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID,
                                                   0U,
                                                   &num_req_objects,
                                                   &int_prop_data);

        if(CMDC_API_STATUS_OK == cmdc_api_status)
        {
            p_event_ref->event_id = int_prop_data;
            int_status = GSA_CMDC_PLUGIN_STATUS_OK;
        }
        else
        {
            GCPL_DBG_ERROR(("Failed to get DVB event id - status 0x%x", cmdc_api_status));
        }

        GCPL_DBG_INFO(("[EID 0x%x-SID 0x%x-TSID 0x%x-NID 0x%x]", p_event_ref->event_id, p_event_ref->service_id,
                                                p_event_ref->transport_stream_id, p_event_ref->original_network_id));

        (void)SYSTEMLOCATOR_Delete(loc_prop_data);
        loc_prop_data = SYSTEMLOCATOR_NULL_HANDLE;
    }

    return(int_status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_GetParentGroupIdStr
*
******************************************************************************/
/*!
*  \brief           This function gets the content id of the parent group
*                   to which given content belongs.
*
*  \param[in]       content_handle - Handle of CMDC Content object.
*
*  \return          Valid string reference - if success
*                   NULL - if failure.
******************************************************************************/
static uint8_t *GSA_CMDC_Plugin_GetParentGroupIdStr(CMDC_API_Object_Handle content_handle)
{
    SYSTEMLOCATOR_Handle loc_prop_data = SYSTEMLOCATOR_NULL_HANDLE;
    uint32_t num_req_objects = 1U;
    SYSTEM_STATUS sys_loc_status;
    uint8_t *group_id_str = NULL;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_GetParentGroupIdStr");

    CMDC_API_Create_PropertyLocator(content_handle,
                                    CMDC_API_PROPERTY_CONTENT_SYSLOC_PARENT_GROUP_ID,
                                    0U,
                                    &num_req_objects,
                                    &loc_prop_data);

    if((SYSTEMLOCATOR_NULL_HANDLE != loc_prop_data) &&
       (SYSTEMLOCATOR_ILLEGAL_HANDLE != loc_prop_data))
    {
        group_id_str = (uint8_t *)GSA_CMDC_Plugin_Malloc(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
        if(NULL != group_id_str)
        {
            memset(group_id_str, 0x0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

            sys_loc_status = SYSTEMLOCATOR_GetStringProperty(loc_prop_data,
                                                             SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                                             (MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN - 1),
                                                             group_id_str);

            if(SYSTEMLOCATOR_STATUS_OK != sys_loc_status)
            {
                GCPL_DBG_ERROR(("Unable to read group id string from system-locator handle"));

                GSA_CMDC_Plugin_Free(group_id_str);
                group_id_str = NULL;
            }
            else
            {
                GCPL_DBG_INFO(("parent group id string is %s, handle = 0x%X", group_id_str, group_id_str));
            }
        }
        else
        {
            GCPL_DBG_ERROR(("Memory allocation failed while allocating group id string"));
        }

        SYSTEMLOCATOR_Delete(loc_prop_data);
        loc_prop_data = SYSTEMLOCATOR_NULL_HANDLE;
    }
    else
    {
        GCPL_DBG_ERROR(("Failed to get parent group-id system-locator from CMDC-C"));
    }

    GCPL_DBG_EXIT(group_id_str);
    return(group_id_str);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_CreateParentGroupContentIdentifier
*
******************************************************************************/
/*!
*  \brief           This function will get content's parent group content id
*                   in content-utility content-identifier format.
*
*  \param[in]       content_handle - Handle of CMDC Content object
*                   out_str - content-identifer (responbility of caller to free it)
*                   out_str_len - length of the content-identifier
*
*  \return          GSA_CMDC_PLUGIN_STATUS_OK - if success
*                   GSA_CMDC_PLUGIN_STATUS_FAILED - if failure.
******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_CreateParentGroupContentIdentifier(CMDC_API_Object_Handle content_handle,
                                                                              uint8_t **out_str,
                                                                              uint32_t *out_str_len)
{
    CU_CONTENT_REFERENCE content_ref;
    GSA_CMDC_PLUGIN_INT_STATUS ret_status = GSA_CMDC_PLUGIN_STATUS_FAILED;
    STATUS cu_status;
    uint8_t *group_id_str = NULL;
    uint8_t *group_id_cu_str = NULL;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_CreateParentGroupContentIdentifier");

    group_id_str = GSA_CMDC_Plugin_GetParentGroupIdStr(content_handle);
    if(NULL != group_id_str)
    {
        group_id_cu_str = (uint8_t *)GSA_CMDC_Plugin_Malloc(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

        if(NULL != group_id_cu_str)
        {
            memset(group_id_cu_str, 0x0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
            memset(&content_ref, 0x0U, sizeof(CU_CONTENT_REFERENCE));
            content_ref.content_id = group_id_str;
            /*parentGroup returns only contentId of the content. But when we want details of the parent content through content-detail query we need to pass 
            both contentId and contentInstanceId. This is a hack where contentId value is being copied to contentInstanceId. Once the mechanism to fetch both contentId, 
            instanceIDd is available from server, this hack should be removed.*/
            content_ref.content_instance_id = group_id_str;


            cu_status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_CMDC,
                                                   CU_CONTENT_TYPE_GROUP,
                                                   (void *)&content_ref,
                                                   group_id_cu_str,
                                                   MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

            if(OK != cu_status)
            {
                GCPL_DBG_ERROR(("Unable to create group id content identifier string"));

                GSA_CMDC_Plugin_Free(group_id_cu_str);
                group_id_cu_str = NULL;
            }
            else
            {
                *out_str = group_id_cu_str;
                *out_str_len = (uint32_t)strlen((char *)group_id_cu_str);

                GCPL_DBG_INFO(("parent group id content identifer created = %s", group_id_cu_str));
                ret_status = GSA_CMDC_PLUGIN_STATUS_OK;
            }
        }
        else
        {
            GCPL_DBG_ERROR(("Memory allocation failed for group id content identifier string"));
        }

        GSA_CMDC_Plugin_Free(group_id_str);
        group_id_str = NULL;
    }

    GCPL_DBG_EXIT(ret_status);
    return ret_status;
}


#endif /* EVOLUTION_GSA_CMDC_PLUGIN_CONFIG */

