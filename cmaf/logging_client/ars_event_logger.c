/*****************************************************************************
*  Copyright (c) 2020  : SYNAMEDIA
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Task/Module Name    :  Logger Client
*  File Name           :  ars_event_logger.c
*  Author              :  Prashanth Rajashekar
*  Originated          :  08/06/2020
*
*  Description         :  This is responsible for registering the ARS callback.
*                      :
******************************************************************************/
#include <stdint.h>
#include <string.h>

#include "middleware_headers.h"

/* CMCF Includes */
#include "system_common.h"

/* ARS includes */
#include "ars_api.h"
#include "ars_init.h"

#include "logger_dbus_init.h"
#include "event_logger.h"

#include "logger_debug.h"

#define MAX_SIZE_OF_DAI_LOGGER_MSG    (256)

static ARS_API_CLIENT_HANDLE f_ARS_client_handle = ARS_API_INVALID_HANDLE;

static SYSTEM_STATUS ARSEventNotificationCallback(
                                         ARS_API_NOTIFICATION_PAYLOAD *payload);

STATUS ARSEventLoggerInit(void)
{
    LOGGER_ENTRY_DBG();

    ARS_API_STATUS arsApiStatus = ARS_API_STATUS_NOT_OK;
    STATUS status =  OK;

    arsApiStatus =
               ARS_API_RegisterClient((char *) "dai_logger", &f_ARS_client_handle);

    if (ARS_API_STATUS_OK == arsApiStatus)
    {
        arsApiStatus |=
            ARS_API_RegisterNotificationListener(f_ARS_client_handle,
                                                 ARSEventNotificationCallback);
    }

    if (ARS_API_STATUS_OK != arsApiStatus)
    {
        LOGGER_ERROR_DBG(("Init FAILED"));
        status = NOT_OK;
    }

    LOGGER_EXIT_DBG();
    return status;
}

static void ARSLoggerSuccessSA(ARS_SUCCESS_SA_REPORT_ASSET_INFO *success_sa_info)
{
    char *msg = NULL;

    LOGGER_ENTRY_DBG();

    msg = (char *)APIMalloc(MAX_SIZE_OF_DAI_LOGGER_MSG);

    if(!msg)
    {
        LOGGER_FATAL_DBG(("Allocation Failed for MSG "));
    }
    else
    {
        memset_s(msg, MAX_SIZE_OF_DAI_LOGGER_MSG, 0, MAX_SIZE_OF_DAI_LOGGER_MSG);

        snprintf((char *)msg, MAX_SIZE_OF_DAI_LOGGER_MSG,
                      "%s%u%s%u%s%u%s%u%s%u", "#serviceKey=", success_sa_info->service_key,
                      "#availId=", success_sa_info->avail_id, "#campaignId=", success_sa_info->campaign_id,
                      "#contentInstanceId=", success_sa_info->content_instance_id, "#timeOffset=", success_sa_info->time_offset);

        NotifyDAILoggingEvent("DAI_REPORTING", "SUCCESS_SUBSTITUTION_ASSET", INFO, msg);
    }
    LOGGER_EXIT_DBG();
}


static void ARSLoggerFailedSA(ARS_FAILED_SA_REPORT_ASSET_INFO *failed_sa_info)
{
    char *msg = NULL;

    LOGGER_ENTRY_DBG();

    msg = (char *)APIMalloc(MAX_SIZE_OF_DAI_LOGGER_MSG);

    if(!msg)
    {
        LOGGER_FATAL_DBG(("Allocation Failed for MSG "));
    }
    else
    {
        memset_s(msg, MAX_SIZE_OF_DAI_LOGGER_MSG, 0, MAX_SIZE_OF_DAI_LOGGER_MSG);

        snprintf((char *)msg, MAX_SIZE_OF_DAI_LOGGER_MSG,
                      "%s%u%s%u%s%u%s%u", "#serviceKey=", failed_sa_info->service_key,
                      "#availId=", failed_sa_info->avail_id, "#failureReason=", failed_sa_info->failure_reason,
                      "#timeOffset=", failed_sa_info->time_offset);

        NotifyDAILoggingEvent("DAI_REPORTING", "FAILED_SUBSTITUTION_ASSET", INFO, msg);
    }
    LOGGER_EXIT_DBG();
}



/* Callback function to get ars notification */
static SYSTEM_STATUS ARSEventNotificationCallback(
                                    _in_ ARS_API_NOTIFICATION_PAYLOAD *payload)
{
    ARS_SUCCESS_SA_REPORT_ASSET_INFO success_sa_payload = {0};
    ARS_FAILED_SA_REPORT_ASSET_INFO failed_sa_payload = {0};

    LOGGER_ENTRY_DBG();

    if (payload == NULL)
    {
        LOGGER_FATAL_DBG(("Payload is NULL"));
        return (SYSTEM_STATUS_NOT_OK);
    }

    switch (payload->type)
    {
        case ARS_API_NOTIFICATION_TYPE_SUCCESS_SA:
            LOGGER_DBG(("ARS_API_NOTIFICATION_TYPE_SUCCESS_SA"));
            success_sa_payload = payload->payload.success_sa_info;
            ARSLoggerSuccessSA(&success_sa_payload);
            break;

        case ARS_API_NOTIFICATION_TYPE_FAILED_SA:
            LOGGER_DBG(("ARS_API_NOTIFICATION_TYPE_FAILED_SA"));
            failed_sa_payload = payload->payload.failed_sa_info;
            ARSLoggerFailedSA(&failed_sa_payload);
            break;

        default:
            LOGGER_DBG(("Unknown Notification type"));
            break;
    }

    LOGGER_EXIT_DBG();
    return (SYSTEM_STATUS_OK);
}

void ARSEventLoggerDeInit(void)
{
    LOGGER_ENTRY_DBG();

    ARS_API_STATUS arsApiStatus = ARS_API_STATUS_NOT_OK;

    arsApiStatus = ARS_API_UnRegisterClient(f_ARS_client_handle);
    if (ARS_API_STATUS_OK != arsApiStatus)
    {
        LOGGER_ERROR_DBG(("ARS_API_UnRegisterClient failed " \
                                        "arsApiStatus[0x%x] \n", arsApiStatus));
    }
    else
    {
        LOGGER_DBG(("ARS_API_UnRegisterClient SUCCESS \n"));
    }

    LOGGER_EXIT_DBG();
}


