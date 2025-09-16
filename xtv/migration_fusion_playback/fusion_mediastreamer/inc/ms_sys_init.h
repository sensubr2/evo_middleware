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

#ifndef MS_SYSINIT_H_
#define MS_SYSINIT_H_


#include "system_common.h"
#include "sysinit_common.h"
#include "sysinit_api.h"
#include "msm_common.h"

/** @defgroup MS_METHODS MS Component Methods definition
  *  @{
  */


/**  @brief MediaStreamer Component Run Level Change call back
  *  @param[in] newstate The run level state that MS should change to
  *  @param[in] handle An identifier unique to the component being addressed by sysinit
  *  @return returns SYSINIT_STATUS_OK, SYSINIT_STATUS_NOT_OK or 	SYSINIT_STATUS_IPC_PROBLEM
  *  @see SYSINIT::SYSINIT_RequestRunLevelChange
  *  @see SYSINIT::SYSINIT_ComponentRunLevelStruct
  *  @see SYSINIT::SYSINIT_StartComponents
  *
  *  Request the MS component to enter the specified run level
  */
SYSTEM_STATUS MS_RunLevelRequest(SYSINIT_RunLevelRequest newstate, 
				  SYSINIT_ComponentHandle handle);


/** @} defgroup MS_METHODS */


#endif
