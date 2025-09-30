
/*****************************************************************************
*  Copyright (c) 2013       : NDS/CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS/CISCO Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             : Data Provider PPS Query for planner
*  Task/Module Name     : DP PPS query
*  File Name                  : dpa_json_planner.c
*  Author                      : Sourav Dutta
*  Originated                 : 07-MAR-2016
*
*  Description               : This file provides the interfaces required by the
*                                    clients to interact with the data provider for planner
*
******************************************************************************/

/* CMCF Includes */
#include "system_common.h"

/* Threadpool Includes */
#include "threadpool_api.h"

/* PCDB Includes*/
#include "pcdbif.h"
#include "pcdbif_ext.h"

/*engine and lps includes*/
#include "xtvtypes.h"
#include "type.h"
#include "apitype.h"
#include "apisienq.h"
#include "locator.h"
#include "apiinit.h"
#include "apigui.h"
#include "apiprov.h"
#include "device.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "service_common.h"
#include "api_ffs.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "apiofs.h"
#include "client_cfg.h"
#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "purchase.h"
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "xtveim.h"
#include "lpsapi_manrec.h"

/*VWS include*/
#include "vws_json.h"
#include "vws_mem.h"

/* Inter module includes */
#include "dp_log.h"
#include "dp_api.h"
#include "dp_cfg.h"
#include "dpa_json.h"
#include "dpa_json_util.h"
#include "dpa_json_planner.h"
#include "dpa_json_pps.h"
#include "dpa_json_pps_internal.h"

/* MSP Headers */
/* This is defined to remove redefinition error */
#ifndef BASICTYPES_H
#define BASICTYPES_H
#endif
#include "msptypes.h"

#define IS_PARAM_PRESENT(src_param, in_param, src_param_len) \
    (src_param_len == strlen(in_param) && !strncmp((char *)src_param, (char *)in_param, src_param_len))


static SYSTEM_STATUS ParsePPSGetReq(
                                        DPA_JSON_REQUEST_PARAMS *request_params,
                                        DP_PPS_PLANNER_GET_REQ_PARAM *req_param_val
                                        );
static SYSTEM_STATUS ParsePPSGetReqPath(
                                        DPA_JSON_REQUEST_PARAMS *request_params,
                                        DP_PPS_PLANNER_GET_REQ_PARAM *req_param_val
                                        );
static SYSTEM_STATUS ParsePPSGetReqQuery(
                                        DPA_JSON_REQUEST_PARAMS *request_params,
                                        DP_PPS_PLANNER_GET_REQ_PARAM *req_param_val
                                        );
static SYSTEM_STATUS ValidatePPSGetReqParams(
                                        DP_PPS_PLANNER_GET_REQ_PARAM req_param_val
                                        );
static SYSTEM_STATUS PPSStartSearch(
                                        DPA_JSON_REQUEST_PARAMS *request_params,
                                        DP_PPS_PLANNER_GET_REQ_PARAM *req_param_val,
                                        PCDB_SESSION_HANDLE session_handle
                                        );
static SYSTEM_STATUS PPSCreateStatusBasedParamBags(
                                        DP_PPS_PLANNER_GET_REQ_PARAM *req_param_val,
                                        PCDB_PARAMETER_BAG_PARAMETER *param_bag,
                                        UBYTE *param_bag_count);
static SYSTEM_STATUS PPSCreateTypeBasedParamBags(
                                        DP_PPS_PLANNER_GET_REQ_PARAM *req_param_val,
                                        PCDB_PARAMETER_BAG_PARAMETER *param_bag,
                                        UBYTE *param_bag_count);
static SYSTEM_STATUS PPSValidateAndGetLongParam(
                                        const UBYTE *param_value,
                                        USHORT param_value_length,
                                        ULONG *return_param);


SYSTEM_STATUS ParseAndExecutePPSGetReq(DPA_JSON_REQUEST_PARAMS *request_params, PCDB_SESSION_HANDLE session_handle)
{
    SYSTEM_STATUS                   status = DP_API_STATUS_OK;
    DP_PPS_PLANNER_GET_REQ_PARAM    req_param_val = {0};

    DP_DECLARE_FUNCTION("ParseAndExecutePPSGetReq");
    DP_LOG_FN_ENTRY();

    DP_LOG_INFO1(("%s | %d | %s | %d", request_params->path, request_params->path_length,
                                       request_params->query, request_params->query_length));

    req_param_val.sort_order = DP_PPS_PLANNER_SORT_ORDER_START_TIME_DESCENDING;
    req_param_val.metadata = FALSE;

    do
    {
        if (!SYSTEM_STATUS_IS_OK(status = ParsePPSGetReq(request_params,&req_param_val)))
        {
            DP_LOG_ERROR(("ParsePPSGetReq failed status [0x%x]", status));
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = ValidatePPSGetReqParams(req_param_val)))
        {
            DP_LOG_ERROR(("invalid request params"));
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = PPSStartSearch(request_params,&req_param_val,session_handle)))
        {
            DP_LOG_ERROR(("PPSStartSearch failed status [0x%x]", status));
            break;
        }
    }while(0);

    DP_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS ParsePPSGetReq(DPA_JSON_REQUEST_PARAMS *request_params, DP_PPS_PLANNER_GET_REQ_PARAM *req_param_val)
{
    SYSTEM_STATUS       status = DP_API_STATUS_OK;

    DP_DECLARE_FUNCTION("ParsePPSGetReq");
    DP_LOG_FN_ENTRY();

    do
    {
        /*parse path params*/
        if (!SYSTEM_STATUS_IS_OK(status = ParsePPSGetReqPath(request_params,req_param_val)))
        {
            DP_LOG_ERROR(("ParsePPSGetReqPath failed"));
            break;
        }
        /*parse query params*/
        if(request_params->query_length)
        {
            if (!SYSTEM_STATUS_IS_OK(status = ParsePPSGetReqQuery(request_params,req_param_val)))
            {
                DP_LOG_ERROR(("ParsePPSGetReqQuery failed"));
                break;
            }
        }
    }while(0);

    DP_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParsePPSGetReqPath(DPA_JSON_REQUEST_PARAMS *request_params, DP_PPS_PLANNER_GET_REQ_PARAM *req_param_val)
{
    SYSTEM_STATUS   status = DP_API_STATUS_OK;
    uint16_t        word_len = 0U;
    uint32_t        buf_index = 0U;
    char            *word_buf = NULL;
    char            *page_info = NULL;
    UBYTE           loop_count = 0;

    DP_DECLARE_FUNCTION("ParsePPSGetReqPath");
    DP_LOG_FN_ENTRY();

    do
    {
        if (NULL == (word_buf = (char*)DPA_Malloc(request_params->path_length + 1)))
        {
            DP_LOG_ERROR(("No memory to parse path"));
            status = DP_API_STATUS_NO_MEMORY;
            break;
        }

        if (NULL == (page_info = (char*)DPA_Malloc(request_params->path_length)))
        {
            DP_LOG_ERROR(("No memory to page info"));
            status = DP_API_STATUS_NO_MEMORY;
            break;
        }

        memset(word_buf, 0, request_params->path_length + 1);
        memset(page_info, 0, request_params->path_length);
        buf_index = (uint32_t) strlen(DPA_JSON_REQUEST_PATH_PPS) + 1U;

        while ((word_len = DPA_JSON_UTIL_GetWordFromPath(request_params->path + buf_index, (UBYTE *)word_buf, (UBYTE)DP_PPS_BACKSLASH_DELIMETER)))
        {
            loop_count++;

            /*1st token - household id will be skipped, 2nd token - reminders,bookings,recordings,pdl,catalog validation*/
            /*GET {root}/catalog, GET {root}/bookings, GET {root}/pdl, GET {root}/recordings, GET {root}/reminders,  GET {root}/pageparams*/
            if(loop_count == 2)
            {
                if(strncmp(word_buf,DP_PPS_PLANNER_BOOKING_TYPE_STR_REMINDER,sizeof(DP_PPS_PLANNER_BOOKING_TYPE_STR_REMINDER)) == 0)
                {
                    req_param_val->reminder_status = DP_PPS_PLANNER_REMINDER_STATUS_ACTIVE;

                    req_param_val->booking_type = DP_PPS_PLANNER_BOOKING_TYPE_REMIND;
                }
                else if(strncmp(word_buf,DP_PPS_PLANNER_BOOKING_TYPE_STR_BOOKING,sizeof(DP_PPS_PLANNER_BOOKING_TYPE_STR_BOOKING)) == 0)
                {
                    req_param_val->recording_status = DP_PPS_PLANNER_RECORDING_STATUS_BOOKED;
                    req_param_val->recording_status |= DP_PPS_PLANNER_RECORDING_STATUS_RECORDING;

                    req_param_val->booking_type = DP_PPS_PLANNER_BOOKING_TYPE_RECORDING;
                }
                else if(strncmp(word_buf,DP_PPS_PLANNER_BOOKING_TYPE_STR_RECORDING,sizeof(DP_PPS_PLANNER_BOOKING_TYPE_STR_RECORDING)) == 0)
                {
                    req_param_val->recording_status = DP_PPS_PLANNER_RECORDING_STATUS_RECORDING;
                    req_param_val->recording_status |= DP_PPS_PLANNER_RECORDING_STATUS_RECORDED;

                    req_param_val->booking_type = DP_PPS_PLANNER_BOOKING_TYPE_RECORDING | DP_PPS_PLANNER_BOOKING_TYPE_PUSH;
                }
                else if(strncmp(word_buf,DP_PPS_PLANNER_BOOKING_TYPE_STR_PDL,sizeof(DP_PPS_PLANNER_BOOKING_TYPE_STR_PDL)) == 0)
                {
                    req_param_val->download_status = DP_PPS_PLANNER_DOWNLOAD_STATUS_BOOKED;
                    req_param_val->download_status |= DP_PPS_PLANNER_DOWNLOAD_STATUS_DOWNLOADING;
                    req_param_val->download_status |= DP_PPS_PLANNER_DOWNLOAD_STATUS_DOWNLOADED;
                    req_param_val->download_status |= DP_PPS_PLANNER_DOWNLOAD_STATUS_SUSPENDED;

                    req_param_val->booking_type = DP_PPS_PLANNER_BOOKING_TYPE_DOWNLOAD;
                }
                else if(strncmp(word_buf,DP_PPS_PLANNER_BOOKING_TYPE_STR_ALL,sizeof(DP_PPS_PLANNER_BOOKING_TYPE_STR_ALL)) == 0)
                {
                    req_param_val->reminder_status = DP_PPS_PLANNER_REMINDER_STATUS_ACTIVE;

                    req_param_val->recording_status = DP_PPS_PLANNER_RECORDING_STATUS_BOOKED;
                    req_param_val->recording_status |= DP_PPS_PLANNER_RECORDING_STATUS_RECORDING;
                    req_param_val->recording_status |= DP_PPS_PLANNER_RECORDING_STATUS_RECORDED;

                    req_param_val->download_status = DP_PPS_PLANNER_DOWNLOAD_STATUS_BOOKED;
                    req_param_val->download_status |= DP_PPS_PLANNER_DOWNLOAD_STATUS_DOWNLOADING;
                    req_param_val->download_status |= DP_PPS_PLANNER_DOWNLOAD_STATUS_DOWNLOADED;
                    req_param_val->download_status |= DP_PPS_PLANNER_DOWNLOAD_STATUS_SUSPENDED;

                    req_param_val->booking_type = DP_PPS_PLANNER_BOOKING_TYPE_ALL;
                }
                else if(strncmp(word_buf,DP_PPS_CONTENT_RESULT_FIELD_PAGE_URI_START,strlen(DP_PPS_CONTENT_RESULT_FIELD_PAGE_URI_START)) == 0)
                {
                    strncpy(page_info,word_buf,(word_len + 1));             /*+1 for null character*/
                    break;      /*should be the last element in req path*/
                }
                else
                {
                    DP_LOG_ERROR(("invalid param in path request"));
                    status = DP_API_STATUS_INVALID_PARAMETER;
                    break;
                }

            }
            /*GET {root}/catalog or bookings or pdl or recordings or reminders/pageparams, GET /{root}/catalog/{id}*/
            if(loop_count == 3)
            {
                if(strncmp(word_buf,DP_PPS_CONTENT_RESULT_FIELD_PAGE_URI_START,strlen(DP_PPS_CONTENT_RESULT_FIELD_PAGE_URI_START)) == 0)
                {
                    strncpy(page_info,word_buf,(word_len + 1));             /*+1 for null character*/
                    break;      /*should be the last element in req path*/
                }
                else if(PPSValidateAndGetLongParam((const UBYTE*)word_buf,strlen(word_buf),&req_param_val->id) == DP_API_STATUS_OK)
                {
                    /*id should not be 0 and should be associated with catalog*/
                    if( (req_param_val->id == 0) ||
                        (req_param_val->booking_type != DP_PPS_PLANNER_BOOKING_TYPE_ALL)
                       )
                    {
                        DP_LOG_ERROR(("invalid id param in path request"));
                        status = DP_API_STATUS_INVALID_PARAMETER;
                        break;
                    }
                }
                else
                {
                    DP_LOG_ERROR(("invalid param in path request"));
                    status = DP_API_STATUS_INVALID_PARAMETER;
                    break;
                }
            }
            if(loop_count == 4)
            {
                if(strncmp(word_buf,DP_PPS_PLANNER_STR_RECURRENCE,sizeof(DP_PPS_PLANNER_STR_RECURRENCE)) == 0)
                {
                    /*recurrence should be associated with catalog and valid id*/
                    if((req_param_val->id != 0) || (req_param_val->booking_type == DP_PPS_PLANNER_BOOKING_TYPE_ALL))
                    {
                        req_param_val->recurrence_res = TRUE;
                    }
                }
                else
                {
                    DP_LOG_ERROR(("invalid param in path request"));
                    status = DP_API_STATUS_INVALID_PARAMETER;
                    break;
                }
            }
            buf_index += word_len;
        }

        /*if nothing set in path param e.g.  GET {root}?filter:type=PDL&filter:state=DOWNLOADED -> is not valid*/
        if(req_param_val->booking_type == DP_PPS_PLANNER_BOOKING_TYPE_UNDEF)
        {
            DP_LOG_ERROR(("no param in path request"));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }
        /*parse page info*/
        if(page_info[0])
        {
            memset(word_buf, 0, request_params->path_length + 1);
            buf_index = 0;
            word_len = 0;
            while ((word_len = DPA_JSON_UTIL_GetWordFromPath((UBYTE*)page_info + buf_index, (UBYTE *)word_buf, (UBYTE)DP_PPS_TILDE_DELIMITER)))
            {
                if(strncmp(word_buf,DP_PPS_CONTENT_RESULT_FIELD_START,strlen(DP_PPS_CONTENT_RESULT_FIELD_START)) == 0)
                {
                    sscanf(word_buf, DP_PPS_CONTENT_RESULT_GET_START_VALUE,&req_param_val->start_index);
                }
                else if(strncmp(word_buf,DP_PPS_CONTENT_RESULT_FIELD_TOTAL,strlen(DP_PPS_CONTENT_RESULT_FIELD_TOTAL)) == 0)
                {
                    sscanf(word_buf, DP_PPS_CONTENT_RESULT_GET_TOTAL_VALUE,&req_param_val->total);
                }
                else if(strncmp(word_buf,DP_PPS_CONTENT_RESULT_FIELD_LOCATOR,strlen(DP_PPS_CONTENT_RESULT_FIELD_LOCATOR)) == 0)
                {
                    sscanf(word_buf, DP_PPS_CONTENT_RESULT_GET_LOCATOR_VALUE,&req_param_val->prog_id);
                }
                else
                {
                    DP_LOG_ERROR(("invalid param in page info"));
                    status = DP_API_STATUS_INVALID_PARAMETER;
                    break;
                }
                buf_index += word_len;
            }
            if((req_param_val->prog_id == 0) || (req_param_val->total == 0))    /*page param validation, apart from start index no one can be 0*/
            {
                DP_LOG_ERROR(("invalid param in page info"));
                status = DP_API_STATUS_INVALID_PARAMETER;
                break;
            }
        }

    }while(0);

    if(word_buf)
    {
        DPA_Free(word_buf);
        word_buf = NULL;
    }
    if(page_info)
    {
        DPA_Free(page_info);
        page_info = NULL;
    }

    DP_LOG_INFO1(("booking type 0x%x | reminder status 0x%x | record status 0x%x | download status 0x%x | sort order 0x%x | metadata 0x%x | recurrence 0x%x",
                                       req_param_val->booking_type, req_param_val->reminder_status,
                                       req_param_val->recording_status, req_param_val->download_status,
                                       req_param_val->sort_order, req_param_val->metadata, req_param_val->recurrence));
    DP_LOG_INFO1(("page info [prog id 0x%x | start index 0x%x | total 0x%x] | id 0x%x | series id 0x%x | genre 0x%x | sub genre 0x%x | recurrence res 0x%x",
                                       req_param_val->prog_id, req_param_val->start_index, req_param_val->total,
                                       req_param_val->id, req_param_val->series_id, req_param_val->genre,req_param_val->sub_genre, req_param_val->recurrence_res));

    DP_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParsePPSGetReqQuery(DPA_JSON_REQUEST_PARAMS *request_params, DP_PPS_PLANNER_GET_REQ_PARAM *req_param_val)
{
    SYSTEM_STATUS       status = DP_API_STATUS_OK;
    USHORT              query_offset = 0;
    const UBYTE         *param_name = NULL;
    USHORT              param_name_len = 0;
    const UBYTE         *param_value = NULL;
    USHORT              param_value_len = 0;
    BOOLEAN             metadata_flag = FALSE;                                              /*To validate multiple metadata param in query*/
    BOOLEAN             sort_flag = FALSE;                                                  /*To validate multiple sort param in query*/
    BOOLEAN             series_flag = FALSE;                                                /*To validate multiple series param in query*/
    BOOLEAN             genre_flag = FALSE;                                                 /*To validate multiple genre param in query*/
    UBYTE               filter_type = DP_PPS_PLANNER_BOOKING_TYPE_UNDEF;                    /*local copy for booking_type*/
    UBYTE               filter_reminder_status = DP_PPS_PLANNER_REMINDER_STATUS_UNDEF;      /*local copy for reminder status*/
    UBYTE               filter_recording_status = DP_PPS_PLANNER_RECORDING_STATUS_UNDEF;    /*local copy for recording status*/
    UBYTE               filter_download_status = DP_PPS_PLANNER_DOWNLOAD_STATUS_UNDEF;      /*local copy for download status*/

    DP_DECLARE_FUNCTION("ParsePPSGetReqQuery");
    DP_LOG_FN_ENTRY();

    /* Parse each parameter & it's value */
    do
    {
        DPA_JSON_UTIL_ParseRestfulQueryString(request_params->query,
                                              request_params->query_length,
                                              &query_offset,
                                              &param_name,
                                              &param_name_len,
                                              &param_value,
                                              &param_value_len);

        DP_LOG_INFO1(("query parameter : \n len=%u name= %s\n value_len=%u value=%s",
                        param_name_len, param_name, param_value_len, param_value));

        /*validate param name and param value*/
        if ((!param_name) || (!param_name_len) || (!param_value) || (!param_value_len))
        {
            status = DP_API_STATUS_INVALID_PARAMETER;
            DP_LOG_ERROR(("Invalid query parameter"));
            break;
        }

        /*metadata parsing*/
        if(IS_PARAM_PRESENT((char *)param_name,DP_PPS_PLANNER_FILTER_TYPE_STR_METADATA,(size_t)param_name_len))
        {
            if(metadata_flag)
            {
                status = DP_API_STATUS_INVALID_PARAMETER;
                DP_LOG_ERROR(("metadata query param repeated"));
                break;
            }
            else
            {
                metadata_flag = TRUE;
                if(IS_PARAM_PRESENT((char *)param_value,DP_PPS_PLANNER_FILTER_BOOLEAN_TRUE,(size_t)param_value_len))
                {
                    req_param_val->metadata = TRUE;
                }
                else if(IS_PARAM_PRESENT((char *)param_value,DP_PPS_PLANNER_FILTER_BOOLEAN_FALSE,(size_t)param_value_len))
                {
                    req_param_val->metadata = FALSE;
                }
                else
                {
                    status = DP_API_STATUS_INVALID_PARAMETER;
                    DP_LOG_ERROR(("wrong metadata param value"));
                    break;
                }
            }
        }
        /*sort parsing*/
        else if(IS_PARAM_PRESENT((char *)param_name,DP_PPS_PLANNER_STR_SORT,(size_t)param_name_len))
        {
            if(sort_flag)
            {
                status = DP_API_STATUS_INVALID_PARAMETER;
                DP_LOG_ERROR(("sort query param repeated"));
                break;
            }
            else
            {
                sort_flag = TRUE;
                if(IS_PARAM_PRESENT((char *)param_value,DP_PPS_PLANNER_SORT_BY_TITLE,(size_t)param_value_len))
                {
                    req_param_val->sort_order = DP_PPS_PLANNER_SORT_ORDER_TITLE_ASCENDING;
                }
                else if(IS_PARAM_PRESENT((char *)param_value,DP_PPS_PLANNER_SORT_BY_TITLE_REVERSE,(size_t)param_value_len))
                {
                    req_param_val->sort_order = DP_PPS_PLANNER_SORT_ORDER_TITLE_DESCENDING;
                }
                else if(IS_PARAM_PRESENT((char *)param_value,DP_PPS_PLANNER_SORT_BY_START_TIME,(size_t)param_value_len))
                {
                    req_param_val->sort_order = DP_PPS_PLANNER_SORT_ORDER_START_TIME_DESCENDING;
                }
                else if(IS_PARAM_PRESENT((char *)param_value,DP_PPS_PLANNER_SORT_BY_START_TIME_REVERSE,(size_t)param_value_len))
                {
                    req_param_val->sort_order = DP_PPS_PLANNER_SORT_ORDER_START_TIME_ASCENDING;
                }
                else
                {
                    status = DP_API_STATUS_INVALID_PARAMETER;
                    DP_LOG_ERROR(("wrong sort param value"));
                    break;
                }

            }

        }
        /*filter:type parsing*/
        else if(IS_PARAM_PRESENT((char *)param_name,DP_PPS_PLANNER_FILTER_TYPE_STR_TYPE,(size_t)param_name_len))
        {
            if(IS_PARAM_PRESENT((char *)param_value,DP_PPS_CONTENT_TYPE_REMINDER,(size_t)param_value_len))
            {
                filter_type |= DP_PPS_PLANNER_BOOKING_TYPE_REMIND;
            }
            else if(IS_PARAM_PRESENT((char *)param_value,DP_PPS_CONTENT_TYPE_RECORDING,(size_t)param_value_len))
            {
                filter_type |= DP_PPS_PLANNER_BOOKING_TYPE_RECORDING;
            }
            else if(IS_PARAM_PRESENT((char *)param_value,DP_PPS_CONTENT_TYPE_PDL,(size_t)param_value_len))
            {
                filter_type |= DP_PPS_PLANNER_BOOKING_TYPE_DOWNLOAD;
            }
            else if(IS_PARAM_PRESENT((char *)param_value,DP_PPS_CONTENT_TYPE_PUSH,(size_t)param_value_len))
            {
                filter_type |= DP_PPS_PLANNER_BOOKING_TYPE_PUSH;
            }
            else
            {
                status = DP_API_STATUS_INVALID_PARAMETER;
                DP_LOG_ERROR(("wrong filter:type param value"));
                break;
            }
        }
        /*filter:state parsing*/
        else if(IS_PARAM_PRESENT((char *)param_name,DP_PPS_PLANNER_FILTER_TYPE_STR_STATE,(size_t)param_name_len))
        {
            if(IS_PARAM_PRESENT((char *)param_value,DP_PPS_CONTENT_STATE_BOOKED,(size_t)param_value_len))
            {
                filter_recording_status |= DP_PPS_PLANNER_RECORDING_STATUS_BOOKED;
                filter_download_status |= DP_PPS_PLANNER_DOWNLOAD_STATUS_BOOKED;
            }
            else if(IS_PARAM_PRESENT((char *)param_value,DP_PPS_CONTENT_STATE_RECORDING,(size_t)param_value_len))
            {
                filter_recording_status |= DP_PPS_PLANNER_RECORDING_STATUS_RECORDING;
            }
            else if(IS_PARAM_PRESENT((char *)param_value,DP_PPS_CONTENT_STATE_RECORDED,(size_t)param_value_len))
            {
                filter_recording_status |= DP_PPS_PLANNER_RECORDING_STATUS_RECORDED;
            }
            else if(IS_PARAM_PRESENT((char *)param_value,DP_PPS_CONTENT_STATE_DOWNLOADING,(size_t)param_value_len))
            {
                filter_download_status |= DP_PPS_PLANNER_DOWNLOAD_STATUS_DOWNLOADING;
            }
            else if(IS_PARAM_PRESENT((char *)param_value,DP_PPS_CONTENT_STATE_DOWNLOADED,(size_t)param_value_len))
            {
                filter_download_status |= DP_PPS_PLANNER_DOWNLOAD_STATUS_DOWNLOADED;
            }
            else if(IS_PARAM_PRESENT((char *)param_value,DP_PPS_CONTENT_STATE_FAILED,(size_t)param_value_len))
            {
                filter_recording_status |= DP_PPS_PLANNER_RECORDING_STATUS_FAILED;
                filter_download_status |= DP_PPS_PLANNER_DOWNLOAD_STATUS_FAILED;
            }
            /*expired - only supported for reminder (reminded event), linear recording not supported*/
            else if(IS_PARAM_PRESENT((char *)param_value,DP_PPS_CONTENT_STATE_EXPIRED,(size_t)param_value_len))
            {
                filter_reminder_status |= DP_PPS_PLANNER_REMINDER_STATUS_EXPIRED;
            }
            /*active - only supported for reminder (to be reminded event), recurrence not supported*/
            else if(IS_PARAM_PRESENT((char *)param_value,DP_PPS_CONTENT_STATE_ACTIVE,(size_t)param_value_len))
            {
                filter_reminder_status |= DP_PPS_PLANNER_REMINDER_STATUS_ACTIVE;
            }
            else if(IS_PARAM_PRESENT((char *)param_value,DP_PPS_CONTENT_STATE_SUSPENDED,(size_t)param_value_len))
            {
                filter_download_status |= DP_PPS_PLANNER_DOWNLOAD_STATUS_SUSPENDED;
            }
            else
            {
                status = DP_API_STATUS_INVALID_PARAMETER;
                DP_LOG_ERROR(("wrong filter:state param value"));
                break;
            }

        }
        /*filter:recurrence - parsing*/
        else if(IS_PARAM_PRESENT((char *)param_name,DP_PPS_PLANNER_FILTER_TYPE_STR_RECURRENCE,(size_t)param_name_len))
        {
            if(IS_PARAM_PRESENT((char *)param_value,DP_PPS_CONTENT_RECURRENCE_NONE,(size_t)param_value_len))
            {
                req_param_val->recurrence |= DP_PPS_PLANNER_RECURRENCE_NONE;
            }
            else if(IS_PARAM_PRESENT((char *)param_value,DP_PPS_CONTENT_RECURRENCE_SERIES,(size_t)param_value_len))
            {
                req_param_val->recurrence |= DP_PPS_PLANNER_RECURRENCE_SERIES;
            }
            else if(IS_PARAM_PRESENT((char *)param_value,DP_PPS_CONTENT_RECURRENCE_DAILY,(size_t)param_value_len))
            {
                req_param_val->recurrence |= DP_PPS_PLANNER_RECURRENCE_DAILY;
            }
            else if(IS_PARAM_PRESENT((char *)param_value,DP_PPS_CONTENT_RECURRENCE_WEEKLY,(size_t)param_value_len))
            {
                req_param_val->recurrence |= DP_PPS_PLANNER_RECURRENCE_WEEKLY;
            }
            else if(IS_PARAM_PRESENT((char *)param_value,DP_PPS_CONTENT_RECURRENCE_WEEKDAY,(size_t)param_value_len))
            {
                req_param_val->recurrence |= DP_PPS_PLANNER_RECURRENCE_WEEKDAY;
            }
            else if(IS_PARAM_PRESENT((char *)param_value,DP_PPS_CONTENT_RECURRENCE_WEEKEND,(size_t)param_value_len))
            {
                req_param_val->recurrence |= DP_PPS_PLANNER_RECURRENCE_WEEKEND;
            }
            else
            {
                status = DP_API_STATUS_INVALID_PARAMETER;
                DP_LOG_ERROR(("wrong filter:recurrence param value"));
                break;
            }
        }
        /*filter:series - parsing, filter:series=no value not supported, multiple series query param not supported because of param bag limit*/
        else if(IS_PARAM_PRESENT((char *)param_name,DP_PPS_PLANNER_FILTER_TYPE_STR_SERIES,(size_t)param_name_len))
        {
            if(series_flag)
            {
                status = DP_API_STATUS_INVALID_PARAMETER;
                DP_LOG_ERROR(("series query param repeated"));
                break;
            }

            if(param_value_len != 0)
            {
                if(PPSValidateAndGetLongParam(param_value,param_value_len,&req_param_val->series_id) == DP_API_STATUS_OK)
                {
                    /*series id 0 not valid*/
                    if(req_param_val->series_id == 0)
                    {
                        DP_LOG_ERROR(("wrong filter:series param value"));
                        status = DP_API_STATUS_INVALID_PARAMETER;
                        break;
                    }
                    else
                    {
                        series_flag = TRUE;
                    }
                }
                else
                {
                    DP_LOG_ERROR(("wrong filter:series param value"));
                    status = DP_API_STATUS_INVALID_PARAMETER;
                    break;
                }
            }
            else
            {
                DP_LOG_ERROR(("wrong filter:series param value"));
                status = DP_API_STATUS_INVALID_PARAMETER;
                break;
            }
        }
        /*filter:genre  - parsing, only single genre-subgenre filter supported because of param bag limit*/
        else if(IS_PARAM_PRESENT((char *)param_name,DP_PPS_PLANNER_FILTER_TYPE_STR_GENRE,(size_t)param_name_len))
        {
            if(genre_flag)
            {
                status = DP_API_STATUS_INVALID_PARAMETER;
                DP_LOG_ERROR(("genre query param repeated"));
                break;
            }

            if(param_value_len != 0)
            {
                /*genre and sub genre bothe are set*/
                if(sscanf((char *)param_value, "%hx~%hx", &req_param_val->genre, &req_param_val->sub_genre) != 2)
                {
                    /*only genre is set*/
                    if(sscanf((char *)param_value, "%hx", &req_param_val->genre) != 1)
                    {
                        DP_LOG_ERROR(("wrong filter:genre param value"));
                        status = DP_API_STATUS_INVALID_PARAMETER;
                        break;
                    }
                }
                genre_flag = TRUE;
            }
            else
            {
                DP_LOG_ERROR(("wrong filter:genre param value"));
                status = DP_API_STATUS_INVALID_PARAMETER;
                break;
            }
        }
        else
        {
            status = DP_API_STATUS_INVALID_PARAMETER;
            DP_LOG_ERROR(("Invalid query parameter"));
            break;
        }
    }while ((query_offset + 1) < request_params->query_length);

    if(status == DP_API_STATUS_OK)
    {
        /*if recurrence is not in query but series id is there - recurrence should be updated to include series*/
        if((req_param_val->recurrence == DP_PPS_PLANNER_RECURRENCE_UNDEF) && req_param_val->series_id)
        {
            /*TBR and PDL don't have series id, PDL series not supported as group id not set*/
            req_param_val->recurrence = (DP_PPS_PLANNER_RECURRENCE_NONE | DP_PPS_PLANNER_RECURRENCE_SERIES);
        }

        /*set filter type and filter state with global structure req_param_val*/
        /*
                validate booking type if set through path params e.g.
                GET {root}/catalog?filter:type=PDL -> is valid
                GET {root}/bookings?filter:type=PDL -> is not valid
              */
        if(filter_type != DP_PPS_PLANNER_BOOKING_TYPE_UNDEF)
        {
           if(req_param_val->booking_type == DP_PPS_PLANNER_BOOKING_TYPE_ALL)
           {
               req_param_val->booking_type = filter_type;
           }
           /*Allow filter option in Bookings and Recordings*/
           else if((req_param_val->booking_type & filter_type) == filter_type )
           {
               req_param_val->booking_type = filter_type;
           }
           else
           {
               status = DP_API_STATUS_INVALID_PARAMETER;
               DP_LOG_ERROR(("wrong filter:type param value"));
           }

        }
        /*validate state if set through path params */
        if((filter_reminder_status != DP_PPS_PLANNER_REMINDER_STATUS_UNDEF) ||
           (filter_recording_status != DP_PPS_PLANNER_RECORDING_STATUS_UNDEF) ||
           (filter_download_status != DP_PPS_PLANNER_DOWNLOAD_STATUS_UNDEF))
        {
            /*
                        for GET {root}/catalog all status will be set
                        GET {root}/catalog?any state -> is valid
                        GET {root}/catalog?filter:type=PDL&filter:state=DOWNLOADED -> is valid
                    */
            if((status == DP_API_STATUS_OK) &&
                    ((req_param_val->reminder_status != DP_PPS_PLANNER_REMINDER_STATUS_UNDEF) &&
                    (req_param_val->recording_status != DP_PPS_PLANNER_RECORDING_STATUS_UNDEF) &&
                    (req_param_val->download_status != DP_PPS_PLANNER_DOWNLOAD_STATUS_UNDEF))
                   )
            {
                req_param_val->reminder_status = filter_reminder_status;
                req_param_val->recording_status = filter_recording_status;
                req_param_val->download_status = filter_download_status;
            }
            else
            {
                /*
                                validate reminder state e.g.
                                GET {root}/reminders?filter:state=ACTIVE -> is valid
                                GET {root}/reminders?filter:state=EXPIRED -> is not valid
                                GET {root}/pdl?filter:state=ACTIVE -> is not valid
                            */
                if(filter_reminder_status != DP_PPS_PLANNER_REMINDER_STATUS_UNDEF)
                {
                    if((status == DP_API_STATUS_OK) &&
                       (req_param_val->reminder_status & filter_reminder_status)
                      )
                    {
                        req_param_val->reminder_status = filter_reminder_status;
                    }
                    else
                    {
                        status = DP_API_STATUS_INVALID_PARAMETER;
                        DP_LOG_ERROR(("reminder : wrong filter:state param value"));
                    }
                }

                /* validate download state e.g.GET {root}/pdl?filter:state=DOWNLOADING -> is valid*/
                if((status == DP_API_STATUS_OK) &&
                   (filter_download_status != DP_PPS_PLANNER_DOWNLOAD_STATUS_UNDEF)
                  )
                {
                    req_param_val->download_status = filter_download_status;
                }
                /*
                                validate record state e.g.
                                GET {root}/bookings?filter:state=BOOKED -> is valid
                                GET {root}/bookings?filter:state=RECORDED -> is not valid
                                GET {root}/reminders?filter:state=RECORDED -> is not valid
                            */
                if(filter_recording_status != DP_PPS_PLANNER_RECORDING_STATUS_UNDEF)
                {
                    if((status == DP_API_STATUS_OK) &&
                       (filter_recording_status & req_param_val->recording_status)
                      )
                    {
                        req_param_val->recording_status = filter_recording_status;
                    }
                    else
                    {
                        status = DP_API_STATUS_INVALID_PARAMETER;
                        DP_LOG_ERROR(("linear recording : wrong filter:state param value"));
                    }
                }

            }
        }
        /*If the filter type includes PUSH and filter status includes Booked or recording throw error*/
        /*.../recordings?filter:type=LINEAR-RECORDING&filter:type=PUSH&filter:state=BOOKED   ->  NOT VALID*/
        /*.../recordings?filter:type=LINEAR-RECORDING&filter:type=PUSH    -> VALID*/
        /*.../recordings?filter:type=LINEAR-RECORDING&filter:type=PUSH&filter:state=RECORDED   -> VALID*/

        if((req_param_val->booking_type != DP_PPS_PLANNER_BOOKING_TYPE_ALL) && \
            ( ((filter_recording_status & DP_PPS_PLANNER_RECORDING_STATUS_BOOKED) != 0 ) || \
            ((filter_recording_status & DP_PPS_PLANNER_RECORDING_STATUS_RECORDING) != 0 ) ) &&\
            (filter_type & DP_PPS_PLANNER_BOOKING_TYPE_PUSH)!= 0 )
        {
            status = DP_API_STATUS_INVALID_PARAMETER;
            DP_LOG_ERROR(("push : wrong filter:type or state param value for push"));
        }
    }

    DP_LOG_INFO1(("booking type 0x%x | reminder status 0x%x | record status 0x%x | download status 0x%x | sort order 0x%x | metadata 0x%x | recurrence 0x%x",
                                       req_param_val->booking_type, req_param_val->reminder_status,
                                       req_param_val->recording_status, req_param_val->download_status,
                                       req_param_val->sort_order, req_param_val->metadata, req_param_val->recurrence));
    DP_LOG_INFO1(("page info [prog id 0x%x | start index 0x%x | total 0x%x] | id 0x%x | series id 0x%x | genre 0x%x | sub genre 0x%x | recurrence res 0x%x",
                                       req_param_val->prog_id, req_param_val->start_index, req_param_val->total,
                                       req_param_val->id, req_param_val->series_id, req_param_val->genre,req_param_val->sub_genre, req_param_val->recurrence_res));

    DP_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS PPSStartSearch(DPA_JSON_REQUEST_PARAMS *request_params, DP_PPS_PLANNER_GET_REQ_PARAM *req_param_val, PCDB_SESSION_HANDLE session_handle)
{
    SYSTEM_STATUS                   status = DP_API_STATUS_OK;
    XSTATUS                         xstatus = XSTATUS_OK;
    PCDB_PARAMETER_BAG_PARAMETER*   param_bag = NULL;
    PCDB_SEARCH_PARAM               search_param;
    UBYTE                           param_bag_count = 0;
    DP_PPS_USER_DATA_FOR_SEARCH     *user_data = NULL;

    DP_DECLARE_FUNCTION("PPSStartSearch");
    DP_LOG_FN_ENTRY();

    search_param.is_Autorefresh = XFALSE;
    search_param.is_OfflineCacheEn = XFALSE;
    search_param.is_RelSoreCalcEn = XFALSE;
    search_param.is_unique_title = XFALSE;
    search_param.max_results_req = DP_PPS_PCDB_MAX_SEARCH_RESULT;
    search_param.partial_threshold = DP_PPS_PCDB_PARTIAL_SEARCH_THRESHOLD;
    search_param.resultEncoding = SYSTEMSTRING_ENCODING_UTF8;
    search_param.resultLang = SYSTEMLANG_ANY;
    search_param.time_out_limit = DP_PPS_PCDB_SEARCH_TIME_OUT_LIMIT;

    if(req_param_val->sort_order == DP_PPS_PLANNER_SORT_ORDER_START_TIME_DESCENDING)
    {
        search_param.sort_criteria.criteria[0].field_type = PCDB_RESULT_SORT_FIELD_START_TIME;
        search_param.sort_criteria.criteria[0].order_type = PCDB_SORT_ORDER_DESCENDING;
    }

    if(req_param_val->sort_order == DP_PPS_PLANNER_SORT_ORDER_START_TIME_ASCENDING)
    {
        search_param.sort_criteria.criteria[0].field_type = PCDB_RESULT_SORT_FIELD_START_TIME;
        search_param.sort_criteria.criteria[0].order_type = PCDB_SORT_ORDER_ASCENDING;
    }

    if(req_param_val->sort_order == DP_PPS_PLANNER_SORT_ORDER_TITLE_DESCENDING)
    {
        search_param.sort_criteria.criteria[0].field_type = PCDB_RESULT_SORT_FIELD_RESULT_NAME;
        search_param.sort_criteria.criteria[0].order_type = PCDB_SORT_ORDER_DESCENDING;
    }

    if(req_param_val->sort_order == DP_PPS_PLANNER_SORT_ORDER_TITLE_ASCENDING)
    {
        search_param.sort_criteria.criteria[0].field_type = PCDB_RESULT_SORT_FIELD_RESULT_NAME;
        search_param.sort_criteria.criteria[0].order_type = PCDB_SORT_ORDER_ASCENDING;
    }

    search_param.sort_criteria.num_sort_criterion = 1;

    do
    {
        /*param bag - rec status 7 + download status 7 + reminder status 3 + booking type 3 + open/close param bag 15 + other filterings 5  = 40 --- 40*24 = 960bytes*/
        if((param_bag = (PCDB_PARAMETER_BAG_PARAMETER *)DPA_Malloc(DP_PPS_PCDB_MAX_PARAM_BAGS*sizeof(PCDB_PARAMETER_BAG_PARAMETER))) == NULL)
        {
            DP_LOG_ERROR(("No memory for param bag"));
            status = DP_API_STATUS_NO_MEMORY;
            break;
        }

        if(req_param_val->id)
        {
            param_bag[param_bag_count].type = PCDB_PARAM_TYPE_PROGRAM_ID;
            param_bag[param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
            param_bag[param_bag_count].data.int_value = (XPROGRAM_ID)req_param_val->id;
            param_bag[param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
            param_bag_count++;
        }
        else
        {
            /*add param bag for series id*/
            if(req_param_val->series_id)
            {
                param_bag[param_bag_count].type = PCDB_PARAM_TYPE_SERIES_ID;
                param_bag[param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
                param_bag[param_bag_count].data.int_value = req_param_val->series_id;
                param_bag[param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_AND;
                param_bag_count++;
            }
            /*genre value 0 is undefined - default result will be given*/
            if(req_param_val->genre)
            {
                /*OPEN_PARANTHESIS for genre filtering param bag*/
                param_bag[param_bag_count].type = PCDB_PARAM_TYPE_OPEN_PARANTHESIS;
                param_bag[param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_NONE;
                param_bag[param_bag_count].data.int_value = 0;
                param_bag[param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
                param_bag_count++;

                param_bag[param_bag_count].type = PCDB_PARAM_TYPE_GENRE;
                param_bag[param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
                param_bag[param_bag_count].data.int_value = (XULONG)req_param_val->genre;
                if(req_param_val->sub_genre)
                {
                    param_bag[param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_AND;
                }
                else
                {
                    param_bag[param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
                }
                param_bag_count++;

                /*add sub genre param bag*/
                if(req_param_val->sub_genre)
                {
                    param_bag[param_bag_count].type = PCDB_PARAM_TYPE_SUB_GENRE;
                    param_bag[param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
                    param_bag[param_bag_count].data.int_value = (XULONG)req_param_val->sub_genre;
                    param_bag[param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
                    param_bag_count++;
                }

                /*CLOSE_PARANTHESIS for genre filtering param bag*/
                param_bag[param_bag_count].type = PCDB_PARAM_TYPE_CLOSE_PARANTHESIS;
                param_bag[param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_NONE;
                param_bag[param_bag_count].data.int_value = 0;
                param_bag[param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_AND;
                param_bag_count++;
            }
            if((req_param_val->recurrence == DP_PPS_PLANNER_RECURRENCE_UNDEF) || (req_param_val->recurrence == DP_PPS_PLANNER_RECURRENCE_NONE))
            {
                /*by default Items of type RECURRENCE are not returned by the queries, filter:recurrence need to be used for this*/
                /*OPEN_PARANTHESIS for source type param bag*/
                param_bag[param_bag_count].type = PCDB_PARAM_TYPE_OPEN_PARANTHESIS;
                param_bag[param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_NONE;
                param_bag[param_bag_count].data.int_value = 0;
                param_bag[param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
                param_bag_count++;

                /* start param bag for source type*/
                param_bag[param_bag_count].type = PCDB_PARAM_TYPE_BOOKING_SOURCE;
                param_bag[param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO;
                param_bag[param_bag_count].data.int_value = PCDB_BOOKING_SOURCE_SERIES_SIGNUP;
                param_bag[param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_AND;
                param_bag_count++;

                param_bag[param_bag_count].type = PCDB_PARAM_TYPE_BOOKING_SOURCE;
                param_bag[param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO;
                param_bag[param_bag_count].data.int_value = PCDB_BOOKING_SOURCE_TIME_BASED_SIGNUP;
                param_bag[param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
                param_bag_count++;
                /*end param bag for source type*/

                /*CLOSE_PARANTHESIS for source type param bag*/
                param_bag[param_bag_count].type = PCDB_PARAM_TYPE_CLOSE_PARANTHESIS;
                param_bag[param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_NONE;
                param_bag[param_bag_count].data.int_value = 0;
                param_bag[param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_AND;
                param_bag_count++;

            }
            else
            {
                /*none + series + TBR --- source type param bag not required*/
                if(!((req_param_val->recurrence & DP_PPS_PLANNER_RECURRENCE_NONE)&&
                     (req_param_val->recurrence & DP_PPS_PLANNER_RECURRENCE_SERIES)&&
                     (req_param_val->recurrence != (DP_PPS_PLANNER_RECURRENCE_NONE | DP_PPS_PLANNER_RECURRENCE_SERIES)))
                  )
                {
                    /*OPEN_PARANTHESIS for source type param bag*/
                    param_bag[param_bag_count].type = PCDB_PARAM_TYPE_OPEN_PARANTHESIS;
                    param_bag[param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_NONE;
                    param_bag[param_bag_count].data.int_value = 0;
                    param_bag[param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
                    param_bag_count++;

                    if(req_param_val->recurrence & DP_PPS_PLANNER_RECURRENCE_NONE)
                    {
                        /*none + series - exclude time base signup*/
                        if(req_param_val->recurrence & DP_PPS_PLANNER_RECURRENCE_SERIES)
                        {
                            param_bag[param_bag_count].type = PCDB_PARAM_TYPE_BOOKING_SOURCE;
                            param_bag[param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO;
                            param_bag[param_bag_count].data.int_value = PCDB_BOOKING_SOURCE_TIME_BASED_SIGNUP;
                            param_bag[param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
                            param_bag_count++;
                        }
                        /*none + TBR - exclude series signup*/
                        else
                        {
                            param_bag[param_bag_count].type = PCDB_PARAM_TYPE_BOOKING_SOURCE;
                            param_bag[param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO;
                            param_bag[param_bag_count].data.int_value = PCDB_BOOKING_SOURCE_SERIES_SIGNUP;
                            param_bag[param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
                            param_bag_count++;
                        }
                    }
                    else
                    {
                        if(req_param_val->recurrence & DP_PPS_PLANNER_RECURRENCE_SERIES)
                        {
                            /*only series - only series signup*/
                            if(req_param_val->recurrence == DP_PPS_PLANNER_RECURRENCE_SERIES)
                            {
                                param_bag[param_bag_count].type = PCDB_PARAM_TYPE_BOOKING_SOURCE;
                                param_bag[param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
                                param_bag[param_bag_count].data.int_value = PCDB_BOOKING_SOURCE_SERIES_SIGNUP;
                                param_bag[param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
                                param_bag_count++;
                            }
                            /*series + TBR -  time base signup or series signup*/
                            else
                            {
                                param_bag[param_bag_count].type = PCDB_PARAM_TYPE_BOOKING_SOURCE;
                                param_bag[param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
                                param_bag[param_bag_count].data.int_value = PCDB_BOOKING_SOURCE_SERIES_SIGNUP;
                                param_bag[param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
                                param_bag_count++;

                                param_bag[param_bag_count].type = PCDB_PARAM_TYPE_BOOKING_SOURCE;
                                param_bag[param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
                                param_bag[param_bag_count].data.int_value = PCDB_BOOKING_SOURCE_TIME_BASED_SIGNUP;
                                param_bag[param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
                                param_bag_count++;
                            }
                        }
                        /*only TBR - only time base ignup*/
                        else
                        {
                            param_bag[param_bag_count].type = PCDB_PARAM_TYPE_BOOKING_SOURCE;
                            param_bag[param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
                            param_bag[param_bag_count].data.int_value = PCDB_BOOKING_SOURCE_TIME_BASED_SIGNUP;
                            param_bag[param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
                            param_bag_count++;
                        }
                    }

                    /*CLOSE_PARANTHESIS for source type param bag*/
                    param_bag[param_bag_count].type = PCDB_PARAM_TYPE_CLOSE_PARANTHESIS;
                    param_bag[param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_NONE;
                    param_bag[param_bag_count].data.int_value = 0;
                    param_bag[param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_AND;
                    param_bag_count++;
                }
            }
            /*add param bags for booling type*/
            if(req_param_val->booking_type != DP_PPS_PLANNER_BOOKING_TYPE_UNDEF)
            {
                /*OPEN_PARANTHESIS for booking type param bag*/
                param_bag[param_bag_count].type = PCDB_PARAM_TYPE_OPEN_PARANTHESIS;
                param_bag[param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_NONE;
                param_bag[param_bag_count].data.int_value = 0;
                param_bag[param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
                param_bag_count++;

                PPSCreateTypeBasedParamBags(req_param_val, param_bag, &param_bag_count);

                /*CLOSE_PARANTHESIS for booking type param bags*/
                param_bag[param_bag_count].type = PCDB_PARAM_TYPE_CLOSE_PARANTHESIS;
                param_bag[param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_NONE;
                param_bag[param_bag_count].data.int_value = 0;
                if((req_param_val->reminder_status != DP_PPS_PLANNER_REMINDER_STATUS_UNDEF) ||
                   (req_param_val->recording_status != DP_PPS_PLANNER_RECORDING_STATUS_UNDEF) ||
                   (req_param_val->download_status!= DP_PPS_PLANNER_DOWNLOAD_STATUS_UNDEF))
                {
                    param_bag[param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_AND;
                }
                else
                {
                    param_bag[param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
                }
                param_bag_count++;
            }
            /*add param bags for state*/
            if((req_param_val->reminder_status != DP_PPS_PLANNER_REMINDER_STATUS_UNDEF) ||
               (req_param_val->recording_status != DP_PPS_PLANNER_RECORDING_STATUS_UNDEF) ||
               (req_param_val->download_status!= DP_PPS_PLANNER_DOWNLOAD_STATUS_UNDEF))
            {
                /*OPEN_PARANTHESIS for state param bag*/
                param_bag[param_bag_count].type = PCDB_PARAM_TYPE_OPEN_PARANTHESIS;
                param_bag[param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_NONE;
                param_bag[param_bag_count].data.int_value = 0;
                param_bag[param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
                param_bag_count++;

                /*Include state param bags*/
                PPSCreateStatusBasedParamBags(req_param_val, param_bag, &param_bag_count);

                /*CLOSE_PARANTHESIS for state param bags*/
                param_bag[param_bag_count].type = PCDB_PARAM_TYPE_CLOSE_PARANTHESIS;
                param_bag[param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_NONE;
                param_bag[param_bag_count].data.int_value = 0;
                param_bag[param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
                param_bag_count++;
            }
        }

        /*attach param bag to search param*/
        search_param.pParam_bag = param_bag;
        search_param.num_of_params = param_bag_count;

        if(PCDB_ValidateParam(&search_param) == XSTATUS_OK)
        {
            /*user_data will be freed after response creation*/
            if((user_data = (DP_PPS_USER_DATA_FOR_SEARCH *)DPA_Malloc(sizeof(DP_PPS_USER_DATA_FOR_SEARCH))) == NULL)
            {
                DP_LOG_ERROR(("No memory for user data"));
                DPA_Free(param_bag);
                param_bag = NULL;
                status = DP_API_STATUS_NO_MEMORY;
                break;
            }
            user_data->request_params = request_params;
            user_data->ssn_handle = session_handle;
            user_data->metadata = req_param_val->metadata;
            user_data->prog_id = (XPROGRAM_ID)req_param_val->prog_id;
            user_data->start_index = req_param_val->start_index;
            user_data->total = req_param_val->total;
            user_data->recurrence = req_param_val->recurrence;
            user_data->recurrence_res = req_param_val->recurrence_res;
            user_data->download_status = req_param_val->download_status;
            user_data->booking_type = req_param_val->booking_type;

            if((xstatus = PCDB_StartSearch(session_handle, &search_param,(PCDB_CLIENT_USER_DATA)user_data)) != XSTATUS_OK)
            {
                DP_LOG_ERROR(("PCDB_StartSearch failed xstatus [0x%x]", xstatus));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            }
        }
        else
        {
            DP_LOG_ERROR(("PCDB_ValidateParam failed"));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        }

        DPA_Free(param_bag);
        param_bag = NULL;

    }while(0);

    DP_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS PPSCreateStatusBasedParamBags(DP_PPS_PLANNER_GET_REQ_PARAM *req_param_val, PCDB_PARAMETER_BAG_PARAMETER *param_bag, UBYTE *param_bag_count)
{
    SYSTEM_STATUS   status = DP_API_STATUS_OK;

    DP_DECLARE_FUNCTION("PPSCreateStatusBasedParamBags");
    DP_LOG_FN_ENTRY();

    do
    {
        if(!req_param_val || !param_bag || !param_bag_count)
        {
            DP_LOG_ERROR(("invalid params"));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if(req_param_val->reminder_status != DP_PPS_PLANNER_REMINDER_STATUS_UNDEF)
        {
            if((req_param_val->reminder_status & DP_PPS_PLANNER_REMINDER_STATUS_ACTIVE) != 0)
            {
                param_bag[*param_bag_count].type = PCDB_PARAM_TYPE_REMINDER_STATUS;
                param_bag[*param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
                param_bag[*param_bag_count].data.int_value = E_PCDB_REMINDER_STATUS_TO_REMIND;

                if(req_param_val->reminder_status > DP_PPS_PLANNER_REMINDER_STATUS_ACTIVE)
                {
                    param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
                }
                else if((req_param_val->recording_status != DP_PPS_PLANNER_RECORDING_STATUS_UNDEF) || (req_param_val->download_status != DP_PPS_PLANNER_DOWNLOAD_STATUS_UNDEF))
                {
                    param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
                }
                else
                {
                    param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
                }
                *param_bag_count += 1;
            }
            if((req_param_val->reminder_status & DP_PPS_PLANNER_REMINDER_STATUS_EXPIRED) != 0)
            {
                param_bag[*param_bag_count].type = PCDB_PARAM_TYPE_REMINDER_STATUS;
                param_bag[*param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
                param_bag[*param_bag_count].data.int_value = E_PCDB_REMINDER_STATUS_REMINDED;
                if(req_param_val->reminder_status > (DP_PPS_PLANNER_REMINDER_STATUS_ACTIVE|DP_PPS_PLANNER_REMINDER_STATUS_EXPIRED))
                {
                    param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
                }
                else if((req_param_val->recording_status != DP_PPS_PLANNER_RECORDING_STATUS_UNDEF) || (req_param_val->download_status != DP_PPS_PLANNER_DOWNLOAD_STATUS_UNDEF))
                {
                    param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
                }
                else
                {
                    param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
                }
                *param_bag_count += 1;
            }
            if((req_param_val->reminder_status & DP_PPS_PLANNER_REMINDER_STATUS_FAILED) != 0)
            {
                param_bag[*param_bag_count].type = PCDB_PARAM_TYPE_REMINDER_STATUS;
                param_bag[*param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
                param_bag[*param_bag_count].data.int_value = E_PCDB_REMINDER_STATUS_FAILED;
                if((req_param_val->recording_status != DP_PPS_PLANNER_RECORDING_STATUS_UNDEF) || (req_param_val->download_status != DP_PPS_PLANNER_DOWNLOAD_STATUS_UNDEF))
                {
                    param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
                }
                else
                {
                    param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
                }
                *param_bag_count += 1;
            }
        }
        if(req_param_val->recording_status != DP_PPS_PLANNER_RECORDING_STATUS_UNDEF)
        {
            if((req_param_val->recording_status & DP_PPS_PLANNER_RECORDING_STATUS_BOOKED) !=0)
            {
                param_bag[*param_bag_count].type = PCDB_PARAM_TYPE_RECORD_STATUS;
                param_bag[*param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
                param_bag[*param_bag_count].data.int_value = E_PCDB_RECORD_STATUS_TO_RECORD;
                if(req_param_val->recording_status > DP_PPS_PLANNER_RECORDING_STATUS_BOOKED)
                {
                    param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
                }
                else if(req_param_val->download_status != DP_PPS_PLANNER_DOWNLOAD_STATUS_UNDEF)
                {
                    param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
                }
                else
                {
                    param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
                }
                *param_bag_count += 1;
            }
            if((req_param_val->recording_status & DP_PPS_PLANNER_RECORDING_STATUS_RECORDING) !=0)
            {
                param_bag[*param_bag_count].type = PCDB_PARAM_TYPE_RECORD_STATUS;
                param_bag[*param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
                param_bag[*param_bag_count].data.int_value = E_PCDB_RECORD_STATUS_STARTING_RECORD;
                param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
                *param_bag_count += 1;

                param_bag[*param_bag_count].type = PCDB_PARAM_TYPE_RECORD_STATUS;
                param_bag[*param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
                param_bag[*param_bag_count].data.int_value = E_PCDB_RECORD_STATUS_RECORDING;
                param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
                *param_bag_count += 1;

                param_bag[*param_bag_count].type = PCDB_PARAM_TYPE_RECORD_STATUS;
                param_bag[*param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
                param_bag[*param_bag_count].data.int_value = E_PCDB_RECORD_STATUS_ENDING_RECORD;
                if(req_param_val->recording_status > (DP_PPS_PLANNER_RECORDING_STATUS_BOOKED | DP_PPS_PLANNER_RECORDING_STATUS_RECORDING))
                {
                    param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
                }
                else if(req_param_val->download_status != DP_PPS_PLANNER_DOWNLOAD_STATUS_UNDEF)
                {
                    param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
                }
                else
                {
                    param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
                }
                *param_bag_count += 1;
            }
            if((req_param_val->recording_status & DP_PPS_PLANNER_RECORDING_STATUS_RECORDED) !=0)
            {
                param_bag[*param_bag_count].type = PCDB_PARAM_TYPE_RECORD_STATUS;
                param_bag[*param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
                param_bag[*param_bag_count].data.int_value = E_PCDB_RECORD_STATUS_ENDED;
                if(req_param_val->recording_status > (DP_PPS_PLANNER_RECORDING_STATUS_BOOKED | DP_PPS_PLANNER_RECORDING_STATUS_RECORDING | DP_PPS_PLANNER_RECORDING_STATUS_RECORDED))
                {
                    param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
                }
                else if(req_param_val->download_status != DP_PPS_PLANNER_DOWNLOAD_STATUS_UNDEF)
                {
                    param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
                }
                else
                {
                    param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
                }
                *param_bag_count += 1;
            }
            if((req_param_val->recording_status & DP_PPS_PLANNER_RECORDING_STATUS_FAILED) !=0)
            {
                param_bag[*param_bag_count].type = PCDB_PARAM_TYPE_RECORD_STATUS;
                param_bag[*param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
                param_bag[*param_bag_count].data.int_value = E_PCDB_RECORD_STATUS_FAILED;
                if(req_param_val->download_status != DP_PPS_PLANNER_DOWNLOAD_STATUS_UNDEF)
                {
                    param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
                }
                else
                {
                    param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
                }
                *param_bag_count += 1;
            }
        }
        if(req_param_val->download_status != DP_PPS_PLANNER_DOWNLOAD_STATUS_UNDEF)
        {
            if((req_param_val->download_status & DP_PPS_PLANNER_DOWNLOAD_STATUS_BOOKED) !=0)
            {
                /*status downloading can have session status as suspended (paused)*/
                param_bag[*param_bag_count].type = PCDB_PARAM_TYPE_PDL_DOWNLOAD_STATUS;
                param_bag[*param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
                param_bag[*param_bag_count].data.int_value = E_PCDB_DOWNLOAD_STATUS_STARTING_DOWNLOAD;
                param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
                *param_bag_count += 1;

                param_bag[*param_bag_count].type = PCDB_PARAM_TYPE_PDL_DOWNLOAD_STATUS;
                param_bag[*param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
                param_bag[*param_bag_count].data.int_value = E_PCDB_DOWNLOAD_STATUS_DOWNLOADING;
                param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
                *param_bag_count += 1;

                param_bag[*param_bag_count].type = PCDB_PARAM_TYPE_PDL_DOWNLOAD_STATUS;
                param_bag[*param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
                param_bag[*param_bag_count].data.int_value = E_PCDB_DOWNLOAD_STATUS_ENDING_DOWNLOAD;
                param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
                *param_bag_count += 1;

                param_bag[*param_bag_count].type = PCDB_PARAM_TYPE_PDL_DOWNLOAD_STATUS;
                param_bag[*param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
                param_bag[*param_bag_count].data.int_value = E_PCDB_DOWNLOAD_STATUS_SUSPENDED;
                param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
                *param_bag_count += 1;

                param_bag[*param_bag_count].type = PCDB_PARAM_TYPE_PDL_DOWNLOAD_STATUS;
                param_bag[*param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
                param_bag[*param_bag_count].data.int_value = E_PCDB_DOWNLOAD_STATUS_TO_DOWNLOAD;
                if(req_param_val->download_status > DP_PPS_PLANNER_DOWNLOAD_STATUS_BOOKED)
                {
                    param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
                }
                else
                {
                    param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
                }
                *param_bag_count += 1;
            }
            if((req_param_val->download_status & DP_PPS_PLANNER_DOWNLOAD_STATUS_DOWNLOADING) !=0)
            {
                param_bag[*param_bag_count].type = PCDB_PARAM_TYPE_PDL_DOWNLOAD_STATUS;
                param_bag[*param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
                param_bag[*param_bag_count].data.int_value = E_PCDB_DOWNLOAD_STATUS_STARTING_DOWNLOAD;
                param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
                *param_bag_count += 1;

                param_bag[*param_bag_count].type = PCDB_PARAM_TYPE_PDL_DOWNLOAD_STATUS;
                param_bag[*param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
                param_bag[*param_bag_count].data.int_value = E_PCDB_DOWNLOAD_STATUS_DOWNLOADING;
                param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
                *param_bag_count += 1;

                param_bag[*param_bag_count].type = PCDB_PARAM_TYPE_PDL_DOWNLOAD_STATUS;
                param_bag[*param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
                param_bag[*param_bag_count].data.int_value = E_PCDB_DOWNLOAD_STATUS_ENDING_DOWNLOAD;
                if(req_param_val->download_status > (DP_PPS_PLANNER_DOWNLOAD_STATUS_BOOKED | DP_PPS_PLANNER_DOWNLOAD_STATUS_DOWNLOADING))
                {
                    param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
                }
                else
                {
                    param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
                }
                *param_bag_count += 1;
            }
            if((req_param_val->download_status & DP_PPS_PLANNER_DOWNLOAD_STATUS_DOWNLOADED) !=0)
            {
                param_bag[*param_bag_count].type = PCDB_PARAM_TYPE_PDL_DOWNLOAD_STATUS;
                param_bag[*param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
                param_bag[*param_bag_count].data.int_value = E_PCDB_DOWNLOAD_STATUS_ENDED;
                if(req_param_val->download_status > (DP_PPS_PLANNER_DOWNLOAD_STATUS_BOOKED | DP_PPS_PLANNER_DOWNLOAD_STATUS_DOWNLOADING | DP_PPS_PLANNER_DOWNLOAD_STATUS_DOWNLOADED))
                {
                    param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
                }
                else
                {
                    param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
                }
                *param_bag_count += 1;
            }
            if((req_param_val->download_status & DP_PPS_PLANNER_DOWNLOAD_STATUS_SUSPENDED) !=0)
            {
                /*status downloading can have session status as suspended */
                param_bag[*param_bag_count].type = PCDB_PARAM_TYPE_PDL_DOWNLOAD_STATUS;
                param_bag[*param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
                param_bag[*param_bag_count].data.int_value = E_PCDB_DOWNLOAD_STATUS_STARTING_DOWNLOAD;
                param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
                *param_bag_count += 1;

                param_bag[*param_bag_count].type = PCDB_PARAM_TYPE_PDL_DOWNLOAD_STATUS;
                param_bag[*param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
                param_bag[*param_bag_count].data.int_value = E_PCDB_DOWNLOAD_STATUS_DOWNLOADING;
                param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
                *param_bag_count += 1;

                param_bag[*param_bag_count].type = PCDB_PARAM_TYPE_PDL_DOWNLOAD_STATUS;
                param_bag[*param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
                param_bag[*param_bag_count].data.int_value = E_PCDB_DOWNLOAD_STATUS_ENDING_DOWNLOAD;
                param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
                *param_bag_count += 1;

                param_bag[*param_bag_count].type = PCDB_PARAM_TYPE_PDL_DOWNLOAD_STATUS;
                param_bag[*param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
                param_bag[*param_bag_count].data.int_value = E_PCDB_DOWNLOAD_STATUS_SUSPENDED;
                if(req_param_val->download_status > (DP_PPS_PLANNER_DOWNLOAD_STATUS_BOOKED | DP_PPS_PLANNER_DOWNLOAD_STATUS_DOWNLOADING |
                    DP_PPS_PLANNER_DOWNLOAD_STATUS_DOWNLOADED | DP_PPS_PLANNER_DOWNLOAD_STATUS_SUSPENDED))
                {
                    param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
                }
                else
                {
                    param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
                }
                *param_bag_count += 1;
            }
            if((req_param_val->download_status & DP_PPS_PLANNER_DOWNLOAD_STATUS_FAILED) !=0)
            {
                param_bag[*param_bag_count].type = PCDB_PARAM_TYPE_PDL_DOWNLOAD_STATUS;
                param_bag[*param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
                param_bag[*param_bag_count].data.int_value = E_PCDB_DOWNLOAD_STATUS_FAILED;
                param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
                *param_bag_count += 1;
            }
        }
    }while(0);

    DP_LOG_FN_EXIT(status);
    return status;

}

static SYSTEM_STATUS PPSCreateTypeBasedParamBags(DP_PPS_PLANNER_GET_REQ_PARAM *req_param_val, PCDB_PARAMETER_BAG_PARAMETER *param_bag, UBYTE *param_bag_count)
{
    SYSTEM_STATUS   status = DP_API_STATUS_OK;

    DP_DECLARE_FUNCTION("PPSCreateTypeBasedParamBags");
    DP_LOG_FN_ENTRY();

    do
    {
        if(!req_param_val || !param_bag || !param_bag_count)
        {
            DP_LOG_ERROR(("invalid params"));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if((req_param_val->booking_type & DP_PPS_PLANNER_BOOKING_TYPE_REMIND) !=0)
        {
            param_bag[*param_bag_count].type = PCDB_PARAM_TYPE_BOOKING_TYPE;
            param_bag[*param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
            param_bag[*param_bag_count].data.int_value = PCDB_BOOK_TYPE_REMINDER;
            if(req_param_val->booking_type > DP_PPS_PLANNER_BOOKING_TYPE_REMIND)
            {
                param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
            }
            else
            {
                param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
            }
            *param_bag_count += 1;
        }
        /*For push and recording use the same param*/
        if((req_param_val->booking_type & DP_PPS_PLANNER_BOOKING_TYPE_RECORDING) !=0 ||\
           (req_param_val->booking_type & DP_PPS_PLANNER_BOOKING_TYPE_PUSH) !=0 )
        {
            param_bag[*param_bag_count].type = PCDB_PARAM_TYPE_BOOKING_TYPE;
            param_bag[*param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
            param_bag[*param_bag_count].data.int_value = PCDB_BOOK_TYPE_RECORDING;
            if((req_param_val->booking_type & DP_PPS_PLANNER_BOOKING_TYPE_DOWNLOAD) !=0)
            {
                param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
            }
            else
            {
                param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
            }
            *param_bag_count += 1;
        }
        if((req_param_val->booking_type & DP_PPS_PLANNER_BOOKING_TYPE_DOWNLOAD) !=0)
        {
            param_bag[*param_bag_count].type = PCDB_PARAM_TYPE_BOOKING_TYPE;
            param_bag[*param_bag_count].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
            param_bag[*param_bag_count].data.int_value = PCDB_BOOK_TYPE_DOWNLOAD;
            param_bag[*param_bag_count].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
            *param_bag_count += 1;
        }
    }while(0);

    DP_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ValidatePPSGetReqParams(DP_PPS_PLANNER_GET_REQ_PARAM req_param_val)
{
    SYSTEM_STATUS   status = DP_API_STATUS_OK;

    DP_DECLARE_FUNCTION("ValidatePPSGetReqParams");
    DP_LOG_FN_ENTRY();

    do
    {
        if((req_param_val.booking_type == DP_PPS_PLANNER_BOOKING_TYPE_UNDEF)&&
           (req_param_val.reminder_status == DP_PPS_PLANNER_REMINDER_STATUS_UNDEF)&&
           (req_param_val.recording_status == DP_PPS_PLANNER_RECORDING_STATUS_UNDEF)&&
           (req_param_val.download_status == DP_PPS_PLANNER_DOWNLOAD_STATUS_UNDEF))
        {
            DP_LOG_ERROR(("invalid request"));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }
        if((TRUE == DP_PPS_IsZapperMode())&& (req_param_val.reminder_status == DP_PPS_PLANNER_REMINDER_STATUS_UNDEF))
        {
            DP_LOG_ERROR(("invalid request for live mode"));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }
    }while(0);

    DP_LOG_FN_EXIT(status);
    return status;
}


/*send JSON response of pps planner query*/
SYSTEM_STATUS SendPPSPlannerJSONResponse(DP_PPS_USER_DATA_FOR_SEARCH *user_data, ULONG total_num_results)
{
    SYSTEM_STATUS                   status  = DP_API_STATUS_OK;
    XSTATUS                         xstatus = XSTATUS_OK;
    VWS_JSON_Context_t              json_resp = {0};
    XPROGRAM_ID                     *prog_id_list = NULL;
    XPROGRAM_ID                     *filtered_prog_id_list = NULL;
    XULONG                          retrieval_index = 0;
    XULONG                          num_result = total_num_results;
    ULONG                           loop_count = 0;
    DP_PVR_CATALOG_ITEM_DETAILS     catalog_item = {0};
    UBYTE                           *page_uri = NULL;
    UBYTE                           page_uri_length = 0;
    UBYTE                           *relative_path = NULL;
    UBYTE                           response_count = 0;
    XULONG                          frequency = 0;
    LOCATOR                         locator = {0};
    XULONG                          filtered_prog_id_count = 0;
    char                            sub_error_code[DP_PPS_MAX_ERROR_CODE_LENGTH] = {0};
    XTV_EVENT_BOOKING_OPTION        booking_option_info = {0};
    char                            genre_buf[DP_PPS_GENRE_BUFFER_LENGTH] ={0};
    MEDIA_SESSION_STATE             msp_session_state = E_SESSION_STATE_UNDEF;
    MEDIA_SESSION_SUSPEND_REASON    suspend_reason = E_SUSPEND_REASON_UNKNOWN;
    PCDB_DOWNLOAD_STATUS            downld_status = E_PCDB_DOWNLOAD_STATUS_ILLEGAL;
    PCDB_RECORD_STATUS              rec_status = E_PCDB_RECORD_STATUS_ILLEGAL;


    DP_DECLARE_FUNCTION("SendPPSPlannerJSONResponse");
    DP_LOG_FN_ENTRY();

    DP_LOG_INFO1(("user data[reqparam 0x%x|ssnhandle 0x%x|metadata 0x%x|pageinfo[start 0x%x progid 0x%x toral 0x%x]|recurrence 0x%x|recurrence res 0x%x]|num_results 0x%x",
                  user_data->request_params, user_data->ssn_handle, user_data->metadata, user_data->start_index, user_data->prog_id, user_data->total, user_data->recurrence,user_data->recurrence_res,total_num_results));

    do
    {
        /*num of results check*/
        if(total_num_results == 0)
        {
            DP_LOG_ERROR(("search has no result"));
            status = DP_API_STATUS_NO_DATA;
            break;
        }
        /*prepare list of prog ids*/
        if((prog_id_list = (XPROGRAM_ID*)DPA_Malloc(sizeof(XPROGRAM_ID)*total_num_results)) == NULL)
        {
            DP_LOG_ERROR(("No memory for prog id list"));
            status = DP_API_STATUS_NO_MEMORY;
            break;
        }
        if ((xstatus = PCDB_GetResultProgramIds(user_data->ssn_handle, retrieval_index,&num_result, prog_id_list, PCDB_CALLBACK_TYPE_CLIENT_CONTEX)) != XSTATUS_OK)
        {
            DP_LOG_ERROR(("PCDB_GetResultProgramIds faild xstatus [0x%x]", xstatus));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        if((filtered_prog_id_list = (XPROGRAM_ID*)DPA_Malloc(sizeof(XPROGRAM_ID)*num_result)) == NULL)
        {
            DP_LOG_ERROR(("No memory for prog id list for filtering"));
            status = DP_API_STATUS_NO_MEMORY;
            break;
        }

        /*TBR recurrence parsing from prog id list*/

        if(((user_data->recurrence != DP_PPS_PLANNER_RECURRENCE_UNDEF)&&
           (user_data->recurrence != DP_PPS_PLANNER_RECURRENCE_NONE) &&
           (user_data->recurrence != DP_PPS_PLANNER_RECURRENCE_SERIES) &&
           (user_data->recurrence != (DP_PPS_PLANNER_RECURRENCE_NONE | DP_PPS_PLANNER_RECURRENCE_SERIES))) ||
           (user_data->download_status != DP_PPS_PLANNER_DOWNLOAD_STATUS_UNDEF))
        {

            for(loop_count = 0; loop_count < num_result; loop_count++)
            {
                /*In case of none + TBR, series + TBR, none + series + TBR - none/series will not have any manual recording frequency*/
                memset(&booking_option_info,0,sizeof(XTV_EVENT_BOOKING_OPTION));
                locator.loc.xtv_prog_id = prog_id_list[loop_count];

                if(XSTATUS_OK == ENGAPIXtvEimGetXTVEventBookingInfo(&locator,&booking_option_info))
                {
                    /*for TBR */
                    if(booking_option_info.event_booking_type == XTV_BOOKING_TYPE_MANUAL_RECORD)
                    {
                        if(XSTATUS_OK == ENGAPIXtvEimGetManualRecordFrequency(&locator, &frequency))
                        {
                            if((frequency == MANUAL_RECORD_FREQUENCY_ONCE) && ((user_data->recurrence & DP_PPS_PLANNER_RECURRENCE_NONE) || (user_data->recurrence == DP_PPS_PLANNER_RECURRENCE_UNDEF)))
                            {
                                filtered_prog_id_list[filtered_prog_id_count] = prog_id_list[loop_count];
                                filtered_prog_id_count++;
                            }
                            else if((frequency == MANUAL_RECORD_FREQUENCY_DAILY) && (user_data->recurrence & DP_PPS_PLANNER_RECURRENCE_DAILY))
                            {
                                filtered_prog_id_list[filtered_prog_id_count] = prog_id_list[loop_count];
                                filtered_prog_id_count++;
                            }
                            else if((frequency == MANUAL_RECORD_FREQUENCY_WEEKLY) && (user_data->recurrence & DP_PPS_PLANNER_RECURRENCE_WEEKLY))
                            {
                                filtered_prog_id_list[filtered_prog_id_count] = prog_id_list[loop_count];
                                filtered_prog_id_count++;
                            }
                            else if((frequency == MANUAL_RECORD_FREQUENCY_WEEKEND) && (user_data->recurrence & DP_PPS_PLANNER_RECURRENCE_WEEKEND))
                            {
                                filtered_prog_id_list[filtered_prog_id_count] = prog_id_list[loop_count];
                                filtered_prog_id_count++;
                            }
                            else if((frequency == MANUAL_RECORD_FREQUENCY_MONDAY_TO_FRIDAY) && (user_data->recurrence & DP_PPS_PLANNER_RECURRENCE_WEEKDAY))
                            {
                                filtered_prog_id_list[filtered_prog_id_count] = prog_id_list[loop_count];
                                filtered_prog_id_count++;
                            }
                            else
                            {
                                    DP_LOG_INFO1(("non supported manual recording frequency [0x%x]", frequency));
                            }
                        }
                        else
                        {
                            DP_LOG_WARN(("ENGAPIXtvEimGetManualRecordFrequency failed ... considering this TBR of recurrence NONE"));
                            filtered_prog_id_list[filtered_prog_id_count] = prog_id_list[loop_count];
                            filtered_prog_id_count++;
                        }
                    }
                    else if(booking_option_info.event_booking_type == XTV_BOOKING_TYPE_CONTENT_DOWNLOAD)
                    {
                        if(PCDB_StartRetriveResultForProgId(user_data->ssn_handle, prog_id_list[loop_count], PCDB_CALLBACK_TYPE_CLIENT_CONTEX) == XSTATUS_OK)
                        {
                            PCDB_GetPropLong(user_data->ssn_handle,
                                            prog_id_list[loop_count],
                                            E_PCDB_PROP_PDL_SESSION_STATE,
                                            (XULONG *)&msp_session_state);

                            if(msp_session_state == E_SESSION_STATE_SUSPENDED)
                            {
                                PCDB_GetPropLong(user_data->ssn_handle,
                                                prog_id_list[loop_count],
                                                E_PCDB_PROP_PDL_SUSPENSION_REASON,
                                                (XULONG *)&suspend_reason);

                                /*paused assets are considered as booked asset*/
                                if(suspend_reason == E_SUSPEND_REASON_STOPPED_BY_USER)
                                {
                                    if(user_data->download_status & DP_PPS_PLANNER_DOWNLOAD_STATUS_BOOKED)
                                    {
                                        filtered_prog_id_list[filtered_prog_id_count] = prog_id_list[loop_count];
                                        filtered_prog_id_count++;
                                    }
                                }
                                else if(user_data->download_status & DP_PPS_PLANNER_DOWNLOAD_STATUS_SUSPENDED)
                                {
                                    filtered_prog_id_list[filtered_prog_id_count] = prog_id_list[loop_count];
                                    filtered_prog_id_count++;
                                }
                            }
                            else
                            {
                                PCDB_GetPropLong(user_data->ssn_handle,
                                    prog_id_list[loop_count],
                                    E_PCDB_PROP_PDL_DOWNLOAD_STATUS,
                                    (XULONG *)&downld_status);

                                if(!(((downld_status == E_SESSION_STATE_ACTIVE) || (downld_status == E_PCDB_DOWNLOAD_STATUS_SUSPENDED)) && (user_data->download_status == DP_PPS_PLANNER_DOWNLOAD_STATUS_SUSPENDED)))
                                {
                                    filtered_prog_id_list[filtered_prog_id_count] = prog_id_list[loop_count];
                                    filtered_prog_id_count++;
                                }
                            }

                            PCDB_StopRetriveResultForProgId(user_data->ssn_handle,prog_id_list[loop_count],PCDB_CALLBACK_TYPE_CLIENT_CONTEX);
                        }
                        else
                        {
                            DP_LOG_ERROR(("PCDB_StartRetriveResultForProgId failed"));
                            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                            break;
                        }
                    }
                    else /*for series and none */
                    {

                        /*Avoid adding push when the linear records are filtered*/
                        if (booking_option_info.event_booking_type == XTV_BOOKING_TYPE_XPUSH)
                        {
                           if(PCDB_StartRetriveResultForProgId(user_data->ssn_handle, prog_id_list[loop_count], PCDB_CALLBACK_TYPE_CLIENT_CONTEX) == XSTATUS_OK)
                           {
                                PCDB_GetPropLong(user_data->ssn_handle,
                                             prog_id_list[loop_count],
                                             E_PCDB_PROP_RECORD_STATUS,
                                             (XULONG *)&rec_status);
                                PCDB_StopRetriveResultForProgId(user_data->ssn_handle,prog_id_list[loop_count],PCDB_CALLBACK_TYPE_CLIENT_CONTEX);
                            }
                            if(((user_data->booking_type & DP_PPS_PLANNER_BOOKING_TYPE_PUSH)!= 0) && (rec_status == E_PCDB_RECORD_STATUS_ENDED))
                            {
                                filtered_prog_id_list[filtered_prog_id_count] = prog_id_list[loop_count];
                                filtered_prog_id_count++;
                            }
                        }
                        else if (booking_option_info.event_booking_type == XTV_BOOKING_TYPE_SCHEDULE_RECORD)
                        {
                            if((user_data->booking_type & DP_PPS_PLANNER_BOOKING_TYPE_RECORDING)!= 0)
                            {
                                filtered_prog_id_list[filtered_prog_id_count] = prog_id_list[loop_count];
                                filtered_prog_id_count++;
                            }
                        }
                        else /*Add other records as provided by database*/
                        {
                           if(user_data->booking_type != DP_PPS_PLANNER_BOOKING_TYPE_PUSH)
                           {
                               filtered_prog_id_list[filtered_prog_id_count] = prog_id_list[loop_count];
                               filtered_prog_id_count++;
                           }
                        }

                    }
                }
                else
                {
                    DP_LOG_ERROR(("ENGAPIXtvEimGetXTVEventBookingInfo failed"));
                    status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                    break;
                }
            }
            /*update prog_id_list and num_result*/
            if (status == DP_API_STATUS_OK)
            {
                num_result = filtered_prog_id_count;
                DPA_Free(prog_id_list);
                prog_id_list = filtered_prog_id_list;
                filtered_prog_id_list = NULL;
            }
            else
            {
                DPA_Free(filtered_prog_id_list);
                filtered_prog_id_list = NULL;
                break;
            }
        }
        else if(((user_data->booking_type & DP_PPS_PLANNER_BOOKING_TYPE_PUSH) != 0) || \
                ((user_data->booking_type & DP_PPS_PLANNER_BOOKING_TYPE_RECORDING)!= 0) || \
                ((user_data->booking_type & DP_PPS_PLANNER_BOOKING_TYPE_REMIND)!= 0))
        {

            for(loop_count = 0; loop_count < num_result; loop_count++)
            {
                memset(&booking_option_info,0,sizeof(XTV_EVENT_BOOKING_OPTION));
                locator.loc.xtv_prog_id = prog_id_list[loop_count];

                if(XSTATUS_OK == ENGAPIXtvEimGetXTVEventBookingInfo(&locator,&booking_option_info))
                {
                    /*Avoid adding push when the linear records are filtered*/

                    if (booking_option_info.event_booking_type == XTV_BOOKING_TYPE_XPUSH)
                    {
                        if(PCDB_StartRetriveResultForProgId(user_data->ssn_handle, prog_id_list[loop_count], PCDB_CALLBACK_TYPE_CLIENT_CONTEX) == XSTATUS_OK)
                        {
                            PCDB_GetPropLong(user_data->ssn_handle,
                                         prog_id_list[loop_count],
                                         E_PCDB_PROP_RECORD_STATUS,
                                         (XULONG *)&rec_status);
                            PCDB_StopRetriveResultForProgId(user_data->ssn_handle,prog_id_list[loop_count],PCDB_CALLBACK_TYPE_CLIENT_CONTEX);
                        }
                        if(((user_data->booking_type & DP_PPS_PLANNER_BOOKING_TYPE_PUSH)!= 0) && (rec_status == E_PCDB_RECORD_STATUS_ENDED))
                        {
                            filtered_prog_id_list[filtered_prog_id_count] = prog_id_list[loop_count];
                            filtered_prog_id_count++;
                        }
                    }
                    else if (booking_option_info.event_booking_type == XTV_BOOKING_TYPE_SCHEDULE_RECORD)
                    {
                        if((user_data->booking_type & DP_PPS_PLANNER_BOOKING_TYPE_RECORDING)!= 0)
                        {
                            filtered_prog_id_list[filtered_prog_id_count] = prog_id_list[loop_count];
                            filtered_prog_id_count++;
                        }
                    }
                    else /*Add other records as provided by database*/
                    {
                        if(user_data->booking_type != DP_PPS_PLANNER_BOOKING_TYPE_PUSH)
                        {
                            filtered_prog_id_list[filtered_prog_id_count] = prog_id_list[loop_count];
                            filtered_prog_id_count++;
                        }

                    }
                }
                else
                {
                    DP_LOG_ERROR(("ENGAPIXtvEimGetXTVEventBookingInfo failed"));
                    status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                    break;
                }
            }

            if (status == DP_API_STATUS_OK)
            {
                num_result = filtered_prog_id_count;
                DPA_Free(prog_id_list);
                prog_id_list = filtered_prog_id_list;
                filtered_prog_id_list = NULL;
            }
            else
            {
                DPA_Free(filtered_prog_id_list);
                filtered_prog_id_list = NULL;
                break;
            }

        }
        /*num of results check after preparing prog id list*/
        if(num_result == 0)
        {
            DP_LOG_ERROR(("search has no result"));
            status = DP_API_STATUS_NO_DATA;
            break;
        }
        /*validate paged request - start index*/
        if((user_data->start_index != 0) && ((user_data->start_index < dp_legacy_generic_config.default_pps_res_count) || (user_data->start_index > (num_result - 1))))
        {
            DP_LOG_ERROR(("Invalid paged request param start"));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }
        /*validate paged request - prog id and total*/
        if((user_data->prog_id != 0) && (user_data->total != 0))
        {
            if((user_data->prog_id != prog_id_list[user_data->start_index]) || (user_data->total != num_result) )
            {
                DP_LOG_ERROR(("Invalid paged request param locator or total"));
                status = DP_API_STATUS_INVALID_PARAMETER;
                break;
            }
        }
        /*no of items in current response*/
        response_count = (((user_data->start_index + dp_legacy_generic_config.default_pps_res_count) <= num_result)?dp_legacy_generic_config.default_pps_res_count:(num_result - user_data->start_index));
        /* create context for JSON response  */
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Init(&json_resp))) {
            DP_LOG_ERROR(("VWS_JSON_Context_Init failed status [0x%x]", status));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        /* Initialise the response */
        json_resp.respCb   = user_data->request_params->response_callback;
        json_resp.userData = user_data->request_params->user_data;

        /* start JSON object or  start array */
        if(num_result > dp_legacy_generic_config.default_pps_res_count)
        {
            (void)VWS_JSON_StartObject(&json_resp);

            page_uri_length = ( user_data->request_params->path_length +
                                user_data->request_params->query_length +
                                sizeof(DP_PPS_CONTENT_RESULT_FIELD_PAGE_URI_START) +
                                sizeof(DP_PPS_CONTENT_RESULT_FIELD_PAGE_URI_TOTAL) +
                                sizeof(DP_PPS_CONTENT_RESULT_FIELD_PAGE_URI_LOCATOR) +
                                MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN
                              );
            if((page_uri = (UBYTE*)DPA_Malloc(page_uri_length)) == NULL)
            {
                DP_LOG_ERROR(("No memory for page uri"));
                status = DP_API_STATUS_NO_MEMORY;
                break;
            }

            if((relative_path = (UBYTE*)DPA_Malloc(user_data->request_params->path_length)) == NULL)
            {
                DP_LOG_ERROR(("No memory for relative path"));
                status = DP_API_STATUS_NO_MEMORY;
                DPA_Free(page_uri);
                page_uri =  NULL;
                break;
            }
            memset(relative_path,0,user_data->request_params->path_length);

            sscanf((char *)user_data->request_params->path,DP_PPS_CONTENT_RESULT_GET_PATH_VALUE,relative_path);

            /*to exclude page parametrs from path for paged request*/
            if(user_data->prog_id != 0)
            {
                  *((UBYTE*)strstr((char*)relative_path,DP_PPS_CONTENT_RESULT_FIELD_PAGE_URI_START) - 1) = 0;
            }
            /*previous page uri - 1st page will not include this uri*/
            if(user_data->start_index != 0)
            {
                memset(page_uri,0,page_uri_length);
                if(user_data->request_params->query_length)
                {
                    snprintf((char*)page_uri,page_uri_length,"%s/%s%lu%s%lu%s%lu?%s",
                        relative_path,
                        DP_PPS_CONTENT_RESULT_FIELD_PAGE_URI_START,(user_data->start_index - dp_legacy_generic_config.default_pps_res_count),
                        DP_PPS_CONTENT_RESULT_FIELD_PAGE_URI_TOTAL, num_result,
                        DP_PPS_CONTENT_RESULT_FIELD_PAGE_URI_LOCATOR,prog_id_list[user_data->start_index - dp_legacy_generic_config.default_pps_res_count],
                        user_data->request_params->query);
                }
                else
                {
                    snprintf((char*)page_uri,page_uri_length,"%s/%s%lu%s%lu%s%lu",
                        relative_path,
                        DP_PPS_CONTENT_RESULT_FIELD_PAGE_URI_START,(user_data->start_index - dp_legacy_generic_config.default_pps_res_count),
                        DP_PPS_CONTENT_RESULT_FIELD_PAGE_URI_TOTAL, num_result,
                        DP_PPS_CONTENT_RESULT_FIELD_PAGE_URI_LOCATOR,prog_id_list[user_data->start_index - dp_legacy_generic_config.default_pps_res_count]
                        );
                }

                (void)VWS_JSON_AddItem(&json_resp, DP_PPS_CONTENT_RESULT_FIELD_PREVIOUS_PAGE);
                (void)VWS_JSON_AddString(&json_resp, (char*)page_uri);
            }
            /*next page uri - last page will not include this uri*/
            if((user_data->start_index + response_count) != num_result)
            {
                memset(page_uri,0,page_uri_length);
                if(user_data->request_params->query_length)
                {
                    snprintf((char*)page_uri,page_uri_length,"%s/%s%lu%s%lu%s%lu?%s",
                        relative_path,
                        DP_PPS_CONTENT_RESULT_FIELD_PAGE_URI_START,(user_data->start_index + dp_legacy_generic_config.default_pps_res_count),
                        DP_PPS_CONTENT_RESULT_FIELD_PAGE_URI_TOTAL,num_result,
                        DP_PPS_CONTENT_RESULT_FIELD_PAGE_URI_LOCATOR,prog_id_list[user_data->start_index + dp_legacy_generic_config.default_pps_res_count],
                        user_data->request_params->query);
                }
                else
                {
                    snprintf((char*)page_uri,page_uri_length,"%s/%s%lu%s%lu%s%lu",
                        relative_path,
                        DP_PPS_CONTENT_RESULT_FIELD_PAGE_URI_START,(user_data->start_index + dp_legacy_generic_config.default_pps_res_count),
                        DP_PPS_CONTENT_RESULT_FIELD_PAGE_URI_TOTAL,num_result,
                        DP_PPS_CONTENT_RESULT_FIELD_PAGE_URI_LOCATOR,prog_id_list[user_data->start_index + dp_legacy_generic_config.default_pps_res_count]
                        );
                }

                (void)VWS_JSON_AddItem(&json_resp, DP_PPS_CONTENT_RESULT_FIELD_NEXT_PAGE);
                (void)VWS_JSON_AddString(&json_resp, (char*)page_uri);
            }

            DPA_Free(page_uri);
            page_uri =  NULL;
            DPA_Free(relative_path);
            relative_path = NULL;

            (void)VWS_JSON_AddItem(&json_resp, DP_PPS_CONTENT_RESULT_FIELD_START);
            (void)VWS_JSON_AddUint32(&json_resp, user_data->start_index);

            (void)VWS_JSON_AddItem(&json_resp, DP_PPS_CONTENT_RESULT_FIELD_COUNT);
            (void)VWS_JSON_AddUint32(&json_resp, response_count);

            (void)VWS_JSON_AddItem(&json_resp, DP_PPS_CONTENT_RESULT_FIELD_TOTAL);
            (void)VWS_JSON_AddUint32(&json_resp, num_result);

            (void)VWS_JSON_AddItem(&json_resp, DP_PPS_CONTENT_RESULT_FIELD_BODY);
        }

        (void)VWS_JSON_StartArray(&json_resp);

        /*get prog info for each prog id*/
        for(loop_count = user_data->start_index; loop_count < user_data->start_index + response_count; loop_count++)
        {
            memset(&catalog_item,0,sizeof(DP_PVR_CATALOG_ITEM_DETAILS));

            if(SYSTEM_STATUS_IS_OK(GetLocatedCatalogItemInfo(prog_id_list[loop_count], &catalog_item, user_data->ssn_handle)))
            {
                (void) VWS_JSON_AddDelimiter(&json_resp);
                (void)VWS_JSON_StartObject(&json_resp);

                /*uri for PVR Instance*/
                if(catalog_item.uri[0] != 0)
                {
                    (void)VWS_JSON_AddItem(&json_resp, DP_PPS_CONTENT_RESULT_FIELD_URI);
                    (void)VWS_JSON_AddString(&json_resp, (char*)catalog_item.uri);
                }
                /*type of recurrence*/
                if(catalog_item.recurrence[0] != 0)
                {
                    (void)VWS_JSON_AddItem(&json_resp, DP_PPS_CONTENT_RESULT_FIELD_RECURRENCE);
                    (void)VWS_JSON_AddString(&json_resp, (char*)catalog_item.recurrence);
                }
                /*series ID - series ID*/
                if(catalog_item.series_id[0] != 0)
                {
                    (void)VWS_JSON_AddItem(&json_resp, DP_PPS_CONTENT_RESULT_FIELD_SERIESID);
                    (void)VWS_JSON_AddString(&json_resp, (char*)catalog_item.series_id);
                }
                /*keep - keep flag for content in disk*/
                if(catalog_item.event_type != DP_PVR_BOOKING_TYPE_REMIND)
                {
                    (void)VWS_JSON_AddItem(&json_resp, DP_PPS_CONTENT_RESULT_FIELD_KEEP);
                    if(catalog_item.keep)
                    {
                        (void)VWS_JSON_AddBool(&json_resp, true);
                    }
                    else
                    {
                        (void)VWS_JSON_AddBool(&json_resp, false);
                    }
                }
                /*content details*/
                if(((user_data->recurrence_res) || (user_data->metadata))&&
                    ((catalog_item.event_type == DP_PVR_BOOKING_TYPE_REMIND) || (catalog_item.event_type == DP_PVR_BOOKING_TYPE_DOWNLOAD) ||
                    ((catalog_item.event_type == DP_PVR_BOOKING_TYPE_RECORD) && (catalog_item.booking_strategy != DP_PVR_BOOKING_STRATEGY_TIME))))  /*content details not valid for TBR*/
                {
                    (void)VWS_JSON_AddItem(&json_resp, DP_PPS_CONTENT_RESULT_FIELD_DETAILS);
                    (void)VWS_JSON_StartObject(&json_resp);
                    if(catalog_item.content.synopsis[0] != 0)
                    {
                        (void)VWS_Format_String_Property_To_JSON(&json_resp, DP_PPS_CONTENT_RESULT_FIELD_SYNOPSIS,(char*)catalog_item.content.synopsis);
                    }
                    /* EVENT PARENTAL RATING */
                    (void)VWS_JSON_AddItem(&json_resp, DP_PPS_CONTENT_RESULT_FIELD_PARENTALRATING);
                    (void)VWS_JSON_StartObject(&json_resp);
                    {
                        (void)VWS_JSON_AddItem(&json_resp, DP_PPS_CONTENT_RESULT_FIELD_PARENTALRATING_SCHEME);
                        (void)VWS_JSON_AddString(&json_resp, DP_PPS_CONTENT_RESULT_FIELD_PARENTALRATING_SCHEME_VALUE);
                        (void)VWS_JSON_AddItem(&json_resp, DP_PPS_CONTENT_RESULT_FIELD_PARENTALRATING_RATING);
                        (void)VWS_JSON_AddUint32(&json_resp, catalog_item.content.rating);
                    }
                    (void)VWS_JSON_EndObject(&json_resp);
                    /*event genre*/
                    (void)VWS_JSON_AddItem(&json_resp, DP_PPS_PLANNER_STR_GENRE);
                    (void)VWS_JSON_StartArray(&json_resp);
                    snprintf(genre_buf, DP_PPS_GENRE_BUFFER_LENGTH, "%01x~%01x", catalog_item.content.genre, catalog_item.content.sub_genre);
                    (void)VWS_JSON_AddString(&json_resp, genre_buf);
                    (void)VWS_JSON_EndArray(&json_resp);
                    (void)VWS_JSON_EndObject(&json_resp);
                }
                if(user_data->recurrence_res == FALSE)
                {
                    /*title - title of the event*/
                    if(catalog_item.title[0] != 0)
                    {
                        (void)VWS_Format_String_Property_To_JSON(&json_resp, DP_PPS_CONTENT_RESULT_FIELD_TITLE,(char*)catalog_item.title);
                    }
                    /*type - LINEAR-RECORDING, REMINDER, PDL, RECURRENCE*/
                    if(catalog_item.type[0] != 0)
                    {
                        (void)VWS_JSON_AddItem(&json_resp, DP_PPS_CONTENT_RESULT_FIELD_TYPE);
                        (void)VWS_JSON_AddString(&json_resp, (char*)catalog_item.type);
                    }
                    /*state - BOOKED, RECORDING, RECORDED, DOWNLOADING, DOWNLOADED, FAILED, DELETED, EXPIRED, ACTIVE*/
                    if(catalog_item.state[0] != 0)
                    {
                        (void)VWS_JSON_AddItem(&json_resp, DP_PPS_CONTENT_RESULT_FIELD_STATE);
                        (void)VWS_JSON_AddString(&json_resp, (char*)catalog_item.state);
                    }
                    /*booking type - EVENT/TIME*/
                    if(catalog_item.booking_type[0] != 0)
                    {
                        (void)VWS_JSON_AddItem(&json_resp, DP_PPS_CONTENT_RESULT_FIELD_BOOKING_TYPE);
                        (void)VWS_JSON_AddString(&json_resp, (char*)catalog_item.booking_type);
                    }
                    /*created time - YYYY-MM-DDThh:mm:ssZ*/
                    if(catalog_item.time_created != 0)
                    {
                        (void)VWS_Format_PPS_TIMEDATE_To_JSON(&json_resp,DP_PPS_CONTENT_RESULT_FIELD_CREATED,catalog_item.time_created);
                    }
                    /*last modified time - YYYY-MM-DDThh:mm:ssZ*/
                    if(catalog_item.time_lastmodified != 0)
                    {
                        (void)VWS_Format_PPS_TIMEDATE_To_JSON(&json_resp,DP_PPS_CONTENT_RESULT_FIELD_LASTMODIFIED,catalog_item.time_lastmodified);
                    }
                    /*booking start time - YYYY-MM-DDThh:mm:ssZ*/
                    if(catalog_item.booking_start_time != 0)
                    {
                        (void)VWS_Format_PPS_TIMEDATE_To_JSON(&json_resp,DP_PPS_CONTENT_RESULT_FIELD_BOOKING_START_TIME,catalog_item.booking_start_time);
                    }
                    /*start time - YYYY-MM-DDThh:mm:ssZ*/
                    if(catalog_item.start_time != 0)
                    {
                        (void)VWS_Format_PPS_TIMEDATE_To_JSON(&json_resp,DP_PPS_CONTENT_RESULT_FIELD_START_TIME,catalog_item.start_time);
                    }
                    /*boking duration - hh:mm:ss*/
                    if(catalog_item.booking_duration != 0)
                    {
                        (void)VWS_Format_PPS_Duration_To_JSON(&json_resp,DP_PPS_CONTENT_RESULT_FIELD_BOOKING_DURATION,catalog_item.booking_duration);
                    }
                    /*duration - hh:mm:ss*/
                    if(catalog_item.duration != 0)
                    {
                        (void)VWS_Format_PPS_Duration_To_JSON(&json_resp,DP_PPS_CONTENT_RESULT_FIELD_DURATION,catalog_item.duration);
                    }
                    /*contentId - not valid for HDD content */
                    /*channelID of catalog item */
                    if(catalog_item.channel_id[0] != 0)
                    {
                        (void)VWS_JSON_AddItem(&json_resp, DP_PPS_CONTENT_RESULT_FIELD_CHANNELID);
                        (void)VWS_JSON_AddString(&json_resp, (char*)catalog_item.channel_id);
                    }
                    /*scheduleInstance of catalog item*/
                    if(catalog_item.scheduleInstance[0] != 0)
                    {
                        (void)VWS_JSON_AddItem(&json_resp, DP_PPS_CONTENT_RESULT_FIELD_SCHEDULEINSTANCE);
                        (void)VWS_JSON_AddString(&json_resp, (char*)catalog_item.scheduleInstance);
                    }
                    /*channel info*/
                    if((user_data->metadata) && ((catalog_item.event_type == DP_PVR_BOOKING_TYPE_REMIND) || (catalog_item.event_type == DP_PVR_BOOKING_TYPE_RECORD)))
                    {
                        (void)VWS_JSON_AddItem(&json_resp, DP_PPS_CONTENT_RESULT_FIELD_CHANNEL);
                        (void)VWS_JSON_StartObject(&json_resp);
                        if(catalog_item.channel.locator[0] != 0)
                        {
                            (void)VWS_JSON_AddItem(&json_resp, DP_PPS_CONTENT_RESULT_FIELD_LOCATOR);
                            (void)VWS_JSON_AddString(&json_resp, (char*)catalog_item.channel.locator);
                        }
                        if(catalog_item.channel.logical_channel_no != 0)
                        {
                            (void)VWS_JSON_AddItem(&json_resp, DP_PPS_CONTENT_RESULT_FIELD_CHANNEL_NUMBER);
                            (void)VWS_JSON_AddUint32(&json_resp, catalog_item.channel.logical_channel_no);
                        }
                        if(catalog_item.channel.channel_name[0] != 0)
                        {
                            (void)VWS_JSON_AddItem(&json_resp, DP_PPS_CONTENT_RESULT_FIELD_CHANNEL_NAME);
                            (void)VWS_JSON_AddString(&json_resp, (char*)catalog_item.channel.channel_name);
                        }
                        if(catalog_item.channel.channel_type[0] != 0)
                        {
                            (void)VWS_JSON_AddItem(&json_resp, DP_PPS_CONTENT_RESULT_FIELD_TYPE);
                            (void)VWS_JSON_AddString(&json_resp, (char*)catalog_item.channel.channel_type);
                        }
                        (void)VWS_JSON_EndObject(&json_resp);
                    }
                    /*playable - enough content for PDL playback*/
                    if(catalog_item.event_type == DP_PVR_BOOKING_TYPE_DOWNLOAD)
                    {
                        (void)VWS_JSON_AddItem(&json_resp, DP_PPS_CONTENT_RESULT_FIELD_PLAYABLE);
                        if(catalog_item.playable)
                        {
                            (void)VWS_JSON_AddBool(&json_resp, true);
                        }
                        else
                        {
                            (void)VWS_JSON_AddBool(&json_resp, false);
                        }
                    }
                    /*size on disk - in bytes*/
                    if(catalog_item.size_on_disk != 0)
                    {
                        (void)VWS_JSON_AddItem(&json_resp, DP_PPS_CONTENT_RESULT_FIELD_SIZE_ON_DISK);
                        (void)VWS_JSON_AddUint32(&json_resp, catalog_item.size_on_disk);
                    }
                    /*error - failure reason*/
                    if(catalog_item.error[0] != 0)
                    {
                        (void)VWS_JSON_AddItem(&json_resp, DP_PPS_CONTENT_RESULT_FIELD_ERROR);
                        (void)VWS_JSON_AddString(&json_resp, (char*)catalog_item.error);
                    }
                    /*viewed object*/
                    if(catalog_item.last_viewed_position != 0)
                    {
                        (void)VWS_JSON_AddItem(&json_resp, DP_PPS_CONTENT_RESULT_FIELD_VIEWED);
                        (void)VWS_JSON_StartObject(&json_resp);
                        (void)VWS_Format_PPS_Duration_To_JSON(&json_resp,DP_PPS_CONTENT_RESULT_FIELD_LAST_POSITION,catalog_item.last_viewed_position);
                        (void)VWS_JSON_EndObject(&json_resp);
                    }
                }

                (void)VWS_JSON_EndObject(&json_resp);
            }
        }

        /* End JSON array,object */
        (void)VWS_JSON_EndArray(&json_resp);
        if(num_result > dp_legacy_generic_config.default_pps_res_count)
        {
            (void)VWS_JSON_EndObject(&json_resp);
        }

        /* Terminate the JSON response context */
        (void)VWS_JSON_Context_Term(&json_resp);

    }while(0);

    if(status == DP_API_STATUS_NO_DATA)
    {
        user_data->request_params->response_callback(user_data->request_params->user_data, HTTP_CODE_SUCCESS, 0,
            "text/plain; charset=utf-8", true, NULL, NULL, 0, false);
        status = DP_API_STATUS_OK;
    }
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DP_PPS_ComposeJsonError(user_data->request_params, status, sub_error_code);
    }

    /*free prog id list,release req param and search ssn*/
    PCDB_CloseSearch(user_data->ssn_handle);
    DP_PPS_Session_Release(user_data->ssn_handle);
    if(user_data)
    {
        VWS_free(user_data->request_params);
        user_data->request_params = NULL;
        DPA_Free(user_data);
        user_data = NULL;
    }
    if(prog_id_list)
    {
        DPA_Free(prog_id_list);
        prog_id_list = NULL;
    }

    DP_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS PPSValidateAndGetLongParam(const UBYTE *param_value, USHORT param_value_length, ULONG *return_param)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT count = 0;

    if (param_value == NULL || param_value_length > DP_PPS_MAX_LONG_PARAM_VALUE_LENGTH)
    {
        status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        for(count = 0; count<param_value_length; count++ )
        {
            if (!IS_INT(param_value[count]))
            {
                status = DP_API_STATUS_NOT_OK;
                break;
            }
        }
    }

    if (status == DP_API_STATUS_OK)
    {
        if (sscanf((const char*)param_value, "%lu",return_param) != 1)
        {
            status = DP_API_STATUS_NOT_OK;
        }
    }

    return status;
}


