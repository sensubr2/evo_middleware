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

#ifndef CARMAN_MGR_H
#define CARMAN_MGR_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

#include "stdint.h"
#include "stdbool.h"
#include "system_common.h"

/* project include files */
#include "carman.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
#ifdef __cplusplus
extern          "C" {
#endif

/*===========================================================================*/
/** @brief Initializes the manager
  	@return #STATUS_OK if completed successfully, 

*/
SYSTEM_STATUS CARMAN_MgrRunLevelRequest(ATM_RUN_LEVEL_REQUEST_STATE run_level_request);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Terminates the manager
  	@return #STATUS_OK if completed successfully, 

*/
SYSTEM_STATUS CARMAN_MgrTerm(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Called by the MHC listener when a new collection has been detected
    @param[in] module_type      Module type
    @param[in] length           Length of data
    @param[in] data             Pointer to data
	@return #STATUS_OK if completed successfully, 

*/
SYSTEM_STATUS CARMAN_NewModule(CARMAN_MODULE_TYPE module_type,
							   uint32_t	length,
							   uint8_t *data);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Called by he MHC listener when a new collection has been detected.
           The module is saved in a file
           -Not Implemented-
    @param[in] module_type      Module type
    @param[in] file_name        File name in which collection is stored
  	@return #STATUS_OK if completed successfully, 
*/
SYSTEM_STATUS CARMAN_NewModuleFile(CARMAN_MODULE_TYPE module_type,
								   	   uint8_t *file_name);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Get resource parameters (only for coll_sets in memory. TBD: if coll_set is in file)
    @param[in]  resource_handle     Resource handle
    @param[out] data                pointer to data
    @param[out] length              pointer to length
   	@return #STATUS_OK if completed successfully,  
*/
SYSTEM_STATUS CARMAN_GetResourceParams(CARMAN_RESOURCE_HANDLE resource_handle, 
                                       uint8_t** data,
                                       uint32_t * length);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Update number of users using the resource
    @param[in] resource_handle     Resource handle
    @param[in] add                 true:  add a user
                                   false: subtract a user
   	@return #STATUS_OK if completed successfully,  
*/
SYSTEM_STATUS CARMAN_UpdateResourceUsers(CARMAN_RESOURCE_HANDLE resource_handle, bool add);
/*===========================================================================*/

/*===========================================================================*/
/** @brief 
    @param[in] msg
	@return 
*/
void CARMAN_MGR_HandleMessage(const ATMLIB_MSG *msg);
/*===========================================================================*/

#ifdef __cplusplus
}
#endif

#endif /* CARMAN_MGR_H */

