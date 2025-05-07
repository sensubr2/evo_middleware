/*
 * Copyright (c) Synamedia Limited 2021
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * provision_task.c
 * ============================
 *
 * @Author - Anto Pradiph
 * @Created date - 04-03-2021
 *
 * @brief This file contains event handling of Provision module
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "type.h"
#include "apitype.h"
#include "apixdbg.h"
#include "apicagen.h"
#include "apihash.h"
#include "netutils.h"
#include "ucos.h"
#include "coredbg.h"

#include "system_common.h"
#include "systemitc_api.h"
#include "systemconfig.h"
#include "systemalarm.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "memman.h"

/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

#include "xprov_helper.h"

#include "provision_api.h"
#include "provision_init.h"
#include "provision_platform.h"
#include "provision_http.h"
#include "provision_task.h"


#define NUM_OF_MILLI_SECONDS_PER_TICK           (10)
#define MAX_NUM_OTT_APPS         (6)
/******* Declaration of static APIs ******/
static void MapHTTPRespCodeToProvErrorCode(PL_HTTP_SESSION_INFO* http_resp_pld, uint32_t* prov_error_code, uint32_t* recoverable, uint8_t* platform_error);
static void ProvReqEventHandler(void *payload);
static void GetStatusEventHandler(void *payload);
static void XprovAsyncRespHandler(void * payload);
static void XprovAsyncRespTimeoutEventHandler(void *payload);
static void TimerCB(SYSTEMALARM_ALARM_HANDLE handle, uintptr_t user_data_handle);
static void CreateProvisionHandle(PROVISION_HANDLE *handle);
static void GetProvisionInfoIndexFromHandle(PROVISION_HANDLE prov_handle, uint32_t *index_ptr);
static void GetProvisionInfoFromHandle(PROVISION_HANDLE prov_handle,PROVISIONING_INFO **prov_info_ptr);
static void GetHandleFromProvisionName(uint8_t* provisioning_name, PROVISION_HANDLE* prov_handle);
static void InitializeProvisionInfo(uint8_t *provisioning_name, PROVISION_HANDLE *prov_handle);
static void StartTimer(PROVISION_HANDLE prov_handle, TIMER_TYPE timer_type);
static void HttpRespHandler(void * payload);
static void ProvisionInfoInit(void);
static void InitiateGetProvisionStatus(void);
static void HandleNWStatusIPRequired(void *payload);
static void CleanupAndRestartReqHandler(void *payload);
static void CleanupAndRestart(PROVISIONING_INFO * prov_info_ptr);
static PROVISION_STATUS RetryGetDRM(PROVISIONING_INFO * prov_info_ptr);
static PROVISION_STATUS RetryReportProvStatToSrvr(PROVISIONING_INFO * prov_info_ptr);
static PROVISION_STATUS HandleRecoverableErr(PROVISIONING_INFO* prov_info_ptr);
static PROVISION_STATUS HandleReportProvStatToServerResp(PROVISIONING_INFO* prov_info_ptr, PL_HTTP_SESSION_INFO* http_resp_pld, uint8_t platform_error);
static PROVISION_STATUS HandleGetDRMResp(PROVISIONING_INFO* prov_info_ptr, PL_HTTP_SESSION_INFO* http_resp_pld, uint8_t platform_error);
static void RestartProvReq(PROVISION_HANDLE prov_handle);
static void HandleNWLost(void);
static ULONG GetFreeProvisionInfoSlot(void);
static uint32_t GetRandom(uint32_t duration);
static STATUS ValidateNWStatus(void);
static BOOLEAN ValidateCallback(PROVISION_HANDLE prov_handle, TIMER_TYPE timer_type);
static STATUS ProvisionNetworkStatusCB(NU_INTERFACE_TYPE interface_type, NU_IP_STATUS new_status);
static void HandleManualProvTrigger(void *payload);
static void StartProvisioningImmediate( PROVISIONING_INFO* prov_info_ptr);
static void CancelTimer(PROVISION_HANDLE prov_handle);
static void InvalidateTimerData(PL_TIMER *timer_pld);
static void GetProvisionUpdateReqStatus(PROVISION_HANDLE prov_handle);
static void HandleProvisionUpdateNotification(PL_PROV_STATUS_CB* prov_status_pld_ptr, PROVISION_HANDLE prov_handle);
static bool CheckForActiveApps(void);
static void  ProvisionRequestHandler(PROVISION_HANDLE prov_handle);
static void HandleAppStateChange(void *payload);

#ifdef _DEBUG
static void DumpProvInfoContent(PROVISIONING_INFO* prov_info_ptr);
#endif

static PROVISION_ALARM_INFO provision_alarm_info[MAX_NO_OF_PROVISIONING_SUPPORTED] = {0};

static PROVISION_EV_HANDLER f_provision_event_handler[] =
{
    {EV_GET_STATUS,                        GetStatusEventHandler},
    {EV_PROV_TRIGGER_TIMER_EXPIRED,        ProvReqEventHandler},
    {EV_XPROV_ASYNC_RESP,                  XprovAsyncRespHandler},
    {EV_XPROV_ASYNC_RESP_TIMEOUT,          XprovAsyncRespTimeoutEventHandler},
    {EV_HTTP_ASYNC_RESP_CB,                HttpRespHandler},
    {EV_NU_NEW_IP,                         HandleNWStatusIPRequired},
    {EV_RETRY_PROVISIONING,                CleanupAndRestartReqHandler},
    {EV_NU_CARRIER_LOST,                   HandleNWLost},
    {EV_NU_MANUAL_PROV_TRIGGER,            HandleManualProvTrigger},
    {EV_NU_SET_APP_STATE,                  HandleAppStateChange},
    {EV_INVALID,                           NULL}
};

static PROVISIONING_INFO f_provision_info[MAX_NO_OF_PROVISIONING_SUPPORTED] = {0};
static PROVISION_APP_STATE f_provision_app_state[MAX_NUM_OTT_APPS] = {0};

static ULONG f_no_of_provisioning_supported = 0;
static OS_EVENT *f_provision_getstatus_sync_sem = NULL;
static BOOLEAN f_need_to_check_prov_update = FALSE;
static BOOLEAN f_provision_update_completed = FALSE;
static BOOLEAN f_provision_update_started = FALSE;
static BOOLEAN f_provision_wait_for_app_termination = FALSE;
static PROVISION_HANDLE f_provision_handle_for_update = PROVISON_HANDLE_INVALID;
static BOOLEAN f_prov_timer_need_restart = FALSE;
static BOOLEAN f_manual_prov_triggered = FALSE;



/******************************************************************************
 * @brief   Provision_PostEvent posts the event to Provison_Task
 *
 * @param   payload for the task - refer PL_PROVISION_TASK_MSG
 *
 * @return  SYSTEM_STATUS_NOT_OK on failure
 *          SYSTEM_STATUS_OK on success
 *****************************************************************************/

SYSTEM_STATUS Provision_PostEvent(PL_PROVISION_TASK_MSG *msg)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Posting msg for event:%d ", msg->event));

    if (msg != NULL)
    {
        status = SYSTEMITC_API_PostEvent(Provision_GetEventQueue(),(ULONG)msg->event,
                                     (void *)msg, sizeof(PL_PROVISION_TASK_MSG));
    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "input msg pointer is NULL "));
    }

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "status %x", status));
    return status;
}

/******************************************************************************
 * @brief   Provision_Task pends for provision
 *          events and handle the same when occurs
 *
 * @param   payload for the task (not applicable as of now)
 *
 * @return  None
 ******************************************************************************/
void Provision_Task(void *p_payload)
{
    PROVISION_EV_HANDLER *handler = f_provision_event_handler;
    PL_PROVISION_TASK_MSG msg = {EV_INVALID};
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    uintptr_t event = EV_INVALID;
    size_t read_msg_size = 0;
    UBYTE handler_idx = 0;
    ULONG eth_cb_handle = NU_INVALID_CB_HANDLE;
    ULONG wifi_cb_handle = NU_INVALID_CB_HANDLE;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));
    f_provision_getstatus_sync_sem = OSSemCreate(1);
    if(f_provision_getstatus_sync_sem == NULL)
    {
              PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "OSSemCreate FAILED  .."));
    }
    ProvisionInfoInit();

    InitiateGetProvisionStatus();

    /* Install NW status update callbacks */
    NUGetIPInterfaceStatus(NU_IF_TYPE_ETHERNET_0, ProvisionNetworkStatusCB, &eth_cb_handle);
    NUGetIPInterfaceStatus(NU_IF_TYPE_WLAN_0, ProvisionNetworkStatusCB, &wifi_cb_handle);

    /*Run the thread pending on the provision  queue*/
    for(;;)
    {
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Pending on provision  Queue"));
        /*Pend on the PROVISION queue*/
        status = SYSTEMITC_API_PendEvent(Provision_GetEventQueue(),SYSTEMITC_API_PEND_FOREVER);
        if(SYSTEM_STATUS_IS_OK(status))
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Received a msg on provision  Queue"));
            /*Initialize the msg structure before reading messages*/
            read_msg_size = sizeof(msg);
            msg.event = EV_INVALID;
            handler_idx = 0;
            /*Some event received in provision  queue. So read it*/
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                "event addr %p msg addr %p read_msg_size addr %p",&event,&msg,&read_msg_size));

            status = SYSTEMITC_API_ReadEvent(Provision_GetEventQueue(),&event,&msg,&read_msg_size);
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                            "SYSTEMITC_API_ReadEvent returned %x event %d event %lu msg->event %x",status,event,event,msg.event));
        }

        if(SYSTEM_STATUS_IS_OK(status) && VALID_PROVISION_EVENT(msg.event))
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Received msg for event:%d",event));

            while((handler[handler_idx].event != msg.event)&&(handler[handler_idx].event != EV_INVALID))
            {
                handler_idx++;
            }

            if((handler[handler_idx].event != EV_INVALID) && (handler[handler_idx].event_handler != NULL))
            {
                PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Found Handler. Calling handler..."));
                handler[handler_idx].event_handler(&msg);
            }
            else
            {
                PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "No handler found. Ignoring ..."));
            }
        }
    }
    PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                    "Control should not reach here Exiting the task ..!!"));
}


/******************************************************************************

 * @brief   Gives the random number in the range of arguments
 *
 * @param   duration - upper limit for random number - shall be less 0xFFFF
 *
 * @return  random number
 *
 *****************************************************************************/
static uint32_t GetRandom(uint32_t duration)
{
    CA_STB_IDENTITY_EX ca_stb_identity = {{0}};
    uint32_t random =0;
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT,INSRT_FILE_LINE,__FUNCTION__, "duration %d..!! ",duration));

    if ( APICaGetCaSTBIDEx(&ca_stb_identity) == GCA_OK && duration > 0)
    {
        /* To maintain same unit in config file the duration is kept in msec.
           since conversion to msec happening in following API, making it to seconds here.
        */
        duration = duration / MILLI_SECONDS_PER_SEC;
        if (HASHIG_STATUS_OK != APIGetRandTimeBasedOnSTBIDsha256HashKey(&ca_stb_identity, duration, &random))
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL,INSRT_FILE_LINE,__FUNCTION__,
                            "Failed to generate the random number...Using c random API ..!! "));
            random = (rand() % duration)*MILLI_SECONDS_PER_SEC;
        }
    }

    return random;
}

/******************************************************************************
 * @brief   Checks if network is up or not
 *
 * @param   None
 *
 * @return  OK if any of the NW interface is up, NOT_OK otherwise
 *
 *****************************************************************************/
static STATUS ValidateNWStatus(void)
{
    NU_IP_STATUS eth_ip_status = NU_IP_STATUS_UNKNOWN;
    NU_IP_STATUS wifi_ip_status = NU_IP_STATUS_UNKNOWN;
    STATUS stat = NOT_OK;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT,INSRT_FILE_LINE,__FUNCTION__, "Entry..!!"));

    stat = NUGetCurrentIPInterfaceStatus(NU_IF_TYPE_ETHERNET_0, &eth_ip_status);
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT,INSRT_FILE_LINE,__FUNCTION__, "stat %d, ethernet interface status %d..!!",stat,eth_ip_status));

    stat = NUGetCurrentIPInterfaceStatus(NU_IF_TYPE_WLAN_0, &wifi_ip_status);
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT,INSRT_FILE_LINE,__FUNCTION__, "stat %d, wifi interface status %d..!!",stat,wifi_ip_status));

    /********************************************************
    As of now wifi and ethernet have been considered
    This need to be improved to handle other interfaces also
    *********************************************************/

    if((NU_IP_EV_IPADDR_OK == eth_ip_status)||
       (NU_IP_EV_IPADDR_ACQUIRED ==eth_ip_status)||
       (NU_IP_EV_IPADDR_NEW_IP == eth_ip_status)||
       (NU_IP_EV_IPADDR_NEW_STATIC_IP == eth_ip_status)||
       (NU_IP_EV_IPADDR_RENEWED == eth_ip_status))
    {
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT,INSRT_FILE_LINE,__FUNCTION__, "ethernet interface UP..!!"));
        stat = OK;
    }
    else if((NU_IP_EV_IPADDR_OK == wifi_ip_status)||
       (NU_IP_EV_IPADDR_ACQUIRED == wifi_ip_status)||
       (NU_IP_EV_IPADDR_NEW_IP == wifi_ip_status)||
       (NU_IP_EV_IPADDR_NEW_STATIC_IP == wifi_ip_status)||
       (NU_IP_EV_IPADDR_RENEWED == wifi_ip_status))
    {
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT,INSRT_FILE_LINE,__FUNCTION__, "wifi interface UP..!!"));
        stat = OK;
    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL,INSRT_FILE_LINE,__FUNCTION__, "No NW interface ready yet..!!"));
        stat = NOT_OK;
    }


    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT,INSRT_FILE_LINE,__FUNCTION__, "Exit..!!"));
    return stat;
}

/******************************************************************************
 * @brief   Initiate Get challenge request to platform
 *          and initiates async callback monitor timer
 *
 * @param   payload passed to the handler - refer PL_PROVISION_TASK_MSG
 *
 * @return  None
 ******************************************************************************/
static void  ProvReqEventHandler(void *payload)
{
    PROVISION_HANDLE prov_handle = PROVISON_HANDLE_INVALID;
    PROVISION_STATUS status = PROVISION_STATUS_FAILED;
    PROVISIONING_INFO* provisioning_info_ptr = NULL;
    PL_PROVISION_TASK_MSG *msg_ptr = payload;
    PL_TIMER *timer_pld_ptr = NULL;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT,INSRT_FILE_LINE,__FUNCTION__, "Entry..!! "));

    if (msg_ptr != NULL)
    {
        timer_pld_ptr = (PL_TIMER*)(msg_ptr->event_pld.timer_pld);

        /* timer_type validation shall be removed if not mandatory */

        if ((timer_pld_ptr != NULL) &&
            (timer_pld_ptr->timer_type == TIMER_TYPE_PROVISIONING_TRIGGER))
        {
            prov_handle = timer_pld_ptr->prov_handle;
            InvalidateTimerData(timer_pld_ptr);
            ProvisionRequestHandler(prov_handle);
        }
        else
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL,INSRT_FILE_LINE,__FUNCTION__,
                            "Invalid Timer payload or wrong timer type..timer_pld_ptr %p!! ",timer_pld_ptr));
        }
    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL,INSRT_FILE_LINE,__FUNCTION__, "Invalid msg  payload ..!! "));
    }
    PROV_MGR_DBG((CORE_SEVERITY_NONE,INSRT_FILE_LINE,__FUNCTION__, "Exit..!! "));
}

/******************************************************************************
 * @brief   Initiate Get challenge request to platform
 *          and initiates async callback monitor timer
 *
 * @param   None
 *
 * @return  None
 ******************************************************************************/
static void  ProvisionRequestHandler(PROVISION_HANDLE prov_handle)
{
    PROVISION_STATUS status = PROVISION_STATUS_FAILED;
    PROVISIONING_INFO* provisioning_info_ptr = NULL;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT,INSRT_FILE_LINE,__FUNCTION__, "Entry..!! "));

    if(prov_handle != PROVISON_HANDLE_INVALID)
    {
        GetProvisionInfoFromHandle(prov_handle, &provisioning_info_ptr);

        if (provisioning_info_ptr != NULL)
        {
            /* Initialize with NOT_OK */
            provisioning_info_ptr->status = PROVISIONING_STATUS_NOT_OK;
            if (ValidateNWStatus() == OK)
            {
                /*
                ** This API can be called when timer type TIMER_TYPE_PROVISIONING_TRIGGER/TIMER_TYPE_PROVISION_RETRY
                ** is triggered.If its called when TIMER_TYPE_PROVISION_RETRY provisiong will be in Stop state
                ** else it will be in STATE_START_PROVISIONING.Also in case of Manual provisioning it will be in
                ** STATE_COMPLETE
                */
                if ((provisioning_info_ptr->state == STATE_START_PROVISIONING)||
                        (provisioning_info_ptr->state == STATE_STOPPED) ||
                        (provisioning_info_ptr->state == STATE_COMPLETE))
                {
                    /*
                    ** Check if its for update,then send new status as PROVISION_STATUS_STARTING,
                    ** and if any app is in active state, then wait for app termination
                    */
                    if((f_provision_update_started == TRUE) && (TRUE == CheckForActiveApps()))
                    {
                        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "PROVISION_STATUS_STARTING need to wait for apps "));
                        provisioning_info_ptr->status = PROVISIONING_STATUS_NOT_OK;
                        Provision_NotifyStatus(provisioning_info_ptr->provisioning_name,
                                   PROVISION_STATUS_STARTING,
                                   PROVISON_PLATFORM_ERROR_UNDEFINED);
                        f_provision_handle_for_update = prov_handle;
                        f_provision_wait_for_app_termination = TRUE;
                        return;
                    }
                    /* Request challenge string to platform if provsion was in progress*/
                    status = Provision_PlatformGetChallenge(provisioning_info_ptr->provisioning_name);

                    if (status == PROVISION_STATUS_SUCCESS)
                    {
                        provisioning_info_ptr->state = STATE_GET_CHALLENGE;
                        provisioning_info_ptr->status = PROVISIONING_STATUS_IN_PROGRESS;

                        /* Initiate the timer to monitor xprov async callback response */
                        StartTimer(prov_handle, TIMER_TYPE_XPROV_ASYNC_RESP_GET_CHLNG);
                    }
                    else
                    {
                        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL,INSRT_FILE_LINE,__FUNCTION__,
                                        "Get challenge failed ... Cleanup and restart..!! "));
                        provisioning_info_ptr->error_code = PROVISON_PLATFORM_ERROR_CODE_API_ERROR;

                        CleanupAndRestart(provisioning_info_ptr);
                    }
                }
                else if (provisioning_info_ptr->state == STATE_REPORT_STATUS_TO_SRVR)
                {
                    provisioning_info_ptr->status = PROVISIONING_STATUS_IN_PROGRESS;
                    provisioning_info_ptr->error_code = PROVISON_PLATFORM_ERROR_CODE_PENDING_FOR_SERVER_UPDATE;

                    /**** Initiate the process for sending prov stat to server ****/
                    status = Provision_GetSrvrProvPayload(provisioning_info_ptr->provisioning_name);

                    if (status == PROVISION_STATUS_FAILED)
                    {
                        provisioning_info_ptr->error_code = PROVISON_PLATFORM_ERROR_CODE_API_ERROR;

                        /***** Cleanup and make retry reporting to prov status to server after timeout *****/
                        CleanupAndRestart(provisioning_info_ptr);
                        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                                        "Prov lib returns failure for Provision_GetSrvrProvPayload..!!"));
                    }
                    else
                    {
                        StartTimer(prov_handle, TIMER_TYPE_XPROV_ASYNC_RESP_GET_SRVR_PAYLOAD);
                    }
                }
                else
                {
                    /***** Cleanup and make retry reporting to prov status to server after timeout *****/
                    CleanupAndRestart(provisioning_info_ptr);

                    PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Wrong State %d!!",provisioning_info_ptr->state));
                }
            }
            else
            {
                provisioning_info_ptr->error_code = PROVISON_NW_ERROR_CODE_GET_DRM_NO_NW;
                PROV_MGR_DBG((CORE_SEVERITY_CRITICAL,INSRT_FILE_LINE,__FUNCTION__, "NW is down..!! "));
            }
            Provision_NotifyStatus(provisioning_info_ptr->provisioning_name,
                                   provisioning_info_ptr->status,
                                   provisioning_info_ptr->error_code);
        }
        else
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL,INSRT_FILE_LINE,__FUNCTION__,
                            "Could not fetch the cached prov data for the given handle..!! "));
        }
    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL,INSRT_FILE_LINE,__FUNCTION__,
                        "handle is not valid.!! "));
    }
    if(TRUE == f_manual_prov_triggered)
    {
        f_manual_prov_triggered = FALSE;
    }
    PROV_MGR_DBG((CORE_SEVERITY_NONE,INSRT_FILE_LINE,__FUNCTION__, "Exit..!! "));
}

/******************************************************************************
 * @brief   Maps the http response code to
 *          provisioning module error code
 *
 * @param   http_resp_code - resp code given by CURL
 *          prov_error_code - o/p - Mapped error code
 *          recoverable - o/p - indicator of recovery
 *
 * @return  None
 ******************************************************************************/
static void MapHTTPRespCodeToProvErrorCode(PL_HTTP_SESSION_INFO* http_resp_pld, uint32_t* prov_error_code, uint32_t* recoverable, uint8_t* platform_error)
{
    uint32_t http_resp_code = http_resp_pld->http_resp_code;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT,INSRT_FILE_LINE,__FUNCTION__, "Entry..!! "));

    if (((http_resp_code >= XPROV_SERVER_STATUS_UNKNOWN_REQUEST_TYPE) &&
         (http_resp_code <= XPROV_SERVER_STATUS_PAYLOAD_SIZE_INVALID))||
         (http_resp_code == XPROV_SERVER_STATUS_SERVER_UNKNOWN_ERROR))
    {
        *platform_error = TRUE;
    }

    switch (http_resp_code)
    {
        case XPROV_SERVER_STATUS_OK :
                    *prov_error_code = PROVISON_PLATFORM_ERROR_OK;
                    break;

        /***** Provision server specific Errors - Non-recoverable *****/
        case XPROV_SERVER_STATUS_UNKNOWN_REQUEST_TYPE :
                    *prov_error_code = PROVISON_NW_ERROR_CODE_UNKOWN_REQUEST_TYPE_DEF;
                    break;
        case XPROV_SERVER_STATUS_UNKNOWN_MANUFACTURER_TYPE:
                    *prov_error_code = PROVISON_NW_ERROR_CODE_UNKOWN_MANUFACTURER_ID_DEF;
                    break;
        case XPROV_SERVER_STATUS_UNKNOWN_HARDWARE_ID:
                    *prov_error_code = PROVISON_NW_ERROR_CODE_UNKOWN_HARDWARE_ID_DEF;
                    break;
        case XPROV_SERVER_STATUS_UNKNOWN_CA_ID:
                    *prov_error_code = PROVISON_NW_ERROR_CODE_UNKOWN_CA_ID_DEF;
                    break;
        case XPROV_SERVER_STATUS_UNKNOWN_ETH_MAC_DEF:
                    *prov_error_code = PROVISON_NW_ERROR_CODE_UNKOWN_ETH_MAC_DEF;
                    break;
        case XPROV_SERVER_STATUS_CA_ID_DECRYPT_FAIL:
                    *prov_error_code = PROVISON_NW_ERROR_CODE_CA_ID_DECRYPT_FAIL_DEF;
                    break;
        case XPROV_SERVER_STATUS_ETH_MAC_DECRYPT_FAIL:
                    *prov_error_code = PROVISON_NW_ERROR_CODE_ETH_MAC_DECRYPT_FAIL_DEF;
                    break;
        case XPROV_SERVER_STATUS_BINARY_DECRYPT_FAIL:
                    *prov_error_code = PROVISON_NW_ERROR_CODE_DRM_BINARY_DECRYPT_FAIL_DEF;
                    break;
        case XPROV_SERVER_STATUS_DRM_INTEGRITY_FAIL:
                    *prov_error_code = PROVISON_NW_ERROR_CODE_DRM_INTEGRITY_FAIL_DEF;
                    break;
        case XPROV_SERVER_STATUS_CRC32_INVALID:
                    *prov_error_code = PROVISON_NW_ERROR_CODE_CRC32_INVALID;
                    break;
        case XPROV_SERVER_STATUS_PAYLOAD_SIZE_INVALID:
                    *prov_error_code = PROVISON_NW_ERROR_CODE_PAYLOAD_SIZE_INVALID;
                    break;
        case XPROV_SERVER_STATUS_SERVER_UNKNOWN_ERROR:
                    *prov_error_code = PROVISON_NW_ERROR_CODE_SERVER_UNKNOWN_ERROR_DEF;
                    break;

        /***** Generic server Errors - Non-recoverable *****/

        case HTTPS_BAD_REQUEST:
                    *prov_error_code = (http_resp_pld->req_type == HTTP_REQ_TYPE_GET_DRM)?
                        PROVISON_NW_ERROR_CODE_GET_DRM_BAD_REQUEST:PROVISON_NW_ERROR_CODE_SET_PROV_STAT_BAD_REQUEST;
                    break;
        case HTTPS_BAD_FORBIDDEN:
                    *prov_error_code = (http_resp_pld->req_type == HTTP_REQ_TYPE_GET_DRM)?
                        PROVISON_NW_ERROR_CODE_GET_DRM_FORBIDDEN:PROVISON_NW_ERROR_CODE_SET_PROV_STAT_FORBIDDEN;;
                    break;
        case HTTPS_ERROR_NOT_FOUND:
                    *prov_error_code = (http_resp_pld->req_type == HTTP_REQ_TYPE_GET_DRM)?
                        PROVISON_NW_ERROR_CODE_GET_DRM_ERROR_NOT_FOUND:PROVISON_NW_ERROR_CODE_SET_PROV_STAT_ERROR_NOT_FOUND;;;
                    break;

        /***** Generic server Errors - Recoverable *****/

        case HTTPS_INTERNAL_SERVER_ERROR:
                    *prov_error_code = (http_resp_pld->req_type == HTTP_REQ_TYPE_GET_DRM)?
                        PROVISON_NW_ERROR_CODE_GET_DRM_INTERNAL_SERVER_ERROR:PROVISON_NW_ERROR_CODE_SET_PROV_STAT_INTERNAL_SERVER_ERROR;;;;
                    *recoverable = TRUE;
                    break;
        case HTTPS_BAD_GATEWAY:
                    *prov_error_code = (http_resp_pld->req_type == HTTP_REQ_TYPE_GET_DRM)?
                        PROVISON_NW_ERROR_CODE_GET_DRM_BAD_GATEWAY:PROVISON_NW_ERROR_CODE_SET_PROV_STAT_BAD_GATEWAY;;
                    *recoverable = TRUE;
                    break;
        case HTTPS_SERVICE_UNAVAILABLE:
                    *prov_error_code = (http_resp_pld->req_type == HTTP_REQ_TYPE_GET_DRM)?
                        PROVISON_NW_ERROR_CODE_GET_DRM_SERVICE_UNAVAILABLE:PROVISON_NW_ERROR_CODE_SET_PROV_STAT_SERVICE_UNAVAILABLE;;
                    *recoverable = TRUE;
                    break;
        case HTTPS_ERROR_TIMEOUT:
            *prov_error_code = (http_resp_pld->req_type == HTTP_REQ_TYPE_GET_DRM)?
                PROVISON_NW_ERROR_CODE_GET_DRM_TIMEDOUT:PROVISON_NW_ERROR_CODE_SET_PROV_STAT_TIMEDOUT;;
            *recoverable = TRUE;
            break;
        case HTTPS_COULD_NOT_CONNECT:
            *prov_error_code = (http_resp_pld->req_type == HTTP_REQ_TYPE_GET_DRM)?
                PROVISON_NW_ERROR_CODE_GET_DRM_COULD_NOT_CONNECT:PROVISON_NW_ERROR_CODE_SET_PROV_STAT_COULD_NOT_CONNECT;;
            *recoverable = TRUE;
            break;

        default:
            *prov_error_code = (http_resp_pld->req_type == HTTP_REQ_TYPE_GET_DRM)?
                PROVISON_NW_ERROR_CODE_GET_DRM_ERROR_NOT_FOUND:PROVISON_NW_ERROR_CODE_SET_PROV_STAT_ERROR_NOT_FOUND;
                    break;
    }

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT,INSRT_FILE_LINE,__FUNCTION__, "prov_error_code %d..!! ",*prov_error_code));
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT,INSRT_FILE_LINE,__FUNCTION__, "recoverable %d..!! ",*recoverable));

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT,INSRT_FILE_LINE,__FUNCTION__, "Exit..!! "));
}

/******************************************************************************
 * @brief   Reset the state to STOPPED.
 *          Clears challenge string or blob string and
 *          Restart the timer for provisioning from beginning
 *
 * @param   prov_info_ptr - pointer to the provision info
 *
 * @return  None
 ******************************************************************************/
static void CleanupAndRestart(PROVISIONING_INFO * prov_info_ptr)
{
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Entry..!!"));
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"provision state %d..!!",prov_info_ptr->state));

    if ((prov_info_ptr->state < STATE_REPORT_STATUS_TO_SRVR) ||
        (prov_info_ptr->interim_prov_status ==  PROVISIONING_STATUS_NOT_OK))
    {
        prov_info_ptr->state = STATE_STOPPED;

        prov_info_ptr->challenge_size = 0;
        prov_info_ptr->get_drm_retry_count = 0;
        if (EOK != memset_s(prov_info_ptr->challenge, XPROV_CHALLENGE_STRING_LENGTH_MAX, 0, XPROV_CHALLENGE_STRING_LENGTH_MAX))
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Failed to reset the challenge payload..!!"));
        }
    }
    else
    {
        /***********************************************************************
                No need to start provisioning from beginning
                Re-initiating reporting of prov status to server is enough
        /***********************************************************************/
        prov_info_ptr->blob_pld_size = 0;
        prov_info_ptr->get_drm_retry_count = 0;
        if (EOK != memset_s(prov_info_ptr->set_blob_status_pld, XPROV_BLOB_STATUS_STRING_LENGTH_MAX, 0, XPROV_BLOB_STATUS_STRING_LENGTH_MAX))
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Failed to reset the set blob status payload..!!"));
        }
    }

    StartTimer(prov_info_ptr->prov_handle, TIMER_TYPE_PROVISION_RETRY);

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Exit..!!"));
}

/******************************************************************************
 * @brief   Sends the http request to fetch DRM
 *
 * @param   prov_info_ptr - pointer to the provision info
 *
 * @return  None
 ******************************************************************************/
static PROVISION_STATUS RetryGetDRM(PROVISIONING_INFO * prov_info_ptr)
{
    PROVISION_STATUS status = PROVISION_STATUS_FAILED;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Entry..!!"));

    status = Provision_HttpSendReq(prov_info_ptr->challenge,
                                   prov_info_ptr->challenge_size,
                                   HTTP_REQ_TYPE_GET_DRM,
                                   prov_info_ptr->prov_handle);

    if (status != PROVISION_STATUS_SUCCESS)
    {
        prov_info_ptr->error_code = PROVISON_NW_ERROR_CODE_SYSTEM_ERROR;
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                        "Failed to send the GET DRM request to HTTP server, Cleanup and restart..!!"));

        CleanupAndRestart(prov_info_ptr);
    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                        "Sent req to server with the challenge..!!"));
    }

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Exit..!!"));
    return status;
}

/******************************************************************************
 * @brief   Sends the HTTP request to report the prov status to server
 *
 * @param   prov_info_ptr - pointer to the provision info
 *
 * @return  None
 ******************************************************************************/
static PROVISION_STATUS RetryReportProvStatToSrvr(PROVISIONING_INFO * prov_info_ptr)
{
    PROVISION_STATUS status = PROVISION_STATUS_FAILED;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Entry..!!"));

    status = Provision_HttpSendReq(prov_info_ptr->set_blob_status_pld,
                                   prov_info_ptr->blob_pld_size,
                                   HTTP_REQ_TYPE_REPORT_PROV_STATUS,
                                   prov_info_ptr->prov_handle);

    if (status != PROVISION_STATUS_SUCCESS)
    {
        prov_info_ptr->error_code = PROVISON_NW_ERROR_CODE_SYSTEM_ERROR;

        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                        "Failed to send the reporting of prov stat to server, cleanup and re-start ..!!"));

        CleanupAndRestart(prov_info_ptr);
    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                        "Sent req to server wit hthe challenge..!!"));
    }

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Exit..!!"));
    return status;
}

/******************************************************************************
 * @brief   Decides whether to retry or cleanup and restart from beginning and
 *          takes corresponding action
 *
 * @param   prov_info_ptr - pointer to the provision info
 *
 * @return  None
 ******************************************************************************/
static PROVISION_STATUS HandleRecoverableErr(PROVISIONING_INFO* prov_info_ptr)
{
    PROVISION_CONFIG * prov_config = NULL;
    PROVISION_STATUS status = PROVISION_STATUS_FAILED;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT,INSRT_FILE_LINE,__FUNCTION__, "Entry..!! "));

    prov_config = Provision_GetConfigutation();
    if (prov_config != NULL)
    {
        if ((prov_info_ptr->state == STATE_GET_DRM) ||
            (prov_info_ptr->state == STATE_GET_DRM_RETRY))
        {
            if (prov_info_ptr->get_drm_retry_count++ <
                               prov_config->get_drm_retry_count_max)
            {
                prov_info_ptr->state = STATE_GET_DRM_RETRY;
                status = RetryGetDRM(prov_info_ptr);
            }
            else
            {
                prov_info_ptr->status = PROVISIONING_STATUS_NOT_OK;

                PROV_MGR_DBG((CORE_SEVERITY_CRITICAL,INSRT_FILE_LINE,__FUNCTION__,
                              "Max retry count reached for getting DRM from server, Clean up and restart...!!"));
                CleanupAndRestart(prov_info_ptr);
            }
        }
        if ((prov_info_ptr->state == STATE_REPORT_STATUS_TO_SRVR) ||
             (prov_info_ptr->state == STATE_REPORT_STATUS_TO_SRVR_RETRY))
        {
            if (prov_info_ptr->prov_stat_to_srvr_retry_count++ <
                               prov_config->prov_stat_to_srvr_retry_count_max)
            {
                prov_info_ptr->state = STATE_REPORT_STATUS_TO_SRVR_RETRY;
                status = RetryReportProvStatToSrvr(prov_info_ptr);
            }
            else
            {
                prov_info_ptr->status = PROVISIONING_STATUS_NOT_OK;

                CleanupAndRestart(prov_info_ptr);
                PROV_MGR_DBG((CORE_SEVERITY_CRITICAL,INSRT_FILE_LINE,__FUNCTION__,
                              "Max retry count reached for updating server with the prov status, Clean up and restart...!!"));
            }
        }
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT,INSRT_FILE_LINE,__FUNCTION__, "Exit..!! "));
    return status;
}

/******************************************************************************
 * @brief   Passes the HTTP resp code got in 'Report Prov stat to Server' request
 *          to platform through set srv prov stat platform API
 *
 * @param   prov_info_ptr - pointer to the provision info
 *          http_resp_pld - pointer to the http resp payload
 *
 * @return  None
 ******************************************************************************/
static PROVISION_STATUS HandleReportProvStatToServerResp(PROVISIONING_INFO* prov_info_ptr, PL_HTTP_SESSION_INFO* http_resp_pld, uint8_t platform_error)
{
    PROVISION_STATUS status = PROVISION_STATUS_FAILED;
    uint32_t http_resp_code = http_resp_pld->http_resp_code;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT,INSRT_FILE_LINE,__FUNCTION__, "Entry..!! "));

    /* Got response from HTPP for SET PROV_STATUS_TO_SRVR
    Initiate setting the SRV PROV STATUS with platform */

    status = Provision_SetSrvrProvStatus(prov_info_ptr->provisioning_name, http_resp_code);

    if (status != PROVISION_STATUS_FAILED)
    {
        /* Initiate the timer to monitor xprov async callback response */

        prov_info_ptr->state =  STATE_SET_SRVR_PROV_STATUS;
        StartTimer(http_resp_pld->prov_handle, TIMER_TYPE_XPROV_ASYNC_RESP_SET_SRVR_PROV_STATUS);
    }
    else
    {
        if (platform_error == FALSE)
        {
            prov_info_ptr->error_code = PROVISON_PLATFORM_ERROR_CODE_API_ERROR;
        }

        prov_info_ptr->status = PROVISIONING_STATUS_NOT_OK;

        CleanupAndRestart(prov_info_ptr);

        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL,INSRT_FILE_LINE,__FUNCTION__,
                        "Failed to set the server prov status with platform..!! "));
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT,INSRT_FILE_LINE,__FUNCTION__, "Exit..!! "));
    return status;
}

/******************************************************************************
 * @brief   Passes the resp buffer got in Get DRM request
 *          to platform through set blob platform API
 *
 * @param   prov_info_ptr - pointer to the provision info
 *          http_resp_pld - pointer to the http resp payload
 *          platform_error - indicator of platform error during earlier platform API calls
 *
 * @return  None
 ******************************************************************************/
static PROVISION_STATUS HandleGetDRMResp(PROVISIONING_INFO* prov_info_ptr, PL_HTTP_SESSION_INFO* http_resp_pld, uint8_t platform_error)
{
    PROVISION_STATUS status = PROVISION_STATUS_FAILED;
    uint8_t* set_blob_pld = NULL;
    uint32_t set_blobl_pld_size = 0;
    uint32_t http_resp_code = http_resp_pld->http_resp_code;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT,INSRT_FILE_LINE,__FUNCTION__, "Entry..!! "));

    /* Got response from HTPP for GET DRM request .
    Initiate setting the blob to platform */

    prov_info_ptr->state = STATE_SET_DRM;

    if (platform_error == FALSE)
    {
        /* In success case DRM binary is updated in set_blob_pld
           In platform error case NULL pointer updated in set_blob_pld */

        set_blob_pld = http_resp_pld->resp_buffer;
        set_blobl_pld_size = http_resp_pld->buffer_size;

        /* Cache pointer to the HTTP req info so that
           it can be freed when Blob handling is done */
        prov_info_ptr->http_resp_pld = http_resp_pld;
    }

    /*This case is to handle platform error scenarios where old DRM is still valid*/
    if((platform_error == TRUE) && (prov_info_ptr->cache_status == PROVISIONING_STATUS_OK))
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL,INSRT_FILE_LINE,__FUNCTION__,
                        "Platform error detected not proceeding with setBlob !! "));
    }
    else
    {
        status = Provision_PlatformSetBlob(prov_info_ptr->provisioning_name,
                                                    set_blobl_pld_size,
                                                    http_resp_code,
                                                    set_blob_pld);
    }
    if (status != PROVISION_STATUS_FAILED)
    {
        /* Initiate the timer to monitor xprov async callback response */
        StartTimer(http_resp_pld->prov_handle, TIMER_TYPE_XPROV_ASYNC_RESP_SET_BLOB);
    }
    else
    {
        if (platform_error == FALSE)
        {
            prov_info_ptr->error_code = PROVISON_PLATFORM_ERROR_CODE_API_ERROR;
        }
        prov_info_ptr->status = PROVISIONING_STATUS_NOT_OK;

        CleanupAndRestart(prov_info_ptr);

        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL,INSRT_FILE_LINE,__FUNCTION__,
                        "Payload from HTTP callback is NULL..!! "));
    }

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT,INSRT_FILE_LINE,__FUNCTION__, "Exit..!! "));
    return status;
}

/******************************************************************************
 * @brief   Processes the response from htpp for provisioning
 *          request or the request for setting the prov status to server
 *
 * @param   payload passed from HTTP callback
 *
 * @return  None
 ******************************************************************************/
static void HttpRespHandler(void * payload)
{
    PROVISIONING_INFO* prov_info_ptr = NULL;
    PL_PROVISION_TASK_MSG* msg = payload;
    PL_HTTP_SESSION_INFO* http_resp_pld = NULL;
    uint32_t prov_error_code = 0;
    uint32_t recoverable = FALSE;
    uint8_t platform_error = FALSE;
    PROVISION_STATUS status = PROVISION_STATUS_FAILED;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT,INSRT_FILE_LINE,__FUNCTION__, "Entry..!! "));

    if (msg != NULL)
    {
        http_resp_pld = msg->event_pld.session_info_ptr;

        if (http_resp_pld != NULL)
        {
            GetProvisionInfoFromHandle(http_resp_pld->prov_handle, &prov_info_ptr);
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT,INSRT_FILE_LINE,__FUNCTION__, "prov_handle..!! ",http_resp_pld->prov_handle));

            if (prov_info_ptr != NULL)
            {
                /* HTPPRespHandler is common for 'GET_DRM and SET
                   PROV STATUS to SRVR'. Hanlde acoording to state */

                MapHTTPRespCodeToProvErrorCode(http_resp_pld, &prov_error_code, &recoverable, &platform_error);


                if (prov_error_code != PROVISON_PLATFORM_ERROR_OK)
                {
                    prov_info_ptr->error_code = prov_error_code;
                    prov_info_ptr->status = PROVISIONING_STATUS_NOT_OK;
                }

                if ((prov_error_code == PROVISON_PLATFORM_ERROR_OK)||
                    (platform_error == TRUE))
                {
                    /*  success case or platform error case handled */
                    if ((prov_info_ptr->state == STATE_GET_DRM) ||
                        (prov_info_ptr->state == STATE_GET_DRM_RETRY))
                    {
                        /*  Get DRM or retry case to be handled */
                        status = HandleGetDRMResp(prov_info_ptr, http_resp_pld, platform_error);
                    }
                    else if ((prov_info_ptr->state >= STATE_REPORT_STATUS_TO_SRVR) ||
                             (prov_info_ptr->state <= STATE_SET_SRVR_PROV_STATUS))
                    {
                        /*  Set Prov Status to Server or retry case to be handled */
                        status = HandleReportProvStatToServerResp(prov_info_ptr, http_resp_pld, platform_error);
                    }
                    else
                    {
                        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL,INSRT_FILE_LINE,__FUNCTION__, "Wrong state ...%d ",prov_info_ptr->state));
                    }
                }
                else
                {
                    if (recoverable == TRUE)
                    {
                        /* Go for retry on recoverable case */
                        status = HandleRecoverableErr(prov_info_ptr);
                    }
                    else
                    {
                        /* Can not recover by retry, cleanup and restart */
                        CleanupAndRestart(prov_info_ptr);
                        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL,INSRT_FILE_LINE,__FUNCTION__,
                                       "Unrecoverable NW failure, Cleanup and restart...!!"));
                    }
                }
                /***************************************
                       Any failure case to be notified
                       to Application
                ****************************************/
                if (status == PROVISION_STATUS_FAILED)
                {
                    Provision_NotifyStatus(prov_info_ptr->provisioning_name,
                                        prov_info_ptr->status,
                                        prov_info_ptr->error_code);
                }
            }
            else
            {
                PROV_MGR_DBG((CORE_SEVERITY_CRITICAL,INSRT_FILE_LINE,__FUNCTION__,
                               "Could not feth the cached prov data from the given handle"));
            }

            if (http_resp_pld->resp_buffer != NULL)
            {
                /* Free the memory allocated during HTTP write CB*/
                Provision_FreeMem(http_resp_pld->resp_buffer);
                http_resp_pld->resp_buffer = NULL;
            }

            /* Free the memory allocated during HTTP request*/
            Provision_FreeMem(http_resp_pld);
            http_resp_pld = NULL;
        }
        else
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL,INSRT_FILE_LINE,__FUNCTION__, "http_resp_payload is NULL"));
        }
    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL,INSRT_FILE_LINE,__FUNCTION__, "Payload from HTTP callback is NULL..!! "));
    }
    PROV_MGR_DBG((CORE_SEVERITY_NONE,INSRT_FILE_LINE,__FUNCTION__, "Exit..!! "));
}

#ifdef _DEBUG
/******************************************************************************
 * @brief   Prints the provisioning status related info
 *
 * @param   None
 *
 * @return  None
 ******************************************************************************/

void Provision_PrintProvInfo()
{
    int index=0;
    for(index=0; index<MAX_NO_OF_PROVISIONING_SUPPORTED; index++)
    {
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT,INSRT_FILE_LINE,__FUNCTION__, "provisioning_name..%s!! ",f_provision_info[index].provisioning_name));
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT,INSRT_FILE_LINE,__FUNCTION__, "state..%d!! ",f_provision_info[index].state));
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT,INSRT_FILE_LINE,__FUNCTION__, "status..%d!! ",f_provision_info[index].status));
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT,INSRT_FILE_LINE,__FUNCTION__, "error_code..%d!! ",f_provision_info[index].error_code));
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT,INSRT_FILE_LINE,__FUNCTION__, "prov_handle..%d!! ",f_provision_info[index].prov_handle));
    }
}
/******************************************************************************
 * @brief   Dumps the full provisioning info struct
 *
 * @param   None
 *
 * @return  None
 ******************************************************************************/
static DumpProvInfoContent(PROVISIONING_INFO* prov_info_ptr)
{
    if (prov_info_ptr != NULL)
    {
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT,INSRT_FILE_LINE,__FUNCTION__, "prov_handle..%d!! ",prov_info_ptr->prov_handle));
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT,INSRT_FILE_LINE,__FUNCTION__, "state..%d!! ",prov_info_ptr->state));
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT,INSRT_FILE_LINE,__FUNCTION__, "status..%d!! ",prov_info_ptr->status));
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT,INSRT_FILE_LINE,__FUNCTION__, "error_code..%X!! ",prov_info_ptr->error_code));
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT,INSRT_FILE_LINE,__FUNCTION__, "get_drm_retry_count..%d!! ",prov_info_ptr->get_drm_retry_count));
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT,INSRT_FILE_LINE,__FUNCTION__, "prov_stat_to_srvr_retry_count..%d!! ",prov_info_ptr->prov_stat_to_srvr_retry_count));
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT,INSRT_FILE_LINE,__FUNCTION__, "challenge_size..%d!! ",prov_info_ptr->challenge_size));
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT,INSRT_FILE_LINE,__FUNCTION__, "blob_pld_size..%d!! ",prov_info_ptr->blob_pld_size));
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT,INSRT_FILE_LINE,__FUNCTION__, "provisioning_name..%s!! ",prov_info_ptr->provisioning_name));
    }
}
#endif

/******************************************************************************
 * @brief   InvalidateTimerData clears timer payload
 *
 * @param   payload passed from Timer callback
 *
 * @return  None
 ******************************************************************************/
static void InvalidateTimerData(PL_TIMER *timer_pld)
{
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));

    if (timer_pld != NULL)
    {
        timer_pld->prov_handle = PROVISON_HANDLE_INVALID;
        timer_pld->timer_type = TIMER_TYPE_INVLAID;
    }

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit ..!!"));
}

/******************************************************************************
 * @brief   XprovAsyncRespTimeoutHandler handles the timer expiry
 *          of different platform callbacks
 *
 * @param   payload passed from Timer callback
 *
 * @return  None
 ******************************************************************************/
static void  XprovAsyncRespTimeoutEventHandler(void *payload)
{
    PROVISION_HANDLE prov_handle = PROVISON_HANDLE_INVALID;
    PROVISIONING_INFO* prov_info_ptr = NULL;
    PL_PROVISION_TASK_MSG* msg = payload;
    PL_TIMER *timer_pld = NULL;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));

    if (msg != NULL)
    {
        msg = (PL_PROVISION_TASK_MSG*)payload;
        timer_pld = msg->event_pld.timer_pld;

        if (timer_pld != NULL)
        {
            prov_handle = timer_pld->prov_handle;

            InvalidateTimerData(timer_pld);

            GetProvisionInfoFromHandle(prov_handle, &prov_info_ptr);

            if (prov_info_ptr != NULL)
            {
                PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "timer_type %d ..!!",timer_pld->timer_type));

                prov_info_ptr->state = STATE_STOPPED;

                CleanupAndRestart(prov_info_ptr);

                prov_info_ptr->status = PROVISIONING_STATUS_NOT_OK;
                prov_info_ptr->error_code = PROVISON_PLATFORM_ERROR_CODE_SYSTEM_ERROR;

                Provision_NotifyStatus(prov_info_ptr->provisioning_name,
                                        prov_info_ptr->status,
                                        prov_info_ptr->error_code);
            }
            else
            {
                PROV_MGR_DBG((CORE_SEVERITY_CRITICAL,INSRT_FILE_LINE,__FUNCTION__,
                                "Could not feth the cached prov data from the given handle"));
            }
        }
        else
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL,INSRT_FILE_LINE,__FUNCTION__, "Invalid Timer payload .!! "));
        }
    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL,INSRT_FILE_LINE,__FUNCTION__,
                        "Payload from ASYNC resp (platform callback) is NULL..!! "));
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit ..!!"));
}

/******************************************************************************
 * @brief   TimerCB handles the expiry of different type of timers
 *
 * @param   handle - alarm handle which was set while starting the timer
 *          user_data_handle -  user data
 *
 * @return  None
 ******************************************************************************/
static void TimerCB(SYSTEMALARM_ALARM_HANDLE handle, uintptr_t user_data_handle)
{
    PL_TIMER *timer_pld = (PL_TIMER *)user_data_handle;
    uint32_t prov_info_ind = PROVISON_INDEX_INVALID;
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    PL_PROVISION_TASK_MSG msg = {0};
    PROVISIONING_INFO* prov_info_ptr = NULL;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry"));

    if (timer_pld != NULL)
    {
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, " timer_type %d",timer_pld->timer_type));
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "timer_pld %p ",timer_pld));
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "prov_handle %d ",timer_pld->prov_handle));

        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "event %d",msg.event));

        if (timer_pld->timer_type == TIMER_TYPE_PROVISIONING_TRIGGER)
        {
            /* Provision Trigger timer expired.
               Send event to start the provisioning request.
            */
            msg.event = EV_PROV_TRIGGER_TIMER_EXPIRED;
        }
        else if ((timer_pld->timer_type == TIMER_TYPE_XPROV_ASYNC_RESP_GET_STATUS)||
                 (timer_pld->timer_type == TIMER_TYPE_XPROV_ASYNC_RESP_GET_CHLNG)||
                 (timer_pld->timer_type == TIMER_TYPE_XPROV_ASYNC_RESP_SET_BLOB)||
                 (timer_pld->timer_type == TIMER_TYPE_XPROV_ASYNC_RESP_SET_SRVR_PROV_STATUS)||
                 (timer_pld->timer_type == TIMER_TYPE_XPROV_ASYNC_RESP_GET_SRVR_PAYLOAD))
        {
            /* Async callback monitor timer expired.
               Handle the state accordingly
            */
            msg.event = EV_XPROV_ASYNC_RESP_TIMEOUT;
        }
        else if (timer_pld->timer_type == TIMER_TYPE_PROVISION_RETRY)
        {
            /* Provisioning retry  timer expired */
            msg.event = EV_RETRY_PROVISIONING;
        }
        else
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Invalid Timer type"));
            /* Invalid timer type. Move to stopped state and handle accordingly */
            GetProvisionInfoFromHandle(timer_pld->prov_handle,&prov_info_ptr);
            if (prov_info_ptr != NULL)
            {
                prov_info_ptr->state = STATE_STOPPED;
            }
        }

        if (msg.event != EV_INVALID)
        {
            msg.event_pld.timer_pld = timer_pld;

            status = Provision_PostEvent(&msg);
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                                "Failed to post provision event %x",msg.event));
            }

            GetProvisionInfoIndexFromHandle(timer_pld->prov_handle, &prov_info_ind);

            if (prov_info_ind != PROVISON_INDEX_INVALID)
            {
                /*Set the timer again for further updates*/
                provision_alarm_info[prov_info_ind].alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
                if ((timer_pld->timer_type == TIMER_TYPE_PROVISIONING_TRIGGER) || (timer_pld->timer_type == TIMER_TYPE_PROVISION_RETRY))
                {
                    provision_alarm_info[prov_info_ind].timer_pld.time_in_ticks = 0;
                }
            }
        }
    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL,INSRT_FILE_LINE,__FUNCTION__, "Invalid Timer payload .!! "));
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit"));
}

/******************************************************************************
 * @brief   GetFreeProvisionInfoSlot - allocate free provison info slot
 *
 * @param   None
 *
 * @return  PROVISION INFO INDEX
 ******************************************************************************/
static ULONG GetFreeProvisionInfoSlot(void)
{
    ULONG prov_index=0;

    for (prov_index=0; prov_index < f_no_of_provisioning_supported; prov_index++)
    {
        if (f_provision_info[prov_index].prov_handle == PROVISON_HANDLE_INVALID)
        {
            return prov_index;
        }
    }
    return PROVISON_INDEX_INVALID;
}

/******************************************************************************
 * @brief   Create a new provision handle
 *
 * @param   pointer to the handle
 *
 * @return  None
 ******************************************************************************/
static void CreateProvisionHandle(PROVISION_HANDLE *handle)
{
    static ULONG client_handle = 1;

    /* Wrap around least possible */
    if(handle != NULL)
    {
        *handle = client_handle++;
    }
}

/******************************************************************************
 * @brief   Get the prov cache slot index from the handle
 *
 * @param   prov_handle - provision handle
 * @param   index_ptr - pointer to the matching prov info cache slot
 *
 * @return  None
 ******************************************************************************/
static void GetProvisionInfoIndexFromHandle(PROVISION_HANDLE prov_handle, uint32_t *prov_index_ptr)
{
    uint32_t prov_index=0;
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Entry..!!"));

    for (prov_index=0; prov_index < f_no_of_provisioning_supported; prov_index++)
    {
        if (f_provision_info[prov_index].prov_handle == prov_handle)
        {
            *prov_index_ptr = prov_index;
            break;
        }
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Exit..!!"));
}

/******************************************************************************
 * @brief   Gets the pointer to the provision info matching to the input handle
 *
 * @param   prov_handle - provision handle
 * @param   prov_info_ptr - pointer to the matching prov info
 *
 * @return  None
 ******************************************************************************/
static void GetProvisionInfoFromHandle(PROVISION_HANDLE prov_handle, PROVISIONING_INFO **prov_info_ptr)
{
    ULONG prov_info_index=0;
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Entry..!!"));
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"prov_handle..%d!!",prov_handle));

    for (prov_info_index=0; prov_info_index < f_no_of_provisioning_supported; prov_info_index++)
    {
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                        "f_provision_info[%d]..%d!!",prov_info_index, f_provision_info[prov_info_index].prov_handle));
        if (f_provision_info[prov_info_index].prov_handle == prov_handle)
        {
            *prov_info_ptr = &f_provision_info[prov_info_index];
        }
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Exit..!!"));
}

/******************************************************************************
 * @brief   Gets the provision handle matching to given provision name
 *
 * @param   provisioning_name - input provision name
 *          prov_handle - pointer to the provision handle - pass invalid handle
 *
 * @return  None
 ******************************************************************************/
static void GetHandleFromProvisionName(uint8_t* provisioning_name, PROVISION_HANDLE* prov_handle)
{
    ULONG prov_info_index=0;
    USHORT match=0;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Entry..!!"));
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"i/p provisioning_name %s..!!",provisioning_name));

    for (prov_info_index=0; prov_info_index < f_no_of_provisioning_supported; prov_info_index++)
    {
        if (EOK != strcmp_s(provisioning_name, XPROV_NAME_SIZE, f_provision_info[prov_info_index].provisioning_name, &match))
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Failed to compare the input provision name with cached ones..!!"));
        }
        else
        {
            if (match == 0)
            {
                *prov_handle = f_provision_info[prov_info_index].prov_handle;
                PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                                "list prov handle %d.!!",f_provision_info[prov_info_index].prov_handle));
            }
        }
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Exit..!!"));
}

/******************************************************************************
 * @brief   Initializes the global prov info cache
 *          Creates the provision handle
 *
 * @param   payload for the task (not applicable as of now)
 *
 * @return  None
 ******************************************************************************/
static void InitializeProvisionInfo(uint8_t *provisioning_name, PROVISION_HANDLE *prov_handle_ptr)
{
    ULONG provision_info_ind = PROVISON_INDEX_INVALID;
    PROVISION_HANDLE prov_handle = PROVISON_HANDLE_INVALID;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Entry..!!"));

    provision_info_ind = GetFreeProvisionInfoSlot();

    if (provision_info_ind != PROVISON_INDEX_INVALID)
    {
        CreateProvisionHandle(&prov_handle);
        if (prov_handle != PROVISON_HANDLE_INVALID)
        {
            f_provision_info[provision_info_ind].prov_handle = prov_handle;;
            f_provision_info[provision_info_ind].state = STATE_STOPPED;
            f_provision_info[provision_info_ind].status = PROVISIONING_STATUS_NOT_OK;
            f_provision_info[provision_info_ind].interim_prov_status = PROVISIONING_STATUS_NOT_OK;
            f_provision_info[provision_info_ind].error_code = PROVISON_PLATFORM_ERROR_UNDEFINED;
            f_provision_info[provision_info_ind].cache_status = PROVISIONING_STATUS_UNKNOWN;
            f_provision_info[provision_info_ind].cache_error_code = PROVISON_PLATFORM_ERROR_UNDEFINED;

            if (EOK != strncpy_s(f_provision_info[provision_info_ind].provisioning_name,
                                                                        XPROV_NAME_SIZE,
                                                                        provisioning_name,
                                                                        strlen(provisioning_name)))
            {
                PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Failed to copy provision name ..!!"));
            }
            *prov_handle_ptr = prov_handle;

            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "provisioning_name :  %s!!",provisioning_name));
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "state :  %d!!",f_provision_info[provision_info_ind].state));
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "prov_handle :  %d!!",prov_handle));
        }
        else
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Could not create handle ..!!"));
        }
    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Could not get fee provision info slot ..!!"));
    }

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Exit..!!"));
}

/******************************************************************************
 * @brief   StartTimer pends for provision
 *          events and handle the same when occurs
 *
 * @param   payload for the task (not applicable as of now)
 *
 * @return  None
 ******************************************************************************/
static void StartTimer(PROVISION_HANDLE prov_handle, TIMER_TYPE timer_type)
{
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    uint32_t prov_info_ind = PROVISON_INDEX_INVALID;
    SYSTEMALARM_ALARM_INFO alarm_info = {0};
    PROVISION_CONFIG* prov_config_ptr = NULL;

    PL_TIMER *timer_pld_ptr = NULL;
    uint32_t timeout = 0;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Entry..!!"));

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"prov_handle %u Timer Type %d", prov_handle,timer_type));

    GetProvisionInfoIndexFromHandle(prov_handle, &prov_info_ind);
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"prov_info_ind %u ", prov_info_ind));

    if ((prov_info_ind !=PROVISON_INDEX_INVALID) &&
         (provision_alarm_info[prov_info_ind].alarm_handle == SYSTEMALARM_HANDLE_ILLEGAL))
    {

        prov_config_ptr = Provision_GetConfigutation();

        timer_pld_ptr = &provision_alarm_info[prov_info_ind].timer_pld;
        timer_pld_ptr->prov_handle = prov_handle;
        timer_pld_ptr->timer_type = timer_type;

        alarm_info.is_absolute = false;
        alarm_info.alarm_data.rel_info.is_repeating = false;
        alarm_info.alarm_data.rel_info.user_data = (uintptr_t)timer_pld_ptr;
        alarm_info.alarm_data.rel_info.callback = TimerCB;

        if (timer_type == TIMER_TYPE_PROVISIONING_TRIGGER)
        {
            timeout = GetRandom(prov_config_ptr->provision_trigger_timeout);
        }
        else if (timer_type == TIMER_TYPE_PROVISION_RETRY)
        {
            timeout =  prov_config_ptr->provision_retry_timeout;
        }
        else
        {
            timeout =  prov_config_ptr->xprov_async_cb_timeout;
        }
        alarm_info.alarm_data.rel_info.timeout = timeout;

        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                        "alarm_info.alarm_data.rel_info.user_data %p", alarm_info.alarm_data.rel_info.user_data));

        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Init timer: %u msec",
                                         alarm_info.alarm_data.rel_info.timeout));

        sys_status = SYSTEMALARM_Set(&alarm_info,&provision_alarm_info[prov_info_ind].alarm_handle);

        if (SYSTEM_STATUS_IS_OK(sys_status))
        {
            if ((timer_type == TIMER_TYPE_PROVISIONING_TRIGGER) || (timer_type == TIMER_TYPE_PROVISION_RETRY))
            {
                /* Save the time when provisioning will start. This is used to determine time left for provision start*/
                provision_alarm_info[prov_info_ind].timer_pld.time_in_ticks = OSTimeGet() + (timeout / NUM_OF_MILLI_SECONDS_PER_TICK);
                PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "prov timer set for time in ticks [%d]",provision_alarm_info[prov_info_ind].timer_pld.time_in_ticks));
            }
        }
        else
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE,__FUNCTION__, "Init callback timer not set"));
        }
    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE,__FUNCTION__, "Already the required timer is running"));
    }

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Exit..!!"));
}

/******************************************************************************
 * @brief   1. Fetches the provisioning names and no of supported provisioning
 *             names from platform.
 *          2. Initializes the global prov info cache
 *          3. Send the Get status request to platform
 *          4. Initiates async callback monitor timer
 *
 * @param   payload
 *
 * @return  None
 ******************************************************************************/
static void GetStatusEventHandler(void *payload)
{
    PROVISION_TYPE provisioning_types[MAX_NO_OF_PROVISIONING_SUPPORTED] = {0};
    PROVISION_STATUS status = PROVISION_STATUS_FAILED;
    PROVISION_HANDLE prov_handle = PROVISON_HANDLE_INVALID;
    PROVISIONING_INFO* prov_info_ptr = NULL;
    ULONG prov_type_index=0;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));

    /* Get Supported provisioning names from platform */

    status = Provision_PlatformGetProvTypes(provisioning_types, &f_no_of_provisioning_supported);

    if (status == PROVISION_STATUS_SUCCESS)
    {
        for (prov_type_index=0; prov_type_index < f_no_of_provisioning_supported; prov_type_index++)
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                            "provisioning name : %s ..!!",provisioning_types[prov_type_index].provisioning_name));

            InitializeProvisionInfo(provisioning_types[prov_type_index].provisioning_name, &prov_handle);

            if (prov_handle != PROVISON_HANDLE_INVALID)
            {
                status = Provision_PlatformGetStatus(provisioning_types[prov_type_index].provisioning_name);

                if (status == PROVISION_STATUS_FAILED)
                {
                    PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                                    "Platform API to get status returned failure..Trigger provision ..."));

                    GetProvisionInfoFromHandle(prov_handle, &prov_info_ptr);
                    if (prov_info_ptr != NULL)
                    {
                        prov_info_ptr->error_code = PROVISON_PLATFORM_ERROR_CODE_API_ERROR;

                        if (OK == ValidateNWStatus())
                        {
                            prov_info_ptr->state = STATE_START_PROVISIONING;
                            /* Could not fetch provision status..better initiate provisioning */
                            StartTimer(prov_handle, TIMER_TYPE_PROVISIONING_TRIGGER);
                        }
                        else
                        {
                            prov_info_ptr->error_code = PROVISON_NW_ERROR_CODE_GET_DRM_NO_NW;
                            prov_info_ptr->status = PROVISIONING_STATUS_NOT_OK;

                            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "NW Down...Provisioning will start after NW recovers"));
                        }
                    }
                    else
                    {
                        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Invalid provision handle"));
                    }

                    Provision_NotifyStatus(prov_info_ptr->provisioning_name,
                                            prov_info_ptr->status,
                                            prov_info_ptr->error_code);
                }
                else
                {
                    /* Trigger callback monitor timer Get Status xprov lib call */
                    StartTimer(prov_handle, TIMER_TYPE_XPROV_ASYNC_RESP_GET_STATUS);
                }
            }
            else
            {
                PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                                "Could not create the  handle for the given provisioning name ..!!"));
            }
        }
    }
    else
    {
        /******************************************************
         ToDo : Fix me...No prov name to notify to application ???
        *******************************************************/
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit ..!!"));
}


/******************************************************************************
 * @brief   Cancel the timer associated with given Provision handle
 *
 *
 * @param   prov_handle(in) - provision handle
 *
 * @return  None
 ******************************************************************************/
static void CancelTimer(PROVISION_HANDLE prov_handle)
{
    uint32_t prov_info_ind = PROVISON_INDEX_INVALID;
    SYSTEM_STATUS status = SYSTEMALARM_STATUS_FAILED;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Entry..!!"));

    GetProvisionInfoIndexFromHandle(prov_handle, &prov_info_ind);
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"prov_info_ind : %d..!!",prov_info_ind));

    if (prov_info_ind != PROVISON_INDEX_INVALID)
    {
        if (provision_alarm_info[prov_info_ind].alarm_handle != SYSTEMALARM_HANDLE_ILLEGAL)
        {
            status = SYSTEMALARM_Cancel(provision_alarm_info[prov_info_ind].alarm_handle);
            if (status == SYSTEMALARM_STATUS_OK)
            {
                provision_alarm_info[prov_info_ind].timer_pld.timer_type = TIMER_TYPE_INVLAID;
                provision_alarm_info[prov_info_ind].timer_pld.prov_handle = PROVISON_HANDLE_INVALID;
                provision_alarm_info[prov_info_ind].alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
                provision_alarm_info[prov_info_ind].timer_pld.time_in_ticks = PROVISON_INVALID_TIME;
            }
            else
            {
                PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                                "Failed to cancel the alarm..status %x!!",status));
            }
        }
        else
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,"Given timer is not valid..!!"));
        }
    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                        "Could not fetch the provision info index from given handle..!!"));
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Exit..!!"));
}

/******************************************************************************
 * @brief   Reset the timer which is currently running
 *
 * @param   prov_handle - provision handle
 *
 * @return  None
 ******************************************************************************/
static void CancelAsyncRespTimer(PROVISION_HANDLE prov_handle)
{
    uint32_t prov_info_ind = PROVISON_INDEX_INVALID;
    SYSTEM_STATUS status = SYSTEMALARM_STATUS_FAILED;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Entry..!!"));

    GetProvisionInfoIndexFromHandle(prov_handle, &prov_info_ind);

    if (prov_info_ind != PROVISON_INDEX_INVALID)
    {
        if (provision_alarm_info[prov_info_ind].alarm_handle != SYSTEMALARM_HANDLE_ILLEGAL)
        {
            status = SYSTEMALARM_Cancel(provision_alarm_info[prov_info_ind].alarm_handle);
            if (status == SYSTEMALARM_STATUS_OK)
            {
                /* Invalidate the AlarmInfo*/
                provision_alarm_info[prov_info_ind].timer_pld.timer_type = TIMER_TYPE_INVLAID;
                provision_alarm_info[prov_info_ind].timer_pld.prov_handle = PROVISON_HANDLE_INVALID;
                provision_alarm_info[prov_info_ind].alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
                provision_alarm_info[prov_info_ind].timer_pld.time_in_ticks = PROVISON_INVALID_TIME;
            }
            else
            {
                PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                                "Failed to cancel the alarm..status %x!!",status));
            }
        }
        else
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,"Given timer is not valid..!!"));
        }
    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                        "Could not fetch the provision info index from given handle..!!"));
    }

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Exit..!!"));
}

/******************************************************************************
 * @brief   Takes corresponding action according to the provision
 *          status given by platform
 *
 * @param   prov_status_pld_ptr - provision status payload from platform
 *          prov_handle - provision handle
 *
 * @return  None
 ******************************************************************************/
static void HandleProvisionStatusNotification(PL_PROV_STATUS_CB* prov_status_pld_ptr, PROVISION_HANDLE prov_handle)
{
    PROVISIONING_INFO* prov_info_ptr = NULL;
    PROVISION_STATUS status = PROVISION_STATUS_FAILED;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));

    GetProvisionInfoFromHandle(prov_handle, &prov_info_ptr);
    if (prov_info_ptr != NULL)
    {
        if (prov_status_pld_ptr != NULL)
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                "Status given by platform %d!!",prov_status_pld_ptr->provision_status));

            prov_info_ptr->error_code = prov_status_pld_ptr->provision_status;

            if (prov_status_pld_ptr->provision_status == XPROV_PROVISIONING_STATUS_OK)
            {
                /*
                ** We need check if DRM update is required and cache the value.
                ** will need this when the timer expires to decide to trigger for provisioning
                */
                if(f_need_to_check_prov_update == TRUE)
                {
                    GetProvisionUpdateReqStatus(prov_handle);
                }

                prov_info_ptr->state = STATE_COMPLETE;
                prov_info_ptr->status = PROVISIONING_STATUS_OK;
                prov_info_ptr->interim_prov_status = PROVISIONING_STATUS_OK;

                PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Provisioning status OK .....!!"));
            }
            else if (prov_status_pld_ptr->provision_status == XPROV_PROVISIONING_STATUS_WAITING_FOR_SERVER)
            {
                prov_info_ptr->state = STATE_REPORT_STATUS_TO_SRVR;
                prov_info_ptr->status = PROVISIONING_STATUS_NOT_OK;
                prov_info_ptr->interim_prov_status = PROVISIONING_STATUS_WAITING_FOR_SERVER;

                if (OK == ValidateNWStatus())
                {
                    /* Start the Random timer for trigerring the provisioning*/
                    StartTimer(prov_handle, TIMER_TYPE_PROVISIONING_TRIGGER);
                }
                else
                {
                    prov_info_ptr->status = PROVISIONING_STATUS_NOT_OK;
                    PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,"NW down..Provisioning will start after NW recovers!!"));
                }
            }
            else
            {
                prov_info_ptr->state = STATE_START_PROVISIONING;
                prov_info_ptr->status = PROVISIONING_STATUS_NOT_OK;
                prov_info_ptr->interim_prov_status = PROVISIONING_STATUS_NOT_OK;

                /* Handled the PROVISION NOT OK ie) provisioning
                   not attempted or attempted but failed case here */
                if (OK == ValidateNWStatus())
                {

                    /* Start the Random timer for trigerring the provisioning*/
                    StartTimer(prov_handle, TIMER_TYPE_PROVISIONING_TRIGGER);
                }
                else
                {
                    PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,"NW down..Provisioning will start after NW recovers!!"));
                }
            }
        }
        else
        {
            prov_info_ptr->error_code = PROVISON_PLATFORM_ERROR_CODE_SYSTEM_ERROR;

            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                            "Invalid prov status payload passed from platform..!!"));
            CleanupAndRestart(prov_info_ptr);
        }
    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                        "Could not fetch the provision info from given handle..!!"));
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit ..!!"));
}

/******************************************************************************
 * @brief   Takes corresponding action according to the set blob
 *          status given by platform
 *
 * @param   blob_status_pld_ptr - set blob status given by platform
 *          prov_handle - provision handle
 *
 * @return  None
 ******************************************************************************/
static void HandleSetBlobStatusNotification(PL_SET_BLOB_STATUS_CB* blob_status_pld_ptr, PROVISION_HANDLE prov_handle)
{
    PROVISIONING_INFO * prov_info_ptr = NULL;
    PROVISION_STATUS status = PROVISION_STATUS_FAILED;
    BOOLEAN notifyToApp = TRUE;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Entry..!!"));

    GetProvisionInfoFromHandle(prov_handle, &prov_info_ptr);

    if (prov_info_ptr != NULL)
    {
        if (blob_status_pld_ptr != NULL)
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"set_blob_status %d..!!",blob_status_pld_ptr->set_blob_status));
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"error code %d..!!",prov_info_ptr->error_code));

            if (blob_status_pld_ptr->initiate_callback == CALLBACK_TO_THE_SERVER_REQUIRED)
            {
                /* create the provision_status payload and send to server */
                prov_info_ptr->state = STATE_REPORT_STATUS_TO_SRVR;

                    /* Cache the 'set blob' status payload to reuse in the retry case */
                    if (EOK != memcpy_s(prov_info_ptr->set_blob_status_pld,
                                            XPROV_BLOB_STATUS_STRING_LENGTH_MAX,
                                            blob_status_pld_ptr->callback_payload,
                                            blob_status_pld_ptr->callbackPayloadSize))
                    {
                        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                                        "Failed to copy blob status payload to cache..!!"));
                    }

                    prov_info_ptr->blob_pld_size = blob_status_pld_ptr->callbackPayloadSize;

                    status = Provision_HttpSendReq(blob_status_pld_ptr->callback_payload,
                                                   blob_status_pld_ptr->callbackPayloadSize,
                                                   HTTP_REQ_TYPE_REPORT_PROV_STATUS,
                                                   prov_handle);

                    if (status != PROVISION_STATUS_SUCCESS)
                    {
                        prov_info_ptr->error_code = PROVISON_NW_ERROR_CODE_SYSTEM_ERROR;
                        prov_info_ptr->status = PROVISIONING_STATUS_NOT_OK;
                        CleanupAndRestart(prov_info_ptr);
                    }
                    else
                    {
                        notifyToApp = FALSE;
                    }
                }
                else
                {

                    if ((prov_info_ptr->error_code >= PROVISON_NW_ERROR_CODE_UNKOWN_REQUEST_TYPE_DEF)&&
                        (prov_info_ptr->error_code <= PROVISON_NW_ERROR_CODE_SERVER_UNKNOWN_ERROR_DEF))
                    {
                        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                                        "Platform error ..Cleanup and restart provisioning..!!"));
                        prov_info_ptr->status = PROVISIONING_STATUS_NOT_OK;
                        /******************************************************
                              During Get DRM if server returns one of the
                              platform related errors, we will proceed and do
                              set_blob with that error code.Retry for the that
                              use case is handled here
                        /******************************************************/
                        CleanupAndRestart(prov_info_ptr);
                    }
                    else
                    {
                        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                                        "Provisioning Complete..!!"));
                        /* Call back to server not required, Move to COMPLETE state  */
                        prov_info_ptr->status = PROVISIONING_STATUS_OK;
                        prov_info_ptr->state = STATE_COMPLETE;
                    }
                }

            prov_info_ptr->error_code = blob_status_pld_ptr->set_blob_status;
            prov_info_ptr->status = PROVISIONING_STATUS_NOT_OK;

            /******************************************************************************
                If a proper DRM content is downloaded and flashed successfully, the
                driver will provide the status XPROV_PROVISIONING_STATUS_WAITING_FOR_SERVER
                to indicate "only server update is pending".

                Store this status in interim prov stat so that it can be referred when writing
                the server update status to driver to decide whether the whole provison process
                succeeded or not.This is required to handle the use case: 'GET DRM' failed but
                'SET PROV STAT TO SRVR' passed.
             ******************************************************************************/

            if (blob_status_pld_ptr->set_blob_status == XPROV_PROVISIONING_STATUS_WAITING_FOR_SERVER)
            {
                prov_info_ptr->interim_prov_status = PROVISIONING_STATUS_WAITING_FOR_SERVER;
            }
            else
            {
                prov_info_ptr->interim_prov_status = PROVISIONING_STATUS_NOT_OK;
            }
        }
        else
        {
            /*******    This else case shall be removed, coz it is address of an array ************/
            prov_info_ptr->status = PROVISIONING_STATUS_NOT_OK;
            prov_info_ptr->error_code = PROVISON_PLATFORM_ERROR_CODE_SYSTEM_ERROR;

            CleanupAndRestart(prov_info_ptr);
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                            "Invalid set blob status payload passed from platform..!!"));
        }

        if (notifyToApp == TRUE)
        {
            Provision_NotifyStatus(prov_info_ptr->provisioning_name,
                                prov_info_ptr->status,
                                prov_info_ptr->error_code);
        }
    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                        "Could not fetch the prov info cache from the given handle..!!"));
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Exit..!!"));
}

/******************************************************************************
 * @brief   Takes corresponding action according to the status of setting the
 *          srvr provison to the platform
 *
 * @param   set_srvr_prov_status_pld_ptr - status of setting server prov
 *                                         status to platform
 *          prov_handle - provision handle
 *
 * @return  None
 ******************************************************************************/
static void HandleSetSrvrProvStatusNotification(PL_SET_SRVR_PROV_STATUS_CB* set_srvr_prov_status_pld_ptr, PROVISION_HANDLE prov_handle)
{
    PROVISIONING_INFO* prov_info_ptr = NULL;
    PROVISION_STATUS status = PROVISION_STATUS_FAILED;
    BOOLEAN notifyToApp = TRUE;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Entry..!!"));

    GetProvisionInfoFromHandle(prov_handle, &prov_info_ptr);

    if (prov_info_ptr != NULL)
    {
        if (set_srvr_prov_status_pld_ptr != NULL)
        {

            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Prov status from platform %d!!",set_srvr_prov_status_pld_ptr->status));

            if (set_srvr_prov_status_pld_ptr->status == XPROV_PROVISIONING_STATUS_OK)
            {
                /***********************************************************************************
                   Provisioning will be considered as succeeded and complete only if the DRM content
                   has been downloaded and flashed successfully during GET_DRM stage.
                ************************************************************************************/
                if (prov_info_ptr->interim_prov_status == PROVISIONING_STATUS_WAITING_FOR_SERVER)
                {
                    prov_info_ptr->interim_prov_status = PROVISIONING_STATUS_OK;
                    /*
                    ** We are making cache status as INVALID before
                    ** Provision_PlatformSetBlob is called for new update. Making use of this
                    ** condition to find the success is for new DRM or old
                    */
                    if(prov_info_ptr->cache_status == PROVISIONING_STATUS_UNKNOWN)
                    {
                        f_provision_update_completed = TRUE;
                        f_provision_update_started = FALSE;
                        f_provision_handle_for_update = PROVISON_HANDLE_INVALID;
                    }
                    prov_info_ptr->status = PROVISIONING_STATUS_OK;
                    prov_info_ptr->error_code = PROVISON_PLATFORM_ERROR_OK;
                    prov_info_ptr->state = STATE_COMPLETE;

                    /*The below code is executed if CLIENT_PROVISIONING_NEED_UPDATE is defined */
                    if(TRUE == f_need_to_check_prov_update)
                    {
                        /*To check whether old/new keys are flashed */
                        GetProvisionUpdateReqStatus(prov_handle);
                    }
                    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Prov State COMPLETE!!"));
                }
                else
                {
                    prov_info_ptr->status= PROVISIONING_STATUS_NOT_OK;
                    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Prov will be retried in sometime!!"));

                    /*********************************************************************************
                        Error code updated during GET_DRM stage shall not be overridden
                    *********************************************************************************/

                    CleanupAndRestart(prov_info_ptr);
                }
            }
            else if (set_srvr_prov_status_pld_ptr->status == XPROV_PROVISIONING_STATUS_WAITING_FOR_SERVER)
            {
                prov_info_ptr->status= PROVISIONING_STATUS_NOT_OK;
                prov_info_ptr->error_code = PROVISON_PLATFORM_ERROR_CODE_PENDING_FOR_SERVER_UPDATE;

                CleanupAndRestart(prov_info_ptr);

                PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Prov will be retried in sometime!!"));
            }
            else
            {
                prov_info_ptr->status= PROVISIONING_STATUS_NOT_OK;
                prov_info_ptr->error_code = set_srvr_prov_status_pld_ptr->status;

                CleanupAndRestart(prov_info_ptr);

                PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Prov will be retried in sometime!!"));
            }
        }
        else
        {
            /*******    This else case shall be removed, coz it is address of an array ************/

            prov_info_ptr->status= PROVISIONING_STATUS_NOT_OK;
            prov_info_ptr->error_code = PROVISON_PLATFORM_ERROR_CODE_SYSTEM_ERROR;

            CleanupAndRestart(prov_info_ptr);
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                            "Invalid set srver prov status payload passed from platform..!!"));
        }

        if (notifyToApp == TRUE)
        {
            Provision_NotifyStatus(prov_info_ptr->provisioning_name,
                                prov_info_ptr->status,
                                prov_info_ptr->error_code);
        }
    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                        "Could not fetch the prov info cache from the given handle..!!"));
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Exit..!!"));
}


/******************************************************************************
 * @brief   Sends provisioning request to server with the challenge string
 *
 * @param   challenge_pld_ptr - pointer to the challenge string
 *          prov_handle - provision handle
 *
 * @return  None
 ******************************************************************************/
static void HandleChallengeNotification(PL_CHALLENGE_CB* challenge_pld_ptr, PROVISION_HANDLE prov_handle)
{
    PROVISIONING_INFO* prov_info_ptr = NULL;
    PROVISION_STATUS status = PROVISION_STATUS_FAILED;
    BOOLEAN notifyToApp = TRUE;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Entry..!!"));
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"prov_handle %d..!!",prov_handle));

    GetProvisionInfoFromHandle(prov_handle, &prov_info_ptr);
    if (prov_info_ptr != NULL)
    {
        if (challenge_pld_ptr != NULL)
        {
            prov_info_ptr->state = STATE_GET_DRM;

            /* Cache the challenge string to reuse in the retry case */
            if (EOK == memcpy_s(prov_info_ptr->challenge, XPROV_CHALLENGE_STRING_LENGTH_MAX,
                                               challenge_pld_ptr->challenge_string,
                                               challenge_pld_ptr->size))
            {
                prov_info_ptr->challenge_size = challenge_pld_ptr->size;
            }
            else
            {
                prov_info_ptr->challenge_size = 0;
                PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                                "Failed to cache the challenge string for retry"));
            }

            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                            "challenge_pld_ptr->size %d..!!",challenge_pld_ptr->size));

            status = Provision_HttpSendReq(challenge_pld_ptr->challenge_string,
                                           challenge_pld_ptr->size,
                                           HTTP_REQ_TYPE_GET_DRM,
                                           prov_handle);

            if (status != PROVISION_STATUS_SUCCESS)
            {
                prov_info_ptr->error_code = PROVISON_NW_ERROR_CODE_SYSTEM_ERROR;
                prov_info_ptr->status = PROVISIONING_STATUS_NOT_OK;
                CleanupAndRestart(prov_info_ptr);
            }
            else
            {
                PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                                "Sent req to server with the challenge..!!"));
                notifyToApp = FALSE;
            }
        }
        else
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                            "Invalid challenge payload passed from platform..!!"));
            prov_info_ptr->error_code =  PROVISON_PLATFORM_ERROR_CODE_SYSTEM_ERROR;
            prov_info_ptr->status = PROVISIONING_STATUS_NOT_OK;
            CleanupAndRestart(prov_info_ptr);
        }

        if (notifyToApp == TRUE)
        {
            Provision_NotifyStatus(prov_info_ptr->provisioning_name,
                                prov_info_ptr->status,
                                prov_info_ptr->error_code);
        }
    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                        "Could not fetch the prov info cache from the given handle..!!"));
    }

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Exit..!!"));
}

/******************************************************************************
 * @brief   Sends the provisiong status payload to the server
 *
 * @param   get_srvr_pld - payload to be sent to the server
 *          prov_handle - provision handle
 *
 * @return  None
 ******************************************************************************/
static void HandleGetSrvrPldNotification(PL_GET_SRVR_PAYLOAD_CB* get_srvr_pld, PROVISION_HANDLE prov_handle)
{
    PROVISIONING_INFO* prov_info_ptr = NULL;
    PROVISION_STATUS status = PROVISION_STATUS_FAILED;
    BOOLEAN notifyToApp = TRUE;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Entry..!!"));

    GetProvisionInfoFromHandle(prov_handle, &prov_info_ptr);

    if (prov_info_ptr != NULL)
    {
        if (get_srvr_pld != NULL)
        {

            status = Provision_HttpSendReq(get_srvr_pld->server_payload,
                                           get_srvr_pld->server_payload_length,
                                           HTTP_REQ_TYPE_REPORT_PROV_STATUS,
                                           prov_handle);

            if (status != PROVISION_STATUS_SUCCESS)
            {
                prov_info_ptr->error_code = PROVISON_NW_ERROR_CODE_SYSTEM_ERROR;
                prov_info_ptr->status = PROVISIONING_STATUS_NOT_OK;

                CleanupAndRestart(prov_info_ptr);
            }
            else
            {
                PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                                "Sent req to server with the server payload..!!"));
                notifyToApp == FALSE;
            }
        }
        else
        {
            /*******    This else case shall be removed, coz it is address of an array ************/

            prov_info_ptr->error_code = PROVISON_PLATFORM_ERROR_CODE_SYSTEM_ERROR;

            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                           "Invalid set srver prov status payload passed from platform..!!"));

            CleanupAndRestart(prov_info_ptr);
        }

        if (notifyToApp == TRUE)
        {
            Provision_NotifyStatus(prov_info_ptr->provisioning_name,
                                prov_info_ptr->status,
                                prov_info_ptr->error_code);
        }

    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                        "Could not fetch the prov info cache from the given handle..!!"));
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Exit..!!"));
}

/******************************************************************************
 * @brief   checks the validity of callback from platform
 *
 * @param   prov_handle - provision handle
 *          timer_type - type of the timer
 *
 * @return  return TRUE if callback is valid, FALSE otherwise
 ******************************************************************************/
static BOOLEAN ValidateCallback(PROVISION_HANDLE prov_handle, TIMER_TYPE timer_type)
{
    uint32_t  prov_index = PROVISON_INDEX_INVALID;
    BOOLEAN callback_valid = FALSE;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Entry..!!"));

    GetProvisionInfoIndexFromHandle(prov_handle, &prov_index);
    if (prov_index != PROVISON_INDEX_INVALID)
    {
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"I/P timer_type %d..!!",timer_type));
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"matching prov info alarm_handle %x..!!",provision_alarm_info[prov_index].alarm_handle));
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"matching prov info timer_type %d..!!",provision_alarm_info[prov_index].timer_pld.timer_type));

        if ((provision_alarm_info[prov_index].alarm_handle != SYSTEMALARM_HANDLE_ILLEGAL)&&
            (provision_alarm_info[prov_index].timer_pld.timer_type == timer_type))
        {
            callback_valid = TRUE;
        }
    }

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Exit..!!"));
    return callback_valid;
}

/******************************************************************************
 * @brief   Handles the platform callbacks
 *
 * @param   payload passed from paltform - refer PL_PROVISION_TASK_MSG
 *
 * @return  None
 ******************************************************************************/
static void XprovAsyncRespHandler(void * payload)
{
    PL_PROVISION_TASK_MSG *msg = (PL_PROVISION_TASK_MSG*)payload;
    PLD_XPROV_NOTIFICATION* xnotify_pld_ptr = NULL;
    XPROV_NOTIFICATION_TYPE notification_type = 0;
    PL_PROV_STATUS_CB* prov_status_pld_ptr = NULL;
    PROVISION_HANDLE prov_handle = PROVISON_HANDLE_INVALID;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));

    if ( msg != NULL)
    {
        xnotify_pld_ptr = &msg->event_pld.xprov_notify_pld;
        notification_type = xnotify_pld_ptr->notification_type;

        switch(notification_type)
        {
            case XPROV_NOTIFICATION_TYPE_UPDATE_STATUS:
                {
                    prov_status_pld_ptr = &xnotify_pld_ptr->notification_pld.provision_status_pld;

                    GetHandleFromProvisionName(prov_status_pld_ptr->provisioning_name, &prov_handle);
                    if (prov_handle != PROVISON_HANDLE_INVALID)
                    {
                        if (ValidateCallback(prov_handle, TIMER_TYPE_XPROV_ASYNC_RESP_GET_STATUS) == TRUE)
                        {
                            /* Cancel the async resp monitor timer */
                            CancelAsyncRespTimer(prov_handle);

                            HandleProvisionUpdateNotification(prov_status_pld_ptr, prov_handle);
                        }
                    }
                    else
                    {
                        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                                        "Could not fetch the prov handle for the given provision name  ..!!"));
                    }
                }
                break;
            case XPROV_NOTIFICATION_TYPE_PROVISION_STATUS:
            {
                prov_status_pld_ptr = &xnotify_pld_ptr->notification_pld.provision_status_pld;

                GetHandleFromProvisionName(prov_status_pld_ptr->provisioning_name, &prov_handle);
                if (prov_handle != PROVISON_HANDLE_INVALID)
                {
                    if (ValidateCallback(prov_handle, TIMER_TYPE_XPROV_ASYNC_RESP_GET_STATUS) == TRUE)
                    {
                        /* Cancel the async resp monitor timer */
                        CancelAsyncRespTimer(prov_handle);

                        HandleProvisionStatusNotification(prov_status_pld_ptr, prov_handle);
                    }
                }
                else
                {
                    /* ToDo : This is a critical case w.r.t state machine:
                              Need to do provision module term and init again later
                    */
                    PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                                    "Could not fetch the prov handle for the given provision name  ..!!"));
                }
            }
            break;

            case XPROV_NOTIFICATION_TYPE_CHALLENGE:
            {
                PROVISION_HANDLE prov_handle = PROVISON_HANDLE_INVALID;
                PL_CHALLENGE_CB* challenge_cb_pld = &xnotify_pld_ptr->notification_pld.challenge_pld;

                GetHandleFromProvisionName(challenge_cb_pld->provisioning_name, &prov_handle);

                if (prov_handle != PROVISON_HANDLE_INVALID)
                {
                    if (ValidateCallback(prov_handle, TIMER_TYPE_XPROV_ASYNC_RESP_GET_CHLNG) == TRUE)
                    {
                        /* Cancel the async resp monitor timer */
                        CancelAsyncRespTimer(prov_handle);

                        HandleChallengeNotification(challenge_cb_pld, prov_handle);
                    }
                }
                else
                {
                    /* ToDo : This is a critical case w.r.t state machine:
                              Need to do provision module term and init again later
                    */
                    PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                                    "*******Could not fetch the prov handle for the given provision name\n******  ..!!"));
                }
            }
            break;

            case XPROV_NOTIFICATION_TYPE_SET_BLOB_STATUS:
            {
                PROVISION_HANDLE prov_handle = PROVISON_HANDLE_INVALID;
                PL_SET_BLOB_STATUS_CB* set_blob_cb_pld = &xnotify_pld_ptr->notification_pld.set_blob_status_pld;

                GetHandleFromProvisionName(set_blob_cb_pld->provisioning_name, &prov_handle);

                if (prov_handle != PROVISON_HANDLE_INVALID)
                {
                    if (ValidateCallback(prov_handle, TIMER_TYPE_XPROV_ASYNC_RESP_SET_BLOB) == TRUE)
                    {
                        /* Cancel the async resp monitor timer */
                        CancelAsyncRespTimer(prov_handle);

                        HandleSetBlobStatusNotification(set_blob_cb_pld, prov_handle);
                    }
                }
                else
                {
                    /* ToDo : This is a critical case w.r.t state machine:
                              Need to do provision module term and init again later
                    */
                    PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                                    "Could not fetch the prov handle for the given provision name  ..!!"));
                }
            }
            break;

            case XPROV_NOTIFICATION_TYPE_SET_SRVR_PROV_STATUS:
            {
                PROVISION_HANDLE prov_handle = PROVISON_HANDLE_INVALID;
                PL_SET_SRVR_PROV_STATUS_CB* set_srvr_prov_status_pld = &xnotify_pld_ptr->notification_pld.set_srvr_prov_status_pld;

                GetHandleFromProvisionName(set_srvr_prov_status_pld->provisioning_name, &prov_handle);

                if (prov_handle != PROVISON_HANDLE_INVALID)
                {
                    if (ValidateCallback(prov_handle, TIMER_TYPE_XPROV_ASYNC_RESP_SET_SRVR_PROV_STATUS) == TRUE)
                    {
                        /* Cancel the async resp monitor timer */
                        CancelAsyncRespTimer(prov_handle);

                        HandleSetSrvrProvStatusNotification(set_srvr_prov_status_pld, prov_handle);
                    }
                }
                else
                {
                    /* ToDo : This is a critical case w.r.t state machine:
                              Need to do provision module term and init again later
                    */
                    PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                                    "Could not fetch the prov handle for the given provision name  ..!!"));
                }
            }
            break;

            case XPROV_NOTIFICATION_TYPE_GET_SRVR_PAYLOAD:
            {
                PROVISION_HANDLE prov_handle = PROVISON_HANDLE_INVALID;
                PL_GET_SRVR_PAYLOAD_CB* get_srvr_pld = &xnotify_pld_ptr->notification_pld.get_srvr_pld;

                GetHandleFromProvisionName(get_srvr_pld->provisioning_name, &prov_handle);

                if (prov_handle != PROVISON_HANDLE_INVALID)
                {
                    if (ValidateCallback(prov_handle, TIMER_TYPE_XPROV_ASYNC_RESP_GET_SRVR_PAYLOAD) == TRUE)
                    {
                        /* Cancel the async resp monitor timer */
                        CancelAsyncRespTimer(prov_handle);

                        HandleGetSrvrPldNotification(get_srvr_pld, prov_handle);
                    }
                }
                else
                {
                    /* ToDo : This is a critical case w.r.t state machine:
                              Need to do provision module term and init again later
                    */
                    PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                                    "Could not fetch the prov handle for the given provision name  ..!!"));
                }
            }
            break;

            case XPROV_NOTIFICATION_TYPE_RESET:
            {
                /* ToDo : To be done in further stories */
            }
            break;

            default:
                PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Unsupported notification type ..!!"));
            break;
        }
    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Invalid payload notified from platform ..!!"));
    }

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit ..!!"));
}

/******************************************************************************
 * @brief   Initializes the prov cache slot and alarm info
 *
 * @param   None
 *
 * @return  None
 ******************************************************************************/
static void ProvisionInfoInit(void)
{
    int prov_index = 0;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));

    for(prov_index=0; prov_index<MAX_NO_OF_PROVISIONING_SUPPORTED; prov_index++)
    {
        provision_alarm_info[prov_index].alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
        f_provision_info[prov_index].prov_handle = PROVISON_HANDLE_INVALID;
        provision_alarm_info[prov_index].timer_pld.time_in_ticks = PROVISON_INVALID_TIME;
    }

    /* Get the client config value to see if we need to check for provisiong update*/
    f_need_to_check_prov_update = Client_GetProvisiongUpdateFlag();
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit ..!!"));
}

/******************************************************************************
 * @brief   Sends the Get status event to the provision task
 *
 * @param   None
 *
 * @return  None
 ******************************************************************************/
static void InitiateGetProvisionStatus(void)
{
    PL_PROVISION_TASK_MSG msg = {EV_INVALID};
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));

    msg.event = EV_GET_STATUS;

    /* Post Get Status event so that it get handled in task context */
    status = Provision_PostEvent(&msg);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                        "Failed to post provision event %x",msg.event));
    }

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit ..!!"));
}

/******************************************************************************
 * @brief   Restarts the provisioning process
 *
 * @param   prov_handle - provision handle
 *
 * @return  None
 ******************************************************************************/
static void RestartProvReq(PROVISION_HANDLE prov_handle)
{
    PROVISIONING_INFO* provisioning_info_ptr = NULL;
    PROVISION_STATUS status = PROVISION_STATUS_FAILED;
    uint32_t prov_index = 0;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));

    GetProvisionInfoFromHandle(prov_handle, &provisioning_info_ptr);

    if (provisioning_info_ptr != NULL)
    {
        GetProvisionInfoIndexFromHandle(prov_handle, &prov_index);

        if ((provisioning_info_ptr->status == PROVISIONING_STATUS_NOT_OK) &&
            ((provisioning_info_ptr->error_code == PROVISON_NW_ERROR_CODE_GET_DRM_NO_NW) ||
             (provisioning_info_ptr->error_code == PROVISON_NW_ERROR_CODE_SET_PROV_STAT_NO_NW)))
            {
                provisioning_info_ptr->error_code = PROVISON_PLATFORM_ERROR_UNDEFINED;
            }

        if ((provision_alarm_info[prov_index].timer_pld.timer_type == TIMER_TYPE_INVLAID)&&
            (provision_alarm_info[prov_index].alarm_handle == SYSTEMALARM_HANDLE_ILLEGAL))
        {
            StartTimer(prov_handle,TIMER_TYPE_PROVISIONING_TRIGGER);
        }
        else
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL,INSRT_FILE_LINE,__FUNCTION__,
                            "Random timer started for provisioning in progress .. No need to start the timer again..!! "));
        }
    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL,INSRT_FILE_LINE,__FUNCTION__,
                        "Could not fetch the prov info from prov handle..!! "));
    }

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit ..!!"));
}

/******************************************************************************
 * @brief   Retrieves the provisioning status for the given provisiioning types
 *
 * @param   provisoning_name(in) - Provisioning type for which the status to be fetched
 *          prov_status - status of the provisioning - refer PROVISIONING_STATUS
 *          prov_errcode - specific errorcode for failure case
 *
 * @return  OK on success, NOT_OK on failure
 ******************************************************************************/
STATUS Provision_GetStatus(const uint8_t* provisoning_name, uint32_t* prov_status, uint32_t* prov_errcode)
{
    STATUS status = NOT_OK;
    PROVISION_HANDLE* prov_handle = NULL;
    PROVISIONING_INFO* prov_info = NULL;
    UBYTE error=0;
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));
    if(provisoning_name != NULL)
    {
         OSSemPend(f_provision_getstatus_sync_sem, 0, &error);
         GetHandleFromProvisionName(provisoning_name,&prov_handle);
         if (prov_handle != NULL)
         {
             GetProvisionInfoFromHandle(prov_handle,&prov_info);
             if(prov_info != NULL)
             {
                if(prov_info->cache_status != PROVISIONING_STATUS_UNKNOWN)
                {
                    *prov_status = prov_info->cache_status;
                    *prov_errcode = prov_info->cache_error_code;
                }
                else
                {
                    *prov_status = prov_info->status;
                    *prov_errcode = prov_info->error_code;
                }
                status = OK;
             }
             else
             {
                  PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "prov_info is NULL Failed ..."));
             }
         }
         else
         {
              PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "prov_handle is NULL Failed  for  provisioning name ..:%s!!",provisoning_name));
         }
         OSSemPost(f_provision_getstatus_sync_sem);
    }
    else
    {
             PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Failed for provisoning_name NULL "));
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit ..!!"));
    return status;
}
/******************************************************************************
 * @brief   Handler for cleanup and restart event
 *
 * @param   Task Payload
 *
 * @return  None
 ******************************************************************************/
static void CleanupAndRestartReqHandler(void *payload)
{
    PROVISION_HANDLE prov_handle = PROVISON_HANDLE_INVALID;
    PROVISIONING_INFO* prov_info_ptr = NULL;
    PL_PROVISION_TASK_MSG *msg_ptr = payload;
    PROVISION_STATUS status = PROVISION_STATUS_FAILED;
    PL_TIMER *timer_pld_ptr = NULL;

    if (msg_ptr != NULL)
    {
        timer_pld_ptr = (PL_TIMER*)(msg_ptr->event_pld.timer_pld);

        /* timer_type validation shall be removed if not mandatory */

        if ((timer_pld_ptr != NULL) &&
            (timer_pld_ptr->timer_type == TIMER_TYPE_PROVISION_RETRY))
        {
            prov_handle = timer_pld_ptr->prov_handle;

            InvalidateTimerData(timer_pld_ptr);

            GetProvisionInfoFromHandle(prov_handle, &prov_info_ptr);

            if (prov_info_ptr != NULL)
            {
                if (ValidateNWStatus() == OK)
                {
                    if (prov_info_ptr->state == STATE_STOPPED)
                    {
                        /*
                        ** Check if its for update,then send new status as PROVISION_STATUS_STARTING,
                        ** and if any app is in active state, then wait for app termination
                        */
                        if((f_provision_update_started == TRUE) && (TRUE == CheckForActiveApps()))
                        {
                            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "PROVISION_STATUS_STARTING need to wait for apps "));
                            prov_info_ptr->status = PROVISIONING_STATUS_NOT_OK;
                            Provision_NotifyStatus(prov_info_ptr->provisioning_name,
                                       PROVISION_STATUS_STARTING,
                                       PROVISON_PLATFORM_ERROR_UNDEFINED);
                            f_provision_handle_for_update = prov_handle;
                            f_provision_wait_for_app_termination = TRUE;
                            return;
                        }
                        status = Provision_PlatformGetChallenge(prov_info_ptr->provisioning_name);
                        if (status == PROVISION_STATUS_SUCCESS)
                        {
                                prov_info_ptr->state = STATE_GET_CHALLENGE;
                                prov_info_ptr->status = PROVISIONING_STATUS_IN_PROGRESS;
                            /* Could not fetch provision status..better initiate provisioning */
                                StartTimer(prov_handle, TIMER_TYPE_XPROV_ASYNC_RESP_GET_CHLNG);
                        }
                        else
                        {
                                PROV_MGR_DBG((CORE_SEVERITY_CRITICAL,INSRT_FILE_LINE,__FUNCTION__,
                                                "Get challenge failed ... Cleanup and restart..!! "));
                                prov_info_ptr->error_code = PROVISON_PLATFORM_ERROR_CODE_API_ERROR;
                                CleanupAndRestart(prov_info_ptr);
                        }
                    }
                    else
                    {
                        /**************************************************************************
                         If reporting to server is not successful during provisioning process and
                         box rebooted, Get status query to driver returns SERVER_REPORTING_PENDING.
                         Get the payload to be sent to server from platform and send the same to server
                         **************************************************************************/

                        status = Provision_GetSrvrProvPayload(prov_info_ptr->provisioning_name);

                        if (status == PROVISION_STATUS_FAILED)
                        {
                            /***** Cleanup and make retry reporting to prov status to server after timeout *****/
                            CleanupAndRestart(prov_info_ptr);
                            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                                            "Prov lib returns failure for Provision_GetSrvrProvPayload..!!"));
                        }
                        else
                        {
                            StartTimer(prov_info_ptr->prov_handle, TIMER_TYPE_XPROV_ASYNC_RESP_GET_SRVR_PAYLOAD);
                        }
                    }
                }
                else
                {
                    PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "NW Down...Provisioning will start after NW recovers"));
                }
            }
        }
    }
}

/******************************************************************************
 * @brief   Handles the new IP acquired case
 *
 * @param   payload - Task payload
 *
 * @return  None
 ******************************************************************************/
static void HandleNWStatusIPRequired(void *payload)
{
    PL_PROVISION_TASK_MSG *msg_ptr = payload;
    uint32_t prov_index = 0;
    PROVISION_STATE state = STATE_STOPPED;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry"));

    if (msg_ptr != NULL)
    {
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                        "msg_ptr->event_pld.generic_payload %d", (ULONG)msg_ptr->event_pld.generic_payload));

        /* Loop through the Prov info data structure
           and take decision according to the state
           of each entry
        */
        for (prov_index = 0; prov_index < MAX_NO_OF_PROVISIONING_SUPPORTED; prov_index++)
        {
            if (f_provision_info[prov_index].prov_handle != PROVISON_HANDLE_INVALID)
            {
                state = f_provision_info[prov_index].state;
                switch(state)
                {
                    case STATE_STOPPED:
                    case STATE_START_PROVISIONING:
                    case STATE_REPORT_STATUS_TO_SRVR:
                    case STATE_REPORT_STATUS_TO_SRVR_RETRY:
                    {
                        RestartProvReq(f_provision_info[prov_index].prov_handle);
                    }
                    break;

                    default:
                        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Wrong state %d",f_provision_info[prov_index].state));
                    break;
                }
            }
        }
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit"));
}
/******************************************************************************
 * @brief   Notification when there is a change in nw status
 *          Posts the corresponding event to provision task
 *
 * @param   interface_type - Type of the NW interface - refer NU_INTERFACE_TYPE
 *          new_status - current status of the interface
 *
 * @return  OK if the event is posted successfully, NOT_OK otherwise
 ******************************************************************************/
static STATUS ProvisionNetworkStatusCB(NU_INTERFACE_TYPE interface_type, NU_IP_STATUS new_status)
{
    STATUS status = NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    PROVISION_TASK_EVENT prov_event = EV_INVALID;
    PL_PROVISION_TASK_MSG msg = {EV_INVALID};

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));

    switch(new_status)
    {
        case NU_IP_EV_IPADDR_NEW_IP:
        case NU_IP_EV_IPADDR_OK:
        case NU_IP_EV_IPADDR_ACQUIRED:
        case NU_IP_EV_IPADDR_RENEWED:
        case NU_IP_EV_IPADDR_NEW_STATIC_IP:
            prov_event = EV_NU_NEW_IP;
            break;

        case NU_IP_EV_CARRIER_LOST:
            prov_event = EV_NU_CARRIER_LOST;
            break;

        default:
            /*do nothing*/
            break;
    }

    if(prov_event != EV_INVALID)
    {
        msg.event = prov_event;
        msg.event_pld.generic_payload = (ULONG)interface_type;

        sys_status = Provision_PostEvent(&msg);

        if(SYSTEM_STATUS_IS_OK(sys_status))
        {
            status = OK;
        }
    }

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit ..!!"));
    return status;
}

/******************************************************************************
 * @brief   Handles the NW down case
 *
 * @param   None
 *
 * @return  None
 ******************************************************************************/
static void HandleNWLost(void)
{
    /* To be done */
}

/******************************************************************************
 * @brief   Starts the provisioning immediately
 *
 * @param   prov_info_ptr(in) - Prov cache
 *
 * @return  None
 ******************************************************************************/
static void StartProvisioningImmediate( PROVISIONING_INFO* prov_info_ptr)
{
    PROVISION_STATUS status = PROVISION_STATUS_FAILED;
    prov_info_ptr->status = PROVISIONING_STATUS_NOT_OK;
    prov_info_ptr->interim_prov_status = PROVISIONING_STATUS_NOT_OK;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry"));

    if (ValidateNWStatus() == OK)
    {
        /*
        ** This flag is to identify that manual provision is started and
        ** app launch shall not be allowed. This flag is needed till provisioning
        ** process enters next stage (STATE_GET_CHALLENGE) as manual provisiong can
        ** be started in STATE_STOPPED,STATE_COMPLETE and STATE_START_PROVISIONING.
        */
        f_manual_prov_triggered = TRUE;
        /*
        ** Check if its for update,then send new status as PROVISION_STATUS_STARTING,
        ** and if any app is in active state, then wait for app termination
        */
        if(TRUE == CheckForActiveApps())
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "PROVISION_STATUS_STARTING need to wait for apps "));
            prov_info_ptr->status = PROVISIONING_STATUS_NOT_OK;
            Provision_NotifyStatus(prov_info_ptr->provisioning_name,
                       PROVISION_STATUS_STARTING,
                       PROVISON_PLATFORM_ERROR_UNDEFINED);
            f_provision_handle_for_update = prov_info_ptr->prov_handle;
            f_provision_wait_for_app_termination = TRUE;
            f_provision_update_completed = FALSE;
            return;
        }
        status = Provision_PlatformGetChallenge(prov_info_ptr->provisioning_name);
        if (status == PROVISION_STATUS_SUCCESS)
        {
            prov_info_ptr->state = STATE_GET_CHALLENGE;
            prov_info_ptr->status = PROVISIONING_STATUS_IN_PROGRESS;
            StartTimer(prov_info_ptr->prov_handle, TIMER_TYPE_XPROV_ASYNC_RESP_GET_CHLNG);
        }
        else
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL,INSRT_FILE_LINE,__FUNCTION__,
                            "Get challenge failed ... Cleanup and restart..!! "));
            prov_info_ptr->error_code = PROVISON_PLATFORM_ERROR_CODE_API_ERROR;
            CleanupAndRestart(prov_info_ptr);
        }
        f_manual_prov_triggered = FALSE;
    }
    else
    {
        prov_info_ptr->error_code = PROVISON_NW_ERROR_CODE_GET_DRM_NO_NW;
        prov_info_ptr->status = PROVISIONING_STATUS_NOT_OK;

        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL,INSRT_FILE_LINE,__FUNCTION__, "NW is down..!! "));
    }

    Provision_NotifyStatus(prov_info_ptr->provisioning_name,
                           prov_info_ptr->status,
                           prov_info_ptr->error_code);

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry"));
}

/******************************************************************************
 * @brief   Manual Provisioning Handler
 *
 * @param   payload - task payload
 *
 * @return  None
 ******************************************************************************/
static void HandleManualProvTrigger(void *payload)
{
    PL_PROVISION_TASK_MSG *msg_ptr = payload;
    uint32_t prov_index = 0;
    PL_MANUAL_PROV_REQ manual_prov_req;
    uint8_t* provisioning_name = NULL;
    PROVISION_HANDLE  prov_handle = PROVISON_HANDLE_INVALID;
    PROVISIONING_INFO* prov_info_ptr = NULL;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry"));

    if (msg_ptr != NULL)
    {
        provisioning_name = msg_ptr->event_pld.manual_prov_req_pld.provisioning_name;

        GetHandleFromProvisionName(provisioning_name, &prov_handle);

        if (prov_handle != PROVISON_HANDLE_INVALID)
        {
            GetProvisionInfoFromHandle(prov_handle, &prov_info_ptr);

            if (prov_info_ptr != NULL)
            {
                switch(prov_info_ptr->state)
                {
                    case STATE_START_PROVISIONING :
                    case STATE_STOPPED :
                    case STATE_COMPLETE :
                    {
                        CancelTimer(prov_info_ptr->prov_handle);
                        StartProvisioningImmediate(prov_info_ptr);
                    }
                    break;

                    case STATE_GET_CHALLENGE:
                    case STATE_GET_DRM:
                    case STATE_GET_DRM_RETRY:
                    case STATE_SET_DRM:
                    {
                        /********************************************************************
                            On these states manual provisioning can not be allowed becoz the
                            provisioning process is in progress.
                        ********************************************************************/
                        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "No Action required on these states, state %d",prov_info_ptr->state));
                    }
                    break;

                    case STATE_REPORT_STATUS_TO_SRVR:
                    case STATE_REPORT_STATUS_TO_SRVR_RETRY:
                    case STATE_SET_SRVR_PROV_STATUS:
                    {
                        /************************************************************************
                            When in these states, in some cases the manual trigger is ignored
                            For example: During bootup if GetStatus callback gives the status
                            as WAITING_FOR_SERVER the manual trigger is ignored.Modified the
                            code so that the timers are cancelled and manual provision triggered
                            if the active timers are of type random or retry
                        *************************************************************************/

                        GetProvisionInfoIndexFromHandle(prov_handle, &prov_index);
                        if ((provision_alarm_info[prov_index].alarm_handle != SYSTEMALARM_HANDLE_ILLEGAL) &&
                            ((provision_alarm_info[prov_index].timer_pld.timer_type == TIMER_TYPE_PROVISIONING_TRIGGER)||
                             (provision_alarm_info[prov_index].timer_pld.timer_type == TIMER_TYPE_PROVISION_RETRY)))
                        {
                            CancelTimer(prov_info_ptr->prov_handle);
                            StartProvisioningImmediate(prov_info_ptr);
                        }
                        else
                        {
                            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "No Action required on these states, state %d",prov_info_ptr->state));
                        }
                    }
                    break;

                    default :
                        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Wrong State, state : %d",prov_info_ptr->state));
                        Provision_NotifyStatus(provisioning_name,
                                               PROVISIONING_STATUS_NOT_OK,
                                               PROVISON_PLATFORM_ERROR_CODE_UNKNOWN);

                    break;
                }
            }
            else
            {
                PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Could not fetch prov info from handle"));
                Provision_NotifyStatus(provisioning_name,
                                       PROVISIONING_STATUS_NOT_OK,
                                       PROVISON_PLATFORM_ERROR_CODE_UNKNOWN);
            }
        }
        else
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                              "Not able to find the matching entry in Provision DB for the given provision type"));

            Provision_NotifyStatus(provisioning_name,
                                   PROVISIONING_STATUS_NOT_OK,
                                   PROVISON_PLATFORM_REQ_PROV_TYPE_NOT_MATCHING);
        }
    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Task Msg NULL"));
    }

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit"));
}

/*
 * @brief   Trigger request to paltform to check if DRM update is needed
 *
 * @param   prov_handle - Handle
 *
 * @return  None
 */
static void GetProvisionUpdateReqStatus(PROVISION_HANDLE prov_handle)
{
    STATUS status = NOT_OK;
    PROVISIONING_INFO* prov_info_ptr = NULL;

    GetProvisionInfoFromHandle(prov_handle, &prov_info_ptr);

    if(prov_info_ptr != NULL)
    {
        status = Provision_PlatformGetUpdateInfo(prov_info_ptr->provisioning_name);
        if (status == PROVISION_STATUS_FAILED)
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                            "Platform API to get update status returned failure..Trigger provision ..."));
        }
        else
        {
            /* Trigger callback monitor timer Get Update status xprov lib call */
            StartTimer(prov_info_ptr->prov_handle, TIMER_TYPE_XPROV_ASYNC_RESP_GET_STATUS);
        }
    }
}


/******************************************************************************
 * @brief   Takes corresponding action according to the provision
 *          update info given by platform
 *
 * @param   prov_status_pld_ptr - provision status payload from platform
 *          prov_handle - provision handle
 *
 * @return  None
 ******************************************************************************/
static void HandleProvisionUpdateNotification(PL_PROV_STATUS_CB* prov_status_pld_ptr, PROVISION_HANDLE prov_handle)
{
    PROVISIONING_INFO* prov_info_ptr = NULL;
    PROVISION_STATUS status = PROVISION_STATUS_FAILED;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));

    if (prov_status_pld_ptr != NULL)
    {
        GetProvisionInfoFromHandle(prov_handle, &prov_info_ptr);
        if (prov_info_ptr != NULL)
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                "Update info given by platform %d!!",prov_status_pld_ptr->provision_status));

            if (prov_status_pld_ptr->provision_status == XPROV_PROVISIONING_STATUS_OK)
            {
                prov_info_ptr->state = STATE_COMPLETE;
                prov_info_ptr->status = PROVISIONING_STATUS_OK;
                prov_info_ptr->interim_prov_status = PROVISIONING_STATUS_OK;
                f_provision_update_completed = TRUE;

                prov_info_ptr->error_code = prov_status_pld_ptr->provision_status;

                PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Provisioning Update status OK .....!!"));
            }
            else if (prov_status_pld_ptr->provision_status == XPROV_PROVISIONING_STATUS_DRM_NEED_UPDATE)
            {
                if(f_provision_update_completed == TRUE)
                {
                    f_provision_update_completed = FALSE;
                }
                else
                {
                    /*Cache the status before starting update*/
                    prov_info_ptr->cache_error_code = prov_info_ptr->error_code;
                    prov_info_ptr->cache_status = prov_info_ptr->status;
                    prov_info_ptr->state = STATE_START_PROVISIONING;
                    prov_info_ptr->status = PROVISIONING_STATUS_NOT_OK;
                    prov_info_ptr->interim_prov_status = PROVISIONING_STATUS_NOT_OK;
                    f_provision_update_started = TRUE;
                    if (OK == ValidateNWStatus())
                    {
                        /* Start the Random timer for trigerring the provisioning*/
                        StartTimer(prov_handle, TIMER_TYPE_PROVISIONING_TRIGGER);
                    }
                    else
                    {
                        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,"NW down..Provisioning will start after NW recovers!!"));
                    }
                }
            }
            else
            {
                prov_info_ptr->error_code = PROVISON_PLATFORM_ERROR_CODE_SYSTEM_ERROR;
                PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                                "Invalid prov status payload passed from platform..!!"));
            }
        }
        else
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                            "Could not fetch the provision update info from given handle..!!"));
        }
    }
    else
    {
        prov_info_ptr->error_code = PROVISON_PLATFORM_ERROR_CODE_SYSTEM_ERROR;

        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                        "Invalid prov status payload passed from platform..!!"));
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit ..!!"));
}

/******************************************************************************
 * @brief   Provision_InvalidateCache Invalidates the caches status and error code
 *
 * @param   provisioning_name -input provision name
 *
 * @return  void
 *****************************************************************************/
void Provision_InvalidateCache(uint8_t* provisioning_name)
{
    PROVISION_HANDLE prov_handle = PROVISON_HANDLE_INVALID;
    PROVISIONING_INFO* prov_info_ptr = NULL;

    if(provisioning_name != NULL)
    {
        GetHandleFromProvisionName(provisioning_name, &prov_handle);
        GetProvisionInfoFromHandle(prov_handle, &prov_info_ptr);
        if (prov_info_ptr != NULL)
        {
            prov_info_ptr->cache_status = PROVISIONING_STATUS_UNKNOWN;
            prov_info_ptr->cache_error_code = PROVISON_PLATFORM_ERROR_UNDEFINED;

            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "invalidating cache ..!!"));
        }
    }
}
/******************************************************************************
 * @brief   Provision_CheckUpdateCompletion checks if update is completed
 *
 * @param   None
 *
 * @return  void
 *****************************************************************************/
BOOLEAN Provision_CheckUpdateCompletion(void)
{
    return f_provision_update_completed;
}

/******************************************************************************
 * @brief   Gets the time left for provisioning to get started
 *
 * @param   provisoning_name(in) - Provisioning type for which the status to be fetched
 *          time_to_prov (out)- time (in milliseconds) to start provisioning.
 *          prov_errcode - specific errorcode for failure case
 *
 * @return  None
 ******************************************************************************/
STATUS Provision_GetTimeToProvisionStart(const uint8_t* provisoning_name, uint32_t* time_to_prov)
{
    PROVISION_HANDLE prov_handle = PROVISON_HANDLE_INVALID;
    uint32_t prov_info_ind = PROVISON_INDEX_INVALID;
    PROVISIONING_INFO* provisioning_info_ptr = NULL;
    STATUS status = NOT_OK;
    UBYTE error=0;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));

    if((provisoning_name != NULL) && (time_to_prov !=NULL))
    {
        OSSemPend(f_provision_getstatus_sync_sem, 0, &error);
        GetHandleFromProvisionName(provisoning_name,&prov_handle);
        if (prov_handle != NULL)
        {
            GetProvisionInfoIndexFromHandle(prov_handle, &prov_info_ind);
            GetProvisionInfoFromHandle(prov_handle, &provisioning_info_ptr);
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                            "state [%d]",provisioning_info_ptr->state));
            if(f_manual_prov_triggered == TRUE)
            {
                /*
                ** Manual Provisioning is in progress since it can be triggered at any stage
                ** and timer may/may not be invalid at that point of time
                */
                *time_to_prov = 0;
                status = OK;
                PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                            "Manual provisiong is in progress..!!"));
            }
            else if((provisioning_info_ptr->state == STATE_STOPPED) || (provisioning_info_ptr->state == STATE_COMPLETE))
            {
                if(provision_alarm_info[prov_info_ind].alarm_handle != SYSTEMALARM_HANDLE_ILLEGAL)
                {
                    *time_to_prov = provision_alarm_info[prov_info_ind].timer_pld.time_in_ticks;
                }
                else
                {
                    *time_to_prov = PROVISON_INVALID_TIME;
                    PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                            "No timer in progress..!!"));
                }
                status = OK;
            }
            else if (provisioning_info_ptr->state == STATE_START_PROVISIONING)
            {
                *time_to_prov = provision_alarm_info[prov_info_ind].timer_pld.time_in_ticks;
                status = OK;
            }
            else
            {
                /* Provisioning is in progress*/
                *time_to_prov = 0;
                status = OK;
            }
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                            "Time in ticks at which prov will start [%u] curr time in ticks[%ld]",*time_to_prov,OSTimeGet()));
        }
        OSSemPost(f_provision_getstatus_sync_sem);
    }
    return status;

}

static void HandleAppStateChange(void *payload)
{
    uint8_t* provisioning_name = NULL;
    PL_PROVISION_TASK_MSG *msg_ptr = payload;
    PROVISION_INFO_APP_ID app_id = PROVISION_INFO_APP_INVALID;
    PROVISION_APP_STATE app_state = 0;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry"));

    if (msg_ptr != NULL)
    {
        provisioning_name = msg_ptr->event_pld.app_state_pld.provisioning_name;
        app_id = msg_ptr->event_pld.app_state_pld.app_id;
        app_state = msg_ptr->event_pld.app_state_pld.app_state;
        Provision_SetAppState(app_id,app_state,provisioning_name);
    }
}

/******************************************************************************
 * @brief   This api sets the OTT app state to the provisioning module
 *
 * @param   app_id(in) - OTT app id
 *          app_state (in)- state of OTT app
 *
 * @return  None
 ******************************************************************************/
void Provision_SetAppState(PROVISION_INFO_APP_ID app_id,PROVISION_APP_STATE app_state,uint8_t* provisioning_name)
{
    bool any_active_app = FALSE;

    if ((app_id != PROVISION_INFO_APP_INVALID) && (app_id != PROVISION_INFO_APP_MAX) && (provisioning_name != NULL))
    {
        f_provision_app_state[app_id] = app_state;
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                            "app id [%d] state [%d] app_name[%s]!!",app_id,app_state,provisioning_name));

        /*
        ** If provision update is completed we do not need any action on app state change
        ** we will just update the app state to be used later if needed.
        */
        if(FALSE == f_provision_update_completed)
        {
            /*
            ** In case user triggers app launch and exit and when DRM update is needed, we need to check for
            ** flag f_provision_wait_for_app_termination, as when app moves from active to killed state
            ** that time we do not want to provision to started immideiately
            */
            if((f_provision_app_state[app_id] == PROVISION_APP_STATE_KILLED) &&
                                (TRUE == f_provision_wait_for_app_termination))
            {
                /* In case of multiple apps in suspend mode need to confirm all apps are killed*/
                if(FALSE == CheckForActiveApps())
                {
                    f_provision_wait_for_app_termination = FALSE;
                    ProvisionRequestHandler(f_provision_handle_for_update);
                }
                else
                {
                    PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                                "Need to wait further for some more apps",app_id,app_state));
                }
            }

            else if(f_provision_app_state[app_id] == PROVISION_APP_STATE_ACTIVE_IN_PROGRESS)
            {
                /*
                ** AFM sends PROVISION_APP_STATE_ACTIVE_IN_PROGRESS followed by PROVISION_APP_STATE_ACTIVE,
                ** sometimes we see before the below code execution app is launched, so insted of handling active event
                ** PROVISION_APP_STATE_ACTIVE_IN_PROGRESS event is handled
                */
                Provision_HandleAppLaunch(provisioning_name);
            }

            else if ((TRUE == f_prov_timer_need_restart) && ((f_provision_app_state[app_id] == PROVISION_APP_STATE_KILLED)
                                                         || (f_provision_app_state[app_id] == PROVISION_APP_STATE_SUSPENDED)))
            {
                /*
                ** The below code is to handle user triggered app exit scenario.
                ** After bootup without any user intervention when provisioning starts suspended apps
                ** will be killed , so we need to check f_prov_timer_need_restart flag
                */
                Provision_HandleAppExit(provisioning_name);
            }
        }
    }
}

/******************************************************************************
 * @brief   On manual app launch it cancels any active timer for provisiong
 *
 * @param   provisoning_name(in) - Provisioning type for which the status to be fetched
 *
 * @return  void
 ******************************************************************************/
void Provision_HandleAppLaunch(const uint8_t* provisioning_name)
{
    uint32_t prov_index = 0;
    PROVISION_HANDLE  prov_handle = PROVISON_HANDLE_INVALID;
    PROVISIONING_INFO* prov_info_ptr = NULL;

    if(provisioning_name != NULL)
    {
        GetHandleFromProvisionName(provisioning_name, &prov_handle);

        if (prov_handle != PROVISON_HANDLE_INVALID)
        {
            GetProvisionInfoFromHandle(prov_handle, &prov_info_ptr);

            GetProvisionInfoIndexFromHandle(prov_handle, &prov_index);
            if ((provision_alarm_info[prov_index].alarm_handle != SYSTEMALARM_HANDLE_ILLEGAL) &&
                ((provision_alarm_info[prov_index].timer_pld.timer_type == TIMER_TYPE_PROVISIONING_TRIGGER)||
                 (provision_alarm_info[prov_index].timer_pld.timer_type == TIMER_TYPE_PROVISION_RETRY)))
            {
                /*
                ** Since user is manually launching the app we are cancelling
                ** provisioning timer. This timer will be started again on exiting app.
                */
                f_prov_timer_need_restart = TRUE;
                CancelTimer(prov_info_ptr->prov_handle);
                PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                  "Provisioning Timer cancelled !!"));
            }
        }
        else
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                              "Not able to find the matching entry in Provision DB for the given provision type"));
        }
    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                          "Invalid provision type !!"));
    }

}
/******************************************************************************
 * @brief   On exiting from App check if update is pending restart the timer
 *
 * @param   provisoning_name(in) - Provisioning type for which the status to be fetched
 *
 * @return  OK on success, NOT_OK on failure
 ******************************************************************************/
void Provision_HandleAppExit(const uint8_t* provisioning_name)
{
    PROVISION_HANDLE  prov_handle = PROVISON_HANDLE_INVALID;
    PROVISIONING_INFO* prov_info_ptr = NULL;

    if(provisioning_name != NULL)
    {
        GetHandleFromProvisionName(provisioning_name, &prov_handle);

        if (prov_handle != PROVISON_HANDLE_INVALID)
        {
            GetProvisionInfoFromHandle(prov_handle, &prov_info_ptr);

            /*
            ** If update is needed then we will reset and start fresh. Below condition will help
            ** to avoid call to CleanupAndRestart when app is exited before start of
            ** manual provisioning in future
            */
            if(TRUE == f_provision_update_started)
            {
                PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                  "Update pending cleanup and restart timer !!"));
                f_prov_timer_need_restart = FALSE;
                CleanupAndRestart(prov_info_ptr);
            }
        }
    }
}


/******************************************************************************
 * @brief   This api checks the global array which holds the apps state
 *
 * @param   void
 *
 * @return  TRUE - if any app is active
 *          FALSE -if none of the apps are active
 ******************************************************************************/
static bool CheckForActiveApps(void)
{
    int app_cnt = 0;
    bool active_app = FALSE;

    for(app_cnt = 0; app_cnt < PROVISION_INFO_APP_MAX;app_cnt++ )
    {
        if(f_provision_app_state[app_cnt] != PROVISION_APP_STATE_KILLED)
        {
            active_app = TRUE;
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                            "Active app id[%d] state [%d]",app_cnt,f_provision_app_state[app_cnt]));
            break;
        }
    }

    PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,"is any app active [%d]",active_app));
    return active_app;
}



