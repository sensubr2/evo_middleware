/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : DUPM(Device User Profile Manager)
*  File Name         : dupm_api.c
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       :
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
typedef struct
{
    DUPM_API_PROPERTY prop;
    DUPM_API_PropertyListenerCb listeners[DUPM_MAX_NUM_LISTENER_CBS];
    UBYTE num_of_listeners;
}DUPM_PROP_LISTENER;

typedef struct
{
    ULONG num_of_props;
    DUPM_API_PROPERTY *prop_list;
    DUPM_API_PropertyListenerCb Clbk;
}DUPM_PROP_LISTENER_REQUEST;

SYSTEM_STATUS DUPMPropChangeListenerMutexInit(void);

SYSTEM_STATUS DUPMPropChangeListenerMutexDestroy(void);

BOOLEAN IsListenerSlotsFree(DUPM_PROP_LISTENER_REQUEST *request);

void RegisterPropertyListener(DUPM_PROP_LISTENER_REQUEST *request);

STATUS DUPMC_NotifyPropInfoRegistered(PL_DUPM_TASK_MSG *msg);

