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

#ifndef MHC_STUB_H
#define MHC_STUB_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include "stdint.h"
#include "stdbool.h"

/* project include files */
#include "apimhc.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MHC_STUB_CLIENT_ID_DPE                      0
#define MHC_STUB_CLIENT_ID_CAMPMAN                  1
#define MHC_STUB_CLIENT_ID_PROMO                    2
#define MHC_STUB_CLIENT_ID_CAMPMAN_MULTIPLE_MODULE  3


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief Sand application found to all registered clients
    @return None 
*/
void MHC_STUB_SandAppFound(void);
/*===========================================================================*/

/*===========================================================================*/
void MHC_STUB_SendModlueVersionChanged(int client_id, MHC_API_MODULE_DATA *module_data);

/*===========================================================================*/
/** @brief Sand application found to all registered clients
    @param[in] client_id	The client id (dpe/carman)
    @param[in] module_data	The new module data. Note: the pointer is used asynchrony  
	@return None 
*/
void MHC_STUB_SendModuleOpened(int client_id, MHC_API_MODULE_DATA *module_data);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Add promo
	@return None 
*/
void MHC_STUB_AddPromoModuleToApplication(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Remove promo
	@return None 
*/
void MHC_STUB_RemovePromoModuleFromApplication(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Remove promo
	@return None 
*/
void MHC_STUB_SendSessionACVersionChanged(int client_id);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Add CMP_EXT_1
	@return None 
*/
void MHC_STUB_AddMultipleCampaignModuleToApplication(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Remove CMP_EXT_1
	@return None 
*/
void MHC_STUB_RemoveMultipleCampaignModuleFromApplication(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Checks if the open request for a module is sent from ATM.
	@return bool is_Module_Requested status 
*/
bool MHC_STUB_GetModuleRequestedStatus (int client_id);
/*===========================================================================*/

#endif /* MHC_STUB_H */

