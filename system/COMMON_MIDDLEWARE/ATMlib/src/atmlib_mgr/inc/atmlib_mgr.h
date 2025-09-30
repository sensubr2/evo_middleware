
/*****************************************************************************\
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
 \Purpose: For interaction between files which reside under atmlib_mgr
\*****************************************************************************/

#ifndef _ATMLIB_MGR_H_
#define _ATMLIB_MGR_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "system_common.h"

/* project include files */
#include "atm_common.h"
#include "atm_api.h"
#include "atm_internal.h"
#include "atmlib_os_wl.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/** @brief ATM LIB Message class */
#define E_ATMLIB_MSG_CLASS_INVALID								0U
#define	E_ATMLIB_MSG_CLASS_RUN_LEVEL							1U
#define	E_ATMLIB_MSG_CLASS_ASYNC_API							2U
#define	E_ATMLIB_MSG_CLASS_DYNAMIC_ENABLING						3U
#define	E_ATMLIB_MSG_CLASS_DISK_STATE							4U
#define	E_ATMLIB_MSG_CLASS_TERMINATION							5U

/** @brief ATM LIB Message types for CLASS = run level */
#define E_ATMLIB_MSG_TYPE_RUN_LEVEL_INVALID						0U
#define	E_ATMLIB_MSG_TYPE_RUN_LEVEL_CHANGE						1U
#define	E_ATMLIB_MSG_TYPE_RUN_LEVEL_COMPLETE					2U

/** @brief ATM LIB Message types for CLASS = async api */
#define	E_ATMLIB_MSG_TYPE_ASYNC_API_INVALID						0U
#define	E_ATMLIB_MSG_TYPE_ASYNC_API_EVAL_RULES_DATA				1U
#define	E_ATMLIB_MSG_TYPE_ASYNC_API_CHANGE_CONTEXT_TYPE			2U
#define	E_ATMLIB_MSG_TYPE_ASYNC_API_DESTROY_CONTEXT				3U
#define	E_ATMLIB_MSG_TYPE_ASYNC_API_DESTROY_EVALUATION_CURSOR	4U
#define	E_ATMLIB_MSG_TYPE_ASYNC_API_NEW_BLACKLIST				5U


/** @brief ATM LIB Message types for CLASS = dynamic enabling */
#define	E_ATMLIB_MSG_TYPE_DYNAMIC_ENABLING_INVALID				0U
#define	E_ATMLIB_MSG_TYPE_DYNAMIC_ENABLING_CHANGED				1U

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/**  @brief Handles messages received by ATMLIB
  *
  *  @param[in] msg 		message structure
  *  
  *  @return #STATUS_OK if completed successfully, 
*/
void ATMLIB_API_HandleAsyncApiMessage(const ATMLIB_MSG* msg);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Set enabled flag
  *
  *  @param[in] enabled 		is ATM enabled
*/
void ATMLIB_API_setEnabled(bool enabled);
/*===========================================================================*/

#endif      /* _ATMLIB_MGR_H_ */

