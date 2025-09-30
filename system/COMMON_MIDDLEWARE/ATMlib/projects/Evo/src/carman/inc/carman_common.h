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

#ifndef CARMAN_COMMON_H
#define CARMAN_COMMON_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "carman.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/** @brief  Carman manager message types */
#define E_CARMAN_MGR_MSG_TYPE_REQUEST_COLLECTION_SET         0x01U
#define E_CARMAN_MGR_MSG_TYPE_ACTIVATE_LISTENER                    0x02U
#define E_CARMAN_MGR_MSG_TYPE_DEACTIVATE_LISTENER                0x03U
#define E_CARMAN_MGR_MSG_TYPE_ABORT_MANIFEST_PROCESSING   0x04U


/** @brief  Config file name */
#define CARMAN_CONFIG_NUM_CLIENTS_KEYWORD		"MAX_NUM_CLIENTS"
#define CARMAN_CONFIG_NUM_COLLECTIONS_KEYWORD	"MAX_NUM_COLLECTION_SETS"
#define CARMAN_CONFIG_NUM_SESSIONS_KEYWORD		"MAX_SESSIONS"
#define CARMAN_CONFIG_MAX_MODULE_SIZE_KEYWORD	"MAX_MODULE_SIZE"
#define CARMAN_CONFIG_NUM_OF_CAMPAIGN_MODULES_KEYWORD		"MAX_NUM_OF_CAMPAIGN_MODULES_SUPPORTED"
#define CARMAN_CONFIG_APP_NAME_KEYWORD      "APP_NAME"
#define CARMAN_CONFIG_APP_ID_KEYWORD        "APP_ID_VALUE"
#define CARMAN_CONFIG_APP_ROOT_PID_KEYWORD  "APP_ROOT_PID_VALUE"


/** @brief Message types */
#define E_CARMAN_MSG_CLASS_INVALID						0U
#define E_CARMAN_MSG_CLASS_CHANGE_RUN_LEVEL_REQUEST	    1U
#define	E_CARMAN_MSG_CLASS_RUN_LEVEL_REQUEST_SHUTDOWN	2U
#define	E_CARMAN_MSG_CLASS_MHC_LISTENER					3U
#define	E_CARMAN_MSG_CLASS_MGR							4U
#define	E_CARMAN_MSG_CLASS_SCD_LISTENER					5U

#define	LOCK_CARMAN(status, is_lock)		            \
	do { if ((is_lock) == false)					    		\
	  {													\
		(status) = CARMAN_Lock();				            \
		ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));		\
		if (SYSTEM_STATUS_IS_OK(status)) {(is_lock) = true;}\
	  }													\
	} while(0)

#define	UNLOCK_CARMAN(status, is_lock)	            \
	do { if ((is_lock) == true)								\
	  {													\
		(status) = CARMAN_Unlock();			            \
		ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));		 \
		if (SYSTEM_STATUS_IS_OK(status)) {(is_lock) = false;}\
	  }													\
	} while(0)

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief Locks the carman
    @return #STATUS_OK if completed successfully, 
*/

SYSTEM_STATUS CARMAN_Lock(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Unlocks the carman
    @return #STATUS_OK if completed successfully, 
*/
SYSTEM_STATUS CARMAN_Unlock(void);
/*===========================================================================*/

#endif /* CARMAN_COMMON_H */

