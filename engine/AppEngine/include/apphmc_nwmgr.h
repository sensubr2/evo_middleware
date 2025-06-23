/************************************************************************************
 *  Copyright (c)  : Synamedia
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  AppEngine
 *  Task/Module Name    :  Engine interface for HMC NWMGR Module
 *  File Name           :  app_hmc_nwmgr.c
 *  Author              :  Niraj Sinha
 *  Originated          :
 *
 *************************************************************************************/



#ifndef _APPHMC_NWMGR_H_
#define _APPHMC_NWMGR_H_

#include "apihmcnwmgr.h"
/*APIs prototypes*/

/* HMC Carrier Status Notification Callback */
typedef void (*NotifyHmcCarrierStatusCallBack)( ULONG event, void *payload, UBYTE payload_size);
/*******************************************************************************
 *
 *  Function Name : HMC_NWMGR_Init
 *  Description   : Initializes HMC Network Manager module for Gateway box
 *
 *
 *  Parameters    :na
 *  Returns       :Status of initialization OK/NOT_OK
 *
 ******************************************************************************/
STATUS HMC_NWMGR_Init(void);

/*******************************************************************************
 *
 *  Function Name : ENGAPIHmcNwmgrGetState
 *  Description   : This function calls NWMGR API to get state of HMC NWMGR
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :state (HMC_NWMGR_STATE_ONLINE/HMC_NWMGR_STATE_OFFLINE)
 *
 ******************************************************************************/
HMC_NWMGR_STATE ENGAPIHmcNwmgrGetState(void);

/*******************************************************************************
 *
 *  Function Name : ENGAPIHmcNwmgrChangeState
 *  Description   : This function calls NWMGR API to change state of HMC NWMGR
 *                  to move from Offline to Online mode vice versa.
 *
 *  Parameters    :state (HMC_NWMGR_STATE_ONLINE/HMC_NWMGR_STATE_OFFLINE)
 *  Changes       :
 *  Returns       :OK/NOT_OK
 *
 ******************************************************************************/
STATUS ENGAPIHmcNwmgrChangeState(HMC_NWMGR_STATE state);

/*******************************************************************************
 *
 *  Function Name : ENGAPIHmcNwmgrGetIfaceCarrierStatus
 *  Description   : This function calls NWMGR API get interface status.
 *                  Internally both carrier and IP status is checked for an interface.
 *
 *  Parameters    :dev_type :Device type
 *  Changes       :
 *  Returns       :OK/NOT_OK
 *
 ******************************************************************************/
STATUS ENGAPIHmcNwmgrGetIfaceCarrierStatus(NW_DEV_TYPE dev_type, HMC_NWMGR_IFACE_OPERATIONAL_STATUS * stat);

/*******************************************************************************
 *
 *  Function Name : ENGAPIHmcNwmgrTerminate
 *  Description   : This function calls NWMGR API to remove an interface from Bridge
 *
 *  Parameters    :iface_name :Interface name
 *  Changes       :
 *  Returns       :OK/NOT_OK
 *
 ******************************************************************************/
STATUS ENGAPIHmcNwmgrTerminate(void);

/*******************************************************************************
 *
 *  Function Name : ENGAPIHmcNwmgrAddIfaceToBridge
 *  Description   : This function calls NWMGR API to add an interface to Bridge
 *
 *  Parameters    :iface_name :Interface name
 *  Changes       :
 *  Returns       :OK/NOT_OK
 *
 ******************************************************************************/
STATUS ENGAPIHmcNwmgrAddIfaceToBridge(UBYTE * iface_name);

/*******************************************************************************
 *
 *  Function Name : ENGAPIHmcNwmgrRemoveIfaceFromBridge
 *  Description   : This function calls NWMGR API to remove an interface to Bridge
 *
 *  Parameters    :iface_name :Interface name
 *  Changes       :
 *  Returns       :OK/NOT_OK
 *
 ******************************************************************************/
STATUS ENGAPIHmcNwmgrRemoveIfaceFromBridge(UBYTE * iface_name);


/*******************************************************************************
 *
 *  Function Name : HmcNwmgrBridgeSwapInterface
 *  Description   : This function calls NWMGR API to swap bridge interfaces
 *
 *  Parameters    :bridge interface: bridge0, bridge1
 *  Changes       :
 *  Returns       :OK/NOT_OK
 *
 ******************************************************************************/
STATUS HmcNwmgrBridgeSwapInterface(HMC_NWMGR_BRIDGE_SWAP_INTERFACES * bridge_br0, HMC_NWMGR_BRIDGE_SWAP_INTERFACES * bridge_br1);


void Hmc_Nwmgr_Event_Handler(void * payload);

/*******************************************************************************
 *
 *  Function Name : ENGAPIRegisterTMSHmcCarrierStatusHandler
 *  Description   : Gets the function pointer to be registered as HMC Carrier status event to TMS.
 *
 *  Parameters    :NotifyHmcCarrierStatusCallBack hmcCarrierStatusHandler
                   TMS callback function for HMC Carrier status event
 *  Changes       :
 *  Returns       :OK/NOT_OK
 *
 ******************************************************************************/
void ENGAPIRegisterTMSHmcCarrierStatusHandler(NotifyHmcCarrierStatusCallBack hmcCarrierStatusHandler);
/*******************************************************************************
 *
 *  Function Name : ENGAPIHmcNwmgrWifiConnectionFailed
 *  Description   : This is the function which handles theh WIFI connection failure for the
 *  bootup wifi case and transition the bridge to offline state.
 *
 *
 *  Parameters    :[IN]None
 *  Changes       :
 *  Returns       :None
 *
 ******************************************************************************/
void ENGAPIHmcNwmgrWifiConnectionFailed(void);
#endif /*_APPHMC_NWMGR_H_*/

