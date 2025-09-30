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
*  File Name         : moca_common.h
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
#ifndef _MOCA_COMMON_H
#define _MOCA_COMMON_H


/*Inter module headers*/
#include "moca_debug.h"

#define MOCA_INVALID_HANDLE             (-1)
#define MOCA_RETURN_FAILED              (-1)
#define MOCA_CHANNEL_FREQUENCY_UNDEF    (0x00000000U)   /*!< @brief  Undefined MoCA channel frequency. */
#define MOCA_FREQUENCY_BAND_UNDEF       (0U)

#define MOCA_START_FREQUENCY            (525)
#define MOCA_END_FREQUENCY              (625)

#define MOCA_CONFIG_UNDEFINED           (0xffff)
/*App Events */
#define MOCA_EV_SET_PARAMS              0x0000
#define MOCA_EV_ACTIVATE                0x0001
#define MOCA_EV_ENABLE                  0x0002
#define MOCA_EV_DISABLE                 0x0003
#define MOCA_EV_RESET                   0x0004
#define MOCA_EV_REGISTER_HANDLER        0x0005
#define MOCA_EV_UPDATE_HANDLER_MASK     0x0005
#define MOCA_EV_NONE                    0xffff

    /*! @brief  This macro check whether one or more bits are set in a bitfield. */
#define MOCA_COMMON_BITFIELD_HAS_BIT_SET(bitfield, mask)  ((bitfield & mask) == mask)

typedef enum{
    MOCA_NODE_UNDEF,
    MOCA_NODE_BRIDGE,
    MOCA_NODE_TERMINAL
}MOCA_NODE_TYPE;

typedef enum _moca_pass_stat_
{
    MOCA_PASS_DISABLED,
    MOCA_PASS_ENABLED,
    MOCA_PASS_INVALID
}MOCA_PASS_STAT;


typedef struct _moca_thread_params_
{
    uint8_t     task_priority;
    uint16_t    task_stack_size;
}MOCA_THREAD_PARAMS;

typedef struct _moca_configration_
{
    XMoCAConfig         xmoca_config;
    uint32_t            moca_version;
    MOCA_PASS_STAT      passwd_status;
    MOCA_NODE_TYPE      node_type;
    BOOLEAN             moca_reset_on_boot;

    BOOLEAN             moca_config_parsed;
}MOCA_CONFIGURATION;

/* Datatype used to know the capability of the GenericRW device*/
typedef struct _moca_FD
{
    XMoCAIfName moca_if_name;
    int32_t     moca_event_fd; /*Device file descriptor*/
    int32_t     moca_read_fifo_fd;
    int32_t     moca_write_fifo_fd;
}MOCA_FD;

typedef struct _moca_caps_
{
    uint32_t    version; /*MoCA Spec Version */
    union{
        XMoCACapsV0 moca_capsV0; /* Moca Capability verion 0*/
        XMoCACapsV1 moca_capsV1;/* Moca Capability verion 0*/
    }mocaCapVer;
    uint32_t    moca_QAM256_const; /*If this is set then MoCA supports th reception of QAM 256 as a subcarrier constellation*/
    uint32_t    moca_QAM1024_const;/*If this is set then MoCA supports th reception of QAM 1024 as a subcarrier constellation*/
    uint32_t    managed_device;/*For Managed Device*/
    uint32_t    turbo_device;/* Point to Point Mode*/

}MOCA_CAPS;

typedef struct _MOCA_DIAGNOSTICS_PARAMS_
{
    uint32_t   numConnectedNodes;
    uint32_t   currentFrequency;
    uint32_t   nodeId;
    uint32_t   ncNodeId;
    uint32_t   txPktCount;
    uint32_t   rxPktCount;
    uint8_t    interfaceState;
    uint8_t    privacyEnabled;
    uint8_t    isNC;
    uint8_t    XMoCAGuid[XMOCA_GUID_LENGTH];
}MOCA_DIAGNOSTICS;

/*Global variables */
extern OS_EVENT *task_sync_sem;

/* Function Prototypes */

MOCA_STATUS MOCA_XMoCAInit(void);
MOCA_STATUS MOCA_TaskInit(void);
MOCA_STATUS MOCA_GetPollParams(MOCA_FD *moca_event_fd);
MOCA_STATUS MOCA_Activate(void *payload);
MOCA_STATUS MOCA_SetConfigParams(void *payload);
MOCA_STATUS MOCA_ReConfigure(void *payload);
MOCA_STATUS MOCA_EnableMoca(void *payload);
MOCA_STATUS MOCA_DisableMoca(void *payload);
MOCA_STATUS MOCA_ResetMoca(void *payload);
int32_t     MOCA_ReadFIFO(MOCA_EV_PAYLOAD *moca_pld);
int32_t     MOCA_WriteFIFO(MOCA_EV_PAYLOAD *moca_pld);
void        MOCA_XmocaEventHandler( int32_t fd);
void        MOCA_AppEventHandler(void);
void        MOCA_AppServicesInit(void);
MOCA_RECONFIGURE_REQ  MOCA_GetReConfigureReq(void);
void        MOCA_SetReConfigureReq(MOCA_RECONFIGURE_REQ val);
void        MOCA_NotifyUpdateAPPMOCAEvent(uint32_t event, void *payload);
void        MOCA_NotifyAPPBridgeInitEvent(void);
uint32_t    MOCA_CurFrequency2ChnlFrequency(uint32_t currentFrequency);
uint32_t    MOCA_ChnlFrequency2CurFrequency(uint32_t currentFrequency);
MOCA_STATUS MOCA_DiagnosticsGetDeviceInfo(MOCA_DEVICE_INFO *dev_info);
MOCA_STATUS MOCA_DiagnosticsGetInterfaceinfo(MOCA_INTERFACE_INFO *moca_interface);
MOCA_STATUS MOCA_DiagnosticsGetNetworkInfo(MOCA_NETWORK_INFO *networkStats);
MOCA_HANDLE MOCA_RegisterEventHandler(MOCAEventHandler handler,ULONG mask);
MOCA_STATUS MOCA_DeRegisterMoCAEventHandler(MOCA_HANDLE handlerID);
MOCA_STATUS MOCA_UpdateEventHandlerMask(MOCA_HANDLE handlerId,ULONG mask);
void        MOCA_SetHelperState(MOCA_STATUS status);
MOCA_STATUS MOCA_GetHelperState(void);

#endif /* !_MOCA_COMMON_H */

