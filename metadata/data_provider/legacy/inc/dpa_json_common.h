/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Data Provider
*  Task/Module Name    : DP Common Header
*  File Name           : dpa_json_common.h
*  Author              : Lokesh B
*  Originated          : 05-May-2015
*
*  Description         : This file provides the common data structures and
*                        interfaces required to the internal module
*
******************************************************************************/

#ifndef _DPA_JSON_COMMON_H_
#define _DPA_JSON_COMMON_H_

#ifdef __cplusplus
extern  "C"
{
#endif

/******************************************************************************
###############################################################################
#                             Defines                                         #
###############################################################################
******************************************************************************/

#define CONFIG_FILE                         "vwss.cfg"

#define TILD                                " ~ "
#define COLON                               ":"
#define DVB_SERVICE                         "dvb://"


#define MAX_QUERY_SIZE                      7000

#define COMMA_DELIMITER                     ','
#define DOT_DELIMITER                       '.'
#define BACKSLASH_DELIMETER                 '/'
#define TILT_DELIMITER                      '~'
#define INVALID_ID                          (-1)
#define MAX_UTF8_STR_LENGTH                 (1024)

#define IS_PARAM_PRESENT(src_param, in_param, src_param_len) \
    (src_param_len == strlen(in_param) && !strncmp((char *)src_param, (char *)in_param, src_param_len))

#define SET_ERROR_MESSAGE(status, status_msg, error, error_msg)    \
    status = status_msg; strcpy((char *)error, (const char*)error_msg);

#define HEAD_COUNT_ZERO_FOR_ERROR       (0)

#define VWS_JSON_PRINT(json, ...) json->offset += snprintf(json->buffer + json->offset, json->bufSize - json->offset, __VA_ARGS__)

#define CMDC_SRV_CheckJSONError(status) (((status) != (VWS_STATUS_OK))?(DP_API_STATUS_NOT_OK):(DP_API_STATUS_OK))

typedef struct _CMDC_JSON_RESPONSE_
{
    SHORT skip_index;
    SHORT count;
} CMDC_JSON_RESPONSE;

typedef struct _DPA_SERVICE_CONTEXT_T_
{
    UBYTE                   error_param[MAX_ERROR_LENGTH];
    SYSTEM_STATUS           status;
    CMDC_JSON_RESPONSE      cmdc_json_resp;
    DPA_JSON_REQUEST_PARAMS *request_params;
    VWS_JSON_Context_t      json_resp;
    CMDC_REQUEST            cmdc_req;
} DPA_SERVICE_CONTEXT;

typedef struct _CMDC_EVENT_TIME_PERIOD_
{
    uint32_t window_start_time;   /**< Earliest time in the period, sec since EPOCH. */
    uint32_t window_end_time;     /**< Latest time in the period, sec since EPOCH. */
}CMDC_EVENT_TIME_PERIOD;


/******************************************************************************
###############################################################################
#                               Function prototypes.                          #
###############################################################################
******************************************************************************/
BOOLEAN IsValidRequest(DPA_JSON_REQUEST_PARAMS *request_params);

UBYTE *UnescapeString(UBYTE *url, USHORT *length);

SYSTEM_STATUS ParseServiceListToQuery(const UBYTE* param_value,
                                            USHORT param_value_len,
                                            UBYTE **service_list);

SYSTEM_STATUS ParseSortType( const UBYTE* param_value,
                                            USHORT param_value_len,
                                            CMDC_SORT_ORDER *sort_order);

SYSTEM_STATUS ParseDirectionParam(const UBYTE* param_value, USHORT param_value_len,
                                            CMDC_SORT_DIRECTION *direction);

SYSTEM_STATUS ParseSearchCriteriaParameter(const UBYTE *path,
                                     const UBYTE *param_value,
                                            USHORT param_value_len,
                                            CMDC_SEARCH_CRITERIA *search_criteria);

SYSTEM_STATUS ParseRequestFilterParameters(const UBYTE *param_value,
                                            USHORT param_value_len,
                                            CMDC_REQUEST *cmdc_req);

SYSTEM_STATUS ParseRegionParam(const UBYTE *param_value,
                                            USHORT param_value_len,
                                            UBYTE **region);

SYSTEM_STATUS InitJSONResponse(VWS_JSON_Context_t *json_resp,
                                            DPA_JSON_REQUEST_PARAMS *request_params);

SYSTEM_STATUS TermJSONResponse(VWS_JSON_Context_t *json_resp);

SYSTEM_STATUS DPA_JSON_CMDC_ComposeJsonError(VWS_JSON_Context_t *json_resp,
                                SYSTEM_STATUS cmdc_err_status, UBYTE *error_source);

SYSTEM_STATUS FreeAllocatedMemoryForParsing(CMDC_REQUEST *cmdc_req_params);

extern USHORT DBM_GetBouquetId();

/*!***************************************************************************
 *  @brief          This function will register itself as a client to SDBM.
 *
 *  @return         SYSTEM_STATUS
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_SDB_Init(void);

/*!***************************************************************************
 *  @brief          This function will deregister the client.
 *
 *  @return         SYSTEM_STATUS
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_SDB_Term(void);

/*!***************************************************************************
 *  @brief          This function will return the SDBM client handle.
 *
 *  @return         SYSTEM_STATUS
 *
 *****************************************************************************/
SDBM_CLIENT_HANDLE DPA_JSON_SDB_GetHandle(void);

/**************************************************************************************
 *  @brief               This function will generate the content for Grid service
 *
 *  @param[IN]      DPA_SERVICE_CONTEXT *ctx, SERVICE_REF srv_ref
 *
 *  @return            SYSTEM_STATUS,  DPA_STATUS_OK - Upon success, DPA_STATUS_NOT_OK - Otherwise.
 *
 ****************************************************************************************/

SYSTEM_STATUS CMDC_SCH_GetContent(DPA_SERVICE_CONTEXT *ctx, SERVICE_REF srv_ref);

/**************************************************************************************
 *  @brief              This function will provide Grid window
 *
 *  @param[IN]      UBYTE *path,CMDC_EVENT_TIME_PERIOD *window_time
 *
 *  @return            SYSTEM_STATUS,  DPA_STATUS_OK - Upon success, DPA_STATUS_NOT_OK - Otherwise.
 *
 ****************************************************************************************/

SYSTEM_STATUS CMDC_SCH_GetWindow(UBYTE *path,CMDC_EVENT_TIME_PERIOD *window_time);

/***************************************************************************************************************************
 *  @brief          This function will provide content for Grid window
 *
 *  @param[IN]      *json_resp, *serv_ref, utc_start_time, utc_end_time, *result_count
 *
 *  @return         SYSTEM_STATUS,  DPA_STATUS_OK - Upon success, DPA_STATUS_NOT_OK - Otherwise.
 *
 ****************************************************************************************************************************/
SYSTEM_STATUS CMDC_CNT_GetContentListForGridWindow(
                            VWS_JSON_Context_t      *json_resp,
                            SERVICE_REF             *serv_ref,
                            uint32_t                utc_start_time,
                            uint32_t                utc_end_time,
                            uint32_t                *result_count,
                            uint32_t                *skip_index);



#ifdef __cplusplus
}
#endif

#endif /* _DPA_JSON_COMMON_H_ */

