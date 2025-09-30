/*****************************************************************************
*  Copyright(c) 2016  : Cisco Video Technologies India Pvt Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : DataProvider
*  Task/Module Name    :
*  File Name           : dpa_json_ref_content.h
*  Author              : IB-REFugees
*
*  Description         :
*
******************************************************************************/
#ifndef _DPA_JSON_REF_CONTENT_H_
#define _DPA_JSON_REF_CONTENT_H_

#ifdef ENABLE_IBSI_SUPPORT
#include "dpa_json_ref_ibsi_qc.h"

#define DPA_CONTENT_SOURCE_STRING_LENGTH   (4)

/******************************************************************************
###############################################################################
#                               Structure Section.                            #
###############################################################################
******************************************************************************/

/*REF Content Request structure which hold info of query, path params and content
    instance request info */
typedef struct _REF_CONTENT_REQUEST_PARAMS_
{
    UBYTE qsearch_str[DPA_TEMP_STRING_LENGTH_256B];
    REF_QUERY_LOCATOR_INFO query_locator_info;
    UBYTE source[DPA_CONTENT_SOURCE_STRING_LENGTH];
    USHORT no_of_items_in_result;
    USHORT total_no_of_items;
    DPA_JSON_REQUEST_PARAMS* url_query_params;                        /* This is added for passing path & query params */
    REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info;   /* To fill content info and  form json output */
    REF_IBSI_PREP_STMTS_HANDLE *string_stmt_handles;                   /*Statement Handles for string dbs*/
    REF_IBSI_PREP_STMTS_HANDLE *stmt_handles;                             /*Statement Handles for non string dbs*/
}REF_CONTENT_REQUEST_PARAMS;

/******************************************************************************
###############################################################################
#                               Function prototypes.                          #
###############################################################################
******************************************************************************/

/******************************************************************************
 *  Function Name : DPA_JSON_REF_GetContent
 *****************************************************************************/
 /*!
 *  \brief            Gets content info from all event DBs for the given
 *                    qsearch string
 *
 *  \param[in]        request_params - url path & query params for content
 *                    search
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_XXX - For respective error / warning.
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_GetContent(DPA_JSON_REQUEST_PARAMS *request_params);

/******************************************************************************
 *  Function Name : DPA_JSON_REF_ExecContentReqQuery
 *****************************************************************************/
 /*!
 *  \brief            Executes content title search query and fills
 *                    JSON Data
 *
 *  \param[in]        content_req_params - url path & query params
 *  \param[in]        search_string - string to be searched for
 *  \param[out]       json_resp - url path & query params
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_XXX - For respective error / warning.
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_ExecContentReqQuery(
            REF_CONTENT_REQUEST_PARAMS *content_req_params,
            const char *search_string,
            VWS_JSON_Context_t *json_resp);

#endif /*ENABLE_IBSI_SUPPORT*/
#endif /*_DPA_JSON_REF_CONTENT_H_*/

