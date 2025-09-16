/*
    Copyright (c) NDS Limited 2005-2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material
*/

#ifndef CAMM_CTRL_H_
#define CAMM_CTRL_H_

#include "sysinit_common.h"
#include "camm_common.h"

/**
 * @addtogroup CAMM_API_CTRL
 * @{
 */

/**  @brief CAMM Run Level Change call back.
  *  @param[in] newstate The run level state that the client should change to. 
  *  @param[in] handle An identifier unique to the component being addressed.
  *  @retval SYSINIT_STATUS_OK on success.
  *  @retval SYSINIT_STATUS_IPC_PROBLEM in case of an IPC failure. 
  *  @retval SYSINIT_STATUS_NOT_OK on any other error.
  *  @see SYSINIT::SYSINIT_RequestRunLevelChange
  *  @see SYSINIT::SYSINIT_ComponentRunLevelStruct
  *  @see SYSINIT::SYSINIT_StartComponents
  *
  *  Request CAMM to enter the specified run level.
  */
SYSTEM_STATUS CAMM_RunLevelRequest(SYSINIT_RunLevelRequest newstate, SYSINIT_ComponentHandle handle);

/**  @brief Returns CAMM version string.
  *  @param[out] pStaticVersionString null terminated version string.
  *  @retval #CAMM_STATUS_OK on success.
  *  @retval #CAMM_STATUS_INVALID_PARAMETER if newstate or handle parameters are invalid.
  *  @pre pStaticVersionString parameter should be allocated beforehand.
  *
  *  Retrieves the standard CAMM's version string, whose length cannot
  *  exceed COMPONENT_MAX_VERSION_STRING_LENGTH.
  */
SYSTEM_STATUS CAMM_GetVersionString(char* pStaticVersionString);

/* @} */

#endif /* CAMM_CTRL_H_ */








