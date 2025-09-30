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

#ifndef CARMAN_PARSER_H
#define CARMAN_PARSER_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

#include "stdint.h"
#include "stdbool.h"
#include "system_common.h"

/* project include files */
#include "carman.h"
#include "carman_common.h"

#define CAL_CAMPAIGN_LENGTH(X)    (uint32_t)((*(X + 0) & (0x0F)) << 8) + (*(X + 1))

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief Inits the parser
    @return None
*/
void CARMAN_ParserRunLevelRequest(ATM_RUN_LEVEL_REQUEST_STATE run_level_request);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Free all the collection sets allocated by a client
    @param[in] client_handle      Client handle
   	@return 
*/
SYSTEM_STATUS CARMAN_FreeClientCollectionSets(CARMAN_CLIENT_HANDLE client_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Create a collection set for a client & resource
    @param[in] resource_handle      Resource handle
    @param[in] client_handle        Client handle
    @param[out] coll_set_handle     Collection Set handle
   	@return #STATUS_OK if completed successfully,  
*/
SYSTEM_STATUS CARMAN_CreateCollectionSet(CARMAN_RESOURCE_HANDLE resource_handle,
                                         CARMAN_CLIENT_HANDLE client_handle,
                                         CARMAN_DESCRIPTOR_HANDLE *coll_set_handle);
/*===========================================================================*/
/** @brief Converts DVB time to System Time
    @param[in] buffer      buffer
    @param[out] timedate        Time date
   	@returns Nothing,  
*/
void  CARMAN_ConvertDVBTimeToSystemTime(const uint8_t* buffer, SYSTEMTIME_TIMEDATE *timedate);

/*===========================================================================*/

/** @brief Get current collection data pointer and collection length 
    @param[out] CollectionData      pointing to current collection Data
    @param[out] pCollectionln              Collection length
     @return #STATUS_OK if completed successfully,  
*/
SYSTEM_STATUS CARMAN_GetCollectionInfo(uint8_t** CollectionData, uint32_t* pCollectionln);
/*===========================================================================*/

/*===========================================================================*/

/** @brief Get collection set index from collection set handle
    @param[in] collset_handle      Collection set handle
    @param[out] pCollSetIndex             Collection set index
     @return #STATUS_OK if completed successfully,  
*/
SYSTEM_STATUS CARMAN_GetCollectionSetIndex(CARMAN_DESCRIPTOR_HANDLE collset_handle, uint32_t *pCollSetIndex);
/*===========================================================================*/

/*===========================================================================*/
/** @brief start Getting second pass campaign data from the file
    @param[in] collsetindex  index of collection set
     @return #STATUS_OK if completed successfully,
*/
SYSTEM_STATUS CARMAN_GetCollectionDatafromFile(uint32_t collsetindex);
/*===========================================================================*/

#endif /* CARMAN_PARSER_H */

