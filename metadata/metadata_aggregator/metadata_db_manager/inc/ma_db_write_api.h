/*
   Copyright (c) NDS Limited Now part of Cisco: 2013

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#ifndef _MA_DB_WRITE_API_H_
#define _MA_DB_WRITE_API_H_

#include "ma_db_type.h"
#include "data_util_api.h"
#include "ma_db_common.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Summary: Write data to the database
 * Precondition: DB initialized
 * Postcondition: Data written to the database
 * Arguments:   DATA_UTIL_RESPONSE* [IN]: Pointer to data util context which shall be used by DB manager
                to fetch the data from Metadata agent
                count [IN] -  No. of objects to be written
 * Return Values:
 *  MA_DB_STATUS_OK: Success
 *  MA_DB_STATUS_FAILED: Failure writing data
 *  MA_DB_STATUS_INVALID_ARGUMENTS - Invalid arguments passed
 */
MA_DB_STATUS MA_DB_Write(DATA_UTIL_RESPONSE* self, MA_DB_ULONG count);

/* Summary: Delete data from the database
 * Precondition: DB initialized
 * Postcondition: Data deleted from the database
 *  Arguments: Pointer to the structure MA_DB_DELETE_INFO with below parameters
      num_of_filter_params: IN : No of filter parameters present in the request.
      "AND" operator is assumed if between multiple filters.
      filter_params: IN : Pointer to the list of filter parameters of size num_of_filter_params,
      If the num_of_filter_params is 0 entire DB shall be deleted.
      delete_complete_cb : IN : Callback to be notified after delete completed.
 *
 * Return Values:
 *  MA_DB_STATUS_OK: Success
 *  MA_DB_STATUS_NOT_OK: Failure deleting data
 *  MA_DB_STATUS_INVALID_ARGUMENTS - Invalid arguments passed
 */
MA_DB_STATUS MA_DB_Delete(MA_DB_DELETE_INFO *delete_info);

/* Summary: Update data of the database
 * Precondition: DB initialized
 * Postcondition: Data updated in the database
 *  Arguments: Pointer to the structure MA_DB_UPDATE_INFO with below parameters
      num_of_filter_params: IN : No of filter parameters present in the request.
      "AND" operator is assumed if between multiple filters.
      filter_params: IN : Pointer to the list of filter parameters of size num_of_filter_params,
      If the num_of_filter_params is 0 entire DB shall be updated.
      num_of_update_params: IN : No of update parameters present in the request.
      update_params: IN : Pointer to the list of update parameters of size num_of_update_params,
      This should never be 0 else FAIL.
      update_complete_cb : IN : Callback to be notified after update completed.
 *
 * Return Values:
 *  MA_DB_STATUS_OK: Success
 *  MA_DB_STATUS_FAILED: Failure deleting data
 */
MA_DB_STATUS MA_DB_Update(MA_DB_UPDATE_INFO *update_info);

#ifdef __cplusplus
};
#endif
#endif

