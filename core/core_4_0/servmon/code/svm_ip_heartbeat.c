/*****************************************************************************
*  Copyright (c) 2013  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        		:  Core version 4.0
*  Task/Module Name    	:  Module to check the heart beat of the Gatway router.
*  File Name           		:  svm_ip_heartbeat.c
*  Author              			:  Sreenath R
*  Originated          		:  17 July 2014
*
*  Description         		:  This module will re initialize the IP stack if the STBs subsequent ping 
*						to the router  is not successful.
*
******************************************************************************/

/* General includes */
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"
#include "device.h"

/* HDI includes */
#include "hditype.h"
#include "hdievent.h"


/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apixdbg.h"
#include "apirtc.h"
#include "apiofs.h"
#include "apievent.h"
#include "locator.h"
#include "apisienq.h"
#include "apicontext.h"


/* Intermodule includes */
#include "coretask.h"
#include "xt_t048.h"
#include "svmevent.h"
#include "database.h"
#include "sienq.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "xconn.h"
#include "rtc.h"
#include "netutils.h"
#include "coredbg.h"
#include "iface_config.h"
#include "ip_util.h"
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "svmdiags.h"
#include "svmmain.h"
#include "ipsthdlr.h"
#include "svm_ip_heartbeat.h"
#include "ipevent.h"

/********************************* Local Macros *******************************/
#define IPV4_ADDR_OCTET_CNT                         (4)
#define IPV4_ADDR_MAX_LEN                           (20)
#define BYTE_0_MASK                                 (0x000000FF)
#define BYTE_1_MASK                                 (0x0000FF00)
#define BYTE_2_MASK                                 (0x00FF0000)
#define BYTE_3_MASK                                 (0xFF000000)

#ifndef SETTLE_HEARTBEAT_INTERVAL
#define SETTLE_HEARTBEAT_INTERVAL                     (10U * TIMER_TICKS_PER_SEC)     /* This timer is for system to settle down after IP acquisition */
#endif

#ifndef HEARTBEAT_INTERVAL
#define HEARTBEAT_INTERVAL                    (5U * TIMER_TICKS_PER_SEC)      /* Time between the successive ping to the router */
#endif

#ifndef GATEWAY_PING_TIME_OUT
#define GATEWAY_PING_TIME_OUT                                (2)    /* Time out in Seconds */
#endif

#ifndef GATEWAY_PING_MAX_RETRIES
#define GATEWAY_PING_MAX_RETRIES                             (1)
#endif

#define IS_HEARTBEAT_ACTIVATED() if ((f_heartbeat_enabled) && (f_ip_acquired) && (f_dhcp_enabled))

/********************************* Local Structures ***************************/
typedef struct _SVM_PL_PING_REQUEST
{
    PING_HANDLE request_handle;
    ULONG round_trip_time;
    PING_STATUS ping_status;
    PING_ERROR_CODE error_code;
} SVM_PL_PING_REQUEST;

/*************************** Static Data **************************************/
static ULONG f_ping_timer_id = INVALID_TIMER_ID;
static PING_HANDLE f_ping_handle = 0;
static BOOLEAN f_ip_acquired = FALSE;
static BOOLEAN f_heartbeat_enabled = FALSE;
static BOOLEAN f_dhcp_enabled = FALSE;
/****************************Static Functions Declaration *********************/
static void PingRequestStatusCB(_in_ PING_HANDLE request_handle,
                           _in_ ULONG round_trip_time,
                           _in_ PING_STATUS ping_status,
                           _in_ PING_ERROR_CODE error_code);
static void HandlePingFailure(void);
static STATUS GetDefaultGatewayIpAddress(_out_ UBYTE *iface_str_IpAddress);
static void TriggerHeartBeatOperation(void);


/**************************** Global Function Declaration ********************/
STATUS EnableHeartbeatOperation(BOOLEAN enabled)
{
    if (f_heartbeat_enabled != enabled)
    {
        f_heartbeat_enabled = enabled;
        CORE_DBG_HB((CORE_SEVERITY_NONE, INS_FILE_LINE, "EnableHeartbeatOperation","Heartbeat enable status [%d] ", 
              enabled));
        TriggerHeartBeatOperation();
    }
    else
    {
        CORE_DBG_HB((CORE_SEVERITY_NONE, INS_FILE_LINE, "EnableHeartbeatOperation","Trying to set the same state [%d] ", 
              enabled));

    }
    return OK;
}

/*******************************************************************************
 *  Function Name : ActionNWIPStatusHandler
 *  Description   : This function will be called when there is any change in IP status.
 *  Parameters    : [IN] ip_status
 *  Changes       :
 *  Return        : OK
 *
 ******************************************************************************/
STATUS ActionNWIPStatusHandler(SHORT ip_status)
{
    UBYTE iface_name[MAX_IFACE_NAME_LENGTH] = {0};
    STATUS status = ERROR;
    UBYTE no_of_interfaces = 0;
    UBYTE **interfaceList = NULL;
    USHORT cnt = 0;
    CORE_DBG_HB((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionNWIPStatusHandler","Entry"));

    if (ip_status == NU_IP_EV_IPADDR_NEW_IP)
    {
        f_ip_acquired = TRUE;
        f_dhcp_enabled = TRUE;

        status = GetDefaultIfaceName(iface_name);
        if (status == OK)
        {
            CLIENT_GetConfiguredNetworkInterfacesForHBM(&no_of_interfaces, &interfaceList);
            for(cnt = 0; cnt < no_of_interfaces; cnt++)
            {
                if (strcmp(iface_name, interfaceList[cnt]) == 0)
                {
                    TriggerHeartBeatOperation();
                    break;
                }
            }
            if (cnt == no_of_interfaces)
            {
                CORE_DBG_HB((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionNWIPStatusHandler",
                    "Current iface is not matching with configured interface, hence not starting HB"));
            }
        }

    }
    else if ((ip_status == NU_IP_EV_CARRIER_LOST) || (ip_status == NU_IP_STATUS_ERROR) ||
                 (ip_status == NU_IP_STATUS_UNKNOWN))
    {
        f_ip_acquired = FALSE;
        TriggerHeartBeatOperation();
    }
    else if (ip_status == NU_IP_EV_IPADDR_NEW_STATIC_IP)
    {
        f_ip_acquired = TRUE;
        f_dhcp_enabled = FALSE;
        TriggerHeartBeatOperation();              /* TriggerHeartBeatOperation() invoked to clear the timer and not to start heart beat operation */
    }

    CORE_DBG_HB((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionNWIPStatusHandler","Exit"));

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : ActionPingPollTimerExpired
 *  Description   : This function will ping the gateway router and trigger a timer to get it called again.
 *                       In case of ping failure the successive ping failure counter will be incremented
 *
 *  Parameters    : [IN]: payload
 *  Changes       :
 *  Return        : OK - On success
 *                    : NOT_OK - On failure
 *
 ******************************************************************************/
STATUS ActionPingPollTimerExpired(void *payload)
{
    STATUS status = NOT_OK;
    UBYTE default_gateway_ip_addr[IPV4_ADDR_MAX_LEN]  = {0};
    ULONG timer_delay = 0;

    CORE_DBG_HB((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionPingPollTimerExpired","Entry"));

    IS_HEARTBEAT_ACTIVATED()
    {
        status = GetDefaultGatewayIpAddress(default_gateway_ip_addr);
        if (OK == status)
        {
            CORE_DBG_HB((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionPingPollTimerExpired","Default Gateway IP Addr: [%s]", 
                default_gateway_ip_addr));

            /* Issue the ping command for the default gateway. */
            status = PingRemoteHost((BYTE *)default_gateway_ip_addr, GATEWAY_PING_TIME_OUT, GATEWAY_PING_MAX_RETRIES,
                            PingRequestStatusCB, &f_ping_handle,DEVICE_ANY);

            if (OK != status)
            {
                CORE_DBG_HB((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ActionPingPollTimerExpired","PingRemoteHost() failed!! [%d]", 
                    status));
            }
        }
        else
        {
            CORE_DBG_HB((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ActionPingPollTimerExpired","Failed to get the Default Gateway info!!!!!"));
        }
    }
    else
    {
        CORE_DBG_HB((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ActionPingPollTimerExpired","HB ststus [%d] IP acquisition ststus [%d]",
            f_heartbeat_enabled, f_ip_acquired));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : ActionPingResponseHandler
 *  Description   : This function will validate the ping response. In case of failure 
 *                       the successive ping failure counter will be incremented
 *
 *  Parameters    : [IN]: payload
 *  Changes       :
 *  Return        : OK
 *
 ******************************************************************************/
STATUS ActionPingResponseHandler(void *payload)
{
    SVM_PL_PING_REQUEST *svm_pl_ip_ping_status = (SVM_PL_PING_REQUEST *)payload;

    CORE_DBG_HB((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionPingResponseHandler","Entry"));

    CORE_DBG_HB((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionPingResponseHandler","ping_status[%d], error_code[%d]",
        svm_pl_ip_ping_status->ping_status, svm_pl_ip_ping_status->error_code));

    CORE_DBG_HB((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionPingResponseHandler","HB ststus [%d] IP acquisition ststus [%d]",
        f_heartbeat_enabled, f_ip_acquired));

    IS_HEARTBEAT_ACTIVATED()
    {
        if ((PING_STATUS_NOT_OK == svm_pl_ip_ping_status->ping_status) || (PING_ERROR_NONE != svm_pl_ip_ping_status->error_code))
        {
            if (svm_pl_ip_ping_status->request_handle == f_ping_handle)
            {
                HandlePingFailure();
            }
        }
        else
        {
            (void)TimerSetTimerEx(&f_ping_timer_id, HEARTBEAT_INTERVAL, SVM_EV_QUEUE, SVM_TASK,
                            SVM_TASK, SVM_EV_BG_PING_POLL_TIMER_EXPIRED);
        }
    }

    CORE_DBG_HB((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionPingResponseHandler","Exit"));
    return OK;
}

/*************************** Static methods. *****************************************/
static void TriggerHeartBeatOperation(void)
{
    /* Start the heart beat functionality only if CA has enabled Proximity and 
       if the IP connection status is proper. */
    IS_HEARTBEAT_ACTIVATED()
    {
        if (INVALID_TIMER_ID != f_ping_timer_id)
        {
            /* Clear the previously started timer. */
            TimerClearTimerEx (SVM_TASK, f_ping_timer_id);
            f_ping_timer_id = INVALID_TIMER_ID;
        }

        CORE_DBG_HB((CORE_SEVERITY_NONE, INS_FILE_LINE, "TriggerHeartBeatOperation","Going to start HB operation"));

        /* After IP Acquisition and Proximity enable, set a timer of 10 seconds for system to settle down 
           before starting the heartbeat activity. */
        CORE_DBG_HB((CORE_SEVERITY_NONE, INS_FILE_LINE, "TriggerHeartBeatOperation","Setting %d secs timer",
            (SETTLE_HEARTBEAT_INTERVAL/TIMER_TICKS_PER_SEC)));

        (void)TimerSetTimerEx(&f_ping_timer_id, SETTLE_HEARTBEAT_INTERVAL, SVM_EV_QUEUE, SVM_TASK,
                            SVM_TASK, SVM_EV_BG_PING_POLL_TIMER_EXPIRED);

        CORE_DBG_HB((CORE_SEVERITY_NONE, INS_FILE_LINE, "TriggerHeartBeatOperation","Timer Handle: [0X%x]", f_ping_timer_id));
    }
    else 
    {
        /* Either heartbeat module is disabled or ip loss happened, hence clearing the state */
        if (INVALID_TIMER_ID != f_ping_timer_id)
        {
            /* Clear the previously started timer. */
            TimerClearTimerEx (SVM_TASK, f_ping_timer_id);
            f_ping_timer_id = INVALID_TIMER_ID;
        }
        CORE_DBG_HB((CORE_SEVERITY_NONE, INS_FILE_LINE, "TriggerHeartBeatOperation","HB operation stopped"));
    }
}

/*******************************************************************************
 *
 *  Function Name : PingRequestStatusCB
 *  Description   : Registered function for ping status notification.
 *
 *  Parameters    : [IN]: request_handle
 *                         [IN]: round_trip_time
 *                         [IN]: ping_status
 *                         [IN]: error_code
 *  Returns       : void
 *
 ******************************************************************************/
static void PingRequestStatusCB(_in_ PING_HANDLE request_handle,
                           _in_ ULONG round_trip_time,
                           _in_ PING_STATUS ping_status,
                           _in_ PING_ERROR_CODE error_code)
{
    SVM_PL_PING_REQUEST pl_ip_ping_status = {0};
    OS_STATUS post_status = NOT_OK;

    CORE_DBG_HB((CORE_SEVERITY_NONE, INS_FILE_LINE, "PingRequestStatusCB","ping_handle[%d], round_trip_time[%d]",
        request_handle, round_trip_time));
    CORE_DBG_HB((CORE_SEVERITY_NONE, INS_FILE_LINE, "PingRequestStatusCB","ping_status[%d], error_code[%d]",
        ping_status, error_code));

    pl_ip_ping_status.request_handle = request_handle;
    pl_ip_ping_status.ping_status = ping_status;
    pl_ip_ping_status.round_trip_time = round_trip_time;
    pl_ip_ping_status.error_code = error_code;

    /* Post to SVM task and release the NetUtil task */
    post_status = OSQEasyPost((void *)&pl_ip_ping_status, sizeof(pl_ip_ping_status), SVM_EV_QUEUE,
                 OSGetTaskID(), SVM_TASK, SVM_EV_PING_RESPONSE_STATUS);

    if (post_status != OK)
    {
        CORE_DBG_HB((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "PingRequestStatusCB","OSQEasyPost() failed!!!"));
    }
}

/*******************************************************************************
 *
 *  Function Name : HandlePingFailure
 *  Description   :    This function will handle ping failure. On reaching maximum ping failure the function will re initialize the IP stack.
 *                          If it has not reached the maximum count it will increase the ping frequency.
 *
 *  Parameters    : None
 *  Returns       : void
 *
 ******************************************************************************/
static void HandlePingFailure(void)
{
    OOB_CONFIG_PARAM oob_cfg_param = {0};

    CORE_DBG_HB((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "HandlePingFailure", "Entry"));

    /* Clear the timer and re initilise the IP stack */
    (void)TimerClearTimerEx (SVM_TASK, f_ping_timer_id);
    f_ping_timer_id = INVALID_TIMER_ID;

    /* Since re-initializing the ip stack, unset ip acquired status to FALSE. */
    f_ip_acquired = FALSE;

    if(OS_NO_ERR == OSQEasyPost(NULL,
                                0,
                                IP_EV_QUEUE,
                                OSGetTaskID(),
                                IP_TASK,
                                IP_EV_GATEWAY_CONN_FAILED))
    {
        CORE_DBG_HB((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "HandlePingFailure",
            "OSQEasyPost(IP_EV_GATEWAY_CONN_FAILED) failed !!!"));
    }
}

static STATUS GetDefaultGatewayIpAddress(_out_ UBYTE *iface_str_IpAddress)
{
    STATUS ret_status = NOT_OK;
    UBYTE octet_byte[IPV4_ADDR_OCTET_CNT] = {0};
    DIAGNOSTIC_PARAMETER diagnostic_parameter = {0};

    ret_status = COREGetDiagnosticParameter(STB_NI_DEFAULT_GATEWAY, &diagnostic_parameter);
    if((ret_status == OK) && (IPV4_ADDRESS_TYPE == diagnostic_parameter.ip_address.type))
    {
        octet_byte[0] = (diagnostic_parameter.ip_address.address.IPv4_Address & BYTE_0_MASK);
        octet_byte[1] = ((diagnostic_parameter.ip_address.address.IPv4_Address & BYTE_1_MASK) >> 8);
        octet_byte[2] = ((diagnostic_parameter.ip_address.address.IPv4_Address & BYTE_2_MASK) >> 16);
        octet_byte[3] = ((diagnostic_parameter.ip_address.address.IPv4_Address & BYTE_3_MASK) >> 24);

        sprintf((char*)iface_str_IpAddress,"%d.%d.%d.%d",octet_byte[0],octet_byte[1],octet_byte[2],octet_byte[3]);
    }
    else
    {
        CORE_DBG_HB((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetDefaultGatewayIpAddress","Calling COREGetDiagnosticParameter() Failed"));
    }

    return ret_status;
}

