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
#ifndef _TBL_INSTANCES_H_
#define _TBL_INSTANCES_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include "nds/xstd.h"

/* project include files */
#include "cdb_common.h"
#include "cdb_sspec.h"
#include "cdb_value_list.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief Create the instances table if it is not exists
    @param[in] client_id Indicate from which DB context to access the DB. 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise  
*/
SYSTEM_STATUS TBL_INSTANCES_CreateTable(ATMLIB_MPL_CAT_CLIENT_ID	client_id);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Drop the instances table if it is exists
    @param[in] client_id Indicate from which DB context to access the DB. 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise  
*/
SYSTEM_STATUS TBL_INSTANCES_DropTable(ATMLIB_MPL_CAT_CLIENT_ID	client_id);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Clean the instances table. 
    @param[in] client_id Indicate from which DB context to access the DB. 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise  
*/
SYSTEM_STATUS TBL_INSTANCES_CleanTable(ATMLIB_MPL_CAT_CLIENT_ID	client_id);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Insert a new record to the instances table 
    @param[in] client_id Indicate from which DB context to access the DB.
    @param[in,out] record The record to insert, this function remove the FSL from the title
    @return XSTATUS_OK if ok, otherwise the relevant error reason   
*/
SYSTEM_STATUS TBL_INSTANCES_InsertRecord(ATMLIB_MPL_CAT_CLIENT_ID	client_id,
									     const CDB_VLIST					*value_list);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Update an existing record in the instances table
    @param[in] 
    @param[in]  
   @return XSTATUS_OK if ok, otherwise the relevant error reason   
*/
SYSTEM_STATUS TBL_INSTANCES_UpdateRecord(ATMLIB_MPL_CAT_CLIENT_ID	client_id,
									     const CDB_SELECT_SPEC		*select_spec,
									     const CDB_VLIST			*value_list);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Delete a certain record from the instances table 
    @param[in] 
    @return XSTATUS_OK if ok, otherwise the relevant error reason   
*/
SYSTEM_STATUS TBL_INSTANCES_DeleteRecord(ATMLIB_MPL_CAT_CLIENT_ID	client_id,
									     const CDB_SELECT_SPEC				*select_spec);
/*===========================================================================*/

#endif /* _TBL_INSTANCES_H_ */

