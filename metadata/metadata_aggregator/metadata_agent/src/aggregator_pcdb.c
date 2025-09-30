/*
   Copyright (c) NDS Limited Now part of Cisco: 2013

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

/*
@brief :- implementation of PCDB agent to perform search and retreive results
@Author :- Madhusudhan N
*/

/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e760 -e726*/

#include <string.h>
#include "aggregator_pcdb_device.h"
#include "aggregator_pcdb.h"
#include "aggregator_pcdb_data_util.h"
#include "aggregator_memory_helper.h"
#include "aggregator_debug.h"
#include "aggregator_task.h"
#include "aggregator_pcdb_wrap.h"
#include "pcdbif.h"

#include "ma_db_api.h"
#include "ma_db_write_api.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726*/

#define DEFAULT_CRITERIA_PARAM_BAG_COUNT  (3u)  /* TBD: 8 is required for specific filters */

extern MAG_HANDLE_DEV_ENTRY_MODE f_notification_callback;

void HandleEvSearchResponse(uint32_t event_id, void *payload);
static void DestroySearchSession(PCDB_DATA_RESPONSE *data_util_instance);
MAG_STATUS CreateDefaultSearchCriteria(PCDB_DATA_RESPONSE *data_util_instance);
void DestroyDefaultSearchCriteria(PCDB_DATA_RESPONSE *data_util_instance);
MAG_STATUS StartSearch(PCDB_DATA_RESPONSE *data_util_instance);
MAG_STATUS StartLocalAggregation(AGGR_PCDB_DEVICE *device);
MAG_STATUS FreePCDBSessionInfo(AGGR_PCDB_DEVICE *device);
XSTATUS Mag_Pcdb_Notify_Update_Cb(PCDB_SESSION_HANDLE session_handle,
                           PCDB_NOTIFY_EVENT event,
                           PCDB_CLIENT_USER_DATA user_data);
XSTATUS Mag_Pcdb_Search_Status_Notify(PCDB_SESSION_HANDLE session_handle,
                                   PCDB_SEARCH_STATUS search_status,
                                   XULONG num_results,
                                   PCDB_CLIENT_USER_DATA user_data);
XSTATUS Mag_Pcdb_Stop_Search_Notify(PCDB_SESSION_HANDLE session_handle,
                                 PCDB_SEARCH_STATUS search_status,
                                 PCDB_CLIENT_USER_DATA user_data);
/*
 * Function callback need to register with PCDB to get a
 * callback to Create a Session
 */

XSTATUS Mag_Pcdb_DB_Status_Notify(PCDB_DB_STATUS db_status);


XSTATUS Mag_Pcdb_Notify_Update_Cb(PCDB_SESSION_HANDLE session_handle,
                           PCDB_NOTIFY_EVENT event,
                           PCDB_CLIENT_USER_DATA user_data)
{
   /* Not handling updates currently so simply return */
    return XSTATUS_OK;
}

XSTATUS Mag_Pcdb_Search_Status_Notify(PCDB_SESSION_HANDLE session_handle,
                                   PCDB_SEARCH_STATUS search_status,
                                   XULONG num_results,
                                   PCDB_CLIENT_USER_DATA user_data)
{
    MAG_PAYLOAD_SEARCH_STATUS *payload;
    MAG_MESSAGE msg;

    MAG_FN_ENTRY();
    MAG_LOG_PARAMS(("session_handle = %lu, search_status = %lu, num_results = %lu, user_data = %x",
                    session_handle, search_status, num_results, user_data));

    memset(&msg, 0, sizeof(msg));

    payload = (MAG_PAYLOAD_SEARCH_STATUS *)AggregatorMgrAllocMemory(sizeof(*payload));
    if(NULL != payload)
    {
        memset(payload, 0, sizeof(*payload));
        payload->session_handle = session_handle;
        payload->search_status = search_status;
        payload->num_results = num_results;
        payload->user_data = user_data;

        msg.event = MAG_EV_PCDB_SEARCH_RESP;
        msg.handler = HandleEvSearchResponse;
        msg.msg_size = sizeof(msg);
        msg.payload = payload;

        if(Mag_Execute_Async(&msg) != MAG_STATUS_OK)
        {
            MAG_LOG_ERROR(("Failed to post MAG_EV_PCDB_SEARCH_RESP event "));
            AggregatorMgrFreeMemory(payload);
        }
    }

    return XSTATUS_OK;
}

XSTATUS Mag_Pcdb_Stop_Search_Notify(PCDB_SESSION_HANDLE session_handle,
                                 PCDB_SEARCH_STATUS search_status,
                                 PCDB_CLIENT_USER_DATA user_data)
{
    /* Nothing to handle here so return OK */
    return XSTATUS_OK;
}

XSTATUS Mag_Pcdb_DB_Status_Notify(PCDB_DB_STATUS db_status)
{
    XSTATUS             pcdb_status     = XSTATUS_OK;

    MAG_FN_ENTRY();

    MAG_LOG_PARAMS(("db_status is 0x%X", db_status));

    switch(db_status)
    {
        /* Create a Session with PCDB gives status as POPULATED_PVR_DB */
        case PCDB_DB_STATUS_POPULATED_PVR_DB:
        {
            if(f_notification_callback)
            {
                (*f_notification_callback)((void*)db_status);
            }
        }
        break;

        /* TODO:Reset the PCDB Session handle to INVALID_HANDLE */
        default:
        {
        }
        break;
     }

    return (pcdb_status);
}



void initPCDBCallbacks(AGGR_PCDB_DEVICE *device)
{
    device->client_info.pCb_notify_search_stat = Mag_Pcdb_Search_Status_Notify;
    device->client_info.pCb_notify_search_stop = Mag_Pcdb_Stop_Search_Notify;
    device->client_info.pCb_notify_update      = Mag_Pcdb_Notify_Update_Cb;
    device->client_info.pCb_notify_db_status   = Mag_Pcdb_DB_Status_Notify;
}

void HandleEvSearchResponse(uint32_t event_id, void *payload)
{
    MAG_PAYLOAD_SEARCH_STATUS *resp_payload = (MAG_PAYLOAD_SEARCH_STATUS *)payload;
    PCDB_DATA_RESPONSE *data_util_instance = (PCDB_DATA_RESPONSE *)resp_payload->user_data;
    MAG_ULONG no_of_objs_to_write = 0;

    MAG_DECLARE_FN();
    MAG_LOG_INFO(("resp_payload->search_status = %lu", resp_payload->search_status));

    switch(resp_payload->search_status)
    {
        case PCDB_SEARCH_STATUS_INITIATED:
        {
            data_util_instance->num_of_search_results = 0;   /* initialized */
        }
        break;

        case PCDB_SEARCH_STATUS_COMPLETED:
        case PCDB_SEARCH_STATUS_PARTIAL:
        {
            data_util_instance->search_status = resp_payload->search_status;
            data_util_instance->num_of_search_results = resp_payload->num_results;

            /* If there were some results retreived then write to database */
            if(data_util_instance->num_of_search_results > 0)
            {
                data_util_instance->retrieval_factor = MAX_NO_OF_OBJS_TO_WRITE_AT_ONCE;
                data_util_instance->retrieval_offset = 0;
                no_of_objs_to_write = data_util_instance->num_of_search_results;

                if(data_util_instance->num_of_search_results > MAX_NO_OF_OBJS_TO_WRITE_AT_ONCE)
                {
                    no_of_objs_to_write = MAX_NO_OF_OBJS_TO_WRITE_AT_ONCE;
                }

                MAG_LOG_INFO(("No. of objects retreived is %lu",
                              data_util_instance->num_of_search_results));

                MAG_LOG_INFO(("Writing %lu objects to database" ,
                              no_of_objs_to_write));

                if(MA_DB_Write((DATA_UTIL_RESPONSE *)data_util_instance, no_of_objs_to_write) == MA_DB_STATUS_OK)
                {
                    data_util_instance->num_of_objects_written+=no_of_objs_to_write;
                }
                else
                {
                    MAG_LOG_ERROR(("MA_DB_Write failed !!!"));
                }
            }
            else
            {
                SetAggregationStatus(false);
            }
        }
        break;

        case PCDB_SEARCH_STATUS_INTERRUPTED:
        case PCDB_SEARCH_STATUS_FAILED:
        {
            data_util_instance->search_status = resp_payload->search_status;
            DestroySearchSession(data_util_instance);

            SetAggregationStatus(false);
        }
        break;

        case PCDB_SEARCH_STATUS_CLOSED:
        break;

        default:
        break;
    }

    AggregatorMgrFreeMemory(payload);
    return;
}

static MAG_STATUS CreateSearchSession(PCDB_CLIENT_HANDLE client_handle,
                                      PCDB_DATA_RESPONSE *data_util_instance)
{
    MAG_STATUS ret_status = MAG_STATUS_OK;
    XSTATUS pcdb_status;

    MAG_DECLARE_FN();
    /*create a pcdb Search Session*/
    pcdb_status = PCDB_CreateSession(client_handle,
                                     &(data_util_instance->session_handle));

    if(XSTATUS_OK != pcdb_status)
    {
        ret_status = MAG_STATUS_ERR;
        MAG_LOG_ERROR(("PCDB_CreateSession failed status = %u",pcdb_status));
    }
    else
    {
        MAG_LOG_INFO(("Session created successfully session_handle = %lu",
                      data_util_instance->session_handle));
    }

    MAG_FN_EXIT(ret_status);
    return ret_status;
}

static void DestroySearchSession(PCDB_DATA_RESPONSE *data_util_instance)
{
    if(data_util_instance->session_handle != PCDB_INVALID_SESSION_HANDLE)
    {
        PCDB_CloseSearch(data_util_instance->session_handle);
        PCDB_ReleaseSession(data_util_instance->session_handle);
        data_util_instance->session_handle = PCDB_INVALID_SESSION_HANDLE;
    }
}


static void PrepareDefaultSearchCriteriaParamBag(PCDB_PARAMETER_BAG_PARAMETER *param_bag_list)
{
    param_bag_list[0].type = PCDB_PARAM_TYPE_OPEN_PARANTHESIS;

    param_bag_list[1].type = PCDB_PARAM_TYPE_PROGRAM_ID;
    param_bag_list[1].mOperator = PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO;
    param_bag_list[1].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
    param_bag_list[1].data.int_value = (XULONG)0;

    param_bag_list[2].type = PCDB_PARAM_TYPE_CLOSE_PARANTHESIS;
    param_bag_list[2].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;

#if 0
    param_bag_list[0].type = PCDB_PARAM_TYPE_OPEN_PARANTHESIS;

    param_bag_list[1].type = PCDB_PARAM_TYPE_BOOKING_TYPE;
    param_bag_list[1].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
    param_bag_list[1].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_AND;
    param_bag_list[1].data.int_value = (XULONG)PCDB_BOOK_TYPE_REMINDER;


    param_bag_list[2].type = PCDB_PARAM_TYPE_REMINDER_STATUS;
    param_bag_list[2].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
    param_bag_list[2].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
    param_bag_list[2].data.int_value = (XULONG)E_PCDB_REMINDER_STATUS_TO_REMIND;

    param_bag_list[3].type = PCDB_PARAM_TYPE_CLOSE_PARANTHESIS;
    param_bag_list[3].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_OR;

    param_bag_list[4].type = PCDB_PARAM_TYPE_OPEN_PARANTHESIS;

    param_bag_list[5].type = PCDB_PARAM_TYPE_BOOKING_TYPE;
    param_bag_list[5].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
    param_bag_list[5].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_AND;
    param_bag_list[5].data.int_value = (XULONG)PCDB_BOOK_TYPE_RECORDING;


    param_bag_list[6].type = PCDB_PARAM_TYPE_RECORD_STATUS;
    param_bag_list[6].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
    param_bag_list[6].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
    param_bag_list[6].data.int_value = (XULONG)E_PCDB_RECORD_STATUS_TO_RECORD;

    param_bag_list[7].type = PCDB_PARAM_TYPE_CLOSE_PARANTHESIS;
    param_bag_list[7].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_OR;

    param_bag_list[8].type = PCDB_PARAM_TYPE_OPEN_PARANTHESIS;

    param_bag_list[9].type = PCDB_PARAM_TYPE_BOOKING_TYPE;
    param_bag_list[9].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
    param_bag_list[9].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_AND;
    param_bag_list[9].data.int_value = (XULONG)PCDB_BOOK_TYPE_RECORDING;

    param_bag_list[10].type = PCDB_PARAM_TYPE_RECORD_STATUS;
    param_bag_list[10].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
    param_bag_list[10].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
    param_bag_list[10].data.int_value = (XULONG)E_PCDB_RECORD_STATUS_ENDED;

    param_bag_list[11].type = PCDB_PARAM_TYPE_CLOSE_PARANTHESIS;
    param_bag_list[11].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
#endif
}

MAG_STATUS CreateDefaultSearchCriteria(PCDB_DATA_RESPONSE *data_util_instance)
{
    MAG_STATUS ret_status = MAG_STATUS_ERR;
    PCDB_PARAMETER_BAG_PARAMETER *param_bag_list = NULL;

    MAG_DECLARE_FN();

    init_pcdb_search_params(&data_util_instance->p_searchParam);

    /* Currently setting the search criteria to filter only booked events */

    param_bag_list = (PCDB_PARAMETER_BAG_PARAMETER *)AggregatorMgrAllocMemory(
                                    (sizeof(PCDB_PARAMETER_BAG_PARAMETER) *
                                     DEFAULT_CRITERIA_PARAM_BAG_COUNT));

    if(NULL != param_bag_list)
    {
        PrepareDefaultSearchCriteriaParamBag(param_bag_list);
        data_util_instance->p_searchParam.pParam_bag = param_bag_list;
        data_util_instance->p_searchParam.num_of_params = DEFAULT_CRITERIA_PARAM_BAG_COUNT;
        ret_status = MAG_STATUS_OK;
    }
    else
    {
        MAG_LOG_ERROR(("Failed to allocate memory !!!"));
    }

    MAG_FN_EXIT(ret_status);

    return ret_status;
}

void DestroyDefaultSearchCriteria(PCDB_DATA_RESPONSE *data_util_instance)
{
    if(NULL != data_util_instance->p_searchParam.pParam_bag)
    {
        AggregatorMgrFreeMemory((void *)data_util_instance->p_searchParam.pParam_bag);
        data_util_instance->p_searchParam.pParam_bag = NULL;
    }
}

MAG_STATUS StartSearch(PCDB_DATA_RESPONSE *data_util_instance)
{
    XSTATUS pcdb_status;
    MAG_STATUS ret_status = MAG_STATUS_ERR;

    MAG_DECLARE_FN();
    MAG_LOG_INFO(("PCDB session handle = %lu", data_util_instance->session_handle));

    pcdb_status = PCDB_StartSearch (data_util_instance->session_handle,
                               &data_util_instance->p_searchParam,
                               (PCDB_CLIENT_USER_DATA)data_util_instance);

    if(pcdb_status == XSTATUS_OK)
    {
        ret_status = MAG_STATUS_OK;
    }
    else
    {
        MAG_LOG_ERROR(("PCDB_StartSearch failed with status = %u",pcdb_status));
    }

    MAG_FN_EXIT(ret_status);
    return ret_status;
}

MAG_STATUS StartLocalAggregation(AGGR_PCDB_DEVICE *device)
{
    MAG_STATUS status;
    PCDB_DATA_RESPONSE *data_util_instance = &device->response_info;

    MAG_DECLARE_FN();

    load_pcdb_data_util_with_handlers(data_util_instance);

    do
    {
        status = CreateSearchSession(device->client_handle, data_util_instance);
        if(status != MAG_STATUS_OK)
        {
            MAG_LOG_ERROR(("CreateSearchSession failed "));
            break;
        }

        status = CreateDefaultSearchCriteria(data_util_instance);
        if(status != MAG_STATUS_OK)
        {
            MAG_LOG_ERROR(("CreateDefaultSearchCriteria failed "));
            DestroySearchSession(data_util_instance);
            break;
        }

        status = StartSearch(data_util_instance);
        if(status != MAG_STATUS_OK)
        {
            MAG_LOG_ERROR(("StartSearch failed "));
            DestroyDefaultSearchCriteria(data_util_instance);
            DestroySearchSession(data_util_instance);
            break;
        }

        status = MAG_STATUS_OK;
    }while(0);

    return status;
}

MAG_STATUS ContinueLocalAggregation(AGGR_PCDB_DEVICE *device)
{
    MAG_STATUS status = MAG_STATUS_OK;
    PCDB_DATA_RESPONSE *data_util_instance = &device->response_info;
    MAG_ULONG no_of_objs_to_write = 0;

    MAG_FN_ENTRY();

    no_of_objs_to_write = GetRemainingObjCount(data_util_instance);

    MAG_LOG_INFO(("no_of_objs_to_write = %lu",no_of_objs_to_write ));

    if(no_of_objs_to_write)
    {
        data_util_instance->retrieval_offset++;

        if(no_of_objs_to_write > MAX_NO_OF_OBJS_TO_WRITE_AT_ONCE)
            no_of_objs_to_write = MAX_NO_OF_OBJS_TO_WRITE_AT_ONCE;

        MAG_LOG_INFO(("Writing %lu objects to database" , no_of_objs_to_write));

        if(MA_DB_Write((DATA_UTIL_RESPONSE *)data_util_instance,
                        no_of_objs_to_write) == MA_DB_STATUS_OK)
        {
            data_util_instance->num_of_objects_written+=no_of_objs_to_write;
        }
        else
        {
            MAG_LOG_ERROR(("MA_DB_Write failed !!!"));
            status= MAG_STATUS_ERR;
        }
    }
    else
    {
        MAG_LOG_ERROR(("No more objects to write !!!"));
        status= MAG_STATUS_ERR;
    }

    return status;
}

MAG_STATUS FreePCDBSessionInfo(AGGR_PCDB_DEVICE *device)
{
    PCDB_DATA_RESPONSE *data_util_instance = &device->response_info;

    DestroyDefaultSearchCriteria(data_util_instance);
    DestroySearchSession(data_util_instance);

    return MAG_STATUS_OK;
}

