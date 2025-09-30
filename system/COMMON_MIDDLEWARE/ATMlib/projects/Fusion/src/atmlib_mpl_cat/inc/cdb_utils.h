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
#ifndef _CDB_UTILS_H_
#define _CDB_UTILS_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include "nds/xstd.h"

/* project include files */
#include "dbengine_api.h"
#include "atmlib_mpl_cat.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define CDB_UTILS_CHECK_ERROR(status, errmsg, stmt)	\
	{ if ((errmsg) != NULL)							\
	  {												\
		ATM_LOG_ERROR_4("DBENGINE ERROR %d/0x%X (%s) ON STATEMENT: %s", (status), (status), (errmsg), (stmt)); \
		DBENGINE_API_Free(errmsg);					\
		(errmsg) = NULL;							\
	  }												\
	}

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief
    @param[in] client_id		Identify from with client the action executed
    @param[in] table_name
    @return
*/
bool CDB_UTILS_IsTableExist(ATMLIB_MPL_CAT_CLIENT_ID	client_id,
							const char					*table_name);
/*===========================================================================*/

/*===========================================================================*/
/** @brief
    @param[in] client_id		Identify from with client the action executed
    @param[in] stmt
    @return ATMLIB_MPL_CAT_STATUS_OK if ok, ATMLIB_MPL_CAT_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CDB_UTILS_Exec(ATMLIB_MPL_CAT_CLIENT_ID	client_id,
							 const char					*stmt);
/*===========================================================================*/

/*===========================================================================*/
/** @brief
    @param[in] client_id		Identify from with client the action executed
    @param[in] stmt
    @param[out] ret
    @return ATMLIB_MPL_CAT_STATUS_OK if ok, ATMLIB_MPL_CAT_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CDB_UTILS_ExecOneValue(ATMLIB_MPL_CAT_CLIENT_ID	client_id,
									 const char					*stmt,
									 int			*ret);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Gets the number of rows which have been changed on the last operation
    @param[in] client_id		Identify from with client the action executed
    @param[out] num_of_rows
    @return ATMLIB_MPL_CAT_STATUS_OK if ok, ATMLIB_MPL_CAT_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CDB_UTILS_GetNumRowsChanged(ATMLIB_MPL_CAT_CLIENT_ID	client_id,
										  uint32_t * num_of_rows);
/*===========================================================================*/
/** @brief convert prop is to column name
    @param[in] prop_id
    @param[out] column_name
    @param[out] table_id
    @return ATMLIB_MPL_CAT_STATUS_OK if ok, ATMLIB_MPL_CAT_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CDB_UTILS_PropIdToColumnName(ATMLIB_MPL_CAT_PROP prop_id,
										   const char **column_name,
										   ATMLIB_MPL_CAT_OBJECT_TYPE * table_id);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Convert DBENGINE status to CDB status
    @param[in] dbengine_status
    @return CDB status
*/
SYSTEM_STATUS CDB_UTILS_ConvertStatus(SYSTEM_STATUS dbengine_status);
/*===========================================================================*/


#endif /* _CDB_UTILS_H_ */

