/*
   Copyright (c) NDS Limited Now part of Cisco: 2012

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#ifndef _MA_DB_COMMON_H_
#define _MA_DB_COMMON_H_

#include "system_common.h"

#define MA_DB_COMP_ID ((uint32_t)100)

#define MA_DB_IF_ID   (0u)

#define MA_DB_MAKE_IF_ID(if_id)    ((uint32_t)MA_DB_COMP_ID + (uint32_t)if_id)

/** Constants and macros for method return status */
#define MA_DB_MAKE_STATUS(status, severity)                     \
    SYSTEM_MAKE_COMPONENT_STATUS(MA_DB_COMP_ID, MA_DB_MAKE_IF_ID(MA_DB_IF_ID), \
                                 (severity), (status))

/** Generic success */
#define MA_DB_STATUS_OK MA_DB_MAKE_STATUS(0u, SEVERITY_NONE)

/** Database open failed. */
#define MA_DB_STATUS_DB_OPEN_FAILED MA_DB_MAKE_STATUS(1u, SEVERITY_SEVERE)

/** Invalid input parameter passed into API (null pointer, array index
 * out of range, size too large)
 */
#define MA_DB_STATUS_INVALID_ARGUMENTS MA_DB_MAKE_STATUS(2u, SEVERITY_SEVERE)

/** Any configuration that was to be done failed */
#define MA_DB_STATUS_CONFIG_FAILURE MA_DB_MAKE_STATUS(3u, SEVERITY_SEVERE)

/** DB Query execution failed */
#define MA_DB_STATUS_DB_EXEC_QUERY_FAILED MA_DB_MAKE_STATUS(4u, SEVERITY_SEVERE)

/** DB close call failed */
#define MA_DB_STATUS_DB_CLOSE_FAILED MA_DB_MAKE_STATUS(5u, SEVERITY_SEVERE)

/** Memory full  */
#define MA_DB_STATUS_BUFFER_FULL MA_DB_MAKE_STATUS(6u, SEVERITY_SEVERE)

/** generic failed error   */
#define MA_DB_STATUS_FAILED MA_DB_MAKE_STATUS(7u, SEVERITY_SEVERE)

/** Requested object not found in database  */
#define MA_DB_STATUS_OBJECT_NOT_FOUND MA_DB_MAKE_STATUS(8u, SEVERITY_SEVERE)

/** Fetching a row from DB was successful  */
#define MA_DB_STATUS_ROW_FETCHED MA_DB_MAKE_STATUS(9u, SEVERITY_SEVERE)

/** Step has been finished */
#define MA_DB_STATUS_DONE MA_DB_MAKE_STATUS(10u, SEVERITY_SEVERE)

#endif

