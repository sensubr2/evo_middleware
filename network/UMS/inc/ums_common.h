/*
 * Copyright (c) NDS Limited 2011
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

#ifndef UMS_COMMON_H_
#define UMS_COMMON_H_

#include "system_common.h"

#include "ums_if_id.h"


/* Contains types that are common to all of UMS's interfaces. */


#ifdef __cplusplus
extern "C" {
#endif

/** UMS_PRJ_COMPONENT_ID is a project define. */
#define UMS_COMP_ID ((uint32_t)UMS_PRJ_COMPONENT_ID)

/** Macro for making UMS interface id based on project defined offset */
#define UMS_MAKE_IF_ID(if_id)    ((uint32_t)UMS_PRJ_IF_ID_OFFSET + (uint32_t)if_id)

/** Constants and macros for method return status */
#define UMS_STATUS(status, severity)                     \
    SYSTEM_MAKE_COMPONENT_STATUS(UMS_COMP_ID, UMS_MAKE_IF_ID(UMS_IF_ID), \
                                 (severity), (status))

/** Generic success */
#define UMS_STATUS_OK UMS_STATUS(0u, SEVERITY_NONE)

/** Generic failure, unknown reason. */
#define UMS_STATUS_FAILED UMS_STATUS(1u, SEVERITY_SEVERE)

/** Invalid input parameter passed into API (null pointer, array index
 * out of range, size too large)
 */
#define UMS_STATUS_INVALID_PARAMETER UMS_STATUS(2u, SEVERITY_SEVERE)

/** The function is not implemented in the compiled profile. */
#define UMS_STATUS_NOT_IMPLEMENTED UMS_STATUS(3u, SEVERITY_SEVERE)

/** Failed to allocate memory. */
#define UMS_STATUS_MEM_ALLOC_FAILED UMS_STATUS(4u, SEVERITY_SEVERE)

/* Add further error return codes here */

/** @brief UMS string type.
  *
  * This is defined rather than typedef'd so that when const UMS_String is
  * used this means a pointer to a constant string. If it were typedef'd
  * we'd have to have const and non const versions which complicates things.
  * This same approach is used by DOMString in SYSTEMUTIL_XML.
  */
#define UMS_String uint8_t *

#ifdef __cplusplus
};
#endif

#endif /* UMS_COMMON_H_ */
