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
*  File Name           : tbl_cds.h
*  Author              : Didier Convenant
*  Originated          : 09/07/2014 
*  
*  Description         : 
*  
******************************************************************************
\*****************************************************************************/
#ifndef _TBL_CRD_H_
#define _TBL_CRD_H_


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
/** @brief Create the campaign recovery date table if it does not exist
    @param[in] client_id Indicate from which DB context to access the DB. 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise  
*/
SYSTEM_STATUS TBL_CRD_CreateTable(ATMLIB_MPL_CAT_CLIENT_ID	client_id);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Drop the cds table if it exists
    @param[in] client_id Indicate from which DB context to access the DB. 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise  
*/
SYSTEM_STATUS TBL_CRD_DropTable(ATMLIB_MPL_CAT_CLIENT_ID	client_id);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Clean the ads table. 
    @param[in] client_id Indicate from which DB context to access the DB. 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise  
*/
SYSTEM_STATUS TBL_CRD_CleanTable(ATMLIB_MPL_CAT_CLIENT_ID	client_id);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Insert a new record to the campaign recovery table 
    @param[in] client_id Indicate from which DB context to access the DB.
    @param[in,out] value list used to update the record
    @return XSTATUS_OK if ok, otherwise the relevant error reason   
*/
SYSTEM_STATUS TBL_CRD_InsertRecord(ATMLIB_MPL_CAT_CLIENT_ID	client_id,
								   const CDB_VLIST	        *value_list);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Update an existing record in the campaign recovery date table
    @param[in] client_id Indicates which properties to update
    @param[in] value_list Use for the WHERE condition in the SQL 
   @return XSTATUS_OK if ok, otherwise the relevant error reason   
*/
SYSTEM_STATUS TBL_CRD_UpdateRecord(ATMLIB_MPL_CAT_CLIENT_ID	client_id,
								   const CDB_SELECT_SPEC	*select_spec,
								   const CDB_VLIST		    *value_list);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Delete a certain record from the campaign recovery data table 
    @param[in] 
    @return XSTATUS_OK if ok, otherwise the relevant error reason   
*/
SYSTEM_STATUS TBL_CRD_DeleteRecord(ATMLIB_MPL_CAT_CLIENT_ID	client_id,
								   const CDB_SELECT_SPEC    *select_spec);

/*===========================================================================*/
/** @brief Get the number of records in the campaign recovery data table 
    @param[out] number_of_rows Number of rows in the CRD table
    @return XSTATUS_OK if ok, otherwise the relevant error reason   
*/
SYSTEM_STATUS TBL_CRD_CountRecords(ATMLIB_MPL_CAT_CLIENT_ID	client_id,
									uint32_t                *number_of_rows);

/*===========================================================================*/

#endif /* _TBL_CRD_H_ */

