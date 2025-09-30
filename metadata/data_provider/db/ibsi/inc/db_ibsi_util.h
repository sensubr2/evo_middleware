/*****************************************************************************
*  Copyright (c) 2010       : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : IBSI
*  Task/Module Name     : IBSI DB handling
*  File Name            : db_ibsi_util.h
*  Author               : REFUsers
*  Originated           : 07-Feb-2017
*
*  Description          : Handles IBSI db access

*******************************************************************************/
#ifndef _DB_IBSI_UTIL_H_
#define _DB_IBSI_UTIL_H_

/******************************************************************************
 *  Function Name : DB_IBSI_OpenDBs
 *****************************************************************************/
 /*!
 *  \brief            Opens database.
 *
 *  \param[in]        source_db_mask - what and dbs to be opened and attached.
 *  \param[in]        access_type - read or write.
 *  \param[in]        db_handle - out param for opened db handle.
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_XXX - For respective error / warning.
 *
 *****************************************************************************/
SYSTEM_STATUS DB_IBSI_OpenDBs(
                           DBC_IBSI_SOURCE_DB_MASK source_db_index,
                           DBC_DB_ACCESS_TYPE      access_type,
                           sqlite3 **              db_handle);

/******************************************************************************
 *  Function Name : DB_IBSI_CloseDBs
 *****************************************************************************/
 /*!
 *  \brief            Parse Directory Db and cache the contents
 *
 *  \param[in]        db_handle - db_handle to close
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_XXX - For respective error / warning.
 *
 *****************************************************************************/
SYSTEM_STATUS DB_IBSI_CloseDBs(sqlite3 **db_handle);

#endif /* _DB_IBSI_UTIL_H_ */

