/*****************************************************************************\
  Copyright (C) 2016  : Cisco Video Technologies Pvt Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in Cisco Video Technologies Pvt Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
*/
/*****************************************************************************\
 \Purpose: Common internal interfaces in the Campaign Manager component
\*****************************************************************************/

#ifndef _CAMPMAN_FILE_UPDATE_H_
#define _CAMPMAN_FILE_UPDATE_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "stdint.h"
#include "system_common.h"
#include "systemtime.h"

/*===========================================================================*/
/** @brief Opens second pass campaigns file for write
   	@return #STATUS_OK if completed successfully,  
*/
SYSTEM_STATUS OpenCampaignCacheFileForWrite(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Write a collection set data into file
    @param[in] data      collection set address
    @param[in] length    length of collection set 
   	@return #STATUS_OK if completed successfully,  
*/
SYSTEM_STATUS WriteCampaignDataintoCacheFile(uint8_t* data, int length);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Opens second pass campaigns file for read
   	@return #STATUS_OK if completed successfully,  
*/
SYSTEM_STATUS OpenCampaignCacheFileForRead(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Read a collection set data from the file
    @param[in] campaign      collection set data address
    @param[in] length    length of collection set for read
    @return #STATUS_OK if completed successfully
*/
SYSTEM_STATUS GetCampaignDataFromCacheFile(uint8_t** campaign, uint32_t * length);
/*===========================================================================*/

/*===========================================================================*/
/** @brief close the second pass campaign file
   	@return #STATUS_OK if completed successfully,  
*/
SYSTEM_STATUS CloseCampaignCacheFile(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief delete the second pass campaign file
   	@return #STATUS_OK if completed successfully,  
*/
SYSTEM_STATUS RemoveCampaignCacheFile(void);
/*===========================================================================*/

#endif /*_CAMPMAN_FILE_UPDATE_H_ */

