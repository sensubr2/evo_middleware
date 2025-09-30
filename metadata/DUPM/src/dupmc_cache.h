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
*  Task/Module Name  : DUPM(User Profile Manager)
*  File Name         : dupmc_cache.h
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

SYSTEM_STATUS DUPMCacheMutexInit(void);

SYSTEM_STATUS DUPMCacheMutexDestroy(void);

DUPM_API_STATUS FetchPropertyInfoFromDUPMCache(uint32_t num_of_property,DUPM_API_PROPERTY_INFO *property_info);

void UpdateCachePropertyInfo(DUPM_API_RESPONSE_EVENT *response);

SYSTEM_STATUS InitiateDefaultPropertyRequest(void);

DUPMC_TIMER_TYPE GetRetryTimerType(void);

STATUS DUPMC_NotifyPropInfoRegistered(PL_DUPM_TASK_MSG *msg);

STATUS DUPMCCacheGetProvisionInfo(DUPM_API_SERVER_TYPE prov_info_type,PROVISION_INFORMATION *priv_prov_info);

void NotifySyncPropertyResponseFromCache(void);

STATUS DUPMC_HandleOnDemandRequestForSyncProp(PL_DUPM_TASK_MSG *msg_payload);

void NotifyProvPropResponseFromCache(DUPM_API_PropertyListenerCb specific_listener);

SYSTEM_STATUS DUPMCCacheLock(void);

SYSTEM_STATUS DUPMCCacheUnLock(void);

