/*****************************************************************************
*  Copyright (c) 2014  : CISCO Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO Systems. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Evolution Metadata Program
*  Task/Module Name    : Data provider
*  File Name           : dbo_cmdc_set_filter_params.c
*  Author              : Dilip Kumar
*  Creation Date       :
*
*  Description         : Implementation of CMDC Filter setting functions.
*
******************************************************************************/
/**
 * include files
 */
#include "type.h"
#include "system_common.h"
#include "ucos.h"
#include "sqlite3.h"
#include "xtvtypes.h"

/* API40 Includes */
#include "apitype.h"
#include "memcfg.h"
#include "locator.h"
#include "gsa.h"
#include "gs_common.h"
#include "diag_log.h"
#include "cmdc_api_pb.h"
#include "content_util.h"

#include "dp_api.h"
#include "dbo_cmdc_log.h"
#include "systemitc_common.h"
#include "systemitc_api.h"
#include "dp_db_planner.h"
#include "dbo_plugin_if.h"
#include "dbo_search.h"
#include "dbo_cmdc_task.h"
#include "dbo_cmdc_search.h"
#include "dbo_cfg.h"
#include "dbo_cmdc_memdbg.h"
#include "dp_internal.h"
#include "device.h"
#include "apisienq.h"
#include "apisvm.h"
#include "dp_common.h"
#include "service_common.h"
#include "service_internal.h"
#include "service_db.h"
#include "api_cmm.h"


/*************************************** TODO **********************************
1. Check whether we are allowing search without entering any character.
 There might be chance that systemstring_creation fails and we through error.

2. Make the num_of_service as dynamic in DBO_CMDC_SetServiceListFilter() based
 on number of locators passed.

*******************************************************************************/

/**
 * local defines
 */
#define IS_FILTER_SET(high_mask, low_mask, filter)   (\
                        ((FILTER_MASK(high_mask, low_mask) & filter) == filter) \
                        )
#define IS_BIT_SET(a, b)                        ((a & b) == b)
#define DBO_CMDC_MAX_NUM_INTEGER_CHAR           (20)
#define DBO_CMDC_MAX_NUM_GENRE_SUBGENRE_CHAR    (6)
#define DBO_CMDC_INVALID_PANEL_ID               (-1)
#define DBO_CMDC_MAX_SYS_LOC_ARR_SIZE           (50)

/**
 *static function prototypes
 */
static SYSTEM_STATUS DBO_CMDC_CreateSystemStringFromString(
                                            UBYTE               *string,
                                            SYSTEMLANG_ISO639   language,
                                            SYSTEMSTRING_Handle *sys_str_handle
                                            );

static SYSTEM_STATUS DBO_CMDC_CreateSystemStringFromInteger(
                                            ULONG               int_value,
                                            SYSTEMLANG_ISO639   language,
                                            SYSTEMSTRING_Handle *sys_str_handle
                                            );

static SYSTEM_STATUS DBO_CMDC_CreateGenericLocatorFromString(
                                        UBYTE                   *string,
                                        SYSTEMLOCATOR_Handle    *locator_handle
                                        );

static SYSTEM_STATUS DBO_CMDC_CreateGenericLocatorFromInteger(
                                        ULONG                   int_value,
                                        SYSTEMLOCATOR_Handle    *locator_handle
                                        );

static SYSTEM_STATUS DBO_CMDC_GetCMDCServiceIdFromCU(
                                    UBYTE                   *content_identifier,
                                    SYSTEMLOCATOR_Handle    *cmdc_service_id_hndl
                                    );

static SYSTEM_STATUS DBO_CMDC_GetContentRefFromCU(
                                    UBYTE                   *content_identifier,
                                    SYSTEMLOCATOR_Handle    *content_ref_hndl,
                                    CU_GET_CONTENT_REF_TYPE  content_ref_type
                                    );

static SYSTEM_STATUS DBO_CMDC_GetOtherIdentifierFromCU(
                                                UBYTE                   *content_identifier,
                                                SYSTEMLANG_ISO639       lang_hndl,
                                                SYSTEMSTRING_Handle    *other_identifier_hdl
                                                );

static SYSTEM_STATUS DBO_CMDC_SetLangFilter(
                                        UBYTE                   *language,
                                        CMDC_API_Request_Handle request_handle,
                                        SYSTEMLANG_ISO639       *lang_hndl
                                        );

static SYSTEM_STATUS DBO_CMDC_SetSourceFilter(
                                        DBO_CONTENT_TYPE         content_type,
                                        CMDC_API_Request_Handle request_handle
                                        );

static SYSTEM_STATUS DBO_CMDC_SetCollapseFilter(
                                        BOOLEAN                 collapse_enabled,
                                        CMDC_API_Request_Handle request_handle
                                        );

static SYSTEM_STATUS DBO_CMDC_SetRegionIdFilter(
                                        UBYTE                   *region_id,
                                        CMDC_API_Request_Handle request_handle,
                                        SYSTEMLANG_ISO639       lang_hndl
                                        );

static SYSTEM_STATUS DBO_CMDC_SetCatalogueIdFilter(
                                        ULONG                   catalogue_id,
                                        CMDC_API_Request_Handle request_handle,
                                        SYSTEMLANG_ISO639       lang_hndl
                                        );

static SYSTEM_STATUS DBO_CMDC_SetCurrencyFilter(
                                        UBYTE                   *currency_code,
                                        CMDC_API_Request_Handle request_handle,
                                        SYSTEMLANG_ISO639       lang_hndl
                                        );

static SYSTEM_STATUS DBO_CMDC_SetBroadcastStartTimeFilter(
                                        ULONG                   start_time,
                                        CMDC_API_Request_Handle request_handle
                                        );

static SYSTEM_STATUS DBO_CMDC_SetBroadcastEndTimeFilter(
                                        ULONG                   end_time,
                                        CMDC_API_Request_Handle request_handle
                                        );

static SYSTEM_STATUS DBO_CMDC_SetClassificationIdFilter(
                                        ULONG                   classif_id,
                                        CMDC_API_Request_Handle request_handle
                                        );

static SYSTEM_STATUS DBO_CMDC_SetCriteriaFlagFilters(
                                        ULONG                   criteria_flag,
                                        CMDC_API_Request_Handle request_handle
                                        );

static SYSTEM_STATUS DBO_CMDC_SetSearchStringFilters(
                                        UBYTE                   *search_string,
                                        ULONG                   search_field,
                                        ULONG                   match_criteria,
                                        CMDC_API_Request_Handle request_handle,
                                        SYSTEMLANG_ISO639       lang_hndl
                                        );

static SYSTEM_STATUS DBO_CMDC_SetGenreSubGenreFilter(
                                        GLOBAL_SEARCH_FILTER    *filter,
                                        CMDC_API_Request_Handle request_handle,
                                        SYSTEMLANG_ISO639       lang_hndl
                                        );

static SYSTEM_STATUS DBO_CMDC_SetParentalRatingFilter(
                                    ULONG                   filter_mask_hi,
                                    ULONG                   filter_mask_low,
                                    UBYTE                   parental_rating_max,
                                    UBYTE                   parental_rating_min,
                                    CMDC_API_Request_Handle request_handle
                                   );

static SYSTEM_STATUS DBO_CMDC_SetStarRatingFilter(
                                        ULONG                   filter_mask_hi,
                                        ULONG                   filter_mask_low,
                                        UBYTE                   star_rating_max,
                                        UBYTE                   star_rating_min,
                                        CMDC_API_Request_Handle request_handle
                                       );

static SYSTEM_STATUS DBO_CMDC_SetProfileIdFilter(
                                        UBYTE                   *profile_id,
                                        CMDC_API_Request_Handle request_handle,
                                        SYSTEMLANG_ISO639       lang_hndl
                                        );

static SYSTEM_STATUS DBO_CMDC_SetCollapsingLocatorFilter(
                                        UBYTE                   *collapsed_id,
                                        CMDC_API_Request_Handle request_handle,
                                        SYSTEMLANG_ISO639       lang_hndl
                                        );

static SYSTEM_STATUS DBO_CMDC_SetCharJumpFilter(
                                        UBYTE                   *start_string,
                                        CMDC_API_Request_Handle request_handle,
                                        SYSTEMLANG_ISO639       lang_hndl
                                        );

static SYSTEM_STATUS DBO_CMDC_SetBroadcasterFilter(
                                        UBYTE                   *broadcaster_name,
                                        CMDC_API_Request_Handle request_handle,
                                        SYSTEMLANG_ISO639       lang_hndl
                                        );

static SYSTEM_STATUS DBO_CMDC_SetServiceListFilter(
                                        GLOBAL_SEARCH_FILTER    *filter,
                                        CMDC_API_Request_Handle request_handle
                                        );

static SYSTEM_STATUS DBO_CMDC_SetAudioLangFilter(
                                        ISO639                  audio_lang,
                                        CMDC_API_Request_Handle request_handle
                                        );

static SYSTEM_STATUS DBO_CMDC_SetSubtitlesLangFilter(
                                        ISO639                  subtitles_lang,
                                        CMDC_API_Request_Handle request_handle
                                        );

static SYSTEM_STATUS DBO_CMDC_SetAudioOrSubtitlesLangFilter(
                                        ISO639                  audio_or_subtitles_lang,
                                        CMDC_API_Request_Handle request_handle
                                        );

static SYSTEM_STATUS DBO_CMDC_SetProductionYearStartFilter(
                                        ULONG                   start_production_year,
                                        CMDC_API_Request_Handle request_handle
                                        );

static SYSTEM_STATUS DBO_CMDC_SetProductionYearEndFilter(
                                        ULONG                   end_production_year,
                                        CMDC_API_Request_Handle request_handle
                                        );

static SYSTEM_STATUS DBO_CMDC_SetIsPurchasableFlagFilter(
                                        USHORT                  purchasable_property,
                                        CMDC_API_Request_Handle request_handle
                                        );

static SYSTEM_STATUS DBO_CMDC_SetCountFilter(
                                        GLOBAL_SEARCH_FILTER    *filter,
                                        CMDC_API_Request_Handle request_handle
                                        );

static SYSTEM_STATUS DBO_CMDC_SetDirectionFilter(
                                        GLOBAL_SEARCH_FILTER    *filter,
                                        CMDC_API_Request_Handle request_handle,
                                        CMDC_API_PB_Direction_t *direction
                                        );

static SYSTEM_STATUS DBO_CMDC_SetCountryOfProductionFilter(
                                        UBYTE                   *production_country,
                                        CMDC_API_Request_Handle request_handle,
                                        SYSTEMLANG_ISO639       lang_hndl
                                        );

static SYSTEM_STATUS DBO_CMDC_SetCircularModeFilter(
                                        USHORT                  circular_mode,
                                        CMDC_API_Request_Handle request_handle
                                        );

static SYSTEM_STATUS DBO_CMDC_SetContentGroupIDFilter(
                                        UBYTE                   *content_group_id,
                                        CMDC_API_Request_Handle request_handle
                                        );

static SYSTEM_STATUS DBO_CMDC_SetClientIDFilter(
                                        UBYTE                   *client_id_str,
                                        CMDC_API_Request_Handle request_handle,
                                        SYSTEMLANG_ISO639       lang_hndl
                                        );

static SYSTEM_STATUS DBO_CMDC_SetPanelIDFilter(
                                        LONG                    panel_id,
                                        CMDC_API_Request_Handle request_handle
                                        );

static void DBO_CMDC_UpdateRecommRetrievalType(
                                             ULONG                     recommendation_type,
                                             CMDC_API_Retrieval_Type_t *retrieval_type
                                             );

static void DBO_CMDC_MapCUContentTypeToDBOContentType(
                                                CU_CONTENT_TYPE     cu_content_type,
                                                DBO_CONTENT_TYPE    *p_dbo_content_type
                                                );

static SYSTEM_STATUS DBO_CMDC_SetContentIdentifierListFilters(
                                                GLOBAL_SEARCH_FILTER        *filter,
                                                CMDC_API_Retrieval_Type_t   *retrieval_type,
                                                SYSTEMLANG_ISO639           lang_hndl,
                                                CMDC_API_Request_Handle     request_handle
                                                );

static SYSTEM_STATUS DBO_CMDC_SetEmptyGroupsFilter(
                                        DBO_CONTENT_TYPE            content_type,
                                        GSA_SEARCH_TYPE             search_type,
                                        CMDC_API_Request_Handle     request_handle
                                        );


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_CreateSystemStringFromString
 *  Description   : This function will create System string for provided plain
 *                  string of search language.
 *  Parameters    : string[IN] - input plain string.
 *                  language[IN] - System lang handle for search language.
 *                  sys_str_handle[OUT] - Reference to system string handle.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if system string is created successfully.
 *                  DP_API_STATUS_NOT_OK - if failed to create system string.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_CreateSystemStringFromString(
                                            UBYTE               *string,
                                            SYSTEMLANG_ISO639   language,
                                            SYSTEMSTRING_Handle *sys_str_handle
                                            )
{
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS   sys_str_status = SYSTEMSTRING_STATUS_FAILED;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    sys_str_status = SYSTEMSTRING_CreateLong(string,
                                             (uint16_t)strlen((const char *)string),
                                             SYSTEMSTRING_ENCODING_UTF8,
                                             language,
                                             (bool)true,
                                             sys_str_handle);
    if((SYSTEMSTRING_STATUS_OK == sys_str_status) &&
       (SYSTEMSTRING_NULL_HANDLE != *sys_str_handle))
    {
        ret_status = DP_API_STATUS_OK;
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed, "
                            "string = %s, status = 0x%X",
                            string, sys_str_status));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_CreateSystemStringFromInteger
 *  Description   : This function will create System string for provided integer
 *                  of search language.
 *  Parameters    : int_value[IN] - Input integer value.
 *                  language[IN] - System lang handle for search language.
 *                  sys_str_handle[OUT] - Reference to system string handle.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if system string is created successfully.
 *                  DP_API_STATUS_NOT_OK - if failed to create system string.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_CreateSystemStringFromInteger(
                                            ULONG               int_value,
                                            SYSTEMLANG_ISO639   language,
                                            SYSTEMSTRING_Handle *sys_str_handle
                                            )
{
    UBYTE           string[DBO_CMDC_MAX_NUM_INTEGER_CHAR];
    ULONG           num_of_bytes = 0U;
    SYSTEM_STATUS   sys_str_status = SYSTEMSTRING_STATUS_FAILED;
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    num_of_bytes = snprintf((char *)string,
                            DBO_CMDC_MAX_NUM_INTEGER_CHAR,
                            "%u",
                            (unsigned int)int_value);
    string[num_of_bytes] = '\0';

    sys_str_status = SYSTEMSTRING_CreateLong(string,
                                             num_of_bytes,
                                             SYSTEMSTRING_ENCODING_UTF8,
                                             language,
                                             (bool)true,
                                             sys_str_handle);
    if((SYSTEMSTRING_STATUS_OK == sys_str_status) &&
       (SYSTEMSTRING_NULL_HANDLE != *sys_str_handle))
    {
        ret_status = DP_API_STATUS_OK;
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed, "
                            "string = %s, status = 0x%X",
                            string, sys_str_status));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_CreateGenericLocatorFromString
 *  Description   : This function will create generic type System Locator for
 *                  provided string of search language.
 *  Parameters    : string[IN] - Input string value.
 *                  locator_handle[OUT] - Reference to system locator handle.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if system locator is created successfully.
 *                  DP_API_STATUS_NOT_OK - if failed to create system locator.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_CreateGenericLocatorFromString(
                                        UBYTE                   *string,
                                        SYSTEMLOCATOR_Handle    *locator_handle
                                        )
{
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS   sysloc_status = SYSTEMLOCATOR_STATUS_FAILED;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    sysloc_status = SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_GENERIC_ID,
                                              SYSTEMLOCATOR_TYPE_GENERIC_ID,
                                              locator_handle);
    if(SYSTEMLOCATOR_STATUS_OK == sysloc_status)
    {
        sysloc_status = SYSTEMLOCATOR_SetStringProperty(*locator_handle,
                                                        SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                                        string);
        if(SYSTEMLOCATOR_STATUS_OK == sysloc_status)
        {
            ret_status = DP_API_STATUS_OK;
        }
        else
        {
            SYSTEMLOCATOR_Delete(*locator_handle);
            *locator_handle = SYSTEMLOCATOR_ILLEGAL_HANDLE;

            DBO_CMDC_LOG_ERROR(("SYSTEMLOCATOR_SetStringProperty failed, "
                                "string = %s, status = 0x%X",
                                string, sysloc_status));
        }
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed, "
                            "status = 0x%X", sysloc_status));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_CreateGenericLocatorFromInteger
 *  Description   : This function will create System locator for provided integer
 *                  of search language.
 *  Parameters    : int_value[IN] - Input integer value.
 *                  locator_handle[OUT] - Reference to system locator handle.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if system locator is created successfully.
 *                  DP_API_STATUS_NOT_OK - if failed to create system locator.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_CreateGenericLocatorFromInteger(
                                        ULONG                   int_value,
                                        SYSTEMLOCATOR_Handle    *locator_handle
                                        )
{
    UBYTE           string[DBO_CMDC_MAX_NUM_INTEGER_CHAR];
    ULONG           num_of_bytes = 0U;
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS   sysloc_status = SYSTEMLOCATOR_STATUS_FAILED;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    num_of_bytes = snprintf((char *)string,
                            DBO_CMDC_MAX_NUM_INTEGER_CHAR,
                            "%u",
                            (unsigned int)int_value);
    string[num_of_bytes] = '\0';

    sysloc_status = SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_GENERIC_ID,
                                              SYSTEMLOCATOR_TYPE_GENERIC_ID,
                                              locator_handle);
    if(SYSTEMLOCATOR_STATUS_OK == sysloc_status)
    {
        sysloc_status = SYSTEMLOCATOR_SetStringProperty(*locator_handle,
                                                        SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                                        string);
        if(SYSTEMLOCATOR_STATUS_OK == sysloc_status)
        {
            ret_status = DP_API_STATUS_OK;
        }
        else
        {
            SYSTEMLOCATOR_Delete(*locator_handle);
            *locator_handle = SYSTEMLOCATOR_ILLEGAL_HANDLE;

            DBO_CMDC_LOG_ERROR(("SYSTEMLOCATOR_SetStringProperty failed, "
                                "string = %s, status = 0x%X",
                                string, sysloc_status));
        }
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed, "
                            "status = 0x%X", sysloc_status));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_GetCMDCServiceIdFromCU
 *  Description   : This function will fetch CMDC service ID from content identifier
 *                  of service and create system locator with the service ID.
 *  Parameters    : content_identifier[IN] - Content identifier string.
 *                  cmdc_service_id_hndl[OUT] - Reference to system locator handle.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if system locator is created successfully.
 *                  DP_API_STATUS_NOT_OK - if failed to get service id or create
                                           system locator.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_GetCMDCServiceIdFromCU(
                                    UBYTE                   *content_identifier,
                                    SYSTEMLOCATOR_Handle    *cmdc_service_id_hndl
                                    )
{
    STATUS          cu_status = ERROR;
    UBYTE           cmdc_service_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    memset(cmdc_service_id, 0x0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
    cu_status = CU_GetContentReference(content_identifier,
                                       CU_GET_REF_TYPE_CMDC_SERVICE_ID,
                                       cmdc_service_id,
                                       MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
    if(OK == cu_status)
    {
        DBO_CMDC_LOG_INFO1(("CMDC serviceId = %s", cmdc_service_id));
        ret_status = DBO_CMDC_CreateGenericLocatorFromString(cmdc_service_id,
                                                             cmdc_service_id_hndl);
        if(DP_API_STATUS_OK != ret_status)
        {
            DBO_CMDC_LOG_ERROR(("DBO_CMDC_CreateGenericLocatorFromString failed"));
        }
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("CU_GetContentReference failed while extracting "
                            "CMDC serviceId, cu_status = %d",
                            cu_status));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_GetContentRefFromCU
 *  Description   : This function will fetch Content Reference from contentIdentifier
 *                  string and creates system locator with contentId.
 *  Parameters    : content_identifier[IN] - Content identifier string.
 *                  content_ref_hndl[OUT] - Reference to system locator handle.
 *                  content_ref_type[IN] - Content reference type.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if system locator is created successfully.
 *                  DP_API_STATUS_NOT_OK - if failed to get contentId or create
 *                                         systemlocator.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_GetContentRefFromCU(
                                    UBYTE                   *content_identifier,
                                    SYSTEMLOCATOR_Handle    *content_ref_hndl,
                                    CU_GET_CONTENT_REF_TYPE  content_ref_type
                                    )
{
    UBYTE           content_ref_buf[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    STATUS          cu_status = ERROR;
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    cu_status = CU_GetContentReference(content_identifier,
                               content_ref_type,
                               content_ref_buf,
                               MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

    if(OK == cu_status)
    {
        ret_status = DBO_CMDC_CreateGenericLocatorFromString(content_ref_buf,
                                                             content_ref_hndl);
        if(DP_API_STATUS_OK != ret_status)
        {
            DBO_CMDC_LOG_ERROR(("DBO_CMDC_CreateGenericLocatorFromString failed"));
        }
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("CU_GetContentReference failed, status = 0x%X",
                            cu_status));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_GetOtherIdentifierFromCU
 *  Description   : This function will fetch CMDC content instance id from content
 *                  Identifier string and creates system locator with contentId.
 *  Parameters    : content_identifier[IN] - Content identifier string.
 *                  lang_hndl[IN] -          Handle to system lang.
 *                  other_identifier_hdl[OUT] - Reference to Other identifier
 *                                              system string handle.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if system string is created successfully.
 *                  DP_API_STATUS_NOT_OK - if failed to get other identifier
 *                                         or create system string.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_GetOtherIdentifierFromCU(
                                                UBYTE                   *content_identifier,
                                                SYSTEMLANG_ISO639       lang_hndl,
                                                SYSTEMSTRING_Handle    *other_identifier_hdl
                                                )
{
    UBYTE           *upid = NULL;
    STATUS          cu_status = ERROR;
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();
    upid = (UBYTE *)DP_Malloc(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
    if (NULL != upid)
    {
        cu_status = CU_GetContentReference(content_identifier,
                                       CU_GET_REF_TYPE_UPID,
                                       upid,
                                       MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("DBO_CMDC_GetOtherIdentifierFromCU DP _Malloc failed"));
    }
    if(OK == cu_status)
    {
        ret_status = DBO_CMDC_CreateSystemStringFromString(upid,
                                                            lang_hndl,
                                                            other_identifier_hdl);
        if(DP_API_STATUS_OK != ret_status)
        {
            DBO_CMDC_LOG_ERROR(("DBO_CMDC_CreateSystemStringFromString failed"));
        }
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("CU_GetContentReference failed, status = 0x%X",
                            cu_status));
    }
    if (NULL != upid)
    {
        DP_Free(upid);
    }
    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetLangFilter
 *  Description   : This function will create search system language handle and set
 *                  with CMDC Client.
 *  Parameters    : language[IN] - language code string.
 *                  request_handle[IN] - Handle of CMDC request.
 *                  lang_hndl[OUT] - Reference to system lang handle.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if search lang filter is set to CMDC.
 *                  DP_API_STATUS_NOT_OK - if failed to create system lang handle
 *                                          or set the filter.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_SetLangFilter(
                                        UBYTE                   *language,
                                        CMDC_API_Request_Handle request_handle,
                                        SYSTEMLANG_ISO639       *lang_hndl
                                        )
{
    SYSTEM_STATUS           lang_status = SYSTEMLANG_STATUS_INVALIDPARAM;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEM_STATUS           ret_status = DP_API_STATUS_OK;
    CMDC_API_Filter_Info_t  filter_param;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    lang_status = SYSTEMLANG_MapIso639(language,
                                       lang_hndl);
    if(SYSTEMLANG_STATUS_OK == lang_status)
    {
        filter_param.filter_param_id = CMDC_API_FILTER_SYSLNG_LANGUAGE;
        filter_param.num_of_values = 1U;
        filter_param.value.syslang_handle = lang_hndl;

        cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                                1U,
                                                &filter_param);
        if(CMDC_API_STATUS_OK == cmdc_status)
        {
            DBO_CMDC_LOG_INFO1(("lang = %c%c%c filter set with CMDC",
                                language[0],
                                language[1],
                                language[2]));
        }
        else
        {
            ret_status = DP_API_STATUS_NOT_OK;
            DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed for "
                                "language filter, status = 0x%X",
                                cmdc_status));
        }
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("SYSTEMLANG_MapIso639 failed, "
                            "language = %c%c%c",
                            language[0],
                            language[1],
                            language[2]));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetCurrencyFilter
 *  Description   : This function will create currency code system string and set
 *                  with CMDC Client as filter.
 *  Parameters    : currency_code[IN] - currency code string.
 *                  request_handle[IN] - Handle of CMDC request.
 *                  lang_hndl[IN] -      Handle to system lang.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - ifcurrency code filter is set to CMDC.
 *                  DP_API_STATUS_NOT_OK - if failed to create system string handle
 *                                          or set the filter.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_SetCurrencyFilter(
                                        UBYTE                   *currency_code,
                                        CMDC_API_Request_Handle request_handle,
                                        SYSTEMLANG_ISO639       lang_hndl
                                        )
{
    UBYTE                   null_term_currency_code[CURRENCY_CODE_STR_LEN + 1] = {0};
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEMSTRING_Handle     currency_hndl = SYSTEMSTRING_NULL_HANDLE;
    CMDC_API_Filter_Info_t  filter_param;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    memcpy(null_term_currency_code, currency_code, CURRENCY_CODE_STR_LEN);
    null_term_currency_code[CURRENCY_CODE_STR_LEN] = '\0';

    ret_status = DBO_CMDC_CreateSystemStringFromString(null_term_currency_code,
                                                       lang_hndl,
                                                       &currency_hndl);
    if(DP_API_STATUS_OK == ret_status)
    {
        filter_param.filter_param_id = CMDC_API_FILTER_S_CURRENCY;
        filter_param.num_of_values = 1U;
        filter_param.value.str_handle = &currency_hndl;

        cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                                1U,
                                                &filter_param);
        if(CMDC_API_STATUS_OK == cmdc_status)
        {
            DBO_CMDC_LOG_INFO1(("currency_code = %s filter set with CMDC",
                                null_term_currency_code));
        }
        else
        {
            ret_status = DP_API_STATUS_NOT_OK;
            DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed, "
                                "for currency filter, status = 0x%X",
                                cmdc_status));
        }

        SYSTEMSTRING_Destroy(currency_hndl);
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("DBO_CMDC_CreateSystemStringFromString failed, "
                            "for currency filter, status = 0x%X",
                            ret_status));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetRegionIdFilter
 *  Description   : This function will create region id system string and set
 *                  with CMDC Client as filter.
 *  Parameters    : region_id[IN] - Region ID string.
 *                  request_handle[IN] - Handle of CMDC request.
 *                  lang_hndl[IN] -      Handle to system lang.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if region id filter is set to CMDC.
 *                  DP_API_STATUS_NOT_OK - if failed to create system string handle
 *                                          or set the filter.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_SetRegionIdFilter(
                                        UBYTE                   *region_id,
                                        CMDC_API_Request_Handle request_handle,
                                        SYSTEMLANG_ISO639       lang_hndl
                                        )
{
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEMSTRING_Handle     region_hndl = SYSTEMSTRING_NULL_HANDLE;
    CMDC_API_Filter_Info_t  filter_param;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    ret_status = DBO_CMDC_CreateSystemStringFromString(region_id,
                                                       lang_hndl,
                                                       &region_hndl);
    if(DP_API_STATUS_OK == ret_status)
    {
        filter_param.filter_param_id = CMDC_API_FILTER_S_REGION_ID;
        filter_param.num_of_values = 1U;
        filter_param.value.str_handle = &region_hndl;

        cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                                1U,
                                                &filter_param);
        if(CMDC_API_STATUS_OK == cmdc_status)
        {
            DBO_CMDC_LOG_INFO1(("region_id = %s filter set with CMDC",
                                region_id));
        }
        else
        {
            ret_status = DP_API_STATUS_NOT_OK;
            DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed, "
                                "for region filter, cmdc_status = 0x%X",
                                cmdc_status));
        }

        SYSTEMSTRING_Destroy(region_hndl);
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("DBO_CMDC_CreateSystemStringFromString failed, "
                            "for region filter, status = 0x%X",
                            ret_status));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetOfferIdFilter
 *  Description   : This function will create offer id and set with CMDC Client as filter.
 *  Parameters  :  offer_id[IN] - Offer ID Value.
 *                        request_handle[IN] - Handle of CMDC request.
 *  Changes      :
 *  Returns       : DP_API_STATUS_OK - if offer id filter is set to CMDC.
 *                      DP_API_STATUS_NOT_OK - if failed to set the filter.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_SetOfferIdFilter(
                                        ULONG                   offer_id,
                                        CMDC_API_Request_Handle request_handle
                                        )
{
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Filter_Info_t  filter_param;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    filter_param.filter_param_id = CMDC_API_FILTER_I_OFFER_ID;
    filter_param.num_of_values = 1U;
    filter_param.value.int_value= (uint32_t *)&offer_id;

    cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                            1U,
                                            &filter_param);
    if(CMDC_API_STATUS_OK == cmdc_status)
    {
         ret_status = DP_API_STATUS_OK;
        DBO_CMDC_LOG_INFO1(("offer_id = %d filter set with CMDC",
                            offer_id));
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed, "
                            "for offer_id filter, status = 0x%X",
                            cmdc_status));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}




/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetProfileIdFilter
 *  Description   : This function will create profile id system string and set
 *                  with CMDC Client as filter.
 *  Parameters    : profile_id[IN] - Profile ID string.
 *                  request_handle[IN] - Handle of CMDC request.
 *                  lang_hndl[IN] -      Handle to system lang.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if Profile id filter is set to CMDC.
 *                  DP_API_STATUS_NOT_OK - if failed to create system string handle
 *                                          or set the filter.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_SetProfileIdFilter(
                                        UBYTE                   *profile_id,
                                        CMDC_API_Request_Handle request_handle,
                                        SYSTEMLANG_ISO639       lang_hndl
                                        )
{
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEMSTRING_Handle     profile_id_handle = SYSTEMSTRING_NULL_HANDLE;
    CMDC_API_Filter_Info_t  filter_param;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    ret_status = DBO_CMDC_CreateSystemStringFromString(profile_id,
                                                       lang_hndl,
                                                       &profile_id_handle);
    if(DP_API_STATUS_OK == ret_status)
    {
        filter_param.filter_param_id = CMDC_API_FILTER_S_PROFILE_ID;
        filter_param.num_of_values = 1U;
        filter_param.value.str_handle = &profile_id_handle;

        cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                                1U,
                                                &filter_param);
        if(CMDC_API_STATUS_OK == cmdc_status)
        {
            DBO_CMDC_LOG_INFO1(("profile_id = %s filter set with CMDC",
                                profile_id));
        }
        else
        {
            ret_status = DP_API_STATUS_NOT_OK;
            DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed, "
                                "for profileId filter, status = 0x%X",
                                cmdc_status));
        }

        SYSTEMSTRING_Destroy(profile_id_handle);
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("DBO_CMDC_CreateSystemStringFromString failed, "
                            "for profileId filter, status = 0x%X",
                            ret_status));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetCollapsingLocatorFilter
 *  Description   : This function will create collapse id system string and set
 *                  with CMDC Client as filter.
 *  Parameters    : collapsed_id[IN] - Collapse ID string.
 *                  request_handle[IN] - Handle of CMDC request.
 *                  lang_hndl[IN] -      Handle to system lang.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if collapse id filter is set to CMDC.
 *                  DP_API_STATUS_NOT_OK - if failed to create system string handle
 *                                         or set the filter.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_SetCollapsingLocatorFilter(
                                        UBYTE                   *collapsed_id,
                                        CMDC_API_Request_Handle request_handle,
                                        SYSTEMLANG_ISO639       lang_hndl
                                        )
{
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEMSTRING_Handle     collapsed_loc_hndl = SYSTEMSTRING_NULL_HANDLE;
    CMDC_API_Filter_Info_t  filter_param;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    ret_status = DBO_CMDC_CreateSystemStringFromString(collapsed_id,
                                                       lang_hndl,
                                                       &collapsed_loc_hndl);
    if(DP_API_STATUS_OK == ret_status)
    {
        filter_param.filter_param_id = CMDC_API_FILTER_S_COLLAPSING_LOCATOR;
        filter_param.num_of_values = 1U;
        filter_param.value.str_handle = &collapsed_loc_hndl;

        cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                                1U,
                                                &filter_param);
        if(CMDC_API_STATUS_OK == cmdc_status)
        {
            DBO_CMDC_LOG_INFO1(("collapsing_loc = %s filter set with CMDC",
                                collapsed_id));
        }
        else
        {
            ret_status = DP_API_STATUS_NOT_OK;
            DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed, "
                                "for collapsing locator filter, status = 0x%X",
                                cmdc_status));
        }

        SYSTEMSTRING_Destroy(collapsed_loc_hndl);
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("DBO_CMDC_CreateSystemStringFromString failed, "
                            "for collapsing locator filter, status = 0x%X",
                            ret_status));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetCharJumpFilter
 *  Description   : This function will create Jump char system string and set
 *                  with CMDC Client as filter.
 *  Parameters    : start_string[IN] - Jump Char string.
 *                  request_handle[IN] - Handle of CMDC request.
 *                  lang_hndl[IN] -      Handle to system lang.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if jump char filter is set to CMDC.
 *                  DP_API_STATUS_NOT_OK - if failed to create system string handle
 *                                         or set the filter.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_SetCharJumpFilter(
                                        UBYTE                   *start_string,
                                        CMDC_API_Request_Handle request_handle,
                                        SYSTEMLANG_ISO639       lang_hndl
                                        )
{
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEMSTRING_Handle     jump_str_hndl = SYSTEMSTRING_NULL_HANDLE;
    CMDC_API_Filter_Info_t  filter_param;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    ret_status = DBO_CMDC_CreateSystemStringFromString(start_string,
                                                       lang_hndl,
                                                       &jump_str_hndl);
    if(DP_API_STATUS_OK == ret_status)
    {
        filter_param.filter_param_id = CMDC_API_FILTER_S_JUMP;
        filter_param.num_of_values = 1U;
        filter_param.value.str_handle = &jump_str_hndl;

        cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                                1U,
                                                &filter_param);
        if(CMDC_API_STATUS_OK == cmdc_status)
        {
            DBO_CMDC_LOG_INFO1(("jump = %s filter set with CMDC",
                                start_string));
        }
        else
        {
            ret_status = DP_API_STATUS_NOT_OK;
            DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed, "
                                "for jump filter, status = 0x%X",
                                cmdc_status));
        }

        SYSTEMSTRING_Destroy(jump_str_hndl);
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("DBO_CMDC_CreateSystemStringFromString failed, "
                            "for jump filter, status = 0x%X",
                            ret_status));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetBroadcasterFilter
 *  Description   : This function will create Broadcaster system string and set
 *                  with CMDC Client as filter.
 *  Parameters    : broadcaster_name[IN] - Broadcaster name string.
 *                  request_handle[IN] - Handle of CMDC request.
 *                  lang_hndl[IN] -      Handle to system lang.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if broadcaster filter is set to CMDC.
 *                  DP_API_STATUS_NOT_OK - if failed to create system string handle
 *                                         or set the filter.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_SetBroadcasterFilter(
                                        UBYTE                   *broadcaster_name,
                                        CMDC_API_Request_Handle request_handle,
                                        SYSTEMLANG_ISO639       lang_hndl
                                        )
{
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEMSTRING_Handle     broadcaster_name_hndl = SYSTEMSTRING_NULL_HANDLE;
    CMDC_API_Filter_Info_t  filter_param;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    ret_status = DBO_CMDC_CreateSystemStringFromString(broadcaster_name,
                                                       lang_hndl,
                                                       &broadcaster_name_hndl);
    if(DP_API_STATUS_OK == ret_status)
    {
        filter_param.filter_param_id = CMDC_API_FILTER_S_BROADCASTER;
        filter_param.num_of_values = 1U;
        filter_param.value.str_handle = &broadcaster_name_hndl;

        cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                                1U,
                                                &filter_param);
        if(CMDC_API_STATUS_OK == cmdc_status)
        {
            DBO_CMDC_LOG_INFO1(("broadcaster = %s filter set with CMDC",
                                broadcaster_name));
        }
        else
        {
            ret_status = DP_API_STATUS_NOT_OK;
            DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed "
                                "for broadcaster filter, status = 0x%X",
                                cmdc_status));
        }

        SYSTEMSTRING_Destroy(broadcaster_name_hndl);
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("DBO_CMDC_CreateSystemStringFromString failed "
                            "for broadcaster filter, status = 0x%X",
                            ret_status));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetCatalogueIdFilter
 *  Description   : This function will create catalogue ID system string and set
 *                  with CMDC Client as filter.
 *  Parameters    : catalogue_id[IN] - Catalogue ID.
 *                  request_handle[IN] - Handle of CMDC request.
 *                  lang_hndl[IN] -      Handle to system lang.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if catalogue ID filter is set to CMDC.
 *                  DP_API_STATUS_NOT_OK - if failed to create system string handle
 *                                         or set the filter.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_SetCatalogueIdFilter(
                                        ULONG                   catalogue_id,
                                        CMDC_API_Request_Handle request_handle,
                                        SYSTEMLANG_ISO639       lang_hndl
                                        )
{
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEMSTRING_Handle     catalogue_hndl = SYSTEMSTRING_NULL_HANDLE;
    CMDC_API_Filter_Info_t  filter_param;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    ret_status = DBO_CMDC_CreateSystemStringFromInteger(catalogue_id,
                                                        lang_hndl,
                                                        &catalogue_hndl);
    if(DP_API_STATUS_OK == ret_status)
    {
        filter_param.filter_param_id = CMDC_API_FILTER_S_CATALOGUE_ID;
        filter_param.num_of_values = 1U;
        filter_param.value.str_handle =&catalogue_hndl;

        cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                                1U,
                                                &filter_param);
        if(CMDC_API_STATUS_OK == cmdc_status)
        {
            DBO_CMDC_LOG_INFO1(("catalogue_id = %d filter set with CMDC",
                                catalogue_id));
        }
        else
        {
            ret_status = DP_API_STATUS_NOT_OK;
            DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed, "
                                "for catalogue_id filter, status = 0x%X",
                                cmdc_status));
        }

        SYSTEMSTRING_Destroy(catalogue_hndl);
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("DBO_CMDC_CreateSystemStringFromInteger failed, "
                            "for catalogue_id filter, status = 0x%X",
                            ret_status));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetClassificationIdFilter
 *  Description   : This function will create classification ID system locator and
 *                  set with CMDC Client as filter.
 *  Parameters    : classif_id[IN] - Classification ID.
 *                  request_handle[IN] - Handle of CMDC request.
 *
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if classification ID filter is set to CMDC.
 *                  DP_API_STATUS_NOT_OK - if failed to create system loc handle
 *                                         or set the filter.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_SetClassificationIdFilter(
                                        ULONG                   classif_id,
                                        CMDC_API_Request_Handle request_handle
                                        )
{
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEMLOCATOR_Handle    classif_id_hndl = SYSTEMLOCATOR_NULL_HANDLE;
    CMDC_API_Filter_Info_t  filter_param;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    ret_status = DBO_CMDC_CreateGenericLocatorFromInteger(classif_id,
                                                          &classif_id_hndl);
    if(DP_API_STATUS_OK == ret_status)
    {
        filter_param.filter_param_id = CMDC_API_FILTER_SYSLOC_CLASSIFICATION_ID;
        filter_param.num_of_values = 1U;
        filter_param.value.sysloc_handle = &classif_id_hndl;

        cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                                1U,
                                                &filter_param);
        if(CMDC_API_STATUS_OK == cmdc_status)
        {
            DBO_CMDC_LOG_INFO1(("classification_id = %d filter set with CMDC",
                                classif_id));
        }
        else
        {
            ret_status = DP_API_STATUS_NOT_OK;
            DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed, "
                                "for classification_id filter, status = 0x%X",
                                cmdc_status));
        }

        SYSTEMLOCATOR_Delete(classif_id_hndl);
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("DBO_CMDC_CreateGenericLocatorFromInteger failed "
                            "for classificationId filter, status = 0x%X",
                            cmdc_status));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetBroadcastStartTimeFilter
 *  Description   : This function will set Broadcast start date time with CMDC
 *                  Client as filter.
 *  Parameters    : start_time[IN] - Broadcast start date time.
 *                  request_handle[IN] - Handle of CMDC request.
 *
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if bcast start time filter is set to CMDC.
 *                  DP_API_STATUS_NOT_OK - if failed to set the filter.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_SetBroadcastStartTimeFilter(
                                        ULONG                   start_time,
                                        CMDC_API_Request_Handle request_handle
                                        )
{
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Filter_Info_t  filter_param;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    filter_param.filter_param_id = CMDC_API_FILTER_SYSTIME_BROADCAST_START_DATE_TIME;
    filter_param.num_of_values = 1U;
    filter_param.value.time_value = (SYSTEMTIME_TIMEDATE *)&start_time;

    cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                            1U,
                                            &filter_param);
    if(CMDC_API_STATUS_OK == cmdc_status)
    {
        ret_status = DP_API_STATUS_OK;
        DBO_CMDC_LOG_INFO1(("broadcast_start_time = %d filter set with CMDC",
                            start_time));
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed, "
                            "for broadcast_start_time filter, status = 0x%X",
                            cmdc_status));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}



/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetBroadcastEndTimeFilter
 *  Description   : This function will set Broadcast end date time with CMDC
 *                  Client as filter.
 *  Parameters    : end_time[IN] - Broadcast end date time.
 *                  request_handle[IN] - Handle of CMDC request.
 *
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if bcast enf time filter is set to CMDC.
 *                  DP_API_STATUS_NOT_OK - if failed to set the filter.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_SetBroadcastEndTimeFilter(
                                        ULONG                   end_time,
                                        CMDC_API_Request_Handle request_handle
                                        )
{
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Filter_Info_t  filter_param;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    filter_param.filter_param_id = CMDC_API_FILTER_SYSTIME_BROADCAST_END_DATE_TIME;
    filter_param.num_of_values = 1U;
    filter_param.value.time_value = (SYSTEMTIME_TIMEDATE *)&end_time;

    cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                            1U,
                                            &filter_param);
    if(CMDC_API_STATUS_OK == cmdc_status)
    {
        ret_status = DP_API_STATUS_OK;
        DBO_CMDC_LOG_INFO1(("broadcast_end_time = %d filter set with CMDC",
                            end_time));
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed, "
                            "for broadcast_end_time filter, status = 0x%X",
                            cmdc_status));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetGenreSubGenreFilter
 *  Description   : This function will create Genre Subgenre system string and
 *                  set with CMDC Client as filter.
 *  Parameters    : filter[IN] - Reference to Global Search filter structure.
 *                  request_handle[IN] - Handle of CMDC request.
 *                  lang_hndl[IN] -      Handle to system lang.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if Genre Subgenre filter is set to CMDC.
 *                  DP_API_STATUS_NOT_OK - if failed to create system string handle
 *                                         or set the filter.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_SetGenreSubGenreFilter(
                                        GLOBAL_SEARCH_FILTER    *filter,
                                        CMDC_API_Request_Handle request_handle,
                                        SYSTEMLANG_ISO639       lang_hndl
                                        )
{
    UBYTE                   genre_str[DBO_CMDC_MAX_NUM_GENRE_SUBGENRE_CHAR] = {0};
    ULONG                   num_of_bytes = 0U;
    SYSTEM_STATUS           ret_status = DP_API_STATUS_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEMSTRING_Handle     genre_str_hndl = SYSTEMSTRING_NULL_HANDLE;
    CMDC_API_Filter_Info_t  filter_param;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    if(IS_FILTER_SET(filter->filter_mask_hi,
                     filter->filter_mask_lo,
                     FILTER_MASK_MAIN_CATEGORY))
    {
        num_of_bytes = snprintf((char *)genre_str,
                                DBO_CMDC_MAX_NUM_GENRE_SUBGENRE_CHAR,
                                "%X",
                                filter->genre);

        if(IS_FILTER_SET(filter->filter_mask_hi,
                         filter->filter_mask_lo,
                         FILTER_MASK_SUB_CATEGORY))
        {
            genre_str[num_of_bytes++] = '~';
            num_of_bytes += snprintf((char *)(genre_str + num_of_bytes),
                                     (DBO_CMDC_MAX_NUM_GENRE_SUBGENRE_CHAR - num_of_bytes),
                                     "%X",
                                     filter->sub_genre);
        }
        genre_str[num_of_bytes] = '\0';

        ret_status = DBO_CMDC_CreateSystemStringFromString(genre_str,
                                                           lang_hndl,
                                                           &genre_str_hndl);
        if(DP_API_STATUS_OK == ret_status)
        {
            filter_param.filter_param_id = CMDC_API_FILTER_S_GENRE;
            filter_param.num_of_values = 1U;
            filter_param.value.str_handle = &genre_str_hndl;

            cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                                    1U,
                                                    &filter_param);
            if(CMDC_API_STATUS_OK == cmdc_status)
            {
                DBO_CMDC_LOG_INFO1(("genre = %s filter set with CMDC",
                                    genre_str));
            }
            else
            {
                ret_status = DP_API_STATUS_NOT_OK;
                DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed, for "
                                    "genre-subgenre filter, status = 0x%X",
                                    cmdc_status));
            }

            SYSTEMSTRING_Destroy(genre_str_hndl);
        }
        else
        {
            DBO_CMDC_LOG_ERROR(("DBO_CMDC_CreateSystemStringFromString failed, "
                                "for genre-subgenre filter, status = 0x%X",
                                ret_status));
        }
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetParentalRatingFilter
 *  Description   : This function will calculate average parental rating from
 *                  minimum and maximum parental ratings and set with CMDC Client
 *                  as filter.
 *  Parameters    : filter_mask_hi[IN] - Upper 32bits of filter_mask.
 *                  filter_mask_low[IN] - Lower 32bits of filter_mask.
 *                  parental_rating_max[IN] - Maximum parental rating value.
 *                  parental_rating_min[IN] - Minimum parental rating value.
 *                  request_handle[IN] - Handle of CMDC request.
 *
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if Parental rating filter is set to CMDC.
 *                  DP_API_STATUS_NOT_OK - if failed to set the filter.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_SetParentalRatingFilter(
                                    ULONG                   filter_mask_hi,
                                    ULONG                   filter_mask_low,
                                    UBYTE                   parental_rating_max,
                                    UBYTE                   parental_rating_min,
                                    CMDC_API_Request_Handle request_handle
                                   )
{
    UBYTE                   rating_max = 0xFF;
    UBYTE                   rating_min = 0xFF;
    uint32_t                rating_avg = 0xFF;
    SYSTEM_STATUS           ret_status = DP_API_STATUS_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Filter_Info_t  filter_param;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    if(IS_FILTER_SET(filter_mask_hi,
                     filter_mask_low,
                     FILTER_MASK_MAX_PARENTAL_RATING))
    {
        rating_max = parental_rating_max;
        DBO_CMDC_LOG_INFO1(("max-parental-rating filter set, value = %d",
                            rating_max));
    }

    if(IS_FILTER_SET(filter_mask_hi,
                     filter_mask_low,
                     FILTER_MASK_MIN_PARENTAL_RATING))
    {
        rating_min = parental_rating_min;
        DBO_CMDC_LOG_INFO1(("min-parental-rating filter set, value = %d",
                            rating_min));
    }

    if(0xFF != rating_max)
    {
        rating_avg = (uint32_t)((0xFF != rating_min) ?
                             ((rating_max + rating_min) / 2) :
                             (rating_max));
    }
    else
    {
        rating_avg = (uint32_t)((0xFF != rating_min) ?
                             (rating_min) :
                             (0xFF));
    }

    DBO_CMDC_LOG_INFO1(("avg-parental-rating value = %d", rating_avg));

    if(0xFF != rating_avg)
    {
        filter_param.filter_param_id = CMDC_API_FILTER_I_PARENTAL_RATING;
        filter_param.num_of_values = 1U;
        filter_param.value.int_value = &rating_avg;

        cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                                1U,
                                                &filter_param);
        if(CMDC_API_STATUS_OK == cmdc_status)
        {
            DBO_CMDC_LOG_INFO1(("parental-rating = %d filter set with CMDC",
                                rating_avg));
        }
        else
        {
            ret_status = DP_API_STATUS_NOT_OK;
            DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed, for "
                                "parental rating filter, status = 0x%X",
                                cmdc_status));
        }
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetStarRatingFilter
 *  Description   : This function will calculate average star rating from
 *                  minimum and maximum star ratings and set with CMDC Client
 *                  as filter.
 *  Parameters    : filter_mask_hi[IN] - Upper 32bits of filter_mask.
 *                  filter_mask_low[IN] - Lower 32bits of filter_mask.
 *                  star_rating_max[IN] - Maximum star rating value.
 *                  star_rating_min[IN] - Minimum star rating value.
 *                  request_handle[IN] - Handle of CMDC request.
 *
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if star rating filter is set to CMDC.
 *                  DP_API_STATUS_NOT_OK - if failed to set the filter.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_SetStarRatingFilter(
                                        ULONG                   filter_mask_hi,
                                        ULONG                   filter_mask_low,
                                        UBYTE                   star_rating_max,
                                        UBYTE                   star_rating_min,
                                        CMDC_API_Request_Handle request_handle
                                       )
{
    UBYTE                   rating_max = 0xFF;
    UBYTE                   rating_min = 0xFF;
    uint32_t                rating_avg = 0xFF;
    SYSTEM_STATUS           ret_status = DP_API_STATUS_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Filter_Info_t  filter_param;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    if(IS_FILTER_SET(filter_mask_hi,
                     filter_mask_low,
                     FILTER_MASK_MAX_STAR_RATING))
    {
        rating_max = star_rating_max;
        DBO_CMDC_LOG_INFO1(("max-star-rating filter set, value = %d",
                            rating_max));
    }

    if(IS_FILTER_SET(filter_mask_hi,
                     filter_mask_low,
                     FILTER_MASK_MIN_STAR_RATING))
    {
        rating_min = star_rating_min;
        DBO_CMDC_LOG_INFO1(("min-star-rating filter set, value = %d",
                            rating_min));
    }

    if(0xFF != rating_max)
    {
        rating_avg = (uint32_t)((0xFF != rating_min) ?
                             ((rating_max + rating_min) / 2) :
                             (rating_max));
    }
    else
    {
        rating_avg = (uint32_t)((0xFF != rating_min) ?
                             (rating_min) :
                             (0xFF));
    }

    DBO_CMDC_LOG_INFO1(("avg-star-rating value = %d", rating_avg));

    if(0xFF != rating_avg)
    {
        filter_param.filter_param_id = CMDC_API_FILTER_I_STAR_RATING;
        filter_param.num_of_values = 1U;
        filter_param.value.int_value = &rating_avg;

        cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                                1U,
                                                &filter_param);
        if(CMDC_API_STATUS_OK == cmdc_status)
        {
            DBO_CMDC_LOG_INFO1(("star-rating = %d filter set with CMDC",
                                rating_avg));
        }
        else
        {
            ret_status = DP_API_STATUS_NOT_OK;
            DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed, for "
                                "star rating filter, status = 0x%X",
                                cmdc_status));
        }
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetSearchStringFilters
 *  Description   : This function will create search system string, map search
 *                  fields to CMDC search field types and set with CMDC Client
 *                  as filter.
 *  Parameters    : search_string[IN] - Search string.
 *                  search_field[IN] - Search string field.
 *                  match_criteria[IN] - Search matching criteria.
 *                  request_handle[IN] - Handle of CMDC request.
 *                  lang_hndl[IN] -      Handle to system lang.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if search string filter is set to CMDC.
 *                  DP_API_STATUS_NOT_OK - if failed to create system string handle
 *                                         or set the filter.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_SetSearchStringFilters(
                                        UBYTE                   *search_string,
                                        ULONG                   search_field,
                                        ULONG                   match_criteria,
                                        CMDC_API_Request_Handle request_handle,
                                        SYSTEMLANG_ISO639       lang_hndl
                                        )
{
    ULONG                   num_of_filters = 0U;
    ULONG                   cmdc_search_field = CMDC_API_PB_CONTENT_SEARCH_UNDEF;
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEMSTRING_Handle     search_string_hndl = SYSTEMSTRING_NULL_HANDLE;
    CMDC_API_Filter_Info_t  filter_param[3];

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    /* search field */
    if(IS_BIT_SET(search_field,
                  SEARCH_FIELD_ALL))
    {
        cmdc_search_field = CMDC_API_PB_CONTENT_SEARCH_ALL;
    }
    else
    {
        if(IS_BIT_SET(search_field,
                      SEARCH_FIELD_DESCRIPTION))
        {
            cmdc_search_field |= CMDC_API_PB_CONTENT_SEARCH_SYNOPSIS;
        }

        if(IS_BIT_SET(search_field, SEARCH_FIELD_PERSON_FAMILY_NAME) ||
           IS_BIT_SET(search_field, SEARCH_FIELD_PERSON_GIVEN_NAME) ||
           IS_BIT_SET(search_field, SEARCH_FIELD_PERSON_TITLE) ||
           IS_BIT_SET(search_field, SEARCH_FIELD_TITLE))
        {
            cmdc_search_field |= CMDC_API_PB_CONTENT_SEARCH_TITLE;
        }

        if(IS_BIT_SET(search_field, SEARCH_FIELD_CHARACTER_CREDIT) ||
           IS_BIT_SET(search_field, SEARCH_FIELD_ORGANISATION_CREDIT))
        {
            cmdc_search_field |= CMDC_API_PB_CONTENT_SEARCH_CAST;
        }

        if(IS_BIT_SET(search_field, SEARCH_FIELD_KEYWORDS))
        {
            cmdc_search_field |= CMDC_API_PB_CONTENT_SEARCH_KEYWORD;
        }
    }

    filter_param[num_of_filters].filter_param_id = CMDC_API_FILTER_I_SEARCH_FIELD_TYPE;
    filter_param[num_of_filters].num_of_values = 1U;
    filter_param[num_of_filters].value.int_value = (uint32_t *)&cmdc_search_field;
    ++num_of_filters;

    if(CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_UNDEF != match_criteria)
    {
        filter_param[num_of_filters].filter_param_id = CMDC_API_FILTER_I_SEARCH_PREFIX_MATCH_TYPE;
        filter_param[num_of_filters].num_of_values = 1U;
        filter_param[num_of_filters].value.int_value = (uint32_t *)&match_criteria;
        ++num_of_filters;
    }

    /* PROBABLE BUG: check whether we are allowing NULL string search now */
    ret_status = DBO_CMDC_CreateSystemStringFromString(search_string,
                                                       lang_hndl,
                                                       &search_string_hndl);
    if(DP_API_STATUS_OK == ret_status)
    {
        filter_param[num_of_filters].filter_param_id = CMDC_API_FILTER_S_SEARCH_STRING;
        filter_param[num_of_filters].num_of_values = 1U;
        filter_param[num_of_filters].value.str_handle = &search_string_hndl;
        ++num_of_filters;

        cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                                (uint32_t)num_of_filters,
                                                filter_param);
        if(CMDC_API_STATUS_OK == cmdc_status)
        {
            DBO_CMDC_LOG_INFO1(("search string filters are set with CMDC, "
                                "search_field = 0x%X, search_string = %s, "
                                "prefix_match = anyword",
                                search_field, search_string));
        }
        else
        {
            ret_status = DP_API_STATUS_NOT_OK;
            DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed for "
                                "search string filters, status = 0x%X",
                                cmdc_status));
        }

        SYSTEMSTRING_Destroy(search_string_hndl);
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("DBO_CMDC_CreateSystemStringFromString failed, "
                            "while setting search string filters, status = 0x%X",
                            ret_status));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetCriteriaFlagFilters
 *  Description   : This function will map criteria flags to CMDC filters and
 *                  set with CMDC Client.
 *  Parameters    : criteria_flag[IN] - Masked Criteria flags.
 *                  request_handle[IN] - Handle of CMDC request.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if criteria flag filters is set to CMDC.
 *                  DP_API_STATUS_NOT_OK - if failed to set the filter.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_SetCriteriaFlagFilters(
                                        ULONG                   criteria_flag,
                                        CMDC_API_Request_Handle request_handle
                                        )
{
    ULONG                   num_of_filters = 0U;
    ULONG                   video_flag = CMDC_API_PB_CONTENT_VIDEO_FORMAT_UNDEF;
    SYSTEM_STATUS           ret_status = DP_API_STATUS_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Boolean_Type_t catchup_available_flag = CMDC_API_BOOLEAN_UNDEF;
    CMDC_API_Boolean_Type_t catchup_flag = CMDC_API_BOOLEAN_UNDEF;
    CMDC_API_Boolean_Type_t adult_flag = CMDC_API_BOOLEAN_UNDEF;
    CMDC_API_Filter_Info_t  filter_param[4];

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();
    /* catch-up flag */
    if(IS_BIT_SET(criteria_flag,
                  GSA_SEARCH_CRITERIA_FLAG_CATCHUP_TV_CONTENT))
    {
        catchup_flag = CMDC_API_BOOLEAN_TRUE;
        filter_param[num_of_filters].filter_param_id = CMDC_API_FILTER_B_CATCH_UP;
        filter_param[num_of_filters].num_of_values = 1U;
        filter_param[num_of_filters].value.bool_value = &catchup_flag;
        ++num_of_filters;
    }

    /* catch-up available flag */
    if(IS_BIT_SET(criteria_flag,
                  GSA_SEARCH_CRITERIA_FLAG_CATCHUP_AVAILABLE_TV_CONTENT))
    {
        catchup_available_flag = CMDC_API_BOOLEAN_TRUE;
        filter_param[num_of_filters].filter_param_id = CMDC_API_FILTER_B_CATCHUP_AVAILABALE;
        filter_param[num_of_filters].num_of_values = 1U;
        filter_param[num_of_filters].value.bool_value = &catchup_available_flag;
        ++num_of_filters;
    }

    /* Adult filter */
    if(IS_BIT_SET(criteria_flag,
                  GSA_SEARCH_CRITERIA_FLAG_ADULT))
    {
        adult_flag = CMDC_API_BOOLEAN_TRUE;
        filter_param[num_of_filters].filter_param_id = CMDC_API_FILTER_B_ADULT;
        filter_param[num_of_filters].num_of_values = 1U;
        filter_param[num_of_filters].value.bool_value = &adult_flag;
        ++num_of_filters;
    }

    /* video format filter */
    if(IS_BIT_SET(criteria_flag,
                  GSA_SEARCH_CRITERIA_FLAG_HD_EVENT))
    {
        video_flag |= CMDC_API_PB_CONTENT_VIDEO_FORMAT_HD;
    }

    if(IS_BIT_SET(criteria_flag,
                  GSA_SEARCH_CRITERIA_FLAG_SD_EVENT))
    {
        video_flag |= CMDC_API_PB_CONTENT_VIDEO_FORMAT_SD;
    }

    if(IS_BIT_SET(criteria_flag,
                  GSA_SEARCH_CRITERIA_FLAG_3D_EVENT))
    {
        video_flag |= CMDC_API_PB_CONTENT_VIDEO_FORMAT_3D;
    }

    if(IS_BIT_SET(criteria_flag,
                  GSA_SEARCH_CRITERIA_FLAG_UHD_4K_EVENT))
    {
        video_flag |= CMDC_API_PB_CONTENT_VIDEO_FORMAT_UHD_4K;
    }

    if(CMDC_API_PB_CONTENT_VIDEO_FORMAT_UNDEF!= video_flag)
    {
        filter_param[num_of_filters].filter_param_id = CMDC_API_FILTER_I_VIDEO_FORMAT;
        filter_param[num_of_filters].num_of_values = 1U;
        filter_param[num_of_filters].value.int_value = (uint32_t *)&video_flag;
        ++num_of_filters;
    }
    if(0U != num_of_filters)
    {
        cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                                (uint32_t)num_of_filters,
                                                filter_param);
        if(CMDC_API_STATUS_OK == cmdc_status)
        {
            DBO_CMDC_LOG_INFO1(("criteria flag filters are set with CMDC, "
                                "catchup = %d, adult = %d, video_flag = %d",
                                catchup_flag, adult_flag, video_flag));
        }
        else
        {
            ret_status = DP_API_STATUS_NOT_OK;
            DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed, for "
                                "criteria flags filters, status = 0x%X",
                                cmdc_status));
        }
    }
    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetSourceFilter
 *  Description   : This function will map DBO content types to CMDC sources and
 *                  set with CMDC Client as Source filter.
 *  Parameters    : content_type[IN] - Masked content types.
 *                  request_handle[IN] - Handle of CMDC request.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if source filter is set to CMDC.
 *                  DP_API_STATUS_NOT_OK - if failed to set the filter.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_SetSourceFilter(
                                        DBO_CONTENT_TYPE         content_type,
                                        CMDC_API_Request_Handle request_handle
                                        )
{
    ULONG                   sources[3] = {0U};
    ULONG                   num_of_sources = 0U;
    SYSTEM_STATUS           ret_status = DP_API_STATUS_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Filter_Info_t  filter_param;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    if(DBO_CONTENT_TYPE_UNDEF != content_type)
    {
        if(IS_BIT_SET(content_type, DBO_CONTENT_TYPE_CMDC_VOD))
        {
            sources[num_of_sources++] = CMDC_API_PB_CONTENT_SOURCE_VOD;
        }

        if(IS_BIT_SET(content_type, DBO_CONTENT_TYPE_CMDC_LTV))
        {
            sources[num_of_sources++] = CMDC_API_PB_CONTENT_SOURCE_LTV;
        }

        if(IS_BIT_SET(content_type, DBO_CONTENT_TYPE_CMDC_GROUP))
        {
            sources[num_of_sources++] = CMDC_API_PB_CONTENT_SOURCE_GROUP;
        }

        if(0U != num_of_sources)
        {
            filter_param.filter_param_id = CMDC_API_FILTER_I_SOURCE;
            filter_param.num_of_values = num_of_sources;
            filter_param.value.int_value = (uint32_t *)sources;

            cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                                    1U,
                                                    &filter_param);
            if(CMDC_API_STATUS_OK == cmdc_status)
            {
                DBO_CMDC_LOG_INFO1(("source filter is set with CMDC, "
                                    "num_of_sources = %d", num_of_sources));
            }
            else
            {
                ret_status = DP_API_STATUS_NOT_OK;
                DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed for "
                                    "source flags filter, status = 0x%X",
                                    cmdc_status));
            }
        }
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetCollapseFilter
 *  Description   : This function will set collapse filter with CMDC Client.
 *  Parameters    : collapse_enabled[IN] - Collapse Boolean flag.
 *                  request_handle[IN] - Handle of CMDC request.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if collapse filter is set to CMDC.
 *                  DP_API_STATUS_NOT_OK - if failed to set the filter.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_SetCollapseFilter(
                                        BOOLEAN                 collapse_enabled,
                                        CMDC_API_Request_Handle request_handle
                                        )
{
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Filter_Info_t  filter_param;
    CMDC_API_Boolean_Type_t bool_filter_value = CMDC_API_BOOLEAN_UNDEF;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    bool_filter_value = ((TRUE == collapse_enabled) ?
                         CMDC_API_BOOLEAN_TRUE :
                         CMDC_API_BOOLEAN_FALSE);

    filter_param.filter_param_id = CMDC_API_FILTER_B_COLLAPSE;
    filter_param.num_of_values = 1U;
    filter_param.value.bool_value = &bool_filter_value;

    cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                            1U,
                                            &filter_param);
    if(CMDC_API_STATUS_OK == cmdc_status)
    {
        ret_status = DP_API_STATUS_OK;
        DBO_CMDC_LOG_INFO1(("collapse filter is set with CMDC, "
                            "collapse = %d", collapse_enabled));
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed for "
                            "collapse filter, status = 0x%X",
                            cmdc_status));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetCountFilter
 *  Description   : This function sets the count filter with CMDC-C.
 *                  Based on request-type and number of results interested by
 *                  application this function decides number of results to
 *                  request from server.
 *
 *  Parameters    : filter[IN] - Reference to Global Search filter structure.
 *                  request_handle[IN] - Handle of CMDC request.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if count filter is not required or
 *                  if it is required and set to CMDC-
C.
 *                  DP_API_STATUS_NOT_OK - if failed to set the filter.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_SetCountFilter(
                                        GLOBAL_SEARCH_FILTER    *filter,
                                        CMDC_API_Request_Handle request_handle
                                        )
{
    bool                    count_filter_required = false;
    uint32_t                max_cap_on_total_results = 0U;
    uint32_t                max_results_per_one_query = 0U;
    uint32_t                effective_count = 0U;
    SYSTEM_STATUS           ret_status = DP_API_STATUS_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Filter_Info_t  filter_param;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    max_cap_on_total_results = filter->max_events;

    switch(filter->search_type)
    {
        case GSA_SEARCH_TYPE_NORMAL_SEARCH:
        {
            count_filter_required = true;
            max_results_per_one_query = DBO_PLUGIN_GET_CMDC_CACHE_PAGE_SIZE();
            break;
        }

        case GSA_SEARCH_TYPE_RECOMMENDATIONS_SEARCH:
        {
            count_filter_required = true;
            max_results_per_one_query = DBO_PLUGIN_GET_CMDC_MAX_NUM_OF_RECOMMENDATIONS();
            break;
        }

        /** For Grid-List, count means number of services to return.
         * Service Ids will be set as part of 'locator' filter setting.
         * So no need to explictly set the count parameter, server
         * returns contents for all services mentioned in serviceId list.
         */
        case GSA_SEARCH_TYPE_GRID_REQUEST:
        {
            count_filter_required = false;
            break;
        }
    }

    if(true == count_filter_required)
    {
        /** If application is interested in fewer search results than number
         * of results we can fetch in single-query, fetch fewer results only.
         * If application has asked for more search results, fetch whatever
         * we can afford to fetch in single query, but make use of pagination.
         */
        effective_count = ((max_cap_on_total_results < max_results_per_one_query) ?
                           (max_cap_on_total_results) :
                           (max_results_per_one_query)
                           );

        filter_param.filter_param_id = CMDC_API_FILTER_I_COUNT;
        filter_param.num_of_values = 1U;
        filter_param.value.int_value = &effective_count;

        cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                                1U,
                                                &filter_param);
        if(CMDC_API_STATUS_OK == cmdc_status)
        {
            DBO_CMDC_LOG_INFO1(("count = %d filter set with CMDC",
                                effective_count));
        }
        else
        {
            ret_status = DP_API_STATUS_NOT_OK;
            DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed "
                                "for count filter, status = 0x%X",
                                cmdc_status));
        }
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetDirectionFilter
 *  Description   : This function will map GSA direction filter values to CMDC
 *                  direction filter value and set with CMDC Client as filter.
 *
 *  Parameters    : filter[IN] - Reference to Global Search filter structure.
 *                  request_handle[IN] - Handle of CMDC request.
 *                  direction[OUT] - direction(forward/backward) in which request
 *                                   will be made to server.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if direction filter is set to CMDC.
 *                  DP_API_STATUS_NOT_OK - if failed to set the filter.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_SetDirectionFilter(
                                        GLOBAL_SEARCH_FILTER    *filter,
                                        CMDC_API_Request_Handle request_handle,
                                        CMDC_API_PB_Direction_t *direction
                                        )
{
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Filter_Info_t  filter_param;
    CMDC_API_PB_Direction_t temp_direction = CMDC_API_PB_FILTER_DIRECTION_FORWARD;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    if(IS_FILTER_SET(filter->filter_mask_hi,
                     filter->filter_mask_lo,
                     FILTER_MASK_SEARCH_DIRECTION))
    {
        if((GSA_JUMP_STRING_DIRECTION_BACKWARD_FIRST == filter->search_direction) ||
           (GSA_JUMP_STRING_DIRECTION_BACKWARD_LAST == filter->search_direction))
        {
            temp_direction = CMDC_API_PB_FILTER_DIRECTION_BACKWARD;
        }
    }

    filter_param.filter_param_id = CMDC_API_FILTER_I_DIRECTION;
    filter_param.num_of_values = 1U;
    filter_param.value.int_value = (uint32_t *)&temp_direction;

    cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                            1U,
                                            &filter_param);
    if(CMDC_API_STATUS_OK == cmdc_status)
    {
        *direction = temp_direction;
        ret_status = DP_API_STATUS_OK;
        DBO_CMDC_LOG_INFO1(("direction = %d filter set with CMDC",
                            temp_direction));
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed, for "
                            "direction filter, status = 0x%X",
                            cmdc_status));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*************************************************************************************************
 *
 *  Function Name : DBO_CMDC_SetServiceListFilter
 *  Description   : This function will extract CMDC service IDs from provided
 *                  content identifiers. If not found then it is fetched from service db with the help of  Service triplet,
*                   create the system locators and set with CMDC Client as filter.
 *
 *  Parameters    : filter[IN] - Reference to Global Search filter structure.
 *                  request_handle[IN] - Handle of CMDC request.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if service list filter is set to CMDC.
 *                  DP_API_STATUS_NOT_OK - if failed to extract CMDC service IDs,
 *                                         create sys locators and set the filter.
 *
 *****************************************************************************************************/
static SYSTEM_STATUS DBO_CMDC_SetServiceListFilter(
                                        GLOBAL_SEARCH_FILTER    *filter,
                                        CMDC_API_Request_Handle request_handle
                                        )
{
    ULONG                   num_of_services = 0U;
    USHORT                  service_mask = 1;
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEMLOCATOR_Handle    service_handles[DBS_CMDC_MAX_NO_OF_LOCATORS] = {0U};
    CMDC_API_Filter_Info_t  filter_param;
    LOCATOR *l_locator = filter->locator;
    ULONG num_of_loc = filter->no_of_loc;
    ULONG                   loop_idx = 0;
    CMDC_SERVICE_ID_LIST    cmdc_service_id_data;
    SERVICE_REF             service_triplet_list[DBS_CMDC_MAX_NO_OF_LOCATORS] = {{0}};
    ULONG                   num_of_ser_from_db = 0U;
    ULONG                   valid_services = 0U;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    DBO_CMDC_LOG_INFO1(("num_of_loc[%d] od_request_mask[0x%x]",
            filter->no_of_loc, filter->od_request_mask));

    if(filter->no_of_loc > DBS_CMDC_MAX_NO_OF_LOCATORS)
    {
        DBO_CMDC_LOG_ERROR(("DP_API_STATUS_INVALID_PARAMETER : filter->no_of_loc = %d", filter->no_of_loc));
        ret_status = DP_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        while (num_of_loc)
        {
            if ((GSA_SEARCH_TYPE_GRID_REQUEST != filter->search_type) ||
                (filter->od_request_mask & service_mask))
            {
                service_handles[num_of_services] = SYSTEMLOCATOR_NULL_HANDLE;

                /* Get CMDC Service ID and frame locators */
                ret_status = DBO_CMDC_GetCMDCServiceIdFromCU(l_locator->content_identifier,
                                                             &(service_handles[num_of_services]));
                if(DP_API_STATUS_OK != ret_status)
                {
                    DBO_CMDC_LOG_ERROR(("DBO_CMDC_GetCMDCServiceIdFromCU failed"));
                    memcpy(&(service_triplet_list[num_of_ser_from_db]), &(l_locator->loc.srv_ref), sizeof(SERVICE_REF));
                    ++num_of_ser_from_db;
                }
                else
                {
                    ++num_of_services;
                }
            }
            ++l_locator;
            --num_of_loc;

            if (GSA_SEARCH_TYPE_GRID_REQUEST == filter->search_type)
            {
                service_mask <<= 1;
            }
        }

        if(num_of_ser_from_db > 0)
        {
            for(loop_idx = 0; loop_idx < num_of_ser_from_db; loop_idx++)
            {
                cmdc_service_id_data.cmdc_service_list[loop_idx] =
                            (UBYTE *)DP_Malloc(DP_MAX_CMDC_SERVICE_ID_LENGTH + 1);
                if(cmdc_service_id_data.cmdc_service_list[loop_idx] != NULL)
                {
                    memset(cmdc_service_id_data.cmdc_service_list[loop_idx],
                           0x00,
                           DP_MAX_CMDC_SERVICE_ID_LENGTH + 1);
                }
                else
                {
                    DBO_CMDC_LOG_ERROR(("Memory Allocation failed for cmdc_service_id_data.cmdc_service_list[%d]", loop_idx));
                    ret_status = DP_API_STATUS_NO_MEMORY;
                    break;
                }
            }

            if(loop_idx == num_of_ser_from_db)
            {
                cmdc_service_id_data.no_of_services = num_of_ser_from_db;
                cmdc_service_id_data.index = 0;

                ret_status = DBS_DB_GetCMDCServiceIdList(num_of_ser_from_db, service_triplet_list, &(cmdc_service_id_data));
                if(DP_API_STATUS_OK != ret_status)
                {
                    DBO_CMDC_LOG_ERROR(("DBS_DB_GetCMDCServiceIdList failed"));
                }
                else
                {
                    for(loop_idx = 0; loop_idx < cmdc_service_id_data.index; loop_idx++, num_of_services++)
                    {
                        if(cmdc_service_id_data.cmdc_service_id_length[loop_idx] > 0)
                        {
                            valid_services++;
                        }
                        ret_status = DBO_CMDC_CreateGenericLocatorFromString(cmdc_service_id_data.cmdc_service_list[loop_idx],
                                                                                &(service_handles[num_of_services]));
                        if(DP_API_STATUS_OK != ret_status)
                        {
                            DBO_CMDC_LOG_ERROR(("DBO_CMDC_CreateGenericLocatorFromString failed"));
                            break;
                        }
                    }
                }
            }

            for(loop_idx = 0; loop_idx < num_of_ser_from_db ; loop_idx++)
            {
                if(cmdc_service_id_data.cmdc_service_list[loop_idx] != NULL)
                {
                    DP_Free(cmdc_service_id_data.cmdc_service_list[loop_idx]);
                }
                else
                {
                    break;
                }
            }
        }



        DBO_CMDC_LOG_INFO1(("num_of_services[%d]", num_of_services));

        if ((DP_API_STATUS_OK == ret_status) && (valid_services!=0))
        {
            filter_param.filter_param_id = CMDC_API_FILTER_SYSLOC_SERVICE_LIST;
            filter_param.num_of_values = num_of_services;
            filter_param.value.sysloc_handle = service_handles;

            cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                                    1U,
                                                    &filter_param);
            if(CMDC_API_STATUS_OK == cmdc_status)
            {
                DBO_CMDC_LOG_INFO1(("serviceList filters are set with CMDC"));
            }
            else
            {
                ret_status = DP_API_STATUS_NOT_OK;
                DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed, for "
                                    "serviceList filters, status = 0x%X",
                                    cmdc_status));
            }
        }
        else
        {
            /* None of services have valid cmdc service id
             * this request can NOT be made
             */
            ret_status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
        }

        /* free the locators created */
        while(num_of_services)
        {
            SYSTEMLOCATOR_Delete(service_handles[--num_of_services]);
        }
    }
    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetAudioLangFilter
 *  Description   : This function will create Audio system language handle and
 *                  set with CMDC Client as filter.
 *  Parameters    : audio_lang[IN] - Audio Language string.
 *                  request_handle[IN] - Handle of CMDC request.
 *
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if Audio lang filter is set to CMDC.
 *                  DP_API_STATUS_NOT_OK - if failed to create system lang handle
 *                                         or set the filter.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_SetAudioLangFilter(
                                        ISO639                  audio_lang,
                                        CMDC_API_Request_Handle request_handle
                                        )
{
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEM_STATUS           syslang_status = SYSTEMLANG_STATUS_INVALIDPARAM;
    SYSTEMLANG_ISO639       audio_lang_hndl = SYSTEMLANG_NONE;
    CMDC_API_Filter_Info_t  filter_param;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    syslang_status = SYSTEMLANG_MapIso639(audio_lang.lang,
                                          &audio_lang_hndl);
    if(SYSTEMLANG_STATUS_OK == syslang_status)
    {
        filter_param.filter_param_id = CMDC_API_FILTER_SYSLNG_AUDIO_LANGUAGE;
        filter_param.num_of_values = 1U;
        filter_param.value.syslang_handle = &audio_lang_hndl;

        cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                                1U,
                                                &filter_param);
        if(CMDC_API_STATUS_OK == cmdc_status)
        {
            ret_status = DP_API_STATUS_OK;
            DBO_CMDC_LOG_INFO1(("audio_lang filter is set with CMDC, "
                                "audio_lang = %c%c%c",
                                audio_lang.lang[0],
                                audio_lang.lang[1],
                                audio_lang.lang[2]));
        }
        else
        {
            DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed for "
                                "audio_lang filter, status = 0x%X",
                                cmdc_status));
        }
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("SYSTEMLANG_MapIso639 failed, status = 0x%X, "
                            "audio_lang passed = %c%c%c", syslang_status,
                            audio_lang.lang[0],
                            audio_lang.lang[1],
                            audio_lang.lang[2]));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetSubtitlesLangFilter
 *  Description   : This function will create subtitle system language handle and
 *                  set with CMDC Client as filter.
 *  Parameters    : subtitles_lang[IN] - subtitle Language string.
 *                  request_handle[IN] - Handle of CMDC request.
 *
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if subtitle lang filter is set to CMDC.
 *                  DP_API_STATUS_NOT_OK - if failed to create system lang handle
 *                                         or set the filter.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_SetSubtitlesLangFilter(
                                        ISO639                  subtitles_lang,
                                        CMDC_API_Request_Handle request_handle
                                        )
{
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEM_STATUS           syslang_status = SYSTEMLANG_STATUS_INVALIDPARAM;
    SYSTEMLANG_ISO639       subtitles_lang_hndl = SYSTEMLANG_NONE;
    CMDC_API_Filter_Info_t  filter_param;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    syslang_status = SYSTEMLANG_MapIso639(subtitles_lang.lang,
                                          &subtitles_lang_hndl);
    if(SYSTEMLANG_STATUS_OK == syslang_status)
    {
        filter_param.filter_param_id = CMDC_API_FILTER_SYSLNG_SUBTITLE_LANGUAGE;
        filter_param.num_of_values = 1U;
        filter_param.value.syslang_handle = &subtitles_lang_hndl;

        cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                                1U,
                                                &filter_param);
        if(CMDC_API_STATUS_OK == cmdc_status)
        {
            ret_status = DP_API_STATUS_OK;
            DBO_CMDC_LOG_INFO1(("subtitles_lang filter is set with CMDC, "
                                "subtitles_lang = %c%c%c",
                                subtitles_lang.lang[0],
                                subtitles_lang.lang[1],
                                subtitles_lang.lang[2]));
        }
        else
        {
            DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed for "
                                "subtitles_lang filter, status = 0x%X",
                                cmdc_status));
        }
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("SYSTEMLANG_MapIso639 failed, status = 0x%X, "
                            "subtitles_lang passed = %c%c%c", syslang_status,
                            subtitles_lang.lang[0],
                            subtitles_lang.lang[1],
                            subtitles_lang.lang[2]));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetAudioOrSubtitlesLangFilter
 *  Description   : This function will create audio or subtitle system language
 *                  handle and set with CMDC Client as filter.
 *  Parameters    : audio_or_subtitles_lang[IN] - subtitle Language string.
 *                  request_handle[IN] - Handle of CMDC request.
 *
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if audio or subtitle lang filter is set to CMDC.
 *                  DP_API_STATUS_NOT_OK - if failed to create system lang handle
 *                                         or set the filter.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_SetAudioOrSubtitlesLangFilter(
                                        ISO639                  audio_or_subtitles_lang,
                                        CMDC_API_Request_Handle request_handle
                                        )
{
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEM_STATUS           syslang_status = SYSTEMLANG_STATUS_INVALIDPARAM;
    SYSTEMLANG_ISO639       audio_or_subtitles_lang_hndl = SYSTEMLANG_NONE;
    CMDC_API_Filter_Info_t  filter_param;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    syslang_status = SYSTEMLANG_MapIso639(audio_or_subtitles_lang.lang,
                                          &audio_or_subtitles_lang_hndl);
    if(SYSTEMLANG_STATUS_OK == syslang_status)
    {
        filter_param.filter_param_id = CMDC_API_FILTER_SYSLNG_AUDIO_OR_SUBTITLE_LANGUAGE;
        filter_param.num_of_values = 1U;
        filter_param.value.syslang_handle = &audio_or_subtitles_lang_hndl;

        cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                                1U,
                                                &filter_param);
        if(CMDC_API_STATUS_OK == cmdc_status)
        {
            ret_status = DP_API_STATUS_OK;
            DBO_CMDC_LOG_INFO1(("audio_or_subtitles_lang filter is set with CMDC, "
                                "audio_or_subtitles_lang = %c%c%c",
                                audio_or_subtitles_lang.lang[0],
                                audio_or_subtitles_lang.lang[1],
                                audio_or_subtitles_lang.lang[2]));
        }
        else
        {
            DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed for "
                                "audio_or_subtitles_lang filter, status = 0x%X",
                                cmdc_status));
        }
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("SYSTEMLANG_MapIso639 failed, status = 0x%X, "
                            "subtitles_lang passed = %c%c%c", syslang_status,
                            audio_or_subtitles_lang.lang[0],
                            audio_or_subtitles_lang.lang[1],
                            audio_or_subtitles_lang.lang[2]));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetProductionYearStartFilter
 *  Description   : This function will set Production year start filter with CMDC
 *                  Client
 *  Parameters    : start_production_year[IN] - Production year start value.
 *                  request_handle[IN] - Handle of CMDC request.
 *
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if production year start filter is set to CMDC.
 *                  DP_API_STATUS_NOT_OK - if failed to set the filter.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_SetProductionYearStartFilter(
                                        ULONG                   start_production_year,
                                        CMDC_API_Request_Handle request_handle
                                        )
{
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Filter_Info_t  filter_param;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    filter_param.filter_param_id = CMDC_API_FILTER_I_PRODUCTION_YEAR_START;
    filter_param.num_of_values = 1U;
    filter_param.value.int_value = (uint32_t *)&start_production_year;

    cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                            1U,
                                            &filter_param);
    if(CMDC_API_STATUS_OK == cmdc_status)
    {
        ret_status = DP_API_STATUS_OK;
        DBO_CMDC_LOG_INFO1(("start_production_yearin filter is set with CMDC, "
                            "start_production_year = %d", start_production_year));
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed for "
                            "start_production_year filter, status = 0x%X",
                            cmdc_status));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetProductionYearStartFilter
 *  Description   : This function will set Production year end filter with CMDC
 *                  Client
 *  Parameters    : start_production_year[IN] - Production year end  value.
 *                  request_handle[IN] - Handle of CMDC request.
 *
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if production year end filter is set to CMDC.
 *                  DP_API_STATUS_NOT_OK - if failed to set the filter.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_SetProductionYearEndFilter(
                                        ULONG                   end_production_year,
                                        CMDC_API_Request_Handle request_handle
                                        )
{
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Filter_Info_t  filter_param;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    filter_param.filter_param_id = CMDC_API_FILTER_I_PRODUCTION_YEAR_END;
    filter_param.num_of_values = 1U;
    filter_param.value.int_value = (uint32_t *)&end_production_year;

    cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                            1U,
                                            &filter_param);
    if(CMDC_API_STATUS_OK == cmdc_status)
    {
        ret_status = DP_API_STATUS_OK;
        DBO_CMDC_LOG_INFO1(("end_production_yearin filter is set with CMDC, "
                            "end_production_year = %d", end_production_year));
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed for "
                            "end_production_year filter, status = 0x%X",
                            cmdc_status));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetIsPurchasableFlagFilter
 *  Description   : This function will set is purchasable filter with CMDC Client.
 *  Parameters    : purchasable_property[IN] - purchasable Boolean flag.
 *                  request_handle[IN] - Handle of CMDC request.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if is purchasable filter is set to CMDC.
 *                  DP_API_STATUS_NOT_OK - if failed to set the filter.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_SetIsPurchasableFlagFilter(
                                        USHORT                  purchasable_property,
                                        CMDC_API_Request_Handle request_handle
                                        )
{
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Filter_Info_t  filter_param;
    CMDC_API_Boolean_Type_t bool_filter_value = CMDC_API_BOOLEAN_UNDEF;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    bool_filter_value = ((true == purchasable_property) ?
                         (CMDC_API_BOOLEAN_TRUE) :
                         (CMDC_API_BOOLEAN_UNDEF)
                        );

    if(CMDC_API_BOOLEAN_TRUE == bool_filter_value)
    {
        filter_param.filter_param_id = CMDC_API_FILTER_B_IS_PURCHASABLE;
        filter_param.num_of_values = 1U;
        filter_param.value.bool_value = &bool_filter_value;

        cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                                1U,
                                                &filter_param);
        if(CMDC_API_STATUS_OK == cmdc_status)
        {
            ret_status = DP_API_STATUS_OK;
            DBO_CMDC_LOG_INFO1(("isPurchasable filter is set with CMDC"));
        }
        else
        {
            DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed for "
                                "isPurchasable filter, status = 0x%X",
                                cmdc_status));
        }
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetCountryOfProductionFilter
 *  Description   : This function will create production country system string
 *                  and set with CMDC Client as filter.
 *  Parameters    : production_country[IN] - Production country string.
 *                  request_handle[IN] - Handle of CMDC request.
 *                  lang_hndl[IN] -      Handle to system lang.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if production country filter is set to CMDC.
 *                  DP_API_STATUS_NOT_OK - if failed to create system string handle
 *                                         or set the filter.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_SetCountryOfProductionFilter(
                                        UBYTE                   *production_country,
                                        CMDC_API_Request_Handle request_handle,
                                        SYSTEMLANG_ISO639       lang_hndl
                                        )
{
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEMSTRING_Handle     production_country_hndl = SYSTEMSTRING_NULL_HANDLE;
    CMDC_API_Filter_Info_t  filter_param;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    ret_status = DBO_CMDC_CreateSystemStringFromString(production_country,
                                                       lang_hndl,
                                                       &production_country_hndl);
    if(DP_API_STATUS_OK == ret_status)
    {
        filter_param.filter_param_id = CMDC_API_FILTER_S_COUNTRY;
        filter_param.num_of_values = 1U;
        filter_param.value.str_handle = &production_country_hndl;

        cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                                1U,
                                                &filter_param);
        if(CMDC_API_STATUS_OK == cmdc_status)
        {
            DBO_CMDC_LOG_INFO1(("production_country = %s filter set with CMDC",
                                production_country));
        }
        else
        {
            ret_status = DP_API_STATUS_NOT_OK;
            DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed "
                                "for country filter, status = 0x%X",
                                cmdc_status));
        }

        SYSTEMSTRING_Destroy(production_country_hndl);
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("DBO_CMDC_CreateSystemStringFromString failed "
                            "for country filter, status = 0x%X",
                            ret_status));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetCircularModeFilter
 *  Description   : This function sets carousel/circular mode filter with CMDC
 *                  client ONLY when it is ON. That means if EPG doesn't request
 *                  circular-mode this filter will not be set with CMDC client.
 *
 *  Parameters    : circular_mode[IN] - circular mode (ON/OFF).
 *                  request_handle[IN] - Handle of CMDC request.
 *  Changes       :
 *  Returns       : DP_API_STATUS_NOT_OK - if application requested carousel = on
 *                  and we fail to set it with CMDC client.
 *                  DP_API_STATUS_OK - otherwise.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_SetCircularModeFilter(
                                        USHORT                  circular_mode,
                                        CMDC_API_Request_Handle request_handle
                                        )
{
    SYSTEM_STATUS           ret_status = DP_API_STATUS_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Filter_Info_t  filter_param;
    CMDC_API_Boolean_Type_t bool_filter_value = CMDC_API_BOOLEAN_UNDEF;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    if(GSA_CAROUSEL_MODE_ON == circular_mode)
    {
        bool_filter_value = CMDC_API_BOOLEAN_TRUE;

        filter_param.filter_param_id = CMDC_API_FILTER_B_CAROUSEL;
        filter_param.num_of_values = 1U;
        filter_param.value.bool_value = &bool_filter_value;

        cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                                1U,
                                                &filter_param);
        if(CMDC_API_STATUS_OK == cmdc_status)
        {
            DBO_CMDC_LOG_INFO1(("carousel = on filter set with CMDC"));
        }
        else
        {
            ret_status = DP_API_STATUS_NOT_OK;
            DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed "
                                "for carousel filter, status = 0x%X",
                                cmdc_status));
        }
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
*
*  Function Name : DBO_CMDC_SetEmptyGroupsFilter
*  Description   : This function sets empty Groups filter with CMDC
*                  client provided that,
*                  search_type is : NORMAL_SEARCH
*                  content_type is: GROUP and VOD
*
*  Parameters    : content_type[IN]   - group and vod 
*                  search_type[IN]    - normal search
*                  request_handle[IN] - Handle of CMDC request.
*  Changes       :
*  Returns       : DP_API_STATUS_NOT_OK - if setting of emptyGroups = OFF
*                  filter fail to set it with CMDC client.
*                  DP_API_STATUS_OK - if no failures happen.
*
******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_SetEmptyGroupsFilter(
                                        DBO_CONTENT_TYPE        content_type,
                                        GSA_SEARCH_TYPE         search_type,
                                        CMDC_API_Request_Handle request_handle
                                        )
{
    SYSTEM_STATUS           ret_status = DP_API_STATUS_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Filter_Info_t  filter_param = {0};
    CMDC_API_Boolean_Type_t bool_filter_value = CMDC_API_BOOLEAN_UNDEF;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    if((search_type == GSA_SEARCH_TYPE_NORMAL_SEARCH) && (IS_BIT_SET(content_type, DBO_CONTENT_TYPE_CMDC_GROUP)) 
        && (IS_BIT_SET(content_type, DBO_CONTENT_TYPE_CMDC_VOD)) )
    {
        bool_filter_value = CMDC_API_BOOLEAN_FALSE;
		
        /* We are forcefully setting the emptygroups filter as OFF.
        This ensures that groups with empty episodes are never returned 
        in the cmdc server response.*/
        
        filter_param.filter_param_id = CMDC_API_FILTER_B_EMPTY_GROUPS;
        filter_param.num_of_values = 1U;
        filter_param.value.bool_value = &bool_filter_value;
		
        cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                                1U,
                                                &filter_param);
        if(CMDC_API_STATUS_OK == cmdc_status)
        {
            DBO_CMDC_LOG_INFO1(("emptygroups = off filter successfully set with CMDC"));
        }
        else
        {
            ret_status = DP_API_STATUS_NOT_OK;
            DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed "
                                "for emptygroups=off filter, status = 0x%X",
                                cmdc_status));
        }
    }
    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetContentGroupIDFilter
 *  Description   : This function extracts contentId of the group content from
 *                  CU contentIdentifier, and sets it with CMDC Client as filter
 *                  in generic systemlocator format.
 *  Parameters    : content_group_id[IN] - CU group contentIdentifier.
 *                  request_handle[IN] - Handle of CMDC request.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if content groupId filter is set to CMDC.
 *                  DP_API_STATUS_NOT_OK - otherwise.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_SetContentGroupIDFilter(
                                        UBYTE                   *content_group_id,
                                        CMDC_API_Request_Handle request_handle
                                        )
{
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEMLOCATOR_Handle    sysloc_hndl = SYSTEMLOCATOR_NULL_HANDLE;
    CMDC_API_Filter_Info_t  filter_param;
    CU_CONTENT_SOURCE       content_source = CU_CONTENT_SOURCE_INVALID;
    CU_GET_CONTENT_REF_TYPE content_ref_type = CU_GET_REF_TYPE_INVALID;
    STATUS                  cu_status = ERROR;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    cu_status = CU_GetContentSource(content_group_id, &content_source);
    if(OK == cu_status)
    {
        if (CU_CONTENT_SOURCE_LOCAL == content_source)
        {
            content_ref_type = CU_GET_REF_TYPE_GROUP_ID;
        }
        else if (CU_CONTENT_SOURCE_CMDC == content_source)
        {
            content_ref_type = CU_GET_REF_TYPE_CONTENT_ID;
        }

        ret_status = DBO_CMDC_GetContentRefFromCU(content_group_id,
                                                &sysloc_hndl,content_ref_type);
        if(DP_API_STATUS_OK == ret_status)
        {
            filter_param.filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_GROUP_ID;
            filter_param.num_of_values = 1U;
            filter_param.value.sysloc_handle = &sysloc_hndl;

            cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                                    1U,
                                                    &filter_param);
            if(CMDC_API_STATUS_OK == cmdc_status)
            {
                ret_status = DP_API_STATUS_OK;
                DBO_CMDC_LOG_INFO1(("content group-id = %s filter set with CMDC",
                                    content_group_id));
            }
            else
            {
                DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed "
                                    "for content group-id filter, status = 0x%X",
                                    cmdc_status));
            }

            SYSTEMLOCATOR_Delete(sysloc_hndl);
        }
        else
        {
            DBO_CMDC_LOG_ERROR(("DBO_CMDC_GetContentRefFromCU failed"));
        }
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("CU_GetContentSource failed"));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetClientIDFilter
 *  Description   : This function will create client id system string and set
 *                  with CMDC Client as filter.
 *  Parameters    : client_id_str[IN] - Broadcaster name string.
 *                  request_handle[IN] - Handle of CMDC request.
 *                  lang_hndl[IN] -      Handle to system lang.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if client id filter is set to CMDC.
 *                  DP_API_STATUS_NOT_OK - if failed to create system string handle
 *                                         or set the filter.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_SetClientIDFilter(
                                        UBYTE                   *client_id_str,
                                        CMDC_API_Request_Handle request_handle,
                                        SYSTEMLANG_ISO639       lang_hndl
                                        )
{
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEMSTRING_Handle     client_id_hdl = SYSTEMSTRING_NULL_HANDLE;
    CMDC_API_Filter_Info_t  filter_param;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    ret_status = DBO_CMDC_CreateSystemStringFromString(client_id_str,
                                                       lang_hndl,
                                                       &client_id_hdl);
    if(DP_API_STATUS_OK == ret_status)
    {
        filter_param.filter_param_id = CMDC_API_FILTER_S_CLIENT_ID;
        filter_param.num_of_values = 1U;
        filter_param.value.str_handle = &client_id_hdl;

        cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                                1U,
                                                &filter_param);
        if(CMDC_API_STATUS_OK == cmdc_status)
        {
            DBO_CMDC_LOG_INFO1(("client id = %s filter set with CMDC",
                                client_id_str));
        }
        else
        {
            ret_status = DP_API_STATUS_NOT_OK;
            DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed "
                                "for client id filter, status = 0x%X",
                                cmdc_status));
        }

        SYSTEMSTRING_Destroy(client_id_hdl);
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("DBO_CMDC_CreateSystemStringFromString failed "
                            "for client id filter, status = 0x%X",
                            ret_status));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetPanelIDFilter
 *  Description   : This function will set Panel ID filter with CMDC Client
 *
 *  Parameters    : panel_id[IN] - Panel ID value.
 *                  request_handle[IN] - Handle of CMDC request.
 *
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if panel id filter is set to CMDC.
 *                  DP_API_STATUS_NOT_OK - if failed to set the filter.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_SetPanelIDFilter(
                                        LONG                    panel_id,
                                        CMDC_API_Request_Handle request_handle
                                        )
{
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Filter_Info_t  filter_param;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    /* positive values including 0 is valid panel id */
    if (DBO_CMDC_INVALID_PANEL_ID < panel_id)
    {
        filter_param.filter_param_id = CMDC_API_FILTER_I_PANEL;
        filter_param.num_of_values = 1U;
        filter_param.value.int_value = (uint32_t *)&panel_id;

        cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                                1U,
                                                &filter_param);
        if(CMDC_API_STATUS_OK == cmdc_status)
        {
            ret_status = DP_API_STATUS_OK;
            DBO_CMDC_LOG_INFO1(("panel id filter is set with CMDC, "
                                "panel id = %d", panel_id));
        }
        else
        {
            DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed for "
                                "panel id filter, status = 0x%X",
                                cmdc_status));
        }
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_UpdateRecommRetrievalType
 *  Description   : This function will update retrieval type based on recommendation
 *                  type.
 *  Parameters    : recommendation_type[IN] - Recommendation type.
 *                  retrieval_type[IN] - Reference to CMDC retrieval type.
 *
 *  Changes       :
 *  Returns       : None.
 *
 ******************************************************************************/
static void DBO_CMDC_UpdateRecommRetrievalType(
                                             ULONG                     recommendation_type,
                                             CMDC_API_Retrieval_Type_t *retrieval_type
                                             )
{
    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    switch((GSA_RECOMMENDATION_TYPE)recommendation_type)
    {
        case GSA_RECOMMENDATION_TYPE_CONTENT_BY_PREFERENCE:
            *retrieval_type = CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_PREFERENCE;
        break;

        case GSA_RECOMMENDATION_TYPE_CONTENT_BY_CONTEXT:
            *retrieval_type = CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_CONTEXT;
        break;

        case GSA_RECOMMENDATION_TYPE_KV_CONTENT_BY_CONTEXT:
            *retrieval_type = CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_CONTEXT;
        break;

        case GSA_RECOMMENDATION_TYPE_KV_CONTENT_BY_PREFERENCE:
            *retrieval_type = CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_PREFERENCE;
        break;

        case GSA_RECOMMENDATION_TYPE_KV_CONTENT_BY_RELATED_CONTENT:
            *retrieval_type = CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_RELATED_CONTENT;
        break;

        default:
        break;
    }
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_MapCUContentTypeToDBOContentType
 *  Description   : This function will Map CU content type to DBO Content type.
 *
 *  Parameters    : cu_content_type[IN] - CU Content type.
 *                  p_dbo_content_type[IN] - Reference to DBO Content type.
 *
 *  Changes       :
 *  Returns       : None.
 *
 ******************************************************************************/
static void DBO_CMDC_MapCUContentTypeToDBOContentType(
                                                CU_CONTENT_TYPE     cu_content_type,
                                                DBO_CONTENT_TYPE    *p_dbo_content_type
                                                )
{
    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    switch(cu_content_type)
    {
        case CU_CONTENT_TYPE_VOD:
            *p_dbo_content_type = DBO_CONTENT_TYPE_CMDC_VOD;
        break;

        case CU_CONTENT_TYPE_LINEAR:
            *p_dbo_content_type = DBO_CONTENT_TYPE_CMDC_LTV;
        break;

        case CU_CONTENT_TYPE_GROUP:
            *p_dbo_content_type = DBO_CONTENT_TYPE_CMDC_GROUP;
        break;

        default:
        break;
    }

    DBO_CMDC_LOG_FN_EXIT(0);
    return;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetContentIdentifierListFilters
 *  Description   : This function will extract content ids and instance ids
 *                  or upid(incase of link CU content type) and set with CMDC
 *                  Client as filter.
 *
 *  Parameters    : filter[IN] - Reference to Global Search filter structure.
 *                  retrieval_type[IN] - Reference to CMDC retrieval type.
 *                  lang_hndl[IN] -      Handle to system lang.
 *                  request_handle[IN] - Handle of CMDC request.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if content identifier filters are set to CMDC.
 *                  DP_API_STATUS_NOT_OK - if failed to set the filter.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_SetContentIdentifierListFilters(
                                                GLOBAL_SEARCH_FILTER        *filter,
                                                CMDC_API_Retrieval_Type_t   *retrieval_type,
                                                SYSTEMLANG_ISO639           lang_hndl,
                                                CMDC_API_Request_Handle     request_handle
                                                )
{
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    CU_CONTENT_TYPE         content_type = CU_CONTENT_TYPE_INVALID;
    CMDC_API_Filter_Info_t  filter_params[2] = {{0},{0}};
    uint32_t                id_index = 0U;
    uint32_t                num_sys_loc = 0U;
    DBO_CONTENT_TYPE        dbo_content_type = DBO_CONTENT_TYPE_UNDEF;
    SYSTEMSTRING_Handle     content_string_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMLOCATOR_Handle    content_id_sys_loc[DBO_CMDC_MAX_SYS_LOC_ARR_SIZE] = {SYSTEMLOCATOR_NULL_HANDLE};
    SYSTEMLOCATOR_Handle    instance_id_sys_loc[DBO_CMDC_MAX_SYS_LOC_ARR_SIZE] = {SYSTEMLOCATOR_NULL_HANDLE};

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    DBO_CMDC_LOG_INFO1(("num_of_loc[%d]", filter->no_of_loc));

    for(id_index = 0U; (id_index < filter->no_of_loc) && (num_sys_loc < DBO_CMDC_MAX_SYS_LOC_ARR_SIZE); ++id_index)
    {
        CU_GetContentType(&(filter->locator[id_index].content_identifier[0]),
                          &content_type);

        DBO_CMDC_LOG_INFO2((" id_index[%d]  content_type[%d]", id_index, content_type));

        if ((CU_CONTENT_TYPE_LINK == content_type) && (!num_sys_loc))
        {
            ret_status = DBO_CMDC_GetOtherIdentifierFromCU(&(filter->locator[id_index].content_identifier[0]),
                                                           lang_hndl,
                                                           &content_string_handle);
            /* Breaking from the for loop because of the following reason
                1) Since content id and instance id are not applicable for the linked asset
                2) As of now only one other identifier could be set by the application layer */
            id_index = filter->no_of_loc;
        }
        else
        {
            /* Creating the list of handles for content id */
            ret_status = DBO_CMDC_GetContentRefFromCU(&(filter->locator[id_index].content_identifier[0]),
                                                      &content_id_sys_loc[num_sys_loc],
                                                      CU_GET_REF_TYPE_CONTENT_ID);

            if(DP_API_STATUS_OK != ret_status)
            {
                DBO_CMDC_LOG_ERROR(("DBO_CMDC_GetReferenceIdFromCU failed, for "
                                    "id_index = 0x%X status 0x%x",
                                    id_index, ret_status));
                id_index = filter->no_of_loc;
            }
            else
            {
                /* Creating the list of handles for content instance id */
                ret_status = DBO_CMDC_GetContentRefFromCU(&(filter->locator[id_index].content_identifier[0]),
                                                          &instance_id_sys_loc[num_sys_loc],
                                                          CU_GET_REF_TYPE_CONTENT_INST_ID);

                if(DP_API_STATUS_OK != ret_status)
                {
                    DBO_CMDC_LOG_ERROR(("DBO_CMDC_GetContentRefFromCU failed, for "
                                        "id_index = 0x%X status 0x%x",
                                        id_index, ret_status));
                    id_index = filter->no_of_loc;
                }
                else
                {

                    num_sys_loc++;
                }
            }
        }
    }

    if(DP_API_STATUS_OK == ret_status)
    {
        if ((CU_CONTENT_TYPE_LINK == content_type) && (SYSTEMSTRING_NULL_HANDLE != content_string_handle))
        {
            *retrieval_type = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;
            /* setting other identifier */
            filter_params[0].num_of_values = 1;        /* Only one other id could be set by application */
            filter_params[0].filter_param_id = CMDC_API_FILTER_S_OTHER_IDENTIFIER;
            filter_params[0].value.str_handle = &content_string_handle;
            cmdc_status = CMDC_API_Set_FilterParams(request_handle, 1U, filter_params);

            if(CMDC_API_STATUS_OK == cmdc_status)
            {
                DBO_CMDC_LOG_INFO1(("other identifier filters are set with CMDC"));
            }
            else
            {
                ret_status = DP_API_STATUS_NOT_OK;
                DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed, for "
                                    "other identifier filters, status = 0x%X",
                                    cmdc_status));
            }
        }
        else if (0 < num_sys_loc)
        {
            filter_params[0].num_of_values = num_sys_loc;
            filter_params[0].filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_ID;
            filter_params[0].value.sysloc_handle = content_id_sys_loc;

            filter_params[1].num_of_values = num_sys_loc;
            filter_params[1].filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_INSTANCE_ID;
            filter_params[1].value.sysloc_handle = instance_id_sys_loc;

            /* setting list of content ids and content instance ids */
            cmdc_status = CMDC_API_Set_FilterParams(request_handle, 2U, filter_params);

            if(CMDC_API_STATUS_OK == cmdc_status)
            {
                DBO_CMDC_LOG_INFO1(("content id-instance id filters are set with CMDC"));
            }
            else
            {
                ret_status = DP_API_STATUS_NOT_OK;
                DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed, for "
                                    "content id-instance id filters, status = 0x%X",
                                    cmdc_status));
            }

            if(GSA_SEARCH_TYPE_RECOMMENDATIONS_SEARCH == filter->search_type)
            {
                DBO_CMDC_MapCUContentTypeToDBOContentType(content_type, &dbo_content_type);
                DBO_CMDC_SetSourceFilter(dbo_content_type, request_handle);
            }
            else
            {
                /* Retrieval type will be set to content detail */
                *retrieval_type = CMDC_API_RETRIEVAL_TYPE_CONTENT_DETAIL;
            }
        }
    }

    /* free the locators created */
    while(num_sys_loc)
    {
        if(SYSTEMLOCATOR_NULL_HANDLE != content_id_sys_loc[num_sys_loc-1])
        {
            SYSTEMLOCATOR_Delete(content_id_sys_loc[num_sys_loc-1]);
        }
        if(SYSTEMLOCATOR_NULL_HANDLE != instance_id_sys_loc[num_sys_loc-1])
        {
            SYSTEMLOCATOR_Delete(instance_id_sys_loc[num_sys_loc-1]);
        }
        num_sys_loc--;
    }

    if(SYSTEMSTRING_NULL_HANDLE != content_string_handle)
    {
        SYSTEMSTRING_Destroy(content_string_handle);
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


static SYSTEM_STATUS GetCMDCRequestTypeForAutoComplete(
                                    ULONG                       autocomplete_req_type,
                                    CMDC_API_Retrieval_Type_t   *cmdc_req_type
                                   )
{
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    switch(autocomplete_req_type)
    {
        case GSA_AUTOCOMPLETE_TYPE_NORMAL:
        {
            *cmdc_req_type = CMDC_API_RETRIEVAL_TYPE_CONTENT_SUGGESTION;
            ret_status = DP_API_STATUS_OK;
            break;
        }

        case GSA_AUTOCOMPLETE_TYPE_INCREMENTAL:
        {
            *cmdc_req_type = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;
            ret_status = DP_API_STATUS_OK;
            break;
        }

        /* Multi-word suggestion is not evolution use-case at present */
        case GSA_AUTOCOMPLETE_TYPE_MULTIWORD:
        default:
        {
            *cmdc_req_type = CMDC_API_RETRIEVAL_TYPE_UNDEF;
            DBO_CMDC_LOG_ERROR(("Invalid auto-complete request type = %d",
                                autocomplete_req_type));
            break;
        }
    }

    DBO_CMDC_LOG_INFO2(("autocomplete_req_type = %d, cmdc_req_type = %d",
                        autocomplete_req_type,
                        *cmdc_req_type
                       ));

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


static SYSTEM_STATUS GetCMDCSearchMatchCriteriaForAutoComplete(
                                                ULONG   autocomplete_req_type,
                                                ULONG   *match_criteria
                                               )
{
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    switch(autocomplete_req_type)
    {
        case GSA_AUTOCOMPLETE_TYPE_NORMAL:
        {
            *match_criteria = CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_UNDEF;
            ret_status = DP_API_STATUS_OK;
            break;
        }

        case GSA_AUTOCOMPLETE_TYPE_INCREMENTAL:
        {
            *match_criteria = CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_ANYWORD;
            ret_status = DP_API_STATUS_OK;
            break;
        }

        /* Multi-word suggestion is not evolution use-case at present */
        case GSA_AUTOCOMPLETE_TYPE_MULTIWORD:
        default:
        {
            *match_criteria = CMDC_API_RETRIEVAL_TYPE_UNDEF;
            DBO_CMDC_LOG_ERROR(("Invalid auto-complete request type = %d",
                                autocomplete_req_type));
            break;
        }
    }

    DBO_CMDC_LOG_INFO2(("autocomplete_req_type = %d, match_criteria = %d",
                        autocomplete_req_type,
                        *match_criteria
                       ));

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


static SYSTEM_STATUS SetAutoCompleteCountFilter(
                                        AUTOCOMPLETE_SEARCH_FILTER  *filter,
                                        CMDC_API_Request_Handle     request_handle
                                       )
{
    ULONG                   num_of_filters = 0U;
    ULONG                   content_count = 0U;
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Filter_Info_t  filter_param[2];

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    if(GSA_AUTOCOMPLETE_TYPE_INCREMENTAL == filter->search_type)
    {
        /** For incremental auto-suggestions, we need only facet results and if
         * count is set with non-zero value then content objects also will be
         * returned along with facets in CMDC respone. So setting count filter with 0.
         */
        filter_param[num_of_filters].filter_param_id = CMDC_API_FILTER_I_FACET_COUNT;
        filter_param[num_of_filters].num_of_values = 1U;
        filter_param[num_of_filters].value.int_value = (uint32_t *)&(filter->max_no_results);
        ++num_of_filters;

        filter_param[num_of_filters].filter_param_id = CMDC_API_FILTER_I_COUNT;
        filter_param[num_of_filters].num_of_values = 1U;
        filter_param[num_of_filters].value.int_value = (uint32_t *)&content_count;
        ++num_of_filters;
    }
    else
    {
        filter_param[num_of_filters].filter_param_id = CMDC_API_FILTER_I_COUNT;
        filter_param[num_of_filters].num_of_values = 1U;
        filter_param[num_of_filters].value.int_value = (uint32_t *)&(filter->max_no_results);
        ++num_of_filters;
    }

    cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                            (uint32_t)num_of_filters,
                                            filter_param);
    if(CMDC_API_STATUS_OK == cmdc_status)
    {
        ret_status = DP_API_STATUS_OK;
        DBO_CMDC_LOG_INFO1((""));
    }
    else
    {
        DBO_CMDC_LOG_ERROR((""));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetFilterParameters
 *  Description   : This function will set CMDC filter parameters depending on
 *                  filter masks set for each global search filter.
 *
 *  Parameters    : filter[IN] - Reference to Global Search filter structure.
 *                  request_handle[IN] - Handle of CMDC request.
 *                  content_type[IN] -   Masked content types.
 *                  direction[OUT] - direction(forward/backward) in which request
 *                                   will be made to server.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if filters is set to CMDC successfully.
 *                  DP_API_STATUS_NOT_OK - if failed to set the filters.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_CMDC_SetFilterParameters(
                                        GLOBAL_SEARCH_FILTER        *filter,
                                        CMDC_API_Request_Handle     request_handle,
                                        DBO_CONTENT_TYPE            content_type,
                                        CMDC_API_Retrieval_Type_t   *retrieval_type,
                                        CMDC_API_PB_Direction_t     *direction
                                        )
{
    SYSTEM_STATUS       ret_status = DP_API_STATUS_OK;
    SYSTEMLANG_ISO639   lang_hndl = SYSTEMLANG_NONE;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    DBO_CMDC_LOG_INFO3(("filter->low = 0x%08X, filter->high = 0x%08X",
                                                    filter->filter_mask_lo,
                                                    filter->filter_mask_hi));

    /**
     * bydefault content-list is choosen as request type for normal searches.
     * This can be overriden later based on filters set by application.
     */
    *retrieval_type = ((GSA_SEARCH_TYPE_GRID_REQUEST == filter->search_type) ?
                        (CMDC_API_RETRIEVAL_TYPE_GRID_LIST) :
                        (CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST)
                       );

    DBO_CMDC_SetLangFilter(filter->search_language.lang,
                           request_handle,
                           &lang_hndl);

    /* Source filter should be set all search types except grid and recommendations */
    if(GSA_SEARCH_TYPE_NORMAL_SEARCH == filter->search_type)
    {
        ret_status |= DBO_CMDC_SetSourceFilter(content_type,
                                               request_handle);
    }
    /* Exclude client id filter setting for grid request */
    if((GSA_SEARCH_TYPE_NORMAL_SEARCH == filter->search_type) ||
       (GSA_SEARCH_TYPE_RECOMMENDATIONS_SEARCH == filter->search_type))
    {
        ret_status |= DBO_CMDC_SetClientIDFilter(filter->client_id,
                                                 request_handle,
                                                 lang_hndl);
    }
    ret_status |= DBO_CMDC_SetCollapseFilter(filter->is_collapse_enabled,
                                             request_handle);
    if(IS_FILTER_SET(filter->filter_mask_hi,
                     filter->filter_mask_lo,
                     FILTER_MASK_REGION_ID))
    {
        ret_status |= DBO_CMDC_SetRegionIdFilter(filter->region_id,
                                                 request_handle,
                                                 lang_hndl);
    }
    if(IS_FILTER_SET(filter->filter_mask_hi,
                     filter->filter_mask_lo,
                     FILTER_MASK_OFFER_ID))
    {
       *retrieval_type = CMDC_API_RETRIEVAL_TYPE_OFFER_CONTENT_LIST ;
        ret_status |= DBO_CMDC_SetOfferIdFilter(filter->offer_id, request_handle);
    }
    if(IS_FILTER_SET(filter->filter_mask_hi,
                     filter->filter_mask_lo,
                     FILTER_MASK_CATALOGUE_ID))
    {
        ret_status |= DBO_CMDC_SetCatalogueIdFilter(filter->catalogue_id,
                                                    request_handle,
                                                    lang_hndl);
    }
    if(IS_FILTER_SET(filter->filter_mask_hi,
                     filter->filter_mask_lo,
                     FILTER_MASK_CURRENCY_CODE))
    {
        ret_status |= DBO_CMDC_SetCurrencyFilter(filter->currency_code,
                                                 request_handle,
                                                 lang_hndl);
    }
    if(IS_FILTER_SET(filter->filter_mask_hi,
                     filter->filter_mask_lo,
                     FILTER_MASK_START_TIME))
    {
        ret_status |= DBO_CMDC_SetBroadcastStartTimeFilter(filter->start_time,
                                                           request_handle);
    }
    if(IS_FILTER_SET(filter->filter_mask_hi,
                     filter->filter_mask_lo,
                     FILTER_MASK_END_TIME))
    {
        ret_status |= DBO_CMDC_SetBroadcastEndTimeFilter(filter->end_time,
                                                         request_handle);
    }
    if(IS_FILTER_SET(filter->filter_mask_hi,
                     filter->filter_mask_lo,
                     FILTER_MASK_CLASSIFICATION_ID))
    {
        ret_status |= DBO_CMDC_SetClassificationIdFilter(filter->classif_id,
                                                         request_handle);
    }
    if(IS_FILTER_SET(filter->filter_mask_hi,
                     filter->filter_mask_lo,
                     FILTER_MASK_CRITERIA_FLAGS))
    {
        ret_status |= DBO_CMDC_SetCriteriaFlagFilters(filter->criteria_flag,
                                                      request_handle);
    }
    if(IS_FILTER_SET(filter->filter_mask_hi,
                     filter->filter_mask_lo,
                     FILTER_MASK_SEARCH_STRING))
    {
        ret_status |= DBO_CMDC_SetSearchStringFilters(filter->search_string,
                                                      filter->search_field,
                                                      CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_ANYWORD,
                                                      request_handle,
                                                      lang_hndl);
    }
    ret_status |= DBO_CMDC_SetGenreSubGenreFilter(filter,
                                                  request_handle,
                                                  lang_hndl);
    ret_status |= DBO_CMDC_SetParentalRatingFilter(filter->filter_mask_hi,
                                                   filter->filter_mask_lo,
                                                   filter->parental_rating_max,
                                                   filter->parental_rating_min,
                                                   request_handle);
    ret_status |= DBO_CMDC_SetStarRatingFilter(filter->filter_mask_hi,
                                               filter->filter_mask_lo,
                                               filter->star_rating_max,
                                               filter->star_rating_min,
                                               request_handle);
    if(IS_FILTER_SET(filter->filter_mask_hi,
                     filter->filter_mask_lo,
                     FILTER_MASK_PROFILE_ID))
    {
        ret_status |= DBO_CMDC_SetProfileIdFilter(filter->profile_id,
                                                  request_handle,
                                                  lang_hndl);
    }
    if(IS_FILTER_SET(filter->filter_mask_hi,
                     filter->filter_mask_lo,
                     FILTER_MASK_COLLAPSED_INFO))
    {
        ret_status |= DBO_CMDC_SetCollapsingLocatorFilter(filter->collapsed_id,
                                                          request_handle,
                                                          lang_hndl);
    }
    if(IS_FILTER_SET(filter->filter_mask_hi,
                     filter->filter_mask_lo,
                     FILTER_MASK_JUMP_STRING))
    {
        ret_status |= DBO_CMDC_SetCharJumpFilter(filter->start_string,
                                                 request_handle,
                                                 lang_hndl);
    }
    if(IS_FILTER_SET(filter->filter_mask_hi,
                     filter->filter_mask_lo,
                     FILTER_MASK_BROADCASTER))
    {
        ret_status |= DBO_CMDC_SetBroadcasterFilter(filter->broadcaster_name,
                                                    request_handle,
                                                    lang_hndl);
    }
    if(IS_FILTER_SET(filter->filter_mask_hi,
                     filter->filter_mask_lo,
                     FILTER_MASK_SERVICE_LOCATOR_LIST))
    {
        ret_status |= DBO_CMDC_SetServiceListFilter(filter,
                                                    request_handle);
    }
    if(IS_FILTER_SET(filter->filter_mask_hi,
                     filter->filter_mask_lo,
                     FILTER_MASK_CONTENT_LOCATOR_LIST))
    {
        ret_status |= DBO_CMDC_SetContentIdentifierListFilters(filter,
                                                               retrieval_type,
                                                               lang_hndl,
                                                               request_handle);
    }
    if(IS_FILTER_SET(filter->filter_mask_hi,
                     filter->filter_mask_lo,
                     FILTER_MASK_AUDIO_LANG))
    {
        ret_status |= DBO_CMDC_SetAudioLangFilter(filter->audio_language,
                                                  request_handle);
    }
    if(IS_FILTER_SET(filter->filter_mask_hi,
                     filter->filter_mask_lo,
                     FILTER_MASK_SUBTITLE_LANG))
    {
        ret_status |= DBO_CMDC_SetSubtitlesLangFilter(filter->subtitle_language,
                                                      request_handle);
    }
    if(IS_FILTER_SET(filter->filter_mask_hi,
                     filter->filter_mask_lo,
                     FILTER_MASK_AUDIO_OR_SUBTITLE_LANG))
    {
        ret_status |= DBO_CMDC_SetAudioOrSubtitlesLangFilter(filter->audio_or_subtitle_language,
                                                             request_handle);
    }
    if(IS_FILTER_SET(filter->filter_mask_hi,
                     filter->filter_mask_lo,
                     FILTER_MASK_START_RELEASE_YEAR))
    {
        ret_status |= DBO_CMDC_SetProductionYearStartFilter(filter->start_year_of_release,
                                                            request_handle);
    }
    if(IS_FILTER_SET(filter->filter_mask_hi,
                     filter->filter_mask_lo,
                     FILTER_MASK_END_RELEASE_YEAR))
    {
        ret_status |= DBO_CMDC_SetProductionYearEndFilter(filter->end_year_of_release,
                                                          request_handle);
    }
    if(IS_FILTER_SET(filter->filter_mask_hi,
                     filter->filter_mask_lo,
                     FILTER_MASK_COUNTRY_OF_PRODUCTION))
    {
        ret_status |= DBO_CMDC_SetCountryOfProductionFilter(filter->country_of_production,
                                                            request_handle,
                                                            lang_hndl);
    }
    if(IS_FILTER_SET(filter->filter_mask_hi,
                     filter->filter_mask_lo,
                     FILTER_MASK_PURCHASABLE_PROPERTY))
    {
        ret_status |= DBO_CMDC_SetIsPurchasableFlagFilter(filter->purchasable_property,
                                                          request_handle);
    }
    if(IS_FILTER_SET(filter->filter_mask_hi,
                     filter->filter_mask_lo,
                     FILTER_MASK_CIRCULAR_MODE))
    {
        ret_status |= DBO_CMDC_SetCircularModeFilter(filter->circular_mode,
                                                     request_handle);
    }
    if(IS_FILTER_SET(filter->filter_mask_hi,
                     filter->filter_mask_lo,
                     FILTER_MASK_GROUP_CONTENT_LOCATOR))
    {
        ret_status |= DBO_CMDC_SetContentGroupIDFilter(filter->content_group_id,
                                                       request_handle);

        *retrieval_type = DBO_PLUGIN_GET_CMDC_GROUP_EXPANSION_QUERY_TYPE();
    }
    ret_status |= DBO_CMDC_SetCountFilter(filter,
                                          request_handle);

    ret_status |= DBO_CMDC_SetDirectionFilter(filter,
                                              request_handle,
                                              direction);

    ret_status |= DBO_CMDC_SetEmptyGroupsFilter(content_type,
                                                filter->search_type,
                                                request_handle);

    if (IS_FILTER_SET(filter->filter_mask_hi,
                      filter->filter_mask_lo,
                      FILTER_MASK_RECOMMENDATION_PARAMS))
    {
        ret_status |= DBO_CMDC_SetPanelIDFilter(filter->recs_filter.panel_id,
                                                request_handle);

        DBO_CMDC_UpdateRecommRetrievalType(filter->recs_filter.recs_type,
                                           retrieval_type);
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


SYSTEM_STATUS DBO_CMDC_AutoCompleteSetFilterParams(DBO_AUTOCOMPLETE_FILTER      *filter,
                                                   CMDC_API_Request_Handle      request_handle,
                                                   DBO_CONTENT_TYPE             content_type,
                                                   CMDC_API_Retrieval_Type_t    *retrieval_type
                                                   )
{
    ULONG               match_criteria = CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_UNDEF;
    SYSTEM_STATUS       ret_status = DP_API_STATUS_NOT_OK;
    SYSTEMLANG_ISO639   lang_hndl = SYSTEMLANG_NONE;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    ret_status = GetCMDCRequestTypeForAutoComplete(filter->ac_filter.search_type,
                                                   retrieval_type
                                                  );

    ret_status |= GetCMDCSearchMatchCriteriaForAutoComplete(filter->ac_filter.search_type,
                                                            &match_criteria
                                                           );

    /** Check needed - In legacy code lang filter was overriden from auto-complete
     * string if it is valid. Looks like this is fusion requirement, but check once.
     */
    DBO_CMDC_SetLangFilter(filter->ac_filter.search_language.lang,
                           request_handle,
                           &lang_hndl);

    /* TODO : For incremental search we need to set facet filters instead of search filters */
    DBO_CMDC_SetSearchStringFilters(filter->input_string,
                                    filter->ac_filter.search_field,
                                    match_criteria,
                                    request_handle,
                                    lang_hndl);

    /* CHECK - FROM HERE */
    if(IS_FILTER_SET(filter->ac_filter.filter_mask_hi,
                     filter->ac_filter.filter_mask_lo,
                     FILTER_MASK_COUNTRY_OF_PRODUCTION))
    {
        ret_status |= DBO_CMDC_SetCountryOfProductionFilter(filter->ac_filter.country_of_production,
                                                            request_handle,
                                                            lang_hndl);
    }

    ret_status = DBO_CMDC_SetSourceFilter(content_type,
                                          request_handle);

    if(IS_FILTER_SET(filter->ac_filter.filter_mask_hi,
                     filter->ac_filter.filter_mask_lo,
                     FILTER_MASK_BROADCASTER))
    {
        ret_status |= DBO_CMDC_SetBroadcasterFilter(filter->ac_filter.broadcaster_name,
                                                    request_handle,
                                                    lang_hndl);
    }

    if(IS_FILTER_SET(filter->ac_filter.filter_mask_hi,
                     filter->ac_filter.filter_mask_lo,
                     FILTER_MASK_PROFILE_ID))
    {
        ret_status |= DBO_CMDC_SetProfileIdFilter(filter->ac_filter.profile_id,
                                                  request_handle,
                                                  lang_hndl);
    }

    if(IS_FILTER_SET(filter->ac_filter.filter_mask_hi,
                     filter->ac_filter.filter_mask_lo,
                     FILTER_MASK_AUDIO_LANG))
    {
        ret_status |= DBO_CMDC_SetAudioLangFilter(filter->ac_filter.audio_language,
                                                  request_handle);
    }

    if(IS_FILTER_SET(filter->ac_filter.filter_mask_hi,
                     filter->ac_filter.filter_mask_lo,
                     FILTER_MASK_SUBTITLE_LANG))
    {
        ret_status |= DBO_CMDC_SetSubtitlesLangFilter(filter->ac_filter.subtitle_language,
                                                      request_handle);
    }

    if(IS_FILTER_SET(filter->ac_filter.filter_mask_hi,
                     filter->ac_filter.filter_mask_lo,
                     FILTER_MASK_AUDIO_OR_SUBTITLE_LANG))
    {
        ret_status |= DBO_CMDC_SetAudioOrSubtitlesLangFilter(filter->ac_filter.audio_or_subtitle_language,
                                                             request_handle);
    }

    if(IS_FILTER_SET(filter->ac_filter.filter_mask_hi,
                     filter->ac_filter.filter_mask_lo,
                     FILTER_MASK_START_TIME))
    {
        ret_status |= DBO_CMDC_SetBroadcastStartTimeFilter(filter->ac_filter.start_time,
                                                           request_handle);
    }

    if(IS_FILTER_SET(filter->ac_filter.filter_mask_hi,
                     filter->ac_filter.filter_mask_lo,
                     FILTER_MASK_END_TIME))
    {
        ret_status |= DBO_CMDC_SetBroadcastEndTimeFilter(filter->ac_filter.end_time,
                                                         request_handle);
    }

    if(IS_FILTER_SET(filter->ac_filter.filter_mask_hi,
                     filter->ac_filter.filter_mask_lo,
                     FILTER_MASK_START_RELEASE_YEAR))
    {
        ret_status |= DBO_CMDC_SetProductionYearStartFilter(filter->ac_filter.start_year_of_release,
                                                            request_handle);
    }

    if(IS_FILTER_SET(filter->ac_filter.filter_mask_hi,
                     filter->ac_filter.filter_mask_lo,
                     FILTER_MASK_END_RELEASE_YEAR))
    {
        ret_status |= DBO_CMDC_SetProductionYearEndFilter(filter->ac_filter.end_year_of_release,
                                                          request_handle);
    }

    if(IS_FILTER_SET(filter->ac_filter.filter_mask_hi,
                     filter->ac_filter.filter_mask_lo,
                     FILTER_MASK_CURRENCY_CODE))
    {
        ret_status |= DBO_CMDC_SetCurrencyFilter(filter->ac_filter.currency_code,
                                                 request_handle,
                                                 lang_hndl);
    }

    ret_status |= DBO_CMDC_SetParentalRatingFilter(filter->ac_filter.filter_mask_hi,
                                                   filter->ac_filter.filter_mask_lo,
                                                   filter->ac_filter.parental_rating_max,
                                                   filter->ac_filter.parental_rating_min,
                                                   request_handle);

    ret_status |= DBO_CMDC_SetStarRatingFilter(filter->ac_filter.filter_mask_hi,
                                               filter->ac_filter.filter_mask_lo,
                                               filter->ac_filter.star_rating_max,
                                               filter->ac_filter.star_rating_min,
                                               request_handle);

    ret_status |= SetAutoCompleteCountFilter(&(filter->ac_filter),
                                             request_handle);
    /* TILL HERE */

    if(IS_FILTER_SET(filter->ac_filter.filter_mask_hi,
                     filter->ac_filter.filter_mask_lo,
                     FILTER_MASK_REGION_ID))
    {
        ret_status |= DBO_CMDC_SetRegionIdFilter(filter->ac_filter.region_id,
                                                 request_handle,
                                                 lang_hndl);
    }

    if(IS_FILTER_SET(filter->ac_filter.filter_mask_hi,
                     filter->ac_filter.filter_mask_lo,
                     FILTER_MASK_CATALOGUE_ID))
    {
        ret_status |= DBO_CMDC_SetCatalogueIdFilter(filter->ac_filter.catalogue_id,
                                                    request_handle,
                                                    lang_hndl);
    }

    if(IS_FILTER_SET(filter->ac_filter.filter_mask_hi,
                     filter->ac_filter.filter_mask_lo,
                     FILTER_MASK_CLASSIFICATION_ID))
    {
        ret_status |= DBO_CMDC_SetClassificationIdFilter(filter->ac_filter.classif_id,
                                                         request_handle);
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}

