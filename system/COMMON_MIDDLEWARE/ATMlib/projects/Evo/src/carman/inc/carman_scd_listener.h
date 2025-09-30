/*****************************************************************************
*  Copyright (c) 2001  : SYNAMEDIA
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  DAI
*  Task/Module Name    :  ATM: API
*  File Name           :  carman_scd_listener.h
*  Author              :  Abiyuth
*  Originated          :  11/11/20
*
*  Description         :  API function to get the activate, deactivate, open ADT and CMP module
*
******************************************************************************/

#ifndef CARMAN_SCD_LISTENER_H
#define CARMAN_SCD_LISTENER_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "carman.h"
#include "carman_common.h"

#include "dai-common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*#define ENABLE_DAI_SCD_TEST_TRIGGER*/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief Init this Module
    @return None
*/
DAI_SYSTEM_STATUS CARMAN_ML_RunLevelRequest(ATM_RUN_LEVEL_REQUEST_STATE run_level_request);
/*===========================================================================*/

/*===========================================================================*/
/** @brief
    @param[in] module_type
	@return
*/
DAI_SYSTEM_STATUS CARMAN_ML_ActivateListener(CARMAN_MODULE_TYPE	module_type);
/*===========================================================================*/

/*===========================================================================*/
/** @brief
    @param[in] module_type
	@return
*/
DAI_SYSTEM_STATUS CARMAN_ML_DeactivateListener(CARMAN_MODULE_TYPE	module_type);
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
DAI_SYSTEM_STATUS CARMAN_ML_CloseModule(CARMAN_MODULE_TYPE	module_type);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Notify that the module can be closed
    @param[in] module_type
	@return
*/
DAI_SYSTEM_STATUS CARMAN_ML_ReOpenModule(CARMAN_MODULE_TYPE	module_type);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Function process all the campaign modules if version changes in application container change.
	@return None
*/
void StartAllCampaignModulesAfterAborting(void);
/*===========================================================================*/

void CMP_Version_Update(void);
void ADT_Version_Update(void);
#endif /* CARMAN_SCD_LISTENER_H */

