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
#include "system_common.h"
#include "sysinit_common.h"
#include "sysinit_api.h"

#ifndef RNC_H_
#define RNC_H_
/** @cond PRIVATE_API */

/**
  * @addtogroup RNC_API
  * @{
  */
  
#ifdef __cplusplus
extern "C"
{
#endif

#define RNC_COMPONENT_NAME	"RNC"

/*===========================================================================*/
/**  @brief RNC Component Run Level Change call back.
  *
  *  Request the RNC component to enter the specified run level.
  *
  *  @param[in] newstate The run level state that RNC should change to.
  *  @param[in] handle An identifier unique to the component being addressed by sysinit.
  *
  *  @retval SYSINIT_STATUS_OK if successful.
  *  @retval SYSINIT_STATUS_NOT_OK in case of error.
  *
  *  @sa SYSINIT::SYSINIT_RequestRunLevelChange
  *  @sa SYSINIT::SYSINIT_ComponentRunLevelStruct
  *  @sa SYSINIT::SYSINIT_StartComponents
  */
/*===========================================================================*/
SYSTEM_STATUS RNC_RunLevelRequest(SYSINIT_RunLevelRequest newstate, SYSINIT_ComponentHandle handle);

/*===========================================================================*/
/**  @brief Returns component version string. 
  *
  *  Retrieves the standard component's version string, whose length cannot
  *  exceed COMPONENT_MAX_VERSION_STRING_LENGTH.
  *  {SIZENULL SIZEPARAM(COMPONENT_MAX_VERSION_STRING_LENGTH)}
  *
  *  @param[out] pStaticVersionString     - null terminated version string.
  *
  *  @retval    #RNC_STATUS_OK If successful 
  *  @retval    #RNC_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
SYSTEM_STATUS RNC_GetVersionString (char *pStaticVersionString);


#ifdef __cplusplus
};
#endif

#endif /*RNC_H_*/



