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
*  Task/Module Name  : UPM(User Profile Manager)
*  File Name         : upm_task.c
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
typedef enum
{
    DUPMC_INIT_LEVEL_NONE,
    DUPMC_INIT_LEVEL_ALARM,
    DUPMC_INIT_LEVEL_NS,
    DUPMC_INIT_LEVEL_JSON,
    DUPMC_INIT_LEVEL_HTTP_LIST,
    DUMPC_INIT_LEVEL_CACHE_MUTEX_INIT,
    DUPMC_INIT_LEVEL_DONE
}DUPMC_INIT_LEVEL;

typedef enum
{
    DUPMC_TIMER_TYPE_NONE,
    DUPMC_TIMER_TYPE_TRIGGER_CACHE,    /* Timer to initiate the prop request from triggers like New IP acquired , UPM address change in OCT ,...*/
    DUPMC_TIMER_TYPE_POLLING,
    DUPMC_TIMER_TYPE_RETRY
} DUPMC_TIMER_TYPE;

SYSTEM_STATUS DUPMC_Init(void);

void DUPMC_Term(void);

BOOLEAN IsURLCreationRequired(DUPM_CLIENT_REQUEST_NODE *request);

STATUS DUPMC_NewIPAcquired(PL_DUPM_TASK_MSG *msg);

STATUS DUPMC_NetworkLost(PL_DUPM_TASK_MSG *msg);

STATUS DUPMC_RegisterPropListener(PL_DUPM_TASK_MSG *msg);

STATUS DUPMC_PollPropertyInfo(PL_DUPM_TASK_MSG *msg);

STATUS DUPMC_RetryPropertyInfo(PL_DUPM_TASK_MSG *msg);

STATUS DUPMC_TriggerPropertyInfoRequest(PL_DUPM_TASK_MSG *msg);

STATUS HandleDUPMResponse( DUPM_API_PROPERTY property,DUPM_API_HANDLE request_handle,
                           uint8_t *buffer, uint32_t response_code, SYSTEM_STATUS http_status );

BOOLEAN DUPMC_IsUPMServerAddressSet(void);

static uint32_t GetRandom(uint32_t min, uint32_t max);

#ifdef ENABLE_DUPMC
STATUS DUPMC_SACEstablished(PL_DUPM_TASK_MSG *msg);

STATUS DUPMC_SACDown(PL_DUPM_TASK_MSG *msg);

BOOLEAN IsSACEstablished(void);

SYSTEM_STATUS DUPMCSACStatusMutexInit(void);

SYSTEM_STATUS DUPMCSACStatusMutexDestroy(void);

void DUPMCRetryTimerInfoDestroy(void);

void TriggerPropertyPollInfoTimer(DUPMC_TIMER_TYPE timer_type);

void TriggerPropertyInfoRequestTimer(void);

#endif /* ENABLE_DUPMC */
