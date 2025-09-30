/*****************************************************************************
*  Copyright (c) 2017  : Cisco Video Technologies India Pvt Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : MOCA Helper
*  File Name         : moca_api.h
*  Author            : Kishan Godugu
*  Originated        :
*
*  Description       :
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef _MOCA_API_H
#define _MOCA_API_H

#define MOCA_MIN_PASSWORD_LENGTH            (12U)
#define MOCA_MAX_PASSWORD_LENGTH            (17U)
#define MOCA_MAX_DRIVER_VER_LENGTH          (25U)
/* String Length definitions. */
#define MOCA_VENDOR_STRING_LENGTH           (25U)
#define MOCA_HARDWARE_STRING_LENGTH         (25U)
#define MOCA_GUID_LENGTH                    (8U)
#define MAX_INTERFACE_NAME_LEN              (6U)

/* API Event definitions. */
#define MOCA_EVENT_NODE_JOINED                 (0x00000001U)
#define MOCA_EVENT_NODE_DROPPED                (0x00000002U)
#define MOCA_EVENT_NETWORK_TOPOLOGY_CHANGED    (0x00000010U)
#define MOCA_EVENT_NETWORK_NC_HANDOFF          (0x00000040U)
#define MOCA_EVENT_NETWORK_RESET               (0x00000080U)
#define MOCA_EVENT_RESET_FAILED                (0x00000100U)
#define MOCA_EVENT_L2ME_SUCCESS                (0x00000200U)
#define MOCA_EVENT_L2ME_FAILED                 (0x00000400U)
#define MOCA_EVENT_ADMISSION_FAILED_PWD        (0x00000800U)
#define MOCA_EVENT_ADMISSION_FAILED_TURBO      (0x00001000U)
#define MOCA_EVENT_SEARCH_FAILED               (0x00002000U)
#define MOCA_EVENT_POWER_STATE_UP              (0x00008000U)
#define MOCA_EVENT_POWER_STATE_DOWN            (0x00010000U)
#define MOCA_EVENT_POWER_STATE_WAKEUP          (0x00020000U)
#define MOCA_EVENT_POWER_STATE_FAIL            (0x00040000U)

/* MOCA MANAGER Event Definitions */
#define MOCA_EVENT_APP_NW_RESET_FAILED         (0x01000000U)
#define MOCA_EVENT_APP_SET_PARAMS_FAILED       (0x02000000U)
#define MOCA_EVENT_APP_ACTIVATE_FAILED         (0x04000000U)
#define MOCA_EVENT_APP_ENABLE_FAILED           (0x08000000U)
#define MOCA_EVENT_APP_DISABLE_FAILED          (0x10000000U)
#define MOCA_EVENT_APP_BRIDGE_INIT             (0x20000000U)

/* Default Event mask for callbacks */
#define MOCA_DEFAULT_EVENT_MASK                (MOCA_EVENT_NODE_JOINED|MOCA_EVENT_NODE_DROPPED)
/* Invalid handle in case Listener entries are full or invalid handler is received.*/
#define MOCA_HANDLE_INVALID                    (0xFFFFFFFF)

/*MOCA Invalid Event (used 0 instead of FFFF to maintain mask rule*/
#define MOCA_EVENT_INVALID                     (0u)

/*MOCA Interface Name*/
#ifdef MOCA_INSTANCE_0_INTERFACE_NAME
#define DEFAULT_MOCA_INTERFACE              (MOCA_INSTANCE_0_INTERFACE_NAME)
#else
#define DEFAULT_MOCA_INTERFACE              "moca0"
#endif

typedef ULONG APP_OP_RESPONSE;
typedef struct _BRIDGE_INIT_EVENT_PAYLOAD_
{
    UBYTE   interfaceName[MAX_INTERFACE_NAME_LEN];
}BRIDGE_INIT_EVENT_PAYLOAD;

typedef struct _JOINED_EVENT_PAYLOAD_
{
    ULONG   frequency;
    UBYTE   interfaceName[MAX_INTERFACE_NAME_LEN];

}JOINED_EVENT_PAYLOAD;

typedef struct _DROPPED_EVENT_PAYLOAD_
{
    UBYTE   interfaceName[MAX_INTERFACE_NAME_LEN];
}DROPPED_EVENT_PAYLOAD;
typedef union _MOCA_EVENT_PAYLOAD_
{
    JOINED_EVENT_PAYLOAD joinedEvent;
    DROPPED_EVENT_PAYLOAD droppedEvent;
    APP_OP_RESPONSE      appResponse;
    BRIDGE_INIT_EVENT_PAYLOAD  bridgeInit;
}MOCA_EVENT_PAYLOAD;

typedef struct moca_event_handler
{
    ULONG event;
    MOCA_EVENT_PAYLOAD payload;
}MOCA_EVENT_HANDLER;

/* MOCA status report callback */
typedef void (*MOCAEventHandler)(MOCA_EVENT_HANDLER *payload);

/*! \brief MoCA parameters to be used by MoCA module*/
typedef struct _APP_MOCA_CONFIG_PARAMS_
{
    ULONG   frequency;
    ULONG   lof;           /* Last Operating Freqency */
    UBYTE   password_status;
    ULONG   password_length;
    UBYTE   password[MOCA_MAX_PASSWORD_LENGTH];
    UBYTE   bridge_status;
}MOCA_CONFIG_PARAMS;

typedef enum _MOCA_SPEC_VER_
{
    MOCA_SPEC_VERSION_1_0 =    (0x00000001U),
    MOCA_SPEC_VERSION_1_1 =    (0x00000002U),
    MOCA_SPEC_VERSION_2_0 =    (0x00000003U)
}MOCA_SPEC_VERSION;

typedef struct _MOCA_DEVICE_INFO_
{
    UBYTE  hwVersion[MOCA_HARDWARE_STRING_LENGTH];
    UBYTE  vendorID[MOCA_VENDOR_STRING_LENGTH];
    ULONG  lof;
    ULONG  linkStatus;
    MOCA_SPEC_VERSION mocaSupportedVersion;
}MOCA_DEVICE_INFO;

typedef struct _MOCA_INTERFACE_INFO_
{
    UBYTE    driverVer[MOCA_MAX_DRIVER_VER_LENGTH];
    UBYTE    guid[MOCA_GUID_LENGTH];
    ULONG    isNC;
    ULONG    channelFreq;
    ULONG    privacyEnabled;
    ULONG    txPktCnt;
    ULONG    rxPktCnt;
    ULONG    errPktCnt;
}MOCA_INTERFACE_INFO;

typedef struct _MOCA_NETWORK_INFO_
{
    ULONG  networkVersion;
    ULONG  ncNodeID;
    ULONG  numConnectedNodes;
}MOCA_NETWORK_INFO;

typedef struct _MOCA_EV_PAYLOAD_
{
    ULONG event;
    void *payload;
}MOCA_EV_PAYLOAD;


/*! @brief MOCA EVENT HANDLE  */
typedef unsigned long int MOCA_HANDLE;

/*! @brief Status returned by MOCA  */
typedef enum _moca_init_status_
{
    MOCA_STATUS_OK,
    MOCA_STATUS_NOT_OK,
    MOCA_STATUS_INIT_SUCCESS,
    MOCA_STATUS_CFG_READ_OK,
    MOCA_STATUS_TASK_INIT_SUCCESS,
    MOCA_STATUS_RE_CONFIGURE_SUCCESS,
    MOCA_STATUS_ACTIVATED,
    MOCA_STATUS_DISABLED,
    MOCA_STATUS_INIT_FAILED,
    MOCA_STATUS_INVALID_PARAMS,
    MOCA_STATUS_CFG_ERROR,
    MOCA_STATUS_FILE_OPEN_FAILED,
    MOCA_STATUS_FILE_CLOSE_FAILED,
    MOCA_STATUS_TASK_INIT_FAILED,
    MOCA_STATUS_XMOCA_INIT_FAILED,
    MOCA_STATUS_RE_CONFIGURE_FAILED,
    MOCA_STATUS_QUEUE_CREATE_FAILED,
    MOCA_STATUS_EVENT_SUBSCRIBE_FAILED,
    MOCA_STATUS_GET_CAPS_FAILED,
    MOCA_STATUS_GET_CAPS_EX_FAILED,
    MOCA_STATUS_INVALID_CAPS,
    MOCA_STATUS_CONFIGURE_FAILED,
    MOCA_STATUS_ENABLE_FAILED,
    MOCA_STATUS_DISABLE_FAILED,
    MOCA_STATUS_GET_STATUS_FAILED,
    MOCA_STATUS_GET_INTERFACE_INFO_FAILED,
    MOCA_STATUS_GET_NETWORK_INFO_FAILED,
    MOCA_STATUS_GET_NODE_STATS_FAILED,
    MOCA_STATUS_L2ME_RESET_COMMAND_FAILED,
    MOCA_STATUS_ACTIVATE_FAILED,
    MOCA_STATUS_FIFO_CREATE_FAILED,
    MOCA_STATUS_HW_NOT_SUPPORTED,
    MOCA_STATUS_MEMORY_UNAVAILABLE,
    MOCA_STATUS_COMMAND_FAIL,
    MOCA_STATUS_FIFO_WRITE_FAILED,
    MOCA_STATUS_SET_CONFIG_PARAMS_FAILED,
    MOCA_STATUS_MANAGED_GET_CAPS_FAILED,
    MOCA_STATUS_MANAGED_DEVICE_QUERY_FAILED,
    MOCA_STATUS_UNDEF=0xff
}MOCA_STATUS;

typedef enum _MOCA_RECONFIGURE_REQ_
{
    MOCA_RE_ACTIVATE_REQ  =1,
    MOCA_CONFIGURE_REQ ,
    MOCA_INVALID_REQ
}MOCA_RECONFIGURE_REQ;

MOCA_STATUS MOCA_API_HelperInit(void);
MOCA_STATUS MOCA_API_Activate(void);
MOCA_STATUS MOCA_API_SetConfigParams(MOCA_CONFIG_PARAMS *moca_config);
MOCA_STATUS MOCA_API_Reset(void);
MOCA_STATUS MOCA_API_Disable(void);
MOCA_HANDLE MOCA_API_RegisterEventHandler(MOCAEventHandler handler,ULONG mask);
MOCA_STATUS MOCA_API_UpdateEventHandlerMask(MOCA_HANDLE handlerId,ULONG mask);
MOCA_STATUS MOCA_API_GetDeviceInfo(MOCA_DEVICE_INFO *dev_info);
MOCA_STATUS MOCA_API_GetInterfaceInfo(MOCA_INTERFACE_INFO *InterfaceInfo);
MOCA_STATUS MOCA_API_GetNetworkInfo(MOCA_NETWORK_INFO *NWInfo);
MOCA_STATUS MOCA_API_GetDefaultConfig(MOCA_CONFIG_PARAMS *moca_def_config);

#endif /* !_MOCA_API_H */

