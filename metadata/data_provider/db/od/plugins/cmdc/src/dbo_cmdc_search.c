/*******************************************************************************
 *           Copyright (c) 2014       : CISCO Systems                          *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in CISCO Systems.                  *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/
/*! \file dbo_cmdc_search.c
 *  \brief CMDC Plugin which handles search response.
 *
 *  Responsible for parsing search response received from CMDC-C, and inserting
 *  the data to search table.
 *
 *  \author Nagarjuna Emani
 *  \see dbo_cmdc_search.h, dbo_cmdc_db.h
 *
 */
/**
 * include files
 */
#include "type.h"
#include "system_common.h"
#include "ucos.h"
#include "xtvtypes.h"

/* API40 Includes */
#include "apitype.h"
#include "memcfg.h"
#include "locator.h"
#include "apidbm.h"
#include "apixdbg.h"
#include "apicdb.h"
#include "apisienq.h"

#include "gsa.h"
#include "gs_common.h"
#include "diag_log.h"
#include "content_util.h"

#include "sqlite3.h"
#include "cdbconfig.h"
#include "cdbcomn.h"


#include "dp_api.h"
#include "dp_db_search.h"
#include "dbo_cmdc_log.h"
#include "systemitc_common.h"
#include "systemitc_api.h"
#include "dp_db_planner.h"
#include "dbo_plugin_if.h"
#include "dbo_search.h"
#include "dbo_cmdc_db.h"
#include "dbo_cmdc_task.h"
#include "dbo_cmdc_search.h"
#include "dbo_cmdc_grid_list.h"
#include "db_client_api.h"
#include "event_db.h"
#include "db_util.h"
#include "dbo_cfg.h"
#include "dbo_cmdc_memdbg.h"
#include "dp_internal.h"
#include "dbo_search_handler.h"
#include "dbo_db_conn_pool.h"


/**
 * defines
 */
#define DBO_CMDC_NUM_GENRE_SUBGENRE_PARAMS  (2)
#define ABSOLUTE_VALUE(X)   (((X) < 0) ? -(X) : (X))
#define DBO_CMDC_MAX_RETRIEVAL_FILTERS      (4U)

#define LIMIT_TO_MAX_VALUE(value, max_value)    (((value) > (max_value)) ? \
                                                 (max_value) : \
                                                 (value) \
                                                 )


/**
 * local defines
 */
#define IS_FILTER_SET(high_mask, low_mask, filter)   (\
                        ((FILTER_MASK(high_mask, low_mask) & filter) == filter) \
                        )
                        

/**
 * typedefs
 */
typedef SYSTEM_STATUS (*DBO_CMDC_UPDATE_CONTENT_LIST_PROP_HDLR)(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    );


/**
 * static function prototypes
 */
static SYSTEM_STATUS ExtractThumbnailURL(
                                    CMDC_API_Object_Handle  content_obj_hndl,
                                    uint8_t                 *thumbnail_url_str,
                                    ULONG                   *thumbnail_url_str_len
                                    );

static SYSTEM_STATUS InsertGroupSearchResultIntoDB(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    );

static SYSTEM_STATUS InsertSISearchResultIntoDB(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    );

static SYSTEM_STATUS InsertVODSearchResultIntoDB(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    );

static SYSTEM_STATUS GetCMDCContentIdStr(CMDC_API_Object_Handle content_obj_hndl,
                                         uint8_t                *content_id_str);

static SYSTEM_STATUS GetCMDCContentInstanceIdStr(
                                    CMDC_API_Object_Handle  content_obj_hndl,
                                    uint8_t                 *content_inst_id_str
                                    );

static void CreateVODGroupContentIdentifier(
                                    CMDC_API_Object_Handle  content_obj_hndl,
                                    uint8_t                 *content_identifier,
                                    CU_CONTENT_TYPE         content_type
                                    );

static void CreateLTVContentIdentifier(
                                    CMDC_API_Object_Handle  content_obj_hndl,
                                    uint8_t                 *content_identifier
                                    );

static SYSTEM_STATUS GetCMDCDVBEventRef(CMDC_API_Object_Handle  content_obj_hndl,
                                        DVB_EVENT_REF           *dvb_event_ref
                                        );

static SYSTEM_STATUS GetParentGroupIdStr(CMDC_API_Object_Handle content_obj_hndl,
                                         uint8_t                *group_id_str);

static SYSTEM_STATUS CreateParentGroupContentIdentifier(
                                CMDC_API_Object_Handle  content_obj_hndl,
                                UBYTE                 *group_identifier_str,
                                ULONG                 *group_identifier_str_len
                                );

static SYSTEM_STATUS InsertSearchResultInDB(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    uint32_t                    object_indx,
                                    uint32_t                    num_elems_recvd
                                    );

static SYSTEM_STATUS ExtractAndInsertCMDCResultsToDB(
                                            CMDC_API_Object_Handle  obj_handle,
                                            uint32_t                property_id,
                                            DBO_SEARCH_PLUGIN_INFO  *plugin_info,
                                            uint32_t                num_elems_req
                                            );

static SYSTEM_STATUS GetContentObjHdlAndPropId(
                                    CMDC_API_Object_Handle      response_hndl,
                                    CMDC_API_Retrieval_Type_t   retrieval_type,
                                    CMDC_API_Object_Handle      *object_hndl,
                                    uint32_t                    *property_id
                                    );

static SYSTEM_STATUS UpdateContentListResultstoDB(
                                    DBO_CMDC_REQ_RESPONSE_INFO  *cmdc_resp_info,
                                    DBO_SEARCH_PLUGIN_INFO      *plugin_info
                                    );

static SYSTEM_STATUS UpdateContentListStartTime(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    );

static SYSTEM_STATUS UpdateContentListDuration(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    );

static SYSTEM_STATUS UpdateContentListTitle(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    );

static SYSTEM_STATUS UpdateContentListEpisodeTitle(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    );

static SYSTEM_STATUS UpdateContentListEventSynopsis(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    );

static SYSTEM_STATUS UpdateContentListGenre(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    );

static SYSTEM_STATUS UpdateContentListParentalRating(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    );

static SYSTEM_STATUS UpdateContentListStarRating(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    );

static SYSTEM_STATUS UpdateContentListExhibitionTime(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    );

static SYSTEM_STATUS UpdateContentListUserNibbles(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    );

static SYSTEM_STATUS UpdateContentListParentGroupIdentifier(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    );

static SYSTEM_STATUS UpdateContentListCollapseLoc(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    );

static SYSTEM_STATUS UpdateContentListProdYear(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    );

static SYSTEM_STATUS UpdateContentListResultAttrib(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    );

static SYSTEM_STATUS UpdateContentListSeriesId(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    );

static SYSTEM_STATUS UpdateContentListGroupType(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    );

static SYSTEM_STATUS UpdateContentListTNURL(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    );

static SYSTEM_STATUS ExpandResponseCacheBlock(
                                    uint32_t                start_indx,
                                    uint32_t                end_indx,
                                    SYSTEMSTRING_Handle     start_indx_locator,
                                    SYSTEMSTRING_Handle     end_indx_locator,
                                    DBO_CMDC_CACHE_BLOCK    *cache_block
                                   );

static void DeleteCacheBlockRecords(
                                DBO_CMDC_CACHE_BLOCK        *cache_block,
                                DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                );

static DBO_CMDC_CACHE_BLOCK *AllocateCacheBlock(
                                DBO_CMDC_SEARCH_INFO        *cmdc_search_info,
                                DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                );

static SYSTEM_STATUS UpdateResponseCacheBlock(
                                uint32_t                    start_indx,
                                uint32_t                    end_indx,
                                SYSTEMSTRING_Handle         start_indx_locator,
                                SYSTEMSTRING_Handle         end_indx_locator,
                                DBO_CMDC_SEARCH_INFO        *cmdc_search_info,
                                DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                               );

static void DBO_CMDC_ReqResponseCb(CMDC_API_Notify_Response_t   *response);

static void DBO_CMDC_AlarmCallback(SYSTEMALARM_ALARM_HANDLE alarm_hndl,
                                   uint32_t                 user_data_handle
                                   );

static SYSTEM_STATUS MakeOnDemandPaginationQuery(
                                uint32_t                    num_results_ondemand,
                                DBO_CMDC_SEARCH_INFO        *cmdc_search_info,
                                DBO_CMDC_PAGINATION_PARAMS  *pagination_params
                                );

static uint32_t MatchRequestEndIndexWithCache(
                                uint32_t                    req_end_indx,
                                uint32_t                    total_available,
                                DBO_CMDC_CACHE_BLOCK        *cache_block,
                                DBO_CMDC_PAGINATION_PARAMS  *pagination_params
                                );

static SYSTEM_STATUS MakeOnDemandPaginationQuery(
                                uint32_t                    num_results_ondemand,
                                DBO_CMDC_SEARCH_INFO        *cmdc_search_info,
                                DBO_CMDC_PAGINATION_PARAMS  *pagination_params
                                );

static void DBO_CMDC_ProcessCMDCResponse(void *handler_param);

static void DBO_CMDC_ProcessSearchTimeout(void *handler_param);

static SYSTEM_STATUS DBO_CMDC_ProcessContentListResponse(
                                    DBO_CMDC_REQ_RESPONSE_INFO  *cmdc_resp_info,
                                    DBO_SEARCH_PLUGIN_INFO      *plugin_info
                                    );
/**
 * global variables
 */
CMDC_API_Client_Handle g_dbo_cmdc_client_hndl;


/**
 * static variables
 */
static DBO_CMDC_UPDATE_CONTENT_LIST_PROP_HDLR f_dbo_cmdc_generic_list_resp[] = {
                                                    UpdateContentListStartTime,
                                                    UpdateContentListDuration,
                                                    UpdateContentListTitle,
                                                    UpdateContentListGenre,
                                                    UpdateContentListParentalRating,
                                                    UpdateContentListStarRating,
                                                    UpdateContentListExhibitionTime,
                                                    UpdateContentListUserNibbles,
                                                    UpdateContentListParentGroupIdentifier,
                                                    UpdateContentListCollapseLoc,
                                                    UpdateContentListProdYear,
                                                    UpdateContentListResultAttrib,
                                                    UpdateContentListSeriesId,
                                                    UpdateContentListGroupType,
                                                    UpdateContentListTNURL,
                                                    UpdateContentListEpisodeTitle,
                                                    UpdateContentListEventSynopsis,
                                                    NULL
                                                    };

static uint32_t f_dbo_cmdc_search_prop_list[] =
{
    CMDC_API_PROPERTY_CONTENT_I_TYPE,
    CMDC_API_PROPERTY_CONTENT_B_ADULT,
    CMDC_API_PROPERTY_CONTENT_I_SOURCE,
    CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_PARENTAL_RATING,
    CMDC_API_PROPERTY_CONTENT_S_TITLE,
    CMDC_API_PROPERTY_CONTENT_S_GENRE,
    CMDC_API_PROPERTY_CONTENT_I_SERIES_ID,
    CMDC_API_PROPERTY_CONTENT_I_DURATION,
    CMDC_API_PROPERTY_CONTENT_I_SEASON_NUMBER,
    CMDC_API_PROPERTY_CONTENT_I_EPISODE_NUMBER,
    CMDC_API_PROPERTY_CONTENT_S_COLLAPSING_LOCATOR,
    CMDC_API_PROPERTY_CONTENT_SYSTIME_BROADCAST_DATETIME,
    CMDC_API_PROPERTY_CONTENT_S_USER_NIBBLES,
    CMDC_API_PROPERTY_CONTENT_I_STAR_RATING,
    CMDC_API_PROPERTY_CONTENT_I_VIDEO_FORMAT,
    CMDC_API_PROPERTY_CONTENT_SYSLOC_INSTANCE_IDENTIFIER,
    CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER,
    CMDC_API_PROPERTY_CONTENT_I_PRODUCTION_YEAR,
    CMDC_API_PROPERTY_CONTENT_OBJECT_MEDIA,
    CMDC_API_PROPERTY_CONTENT_S_LOCATOR,
    CMDC_API_PROPERTY_CONTENT_SYSLOC_PARENT_GROUP_ID,
    CMDC_API_PROPERTY_CONTENT_I_GROUP_TYPE,
    CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID,
    CMDC_API_PROPERTY_CONTENT_B_CATCH_UP,
    CMDC_API_PROPERTY_CONTENT_SYSTIME_EXHIBITION_DATETIME,
    CMDC_API_PROPERTY_CONTENT_SYSLOC_CHANNEL,
    CMDC_API_PROPERTY_CONTENT_S_EPISODE_TITLE
};

static uint32_t f_dbo_cmdc_grid_prop_list[] =
{
    CMDC_API_PROPERTY_CONTENT_I_SOURCE,
    CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_PARENTAL_RATING,
    CMDC_API_PROPERTY_CONTENT_S_TITLE,
    CMDC_API_PROPERTY_CONTENT_S_GENRE,
    CMDC_API_PROPERTY_CONTENT_I_SERIES_ID,
    CMDC_API_PROPERTY_CONTENT_I_DURATION,
    CMDC_API_PROPERTY_CONTENT_I_SEASON_NUMBER,
    CMDC_API_PROPERTY_CONTENT_SYSTIME_BROADCAST_DATETIME,
    CMDC_API_PROPERTY_CONTENT_S_USER_NIBBLES,
    CMDC_API_PROPERTY_CONTENT_I_STAR_RATING,
    CMDC_API_PROPERTY_CONTENT_SYSLOC_INSTANCE_IDENTIFIER,
    CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER,
    CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID,
    CMDC_API_PROPERTY_CONTENT_B_CATCH_UP,
    CMDC_API_PROPERTY_CONTENT_SYSLOC_CHANNEL,
};

static CMDC_API_PropertyCollection_Handle f_dbo_cmdc_search_prop_handle = CMDC_API_INVALID_HANDLE;
static CMDC_API_PropertyCollection_Handle f_dbo_cmdc_grid_prop_handle = CMDC_API_INVALID_HANDLE;


/*******************************************************************************
 *
 *  Function Name : GetCMDCContentIdStr
 *  Description   : This function retrieves contentId of the content from CMDC-C
 *                  in system-locator format, and extracts it to plain-string
 *                  from system-locator.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in-out]content_id_str - contentId in plain-string format.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - when able to get contentId in plain-string
 *                  format.
 *                  DP_API_STATUS_NOT_OK - otherwise.
 *
 ******************************************************************************/
static SYSTEM_STATUS GetCMDCContentIdStr(CMDC_API_Object_Handle content_obj_hndl,
                                         uint8_t                *content_id_str)
{
    uint32_t                num_result_elems = 1U;
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           sysloc_status = SYSTEMLOCATOR_STATUS_FAILED;
    SYSTEMLOCATOR_Handle    content_id_loc = SYSTEMLOCATOR_NULL_HANDLE;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    CMDC_API_Create_PropertyLocator(content_obj_hndl,
                                    CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER,
                                    0U,
                                    &num_result_elems,
                                    &content_id_loc);

    if((SYSTEMLOCATOR_NULL_HANDLE != content_id_loc) &&
       (SYSTEMLOCATOR_ILLEGAL_HANDLE != content_id_loc))
    {
        sysloc_status = SYSTEMLOCATOR_GetStringProperty(content_id_loc,
                                                        SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                                        MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
                                                        content_id_str);
        if(SYSTEMLOCATOR_STATUS_OK == sysloc_status)
        {
            ret_status = DP_API_STATUS_OK;
        }
        else
        {
            DBO_CMDC_LOG_ERROR(("SYSTEMLOCATOR_GetStringProperty failed, status = 0x%X",
                                sysloc_status));
        }

        SYSTEMLOCATOR_Delete(content_id_loc);
        content_id_loc = SYSTEMLOCATOR_NULL_HANDLE;
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : GetCMDCContentInstanceIdStr
 *  Description   : This function retrieves contentInstanceId of the content
 *                  from CMDC-C in system-locator format, and extracts it to
 *                  plain-string from system-locator.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in-out]content_inst_id_str - contentInstanceId in
 *                  plain-string format.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - when able to get contentInstanceId in
 *                  plain-string format.
 *                  DP_API_STATUS_NOT_OK - otherwise.
 *
 ******************************************************************************/
static SYSTEM_STATUS GetCMDCContentInstanceIdStr(
                                    CMDC_API_Object_Handle  content_obj_hndl,
                                    uint8_t                 *content_inst_id_str
                                    )
{
    uint32_t                num_result_elems = 1U;
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           sysloc_status = SYSTEMLOCATOR_STATUS_FAILED;
    SYSTEMLOCATOR_Handle    content_id_loc = SYSTEMLOCATOR_NULL_HANDLE;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    CMDC_API_Create_PropertyLocator(content_obj_hndl,
                                    CMDC_API_PROPERTY_CONTENT_SYSLOC_INSTANCE_IDENTIFIER,
                                    0U,
                                    &num_result_elems,
                                    &content_id_loc);

    if((SYSTEMLOCATOR_NULL_HANDLE != content_id_loc) &&
       (SYSTEMLOCATOR_ILLEGAL_HANDLE != content_id_loc))
    {
        sysloc_status = SYSTEMLOCATOR_GetStringProperty(content_id_loc,
                                                        SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                                        MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
                                                        content_inst_id_str);
        if(SYSTEMLOCATOR_STATUS_OK == sysloc_status)
        {
            ret_status = DP_API_STATUS_OK;
        }
        else
        {
            DBO_CMDC_LOG_ERROR(("SYSTEMLOCATOR_GetStringProperty failed, status = 0x%X",
                                sysloc_status));
        }

        SYSTEMLOCATOR_Delete(content_id_loc);
        content_id_loc = SYSTEMLOCATOR_NULL_HANDLE;
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : CreateVODGroupContentIdentifier
 *  Description   : This function retrieves both contentId and contentInstanceId
 *                  of the content from CMDC-C in system-locator, and extracts
 *                  them to plain-string format. And finally using CU module it
 *                  creates contentIdentifier for VOD/GROUP content.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in-out]content_identifier - contentIdentifier generated by
 *                  by content-utility module.
 *                  [in]content_type - type of the content VOD/GROUP.
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void CreateVODGroupContentIdentifier(
                                    CMDC_API_Object_Handle  content_obj_hndl,
                                    uint8_t                 *content_identifier,
                                    CU_CONTENT_TYPE         content_type
                                    )
{
    UBYTE                   content_id_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    UBYTE                   content_instance_id_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    STATUS                  cu_status = NOT_OK;
    SYSTEM_STATUS           int_status = DP_API_STATUS_NOT_OK;
    CU_CONTENT_REFERENCE    content_ref = {0};

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    int_status = GetCMDCContentIdStr(content_obj_hndl,
                                     content_id_str);
    if(DP_API_STATUS_OK == int_status)
    {
        int_status = GetCMDCContentInstanceIdStr(content_obj_hndl,
                                                 content_instance_id_str);
        if(DP_API_STATUS_OK == int_status)
        {
            content_ref.content_id = content_id_str;
            content_ref.content_instance_id = content_instance_id_str;
            content_ref.other_identifier = NULL;

            cu_status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_CMDC,
                                                   content_type,
                                                   (void *)&content_ref,
                                                   (uint8_t *)content_identifier,
                                                   MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
            if(OK != cu_status)
            {
                DBO_CMDC_LOG_ERROR(("CU_CreateContentIdentifier failed, status = 0x%X",
                                    cu_status));
            }
        }
        else
        {
            DBO_CMDC_LOG_ERROR(("GetCMDCContentInstanceIdStr failed, status = 0x%X",
                                int_status));
        }
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("GetCMDCContentIdStr failed, status = 0x%X",
                            int_status));
    }

    DBO_CMDC_LOG_FN_EXIT(cu_status);
    return;
}


/*******************************************************************************
 *
 *  Function Name : CreateLTVContentIdentifier
 *  Description   : This function retrieves contentId, contentInstanceId and
 *                  DVB-quadraplet from CMDC-C, and extracts them to plain-
 *                  string format. And finally using CU module this function
 *                  creates contentIdentifier for LTV content.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in-out]content_identifier - contentIdentifier generated by
 *                  by content-utility module.
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void CreateLTVContentIdentifier(
                                    CMDC_API_Object_Handle  content_obj_hndl,
                                    uint8_t                 *content_identifier
                                    )
{
    UBYTE                   content_id_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    UBYTE                   content_instance_id_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    STATUS                  cu_status = NOT_OK;
    DVB_EVENT_REF           event_ref = {0U};
    SYSTEM_STATUS           int_status = DP_API_STATUS_NOT_OK;
    CU_CONTENT_REFERENCE    content_ref = {0};

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    int_status = GetCMDCContentIdStr(content_obj_hndl,
                                     content_id_str);
    if(DP_API_STATUS_OK == int_status)
    {
        int_status = GetCMDCContentInstanceIdStr(content_obj_hndl,
                                                 content_instance_id_str);
        if(DP_API_STATUS_OK == int_status)
        {
            int_status = GetCMDCDVBEventRef(content_obj_hndl, &event_ref);
            if(DP_API_STATUS_OK == int_status)
            {
                content_ref.content_id = content_id_str;
                content_ref.content_instance_id = content_instance_id_str;
                content_ref.other_identifier = (void*)&event_ref;

                cu_status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_CMDC,
                                                       CU_CONTENT_TYPE_LINEAR,
                                                       (void *)&content_ref,
                                                       content_identifier,
                                                       MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                if(OK != cu_status)
                {
                    DBO_CMDC_LOG_ERROR(("CU_CreateContentIdentifier failed, "
                                        "status = 0x%X", cu_status));
                }
            }
            else
            {
                DBO_CMDC_LOG_ERROR(("GetCMDCDVBEventRef failed, status = 0x%X",
                                    int_status));
            }
        }
        else
        {
            DBO_CMDC_LOG_ERROR(("GetCMDCContentInstanceIdStr failed, status = 0x%X",
                                int_status));
        }
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("GetCMDCContentIdStr failed, status = 0x%X",
                            int_status));
    }

    DBO_CMDC_LOG_FN_EXIT(0);
    return;
}


/*******************************************************************************
 *
 *  Function Name : GetCMDCDVBEventRef
 *  Description   : This function retrieves DVB triplet of the service/channel
 *                  this content belong to, and also event-id of the content from
 *                  CMDC-C. Service/channel information will be in system-locator
 *                  format, hence extraction from system-locator to DVB Triplet
 *                  is done here. Finally DVB Triplet and eventId will be formed
 *                  as DVB Quadraplet.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in-out]dvb_event_ref - DVB Quadraplet formed.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - when able to form DVB Quadraplet.
 *                  DP_API_STATUS_NOT_OK - otherwise.
 *
 *  TODO          : Extraction of DVB-Triplet can be re-used from
 *                  dbo_cmdc_grid_list.c.
 ******************************************************************************/
static SYSTEM_STATUS GetCMDCDVBEventRef(CMDC_API_Object_Handle  content_obj_hndl,
                                        DVB_EVENT_REF           *dvb_event_ref
                                        )
{
    uint32_t                num_result_elems = 1U;
    uint32_t                int_prop_data = 0U;
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEMLOCATOR_Handle    channel_loc_hndl = SYSTEMLOCATOR_NULL_HANDLE;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    (void)CMDC_API_Create_PropertyLocator(content_obj_hndl,
                                          CMDC_API_PROPERTY_CONTENT_SYSLOC_CHANNEL,
                                          0U,
                                          &num_result_elems,
                                          &channel_loc_hndl);

    if((SYSTEMLOCATOR_NULL_HANDLE != channel_loc_hndl) &&
       (SYSTEMLOCATOR_ILLEGAL_HANDLE != channel_loc_hndl)
      )
    {
        (void)SYSTEMLOCATOR_GetIntegerProperty(channel_loc_hndl,
                                               SYSTEMLOCATOR_PROPID_I_SERVICE_ID,
                                               &int_prop_data);

        dvb_event_ref->service_id = int_prop_data;

        int_prop_data = 0U;
        (void)SYSTEMLOCATOR_GetIntegerProperty(channel_loc_hndl,
                                               SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,
                                               &int_prop_data);

        dvb_event_ref->transport_stream_id = int_prop_data;

        int_prop_data = 0U;
        (void)SYSTEMLOCATOR_GetIntegerProperty(channel_loc_hndl,
                                               SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,
                                               &int_prop_data);

        dvb_event_ref->original_network_id = int_prop_data;

        num_result_elems = 1U;
        int_prop_data = 0U;
        cmdc_status = CMDC_API_Get_PropertyInt(content_obj_hndl,
                                               CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID,
                                               0U,
                                               &num_result_elems,
                                               &int_prop_data);

        if(CMDC_API_STATUS_OK == cmdc_status)
        {
            dvb_event_ref->event_id = int_prop_data;
            ret_status = DP_API_STATUS_OK;
        }
        else
        {
            DBO_CMDC_LOG_ERROR(("Failed to get DVB event id - status 0x%x", cmdc_status));
        }

        DBO_CMDC_LOG_INFO3(("[EID 0x%x-SID 0x%x-TSID 0x%x-NID 0x%x]", dvb_event_ref->event_id, dvb_event_ref->service_id,
                                                dvb_event_ref->transport_stream_id, dvb_event_ref->original_network_id));

        SYSTEMLOCATOR_Delete(channel_loc_hndl);
        channel_loc_hndl = SYSTEMLOCATOR_NULL_HANDLE;
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : GetParentGroupIdStr
 *  Description   : This function retrieves contentId of the group this content
 *                  belongs to, from CMDC-C in system-locator format and extracts
 *                  it to plain-string from system-locator.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in-out]group_id_str - parent group contentId in plain-string
 *                  format.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - when able to get parent group contentId
 *                  in plain-string format.
 *                  DP_API_STATUS_NOT_OK - otherwise.
 *
 ******************************************************************************/
static SYSTEM_STATUS GetParentGroupIdStr(CMDC_API_Object_Handle content_obj_hndl,
                                         uint8_t                *group_id_str)
{
    uint32_t                num_result_elems = 1U;
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           sysloc_status = SYSTEMLOCATOR_STATUS_FAILED;
    SYSTEMLOCATOR_Handle    group_id_loc = SYSTEMLOCATOR_NULL_HANDLE;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    CMDC_API_Create_PropertyLocator(content_obj_hndl,
                                    CMDC_API_PROPERTY_CONTENT_SYSLOC_PARENT_GROUP_ID,
                                    0U,
                                    &num_result_elems,
                                    &group_id_loc);

    if((SYSTEMLOCATOR_NULL_HANDLE != group_id_loc) &&
       (SYSTEMLOCATOR_ILLEGAL_HANDLE != group_id_loc))
    {
        sysloc_status = SYSTEMLOCATOR_GetStringProperty(group_id_loc,
                                                        SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                                        (MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN - 1),
                                                        group_id_str);
        if(SYSTEMLOCATOR_STATUS_OK == sysloc_status)
        {
            ret_status = DP_API_STATUS_OK;
        }
        else
        {
            DBO_CMDC_LOG_ERROR(("SYSTEMLOCATOR_GetStringProperty failed, status = 0x%X",
                                sysloc_status));
        }

        SYSTEMLOCATOR_Delete(group_id_loc);
        group_id_loc = SYSTEMLOCATOR_NULL_HANDLE;
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : CreateParentGroupContentIdentifier
 *  Description   : This function retrieves contentId of the group this content
 *                  belongs to from CMDC-C in system-locator format, and extracts
 *                  them to plain-string format. And finally using CU module it
 *                  creates contentIdentifier for parentGroupId.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in-out]group_identifier_str - contentIdentifier generated by
 *                  by content-utility module.
 *                  [in-out]group_identifier_str_len - length of the parent group
 *                  contentIdentifier.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - when able to form contentIdentifier for
 *                  parent group.
 *                  DP_API_STATUS_NOT_OK - otherwise.
 *
 ******************************************************************************/
static SYSTEM_STATUS CreateParentGroupContentIdentifier(
                                CMDC_API_Object_Handle  content_obj_hndl,
                                UBYTE                 *group_identifier_str,
                                ULONG                 *group_identifier_str_len
                                )
{
    STATUS                  cu_status = ERROR;
    uint8_t                 group_id_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    CU_CONTENT_REFERENCE    content_ref = {0};

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    ret_status = GetParentGroupIdStr(content_obj_hndl,
                                     group_id_str);
    if(DP_API_STATUS_OK == ret_status)
    {
        /** Currently CMDC returns only content_id of the parent group content.
         * But application needs to pass both content-id and instance-id for
         * content-detail RMD query. This is a work around where content-id value
         * is filled for instance-id also. Once the proper mechanism to fetch
         * both are available from server, this work around should be removed.
         */
        content_ref.content_id = group_id_str;
        content_ref.content_instance_id = group_id_str;
        content_ref.other_identifier = NULL;

        cu_status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_CMDC,
                                               CU_CONTENT_TYPE_GROUP,
                                               (void *)&content_ref,
                                               group_identifier_str,
                                               MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
        if(OK == cu_status)
        {
            *group_identifier_str_len = strlen((const char *)group_identifier_str);
            ret_status = DP_API_STATUS_OK;
        }
        else
        {
            *group_identifier_str = '\0';
            *group_identifier_str_len = 0U;
            DBO_CMDC_LOG_ERROR(("CU_CreateContentIdentifier failed, status = 0x%X",
                                cu_status));
        }
    }
    else
    {
        DBO_CMDC_LOG_WARN(("GetParentGroupIdStr failed, status = 0x%X",
                           ret_status));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : UpdateContentListParentalRating
 *  Description   : This function retrieves parental-rating of the content from
 *                  CMDC-C. There can be multiple parental ratings associated
 *                  with a content, but in this function we extracts only one
 *                  value. At first object handle for parentalRating is retrieved
 *                  from CMDC-C, and using parentalRating object handle rating
 *                  value is retrieved.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]parental_rating - parental-rating of the content.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - when able to get parental-rating of the
 *                  content.
 *                  DP_API_STATUS_NOT_OK - otherwise.
 *
 *  TODO          : Currently this function supports extraction of one parental.
 *                  rating value. But there can be multiple parental ratings for
 *                  a content. Extraction of multiple values to be supported
 *                  if needed in future.
 ******************************************************************************/
SYSTEM_STATUS DBO_CMDC_GetParentalRating(
                                        CMDC_API_Object_Handle  content_obj_hndl,
                                        uint32_t                *parental_rating
                                        )
{
    ULONG                   indx = 0U;
    uint32_t                num_parental_ratings = 0U;
    uint32_t                num_result_elems = 0U;
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Object_Handle  parental_rating_obj_hndl = CMDC_API_INVALID_HANDLE;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    CMDC_API_Get_PropertyCount(content_obj_hndl,
                               CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_PARENTAL_RATING,
                               &num_parental_ratings);

    for(indx = 0U; indx < num_parental_ratings; ++indx)
    {
        num_result_elems = 1U;
        parental_rating_obj_hndl = CMDC_API_INVALID_HANDLE;

        cmdc_status = CMDC_API_Get_PropertyObject(content_obj_hndl,
                                                  CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_PARENTAL_RATING,
                                                  indx,
                                                  &num_result_elems,
                                                  &parental_rating_obj_hndl);

        if((CMDC_API_STATUS_OK == cmdc_status) &&
           (CMDC_API_INVALID_HANDLE != parental_rating_obj_hndl))
        {
            num_result_elems = 1U;
            cmdc_status = CMDC_API_Get_PropertyInt(parental_rating_obj_hndl,
                                                   CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_RATING,
                                                   0U,
                                                   &num_result_elems,
                                                   parental_rating);

            if(CMDC_API_STATUS_OK == cmdc_status)
            {
                ret_status = DP_API_STATUS_OK;
                break;
            }
        }
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : GetContentBits
 *  Description   : This function retrives userNibbles of the content in integer
 *                  format from system-string. First plain-string is extracted
 *                  from system-string and then 2byte hexa-decimal plain-string
 *                  is converted to integer format.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [out]content_info - user-nibbles in integer format.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - when able to retrieve userNibbles.
 *                  DP_API_STATUS_NOT_OK - otherwise.
 *
 ******************************************************************************/
SYSTEM_STATUS GetContentBits(SYSTEMSTRING_Handle    string_handle,
                             UBYTE                  *content_info)
{
    UBYTE           higher_nibble = 0U;
    UBYTE           lower_nibble = 0U;
    uint8_t         user_nibbles[2] = {0, 0};
    uint32_t        user_nibbles_len = 0U;
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS   sysstr_status = SYSTEMSTRING_STATUS_FAILED;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    sysstr_status = SYSTEMSTRING_GetBytes(string_handle,
                                          SYSTEMSTRING_ENCODING_UNCHANGED,
                                          2U,
                                          &user_nibbles_len,
                                          user_nibbles);
    if(SYSTEMSTRING_STATUS_OK == sysstr_status)
    {
        /* Converting Hexa-decimal encoded value to Integer value */
        higher_nibble = DB_UTIL_HexByteToDecimal((UBYTE)user_nibbles[0]);
        lower_nibble = DB_UTIL_HexByteToDecimal((UBYTE)user_nibbles[1]);

        /* Fit both nibbles in uint8_t */
        *content_info = ((higher_nibble << 4) | lower_nibble);
        ret_status = DP_API_STATUS_OK;
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("SYSTEMSTRING_GetBytes failed, status = 0x%X",
                            sysstr_status));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : ExtractThumbnailURL
 *  Description   : This function retrieves thumbnailURL of the content from
 *                  CMDC-C in systemstring format, and plain-string is extracted
 *                  from system-string. There can be multiple media associated
 *                  with a content, but based on project configuration in cfg
 *                  a different media(poster/box-cover/thumbnail) can be associated
 *                  as thumbnail media. So in this function all media is iterated
 *                  to filter out the configured/required media type.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [out]thumbnail_url_str - thumbnail media URL in plain-string.
 *                  [out]thumbnail_url_str_len - thumbnail media URL length.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - when able to retrieve thumbnail URL.
 *                  DP_API_STATUS_NOT_OK - otherwise.
 *
 ******************************************************************************/
static SYSTEM_STATUS ExtractThumbnailURL(
                                    CMDC_API_Object_Handle  content_obj_hndl,
                                    uint8_t                 *thumbnail_url_str,
                                    ULONG                   *thumbnail_url_str_len
                                    )
{
    uint32_t                indx = 0U;
    uint32_t                num_media = 0U;
    uint32_t                num_result_elems = 1U;
    uint32_t                thumbnail_url_type = CMDC_API_PB_MEDIA_TYPE_UNDEF;
    uint32_t                cfg_thumbnail_url_type = DBO_PLUGIN_GET_CMDC_THUMBNAIL_URL_TYPE();
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEMSTRING_Handle     thumbnail_url_hndl = SYSTEMSTRING_NULL_HANDLE;
    CMDC_API_Object_Handle  media_obj_hndl = CMDC_API_INVALID_HANDLE;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    (void)CMDC_API_Get_PropertyCount(content_obj_hndl,
                                     CMDC_API_PROPERTY_CONTENT_OBJECT_MEDIA,
                                     &num_media);

    for(indx = 0U; indx < num_media; indx++)
    {
        num_result_elems = 1U;
        media_obj_hndl = CMDC_API_INVALID_HANDLE;
        (void)CMDC_API_Get_PropertyObject(content_obj_hndl,
                                          CMDC_API_PROPERTY_CONTENT_OBJECT_MEDIA,
                                          indx,
                                          &num_result_elems,
                                          &media_obj_hndl);

        if(CMDC_API_INVALID_HANDLE != media_obj_hndl)
        {
            num_result_elems = 1U;
            thumbnail_url_type = CMDC_API_PB_MEDIA_TYPE_UNDEF;
            (void)CMDC_API_Get_PropertyInt(media_obj_hndl,
                                           CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE,
                                           0U,
                                           &num_result_elems,
                                           &thumbnail_url_type);

            if(cfg_thumbnail_url_type == thumbnail_url_type)
            {
                num_result_elems = 1U;
                (void)CMDC_API_Create_PropertyString(media_obj_hndl,
                                                     CMDC_API_PROPERTY_MEDIA_S_URI,
                                                     0U,
                                                     &num_result_elems,
                                                     &thumbnail_url_hndl);

                if(SYSTEMSTRING_NULL_HANDLE != thumbnail_url_hndl)
                {
                    break;
                }
            }
        }
        else
        {
            DBO_CMDC_LOG_ERROR(("CMDC_API_Get_PropertyObject failed for media"));
        }
    }

    if(SYSTEMSTRING_NULL_HANDLE != thumbnail_url_hndl)
    {
        ret_status = DBO_CMDC_SystemStringGetBytes(thumbnail_url_hndl,
                                                   thumbnail_url_str,
                                                   DBO_CMDC_MAX_GENERIC_STRING_LEN,
                                                   (ULONG *)thumbnail_url_str_len
                                                   );

        SYSTEMSTRING_Destroy(thumbnail_url_hndl);
        thumbnail_url_hndl = SYSTEMSTRING_NULL_HANDLE;
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : InsertGroupSearchResultIntoDB
 *  Description   : This function iterates through list of function pointers
 *                  that are registered for retrieveing various GROUP content
 *                  properties. Failure to retrieve one property will break the
 *                  chain, but currently all functions are returing SUCCESS
 *                  status even though they failed to retrieve a property.
 *                  It is the responsibility of the application in deciding the
 *                  behaviour if they encounter any missing propertie(s).
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, even when failed to retrieve some
 *                  properties.
 *
 ******************************************************************************/
static SYSTEM_STATUS InsertGroupSearchResultIntoDB(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    )
{
    SYSTEM_STATUS                           ret_status = DP_API_STATUS_NOT_OK;
    DBO_CMDC_UPDATE_CONTENT_LIST_PROP_HDLR  *resp_chain = f_dbo_cmdc_generic_list_resp;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    while(NULL != *resp_chain)
    {
        ret_status = (*resp_chain++)(content_obj_hndl,
                                     plugin_int_info);
        if(DP_API_STATUS_OK != ret_status)
        {
            break;
        }
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : InsertGroupSearchResultIntoDB
 *  Description   : This function iterates through list of function pointers
 *                  that are registered for retrieveing various SI/LTV content
 *                  properties. Failure to retrieve one property will break the
 *                  chain, but currently all functions are returing SUCCESS
 *                  status even though they failed to retrieve a property.
 *                  It is the responsibility of the application in deciding the
 *                  behaviour if they encounter any missing propertie(s).
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, even when failed to retrieve some
 *                  properties.
 *
 ******************************************************************************/
static SYSTEM_STATUS InsertSISearchResultIntoDB(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    )
{
    SYSTEM_STATUS                           ret_status = DP_API_STATUS_NOT_OK;
    DBO_CMDC_UPDATE_CONTENT_LIST_PROP_HDLR  *resp_chain = f_dbo_cmdc_generic_list_resp;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    while(NULL != *resp_chain)
    {
        ret_status = (*resp_chain++)(content_obj_hndl,
                                     plugin_int_info);
        if(DP_API_STATUS_OK != ret_status)
        {
            break;
        }
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : InsertGroupSearchResultIntoDB
 *  Description   : This function iterates through list of function pointers
 *                  that are registered for retrieveing various VOD content
 *                  properties. Failure to retrieve one property will break the
 *                  chain, but currently all functions are returing SUCCESS
 *                  status even though they failed to retrieve a property.
 *                  It is the responsibility of the application in deciding the
 *                  behaviour if they encounter any missing propertie(s).
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, even when failed to retrieve some
 *                  properties.
 *
 ******************************************************************************/
static SYSTEM_STATUS InsertVODSearchResultIntoDB(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    )
{
    SYSTEM_STATUS                           ret_status = DP_API_STATUS_NOT_OK;
    DBO_CMDC_UPDATE_CONTENT_LIST_PROP_HDLR  *resp_chain = f_dbo_cmdc_generic_list_resp;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    while(NULL != *resp_chain)
    {
        ret_status = (*resp_chain++)(content_obj_hndl,
                                     plugin_int_info);
        if(DP_API_STATUS_OK != ret_status)
        {
            break;
        }
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : CreateContentIdentifier
 *  Description   : This function creates contentIdentifier for various contents
 *                  (LTV/VOD/GROUP) with the help of content-utility module.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]content_type - type of the content(LTV/VOD/GROUP).
 *                  [in-out]content_identifier - contentIdentifier generated by
 *                  by content-utility module.
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void CreateContentIdentifier(CMDC_API_Object_Handle  content_obj_hndl,
                                    ULONG                   content_type,
                                    uint8_t                 *content_identifier
                                    )
{
    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    switch(content_type)
    {
        case CMDC_API_PB_CONTENT_SOURCE_VOD:
        {
            CreateVODGroupContentIdentifier(content_obj_hndl,
                                            content_identifier,
                                            CU_CONTENT_TYPE_VOD);
            DBO_CMDC_LOG_INFO1(("Source - VOD, content_identifier = %s",
                                content_identifier));
            break;
        }

        case CMDC_API_PB_CONTENT_SOURCE_GROUP:
        {
            CreateVODGroupContentIdentifier(content_obj_hndl,
                                            content_identifier,
                                            CU_CONTENT_TYPE_GROUP);
            DBO_CMDC_LOG_INFO1(("Source - GROUP, content_identifier = %s",
                                content_identifier));
            break;
        }

        case CMDC_API_PB_CONTENT_SOURCE_LTV:
        {
            CreateLTVContentIdentifier(content_obj_hndl,
                                       content_identifier);
            DBO_CMDC_LOG_INFO1(("Source - LTV, content_identifier = %s",
                                content_identifier));
            break;
        }

        default:
        {
            DBO_CMDC_LOG_ERROR(("Invalid content_type = 0x%X",
                                content_type));
            break;
        }
    }

    DBO_CMDC_LOG_FN_EXIT(0U);
    return;
}


/*******************************************************************************
 *
 *  Function Name : InsertSearchResultInDB
 *  Description   : This function extracts all properties of a single content
 *                  and is inserted into the database. Row Id of the content
 *                  is generated based on index at which this content is
 *                  received from server.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resouce.
 *                  [in]plugin_int_info - pointer to plugin internal data struct.
 *                  [in]object_indx - index number of the content.
 *                  [in]num_elems_recvd - number of contents returned from server.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to insert the content into DB.
 *                  DP_API_STATUS_NOT_OK - otherwise.
 *
 ******************************************************************************/
static SYSTEM_STATUS InsertSearchResultInDB(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    uint32_t                    object_indx,
                                    uint32_t                    num_elems_recvd
                                    )
{
    int                     row_indx = 0U;
    int                     sqlite_status = SQLITE_ERROR;
    uint8_t                 content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    uint32_t                num_result_elems = 1U;
    uint32_t                cmdc_source = CMDC_API_PB_CONTENT_SOURCE_UNDEF;
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    DBO_CONTENT_TYPE        content_type = DBO_CONTENT_TYPE_UNDEF;
    DBO_CMDC_SEARCH_INFO    *cmdc_search_info = NULL;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    do
    {
        (void)DP_SQLITE3_RESET(plugin_int_info->insert_prep_stmt_handle);
        (void)DP_SQLITE3_CLEAR_BINDINGS(plugin_int_info->insert_prep_stmt_handle);

        CMDC_API_Get_PropertyInt(content_obj_hndl,
                                 CMDC_API_PROPERTY_CONTENT_I_SOURCE,
                                 0U,
                                 &num_result_elems,
                                 &cmdc_source);

        switch(cmdc_source)
        {
            case CMDC_API_PB_CONTENT_SOURCE_LTV:
            {
                content_type = DBO_CONTENT_TYPE_CMDC_LTV;
                ret_status = InsertSISearchResultIntoDB(content_obj_hndl,
                                                        plugin_int_info);
                break;
            }

            case CMDC_API_PB_CONTENT_SOURCE_VOD:
            {
                content_type = DBO_CONTENT_TYPE_CMDC_VOD;
                ret_status = InsertVODSearchResultIntoDB(content_obj_hndl,
                                                         plugin_int_info);
                break;
            }

            case CMDC_API_PB_CONTENT_SOURCE_GROUP:
            {
                content_type = DBO_CONTENT_TYPE_CMDC_GROUP;
                ret_status = InsertGroupSearchResultIntoDB(content_obj_hndl,
                                                           plugin_int_info);
                break;
            }

            default:
                content_type = DBO_CONTENT_TYPE_UNDEF;
            break;
        }

        if(DP_API_STATUS_OK != ret_status)
        {
            DBO_CMDC_LOG_ERROR(("Not able to fill properties into DB"));
            break;
        }

        /* Content identifier property will be updated based on result element type. */
        CreateContentIdentifier(content_obj_hndl,
                                cmdc_source,
                                content_identifier);

        sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                         DP_DB_SEARCH_INSERT_BIND_CONTENT_TYPE,
                                         (int)content_type);
        if(SQLITE_OK != sqlite_status)
        {
            DBO_CMDC_LOG_ERROR(("sqlite3_bind_int failed for source property, "
                                "sqlite_status = %d", sqlite_status));
            break;
        }

        sqlite_status = sqlite3_bind_text(plugin_int_info->insert_prep_stmt_handle,
                                          DP_DB_SEARCH_INSERT_BIND_CONTENT_IDENTIFIER,
                                          (char *)content_identifier,
                                      (int)strlen((const char *)content_identifier),
                                          SQLITE_TRANSIENT);
        if(SQLITE_OK != sqlite_status)
        {
            DBO_CMDC_LOG_ERROR(("sqlite3_bind_text failed for content-identifier property, "
                                "sqlite_status = %d", sqlite_status));
            break;
        }

        cmdc_search_info = &(plugin_int_info->plugin.cmdc_search_info);
        if(CMDC_API_PB_FILTER_DIRECTION_FORWARD == cmdc_search_info->request_direction)
        {
            row_indx = (cmdc_search_info->request_indx + object_indx);
        }
        else
        {
            row_indx = (cmdc_search_info->request_indx - object_indx);
        }

        if(row_indx >= (int)(plugin_int_info->total_available_results))
        {
            row_indx = row_indx % plugin_int_info->total_available_results;
        }
        else if(row_indx < 0)
        {
            row_indx = row_indx + plugin_int_info->total_available_results;
        }
        else
        {
            row_indx = row_indx;
        }

        sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                        DP_DB_SEARCH_INSERT_BIND_ROW_INDX,
                                        DB_SEARCH_ROW_INDEX(DBO_PLUGIN_TYPE_CMDC,((int)row_indx)));
        if(SQLITE_OK != sqlite_status)
        {
            DBO_CMDC_LOG_ERROR(("sqlite3_bind_int failed for row index property, "
                                "sqlite_status = %d", sqlite_status));
            break;
        }

        sqlite_status = sqlite3_step(plugin_int_info->insert_prep_stmt_handle);
        if(SQLITE_DONE != sqlite_status)
        {
            DBO_CMDC_LOG_ERROR(("sqlite3_step failed, sqlite_status = %d",
                                sqlite_status));
            break;
        }

        ret_status = DP_API_STATUS_OK;

    }while(FALSE);

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


static SYSTEM_STATUS ExpandResponseCacheBlock(
                                    uint32_t                start_indx,
                                    uint32_t                end_indx,
                                    SYSTEMSTRING_Handle     start_indx_locator,
                                    SYSTEMSTRING_Handle     end_indx_locator,
                                    DBO_CMDC_CACHE_BLOCK    *cache_block
                                   )
{
    uint32_t        indx = 0U;
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    while(indx < DBO_CMDC_MAX_NUM_OF_CACHE_BLOCKS)
    {
        if(cache_block->attribute & DBO_PLUGIN_CACHE_ATTRIB_ALLOCATED)
        {
            /* check if we can grow right side */
            if((start_indx - cache_block->end_indx) == 1)
            {
                cache_block->end_indx = end_indx;
                if(SYSTEMSTRING_NULL_HANDLE != cache_block->end_indx_locator)
                {
                    SYSTEMSTRING_Destroy(cache_block->end_indx_locator);
                    cache_block->end_indx_locator = SYSTEMSTRING_NULL_HANDLE;
                }
                cache_block->end_indx_locator = end_indx_locator;
                ret_status = DP_API_STATUS_OK;

                DBO_CMDC_LOG_INFO1(("cache_block[%d] - expanded right side, "
                                    "start_indx = %d, end_indx = %d",
                                    indx, cache_block->start_indx, cache_block->end_indx));
                break;
            }
            /* check if we can grow left side */
            else if((cache_block->start_indx - end_indx) == 1)
            {
                cache_block->start_indx = start_indx;
                if(SYSTEMSTRING_NULL_HANDLE != cache_block->start_indx_locator)
                {
                    SYSTEMSTRING_Destroy(cache_block->start_indx_locator);
                    cache_block->start_indx_locator = SYSTEMSTRING_NULL_HANDLE;
                }

                cache_block->start_indx_locator = start_indx_locator;
                ret_status = DP_API_STATUS_OK;

                DBO_CMDC_LOG_INFO1(("cache_block[%d] - expanded left side, "
                                    "start_indx = %d, end_indx = %d",
                                    indx, cache_block->start_indx, cache_block->end_indx));
                break;
            }
            else
            {
                /* we can't grow the cache with holes */
            }
        }

        ++cache_block;
        ++indx;
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


static void DeleteCacheBlockRecords(
                                DBO_CMDC_CACHE_BLOCK        *cache_block,
                                DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                )
{
    DBO_SEARCH_REQ_SESSION  *session_info = NULL;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    session_info = plugin_int_info->session_info;

    /* Deleting the records */
    if (DP_API_STATUS_OK != DBO_DeletePluginRecords((void *)session_info->db_connmgr_hndl,
                        DBO_PLUGIN_TYPE_CMDC,
                        DB_SEARCH_ROW_INDEX(DBO_PLUGIN_TYPE_CMDC, cache_block->start_indx),
                        DB_SEARCH_ROW_INDEX(DBO_PLUGIN_TYPE_CMDC, cache_block->end_indx)))
    {
            DBO_CMDC_LOG_ERROR(("DBO_DeletePluginRecords failed"));
    }

    if(SYSTEMSTRING_NULL_HANDLE != cache_block->start_indx_locator)
    {
        SYSTEMSTRING_Destroy(cache_block->start_indx_locator);
        cache_block->start_indx_locator = SYSTEMSTRING_NULL_HANDLE;
    }

    if(SYSTEMSTRING_NULL_HANDLE != cache_block->end_indx_locator)
    {
        SYSTEMSTRING_Destroy(cache_block->end_indx_locator);
        cache_block->end_indx_locator = SYSTEMSTRING_NULL_HANDLE;
    }

    cache_block->attribute = DBO_PLUGIN_CACHE_ATTRIB_FREE;

    DBO_CMDC_LOG_FN_EXIT(0);
    return;
}


static DBO_CMDC_CACHE_BLOCK *AllocateCacheBlock(
                                DBO_CMDC_SEARCH_INFO        *cmdc_search_info,
                                DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                )
{
    uint32_t                indx = 0U;
    DBO_CMDC_CACHE_BLOCK    *cache_block = NULL;
    DBO_CMDC_CACHE_BLOCK    *free_cache_block = NULL;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    cache_block = cmdc_search_info->cache_block;

    while(indx < DBO_CMDC_MAX_NUM_OF_CACHE_BLOCKS)
    {
        DBO_CMDC_LOG_INFO1(("cache_block[%d] - attribute = 0x%X",
                            indx, cache_block->attribute));

        if(!(cache_block->attribute & DBO_PLUGIN_CACHE_ATTRIB_LOCKED))
        {
            if(cache_block->attribute & DBO_PLUGIN_CACHE_ATTRIB_ALLOCATED)
            {
                DeleteCacheBlockRecords(cache_block,
                                        plugin_int_info
                                       );
            }

            free_cache_block = cache_block;
            break;
        }

        ++cache_block;
        ++indx;
    }

    DBO_CMDC_LOG_FN_EXIT(free_cache_block);
    return free_cache_block;
}


static SYSTEM_STATUS UpdateResponseCacheBlock(
                                uint32_t                    start_indx,
                                uint32_t                    end_indx,
                                SYSTEMSTRING_Handle         start_indx_locator,
                                SYSTEMSTRING_Handle         end_indx_locator,
                                DBO_CMDC_SEARCH_INFO        *cmdc_search_info,
                                DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                               )
{
    SYSTEM_STATUS   ret_status;
    DBO_CMDC_CACHE_BLOCK    *cache_block = NULL;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    cache_block = AllocateCacheBlock(cmdc_search_info,
                                     plugin_int_info
                                    );
    if(NULL == cache_block)
    {
        ret_status = ExpandResponseCacheBlock(start_indx,
                                              end_indx,
                                              start_indx_locator,
                                              end_indx_locator,
                                              cmdc_search_info->cache_block
                                             );
    }
    else
    {
        cache_block->start_indx = start_indx;
        cache_block->end_indx = end_indx;
        cache_block->start_indx_locator= start_indx_locator;
        cache_block->end_indx_locator = end_indx_locator;

        cache_block->attribute |= DBO_PLUGIN_CACHE_ATTRIB_LOCKED;
        cache_block->attribute |= DBO_PLUGIN_CACHE_ATTRIB_ALLOCATED;

        ret_status = DP_API_STATUS_OK;
        DBO_CMDC_LOG_INFO1(("Updated free cache-block, start_indx = %d, "
                            "end_indx = %d", start_indx, end_indx));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : InsertSearchResultInDB
 *  Description   : This function extracts all properties of a content
 *                  and inserts required number of contents into the database.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resouce.
 *                  [in]property_id - propertyId of the content.
 *                  [in]plugin_info - pointer to plugin data struct.
 *                  [in]num_elems_req - number of contents to be inserted.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK -
if able to insert the content into DB.
 *                  DP_API_STATUS_NOT_OK - otherwise.
 *
 ******************************************************************************/
static SYSTEM_STATUS ExtractAndInsertCMDCResultsToDB(
                                            CMDC_API_Object_Handle  obj_handle,
                                            uint32_t                property_id,
                                            DBO_SEARCH_PLUGIN_INFO  *plugin_info,
                                            uint32_t                num_elems_req
                                            )
{
    uint32_t                    obj_indx = 0U;
    uint32_t                    num_loc_objects = 0U;
    SYSTEM_STATUS               ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS               cmdc_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Object_Handle      content_hdl = CMDC_API_INVALID_HANDLE;
    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info = NULL;
    DBO_SEARCH_REQ_SESSION      *session_info = NULL;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    plugin_int_info = &(plugin_info->dbo_plugin_internal);
    session_info = plugin_int_info->session_info;

    ret_status = DBO_CONNMGR_GetWritePrepStmt(session_info->db_connmgr_hndl,
                                              DBO_CONNMGR_DB_CLIENT_CMDC_PLUGIN,
                                              DBO_CONNMGR_STMT_TYPE_INSERT_SEARCH_RESULTS,
                                              &(plugin_int_info->db_context),
                                              &(plugin_int_info->insert_prep_stmt_handle)
                                             );
    if(DP_API_STATUS_OK == ret_status)
    {
        for(obj_indx = 0U; obj_indx < num_elems_req; obj_indx++)
        {
            num_loc_objects = 1U;
            content_hdl = CMDC_API_INVALID_HANDLE;
            cmdc_status = CMDC_API_Get_PropertyObject(obj_handle,
                                                      property_id,
                                                      obj_indx,
                                                      &num_loc_objects,
                                                      &content_hdl);
            if(CMDC_API_STATUS_OK != cmdc_status)
            {
                DBO_CMDC_LOG_ERROR(("Failed to get content handle for indx %lu", obj_indx));
                break;
            }

            ret_status = InsertSearchResultInDB(content_hdl,
                                                plugin_int_info,
                                                obj_indx,
                                                num_elems_req);
            if(DP_API_STATUS_OK != ret_status)
            {
                DBO_CMDC_LOG_ERROR(("Insert Failed"));
                break;
            }

            plugin_int_info->retrieved_count = plugin_int_info->nb_elem;
        }

        DBO_CONNMGR_ReleaseWritePrepStmt(session_info->db_connmgr_hndl,
                                         plugin_int_info->insert_prep_stmt_handle
                                        );
        plugin_int_info->insert_prep_stmt_handle = NULL;
        plugin_int_info->db_context = NULL;
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("DBO_CONNMGR_GetWritePrepStmt failed, status = 0x%X",
                            ret_status));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : GetContentObjHdlAndPropId
 *  Description   : This function decides property/object that needs to be
 *                  retrieved from CMDC-C based on SEARCH type. E.g If search
 *                  request is for recommendations, Plugin needs to retrieve
 *                  recommendations key-value objects first, and then using
 *                  object handles need to retrieve content object details.
 *  Parameters    : [in]response_hndl - response handle returned from CMDC-C.
 *                  [in]retrieval_type - search retrieval type.
 *                  [out]object_hndl - object handle of the content.
 *                  [out]property_id - property id of the content.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always.
 *
 ******************************************************************************/
static SYSTEM_STATUS GetContentObjHdlAndPropId(
                                    CMDC_API_Object_Handle      response_hndl,
                                    CMDC_API_Retrieval_Type_t   retrieval_type,
                                    CMDC_API_Object_Handle      *object_hndl,
                                    uint32_t                    *property_id
                                    )
{
    uint32_t                num_loc_objects = 0U;
    uint32_t                num_key_value_pairs = 0U;
    SYSTEMLOCATOR_Handle    key_hndl = SYSTEMLOCATOR_NULL_HANDLE;
    CMDC_API_Object_Handle  top_content_obj_hndl = CMDC_API_INVALID_HANDLE;
    CMDC_API_Object_Handle  value_hndl = CMDC_API_INVALID_HANDLE;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    if((CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_PREFERENCE == retrieval_type) ||
       (CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_CONTEXT == retrieval_type) ||
       (CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_RELATED_CONTENT == retrieval_type))
    {
        /* get the handle for top-level content object */
        num_loc_objects = 1U;
        CMDC_API_Get_PropertyObject(response_hndl,
                                    CMDC_API_PROPERTY_RECMND_KEYVAL_RESPONSE_OBJECT_RECMND_KEYVAL,
                                    0,
                                    &num_loc_objects,
                                    &top_content_obj_hndl);

        /* interested in only first key-value handle */
        num_key_value_pairs = 1;
        CMDC_API_Get_DynamicSyslocKvPairs(top_content_obj_hndl,
                                          CMDC_API_PROPERTY_RECMND_KEYVAL_SYSLOC_KEY,
                                          CMDC_API_PROPERTY_RECMND_KEYVAL_OBJECT_CONTENTS,
                                          &num_key_value_pairs,
                                          0,
                                          &key_hndl,
                                          &value_hndl);

        /* pass the array of contents handle */
        *object_hndl = value_hndl;
        *property_id = CMDC_API_PROPERTY_RECMND_KEYVAL_OBJECT_CONTENTS;
    }
    else if((CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_PREFERENCE == retrieval_type) ||
            (CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_CONTEXT == retrieval_type))
    {
        *object_hndl = response_hndl;
        *property_id = CMDC_API_PROPERTY_RECMND_STND_RESPONSE_OBJECT_CONTENTS;
    }
    else
    {
        *object_hndl = response_hndl;
        *property_id = CMDC_API_PROPERTY_CONTENT_OBJECT;
    }

    /* free the key handle */
    if(SYSTEMLOCATOR_NULL_HANDLE != key_hndl)
    {
        SYSTEMLOCATOR_Delete(key_hndl);
        key_hndl = SYSTEMLOCATOR_NULL_HANDLE;
    }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


static void GetCmdcContentLocator(
                uint32_t                property_id,
                uint32_t                locator_indx,
                CMDC_API_Object_Handle  object_hndl,
                SYSTEMSTRING_Handle     *str_locator
               )
{
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    uint32_t                num_loc_objects = 0U;
    CMDC_API_Object_Handle  content_handle = CMDC_API_INVALID_HANDLE;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    num_loc_objects = 1U;
    cmdc_status = CMDC_API_Get_PropertyObject(object_hndl,
                                              property_id,
                                              locator_indx,
                                              &num_loc_objects,
                                              &content_handle);
    if(CMDC_API_STATUS_OK != cmdc_status)
    {
        DBO_CMDC_LOG_ERROR(("CMDC_API_Get_PropertyObject failed, cmdc_status = 0x%X",
                            cmdc_status));
    }
    else
    {
        num_loc_objects = 1U;
        cmdc_status = CMDC_API_Create_PropertyString(content_handle,
                                                     CMDC_API_PROPERTY_CONTENT_S_LOCATOR,
                                                     0U,
                                                     &num_loc_objects,
                                                     str_locator);
        if(CMDC_API_STATUS_OK != cmdc_status)
        {
            DBO_CMDC_LOG_ERROR(("CMDC_API_Create_PropertyString failed, cmdc_status = 0x%X",
                                cmdc_status));
        }
    }

    DBO_CMDC_LOG_FN_EXIT(0);
    return;
}


/*******************************************************************************
 *
 *  Function Name : UpdateContentListResultstoDB
 *  Description   : This function retrieves SEARCH results(contents and their
 *                  properties) from CMDC-C, and inserts into database created
 *                  earlier. This function also responsible for updating and
 *                  maintaining cache results, locator information which are
 *                  required in further retrievals or page navigations.
 *  Parameters    : [in]cmdc_resp_info - copied CMDC-C response information.
 *                  [in]plugin_info - pointer to CMDC-Plugin data structures.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - When able to insert SEARCH results
 *                  succesfully.
 *                  DP_API_STATUS_NOT_OK - otherwise
 *
 *  TODO          : Error handling needed
 ******************************************************************************/
static SYSTEM_STATUS UpdateContentListResultstoDB(
                                    DBO_CMDC_REQ_RESPONSE_INFO  *cmdc_resp_info,
                                    DBO_SEARCH_PLUGIN_INFO      *plugin_info
                                    )
{
    uint32_t                num_results_acquired = 0U;
    uint32_t                property_id = 0U;
    uint32_t                page_end_indx = 0U;
    uint32_t                page_start_indx = 0U;
    SYSTEMSTRING_Handle     start_locator = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle     end_locator = SYSTEMSTRING_NULL_HANDLE;
    DBO_CMDC_SEARCH_INFO    *cmdc_search_info = NULL;
    CMDC_API_Object_Handle  object_hndl = CMDC_API_INVALID_HANDLE;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    /* Get Content Handle */
    GetContentObjHdlAndPropId(cmdc_resp_info->response.response_handle,
                              cmdc_resp_info->response.responseType,
                              &object_hndl,
                              &property_id);

    /* Get the number of contents present in response */
    CMDC_API_Get_PropertyCount(object_hndl,
                               property_id,
                               &num_results_acquired);

    cmdc_search_info = &(plugin_info->dbo_plugin_internal.plugin.cmdc_search_info);

    if(CMDC_API_PB_FILTER_DIRECTION_FORWARD == cmdc_search_info->request_direction)
    {
        if((cmdc_search_info->request_indx + num_results_acquired) > plugin_info->dbo_plugin_internal.total_available_results)
        {
            /* Split to 2 pages */
            page_start_indx = cmdc_search_info->request_indx;
            page_end_indx = (plugin_info->dbo_plugin_internal.total_available_results - 1);

            GetCmdcContentLocator(property_id,
                                  0,
                                  object_hndl,
                                  &start_locator
                                 );

            GetCmdcContentLocator(property_id,
                                  page_end_indx - page_start_indx,
                                  object_hndl,
                                  &end_locator
                                 );

            UpdateResponseCacheBlock(page_start_indx,
                                     page_end_indx,
                                     start_locator,
                                     end_locator,
                                     cmdc_search_info,
                                     &(plugin_info->dbo_plugin_internal)
                                    );

            /* 2nd page */
            GetCmdcContentLocator(property_id,
                                  ((page_end_indx - page_start_indx)) + 1,
                                  object_hndl,
                                  &start_locator
                                 );

            GetCmdcContentLocator(property_id,
                                  num_results_acquired - 1,
                                  object_hndl,
                                  &end_locator
                                 );

            page_start_indx = 0U;
            page_end_indx = ((cmdc_search_info->request_indx + num_results_acquired) - plugin_info->dbo_plugin_internal.total_available_results - 1);

            UpdateResponseCacheBlock(page_start_indx,
                                     page_end_indx,
                                     start_locator,
                                     end_locator,
                                     cmdc_search_info,
                                     &(plugin_info->dbo_plugin_internal)
                                    );
        }
        else
        {
            page_start_indx = cmdc_search_info->request_indx;
            page_end_indx = (cmdc_search_info->request_indx + num_results_acquired) - 1;

            GetCmdcContentLocator(property_id,
                                  0,
                                  object_hndl,
                                  &start_locator
                                 );

            GetCmdcContentLocator(property_id,
                                  num_results_acquired - 1,
                                  object_hndl,
                                  &end_locator
                                 );

            UpdateResponseCacheBlock(page_start_indx,
                                     page_end_indx,
                                     start_locator,
                                     end_locator,
                                     cmdc_search_info,
                                     &(plugin_info->dbo_plugin_internal)
                                    );
        }
    }
    else
    {
        if(cmdc_search_info->request_indx + 1 < num_results_acquired)
        {
            /* Split to 2 pages */
            page_start_indx = 0U;
            page_end_indx = cmdc_search_info->request_indx;

            GetCmdcContentLocator(property_id,
                                  (page_end_indx - page_start_indx),
                                  object_hndl,
                                  &start_locator
                                 );

            GetCmdcContentLocator(property_id,
                                  0U,
                                  object_hndl,
                                  &end_locator
                                 );

            UpdateResponseCacheBlock(page_start_indx,
                                     page_end_indx,
                                     start_locator,
                                     end_locator,
                                     cmdc_search_info,
                                     &(plugin_info->dbo_plugin_internal)
                                    );

            GetCmdcContentLocator(property_id,
                                  num_results_acquired - 1,
                                  object_hndl,
                                  &start_locator
                                 );

            GetCmdcContentLocator(property_id,
                                  (page_end_indx - page_start_indx) + 1,
                                  object_hndl,
                                  &end_locator
                                 );

            page_start_indx = (plugin_info->dbo_plugin_internal.total_available_results - num_results_acquired) + cmdc_search_info->request_indx + 1;
            page_end_indx = (plugin_info->dbo_plugin_internal.total_available_results - 1);

            UpdateResponseCacheBlock(page_start_indx,
                                     page_end_indx,
                                     start_locator,
                                     end_locator,
                                     cmdc_search_info,
                                     &(plugin_info->dbo_plugin_internal)
                                    );
        }
        else
        {
            page_end_indx = cmdc_search_info->request_indx;
            page_start_indx = ((cmdc_search_info->request_indx + 1) - num_results_acquired);

            GetCmdcContentLocator(property_id,
                                  num_results_acquired - 1,
                                  object_hndl,
                                  &start_locator
                                 );

            GetCmdcContentLocator(property_id,
                                  0U,
                                  object_hndl,
                                  &end_locator
                                 );

            UpdateResponseCacheBlock(page_start_indx,
                                     page_end_indx,
                                     start_locator,
                                     end_locator,
                                     cmdc_search_info,
                                     &(plugin_info->dbo_plugin_internal)
                                    );
        }
    }

    ExtractAndInsertCMDCResultsToDB(object_hndl,
                                    property_id,
                                    plugin_info,
                                    num_results_acquired);

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


/*******************************************************************************
 *
 *  Function Name : UpdateContentListStartTime
 *  Description   : This function retrieves broadcastDateTime of the content from
 *                  CMDC-C, and binds the retrieved value to prepare statement
 *                  of DP_DB_SEARCH_SQL_STMT_INSERT query.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, irrespective whether Plugin able
 *                  to retrieve the property or not.
 *
 ******************************************************************************/
static SYSTEM_STATUS UpdateContentListStartTime(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    )
{
    int                 sqlite_status = SQLITE_ERROR;
    uint32_t            num_result_elems = 1U;
    SYSTEM_STATUS       cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEMTIME_TIMEDATE start_time = SYSTEMTIME_TIMEDATE_INVALID;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    cmdc_status = CMDC_API_Create_PropertyTime(content_obj_hndl,
                                               CMDC_API_PROPERTY_CONTENT_SYSTIME_BROADCAST_DATETIME,
                                               0U,
                                               &num_result_elems,
                                               &start_time);
    if(CMDC_API_STATUS_OK == cmdc_status)
    {
        sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                         DP_DB_SEARCH_INSERT_BIND_BROADCAST_DATE_TIME,
                                         (int)start_time);
        if(SQLITE_OK != sqlite_status)
        {
            DBO_CMDC_LOG_ERROR(("sqlite3_bind_int failed, sqlite_status = %d",
                                 sqlite_status));
        }
    }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


/*******************************************************************************
 *
 *  Function Name : UpdateContentListDuration
 *  Description   : This function retrieves duration(in milli-seconds) of the
 *                  content from CMDC-C, and binds the retrieved value to prepare
 *                  statement of DP_DB_SEARCH_SQL_STMT_INSERT query.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, irrespective whether Plugin able
 *                  to retrieve the property or not.
 *
 ******************************************************************************/
static SYSTEM_STATUS UpdateContentListDuration(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    )
{
    int             sqlite_status = SQLITE_ERROR;
    uint32_t        num_result_elems = 1U;
    uint32_t        duration = 0U;
    SYSTEM_STATUS   cmdc_status = CMDC_API_STATUS_FAILED;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    cmdc_status = CMDC_API_Get_PropertyInt(content_obj_hndl,
                                           CMDC_API_PROPERTY_CONTENT_I_DURATION,
                                           0U,
                                           &num_result_elems,
                                           &duration);
    if(CMDC_API_STATUS_OK == cmdc_status)
    {
        /* This code is for rounding off the duration value. The duration value returned by
                CMDC server is in milli second.
            For ex- Duration value is 54000997 which is 14.xx mins so if this rounding is not done
                then application shows event duration as 14 mins insteaad of 15 mins.*/
        duration = duration + 500;

        sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                         DP_DB_SEARCH_INSERT_BIND_DURATION,
                                         (int)duration);
        if(SQLITE_OK != sqlite_status)
        {
            DBO_CMDC_LOG_ERROR(("sqlite3_bind_int failed, sqlite_status = %d",
                                 sqlite_status));
        }
    }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


/*******************************************************************************
 *
 *  Function Name : UpdateContentListGenre
 *  Description   : This function retrieves genre of the content from CMDC-C in
 *                  system-string format, and genre-subgenre are extracted from
 *                  this system-string. Finally genre-subgenre are binded to
 *                  prepare statement of DP_DB_SEARCH_SQL_STMT_INSERT query.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, irrespective whether Plugin able
 *                  to retrieve the property or not.
 *
 *  TODO          : Currently this function supports extraction of one genre.
 *                  But there can be multiple genres associated to a content.
 *                  Extraction of multiple genres to be supported if required
 *                  in future.
 ******************************************************************************/
static SYSTEM_STATUS UpdateContentListGenre(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    )
{
    int                 sqlite_status = SQLITE_ERROR;
    uint32_t            num_result_elems = 1U;
    SYSTEM_STATUS       cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEMSTRING_Handle genre_hndl = SYSTEMSTRING_NULL_HANDLE;
    UBYTE               main_genre  = 0U;
    UBYTE               sub_genre  = 0U;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    cmdc_status = CMDC_API_Create_PropertyString(content_obj_hndl,
                                                 CMDC_API_PROPERTY_CONTENT_S_GENRE,
                                                 0U,
                                                 &num_result_elems,
                                                 &genre_hndl);
    if(CMDC_API_STATUS_OK == cmdc_status)
    {
        cmdc_status = DBO_CMDC_SystemStringGetContentGenre(
                        genre_hndl, &main_genre, &sub_genre);
        if(DP_API_STATUS_OK == cmdc_status)
        {
            sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                             DP_DB_SEARCH_INSERT_BIND_GENRE,
                                             (int)main_genre);
            if(SQLITE_OK != sqlite_status)
            {
                DBO_CMDC_LOG_ERROR(("sqlite3_bind_int failed, sqlite_status = %d",
                                     sqlite_status));
            }

            sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                         DP_DB_SEARCH_INSERT_BIND_SUB_GENRE,
                                         (int)sub_genre);
            if(SQLITE_OK != sqlite_status)
            {
                DBO_CMDC_LOG_ERROR(("sqlite3_bind_int failed, sqlite_status = %d",
                                     sqlite_status));
            }
        }
        SYSTEMSTRING_Destroy(genre_hndl);
        genre_hndl = SYSTEMSTRING_NULL_HANDLE;
    }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


/*******************************************************************************
 *
 *  Function Name : UpdateContentListParentalRating
 *  Description   : This function retrieves parental-rating of the content from
 *                  CMDC-C, and binds the retrieved value to prepare statement
 *                  of DP_DB_SEARCH_SQL_STMT_INSERT query.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, irrespective whether Plugin able
 *                  to retrieve the property or not.
 *
 ******************************************************************************/
static SYSTEM_STATUS UpdateContentListParentalRating(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    )
{
    int             sqlite_status = SQLITE_ERROR;
    uint32_t        parental_rating = 0U;
    SYSTEM_STATUS   cmdc_status = DP_API_STATUS_NOT_OK;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    cmdc_status = DBO_CMDC_GetParentalRating(content_obj_hndl,
                                             &parental_rating);
    if(DP_API_STATUS_OK == cmdc_status)
    {
        sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                         DP_DB_SEARCH_INSERT_BIND_PARENTAL_RATING,
                                         (int)parental_rating);
        if(SQLITE_OK != sqlite_status)
        {
            DBO_CMDC_LOG_ERROR(("sqlite3_bind_int failed, sqlite_status = %d",
                                 sqlite_status));
        }
    }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


/*******************************************************************************
 *
 *  Function Name : UpdateContentListTitle
 *  Description   : This function retrieves title of the content from CMDC-C in
 *                  system-string format, and plain-string is extracted from the
 *                  system-string. This plain-string is then binded to prepare
                    statement of DP_DB_SEARCH_SQL_STMT_INSERT query.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, irrespective whether Plugin able
 *                  to retrieve the property or not.
 *
 ******************************************************************************/

static SYSTEM_STATUS UpdateContentListTitle(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    )
{
    int                 sqlite_status = SQLITE_ERROR;
    UBYTE               event_title_str[DBO_CMDC_BUFFER_LEN_256] = {0};
    ULONG               event_title_length = 0U;
    uint32_t            num_result_elems = 1U;
    SYSTEM_STATUS       cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEMSTRING_Handle event_title_hndl = SYSTEMSTRING_NULL_HANDLE;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    cmdc_status = CMDC_API_Create_PropertyString(content_obj_hndl,
                                                 CMDC_API_PROPERTY_CONTENT_S_TITLE,
                                                 0U,
                                                 &num_result_elems,
                                                 &event_title_hndl);
    if(CMDC_API_STATUS_OK == cmdc_status)
    {
        cmdc_status = DPUTIL_SystemStringGetBytes(event_title_hndl,
                                                  event_title_str,
                                                  DBO_CMDC_BUFFER_LEN_256,
                                                  &event_title_length);

       if ((DP_API_STATUS_OK == cmdc_status) && (0U != event_title_length))
        {
            sqlite_status = sqlite3_bind_text(plugin_int_info->insert_prep_stmt_handle,
                                              DP_DB_SEARCH_INSERT_BIND_TITLE,
                                              (char *)event_title_str,
                                              (int)event_title_length,
                                              SQLITE_TRANSIENT);
            if(SQLITE_OK != sqlite_status)
            {
                DBO_CMDC_LOG_ERROR(("sqlite3_bind_text failed, sqlite_status = %d",
                                     sqlite_status));
            }
        }
        SYSTEMSTRING_Destroy(event_title_hndl);
        event_title_hndl = SYSTEMSTRING_NULL_HANDLE;
    }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}

/*******************************************************************************
 *
 *  Function Name : UpdateContentListEpisodeTitle
 *  Description   : This function retrieves episode title of the content from
 *                  CMDC-C in system-string format, and plain-string is extracted
 *                  from system-string. This plain-string is then binded to prepare
                    statement of DP_DB_SEARCH_SQL_STMT_INSERT query. Please note
                    episode title will be present only for content that is part
                    of an group. Individual assets will not have episode-title.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, irrespective whether Plugin able
 *                  to retrieve the property or not.
 *
 ******************************************************************************/
static SYSTEM_STATUS UpdateContentListEpisodeTitle(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    )
{
    int                 sqlite_status = SQLITE_ERROR;
    UBYTE               episode_title_str[DBO_CMDC_BUFFER_LEN_256] = {0};
    ULONG               episode_title_length = 0U;
    uint32_t            num_result_elems = 1U;
    SYSTEM_STATUS       int_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS       cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEMSTRING_Handle episode_title_hndl = SYSTEMSTRING_NULL_HANDLE;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    cmdc_status = CMDC_API_Create_PropertyString(content_obj_hndl,
                                                 CMDC_API_PROPERTY_CONTENT_S_EPISODE_TITLE,
                                                 0U,
                                                 &num_result_elems,
                                                 &episode_title_hndl);
    if(CMDC_API_STATUS_OK == cmdc_status)
    {
        int_status = DPUTIL_SystemStringGetBytes(episode_title_hndl,
                                                   episode_title_str,
                                                   DBO_CMDC_BUFFER_LEN_256,
                                                   &episode_title_length);
        if((DP_API_STATUS_OK == int_status) &&
           (episode_title_length > 0U)
          )
        {
            sqlite_status = sqlite3_bind_text(plugin_int_info->insert_prep_stmt_handle,
                                              DP_DB_SEARCH_INSERT_BIND_EPISODE_TITLE,
                                              (char *)episode_title_str,
                                              (int)episode_title_length,
                                              SQLITE_TRANSIENT);
            if(SQLITE_OK != sqlite_status)
            {
                DBO_CMDC_LOG_ERROR(("sqlite3_bind_text failed, sqlite_status = %d",
                                     sqlite_status));
            }
        }

        SYSTEMSTRING_Destroy(episode_title_hndl);
        episode_title_hndl = SYSTEMSTRING_NULL_HANDLE;
    }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}



/*******************************************************************************
 *
 *  Function Name : UpdateContentListEventSynopsis
 *  Description   : This function retrieves event synopsis of the content from CMDC-C in
 *                  system-string format, and plain-string is extracted from the
 *                  system-string. This plain-string is then binded to prepare
                    statement of DP_DB_SEARCH_SQL_STMT_INSERT query.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, irrespective whether Plugin able
 *                  to retrieve the property or not.
 *
 ******************************************************************************/
static SYSTEM_STATUS UpdateContentListEventSynopsis(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    )
{
    int                 sqlite_status = SQLITE_ERROR;
    UBYTE               event_synopsis_str[DBO_CMDC_MAX_SYNOPSIS_LEN] = {0};
    ULONG               event_title_length = 0U;
    uint32_t            num_result_elems = 1U;
    SYSTEM_STATUS       cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEMSTRING_Handle event_synopsis_hndl = SYSTEMSTRING_NULL_HANDLE;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    cmdc_status = CMDC_API_Create_PropertyString(content_obj_hndl,
                                                 CMDC_API_PROPERTY_CONTENT_S_SYNOPSIS,
                                                 0U,
                                                 &num_result_elems,
                                                 &event_synopsis_hndl);
    if(CMDC_API_STATUS_OK == cmdc_status)
    {
        cmdc_status = DPUTIL_SystemStringGetBytes(event_synopsis_hndl,
                                                  event_synopsis_str,
                                                  DBO_CMDC_MAX_SYNOPSIS_LEN,
                                                  &event_title_length);

       if ((DP_API_STATUS_OK == cmdc_status) && (0U != event_title_length))
        {
            sqlite_status = sqlite3_bind_text(plugin_int_info->insert_prep_stmt_handle,
                                              DP_DB_SEARCH_INSERT_BIND_EVENT_SYNOPSIS,
                                              (char *)event_synopsis_str,
                                              (int)event_title_length,
                                              SQLITE_TRANSIENT);

            if(SQLITE_OK != sqlite_status)
            {
                DBO_CMDC_LOG_ERROR(("sqlite3_bind_text failed, sqlite_status = %d",
                                     sqlite_status));
            }
        }
        SYSTEMSTRING_Destroy(event_synopsis_hndl);
        event_synopsis_hndl = SYSTEMSTRING_NULL_HANDLE;
    }
    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


/*******************************************************************************
 *
 *  Function Name : UpdateContentListCollapseLoc
 *  Description   : This function retrieves collapsing locator of the content
 *                  (if it is collapsed instance) from CMDC-C in system-string
 *                  format, and plain-string is extracted from system-string.
 *                  This plain-string is then binded to prepare statement of
 *                  DP_DB_SEARCH_SQL_STMT_INSERT query.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, irrespective whether Plugin able
 *                  to retrieve the property or not.
 *
 ******************************************************************************/
static SYSTEM_STATUS UpdateContentListCollapseLoc(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    )
{
    int                 sqlite_status = SQLITE_ERROR;
    uint8_t             collpase_loc_str[DBO_CMDC_MAX_GENERIC_STRING_LEN] = {0};
    uint32_t            int_prop_data = CMDC_API_PB_CONTENT_TYPE_UNDEF;
    uint32_t            num_result_elems = 1U;
    ULONG               str_length = 0U;
    SYSTEMSTRING_Handle collapse_loc_hndl = SYSTEMSTRING_NULL_HANDLE;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    CMDC_API_Get_PropertyInt(content_obj_hndl,
                             CMDC_API_PROPERTY_CONTENT_I_TYPE,
                             0U,
                             &num_result_elems,
                             &int_prop_data);
    if(CMDC_API_PB_CONTENT_TYPE_COLLAPSED_INSTANCE == int_prop_data)
    {
        num_result_elems = 1U;
        CMDC_API_Create_PropertyString(content_obj_hndl,
                                       CMDC_API_PROPERTY_CONTENT_S_COLLAPSING_LOCATOR,
                                       0U,
                                       &num_result_elems,
                                       &collapse_loc_hndl);
        if(SYSTEMSTRING_NULL_HANDLE != collapse_loc_hndl)
        {
            DBO_CMDC_SystemStringGetBytes(collapse_loc_hndl,
                                          collpase_loc_str,
                                          DBO_CMDC_MAX_GENERIC_STRING_LEN,
                                          &str_length);

            sqlite_status = sqlite3_bind_text(plugin_int_info->insert_prep_stmt_handle,
                                              DP_DB_SEARCH_INSERT_BIND_COLLAPSING_LOCATOR,
                                              (char *)collpase_loc_str,
                                              (int)str_length,
                                              SQLITE_TRANSIENT);
            if(SQLITE_OK != sqlite_status)
            {
                DBO_CMDC_LOG_ERROR(("sqlite3_bind_text failed, sqlite_status = %d",
                                     sqlite_status));
            }
            SYSTEMSTRING_Destroy(collapse_loc_hndl);
            collapse_loc_hndl = SYSTEMSTRING_NULL_HANDLE;
        }
    }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


/*******************************************************************************
 *
 *  Function Name : UpdateContentListStarRating
 *  Description   : This function retrieves star-rating of the content from
 *                  CMDC-C, and binds the retrieved value to prepare statement
 *                  of DP_DB_SEARCH_SQL_STMT_INSERT query.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, irrespective whether Plugin able
 *                  to retrieve the property or not.
 *
 ******************************************************************************/
static SYSTEM_STATUS UpdateContentListStarRating(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    )
{
    int             sqlite_status = SQLITE_ERROR;
    uint32_t        int_prop_data = 0U;
    uint32_t        num_result_elems = 1U;
    SYSTEM_STATUS   cmdc_status = CMDC_API_STATUS_FAILED;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    cmdc_status  = CMDC_API_Get_PropertyInt(content_obj_hndl,
                                            CMDC_API_PROPERTY_CONTENT_I_STAR_RATING,
                                            0U,
                                            &num_result_elems,
                                            &int_prop_data);
     if(CMDC_API_STATUS_OK == cmdc_status)
    {
        sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                         DP_DB_SEARCH_INSERT_BIND_STAR_RATING,
                                         (int)int_prop_data);
        if(SQLITE_OK != sqlite_status)
        {
            DBO_CMDC_LOG_ERROR(("sqlite3_bind_int failed, sqlite_status = %d",
                                 sqlite_status));
        }
    }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


/*******************************************************************************
 *
 *  Function Name : UpdateContentListTitle
 *  Description   : This function retrives userNibbles of the content from CMDC-C
 *                  in system-string format, and plain-string is extracted from
 *                  system-string.
This plain-string is then binded to prepare
 *                  statement of DP_DB_SEARCH_SQL_STMT_INSERT query.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, irrespective whether Plugin able
 *                  to retrieve the property or not.
 *
 ******************************************************************************/
static SYSTEM_STATUS UpdateContentListUserNibbles(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    )
{
    int                 sqlite_status = SQLITE_ERROR;
    uint8_t             user_nibble_value = 0U;
    uint32_t            num_result_elems = 1U;
    SYSTEM_STATUS       int_status = DP_API_STATUS_NOT_OK;
    SYSTEMSTRING_Handle user_nibble_hndl = SYSTEMSTRING_NULL_HANDLE;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    CMDC_API_Create_PropertyString(content_obj_hndl,
                                   CMDC_API_PROPERTY_CONTENT_S_USER_NIBBLES,
                                   0U,
                                   &num_result_elems,
                                   &user_nibble_hndl);
    if(SYSTEMSTRING_NULL_HANDLE != user_nibble_hndl)
    {
        int_status = GetContentBits(user_nibble_hndl,
                                    &user_nibble_value);
        if(DP_API_STATUS_OK == int_status)
        {
            sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                             DP_DB_SEARCH_INSERT_BIND_USER_NIBBLES,
                                             (int)user_nibble_value);
            if(SQLITE_OK != sqlite_status)
            {
                DBO_CMDC_LOG_ERROR(("sqlite3_bind_int failed, sqlite_status = %d",
                                    sqlite_status));
            }
        }
        else
        {
            DBO_CMDC_LOG_ERROR(("GetContentBits failed, status = 0x%X",
                                int_status));
        }

        SYSTEMSTRING_Destroy(user_nibble_hndl);
        user_nibble_hndl = SYSTEMSTRING_NULL_HANDLE;
    }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


/*******************************************************************************
 *
 *  Function Name : UpdateContentListExhibitionTime
 *  Description   : This function retrieves exhibitionDateTime of the content
 *                  from CMDC-C, and binds the retrieved value to prepare
 *                  statement of DP_DB_SEARCH_SQL_STMT_INSERT query.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, irrespective whether Plugin able
 *                  to retrieve the property or not.
 *
 ******************************************************************************/
static SYSTEM_STATUS UpdateContentListExhibitionTime(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    )
{
    int                 sqlite_status = SQLITE_ERROR;
    uint32_t            num_result_elems = 1U;
    SYSTEM_STATUS       cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEMTIME_TIMEDATE exhibition_time = SYSTEMTIME_TIMEDATE_INVALID;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    cmdc_status = CMDC_API_Create_PropertyTime(content_obj_hndl,
                                               CMDC_API_PROPERTY_CONTENT_SYSTIME_EXHIBITION_DATETIME,
                                               0U,
                                               &num_result_elems,
                                               &exhibition_time);
    if(CMDC_API_STATUS_OK == cmdc_status)
    {
        sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                         DP_DB_SEARCH_INSERT_BIND_EXHIBITION_DATE_TIME,
                                         (int)exhibition_time);
        if(SQLITE_OK != sqlite_status)
        {
            DBO_CMDC_LOG_ERROR(("sqlite3_bind_int failed, sqlite_status = %d",
                                sqlite_status));
        }
    }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


/*******************************************************************************
 *
 *  Function Name : UpdateContentListParentGroupIdentifier
 *  Description   : This function retrieves contentId of the parent group the
 *                  content belongs to from CMDC-C, and creates content-identifier
 *                  using CU module. This content-identifier string is then
 *                  binded to prepare statement of DP_DB_SEARCH_SQL_STMT_INSERT
 *                  query.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, irrespective whether Plugin able
 *                  to retrieve the property or not.
 *
 ******************************************************************************/
static SYSTEM_STATUS UpdateContentListParentGroupIdentifier(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    )
{
    int             sqlite_status = SQLITE_ERROR;
    UBYTE           identifier_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    ULONG           identifier_str_length = 0U;
    SYSTEM_STATUS   int_status = DP_API_STATUS_NOT_OK;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    int_status = CreateParentGroupContentIdentifier(content_obj_hndl,
                                                    identifier_str,
                                                    &identifier_str_length);
    if(DP_API_STATUS_OK == int_status)
    {
        sqlite_status = sqlite3_bind_text(plugin_int_info->insert_prep_stmt_handle,
                                          DP_DB_SEARCH_INSERT_BIND_PARENT_GROUP_IDENTIFER,
                                          (char *)identifier_str,
                                          (int)identifier_str_length,
                                          SQLITE_TRANSIENT);
        if(SQLITE_OK != sqlite_status)
        {
            DBO_CMDC_LOG_ERROR(("sqlite3_bind_text failed, sqlite_status = %d",
                                sqlite_status));
        }
    }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


/*******************************************************************************
 *
 *  Function Name : UpdateContentListTNURL
 *  Description   : This function retrieves thumbnailURL of the content from CMDC-C
 *                  in systemstring format, and plain-string is extracted from
 *                  system-string. This plain-string is then binded to prepare
 *                  statement of the DP_DB_SEARCH_SQL_STMT_INSERT query.
 *                  Based on the configuration in cfg, different mediaURL can be
 *                  associated as thumbnailURL.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, irrespective whether Plugin able
 *                  to retrieve the property or not.
 *
 ******************************************************************************/
static SYSTEM_STATUS UpdateContentListTNURL(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    )
{
    int             sqlite_status = SQLITE_ERROR;
    uint8_t         thumbnail_url_str[DBO_CMDC_MAX_GENERIC_STRING_LEN] = {0};
    ULONG           str_length = DBO_CMDC_MAX_GENERIC_STRING_LEN;
    SYSTEM_STATUS   int_status = DP_API_STATUS_NOT_OK;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    int_status = ExtractThumbnailURL(content_obj_hndl,
                                     thumbnail_url_str,
                                     &str_length);
    if(DP_API_STATUS_OK == int_status)
    {
            sqlite_status = sqlite3_bind_text(plugin_int_info->insert_prep_stmt_handle,
                                              DP_DB_SEARCH_INSERT_BIND_MEDIA_URI,
                                              (char *)thumbnail_url_str,
                                              (int)str_length,
                                              SQLITE_TRANSIENT);
            if(SQLITE_OK != sqlite_status)
            {
                DBO_CMDC_LOG_ERROR(("sqlite3_bind_text failed, sqlite_status = %d",
                                    sqlite_status));
            }
        }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


/*******************************************************************************
 *
 *  Function Name : UpdateContentListProdYear
 *  Description   : This function retrieves production year of the content from
 *                  CMDC-C, and binds the retrived value to prepare statement of
 *                  DP_DB_SEARCH_SQL_STMT_INSERT query.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, irrespective whether Plugin able
 *                  to retrieve the property or not.
 *
 ******************************************************************************/
static SYSTEM_STATUS UpdateContentListProdYear(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    )
{
    int             sqlite_status = SQLITE_ERROR;
    uint32_t        int_prop_data = 0U;
    uint32_t        num_result_elems = 1U;
    SYSTEM_STATUS   cmdc_status = CMDC_API_STATUS_FAILED;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    cmdc_status  = CMDC_API_Get_PropertyInt(content_obj_hndl,
                                            CMDC_API_PROPERTY_CONTENT_I_PRODUCTION_YEAR,
                                            0U,
                                            &num_result_elems,
                                            &int_prop_data);
    if(CMDC_API_STATUS_OK == cmdc_status)
    {
        sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                         DP_DB_SEARCH_INSERT_BIND_PRODUCTION_YEAR,
                                         (int)int_prop_data);
        if(SQLITE_OK != sqlite_status)
        {
            DBO_CMDC_LOG_ERROR(("sqlite3_bind_int failed, sqlite_status = %d",
                                sqlite_status));
        }
    }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


/*******************************************************************************
 *
 *  Function Name : UpdateContentListSeriesId
 *  Description   : This function retrieves seriesId of the content from CMDC-C,
 *                  and binds the retrieved value to prepare statement of
 *                  DP_DB_SEARCH_SQL_STMT_INSERT query.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, irrespective whether Plugin able
 *                  to retrieve the property or not.
 *
 ******************************************************************************/
static SYSTEM_STATUS UpdateContentListSeriesId(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    )
{
    int             sqlite_status = SQLITE_ERROR;
    uint32_t        int_prop_data = 0U;
    uint32_t        num_result_elems = 1U;
    SYSTEM_STATUS   cmdc_status = CMDC_API_STATUS_FAILED;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    cmdc_status  = CMDC_API_Get_PropertyInt(content_obj_hndl,
                                            CMDC_API_PROPERTY_CONTENT_I_SERIES_ID,
                                            0U,
                                            &num_result_elems,
                                            &int_prop_data);
    if(CMDC_API_STATUS_OK == cmdc_status)
    {
        sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                         DP_DB_SEARCH_INSERT_BIND_SERIES_ID,
                                         (int)int_prop_data);
        if(SQLITE_OK != sqlite_status)
        {
            DBO_CMDC_LOG_ERROR(("sqlite3_bind_int failed, sqlite_status = %d",
                                sqlite_status));
        }
    }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


/*******************************************************************************
 *
 *  Function Name : UpdateContentListGroupType
 *  Description   : This function retrieves groupType of the content from CMDC-C,
 *                  and maps it to corresponding GSA group video type. This GSA
 *                  mapped value is the binded to prepare statement of
 *                  DP_DB_SEARCH_SQL_STMT_INSERT query.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, irrespective whether Plugin able
 *                  to retrieve the property or not.
 *
 ******************************************************************************/
static SYSTEM_STATUS UpdateContentListGroupType(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    )
{
    int                         sqlite_status = SQLITE_ERROR;
    uint32_t                    int_prop_data = 0U;
    uint32_t                    num_result_elems = 1U;
    GSA_GROUP_VIDEO_TYPE_FLAG   group_type = GSA_GROUP_VIDEO_TYPE_FLAG_UNDEF;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    CMDC_API_Get_PropertyInt(content_obj_hndl,
                             CMDC_API_PROPERTY_CONTENT_I_GROUP_TYPE,
                             0U,
                             &num_result_elems,
                             &int_prop_data);

    switch(int_prop_data)
    {
        case CMDC_API_PB_CONTENT_GROUP_TYPE_SHOW:
        {
            group_type = GSA_GROUP_VIDEO_TYPE_FLAG_SHOW;
            break;
        }

        case CMDC_API_PB_CONTENT_GROUP_TYPE_SERIES:
        {
            group_type = GSA_GROUP_VIDEO_TYPE_FLAG_SERIES;
            break;
        }

        case CMDC_API_PB_CONTENT_GROUP_TYPE_PRESENTATION:
        {
            group_type = GSA_GROUP_VIDEO_TYPE_FLAG_PRESENTATION;
            break;
        }

        case CMDC_API_PB_CONTENT_GROUP_TYPE_PUSH:
        {
            group_type = GSA_GROUP_VIDEO_TYPE_FLAG_PUSH;
            break;
        }

        case CMDC_API_PB_CONTENT_GROUP_TYPE_UNDEF:
        {
            CMDC_API_Get_PropertyInt(content_obj_hndl,
                                     CMDC_API_PROPERTY_CONTENT_I_SOURCE,
                                     0U,
                                     &num_result_elems,
                                     &int_prop_data);
            if(int_prop_data == CMDC_API_PB_CONTENT_SOURCE_LTV)
            {
                CMDC_API_Get_PropertyInt(content_obj_hndl,
                                         CMDC_API_PROPERTY_CONTENT_I_SERIES_ID,
                                         0U,
                                         &num_result_elems,
                                         &int_prop_data);
                if(int_prop_data != INVALID_SERIES_ID)
                {
                    group_type |= GSA_GROUP_VIDEO_TYPE_FLAG_SERIES;
                }
            }
            break;
        }

        default:
        {
            group_type = GSA_GROUP_VIDEO_TYPE_FLAG_UNDEF;
            break;
        }
    }

    sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                     DP_DB_SEARCH_INSERT_BIND_GROUP_TYPE,
                                     (int)group_type);
    if(SQLITE_OK != sqlite_status)
    {
        DBO_CMDC_LOG_ERROR(("sqlite3_bind_int failed, sqlite_status = %d",
                            sqlite_status));
    }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


/*******************************************************************************
 *
 *  Function Name : UpdateContentListResultAttrib
 *  Description   : This function retrieves various attributes of the content
 *                  from CMDC-C. Currently this function retrieves isSeries,
 *                  isAdult, isCatchup, videoFormat(SD/HD/3D) attributes.
 *                  Attributes read from CMDC-C are mapped to corresponding GSA
 *                  values and then binded to prepare statement of
 *                  DP_DB_SEARCH_SQL_STMT_INSERT query.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, irrespective whether Plugin able
 *                  to retrieve all the attributes or not.
 *
 ******************************************************************************/
static SYSTEM_STATUS UpdateContentListResultAttrib(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    )
{
    int                     sqlite_status = SQLITE_ERROR;
    uint32_t                int_prop_data = 0U;
    uint32_t                num_result_elems = 1U;
    ULONG                   result_attrib = 0U;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Boolean_Type_t bool_prop_data = CMDC_API_BOOLEAN_UNDEF;
    CMDC_API_Object_Handle drm_object_handle = CMDC_API_INVALID_HANDLE;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    cmdc_status  = CMDC_API_Get_PropertyInt(content_obj_hndl,
                                            CMDC_API_PROPERTY_CONTENT_I_SERIES_ID,
                                            0U,
                                            &num_result_elems,
                                            &int_prop_data);
    if(CMDC_API_STATUS_OK == cmdc_status)
    {
        result_attrib |= GSA_RESULT_ATTRIB_SERIES;
    }

    /* Adult Flag */
    num_result_elems = 1U;
    CMDC_API_Get_PropertyBool(content_obj_hndl,
                              CMDC_API_PROPERTY_CONTENT_B_ADULT,
                              0U,
                              &num_result_elems,
                              &bool_prop_data);
    if(CMDC_API_BOOLEAN_TRUE == bool_prop_data)
    {
        result_attrib |= GSA_RESULT_ATTRIB_IS_ADULT;
    }

    /* Catch Up Flag */
    num_result_elems = 1U;
    bool_prop_data = CMDC_API_BOOLEAN_UNDEF;
    CMDC_API_Get_PropertyBool(content_obj_hndl,
                              CMDC_API_PROPERTY_CONTENT_B_CATCH_UP,
                              0U,
                              &num_result_elems,
                              &bool_prop_data);

    if(CMDC_API_BOOLEAN_TRUE == bool_prop_data)
    {
        result_attrib |= GSA_RESULT_ATTRIB_IS_CATCHUP;
    }

    /* Catch Up available */
    num_result_elems = 1U;
    bool_prop_data = CMDC_API_BOOLEAN_UNDEF;
    CMDC_API_Get_PropertyBool(content_obj_hndl,
                              CMDC_API_PROPERTY_CONTENT_B_CATCH_UP_AVAILABLE,
                              0U,
                              &num_result_elems,
                              &bool_prop_data);

    if(CMDC_API_BOOLEAN_TRUE == bool_prop_data)
    {
        result_attrib |= GSA_RESULT_ATTRIB_IS_CATCHUP_AVAILABLE;
    }

    /* Restart available */
    num_result_elems = 1U;
    bool_prop_data = CMDC_API_BOOLEAN_UNDEF;
    CMDC_API_Get_PropertyBool(content_obj_hndl,
                              CMDC_API_PROPERTY_CONTENT_B_RESTART_AVAILABLE,
                              0U,
                              &num_result_elems,
                              &bool_prop_data);

    if(CMDC_API_BOOLEAN_TRUE == bool_prop_data)
    {
        result_attrib |= GSA_RESULT_ATTRIB_IS_RESTART;
    }

    num_result_elems = 1U;
    CMDC_API_Get_PropertyObject(content_obj_hndl,
                                CMDC_API_PROPERTY_CONTENT_OBJECT_NDS_DRM_ATTRIBUTES,
                                0U,
                                &num_result_elems,
                                &drm_object_handle);
    if(CMDC_API_INVALID_HANDLE != drm_object_handle)
    {
        num_result_elems = 1U;
        bool_prop_data = CMDC_API_BOOLEAN_UNDEF;
        /*IPPV flag*/
        CMDC_API_Get_PropertyBool(drm_object_handle,
                                CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_IPPV,
                                0,
                                &num_result_elems,
                                &bool_prop_data);

        if(bool_prop_data == CMDC_API_BOOLEAN_TRUE)
        {
            result_attrib |= GSA_RESULT_ATTRIB_IPPV;
        }

        num_result_elems = 1U;
        bool_prop_data = CMDC_API_BOOLEAN_UNDEF;
        /*Subscription flag */
        CMDC_API_Get_PropertyBool(drm_object_handle,
                               CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_SUBSCRIPTION,
                               0,
                               &num_result_elems,
                               &bool_prop_data);

        if(bool_prop_data == CMDC_API_BOOLEAN_TRUE)
        {
            result_attrib |= GSA_RESULT_ATTRIB_SUBSCRIPTION;
        }
    }

    /* video stream definition flag */
    int_prop_data = CMDC_API_PB_CONTENT_VIDEO_FORMAT_UNDEF;
    num_result_elems = 1U;
    CMDC_API_Get_PropertyInt(content_obj_hndl,
                             CMDC_API_PROPERTY_CONTENT_I_VIDEO_FORMAT,
                             0U,
                             &num_result_elems,
                             &int_prop_data);

    switch(int_prop_data)
    {
        case CMDC_API_PB_CONTENT_VIDEO_FORMAT_SD:
        {
            result_attrib |= GSA_RESULT_ATTRIB_SD;
            break;
        }

        case CMDC_API_PB_CONTENT_VIDEO_FORMAT_HD:
        {
            result_attrib |= GSA_RESULT_ATTRIB_HD;
            break;
        }

        case CMDC_API_PB_CONTENT_VIDEO_FORMAT_3D:
        {
            result_attrib |= GSA_RESULT_ATTRIB_3D;
            break;
        }

        case CMDC_API_PB_CONTENT_VIDEO_FORMAT_UHD_4K:
        {
            result_attrib |= GSA_RESULT_ATTRIB_UHD_4K;
            break;
        }

        default:
        {
            break;
        }
    }

    sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                     DP_DB_SEARCH_INSERT_BIND_RESULT_ATTRIB,
                                     (int)result_attrib);
    if(SQLITE_OK != sqlite_status)
    {
        DBO_CMDC_LOG_ERROR(("sqlite3_bind_int failed, sqlite_status = %d",
                            sqlite_status));
    }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_AlarmCallback
 *  Description   : This is the callback that gets invoked when search/retrieval
 *                  request times-out. In this callback we just post an event
 *                  to DBO Plugin task. Based on the state the search session is
 *                  corresponding action is taken by handler.
 *  Parameters    : [in]alarm_hndl - alarm handle
 *                  [in]user_data_handle - user data given at the time of setting
 *                  the alarm.
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void DBO_CMDC_AlarmCallback(SYSTEMALARM_ALARM_HANDLE    alarm_hndl,
                            uint32_t                    user_data_handle)
{
    SYSTEM_STATUS               itc_status = SYSTEMITC_NOT_OK;
    DBO_SEARCH_PLUGIN_INFO      *plugin_info = NULL;
    DBO_CMDC_SEARCH_REQ_TIMEOUT timeout_info = {0};

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    plugin_info = (DBO_SEARCH_PLUGIN_INFO *)user_data_handle;
    if(NULL != plugin_info)
    {
        timeout_info.plugin_info = plugin_info;
        timeout_info.alarm_hndl = alarm_hndl;

        itc_status = SYSTEMITC_API_PostEvent(&g_dbo_cmdc_queue_handle,
#ifdef ENABLE_LP64_SUPPORT
                                             (uintptr_t)DBO_CMDC_ProcessSearchTimeout,
#else
                                             (uint32_t)DBO_CMDC_ProcessSearchTimeout,
#endif
                                             &timeout_info,
                                             sizeof(DBO_CMDC_SEARCH_REQ_TIMEOUT));
        if(SYSTEMITC_OK == itc_status)
        {
            DBO_CMDC_LOG_INFO1(("Search request timeout event posted, "
                                "plugin_info = 0x%X, session_info = 0x%X",
                                plugin_info,
                                plugin_info->dbo_plugin_internal.session_info));
        }
        else
        {
            DBO_CMDC_LOG_FATAL(("Search request timeout event posting failed, "
                                "itc_status = 0x%X, plugin_info = 0x%X, session_info = 0x%X",
                                 itc_status, plugin_info,
                                 plugin_info->dbo_plugin_internal.session_info));
        }
    }

    DBO_CMDC_LOG_FN_EXIT(0);
    return;
}


static void GetNearestSkipPerCacheBlock(
                                uint32_t                    request_start_indx,
                                uint32_t                    request_end_indx,
                                uint32_t                    total_available_results,
                                bool                         carousel_mode,
                                DBO_CMDC_CACHE_BLOCK        *cache_block,
                                DBO_CMDC_PAGINATION_PARAMS  *pagination_params
                                )
{
    int32_t             skip_indx_forward = 256;
    int32_t             skip_indx_backward = 256;
    SYSTEMSTRING_Handle locator_string_backward = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle locator_string_forward = SYSTEMSTRING_NULL_HANDLE;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    /** Sometimes EPG requests can be carouselled, So better to handle
     * as 2 different scenarios. One when request is not carouselled
     * Second when request is carouselled.
     */
    if(request_start_indx < request_end_indx)
    {
        if((request_start_indx < cache_block->start_indx) &&
           (request_end_indx < cache_block->start_indx)
          )
        {
            locator_string_backward = cache_block->start_indx_locator;
            skip_indx_backward = (cache_block->start_indx - request_end_indx);

            locator_string_forward = cache_block->end_indx_locator;
            if(carousel_mode)
            {
                skip_indx_forward = ((total_available_results - cache_block->end_indx)
                                     + request_start_indx);
            }
        }
        else if((request_start_indx < cache_block->start_indx) &&
                (cache_block->start_indx < request_end_indx)
               )
        {
            locator_string_backward = cache_block->end_indx_locator;
            skip_indx_backward = (cache_block->end_indx - request_end_indx);

            locator_string_forward = cache_block->start_indx_locator;
            skip_indx_forward = (request_start_indx - cache_block->start_indx);
        }
        else
        {
            locator_string_forward = cache_block->end_indx_locator;
            skip_indx_forward = (request_start_indx - cache_block->end_indx);

            locator_string_backward = cache_block->start_indx_locator;
            if(carousel_mode)
            {
                skip_indx_backward = ((total_available_results - request_end_indx)
                                      + cache_block->start_indx);
            }
        }
    }
    else
    {
        if((request_end_indx < cache_block->start_indx) &&
           (request_start_indx < cache_block->start_indx)
          )
        {
            locator_string_forward = cache_block->start_indx_locator;
            skip_indx_forward = (request_start_indx - cache_block->start_indx);

            locator_string_backward = cache_block->end_indx_locator;
            skip_indx_backward = ((cache_block->end_indx - total_available_results)
                                  - request_end_indx);
        }
        else if((request_end_indx < cache_block->start_indx) &&
                (cache_block->start_indx < request_start_indx)
               )
        {
            locator_string_forward = cache_block->end_indx_locator;
            skip_indx_forward = (request_start_indx - cache_block->end_indx);

            locator_string_backward = cache_block->start_indx_locator;
            skip_indx_backward = (cache_block->start_indx - request_end_indx);
        }
        else
        {
            locator_string_forward = cache_block->start_indx_locator;
            skip_indx_forward = ((request_start_indx - total_available_results)
                                 - cache_block->start_indx);

            locator_string_backward = cache_block->end_indx_locator;
            skip_indx_backward = (cache_block->end_indx - request_end_indx);
        }
    }

    DBO_CMDC_LOG_INFO1(("skip_indx_forward = %d, skip_indx_backward = %d",
                        skip_indx_forward, skip_indx_backward));

    if(ABSOLUTE_VALUE(skip_indx_forward) <= ABSOLUTE_VALUE(skip_indx_backward))
    {
        pagination_params->skip_indx = skip_indx_forward;
        pagination_params->direction = CMDC_API_PB_DIRECTION_FORWARD;
        pagination_params->locator = locator_string_forward;
        pagination_params->expected_result_indx = request_start_indx;
    }
    else
    {
        pagination_params->skip_indx = skip_indx_backward;
        pagination_params->direction = CMDC_API_PB_DIRECTION_BACKWARD;
        pagination_params->locator = locator_string_backward;
        pagination_params->expected_result_indx = request_end_indx;
    }

    DBO_CMDC_LOG_FN_EXIT(0);
    return;
}


void GetNearestSkipIndexOverAll(uint32_t                    request_start_indx,
                                uint32_t                    request_end_indx,
                                uint32_t                    total_available_results,
                                bool                        carousel_mode,
                                DBO_CMDC_CACHE_BLOCK        *cache_block,
                                DBO_CMDC_PAGINATION_PARAMS  *pagination_params
                                )
{
    DBO_CMDC_PAGINATION_PARAMS  temp_pagination_params[2];

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    if(cache_block[0].attribute & DBO_PLUGIN_CACHE_ATTRIB_ALLOCATED)
    {
        GetNearestSkipPerCacheBlock(request_start_indx,
                                    request_end_indx,
                                    total_available_results,
                                    carousel_mode,
                                    &(cache_block[0]),
                                    &(temp_pagination_params[0])
                                    );
    }

   if(cache_block[1].attribute & DBO_PLUGIN_CACHE_ATTRIB_ALLOCATED)
    {
       GetNearestSkipPerCacheBlock(request_start_indx,
                                   request_end_indx,
                                   total_available_results,
                                   carousel_mode,
                                   &(cache_block[1]),
                                   &(temp_pagination_params[1])
                                   );
    }

    DBO_CMDC_LOG_INFO1(("skip_indx1 = %d(direction=%d) exp_retrieval_indx = %d, "
                        "skip_indx2 = %d(direction=%d) exp_retrieval_indx = %d",
                        temp_pagination_params[0].skip_indx,
                        temp_pagination_params[0].direction,
                        temp_pagination_params[0].expected_result_indx,
                        temp_pagination_params[1].skip_indx,
                        temp_pagination_params[1].direction,
                        temp_pagination_params[1].expected_result_indx));

    if(ABSOLUTE_VALUE(temp_pagination_params[0].skip_indx) <=
       ABSOLUTE_VALUE(temp_pagination_params[1].skip_indx)
      )
    {
        memcpy(pagination_params,
               temp_pagination_params,
               sizeof(DBO_CMDC_PAGINATION_PARAMS));
    }
    else
    {
        memcpy(pagination_params,
               &(temp_pagination_params[1]),
               sizeof(DBO_CMDC_PAGINATION_PARAMS));
    }

    DBO_CMDC_LOG_FN_EXIT(0);
    return;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_ProcessContentListResponse
 *  Description   : This is the handler for SEARCH responses. Based on the state
 *                  of the SEARCH session, response received from CMDC-C will be
 *                  ignored or taken for further processing(retrieval of the data
 *                  and insertion data into SEARCH database).
 *  Parameters    : [in]cmdc_resp_info - copied CMDC-C response information.
 *                  [in]plugin_info - pointer to CMDC-Plugin data structures.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - when able to process SEARCH response
 *                  succesfully.
 *                  DP_API_STATUS_NOT_OK - otherwise.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_ProcessContentListResponse(
                                    DBO_CMDC_REQ_RESPONSE_INFO  *cmdc_resp_info,
                                    DBO_SEARCH_PLUGIN_INFO      *plugin_info
                                    )
{
    SYSTEM_STATUS               ret_status = DP_API_STATUS_NOT_OK;
    DBO_SEARCH_REQ_SESSION      *session_info = NULL;
    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info = NULL;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    plugin_int_info = &(plugin_info->dbo_plugin_internal);
    session_info = plugin_info->dbo_plugin_internal.session_info;

    if(DBO_SEARCH_STATUS_IN_PROGRESS == plugin_int_info->search_status)
    {
        DBO_CMDC_LOG_INFO1(("CMDC response status = 0x%X, total results = %d, max_events = %u",
                            cmdc_resp_info->response.status,
                            cmdc_resp_info->response.total,
                            session_info->filter.gs_filter.max_events));

        if((0U != session_info->filter.gs_filter.max_events) &&
           (cmdc_resp_info->response.total > session_info->filter.gs_filter.max_events)
          )
        {
            cmdc_resp_info->response.total = session_info->filter.gs_filter.max_events;
            DBO_CMDC_LOG_INFO1(("Limiting total available results as configured max_results = %u",
                                session_info->filter.gs_filter.max_events));
        }

        if(CMDC_API_STATUS_OK == cmdc_resp_info->response.status)
        {
            plugin_int_info->total_available_results = cmdc_resp_info->response.total;
            plugin_int_info->search_status = DBO_SEARCH_STATUS_SUCCESS;
        }
        else
        {
            DBO_CMDC_LOG_ERROR(("CMDC errorId = %d, errorSource = %d",
                                cmdc_resp_info->error_info.errorId,
                                cmdc_resp_info->error_info.errorSource));

            if(CMDC_API_ERROR_ID_DATA_UNAVAILABLE == cmdc_resp_info->error_info.errorId)
            {
                plugin_int_info->total_available_results = 0U;
                plugin_int_info->search_status = DBO_SEARCH_STATUS_SUCCESS;
            }
            else
            {
                plugin_int_info->total_available_results = 0U;
                plugin_int_info->search_status = DBO_SEARCH_STATUS_FAILED;
            }
        }

        if(0U != plugin_int_info->total_available_results)
        {
            UpdateContentListResultstoDB(cmdc_resp_info,
                                         plugin_info);
        }

        DBO_SearchPluginAsyncNotifyCallback(DBO_SEARCH_PLUGIN_ASYNC_EVENT_SEARCH_STATUS,
                                            plugin_info);
    }
    else if(DBO_SEARCH_RETRIEVAL_STATUS_IN_PROGRESS == plugin_int_info->retrieval_status)
    {
        DBO_CMDC_LOG_INFO1(("CMDC response status = 0x%X, total results = %d",
                            cmdc_resp_info->response.status,
                            cmdc_resp_info->response.total));

        if(CMDC_API_STATUS_OK == cmdc_resp_info->response.status)
        {
            ret_status = UpdateContentListResultstoDB(cmdc_resp_info,
                                                      plugin_info);

            plugin_int_info->retrieval_status = ((DP_API_STATUS_OK == ret_status) ?
                                                 DBO_SEARCH_RETRIEVAL_STATUS_SUCCESS :
                                                 DBO_SEARCH_RETRIEVAL_STATUS_FAILED);
        }
        else
        {
            ret_status = DP_API_STATUS_NOT_OK;
            plugin_int_info->retrieval_status = DBO_SEARCH_RETRIEVAL_STATUS_FAILED;

            DBO_CMDC_LOG_ERROR(("CMDC errorId = %d, errorSource = %d",
                                cmdc_resp_info->error_info.errorId,
                                cmdc_resp_info->error_info.errorSource));
        }

        DBO_SearchPluginAsyncNotifyCallback(DBO_SEARCH_PLUGIN_ASYNC_EVENT_RETRIEVAL_STATUS,
                                            plugin_info);
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SystemStringGetBytes
 *  Description   : This function extracts plain-string from system-string
 *                  handle. String encoded in system-string is UTF8 format (as
 *                  CMDC server uses UTF-8 encoding), so extraction also done
 *                  using same encoding format.
 *  Parameters    : [in]handle - system-string handle.
 *                  [in-out]buffer - buffer in which plain-string is filled.
 *                  [in]buffer_len - buffer length passed.
 *                  [in-out]actual_len - length of the string filled.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - when able to extract string from
 *                  system-string.
 *                  DP_API_STATUS_NOT_OK - otherwise.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_CMDC_SystemStringGetBytes(SYSTEMSTRING_Handle handle,
                                            UBYTE               *buffer,
                                            ULONG               buffer_len,
                                            ULONG               *actual_len
                                            )
{
    ULONG           byte_len = 0U;
    SYSTEM_STATUS   sysstr_status = SYSTEMSTRING_STATUS_FAILED;
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    sysstr_status = SYSTEMSTRING_GetByteLength(handle,
                                               SYSTEMSTRING_ENCODING_UTF8,
                                               (uint32_t*)&byte_len);
    if(SYSTEMSTRING_STATUS_OK == sysstr_status)
    {
        if(byte_len >= buffer_len)
        {
            byte_len = (buffer_len - 1U);
        }

        sysstr_status = SYSTEMSTRING_GetBytes(handle,
                                              SYSTEMSTRING_ENCODING_UTF8,
                                              byte_len,
                                              (uint32_t*)actual_len,
                                              buffer);
        if(SYSTEMSTRING_STATUS_OK == sysstr_status)
        {
            *(buffer + byte_len) = '\0';
            ret_status = DP_API_STATUS_OK;
        }
        else
        {
            DBO_CMDC_LOG_ERROR(("SYSTEMSTRING_GetBytes failed, status = 0x%X",
                                sysstr_status));
        }
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("SYSTEMSTRING_GetByteLength failed, status = 0x%X",
                            sysstr_status));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SystemStringGetContentGenre
 *  Description   : This function extracts genre, sub-genre in integer format
 *                  from system-string handle. String encoded in system-string
 *                  is of the format a~b, where a is genre encoded in hexadecimal
 *                  byte and b is sub-genre encoded in hexadecimal byte.
 *  Parameters    : [in]genre_str_hndl - genre system-string handle.
 *                  [out]main_genre - main genre value.
 *                  [out]sub_genre - sub genre value.
 *  Changes       :
 *  Returns       : SYSTEM_STATUS - DP_API_STATUS_OK if genre parsed successfully.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_CMDC_SystemStringGetContentGenre(
                                    SYSTEMSTRING_Handle genre_str_hndl,
                                    UBYTE *main_genre,
                                    UBYTE *sub_genre
                                    )
{
    UBYTE           buffer[10];
    ULONG           actual_buf_len = 0U;
    ULONG           num_params_scanned = 0U;
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    ret_status = DBO_CMDC_SystemStringGetBytes(genre_str_hndl,
                                               buffer,
                                               sizeof(buffer),
                                               &actual_buf_len);
    if(DP_API_STATUS_OK == ret_status)
    {
        num_params_scanned = sscanf((char *)buffer,
                                    "%X~%X",
                                    (unsigned int *)main_genre,
                                    (unsigned int *)sub_genre);

        if(DBO_CMDC_NUM_GENRE_SUBGENRE_PARAMS != num_params_scanned)
        {
            DBO_CMDC_LOG_ERROR(("Error while retrieving genre"));
        }
    }
    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_ReqResponseCb
 *  Description   : This is the callback registered with CMDC-C for both SEARCH
 *                  and GRID functionalities. This function copies basic data
 *                  (like CMDC-C response-handle, error_data etc.) from response,
 *                  and posts an event to Plugin task. Actual processing or
 *                  retrieval of the data is done from Plugin context.
 *  Parameters    : [in]response - CMDC-C response structure
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void DBO_CMDC_ReqResponseCb(CMDC_API_Notify_Response_t  *response)
{
    SYSTEM_STATUS               itc_status = SYSTEMITC_NOT_OK;
    DBO_CMDC_REQ_RESPONSE_INFO  response_info = {{0}};

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    if(NULL != response)
    {
        memcpy(&(response_info.response),
               response,
               sizeof(CMDC_API_Notify_Response_t));

        if(NULL != response->error_response)
        {
            memcpy(&(response_info.error_info),
                   response->error_response,
                   sizeof(CMDC_API_Error_Response_t));
        }

        itc_status = SYSTEMITC_API_PostEvent(&g_dbo_cmdc_queue_handle,
#ifdef ENABLE_LP64_SUPPORT
                                             (uintptr_t)DBO_CMDC_ProcessCMDCResponse,
#else
                                             (uint32_t)DBO_CMDC_ProcessCMDCResponse,
#endif
                                             &response_info,
                                             sizeof(DBO_CMDC_REQ_RESPONSE_INFO));
        if(SYSTEMITC_OK == itc_status)
        {
            DBO_CMDC_LOG_INFO1(("cmdc response event posted, "
                                "plugin_info = 0x%X",
                                response->user_tag));
        }
        else
        {
            DBO_CMDC_LOG_FATAL(("cmdc response event posting failed, "
                                "plugin_info = 0x%X, itc_status = 0x%X",
                                response->user_tag, itc_status));
        }
    }

    DBO_CMDC_LOG_FN_EXIT(0U);
    return;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_CreateSearchPropertyCollection
 *  Description   : This function will create search property collection handle
 *                  for list of content list properties.
 *
 *  Parameters    : None.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if the handle is created successfully.
 *                  DP_API_STATUS_NOT_OK - if failed to create the handle.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_CMDC_CreateSearchPropertyCollection(void)
{
    ULONG           num_of_props = 0U;
    SYSTEM_STATUS   cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    num_of_props = (sizeof(f_dbo_cmdc_search_prop_list) / sizeof(uint32_t));

    cmdc_status = CMDC_API_Create_PropertyCollection(g_dbo_cmdc_client_hndl,
                                                     num_of_props,
                                                     f_dbo_cmdc_search_prop_list,
                                                     &f_dbo_cmdc_search_prop_handle);
    if(CMDC_API_STATUS_OK == cmdc_status)
    {
        ret_status = DP_API_STATUS_OK;
        DBO_CMDC_LOG_INFO1(("Property collection is created for Search with CMDC"));
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("CMDC_API_Create_PropertyCollection failed for Search, "
                            "status = 0x%X", cmdc_status));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_CreateGridPropertyCollection
 *  Description   : This function will create grid property collection handle
 *                  for grid list properties.
 *
 *  Parameters    : None.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if the handle is created successfully.
 *                  DP_API_STATUS_NOT_OK - if failed to create the handle.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_CMDC_CreateGridPropertyCollection(void)
{
    ULONG           num_of_props = 0U;
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS   cmdc_status = CMDC_API_STATUS_FAILED;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    num_of_props = (sizeof(f_dbo_cmdc_grid_prop_list)/sizeof(uint32_t));

    cmdc_status = CMDC_API_Create_PropertyCollection(g_dbo_cmdc_client_hndl,
                                                     num_of_props,
                                                     f_dbo_cmdc_grid_prop_list,
                                                     &f_dbo_cmdc_grid_prop_handle);
    if(CMDC_API_STATUS_OK == cmdc_status)
    {
        ret_status = DP_API_STATUS_OK;
        DBO_CMDC_LOG_INFO1(("Property collection is created for Grid with CMDC"));
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("CMDC_API_Create_PropertyCollection failed for Grid, "
                            "status = 0x%X", cmdc_status));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_ProcessCMDCResponse
 *  Description   : This function handler will process CMDC response based on
 *                  response type and destroy CMDC response.
 *
 *  Parameters    : handler_param[IN] - Payload or Parameter of Handler.
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void DBO_CMDC_ProcessCMDCResponse(void   *handler_param)
{
    DBO_SEARCH_PLUGIN_INFO      *plugin_info = NULL;
    DBO_CMDC_REQ_RESPONSE_INFO  *cmdc_resp_info = handler_param;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    if(NULL != cmdc_resp_info)
    {
        plugin_info = (DBO_SEARCH_PLUGIN_INFO *)(cmdc_resp_info->response.user_tag);

        /* Either search should be in progress or retrieval in progress. */
        if((NULL != plugin_info) &&
           ((DBO_SEARCH_STATUS_IN_PROGRESS == plugin_info->dbo_plugin_internal.search_status) ||
            (DBO_SEARCH_RETRIEVAL_STATUS_IN_PROGRESS == plugin_info->dbo_plugin_internal.retrieval_status)) &&
           (plugin_info->dbo_plugin_internal.plugin.cmdc_search_info.cmdc_request_handle == cmdc_resp_info->response.request_handle))
        {
            /* Cancel alarm if it is active. */
            if(SYSTEMALARM_HANDLE_ILLEGAL != plugin_info->dbo_plugin_internal.plugin.cmdc_search_info.alarm_hdl)
            {
                (void)SYSTEMALARM_Cancel(plugin_info->dbo_plugin_internal.plugin.cmdc_search_info.alarm_hdl);
                plugin_info->dbo_plugin_internal.plugin.cmdc_search_info.alarm_hdl = SYSTEMALARM_HANDLE_ILLEGAL;
            }

            if(CMDC_API_RETRIEVAL_TYPE_GRID_LIST == cmdc_resp_info->response.responseType)
            {
                DBO_CMDC_ProcessGridListResponse(cmdc_resp_info,
                                                 plugin_info);
            }
            else
            {
                DBO_CMDC_ProcessContentListResponse(cmdc_resp_info,
                                                    plugin_info);
            }
        }
        else if(NULL != plugin_info)
        {
            DBO_CMDC_LOG_ERROR(("srch_status %d retrv_status %d resp_req_hdl 0x%x", plugin_info->dbo_plugin_internal.search_status,
                                                      plugin_info->dbo_plugin_internal.retrieval_status,
                                                      cmdc_resp_info->response.request_handle));
        }

        CMDC_API_Destroy_Response(g_dbo_cmdc_client_hndl,
                                  cmdc_resp_info->response.response_handle);
    }

    DBO_CMDC_LOG_FN_EXIT(0U);
    return;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetSearchReqAlarm
 *  Description   : This function will set alarm for search request with specific
 *                  timeout and alarm handle will be updated to plugin info.
 *
 *  Parameters    : timeout - timeout in milli-seconds.
 *                  plugin_info[IN] - Reference to Plugin info.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if the alarm is set successfully.
 *                  DP_API_STATUS_NOT_OK - if failed to set the alarm.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_CMDC_SetSearchReqAlarm(
                                    USHORT                  timeout,
                                    DBO_SEARCH_PLUGIN_INFO  *plugin_info
                                   )
{
    SYSTEM_STATUS               ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS               sysalarm_status = SYSTEMALARM_STATUS_FAILED;
    DBO_CMDC_SEARCH_INFO        *cmdc_search_info = NULL;
    SYSTEMALARM_ALARM_INFO      alarm_info = {{{0}}};
    DBO_SEARCH_REQ_SESSION      *session_info = NULL;
    SYSTEMALARM_ALARM_HANDLE    alarm_hndl = SYSTEMALARM_HANDLE_ILLEGAL;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    session_info = plugin_info->dbo_plugin_internal.session_info;
    cmdc_search_info = &(plugin_info->dbo_plugin_internal.plugin.cmdc_search_info);

    if(SYSTEMALARM_HANDLE_ILLEGAL != cmdc_search_info->alarm_hdl)
    {
        (void)SYSTEMALARM_Cancel(cmdc_search_info->alarm_hdl);
        cmdc_search_info->alarm_hdl = SYSTEMALARM_HANDLE_ILLEGAL;
    }

    if(0U != timeout)
    {
        alarm_info.is_absolute = (bool)FALSE;
        alarm_info.alarm_data.rel_info.is_repeating = (bool)FALSE;
        alarm_info.alarm_data.rel_info.timeout = timeout;
        alarm_info.alarm_data.rel_info.user_data = (uint32_t)plugin_info;
        alarm_info.alarm_data.rel_info.callback = DBO_CMDC_AlarmCallback;

        sysalarm_status = SYSTEMALARM_Set(&alarm_info,
                                          &alarm_hndl);
        if(SYSTEMALARM_STATUS_OK == sysalarm_status)
        {
            cmdc_search_info->alarm_hdl = alarm_hndl;
            ret_status = DP_API_STATUS_OK;
            DBO_CMDC_LOG_INFO1(("Search timer triggered, session_info = 0x%X, "
                                "timeout = %umsec, alarm_hndl = 0x%X",
                                session_info, timeout, alarm_hndl));
        }
        else
        {
            DBO_CMDC_LOG_ERROR(("SYSTEMALARM_Set failed, status = 0x%X, "
                                "session_info = 0x%X, timeout = %umsec",
                                sysalarm_status, session_info, timeout));
        }
    }
    else
    {
        ret_status = DP_API_STATUS_OK;
        DBO_CMDC_LOG_WARN(("Indefinate timeout for search, session_info = 0x%X",
                            session_info));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_ProcessSearchTimeout
 *  Description   : This function handler will process search timeout scenario
 *                  by cancelling current request and providing the timeout status
 *                  to DBO callback interface.
 *
 *  Parameters    : handler_param[IN] - Payload or Parameter of Handler.
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void DBO_CMDC_ProcessSearchTimeout(void  *handler_param)
{
    bool                        is_cancel_req_required = true;
    DBO_CMDC_SEARCH_INFO        *search_info = NULL;
    DBO_SEARCH_PLUGIN_INFO      *plugin_info = NULL;
    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info = NULL;
    DBO_CMDC_SEARCH_REQ_TIMEOUT *payload = handler_param;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    if(NULL != payload)
    {
        plugin_info = payload->plugin_info;
        plugin_int_info = &(plugin_info->dbo_plugin_internal);
        search_info = &(plugin_int_info->plugin.cmdc_search_info);

        /** There might be some delay in processing timeout callback
         * (e.g. timeout event piggy-backed in DBO CMDC Task queue),
         * to avoid race conditions better to check validity of handles.
         */
        if(search_info->alarm_hdl == payload->alarm_hndl)
        {
            search_info->alarm_hdl = SYSTEMALARM_HANDLE_ILLEGAL;

            if(DBO_SEARCH_STATUS_IN_PROGRESS == plugin_int_info->search_status)
            {
                plugin_int_info->search_status = DBO_SEARCH_STATUS_TIMEDOUT;
                DBO_SearchPluginAsyncNotifyCallback(DBO_SEARCH_PLUGIN_ASYNC_EVENT_SEARCH_STATUS,
                                                    plugin_info);
            }
            else if(DBO_SEARCH_RETRIEVAL_STATUS_IN_PROGRESS == plugin_int_info->retrieval_status)
            {
                plugin_int_info->retrieval_status = DBO_SEARCH_RETRIEVAL_STATUS_TIMEDOUT;
                DBO_SearchPluginAsyncNotifyCallback(DBO_SEARCH_PLUGIN_ASYNC_EVENT_RETRIEVAL_STATUS,
                                                    plugin_info);
            }
            else
            {
                is_cancel_req_required = false;
            }

            if((is_cancel_req_required) &&
               (CMDC_API_INVALID_HANDLE != search_info->cmdc_request_handle))
            {
                DBO_CMDC_LOG_INFO1(("Cancelling on-going CMDC request, hndl = 0x%X, "
                                    "session_info = 0x%X",
                                    search_info->cmdc_request_handle, search_info));
                CMDC_API_Cancel_Request(search_info->cmdc_request_handle);
            }
        }
    }

    DBO_CMDC_LOG_FN_EXIT(0U);
    return;
}



SYSTEM_STATUS DBO_CMDC_PerformCmdcRequest(
                                    DBO_SEARCH_REQ_SESSION  *session_info,
                                    DBO_SEARCH_PLUGIN_INFO  *plugin_info,
                                    DBO_CMDC_SEARCH_INFO    *cmdc_search_info
                                    )
{
    SYSTEM_STATUS                       return_status = DP_API_STATUS_NOT_OK;
    GLOBAL_SEARCH_FILTER                *search_filters = NULL;
    CMDC_API_Request_Handle             request_handle = CMDC_API_INVALID_HANDLE;
    CMDC_API_PB_Direction_t             direction = CMDC_API_PB_FILTER_DIRECTION_UNDEF;
    CMDC_API_Retrieval_Type_t           retrieval_type = CMDC_API_RETRIEVAL_TYPE_UNDEF;
    CMDC_API_Request_Config_Params_t    config_params;
    bool                                search_string_filter_set = FALSE;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    search_filters = &(session_info->filter.gs_filter);

    CMDC_API_Create_RequestHandle(g_dbo_cmdc_client_hndl,
                                  &request_handle);

    return_status = DBO_CMDC_SetFilterParameters(search_filters,
                                 request_handle,
                                 plugin_info->content_type,
                                 &retrieval_type,
                                 &direction);
    if(SYSTEM_STATUS_IS_OK(return_status))
    {
        if((GSA_SEARCH_TYPE_NORMAL_SEARCH == search_filters->search_type) &&
           (CMDC_API_RETRIEVAL_TYPE_CONTENT_GROUP_MEMBER != retrieval_type)
          )
        {
            DBO_CMDC_SetSortParameters(&(session_info->sort_criteria),
                                       request_handle);
        }

        config_params.callback = DBO_CMDC_ReqResponseCb;
        config_params.user_tag = (CMDC_API_UserTag)plugin_info;
        config_params.reqId = retrieval_type;

        /* Check if the search string was set as one of the filter parameters */
        search_string_filter_set = IS_FILTER_SET(search_filters->filter_mask_hi, search_filters->filter_mask_lo, FILTER_MASK_SEARCH_STRING);
	
        /*In viasat in pf banner we should be able to navigate past events from the current event  */
        /* where we show all metadata such as synopsis,catcup, etc for past events also. This requires Group4*/
        /*In this content list query, query direction will be GRID_QUERY_DIRECTION_REVERSE*/
        if((GSA_SEARCH_TYPE_GRID_REQUEST == search_filters->search_type) ||
            (GRID_QUERY_DIRECTION_REVERSE == search_filters->grid_query_direction ))
        {
            /** To be inline with CAL, choose "Group4" pset for all Grid requests.
             * Hence we are not using the property collection created during
             * boot-up, i.e. f_dbo_cmdc_grid_prop_handle.
             */
            config_params.prop_collection_handle = CMDC_API_INVALID_PROPERTY_COLLECTION_HANDLE;
            config_params.prop_set_id = (uint8_t *)"Group4";
        }
        /* this condition explicitly added for viasat proj. required property for Content query is available only in Group4 */
        /* since origin type is the only conflicting property b/w astro & viasat, checking for origin LOCAL */
        /* TODO: based on discussion, FD/config changes required to update the property */
        else if(GSA_SEARCH_TYPE_NORMAL_SEARCH == search_filters->search_type &&
                (TRUE == DBO_IsLocalOriginFilterTypeSetForSourceSI(&search_filters->origin_filter_list)))
        {
            config_params.prop_collection_handle = CMDC_API_INVALID_PROPERTY_COLLECTION_HANDLE;
            config_params.prop_set_id = (uint8_t *)"Group4";
        }
        /* this condition explicitly added for viasat project.    */
        /* Required property for CMDC LTV Search Content List Query is available only in Group4 */
        /* TODO: based on discussion, FD/config changes required to update the property   */
        else if((GSA_SEARCH_TYPE_NORMAL_SEARCH == search_filters->search_type) &&
                 (search_string_filter_set == TRUE) && (session_info->filter.gs_filter.source == GSA_SEARCH_SOURCE_SI))
        {
            config_params.prop_collection_handle = CMDC_API_INVALID_PROPERTY_COLLECTION_HANDLE;
            config_params.prop_set_id = (uint8_t *)"Group4";
        }
        else
        {
            config_params.prop_collection_handle = f_dbo_cmdc_search_prop_handle;
            config_params.prop_set_id = NULL;
        }

        CMDC_API_Configure_Request(request_handle,
                                   CMDC_API_REQUEST_CONFIG_PARAMS,
                                   &config_params);

        CMDC_API_Perform_Request(request_handle);

        cmdc_search_info->cmdc_request_handle = request_handle;
        cmdc_search_info->retrieval_type = config_params.reqId;
        cmdc_search_info->request_indx = 0U;
        cmdc_search_info->request_direction = direction;
        cmdc_search_info->alarm_hdl = SYSTEMALARM_HANDLE_ILLEGAL;

        cmdc_search_info->cache_block[0].attribute = DBO_PLUGIN_CACHE_ATTRIB_FREE;
        cmdc_search_info->cache_block[1].attribute = DBO_PLUGIN_CACHE_ATTRIB_FREE;

        DBO_CMDC_SetSearchReqAlarm(search_filters->timeout,
                                   plugin_info
                                  );

        return_status = DP_API_STATUS_OK;
    }
    else
    {
        return_status = DP_API_STATUS_NOT_OK;
        CMDC_API_Destroy_Request(request_handle);
        cmdc_search_info->cmdc_request_handle = CMDC_API_INVALID_HANDLE;
    }

    DBO_CMDC_LOG_INFO1(("Notifying search_status as in-progress to ODMgr, "
                        "session_info = 0x%X", session_info));

    DBO_CMDC_LOG_FN_EXIT(return_status);
    return return_status;
}


SYSTEM_STATUS DBO_CMDC_DestroyCmdcRequest(DBO_CMDC_SEARCH_INFO  *search_info)
{
    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    /* Cancel alarm if it is active. */
    if(SYSTEMALARM_HANDLE_ILLEGAL != search_info->alarm_hdl)
    {
        (void)SYSTEMALARM_Cancel(search_info->alarm_hdl);
        search_info->alarm_hdl = SYSTEMALARM_HANDLE_ILLEGAL;
    }

    if(CMDC_API_INVALID_HANDLE != search_info->cmdc_request_handle)
    {
        CMDC_API_Destroy_Request(search_info->cmdc_request_handle);
        search_info->cmdc_request_handle = CMDC_API_INVALID_HANDLE;
    }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


static uint32_t MatchRequestStartIndexWithCache(
                                uint32_t                    req_start_indx,
                                uint32_t                    total_available,
                                DBO_CMDC_CACHE_BLOCK        *cache_block,
                                DBO_CMDC_PAGINATION_PARAMS  *pagination_params
                                )
{
    uint32_t    indx = 0U;
    uint32_t    num_matching_results = 0U;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    while(indx < DBO_CMDC_MAX_NUM_OF_CACHE_BLOCKS)
    {
        DBO_CMDC_LOG_INFO1(("cache_block[%d] - attribute = 0x%X, start_indx = %d"
                            ", end_indx = %d", indx, cache_block->attribute,
                            cache_block->start_indx, cache_block->end_indx));

        if((cache_block->attribute & DBO_PLUGIN_CACHE_ATTRIB_ALLOCATED) &&
           (cache_block->start_indx <= req_start_indx) &&
           (req_start_indx <= cache_block->end_indx)
          )
        {
            num_matching_results = ((cache_block->end_indx - req_start_indx) + 1);
            cache_block->attribute |= DBO_PLUGIN_CACHE_ATTRIB_LOCKED;

            /** If at all we need to go on-demand for fetching remaining results
            * (num of cache results less than requested)we need this information.
            */
            pagination_params->skip_indx = 1;
            pagination_params->direction = CMDC_API_PB_DIRECTION_FORWARD;
            pagination_params->locator = cache_block->end_indx_locator;
            if(cache_block->end_indx == (total_available - 1))
            {
                pagination_params->expected_result_indx = 0U;
            }
            else
            {
                pagination_params->expected_result_indx = (cache_block->end_indx + 1);
            }
            break;
        }

        ++cache_block;
        ++indx;
    }

    DBO_CMDC_LOG_FN_EXIT(num_matching_results);
    return num_matching_results;
}


static uint32_t MatchRequestEndIndexWithCache(
                                uint32_t                    req_end_indx,
                                uint32_t                    total_available,
                                DBO_CMDC_CACHE_BLOCK        *cache_block,
                                DBO_CMDC_PAGINATION_PARAMS  *pagination_params
                                )
{
    uint32_t    indx = 0U;
    uint32_t    num_matching_results = 0U;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    while(indx < DBO_CMDC_MAX_NUM_OF_CACHE_BLOCKS)
    {
        DBO_CMDC_LOG_INFO1(("cache_block[%d] - attribute = 0x%X, start_indx = %d"
                            ", end_indx = %d", indx, cache_block->attribute,
                            cache_block->start_indx, cache_block->end_indx));

        if((cache_block->attribute & DBO_PLUGIN_CACHE_ATTRIB_ALLOCATED) &&
           (cache_block->start_indx <= req_end_indx) &&
           (req_end_indx <= cache_block->end_indx)
          )
        {
            num_matching_results = ((req_end_indx - cache_block->start_indx) + 1);
            cache_block->attribute |= DBO_PLUGIN_CACHE_ATTRIB_LOCKED;

            /** If at all we need to go on-demand for fetching remaining results
            * (num of cache results less than requested)we need this information.
            */
            pagination_params->skip_indx = 1;
            pagination_params->direction = CMDC_API_PB_DIRECTION_BACKWARD;
            pagination_params->locator = cache_block->start_indx_locator;
            if(0U == cache_block->start_indx)
            {
                pagination_params->expected_result_indx = (total_available - 1);
            }
            else
            {
                pagination_params->expected_result_indx = (cache_block->start_indx - 1);
            }
            break;
        }

        ++cache_block;
        ++indx;
    }

    DBO_CMDC_LOG_FN_EXIT(num_matching_results);
    return num_matching_results;
}


static SYSTEM_STATUS MakeOnDemandPaginationQuery(
                                uint32_t                    num_results_ondemand,
                                DBO_CMDC_SEARCH_INFO        *cmdc_search_info,
                                DBO_CMDC_PAGINATION_PARAMS  *pagination_params
                                )
{
    uint32_t                    num_of_filters = 0U;
    SYSTEM_STATUS               cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEM_STATUS               ret_status = DP_API_STATUS_NOT_OK;
    CMDC_API_Filter_Info_t      filter_info[DBO_CMDC_MAX_RETRIEVAL_FILTERS];
    CMDC_API_Filter_Params_t    reset_filter = CMDC_API_FILTER_LAST;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    do
    {
        filter_info[num_of_filters].filter_param_id = CMDC_API_FILTER_S_LOCATOR;
        filter_info[num_of_filters].num_of_values = 1U;
        filter_info[num_of_filters].value.str_handle = &(pagination_params->locator);
        ++num_of_filters;

        filter_info[num_of_filters].filter_param_id = CMDC_API_FILTER_I_COUNT;
        filter_info[num_of_filters].num_of_values = 1U;
        filter_info[num_of_filters].value.int_value = &num_results_ondemand;
        ++num_of_filters;

        filter_info[num_of_filters].filter_param_id = CMDC_API_FILTER_I_SKIP_INDEX;
        filter_info[num_of_filters].num_of_values = 1U;
        filter_info[num_of_filters].value.int_value = (uint32_t *)&(pagination_params->skip_indx);
        ++num_of_filters;

        filter_info[num_of_filters].filter_param_id = CMDC_API_FILTER_I_DIRECTION;
        filter_info[num_of_filters].num_of_values = 1U;
        filter_info[num_of_filters].value.int_value = &(pagination_params->direction);
        ++num_of_filters;

        /* This retreival request might have been called after Jump search request.
         * Jump filter needs to be cleared while retrieving the results using locator.
         * Even if this filter is not set in earlier search request, no problem in clearing.
         */
        reset_filter = CMDC_API_FILTER_S_JUMP;
        (void)CMDC_API_Clear_Filter(cmdc_search_info->cmdc_request_handle,
                                    1U,
                                    &reset_filter);

        cmdc_status = CMDC_API_Set_FilterParams(cmdc_search_info->cmdc_request_handle,
                                                num_of_filters,
                                                filter_info);
        if(CMDC_API_STATUS_OK != cmdc_status)
        {
            DBO_CMDC_LOG_ERROR(("CMDC_API_Set_FilterParams failed, cmdc_status = 0x%X",
                                cmdc_status));
            break;
        }

        cmdc_status = CMDC_API_Perform_Request(cmdc_search_info->cmdc_request_handle);
        if(CMDC_API_STATUS_OK != cmdc_status)
        {
            DBO_CMDC_LOG_ERROR(("CMDC_API_Perform_Request failed, cmdc_status = 0x%X",
                                cmdc_status));
            break;
        }

        ret_status = DP_API_STATUS_OK;
    }while(0);

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_ProcessPerformSearchRequest
 *  Description   : This function handler will perform search request with CMDC by
 *                  making use of provided retrieval parameters.
 *
 *  Parameters    : handler_param[IN] - Payload or Parameter of Handler.
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void DBO_CMDC_ProcessPerformSearchRequest(void  *handler_param)
{
    bool                                carousel_mode = false;
    uint32_t                            num_results_matched = 0U;
    uint32_t                            num_results_ondemand = 0U;
    uint32_t                            end_index = 0U;
    DBO_CMDC_SEARCH_INFO                *cmdc_search_info = NULL;
    DBO_SEARCH_REQ_SESSION              *session_info = NULL;
    DBO_CMDC_PAGINATION_PARAMS          pagination_params;
    DBO_SEARCH_PLUGIN_INTERNAL          *plugin_int_info = NULL;
    DBO_PLUGIN_PL_PERFORM_SEARCH_REQ    *payload = handler_param;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    if(NULL != payload)
    {
        plugin_int_info = &(payload->plugin_info->dbo_plugin_internal);
        cmdc_search_info = &(plugin_int_info->plugin.cmdc_search_info);
        session_info = plugin_int_info->session_info;

        cmdc_search_info->cache_block[0].attribute &= ~(DBO_PLUGIN_CACHE_ATTRIB_LOCKED);
        cmdc_search_info->cache_block[1].attribute &= ~(DBO_PLUGIN_CACHE_ATTRIB_LOCKED);

        /* requested number of results shouldnot be more than total available */
        plugin_int_info->nb_elem = LIMIT_TO_MAX_VALUE(plugin_int_info->nb_elem,
                                                      plugin_int_info->total_available_results);

        end_index = (plugin_int_info->start_index + plugin_int_info->nb_elem) - 1U;

        if(GSA_CAROUSEL_MODE_ON == session_info->filter.gs_filter.circular_mode)
        {
            DBO_CMDC_LOG_INFO1(("carousel_mode is enabled"));
            carousel_mode = true;
        }
        if(end_index >= plugin_int_info->total_available_results)
        {
            if(carousel_mode == false)
            {
                end_index =  plugin_int_info->total_available_results - 1;
                plugin_int_info->nb_elem = (end_index - plugin_int_info->start_index) + 1;
            }
            else
            {
                end_index = (end_index - plugin_int_info->total_available_results);
            }
        }
        DBO_CMDC_LOG_INFO1(("start_index: %d, end_index: %d, num_req_results: %d, totat_available_results: %d",
                            plugin_int_info->start_index,
                            end_index,
                            plugin_int_info->nb_elem,
                            plugin_int_info->total_available_results));

        if(plugin_int_info->start_index < plugin_int_info->total_available_results)
        {
            num_results_matched = MatchRequestStartIndexWithCache(plugin_int_info->start_index,
                                                                  plugin_int_info->total_available_results,
                                                                  cmdc_search_info->cache_block,
                                                                  &pagination_params
                                                                 );

            /** cache blocks are mutually exclusive, so there is no problem
             * in checking both start index and end index in all cache blocks.
             */
            num_results_matched += MatchRequestEndIndexWithCache(end_index,
                                                                 plugin_int_info->total_available_results,
                                                                 cmdc_search_info->cache_block,
                                                                 &pagination_params
                                                                );

            DBO_CMDC_LOG_INFO1(("num_results_matched = %d", num_results_matched));

            if(num_results_matched < plugin_int_info->nb_elem)
            {
                num_results_ondemand = (plugin_int_info->nb_elem - num_results_matched);
                if(num_results_matched == 0U)
                {
                    GetNearestSkipIndexOverAll(plugin_int_info->start_index,
                                               end_index,
                                               plugin_int_info->total_available_results,
                                               carousel_mode,
                                               cmdc_search_info->cache_block,
                                               &pagination_params
                                               );
                }

                cmdc_search_info->request_indx = pagination_params.expected_result_indx;
                cmdc_search_info->request_direction = pagination_params.direction;

                MakeOnDemandPaginationQuery(num_results_ondemand,
                                            cmdc_search_info,
                                            &pagination_params
                                           );

                DBO_CMDC_SetSearchReqAlarm(session_info->filter.gs_filter.timeout,
                                           payload->plugin_info
                                          );

                plugin_int_info->retrieval_status = DBO_SEARCH_RETRIEVAL_STATUS_IN_PROGRESS;
                plugin_int_info->retrieved_count = 0U;
            }
            else
            {
                 /* As cache suffice requests, notify retrieval status as complete */
                plugin_int_info->retrieval_status = DBO_SEARCH_RETRIEVAL_STATUS_SUCCESS;
                plugin_int_info->retrieved_count = plugin_int_info->nb_elem;
            }
        }
        else
        {
            plugin_int_info->retrieval_status = DBO_SEARCH_RETRIEVAL_STATUS_FAILED;
            plugin_int_info->retrieved_count = 0U;
        }

        DBO_SearchPluginAsyncNotifyCallback(DBO_SEARCH_PLUGIN_ASYNC_EVENT_RETRIEVAL_STATUS,
                                            payload->plugin_info);
    }

    DBO_CMDC_LOG_FN_EXIT(0);
    return;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_RegisterWithCMDC
 *  Description   : This function initializes CMDC-C module and registers DBO
 *                  as one of the client to CMDC-C. DBO module uses the client
 *                  handle given by CMDC-C for further operations(e.g making
 *                  request to CMDC etc).
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - when able to register with CMDC-C
 *                  DP_API_STATUS_NOT_OK - otherwise.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_CMDC_RegisterWithCMDC(void)
{
    SYSTEM_STATUS   cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    cmdc_status = CMDC_API_PB_Init();
    if(CMDC_API_STATUS_OK == cmdc_status)
    {
        cmdc_status = CMDC_API_Register_Client("DBO_CMDC",
                                               &g_dbo_cmdc_client_hndl);
        if(CMDC_API_STATUS_OK == cmdc_status)
        {
            ret_status = DP_API_STATUS_OK;
            DBO_CMDC_LOG_INFO1(("OD CMDC Plugin registered succesfully with CMDC"));
        }
        else
        {
            CMDC_API_PB_Terminate();

            DBO_CMDC_LOG_ERROR(("Unable to register OD CMDC Plugin with CMDC, "
                                "status = 0x%X", cmdc_status));
        }
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("CMDC_API_PB_Init failed, status = 0x%X",
                            cmdc_status));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}

