/*****************************************************************************
*  Copyright (c) 2005  : NDS - News Digital Systems
*  
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*  
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*  
*  Project Name        : Dynamic 
*  Task/Module Name    : 
*  File Name           : dpe_api.h
*  Author              : Aharon mazor
*  Originated          : 2/06/2009 
*  
*  Description         : 
*  
******************************************************************************
\*****************************************************************************/
#ifndef _CDB_COMMON_H_
#define _CDB_COMMON_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include "nds/xstd.h"
#include "system_common.h"

/* project include files */
#include "atm_common.h"
#include "atmlib_mpl_cat.h"
#include "atmlib_common.h"
#include "dbengine_api.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define CDB_HANDLE_ILLEGAL          (ATMLIB_MPL_CAT_HANDLE_INVALID)
#define CDB_HANDLE_INDEX_BIT_MASK   (0x000000ffU)
#define CDB_HANDLE_INCREMENT        (0x00000100U)
#define CDB_HANDLE_MAX_VALUE        (0xfffffe00U)

#define CDB_HANDLE_INDEX(handle)    (((uint32_t)(handle)) & CDB_HANDLE_INDEX_BIT_MASK)

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief Retern is the api was Initialized (is ATMLIB_MPL_CAT_Init was called)
    @return true if the CDB module is Initialized    
*/
bool CDB_IsInitialized(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Retern pointer to the data base context
    @brief [in] client_id	Identify from with client the action executed 
    @param[in] db	 pointer to the data base context
    @return ATMLIB_MPL_CAT_STATUS_OK if ok, ATMLIB_MPL_CAT_STATUS_ERROR otherwise    
*/
SYSTEM_STATUS CDB_GetDb(ATMLIB_MPL_CAT_CLIENT_ID	client_id,
						DBENGINE_API_DbContext		**db);
/*===========================================================================*/


#endif /* _CDB_COMMON_H_ */

