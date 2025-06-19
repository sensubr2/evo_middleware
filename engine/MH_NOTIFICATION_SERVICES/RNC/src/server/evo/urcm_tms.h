/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
#ifndef URCM_TMS_H_
#define URCM_TMS_H_

#include <stdint.h>
#include "system_common.h"


#ifdef __cplusplus
extern "C"
{
#endif

typedef uint32_t URCM_TMS_DATA_HANDLE;
typedef void (*URCM_TMS_LISTENER)(void *data, size_t length, uint32_t user_tag);

/*===========================================================================*/
/**  @brief Initialize the URCM TMS module.
  *
  *  @param[in] None - The MSG_SRC context.
  *
  *  @retval    #SYSTEM_STATUS_OK If successful
  *  @retval    #SYSTEM_STATUS_NOT_OK in case of error.
  */
/*===========================================================================*/
/* For fixing Warning Type  */
#ifdef  ENABLE_LP64_SUPPORT
SYSTEM_STATUS URCM_TMS_Init( URCM_TMS_LISTENER listener,
                             uintptr_t user_tag);
#else
SYSTEM_STATUS URCM_TMS_Init( URCM_TMS_LISTENER listener,
                             uint32_t user_tag);
#endif /* ENABLE_LP64_SUPPORT */
/*===========================================================================*/
/**  @brief Terminate the URCM TMS module.
  *
  *  @param[in] None - The MSG_SRC context.
  *
  *  @retval    #SYSTEM_STATUS_OK If successful
  *  @retval    #SYSTEM_STATUS_NOT_OK in case of error.
  */
/*===========================================================================*/
SYSTEM_STATUS URCM_TMS_Term(void);

/*===========================================================================*/
/**  @brief Handle Conflict Event
  *
  *  @param[in] RNC_MW_ADPT_EVENT - Conflict event
  *  @param[in] void* payload - Payload associated with conflict
  *  @param[in] uint32_t pl_size - Size of the payload
  *  @retval    #SYSTEM_STATUS_OK If successful
  *  @retval    #SYSTEM_STATUS_NOT_OK in case of error.
  */
/*===========================================================================*/
SYSTEM_STATUS URCM_TMS_Handle_Conflict_Event(RNC_MW_ADPT_EVENT event,
                                             void* payload, uint32_t pl_size);

#ifdef __cplusplus
};
#endif

#endif /*URCM_TMS_H_*/

