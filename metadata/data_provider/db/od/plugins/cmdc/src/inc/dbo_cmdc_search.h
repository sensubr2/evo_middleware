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
#ifndef _DBO_CMDC_SEARCH_H_
#define _DBO_CMDC_SEARCH_H_


/**
 *defines
 */
#ifdef DBO_CONFIG_MAX_EVENT_TITLE_LENGTH
#define DBO_CMDC_MAX_TITLE_LEN          (DBO_CONFIG_MAX_EVENT_TITLE_LENGTH + 1)
#else /* !DBO_CONFIG_MAX_EVENT_TITLE_LENGTH */
#define DBO_CMDC_MAX_TITLE_LEN          (35)
#endif /* DBO_CONFIG_MAX_EVENT_TITLE_LENGTH */

#define DBO_CMDC_BUFFER_LEN_256 256

#define DBO_CMDC_MAX_SYNOPSIS_LEN       (255)
#define DBO_CMDC_MAX_GENERIC_STRING_LEN (255)


/**
 * typedefs
 */
typedef struct _DBO_CMDC_PAGINATION_PARAMS_
{
    int32_t             skip_indx;
    uint32_t            direction;
    uint32_t            expected_result_indx;
    SYSTEMSTRING_Handle locator;
}DBO_CMDC_PAGINATION_PARAMS;


/**
 * extern functions
 */
extern SYSTEM_STATUS DBO_CMDC_SystemStringGetBytes(SYSTEMSTRING_Handle handle,
                                            UBYTE               *buffer,
                                            ULONG               buffer_len,
                                            ULONG               *actual_len
                                            );

extern SYSTEM_STATUS DBO_CMDC_SystemStringGetContentGenre(
                                    SYSTEMSTRING_Handle genre_str_hndl,
                                    UBYTE *main_genre,
                                    UBYTE *sub_genre
                                    );

extern SYSTEM_STATUS DBO_CMDC_SetFilterParameters(
                                        GLOBAL_SEARCH_FILTER        *filter,
                                        CMDC_API_Request_Handle     request_handle,
                                        DBO_CONTENT_TYPE            content_type,
                                        CMDC_API_Retrieval_Type_t   *retrieval_type,
                                        CMDC_API_PB_Direction_t     *direction
                                        );

extern SYSTEM_STATUS DBO_CMDC_AutoCompleteSetFilterParams(
                                           DBO_AUTOCOMPLETE_FILTER      *filter,
                                           CMDC_API_Request_Handle      request_handle,
                                           DBO_CONTENT_TYPE             content_type,
                                           CMDC_API_Retrieval_Type_t    *retrieval_type
                                           );

extern SYSTEM_STATUS DBO_CMDC_SetSortParameters(GSA_SORT_CRITERIA_LIST  *sort_criteria,
                                         CMDC_API_Request_Handle request_handle);

extern SYSTEM_STATUS GetContentBits(SYSTEMSTRING_Handle    string_handle,
                             UBYTE                  *content_info);

extern SYSTEM_STATUS DBO_CMDC_GetParentalRating(
                                        CMDC_API_Object_Handle  content_obj_hndl,
                                        uint32_t                *parental_rating
                                        );

void CreateContentIdentifier(CMDC_API_Object_Handle  content_obj_hndl,
                                ULONG                   content_type,
                                uint8_t                 *content_identifier
                               );

void GetNearestSkipIndexOverAll(uint32_t                    request_start_indx,
                                uint32_t                    request_end_indx,
                                uint32_t                    total_available_results,
                                bool                        carousel_mode,
                                DBO_CMDC_CACHE_BLOCK        *cache_block,
                                DBO_CMDC_PAGINATION_PARAMS  *pagination_params
                                );

SYSTEM_STATUS DBO_CMDC_PerformCmdcRequest(
                                    DBO_SEARCH_REQ_SESSION  *session_info,
                                    DBO_SEARCH_PLUGIN_INFO  *plugin_info,
                                    DBO_CMDC_SEARCH_INFO    *cmdc_search_info
                                    );

SYSTEM_STATUS DBO_CMDC_DestroyCmdcRequest(DBO_CMDC_SEARCH_INFO  *search_info);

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
extern SYSTEM_STATUS DBO_CMDC_SetSearchReqAlarm(
                                    USHORT                  timeout,
                                    DBO_SEARCH_PLUGIN_INFO  *plugin_info
                                   );

#endif  /* _DBO_CMDC_SEARCH_H_ */

