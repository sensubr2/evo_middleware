/*****************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************/
/******************************************************************************
*
*  Project Name        :  Evolution CD
*  Task/Module Name    :  helper utilities for upnp
*  File Name           :  upnp_utils.h
*  Author              :  Sujit P
*
*  Description         :  Currently only Network related calls for IP / MAC address
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
#ifndef __UPNP_UTILS_H
#define __UPNP_UTILS_H
/* ANSI includes */
#include <string.h>

/* General ncludes */
#include "type.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "api_upnp.h"
#include "device.h"             /*for apisvm*/
#include "xtvtypes.h"           /* for apisvm*/
#include "apisvm.h"             /* for netutils..INTERFACE_TYPE*/
#include "netutils.h"

/* Netwrk Wrap includes */
#include "nwtype.h"
#include "nwapi.h"

#define UPNP_MGR_MAX_STR_LEN    (256)  /*!< @brief Maximum Length of string */


#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
#define PREFERRED_INTERFACE_UPNP_TRAFFIC "wlan0"
#endif

typedef enum _UPNP_MGR_EVENT_tag
{
    UPNP_MGR_EV_UNDEF,
    UPNP_MGR_EV_INIT,
    UPNP_MGR_EV_IPADDR_NEW_IP,
    UPNP_MGR_EV_IPADDR_NEW_STATIC_IP,
    UPNP_MGR_EV_CARRIER_LOSS,
    UPNP_MGR_EV_CONTROL_SERVICE,
    UPNP_MGR_EV_SYNC_RETURN,
    UPNP_MGR_EV_CONTROL_CP_OPERATION, /*CQ01461482*/
    UPNP_MGR_EV_STATUS_UPDATE,
#if 0
    UPNP_MGR_EV_IP_ACQ_IN_PROGRESS,
#endif
    UPNP_MGR_EV_DECIDE_SRS_BOOKING_SERVER,
    UPNP_MGR_EV_SUB_INTERFACE_DETECTED,
}UPNP_MGR_EVENT;

typedef enum _UPNP_MGR_STATE_tag
{
    UPNP_MGR_STATE_UNDEF,
    UPNP_MGR_STATE_INIT,
    UPNP_MGR_STATE_STOPPED,
    UPNP_MGR_STATE_RUNNING
}UPNP_MGR_STATE;

/* Payload for the event UPNP_MGR_EV_CONTROL_SERVICE */
typedef struct _pl_control_upnp_service
{
    UPNP_SERVICES UPnPService;
    BOOLEAN enable_disable_flag;
}PL_CONTROL_UPNP_SERVICE;

/* Payload for the Sync response from UPNP_MGR task */
typedef struct _upnp_mgr_task_sync_pl
{
    STATUS status;
}UPNP_MGR_TASK_SYNC_PL;

/*CQ01461482: ENABLE_BG_UPNP_OPERATION*/
typedef struct _upnp_bg_discovery_operation
{
    BOOLEAN in_use;
    ULONG session_id;
    ULONG pbag_id;
} UPNP_CP_BG_DISCOVERY_INFO;

typedef struct _upnp_cp_opr_event_msg_data
{
    void * data_ptr;
    ULONG  data_size;
}UPNP_CP_OPERATION_MSG_DATA;

typedef struct _upnp_cp_opr_event_payload
{
    UPNP_CP_OPERATION_CMD opr_cmd;
    UPNP_CP_OPERATION_MSG_DATA  msg_data;
}UPNP_CP_OPERATION_EVENT_MSG_PL;

typedef struct _upnp_client_operation_handler
{
    UPNP_CP_OPERATION *  appl_opr_data;
    UPNP_CP_OPERATION_EVENT_MSG_PL * p_payload;
}UPNP_CLIENT_OPR_HDLR;

typedef struct _upnp_client_navigator_disc_cb_
{
    USHORT upnp_error_code;
    ULONG device_number;
    ULONG discovery_session_handle;
    USHORT ntfy_type;
}UPNP_CLIENT_NAVIGATOR_DISC_CB;

typedef struct _upnp_client_booking_server_info
{
    ULONG     device_number;                                            /* Device Number given by Navigator */
    UBYTE     friendly_name[MAX_UPNP_DEVICE_FRIENDLY_NAME_BUF_SIZE];    /* friendly name for device */
    UBYTE     udn[MAX_UPNP_DEVICE_UDN_BUF_SIZE];                        /* udn of the device*/
} UPNP_CLIENT_BOOKING_SERVER_INFO;

/******************************************************************************
 *  Function Name : UPNP_MGR_Init
 *****************************************************************************/
 /*!
 *  \brief        : create task and queues and all other necessary support
 *
 *  \param[in]    : void
 *
 *  \return       : OK/ NOT_OK.
 *
 *****************************************************************************/

STATUS UPNP_MGR_Init(void);
/******************************************************************************
 *  Function Name : UPNPMgrManagerTask
 *****************************************************************************/
 /*!
 *  \brief        : task function for UPNP Manager.
 *
 *  \param[in]    : pData (for future use)
 *
 *  \return       :
 *
 *****************************************************************************/

void UPNPMgrManagerTask(void *pdata);


/******************************************************************************
 *  Function Name : UPNP_MGR_InitUPNPComponents
 *****************************************************************************/
 /*!
 *  \brief        : UPNP_MGR_InitUPNPComponents intiatizes SSM_UPNP, RUM
 *
 *  \param[in]    : void
 *
 *  \return       :
 *
 *****************************************************************************/

STATUS UPNP_MGR_InitUPNPComponents(void);

/******************************************************************************
 *  Function Name : UPNP_MGR_InitStateHandler
 *****************************************************************************/
 /*!
 *  \brief        : UPNP_MGR_InitStateHandler handles events in INIT state
 *
 *  \param[in]    : task_ev- event to handle
 *              payload - payload for event if any
 *
 *  \return       :
 *
 *****************************************************************************/

STATUS UPNP_MGR_InitStateHandler(ULONG task_ev, void * payload);

/******************************************************************************
 *  Function Name : UPNP_MGR_StartStateHandler
 *****************************************************************************/
 /*!
 *  \brief        : UPNP_MGR_RunningStateHandler handles events in RUNNING state
 *
 *  \param[in]    : task_ev- event to handle
 *              payload - payload for event if any
 *
 *  \return       :
 *
 *****************************************************************************/

STATUS UPNP_MGR_RunningStateHandler(ULONG task_ev, void * payload);
/******************************************************************************
 *  Function Name : UPNP_MGR_StopStateHandler
 *****************************************************************************/
 /*!
 *  \brief        : UPNP_MGR_StopStateHandler handles events in STOP state
 *
 *  \param[in]    : task_ev- event to handle
 *              payload - payload for event if any
 *
 *  \return       :
 *
 *****************************************************************************/

STATUS UPNP_MGR_StopStateHandler(ULONG task_ev, void * payload);

/******************************************************************************
 *  Function Name : UpnpMgrNetworkCB
 *****************************************************************************/
 /*!
 *  \brief        : Callback invoked from network utils to inform of network status change.We will
 *            post message to UPNP_MGR context to process this.
 *  \param[in]    : interface_type - "eth0": for now
 *              new_status - network status as defi ned in netutils.h
 *
 *  \return       :
 *
 *****************************************************************************/

STATUS UpnpMgrNetworkCB(NU_INTERFACE_TYPE interface_type, NU_IP_STATUS new_status);




/******************************************************************************
 *  Function Name : UPNP_MGR_GetIPv4Address
 *****************************************************************************/
 /*!
 *  \brief        : UPNP_MGR_GetIPv4Address - gets ip address into structre
 *  \param[in]    : interface name
 *  \param[in.out]    : ip address structure
 *
 *  \return       : OK/ NOT_OK.
 *
 *****************************************************************************/

STATUS UPNP_MGR_GetIPv4Address(char * iface_name, IPADDRESS *iface_IpAddress);

/******************************************************************************
 *  Function Name : UPNP_MGR_GetIPv4AddressAsString
 *****************************************************************************/
 /*!
 *  \brief        : UPNP_MGR_GetIPv4AddressAsString - gets ip address into string
 *                  This interface queries the default interface from treck to get the IP address of it
 *                  Caller must have allocated enough memory for IPv4 address!!
 *  \param[in/out]    : char buffer
 *
 *  \return       : OK/ NOT_OK.
 *
 *****************************************************************************/

STATUS UPNP_MGR_GetIPv4AddressAsString(char *iface_str_IpAddress);

/******************************************************************************
 *  Function Name : UPNP_MGR_GetMACAddress
 *****************************************************************************/
 /*!
 *  \brief        : UPNP_MGR_GetMACAddress - gets mac address into byte array
 *          Caller must have allocated enough memory for mac address!!
 *  \param[in]    : interface name
 *  \param[in/out]    : byte buffer
 *
 *  \return       : OK/ NOT_OK.
 *
 *****************************************************************************/

STATUS UPNP_MGR_GetMACAddress(char * iface_name, UBYTE * iface_mac_address);

/******************************************************************************
 * Function: UPNP_MGR_MemoryAllocate
 ******************************************************************************/
 /*!
 *
 * \brief      Allocates memory from the upnp_mgr memory pool
 *
 * \param[in]  size - size in bytes for the amount of memory to be allocated
 *
 *
 * \return     void * - Pointer to the buffer if successfull
 *             NULL - On failure
 ******************************************************************************/
void *UPNP_MGR_MemoryAllocate(ULONG size);

/******************************************************************************
 * Function: UPNP_MGR_MemoryReAllocate
 ******************************************************************************/
 /*!
 *
 * \brief      Re allocates the memory from the upnp_mgr memory pool
 *
 * \param[in]  size - size in bytes for the amount of memory to be allocated
 *
 *
 * \return     void * - Pointer to the buffer if successfull
 *             NULL -   On failure
 ******************************************************************************/
void *UPNP_MGR_MemoryReAllocate(void *old_ptr, ULONG size);

/******************************************************************************
 * Function: UPNP_MGR_MemoryFree
 ******************************************************************************/
 /*!
 *
 * \brief      Frees the memory allocated from the upnp_mgr memory pool
 *
 * \param[in]  ptr - Pointer to the buffer
 *
 *
 * \return     OK - Success
 *             ILLEGAL_PARAMETER - Invalid Parameter passed
 *             NOT_OK - Failure
 ******************************************************************************/
STATUS UPNP_MGR_MemoryFree(void *ptr);

/******************************************************************************
 * Function: UPNP_MGR_SetDeviceProperties
 ******************************************************************************/
 /*!
 *
 * \brief      This interface is used to set the Device properties such as Device Name.
 *             Friendly name, Model Name etc
 *             These device properties shall be common for all the UPNP devices in the box
 * \param[in]  UPNP_SET_PROPERTY property - Structure having the property name and value to be set
 *
 *
 * \return     OK - Success
 *             ILLEGAL_PARAMETER - Invalid Parameter passed
 *             NOT_OK - Failure
 ******************************************************************************/
STATUS UPNP_MGR_SetDeviceProperties(UPNP_SET_PROPERTY property);

/******************************************************************************
 * Function: UPNP_MGR_ControlUpnpServices
 ******************************************************************************/
 /*!
 *
 * \brief     This interface is used to control the UPNP services that are currently running in the box.
 *            A serice can be either enabled or disabled when required.
 * \param[in]  UPNP_SERVICES enUPnPService - The UPNP service that has to be enabled/disabled
 *                                           This parameter can be OR'ed with multiple bits to perform the
 *                                           requested action on multiple services
 *             BOOLEAN enable_disable_flag - TRUE to enable the services requested in enUPnPService
 *                                           FALSE to disable the services requested in enUPnPService
 * \return     OK - Success
 *             ILLEGAL_PARAMETER - Invalid Parameter passed
 *             NOT_OK - Failure
 ******************************************************************************/
STATUS UPNP_MGR_ControlUpnpServices(UPNP_SERVICES enUPnPService, BOOLEAN enable_disable_flag);

/******************************************************************************
 * Function:   UPNP_MGR_ControlUpnpClientOperation
 ******************************************************************************/
 /*!
 * \brief      This function posts UPNP Control Operation event to UPNP Manager task
 *             to handle and process the given event.
 *
 * \param[in]  UPNP_CP_OPERATION*: Pointer to UPnP Client operation params
 *
 *
 * \return     OK - Success
 *             INVALID_PARAMETER - Invalid Parameter passed
 *             NOT_OK - Failure
 ******************************************************************************/
STATUS UPNP_MGR_ControlUpnpCPOperation(UPNP_CP_OPERATION * clnt_cp_opr);

/******************************************************************************
 * Function:   UPNPMgr_DiscoveryCallBackFn
 ******************************************************************************/
 /*!
 * \brief   This is the callback function to handle background discovery responses.
 *
 ******************************************************************************/
USHORT UPNPMgr_DiscoveryCallBackFn(ULONG discovery_handle,
                                           ULONG device_number,
                                           USHORT ntfy_type,
                                           USHORT api_type,
                                           USHORT upnp_error_code);



/******************************************************************************
 * Function: UPNP_MGR_RegisterForUpnpMGRStatus
 ******************************************************************************/
 /*!
 *
 * \brief     UPNP_MGR_RegisterForUpnpMGRStatus sets the callback function.
 *             callback will be given to client with UPNP readiness status.
 *
 *
 ******************************************************************************/

STATUS UPNP_MGR_RegisterForUpnpMGRStatus(UpnpMgrStatusCallBackFn callback_fn);


/******************************************************************************
 *  Function Name : UPNP_MGR_GetUpnpMgrStatus
 *****************************************************************************/
 /*!
 *  \brief        : UPNP_MGR_GetUpnpMgrStatus returns UPNP readiness status synchronously
 *
 *  \param[in]    : UPNP_STATUS * upnp_readiness_status
 *
 *  \return       :
 *
 *****************************************************************************/

STATUS UPNP_MGR_GetUpnpMgrStatus(UPNP_STATUS * upnp_readiness_status);

                                           
#endif

