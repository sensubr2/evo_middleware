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
*  Project Name        : Data Provider Channels
*  Task/Module Name    : DP
*  File Name           : dpa_json_ref_channels_common.c
*  Author              :
*  Originated          :
*
*  Description         : This file provides the interfaces required by the
*                           clients to interact with the data provider
*
******************************************************************************/
#include <stdlib.h>
/* CMCF Includes */
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "systemlang.h"
#include "dbengine_api.h"
#include "systemutil_json.h"
#include "sqlite3.h"

/* VWSS includes */
#include "vwss_api.h"
#include "vwss_diag.h"
#include "vwss_common.h"

#include "type.h"
#include "apirtc.h"
#include "vws_json.h"

/* Inter module includes */
#include "dp_api.h"
#include "dp_common.h"
#include "dpa_json.h"
#include "dpa_json_db.h"
#include "dpa_json_ref_common.h"
#include "dpa_json_util.h"
#include "dpa_json_ref_channels.h"

/***************Static Macros*****************************************/

/***************Enumerations***************************************/


/***************Static Constants***************************************/

/***************Static Structures**************************************/


/***************Static Variables***************************************/


/***************Global Functions Definitions*****************************************/


/***************Static Functions Definitions*****************************************/

static SYSTEM_STATUS GetJsonErrorCodes(CHANNELS_JSON_ERROR_PARAMS *json_err_msg, SYSTEM_STATUS ret_status);

static SYSTEM_STATUS Format_Error_To_JSON(VWS_JSON_Context_t *json,
                                            const char *error_code,
                                            const char *error_msg);

/*****************************************************************************
 *  Function Name : DPA_JSON_REF_IsValidChannelRequest
 *****************************************************************************/
 /*!
 *  \brief Function for input validation
 *
 *  \param[IN] request_params: input params
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
BOOLEAN DPA_JSON_REF_IsValidChannelRequest(DPA_JSON_REQUEST_PARAMS *request_params)
{
    BOOLEAN is_valid = TRUE;
    /*Mandatory params validation, In DP we will support only GET http methods*/
    if( !(request_params) ||
        !(request_params->path) ||
        !(request_params->path_length > 0) ||
        (strcmp((char*)request_params->method, "GET")) ||
        !(request_params->response_callback) ||
        !(request_params->user_data))
    {
        is_valid = FALSE;
    }

    return is_valid;
}

 /*****************************************************************************
 *  Function Name : DPA_JSON_REF_Channels_TermJSONResponse
 *****************************************************************************/
 /*!
 *  \brief Termination JSON response and freeing if memory allocated
 *
 *  \param[IN] json_resp: context to terminate
 *
 *  \param[IN] sql_stmt: pointer to free memory allocated for sql query
 *
 *  \param[IN] sql_cond_query: pointer to free memory allocated for sql query for conditions
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_ChannelsTermJSONResponse(VWS_JSON_Context_t *json_resp, UBYTE *sql_cond_stmt, UBYTE *sql_stmt)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("DPA_JSON_REF_Channels_TermJSONResponse");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(SYSTEM_STATUS_IS_OK(status = DPA_JSON_Free(sql_cond_stmt)))
    {
        sql_cond_stmt = NULL;
    }

    if(SYSTEM_STATUS_IS_OK(status = DPA_JSON_Free(sql_stmt)))
    {
        sql_stmt = NULL;
    }

    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Term(json_resp)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_JSON_Context_Term Failed "));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : DPA_JSON_REF_UnescapeString
 *****************************************************************************/
 /*!
 *  \brief removing unescaped strings from url
 *
 *  \param[IN]url: string contains unescaped strings
 *
 *  \param[IN]length: length of url
 *
 *
 *  \return removed string
 *
 *****************************************************************************/
UBYTE* DPA_JSON_REF_UnescapeString(UBYTE *url, USHORT *length)
{
    USHORT src_idx = 0;
    USHORT dest_idx = 0;
    ULONG hex = 0;
    UBYTE in = 0;

    while (src_idx < *length)
    {
        in = (uint8_t)url[src_idx];

        /* this is for two hexadecimal digits following a '%' */
        if (('%' == in) &&
            ((src_idx+2) < *length) &&
                IS_HEX(url[src_idx+1]) && IS_HEX(url[src_idx+2]))
        {
            UBYTE hexstr[3];

            hexstr[0] = (uint8_t)url[src_idx+1];
            hexstr[1] = (uint8_t)url[src_idx+2];
            hexstr[2] = 0;

            hex = (uint32_t)strtol((char *)hexstr, NULL, 16);

            in = (uint8_t)hex; /* this long is never bigger than 255 anyway */
            src_idx += 2;
        }

        url[dest_idx++] = in;
        src_idx++;
    }
    *length = dest_idx;
    url[dest_idx] = 0; /* terminate it */

    return url;
}

/*****************************************************************************
 *  Function Name : DPA_JSON_REF_FreeAllocatedMemoryForParsing
 *****************************************************************************/
 /*!
 *  \brief free the memory allocated for parsing
 *
 *  \param[IN] chanenls_req_params
 *
 *  \param[IN]length: length of url
 *
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_FreeAllocatedMemoryForParsing(CHANNELS_REQUEST *channels_req_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("DPA_JSON_REF_FreeAllocatedMemoryForParsing");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!channels_req_params)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid param"));
        status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        if (channels_req_params->search_criteria.parameter_name)
        {
            DPA_JSON_Free(channels_req_params->search_criteria.parameter_name);
            channels_req_params->search_criteria.parameter_name = NULL;
        }

        if (channels_req_params->search_criteria.parameter_value)
        {
            DPA_JSON_Free(channels_req_params->search_criteria.parameter_value);
            channels_req_params->search_criteria.parameter_value = NULL;
        }

        if (channels_req_params->service_id_list)
        {
            DPA_JSON_Free(channels_req_params->service_id_list);
            channels_req_params->service_id_list = NULL;
        }

        if (channels_req_params->serv_ref_triplet)
        {
            DPA_JSON_Free(channels_req_params->serv_ref_triplet);
            channels_req_params->serv_ref_triplet = NULL;
        }

        if (channels_req_params->region)
        {
            DPA_JSON_Free(channels_req_params->region);
            channels_req_params->region = NULL;
        }
        DIAG_LOG_INFO(g_dp_diag_segment_id,("Freeing Allocated Memory --> DONE \n"));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}


/*****************************************************************************
 *  Function Name : DPA_JSON_REF_CHANNELS_ComposeJsonError
 *****************************************************************************/
 /*!
 *  \brief free the memory allocated for parsing
 *
 *  \param[IN] chanenls_req_params
 *
 *  \param[IN]length: length of url
 *
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/

SYSTEM_STATUS DPA_JSON_REF_CHANNELS_ComposeJsonError(VWS_JSON_Context_t *json_resp,
                                SYSTEM_STATUS channel_err_status, UBYTE *error_source)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    CHANNELS_JSON_ERROR_PARAMS json_error_msg = {0};

    DIAG_DECLARE_FUNCTION("DPA_JSON_REF_CHANNELS_ComposeJsonError");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if( !json_resp || !error_source )
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Invalied Params "));
    }
    else
    {
        strncpy((char*)json_error_msg.error_source,(char*)error_source,strlen((char*)error_source));
        json_error_msg.error_source[strlen((char*)error_source)] = '\0';

        if(!SYSTEM_STATUS_IS_OK(status = GetJsonErrorCodes(&json_error_msg, channel_err_status)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("GetJsonErrorCodes Failed "));
        }
        /* Clear exising json buffer */
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Clear_Buffer(json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_Clear_Buffer Failed "));
        }
        /* Start the JSON response object*/
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_StartObject Failed "));
        }
        /* Add the "services" object */
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, "services")))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_AddItem Failed "));
        }
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_StartObject Failed "));
        }
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_EndObject Failed "));
        }
        /* Add the header */
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Common_Header_To_JSON(json_resp, 0)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Format_Common_Header_To_JSON Failed "));
        }
        /* Add the error message */
        else if(!SYSTEM_STATUS_IS_OK(status = Format_Error_To_JSON(json_resp,
                                                (char*)json_error_msg.error_code,
                                                (char*)json_error_msg.error_desc)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Format_CHANNELS_Error_To_JSON Failed "));
        }
        /* End the JSON response object*/
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_EndObject Failed "));
        }

        if(SYSTEM_STATUS_IS_OK(status))
        {
            VWS_JSON_Set_Http_Status( json_resp, json_error_msg.http_code);

            if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Flush_Buffer(json_resp,TRUE)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_Flush_Buffer Failed "));
            }
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}


static SYSTEM_STATUS GetJsonErrorCodes(CHANNELS_JSON_ERROR_PARAMS *json_err_msg, SYSTEM_STATUS ret_status)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    UBYTE offset = 0;

    DIAG_DECLARE_FUNCTION("GetJsonErrorCodes");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);


    if(json_err_msg->error_source && json_err_msg->error_code && json_err_msg->error_desc)
    {
        offset += sprintf((char*)(json_err_msg->error_desc)+offset," [ ");

        /* EDataUnavailable :  data unavailable */
        if(ret_status == DP_API_STATUS_NO_DATA)
        {
            json_err_msg->http_code = HTTP_CODE_DATA_UNAVAILABLE;
            strncpy((char*)json_err_msg->error_code,
                JSON_ERROR_CODE_DATA_UNAVAILABLE,
                strlen(JSON_ERROR_CODE_DATA_UNAVAILABLE));
            json_err_msg->error_code[strlen(JSON_ERROR_CODE_DATA_UNAVAILABLE)] = '\0';

            offset += sprintf((char*)(json_err_msg->error_desc)+offset,
                " \"%s\", \" \'%s\' %s\" ",
                    JSON_ERROR_DESC_CODE_E1000, json_err_msg->error_source, JSON_ERROR_DESC_DATA_UNAVAILABLE);
        }
        /* EBadRequest : invalid parameter : "param_name" */
        else if(ret_status == DP_API_STATUS_INVALID_PARAMETER)
        {
            json_err_msg->http_code = HTTP_CODE_BAD_REQUEST;
            strncpy((char*)json_err_msg->error_code,
                JSON_ERROR_CODE_BAD_REQUEST,
                strlen(JSON_ERROR_CODE_BAD_REQUEST));
            json_err_msg->error_code[strlen(JSON_ERROR_CODE_BAD_REQUEST)] = '\0';

            offset += sprintf((char*)(json_err_msg->error_desc)+offset,
                " \"%s\", \"%s \'%s\' \" ",
                JSON_ERROR_DESC_CODE_E1001, JSON_ERROR_DESC_BAD_REQUEST, json_err_msg->error_source);
        }
        /* EGeneralError : "" internal error */
        else if(ret_status == DP_API_STATUS_INTERNAL_SERVER_ERROR)
        {
            json_err_msg->http_code = HTTP_CODE_INTERNAL_ERROR;
            strncpy((char*)json_err_msg->error_code,
                JSON_ERROR_CODE_GENERAL_ERROR,
                strlen(JSON_ERROR_CODE_GENERAL_ERROR));
            json_err_msg->error_code[strlen(JSON_ERROR_CODE_GENERAL_ERROR)] = '\0';

            offset += sprintf((char*)(json_err_msg->error_desc)+offset,
                " \"%s\", \" \'%s\' %s\" ",
                JSON_ERROR_DESC_CODE_E1005, json_err_msg->error_source, JSON_ERROR_DESC_GENERAL_ERROR);
        }
        /* EMissingParameter : mandatory parameter missing "param_name" */
        else if(ret_status == DP_API_STATUS_INVALID_MANDATORY_PARAMETER)
        {
            json_err_msg->http_code = HTTP_CODE_MANDATORY_PARAM_MISSING;
            strncpy((char*)json_err_msg->error_code, JSON_ERROR_CODE_MANDATORY_FIELD_MISSING,
                strlen(JSON_ERROR_CODE_MANDATORY_FIELD_MISSING));
            json_err_msg->error_code[strlen(JSON_ERROR_CODE_MANDATORY_FIELD_MISSING)] = '\0';

            offset += sprintf((char*)(json_err_msg->error_desc)+offset,
                " \"%s\", \"%s \'%s\' \" ",
                JSON_ERROR_DESC_CODE_E1010, JSON_ERROR_DESC_MANDATORY_FIELD_MISSING, json_err_msg->error_source);
        }

        offset += sprintf((char*)(json_err_msg->error_desc)+offset," ] ");
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id,("GetJsonErrorCodes Error Desc - %s \n",json_err_msg->error_desc));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id,status);
    return status;
}



static SYSTEM_STATUS Format_Error_To_JSON(VWS_JSON_Context_t *json,
                                            const char *error_code,
                                            const char *error_msg)
{
    VWS_JSON_AddItem(json, "error");
    VWS_JSON_StartObject(json);

    if(error_code && error_msg)
    {
        VWS_Format_String_Property_To_JSON(json,JSON_ERROR_FIELD_CODE, error_code);
        VWS_Format_String_Property_To_JSON(json, JSON_ERROR_FIELD_SOURCE, "CHANNELS" );
        VWS_Format_JSON_Property_To_JSON(json, JSON_ERROR_FIELD_DESCRIPTION, error_msg);
    }

    VWS_JSON_EndObject(json);

    return VWS_STATUS_OK;
}
