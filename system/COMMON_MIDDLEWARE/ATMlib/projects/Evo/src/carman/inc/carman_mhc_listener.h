/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

#ifndef CARMAN_MHC_LISTENER_H
#define CARMAN_MHC_LISTENER_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "carman.h"
#include "carman_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief Init this Module
    @return None
*/
SYSTEM_STATUS CARMAN_ML_RunLevelRequest(ATM_RUN_LEVEL_REQUEST_STATE run_level_request);
/*===========================================================================*/

/*===========================================================================*/
/** @brief 
    @param[in] module_type
	@return 
*/
SYSTEM_STATUS CARMAN_ML_ActivateListener(CARMAN_MODULE_TYPE	module_type);
/*===========================================================================*/

/*===========================================================================*/
/** @brief 
    @param[in] module_type
	@return 
*/
SYSTEM_STATUS CARMAN_ML_DeactivateListener(CARMAN_MODULE_TYPE	module_type);
/*===========================================================================*/

/*===========================================================================*/
/** @brief 
    @param[in] msg
	@return 
*/
void CARMAN_ML_HandleMessage(const ATMLIB_MSG *msg);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Notify that the module can be closed
    @param[in] module_type
	@return 
*/
SYSTEM_STATUS CARMAN_ML_CloseModule(CARMAN_MODULE_TYPE	module_type);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Notify that the module can be closed
    @param[in] module_type
	@return 
*/
SYSTEM_STATUS CARMAN_ML_ReOpenModule(CARMAN_MODULE_TYPE	module_type);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Print the debug information to the standard debug output. 
	@return None
*/
void CARMAN_ML_PrintDebug(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Function process all the campaign modules if version changes in application container change. 
	@return None
*/
void StartAllCampaignModulesAfterAborting(void);
/*===========================================================================*/

#endif /* CARMAN_MHC_LISTENER_H */

