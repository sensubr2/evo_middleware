/*
  Copyright (c) NDS Limited 2009

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

/**
 * @brief MSM MFS init
 *
 */

#ifndef MFS_INIT_H_
#define MFS_INIT_H_

#include "system_common.h"
#include "sysinit_common.h"
#include "sysinit_api.h"


/******************************************************************************/

/**
 * @defgroup external API
 * @{
 */

/*===========================================================================*/
/**  @brief MFS init and term function.
 *  This API is called when the system init or term. The MFS resources
 *  are allocated during init and free during term
 *
 *  @param[in] newstate  The state of the system
 *  @param[in] handle component handle
 *
 *  @return MSM_MFS_STATUS_OK if resources can allocated or freed
            MSM_MFS_STATUS_ERROR otherwise
 *
 */
/*===========================================================================*/
SYSTEM_STATUS MFS_RunLevelRequest(SYSINIT_RunLevelRequest newstate,
                                  SYSINIT_ComponentHandle handle);


/*===========================================================================*/
/**  @brief MFS init and term function.
 *  This API is called when the system init or term. The MFS resources
 *  are allocated during init and free during term
 *
 *  @param[in] newstate  The state of the system
 *  @param[in] handle component handle
 *
 *  @return MSM_MFS_STATUS_OK if resources can allocated or freed
            MSM_MFS_STATUS_ERROR otherwise
 *
 */
/*===========================================================================*/
SYSTEM_STATUS MFS_ActionRequest(SYSINIT_API_ACTION_TYPE             actionType,
                                SYSINIT_API_ACTION_ROUND            actionRound,
                                SYSINIT_API_ACTION_PARAM_HANDLE     paramHandle,
                                SYSTEM_EXCEPTION_Type              *pSysException);



/* @} */

#endif  /* MFS_INIT_H_ */



