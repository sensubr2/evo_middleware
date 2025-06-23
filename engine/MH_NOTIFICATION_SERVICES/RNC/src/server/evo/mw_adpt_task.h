/*****************************************************************************
*  Copyright (c) 2017  : CVTIPL
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in CVTIPL without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Notification Service
*  Task/Module Name    :
*  File Name           :  mw_adpt_task.h
*  Description         : Task for further processing of rnc m/w adaptor events
*
******************************************************************************/

#ifndef MW_ADPTR_TASK_H_
#define MW_ADPTR_TASK_H_

#ifdef __cplusplus
extern "C"
{
#endif

typedef enum
{
    CONFLICT_IMMINENT_TUNER,
    CONFLICT_IMMINENT_DISK,
    CONFLICT_NOTIFY
}RNC_MW_ADPT_EVENT;

/*===========================================================================*/
/**  @brief Create the Evolution Middleware adptor thread
  *
  *  @retval    #SYSTEM_STATUS_OK If successful
  *  @retval    #RNC_STATUS_NOT_OK in case of error.
  */
/*===========================================================================*/
SYSTEM_STATUS RNC_MW_ADPTR_Create_Task(void);

/*===========================================================================*/
/**  @brief Send event to RNC M/W adaptor task
  *
  *  @param[in] RNC_MW_ADPT_EVENT - Event
  *  @param[in] void* payload - Payload associated with event
  *  @param[in] uint32_t pl_size - Size of the payload
  *  @retval    #SYSTEM_STATUS_OK If successful
  *  @retval    #RNC_STATUS_NOT_OK in case of error.
  */
/*===========================================================================*/
SYSTEM_STATUS RNC_MW_ADPTR_Send_Event(RNC_MW_ADPT_EVENT event,
                                      const void* payload, uint32_t payload_length);
#ifdef __cplusplus
};
#endif

#endif /*MW_ADPTR_TASK_H_*/

