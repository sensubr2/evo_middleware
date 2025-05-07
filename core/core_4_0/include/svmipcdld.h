/*****************************************************************************
*  Copyright (c) 2001  : NDS/CISCO
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS/CISCO Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  Servmon
*  File Name           :  svmipcdld.h
*  Author              :  souravdu
*  Originated          :  14/03/18
*
*  Description         :  This file is having the interfaces used by dld_fg to
*                         post events to SVM when ipc software download required.
*
******************************************************************************/

#ifndef SVMIPCDLD_INCLUDED
#define SVMIPCDLD_INCLUDED

/* NULL consumer status */
typedef enum
{
    NULL_CREATED,
    NULL_DESTROYED,
    NULL_UPDATED
}IPC_SW_DLD_CONNECTION_UPDATE;

/*Reason - why NULL consumer is updated during IP Client software download*/
typedef enum
{
    UPDATE_REASON_NONE,
    UPDATE_REASON_MANUALTUNE,
    UPDATE_REASON_STEPSCAN_STARTED,
    UPDATE_REASON_STEPSCAN_STOPPED,
    UPDATE_REASON_EITSCAN_STARTED,
    UPDATE_REASON_EITSCAN_STOPPED
}IPC_SW_DLD_CONNECTION_UPDATE_REASON;

typedef void (*IPC_SW_DLD_CONNECTION_CHANGE_LISTENER)(XCONNECTION xconn,
                                                           IPC_SW_DLD_CONNECTION_UPDATE connection_update,
                                                           IPC_SW_DLD_CONNECTION_UPDATE_REASON update_reason);

STATUS ActionEnableIpcSwDldConnection(void *payload);
void ActionDisableIpcSwDldConnection(void);
void RegisterIpcSwDldConnectionCallback(IPC_SW_DLD_CONNECTION_CHANGE_LISTENER connection_change_cb_fn);
void SVM_IpcSwDld_ConnectionUpdate(XCONNECTION xconn,
                                             IPC_SW_DLD_CONNECTION_UPDATE connection_update,
                                             IPC_SW_DLD_CONNECTION_UPDATE_REASON update_reason);
BOOLEAN SVM_Get_IpcSwDld_EnableStatus(void);
void SVM_Set_IpcSwDld_EnableStatus(BOOLEAN new_enable_status);
BOOLEAN SVM_IpcSwDld_IsDeliveryEquivalentWithNull(DELIVERY_DESC *delivery);
void SVM_IpcSwDld_UpdateDeliveryDescriptorBackup(DELIVERY_DESC *delivery);

#endif /* SVMIPCDLD_INCLUDED */

