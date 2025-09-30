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
#ifndef _TBL_DB_VER_H_
#define _TBL_DB_VER_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include "nds/xstd.h"

/* project include files */
#include "cdb_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief Create the MEI table if it is not exists
    @param[in] client_id Indicate from which DB context to access the DB. 
    @return ATMLIB_MPL_CAT_STATUS_OK if ok, ATMLIB_MPL_CAT_STATUS_ERROR otherwise  
*/
SYSTEM_STATUS TBL_DB_VER_CreateTable(ATMLIB_MPL_CAT_CLIENT_ID	client_id);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Drop the MEI table if it is exists
    @param[in] client_id Indicate from which DB context to access the DB. 
    @return ATMLIB_MPL_CAT_STATUS_OK if ok, ATMLIB_MPL_CAT_STATUS_ERROR otherwise  
*/
SYSTEM_STATUS TBL_DB_VER_DropTable(ATMLIB_MPL_CAT_CLIENT_ID	client_id);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Clean the MEI table. 
    @param[in] client_id Indicate from which DB context to access the DB. 
    @return ATMLIB_MPL_CAT_STATUS_OK if ok, ATMLIB_MPL_CAT_STATUS_ERROR otherwise  
*/
SYSTEM_STATUS TBL_DB_VER_CleanTable(ATMLIB_MPL_CAT_CLIENT_ID	client_id);
/*===========================================================================*/


/*===========================================================================*/
/** @brief 
    @param[in] client_id Indicate from which DB context to access the DB. 
    @param[out] db_version 
    @return ATMLIB_MPL_CAT_STATUS_OK if ok, ATMLIB_MPL_CAT_STATUS_ERROR otherwise 
*/
SYSTEM_STATUS TBL_DB_VER_GetDbVersion(ATMLIB_MPL_CAT_CLIENT_ID client_id,
									  uint32_t				   *db_version);
/*===========================================================================*/

/*===========================================================================*/
/** @brief 
    @param[in] client_id Indicate from which DB context to access the DB. 
    @param[in] db_version 
    @return ATMLIB_MPL_CAT_STATUS_OK if ok, ATMLIB_MPL_CAT_STATUS_ERROR otherwise 
*/
SYSTEM_STATUS TBL_DB_VER_SetDbVersion(ATMLIB_MPL_CAT_CLIENT_ID	client_id,
									  uint32_t					db_version);
/*===========================================================================*/

#endif /* _TBL_DB_VER_H_ */

