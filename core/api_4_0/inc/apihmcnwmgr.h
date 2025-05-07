/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV - API 4
*  Task/Module Name    : Miscellaneous Section API
*  File Name           :
*  Author              : Sanjeev Murthy
*  Originated          :
*
*  Description         : Header file for BRIDGE API
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   CERQUEIA  $$Date:   Feb 14 2002 11:25:48  $
*
******************************************************************************/

#ifndef _API_HMC_NWMGR_H
#define _API_HMC_NWMGR_H




typedef enum hmc_nw_state
{
    /*0*/ HMC_NWMGR_STATE_UNDEFINED,
    /*1*/ HMC_NWMGR_STATE_ONLINE,
    /*2*/ HMC_NWMGR_STATE_OFFLINE,
}HMC_NWMGR_STATE;

typedef enum _iface_operational_status
{
    HMC_NW_MGR_IFACE_OFF,
    HMC_NW_MGR_IFACE_ON,
    HMC_NW_MGR_IFACE_UNKNOWN
}HMC_NWMGR_IFACE_OPERATIONAL_STATUS;

typedef enum hmc_nw_events
{
    HMC_NWMGR_EV_INITIALIZATION_STAT = 0x100,
    HMC_NWMGR_EV_STATE_CHANGE_SUCCESS = 0x200,
    HMC_NWMGR_EV_STATE_CHANGE_FAILED = 0x201,
    HMC_NWMGR_EV_STATE_CHANGE_INVALID = 0x203,
    HMC_NWMGR_EV_PREF_INTERFACE_STATUS = 0x300,
    HMC_NWMGR_EV_BRIDGE_INTERFACE_SWAP_SUCCESS = 0x400,
    HMC_NWMGR_EV_BRIDGE_ACQUIRED_IP = 0x500
}HMC_NW_MGR_EVENTS;


typedef struct _HMC_NWMGR_NOTIFY_APP_PARAMS
{
    ULONG event;
    union
    {
        HMC_NWMGR_STATE curr_state;
        HMC_NWMGR_IFACE_OPERATIONAL_STATUS iface_status;
        BOOLEAN hmc_nwmgr_initialized;
    }hmc_nwmgr_data;
} HMC_NWMGR_NOTIFY_APP_PARAMS;

typedef enum _hmc_nw_bridge_type
{
    /*0*/ HMC_NWMGR_BRIDGE_TYPE_NONE,
    /*1*/ HMC_NWMGR_BRIDGE_TYPE_BR0,
    /*2*/ HMC_NWMGR_BRIDGE_TYPE_BR1,
}HMC_NWMGR_BRIDGE_TYPE;

typedef struct _HMC_NWMGR_BRIDGE_SWAP_INTERFACES
{
    UBYTE remove_iface_name[MAX_IFACE_NAME_LENGTH];
    UBYTE add_iface_name[MAX_IFACE_NAME_LENGTH];
    HMC_NWMGR_BRIDGE_TYPE bridge_type;
} HMC_NWMGR_BRIDGE_SWAP_INTERFACES;


/* HMC_NW_DEVICE_CARRIER_STATUS enum has same values as in NW_DEVICE_CARRIER_STATUS enum of ipevent.h
   Since ipevent.h is internal core file, new enum is defined in this file */
typedef enum _hmc_nw_dev_carrier_status
{
  HMC_NW_DEV_CARRIER_DETECTED=0,        /* Network device detected/connected */
  HMC_NW_DEV_CARRIER_NOT_DETECTED   /* Network device not detected/not connected */
}HMC_NW_DEVICE_CARRIER_STATUS;

typedef struct _HMC_NWMGR_NETWORK_INTERFACE_STATUS
{
  UBYTE iface_name[MAX_IFACE_NAME_LENGTH];
  NW_DEV_TYPE dev_type;
  HMC_NW_DEVICE_CARRIER_STATUS carrier_status;
  HMC_NWMGR_IFACE_OPERATIONAL_STATUS iface_op_status;
  BOOLEAN iface_part_of_bridge;
} HMC_NWMGR_NETWORK_INTERFACE_STATUS;



typedef STATUS (*HMC_NWMGR_AppNotificationFun) (HMC_NWMGR_NOTIFY_APP_PARAMS *notify_params);

STATUS API_HMC_NWMGR_Initialize(HMC_NWMGR_AppNotificationFun clbkFunc,
                          UBYTE *wifi_interface_name);

STATUS API_HMC_NWMGR_ChangeState(HMC_NWMGR_STATE hmc_mgr_state);

HMC_NWMGR_STATE API_HMC_NWMGR_GetState(void);

STATUS API_HMC_NWMGR_AddIfToBridge(UBYTE *iface_name);

STATUS API_HMC_NWMGR_RemIfFromBridge(UBYTE *iface_name);

STATUS API_HMC_NWMGR_BridgeSwapInterface(HMC_NWMGR_BRIDGE_SWAP_INTERFACES * bridge_br0, HMC_NWMGR_BRIDGE_SWAP_INTERFACES * bridge_br1);

STATUS API_HMC_NWMGR_GetIfaceOpStatus(NW_DEV_TYPE dev_type, HMC_NWMGR_IFACE_OPERATIONAL_STATUS* stat);

STATUS API_HMC_NWMGR_Term(void);

STATUS HMC_NWMGR_GetNwInterface(NW_DEV_TYPE dev_type,UBYTE *iface_name);

void API_HMC_NWMGR_WifiDown(void);

STATUS API_HMC_NWMGR_SetPrefIface(NW_DEV_TYPE* dev_type);



#endif /* _API_HMC_NWMGR_H */

